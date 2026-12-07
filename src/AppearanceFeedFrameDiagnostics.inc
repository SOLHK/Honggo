#include <limits.h>
#include <stdatomic.h>

// A display-link callback measures main-thread UI cadence. It supplies no
// evidence about decoder output or frames actually presented by the GPU.
enum { HGAFeedFrameBatchSize = 24, HGAFeedFrameLimit = 480, HGAFeedFramePendingLimit = 6 };
static const CFTimeInterval HGAFeedFrameTimeLimit = 6.0;

typedef struct {
    CFTimeInterval timestamp, targetTimestamp, callbackTime;
    CFTimeInterval timestampInterval, callbackInterval, nativeWork, pluginWork;
    CGFloat offsetY, panY;
    NSUInteger nativeCalls, pluginCalls;
    BOOL tracking, dragging, decelerating, panning;
} HGAFeedFrameSample;

@interface HGAFeedFrameTrace : NSObject {
@public
    CFTimeInterval _started, _previousTimestamp, _previousCallback;
    CFTimeInterval _nativeWork, _pluginWork;
    NSUInteger _number, _frameCount, _pendingCount, _skippedFrames;
    NSUInteger _nativeCalls, _pluginCalls;
    BOOL _captureComplete;
    HGAFeedFrameSample _frames[HGAFeedFrameBatchSize];
}
@property(nonatomic,weak) UIScrollView *feed;
@property(nonatomic,strong) CADisplayLink *displayLink;
- (void)sample:(CADisplayLink *)link;
- (void)stop;
@end

// Only the journal producer block touches the pending counter off the main
// thread. Dropping a batch under pressure leaves a gap in its frame indices.
static HGAFeedFrameTrace *HGAActiveFeedFrames;
static NSUInteger HGAFeedFrameTraceNumber;
static atomic_uint HGAFeedFramePendingBatches;
static dispatch_queue_t HGAFeedFrameEncodingQueue;

static BOOL HGAFeedPanIsActive(UIGestureRecognizerState state) {
    return state == UIGestureRecognizerStateBegan || state == UIGestureRecognizerStateChanged;
}

static BOOL HGAFeedFramesMoving(UIScrollView *feed) {
    return feed.dragging || feed.decelerating || HGAFeedPanIsActive(feed.panGestureRecognizer.state);
}

static id HGAFeedFrameMicroseconds(CFTimeInterval seconds) {
    if (!isfinite(seconds) || fabs(seconds) > (double)(LLONG_MAX / 1000000LL)) return NSNull.null;
    return @(llround(seconds * 1000000.0));
}

@implementation HGAFeedFrameTrace
- (void)enqueueFrames:(NSString *)phase {
    NSUInteger count = _pendingCount;
    if (!count) return;
    _pendingCount = 0;
    if (atomic_load_explicit(&HGAFeedFramePendingBatches, memory_order_relaxed) >= HGAFeedFramePendingLimit) {
        _skippedFrames += count;
        return;
    }
    atomic_fetch_add_explicit(&HGAFeedFramePendingBatches, 1, memory_order_relaxed);
    NSData *batch = [NSData dataWithBytes:_frames length:count * sizeof(*_frames)];
    NSUInteger trace = _number, firstFrame = _frameCount - count, skipped = _skippedFrames;
    _skippedFrames = 0;
    dispatch_async(HGAFeedFrameEncodingQueue, ^{
        @autoreleasepool {
            const unsigned char *bytes = batch.bytes;
            NSMutableArray *frames = [NSMutableArray arrayWithCapacity:count];
            for (NSUInteger i = 0; i < count; i++) {
                HGAFeedFrameSample frame;
                memcpy(&frame, bytes + i * sizeof(frame), sizeof(frame));
                id offset = isfinite(frame.offsetY) ? (id)@(frame.offsetY) : NSNull.null;
                id pan = frame.panning && isfinite(frame.panY) ? (id)@(frame.panY) : NSNull.null;
                [frames addObject:@[HGAFeedFrameMicroseconds(frame.timestamp),
                    HGAFeedFrameMicroseconds(frame.targetTimestamp), HGAFeedFrameMicroseconds(frame.callbackTime),
                    HGAFeedFrameMicroseconds(frame.callbackTime - frame.timestamp),
                    HGAFeedFrameMicroseconds(frame.timestampInterval), HGAFeedFrameMicroseconds(frame.callbackInterval),
                    offset, pan, @(frame.tracking), @(frame.dragging), @(frame.decelerating),
                    @(frame.nativeCalls), HGAFeedFrameMicroseconds(frame.nativeWork),
                    @(frame.pluginCalls), HGAFeedFrameMicroseconds(frame.pluginWork)]];
            }
            HGLog(@"appearance.feed-frames", @{
                @"kind": @"display-link-cadence", @"phase": phase, @"trace": @(trace),
                @"firstFrame": @(firstFrame), @"skippedFrames": @(skipped), @"frames": frames,
                @"name": @"timestampUs,targetTimestampUs,callbackTimeUs,timestampAgeUs,timestampIntervalUs,"
                    @"callbackIntervalUs,offsetY,panY,tracking,dragging,decelerating,nativeCalls,nativeWorkUs,"
                    @"pluginCalls,pluginWorkUs"
            });
        }
        atomic_fetch_sub_explicit(&HGAFeedFramePendingBatches, 1, memory_order_relaxed);
    });
}

- (void)stop {
    [self enqueueFrames:@"end"];
    [self.displayLink invalidate];
    self.displayLink = nil;
    if (HGAActiveFeedFrames == self) HGAActiveFeedFrames = nil;
}

- (void)sample:(CADisplayLink *)link {
    CFTimeInterval now = CACurrentMediaTime();
    UIScrollView *feed = self.feed;
    if (!HGEnhancedDiagnostics() || !feed.window) {
        [self stop];
        return;
    }
    BOOL tracking = feed.tracking, dragging = feed.dragging, decelerating = feed.decelerating;
    UIPanGestureRecognizer *pan = feed.panGestureRecognizer;
    BOOL panning = HGAFeedPanIsActive(pan.state);
    BOOL moving = tracking || dragging || decelerating || panning;
    if (_captureComplete) {
        if (!moving) [self stop];
        return;
    }

    CFTimeInterval timestamp = link.timestamp;
    _frames[_pendingCount++] = (HGAFeedFrameSample){
        .timestamp = timestamp, .targetTimestamp = link.targetTimestamp, .callbackTime = now,
        .timestampInterval = _frameCount ? timestamp - _previousTimestamp : 0,
        .callbackInterval = _frameCount ? now - _previousCallback : 0,
        .nativeWork = _nativeWork, .pluginWork = _pluginWork,
        .offsetY = feed.contentOffset.y, .panY = panning ? [pan translationInView:feed.window].y : 0,
        .nativeCalls = _nativeCalls, .pluginCalls = _pluginCalls,
        .tracking = tracking, .dragging = dragging, .decelerating = decelerating, .panning = panning,
    };
    _frameCount++;
    _previousTimestamp = timestamp;
    _previousCallback = now;
    _nativeWork = _pluginWork = 0;
    _nativeCalls = _pluginCalls = 0;
    if (!moving) {
        [self stop];
    } else if (_frameCount >= HGAFeedFrameLimit || now - _started >= HGAFeedFrameTimeLimit) {
        _captureComplete = YES;
        [self enqueueFrames:@"limit"];
    } else if (_pendingCount == HGAFeedFrameBatchSize) {
        [self enqueueFrames:@"frames"];
    }
}
@end

// Hooks call these on the main thread for the native vertical video feed.
static void HGAFeedFramesObserve(UIScrollView *feed) {
    if (!NSThread.isMainThread || !HGEnhancedDiagnostics() || HGAActiveFeedFrames.feed == feed ||
            !feed.window || !HGAFeedFramesMoving(feed)) return;
    UIScrollView *previous = HGAActiveFeedFrames.feed;
    if (previous.window == feed.window && HGAFeedFramesMoving(previous)) return;
    [HGAActiveFeedFrames stop];
    if (!HGAFeedFrameEncodingQueue) {
        dispatch_queue_attr_t utility = dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_UTILITY, 0);
        HGAFeedFrameEncodingQueue = dispatch_queue_create("org.honggo.feed-frame-diagnostics", utility);
    }
    HGAFeedFrameTrace *trace = [HGAFeedFrameTrace new];
    trace.feed = feed;
    trace->_number = ++HGAFeedFrameTraceNumber;
    trace->_started = CACurrentMediaTime();
    trace.displayLink = [CADisplayLink displayLinkWithTarget:trace selector:@selector(sample:)];
    [trace.displayLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    HGAActiveFeedFrames = trace;
}

static CFTimeInterval HGAFeedFramesBeginWork(UIScrollView *feed) {
    if (!NSThread.isMainThread || !HGAActiveFeedFrames || HGAActiveFeedFrames->_captureComplete ||
            HGAActiveFeedFrames.feed != feed) return 0;
    return CACurrentMediaTime();
}

static void HGAFeedFramesEndWork(UIScrollView *feed, CFTimeInterval began) {
    if (!began) return;
    HGAFeedFrameTrace *trace = HGAActiveFeedFrames;
    if (!trace || trace.feed != feed || began < trace->_started || trace->_captureComplete) return;
    trace->_pluginWork += CACurrentMediaTime() - began;
    trace->_pluginCalls++;
}

static void HGAFeedFramesEndScrollWork(UIScrollView *feed, CFTimeInterval began, CFTimeInterval afterNative) {
    if (!began || !afterNative) return;
    HGAFeedFrameTrace *trace = HGAActiveFeedFrames;
    if (!trace || trace.feed != feed || began < trace->_started || trace->_captureComplete) return;
    trace->_nativeWork += afterNative - began;
    trace->_nativeCalls++;
    HGAFeedFramesEndWork(feed, afterNative);
}
