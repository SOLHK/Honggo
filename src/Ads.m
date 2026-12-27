#import "Honggo.h"
#import "RuntimeSupport.h"
#import "AppearancePreferences.h"
#import <objc/message.h>
#import <dispatch/dispatch.h>
#include <stdatomic.h>
#include <string.h>

typedef struct {
    _Atomic(IMP) original;
    BOOL installed;
} HGForwardingAdHook;

typedef struct {
    HGFeature feature;
    const char *className;
    const char *selector;
    const char *encoding;
    IMP replacement;
    BOOL classMethod;
    HGForwardingAdHook *forwarding;
} HGGate;

typedef UIView *(*HGDirectGameInitializer)(UIView * __attribute__((ns_consumed)), SEL, CGRect)
    __attribute__((ns_returns_retained));
typedef UIView *(*HGPendantInitFrameIMP)(UIView * __attribute__((ns_consumed)), SEL, CGRect, id)
    __attribute__((ns_returns_retained));
typedef UIView *(*HGPendantInitIMP)(UIView * __attribute__((ns_consumed)), SEL, id)
    __attribute__((ns_returns_retained));
typedef void (*HGVoidIMP)(id, SEL);
typedef void (*HGVoidObjectIMP)(id, SEL, id);
typedef void (*HGSetBoolIMP)(id, SEL, BOOL);
typedef void (*HGSetDoubleIMP)(id, SEL, CGFloat);

static void HGAdDecision(id object, SEL selector, BOOL result);
static void (*HGOriginalDirectGameDidDisplay)(id, SEL);
typedef void (*HGPatchPresentationIMP)(id, SEL, id, id, id, double,
    void (^)(id), void (^)(void));
typedef BOOL (*HGNaturalAdInsertIMP)(id, SEL, id);
static HGForwardingAdHook HGPatchPresentationHook;
static HGForwardingAdHook HGDirectGameInitHook;
static HGForwardingAdHook HGNaturalAdInsertHook;
static HGForwardingAdHook HGSidebarLayoutHook;
static HGForwardingAdHook HGNewManagerDisableHook;
static HGForwardingAdHook HGNewManagerEnableHook;
static HGForwardingAdHook HGTypedAdRequestHook;
static Class HGNaturalAdDataClass;
static Class HGDirectGameFeedHost, HGDirectGameSeriesHost;
static char HGDirectGameRemovalPending;

@protocol HGDirectGameHost <NSObject>
- (id)contentModel;
- (BOOL)isCurrentDisplaying;
@end

@protocol HGDirectGameModel <NSObject>
- (id<HGDirectGameHost>)host;
- (BOOL)displaying;
- (BOOL)isInvalidated;
- (void)handleTerminalFailureWithReason:(NSString *)reason;
@end

static BOOL HGIsNaturalAd(id data) {
    return data && object_getClass(data)==HGNaturalAdDataClass;
}

static BOOL HGNaturalAdInsert(id self, SEL cmd, id data) {
    // A positive forceWatchTime is a countdown on the sponsored card, not
    // a reason to enqueue it. Decline before the host builds a rotation peer.
    if (HGIsNaturalAd(data)) {
        HGAdDecision(self, cmd, NO);
        return NO;
    }
    HGNaturalAdInsertIMP original = (HGNaturalAdInsertIMP)atomic_load_explicit(
        &HGNaturalAdInsertHook.original, memory_order_acquire);
    return original(self, cmd, data);
}

__attribute__((ns_returns_retained))
static UIView *HGDirectGameInit(UIView * __attribute__((ns_consumed)) self, SEL cmd, CGRect frame) {
    HGDirectGameInitializer original = (HGDirectGameInitializer)atomic_load_explicit(
        &HGDirectGameInitHook.original, memory_order_acquire);
    UIView *view = original(self, cmd, frame);
    // Both wrappers attach this root only after initialization, even if binding is skipped.
    view.hidden = YES;
    HGAdDecision(view, cmd, NO);
    return view;
}

static void HGDirectGameDidDisplay(id<HGDirectGameModel> self, SEL cmd) {
    HGOriginalDirectGameDidDisplay(self, cmd);
    if (!NSThread.isMainThread || objc_getAssociatedObject(self, &HGDirectGameRemovalPending)) return;

    objc_setAssociatedObject(self, &HGDirectGameRemovalPending, @YES, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    __weak id<HGDirectGameModel> game = self;
    // Let the host finish its display update before it changes the feed again.
    dispatch_async(dispatch_get_main_queue(), ^{
        id<HGDirectGameModel> model = game;
        if (!model) return;
        objc_setAssociatedObject(model, &HGDirectGameRemovalPending, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        if (model.isInvalidated || !model.displaying) return;
        id<HGDirectGameHost> host = model.host;
        Class type = object_getClass(host);
        if (!type || (type != HGDirectGameFeedHost && type != HGDirectGameSeriesHost) ||
            host.contentModel != model || !host.isCurrentDisplaying) return;
        HGAdDecision(model, cmd, NO);
        [model handleTerminalFailureWithReason:@"honggo_feed_filter"];
    });
}

static BOOL HGAdMethodMatches(Class type, SEL selector, const char *expected) {
    Method method = class_getInstanceMethod(type, selector);
    return method && strcmp(method_getTypeEncoding(method), expected) == 0;
}

static BOOL HGNaturalAdInsertSupported(void) {
    Class data = objc_lookUpClass("SSNaturalAdData");
    if (!HGAdMethodMatches(data, sel_registerName("createInsertView"), "@16@0:8")) return NO;
    HGNaturalAdDataClass = data;
    return YES;
}

static BOOL HGDirectGameDisplaySupported(Class model) {
    Class feed = objc_lookUpClass("SSShortVideoFeedDirectGameFeedPageHost");
    Class series = objc_lookUpClass("SSShortVideoFeedDirectGameSeriesEndInsertHost");
    HGDirectGameFeedHost = HGAdMethodMatches(feed, @selector(isCurrentDisplaying), "B16@0:8") &&
        HGAdMethodMatches(feed, @selector(contentModel), "@16@0:8") ? feed : Nil;
    HGDirectGameSeriesHost = HGAdMethodMatches(series, @selector(isCurrentDisplaying), "B16@0:8") &&
        HGAdMethodMatches(series, @selector(contentModel), "@16@0:8") ? series : Nil;
    return (HGDirectGameFeedHost || HGDirectGameSeriesHost) &&
        HGAdMethodMatches(model, @selector(host), "@16@0:8") &&
        HGAdMethodMatches(model, @selector(displaying), "B16@0:8") &&
        HGAdMethodMatches(model, @selector(isInvalidated), "B16@0:8") &&
        HGAdMethodMatches(model, @selector(handleTerminalFailureWithReason:), "v24@0:8@16");
}

static BOOL HGNo(id self, SEL cmd) { HGAdDecision(self, cmd, NO); return NO; }
// tryShow uses a non-nil reason to decline the marketing guide before mounting its modal.
static NSString *HGDeclineTheaterMarketing(id self, SEL cmd) {
    HGAdDecision(self, cmd, NO);
    return @"honggo_marketing_disabled";
}
static BOOL HGNoObject(id self, SEL cmd, id argument) { HGAdDecision(self, cmd, NO); return NO; }
static BOOL HGNoClass(id self, SEL cmd, Class viewClass) { (void)viewClass; HGAdDecision(self, cmd, NO); return NO; }
static BOOL HGNoUnsignedInteger(id self, SEL cmd, NSUInteger value) { (void)value; HGAdDecision(self, cmd, NO); return NO; }
static BOOL HGNoEpisodeIndex(id self, SEL cmd, NSInteger index) { HGAdDecision(self, cmd, NO); return NO; }
static BOOL HGNoObjects(id self, SEL cmd, id first, id second) { HGAdDecision(self, cmd, NO); return NO; }
static BOOL HGNoTimeObject(id self, SEL cmd, double time, id context) { HGAdDecision(self, cmd, NO); return NO; }
static BOOL HGNoTimesObject(id self, SEL cmd, double time, double duration, id context) { HGAdDecision(self, cmd, NO); return NO; }
static BOOL HGNoObjectClass(id self, SEL cmd, id argument, Class viewClass) { HGAdDecision(self, cmd, NO); return NO; }
static BOOL HGYesObject(id self, SEL cmd, id argument) { HGAdDecision(self, cmd, YES); return YES; }
static id HGNoModel(id self, SEL cmd, id argument) { HGAdDecision(self, cmd, NO); return nil; }
static id HGNoModels(id self, SEL cmd, id data, id context) { HGAdDecision(self, cmd, NO); return nil; }
static id HGNoSidebarGameData(id self, SEL cmd) { HGAdDecision(self, cmd, NO); return nil; }
static id HGNoDirectGameModel(id self, SEL cmd, id data, NSInteger source, id host) {
    HGAdDecision(self, cmd, NO);
    return nil;
}
static void HGSkipVoid(id self, SEL cmd) { HGAdDecision(self, cmd, NO); }
static void HGSkipSurvey(id self, SEL cmd, NSInteger style, id videoID) { HGAdDecision(self, cmd, NO); }
static void HGSkipPendant(id self, SEL cmd, id target) { (void)target; HGAdDecision(self, cmd, NO); }
static UIView *HGNoHitTest(id self, SEL cmd, CGPoint point, UIEvent *event) {
    (void)point; (void)event;
    HGAdDecision(self, cmd, NO);
    return nil;
}
static BOOL HGNoPointInside(id self, SEL cmd, CGPoint point, UIEvent *event) {
    (void)point; (void)event;
    HGAdDecision(self, cmd, NO);
    return NO;
}

static void HGHidePendantView(UIView *view) {
    if (!view) return;
    if (NSThread.isMainThread) {
        view.hidden = YES;
        view.alpha = 0.0;
        view.userInteractionEnabled = NO;
        return;
    }
    __weak UIView *weakView = view;
    dispatch_async(dispatch_get_main_queue(), ^{
        UIView *strongView = weakView;
        if (!strongView) return;
        strongView.hidden = YES;
        strongView.alpha = 0.0;
        strongView.userInteractionEnabled = NO;
    });
}

#define HG_DEFINE_PENDANT_VIEW_HOOKS(PREFIX) \
    static HGForwardingAdHook PREFIX##InitFrameHook; \
    static HGForwardingAdHook PREFIX##InitHook; \
    static HGForwardingAdHook PREFIX##UpdateHook; \
    static HGForwardingAdHook PREFIX##DidMoveHook; \
    static HGForwardingAdHook PREFIX##SetHiddenHook; \
    static HGForwardingAdHook PREFIX##SetAlphaHook; \
    __attribute__((ns_returns_retained)) \
    static UIView *PREFIX##InitFrame(UIView * __attribute__((ns_consumed)) self, SEL cmd, CGRect frame, id components) { \
        HGPendantInitFrameIMP original = (HGPendantInitFrameIMP)atomic_load_explicit( \
            &PREFIX##InitFrameHook.original, memory_order_acquire); \
        UIView *view = original(self, cmd, frame, components); \
        if (view) { HGHidePendantView(view); HGAdDecision(view, cmd, NO); } \
        return view; \
    } \
    __attribute__((ns_returns_retained)) \
    static UIView *PREFIX##Init(UIView * __attribute__((ns_consumed)) self, SEL cmd, id components) { \
        HGPendantInitIMP original = (HGPendantInitIMP)atomic_load_explicit( \
            &PREFIX##InitHook.original, memory_order_acquire); \
        UIView *view = original(self, cmd, components); \
        if (view) { HGHidePendantView(view); HGAdDecision(view, cmd, NO); } \
        return view; \
    } \
    static void PREFIX##Update(UIView *self, SEL cmd, id state) { \
        HGVoidObjectIMP original = (HGVoidObjectIMP)atomic_load_explicit( \
            &PREFIX##UpdateHook.original, memory_order_acquire); \
        if (original) original(self, cmd, state); \
        HGHidePendantView(self); \
    } \
    static void PREFIX##DidMove(UIView *self, SEL cmd) { \
        HGVoidIMP original = (HGVoidIMP)atomic_load_explicit( \
            &PREFIX##DidMoveHook.original, memory_order_acquire); \
        if (original) original(self, cmd); \
        HGHidePendantView(self); \
    } \
    static void PREFIX##SetHidden(UIView *self, SEL cmd, BOOL hidden) { \
        (void)hidden; \
        HGSetBoolIMP original = (HGSetBoolIMP)atomic_load_explicit( \
            &PREFIX##SetHiddenHook.original, memory_order_acquire); \
        if (original) original(self, cmd, YES); \
    } \
    static void PREFIX##SetAlpha(UIView *self, SEL cmd, CGFloat alpha) { \
        (void)alpha; \
        HGSetDoubleIMP original = (HGSetDoubleIMP)atomic_load_explicit( \
            &PREFIX##SetAlphaHook.original, memory_order_acquire); \
        if (original) original(self, cmd, 0.0); \
    }

HG_DEFINE_PENDANT_VIEW_HOOKS(HGCyberPendant)
HG_DEFINE_PENDANT_VIEW_HOOKS(HGLegacyPendant)

static BOOL HGBlocksVideoAdType(NSInteger adType) {
    return (adType == 0 && HGIsEnabled(HGFeed)) ||
        (adType == 1 && HGIsEnabled(HGPause)) ||
        (adType == 2 && HGIsEnabled(HGPatch));
}

static BOOL HGShouldRequestTypedAd(id self, SEL cmd, NSInteger scene, NSInteger adType) {
    if (HGBlocksVideoAdType(adType)) return NO;
    IMP original = atomic_load_explicit(&HGTypedAdRequestHook.original, memory_order_acquire);
    return ((BOOL (*)(id,SEL,NSInteger,NSInteger))original)(self,cmd,scene,adType);
}

typedef BOOL (*HGNewManagerDisableIMP)(id, SEL, NSInteger, NSString * __autoreleasing *);
static BOOL HGIsDisableNewAdRequest(id self, SEL cmd, NSInteger adType, NSString * __autoreleasing *reason) {
    if (HGBlocksVideoAdType(adType)) {
        if (reason) *reason = @"forbidPlayletAd";
        HGAdDecision(self, cmd, YES);
        return YES;
    }
    HGNewManagerDisableIMP original = (HGNewManagerDisableIMP)atomic_load_explicit(
        &HGNewManagerDisableHook.original, memory_order_acquire);
    return original ? original(self, cmd, adType, reason) : NO;
}

static BOOL HGIsEnableNewAd(id self, SEL cmd, NSInteger adType, NSString * __autoreleasing *reason) {
    if (HGBlocksVideoAdType(adType)) {
        if (reason) *reason = @"forbidPlayletAd";
        HGAdDecision(self, cmd, NO);
        return NO;
    }
    HGNewManagerDisableIMP original = (HGNewManagerDisableIMP)atomic_load_explicit(
        &HGNewManagerEnableHook.original, memory_order_acquire);
    return original ? original(self, cmd, adType, reason) : YES;
}

static void HGSetSidebarLayout(id self, SEL cmd, NSArray *layout) {
    // The 621 drawer uses the same component list for counting, sizing and building cells.
    NSString *gameComponent = @"SSMyUser621SideBarGameContainerCell";
    if ([layout isKindOfClass:NSArray.class] && [layout containsObject:gameComponent]) {
        NSMutableArray *filtered = [layout mutableCopy];
        [filtered removeObject:gameComponent];
        layout = filtered.copy;
        HGAdDecision(self, cmd, NO);
    }
    void (*original)(id, SEL, NSArray *) = (void (*)(id, SEL, NSArray *))atomic_load_explicit(
        &HGSidebarLayoutHook.original, memory_order_acquire);
    original(self, cmd, layout);
}

static void HGForwardPatchPresentation(id self, SEL cmd, id context, id seriesID, id videoID,
    double currentTime, void (^ready)(id), void (^remove)(void)) {
    static atomic_ulong calls;
    static _Atomic uint64_t nextLog;
    unsigned long count = atomic_fetch_add_explicit(&calls, 1, memory_order_relaxed) + 1;
    if (HGEnhancedDiagnostics() ? HGDiagnosticSample(&nextLog) : (count & (count - 1)) == 0) {
        HGLog(@"patch.presentation", @{@"rule": @16, @"action": @"forwarded",
            @"hasReady": @(ready != nil), @"hasRemove": @(remove != nil),
            @"mainThread": @(NSThread.isMainThread), @"count": @(count)});
    }
    // The R3 log does not establish the freeze's root cause or the callback
    // contract of every declined presentation. Keep the host's lifecycle,
    // callback identities and scheduling intact instead of synthesizing ready(nil).
    // The separate shouldSkipPatchAdWithContext: decision gate stays installed.
    HGPatchPresentationIMP original = (HGPatchPresentationIMP)atomic_load_explicit(
        &HGPatchPresentationHook.original, memory_order_acquire);
    original(self, cmd, context, seriesID, videoID, currentTime, ready, remove);
}

static IMP HGInstallForwardingAdHook(Class target, SEL selector, const char *encoding,
        IMP replacement, HGForwardingAdHook *hook) {
    @synchronized (target) {
        // Seed a distinct, ABI-checked original before publishing the wrapper:
        // another thread may enter as soon as class_replaceMethod returns.
        // Never reseed from a later interposer, which may itself call our wrapper.
        if (!hook->installed) {
            Method method = class_getInstanceMethod(target, selector);
            const char *actual = method ? method_getTypeEncoding(method) : NULL;
            IMP candidate = method ? method_getImplementation(method) : NULL;
            if (actual && strcmp(actual, encoding) == 0 && candidate &&
                    candidate != replacement) {
                atomic_store_explicit(&hook->original, candidate, memory_order_release);
            }
        }
        IMP original = HGInstallVerifiedHook(target, selector, encoding,
            replacement, @"ads");
        if (original && original != replacement) {
            // The verified installer returns this wrapper's saved original on
            // retries, including when another plugin has installed above it.
            atomic_store_explicit(&hook->original, original, memory_order_release);
            hook->installed = YES;
        }
        return original;
    }
}

static const HGGate HGGates[] = {
    {HGSplash, "SSReadingAdSplashService", "shouldShowSplashAd", "B16@0:8", (IMP)HGNo},
    {HGSplash, "SSReadingAdSplashService", "shouldShowSplashAtHotLaunch", "B16@0:8", (IMP)HGNo},
    {HGSplash, "SSReadingAdSplashService", "shouldShowSplashAdAtHotLaunchByThirdParty", "B16@0:8", (IMP)HGNo},
    {HGTopView, "SSBizVideoAdTopviewService", "topviewEnable", "B16@0:8", (IMP)HGNo},
    {HGTopView, "SSBizVideoAdTopviewService", "canShowTopView", "B16@0:8", (IMP)HGNo},
    {HGFeed, "SSBizVideoAdCommonAdClient", "shouldRequestShortVideoAd:", "B24@0:8@16", (IMP)HGNoObject},
    // The homepage declines both cached and fresh sponsored cards here, before
    // the insertion model can allocate a full-height page in the video list.
    {HGFeed, "BDADShortVideoCommonAdManager", "checkHomePageAdBasicReqRulesWithEpisodeIndex:", "B24@0:8q16", (IMP)HGNoEpisodeIndex},
    {HGFeed, "SSBizVideoAdCommonAdClient", "shouldDisableCurrentShortVideoFeedAdByBizRulesWithContext:", "B24@0:8@16", (IMP)HGYesObject},
    {HGFeed, "SSShortVideoMUnionAdService", "shouldDisableCurrentShortVideoFeedAdByBizRulesWithContext:", "B24@0:8@16", (IMP)HGYesObject},
    {HGFeed, "SSShortVideoAdService", "shouldDisableCurrentShortVideoFeedAdByBizRulesWithContext:", "B24@0:8@16", (IMP)HGYesObject},
    {HGComment, "SSShortVideoCommentAdService", "enableCommentAd", "B16@0:8", (IMP)HGNo, YES},
    {HGComment, "SSShortVideoCommentAdService", "enableShortVideoCommentAd:", "B24@0:8@16", (IMP)HGNoObject},
    {HGPause, "SSBizVideoPauseAdServiceImpl", "canShowPauseAd:videoDataModel:", "B32@0:8@16@24", (IMP)HGNoObjects},
    {HGPause, "SSBizVideoPauseAdManager", "shouldShowPauseAd", "B16@0:8", (IMP)HGNo},
    {HGPause, "SSBizVideoPauseAdManager", "shouldRequestPauseAdData", "B16@0:8", (IMP)HGNo},
    {HGPatch, "SSBizVideoInVideoPatchAdServiceImp", "canShowAd", "B16@0:8", (IMP)HGNo},
    {HGPatch, "SSBizVideoPatchAdService", "shouldSkipPatchAdWithContext:", "B24@0:8@16", (IMP)HGYesObject},
    {HGPatch, "SSBizVideoPatchAdService", "showPatchAdViewWithContext:seriesId:vId:currentTime:patchAdViewReadyBlock:removeBlock:", "v64@0:8@16@24@32d40@?48@?56", (IMP)HGForwardPatchPresentation},
    {HGEcommerce, "SSStartUpEcomQCPXPopupOperation", "shouldDisplay:viewClass:", "B32@0:8@16#24", (IMP)HGNoObjectClass},
    {HGMarketing, "SSBizMonetizationAdPopupOperation", "checkCanShowPopup", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareRedPacketPopupAdapter", "couldShowRedPacket", "B16@0:8", (IMP)HGNo},
    {HGBookstoreAd, "SSBizAdBookShopBannerMaterialService", "canShowBottomView", "B16@0:8", (IMP)HGNo},
    {HGCouponPendant, "SSECommBookCouponPendantManager", "shouldShowPendant", "B16@0:8", (IMP)HGNo},
    {HGMiniGamePendant, "SSBookStorePendantManager", "canShowMiniGamePendantView", "B16@0:8", (IMP)HGNo},
    {HGMiniGamePendant, "SSBookStoreMiniGamePendantView", "addPendantViewInView:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGWelfareGuide, "SSWelfareTabGuideTipManager", "couldShowBubble", "B16@0:8", (IMP)HGNo},
    {HGSurvey, "SSShortVideoSatisfactionSurveyManager", "showSurveyWithStyle:videoId:", "v32@0:8q16@24", (IMP)HGSkipSurvey},
    {HGSurvey, "SSShortVideoSatisfactionSurveyManager", "tryShowSingleVideoSurveyIfNeededWithVideoId:", "B24@0:8@16", (IMP)HGNoObject},
    {HGSurvey, "SSShortVideoSatisfactionSurveyManager", "tryShowInnerFlowQuickSlideSurveyIfNeededWithVideoId:", "B24@0:8@16", (IMP)HGNoObject},
    {HGSurvey, "SSShortVideoSatisfactionSurveyManager", "tryShowInnerFlowDetailReturnSurveyIfNeededWithVideoId:", "B24@0:8@16", (IMP)HGNoObject},
    {HGSurvey, "SSShortVideoSatisfactionSurveyManager", "tryShowPeriodSkipSurveyIfNeededWithVideoId:", "B24@0:8@16", (IMP)HGNoObject},
    {HGSurvey, "SSShortVideoSatisfactionSurveyManager", "tryShowContinueSkipSurveyIfNeededWithVideoId:", "B24@0:8@16", (IMP)HGNoObject},
    {HGSurvey, "SSShortVideoSatisfactionSurveyManager", "tryRestoreReadingItemSurveyIfNeededWithVideoId:", "B24@0:8@16", (IMP)HGNoObject},
    // 7.4.3.33 has separate commerce/live insertion paths outside the ad client.
    // Both factory callers explicitly accept nil before adding to the feed.
    // Keep rules appended so diagnostic IDs of shipped rules remain stable.
    {HGFeed, "SSBizVideoAdABTestHelper", "enableEcomForceCard", "B16@0:8", (IMP)HGNo, YES},
    {HGFeed, "SSShortVideoLiveService", "createFeedLiveInsertModelWithRoomModel:", "@24@0:8@16", (IMP)HGNoModel},
    {HGFeed, "SSShortVideoRecommendOutterListDataSource", "liveFeedDataModelWithCellViewData:", "@24@0:8@16", (IMP)HGNoModel},
    {HGMarketing, "IESLiveUGBenefitCouponFragment", "shouldShowBalanceCouponPopup", "B16@0:8", (IMP)HGNo},
    {HGMarketing, "IESLiveUGBenefitCouponFragment", "shouldShowExpansionCouponPopup", "B16@0:8", (IMP)HGNo},
    {HGEcommerce, "SSCouponPopupFrequencyHelper", "canShowPopup:", "B24@0:8@16", (IMP)HGNoObject, YES},
    {HGPatch, "BDADBackPatchAdService", "shouldShowAdWithContext:", "B24@0:8@16", (IMP)HGNoObject},
    {HGPatch, "BDADBackPatchAdService", "shouldRequestAdWithPlaybackTime:duration:context:", "B40@0:8d16d24@32", (IMP)HGNoTimesObject},
    {HGPatch, "BDADPlotTouchAdService", "canShowPlotAdWithContext:", "B24@0:8@16", (IMP)HGNoObject},
    {HGPatch, "BDADPlotTouchAdService", "canRequestAdWithPlaybackTime:context:", "B32@0:8d16@24", (IMP)HGNoTimeObject},
    {HGPatch, "BDADShortVideoSideBarPatchSwitchComponent", "isAvailableWithCtx:", "B24@0:8@16", (IMP)HGNoObject},
    // Game feed cards and series-end game inserts are not the bookstore pendant.
    // The feed caller skips nil before append; series-end NO precedes preparation.
    {HGFeed, "SSVideoMiniGameService", "createFeedPageDataModelWithCellViewData:listVCContext:", "@32@0:8@16@24", (IMP)HGNoModels},
    {HGFeed, "SSBizVideoABTestHelper", "enableSeriesEndDirectGame", "B16@0:8", (IMP)HGNo, YES},
    // Both direct-game callers check nil before constructing or enqueueing a page.
    {HGFeed, "SSVideoMiniGameService", "createDirectGameContentModelWithCellViewData:source:host:", "@40@0:8@16q24@32", (IMP)HGNoDirectGameModel},
    {HGFeed, "SSShortVideoFeedDirectGameContentModel", "modelDidDisplay", "v16@0:8", (IMP)HGDirectGameDidDisplay},
    {HGFeed, "SSShortVideoFeedDirectGameContentView", "initWithFrame:", "@48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16", (IMP)HGDirectGameInit},
    {HGFeed, "SSNaturalAdManager", "tryInsertDataToSaaS:", "B24@0:8@16", (IMP)HGNaturalAdInsert},
    // Both feed drawers already omit the entire game section for these outcomes.
    {HGSidebarGameCenter, "SSVideoSeriesFeedSideBarViewController", "gameEntranceData", "@16@0:8", (IMP)HGNoSidebarGameData},
    {HGSidebarGameCenter, "SSVideoSeriesFeedSideBarV725ViewController", "showsGameSection", "B16@0:8", (IMP)HGNo},
    {HGSidebarGameCenter, "SSMyUser621SideBarViewController", "setComponentsLayout:", "v24@0:8@16", (IMP)HGSetSidebarLayout},
    // Both screenshot flows handle the search action's native declined path.
    // Screenshot sharing and manual image search use independent decisions.
    {HGScreenshotShopping, "SSBizVideoScanShoppingService", "enableVideoSearch", "B16@0:8", (IMP)HGNo},
    // 7.4.7+ request-strategy and manager gates stop feed, pause, and patch ad
    // network bursts before requests are dispatched.
    {HGFeed, "BDADShortVideoCommonAdManager", "shouldRequestShortVideoAd", "B16@0:8", (IMP)HGNo},
    {HGPause, "BDADShortVideoCommonAdManager", "shouldRequestPauseAd", "B16@0:8", (IMP)HGNo},
    {HGPatch, "BDADShortVideoCommonAdManager", "shouldRequestPatchAd", "B16@0:8", (IMP)HGNo},
    {HGFeed, "BDADShortVideoAdStrategyImp", "shouldRequestShortVideoAd:", "B24@0:8q16", (IMP)HGNoEpisodeIndex},
    {HGPause, "BDADShortVideoAdStrategyImp", "shouldRequestPauseAd:", "B24@0:8q16", (IMP)HGNoEpisodeIndex},
    {HGPatch, "BDADShortVideoAdStrategyImp", "shouldRequestPatchAd:", "B24@0:8q16", (IMP)HGNoEpisodeIndex},
    // Floating welfare red-packet / gold-coin countdown pendants (CyberStudio,
    // KMP, and legacy assemble views) on short-video, global, listen, and ecom pages.
    // All entry gates avoid completion-block methods and keep manual welfare tab
    // navigation and drama playback untouched.
    {HGRedPacket, "SSWelfareShortVideoPendantManager", "tryShowPendant", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfareShortVideoPendantManager", "showAfterHidingTemp", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfareShortVideoPendantManager", "addHoverView", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfareShortVideoPendantManager", "shouldUseKmpShortVideoPendant", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareShortVideoPendantManager", "triggerKmpPendantIfNeededWithAttachView:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGRedPacket, "SSWelfareShortVideoPendantManager", "isCommonCouldShowBubbleWithType:", "B24@0:8Q16", (IMP)HGNoUnsignedInteger},
    {HGRedPacket, "SSWelfareShortVideoPendantManager", "tryDisplayContinueShortVideoTaskEdgeBubble", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareShortVideoPendantManager", "tryDisplayRedPacketSplitEdgeBubble", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "tryShowPendant", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "showAfterHidingTemp", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "addHoverView", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "shouldUseKmpGlobalPendant", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "triggerKmpPendantIfNeededWithAttachView:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "isCommonCouldShowBubble", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "tryShowRedpackSplitLoginPendantGuideBubble", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "tryShowFirstSmallTakeCashPendantGuideBubble", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareGlobalPendantManager", "tryShowTreasureBoxPendantBubbleWithConfig:", "B24@0:8@16", (IMP)HGNoObject},
    {HGRedPacket, "SSWelfareListenPendantManager", "canShowPendantInVC:", "B24@0:8#16", (IMP)HGNoClass},
    {HGRedPacket, "SSWelfareListenPendantManager", "addHoverView", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfareListenPendantManager", "shouldUseKmpListenPendant", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareListenPendantManager", "triggerKmpPendantIfNeededWithAttachView:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGRedPacket, "SSWelfareGoldCoinPendantManager", "enableExecuteWithEnterFrom:", "B24@0:8@16", (IMP)HGNoObject},
    {HGRedPacket, "SSWelfareGoldCoinPendantManager", "tryShowEcomDetailPendant:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGRedPacket, "SSWelfareKmpPendantAdapter", "shouldRequestAnyKmpPendant", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareKmpPendantAdapter", "shouldUseKmpPendant:", "B24@0:8@16", (IMP)HGNoObject},
    {HGRedPacket, "SSWelfarePendant", "attachTo:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGRedPacket, "SSWelfarePendant", "appearWithAnimation", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfarePendant", "showPendantSubViewsIfNeed", "v16@0:8", (IMP)HGSkipVoid},
    {HGRedPacket, "SSWelfarePendant", "showEdgeBubbleWithConfig:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGRedPacket, "SSWelfarePendant", "showTipsWithConfig:", "v24@0:8@16", (IMP)HGSkipPendant},
    // View-level fallback scoped strictly to Hongguo's welfare pendant assemble
    // views (SSCyberStudioPendantAssembleView verified live in 7.4.7.32 logs).
    {HGRedPacket, "SSCyberStudioPendantAssembleView", "initWithFrame:andComponets:", "@56@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16@48", (IMP)HGCyberPendantInitFrame, NO, &HGCyberPendantInitFrameHook},
    {HGRedPacket, "SSCyberStudioPendantAssembleView", "initWithComponets:", "@24@0:8@16", (IMP)HGCyberPendantInit, NO, &HGCyberPendantInitHook},
    {HGRedPacket, "SSCyberStudioPendantAssembleView", "updateWithState:", "v24@0:8@16", (IMP)HGCyberPendantUpdate, NO, &HGCyberPendantUpdateHook},
    {HGRedPacket, "SSCyberStudioPendantAssembleView", "didMoveToSuperview", "v16@0:8", (IMP)HGCyberPendantDidMove, NO, &HGCyberPendantDidMoveHook},
    {HGRedPacket, "SSCyberStudioPendantAssembleView", "setHidden:", "v20@0:8B16", (IMP)HGCyberPendantSetHidden, NO, &HGCyberPendantSetHiddenHook},
    {HGRedPacket, "SSCyberStudioPendantAssembleView", "setAlpha:", "v24@0:8d16", (IMP)HGCyberPendantSetAlpha, NO, &HGCyberPendantSetAlphaHook},
    {HGRedPacket, "SSCyberStudioPendantAssembleView", "hitTest:withEvent:", "@40@0:8{CGPoint=dd}16@32", (IMP)HGNoHitTest},
    {HGRedPacket, "SSCyberStudioPendantAssembleView", "pointInside:withEvent:", "B40@0:8{CGPoint=dd}16@32", (IMP)HGNoPointInside},
    {HGRedPacket, "SSPendantAssembleView", "initWithFrame:andComponets:", "@56@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16@48", (IMP)HGLegacyPendantInitFrame, NO, &HGLegacyPendantInitFrameHook},
    {HGRedPacket, "SSPendantAssembleView", "initWithComponets:", "@24@0:8@16", (IMP)HGLegacyPendantInit, NO, &HGLegacyPendantInitHook},
    {HGRedPacket, "SSPendantAssembleView", "updateWithState:", "v24@0:8@16", (IMP)HGLegacyPendantUpdate, NO, &HGLegacyPendantUpdateHook},
    {HGRedPacket, "SSPendantAssembleView", "didMoveToSuperview", "v16@0:8", (IMP)HGLegacyPendantDidMove, NO, &HGLegacyPendantDidMoveHook},
    {HGRedPacket, "SSPendantAssembleView", "setHidden:", "v20@0:8B16", (IMP)HGLegacyPendantSetHidden, NO, &HGLegacyPendantSetHiddenHook},
    {HGRedPacket, "SSPendantAssembleView", "setAlpha:", "v24@0:8d16", (IMP)HGLegacyPendantSetAlpha, NO, &HGLegacyPendantSetAlphaHook},
    {HGRedPacket, "SSPendantAssembleView", "hitTest:withEvent:", "@40@0:8{CGPoint=dd}16@32", (IMP)HGNoHitTest},
    {HGRedPacket, "SSPendantAssembleView", "pointInside:withEvent:", "B40@0:8{CGPoint=dd}16@32", (IMP)HGNoPointInside},
    // Additional welfare red-packet / reach / sign-in / ice-breaker popup gates
    // that bypass SSWelfareRedPacketPopupAdapter -couldShowRedPacket on 7.4.7+.
    // Every gate below is a pure boolean decision or callback-free trigger.
    {HGRedPacket, "SSWelfareRedPacketPopupAdapter", "shouldForceShow:", "B24@0:8@16", (IMP)HGNoObject},
    {HGRedPacket, "SSWelfareForcePopupBigRedPacketKmpBridgeImp", "popupBigRedPacketForceTaskKey:", "B24@0:8@16", (IMP)HGNoObject},
    {HGRedPacket, "SSWelfarePopupReachAdapter", "couldShowPopup", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfarePopupReachAdapter", "fireTopVCPopupEvent:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGRedPacket, "SSWelfarePopupReachAdapter", "triggerScenePopup:", "v24@0:8@16", (IMP)HGSkipPendant},
    {HGRedPacket, "SSWelfareDailySignInPopupManager", "couldDailySignInPopupShow", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareKMPIcePopupService", "shouldShowIcePopupWithKey:position:", "B32@0:8@16@24", (IMP)HGNoObjects},
    {HGRedPacket, "SSWelfareLoginOptHalfScreenPopupManager", "tryShowLoginOptHalfScreenPopup", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareShortVideoCollectTaskPopupHandler", "tryShowCollectTaskRemindPopup", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareExitWPageLocatePopupResourceHandler", "canDisplayExitWalfarePageLocatePopup", "B16@0:8", (IMP)HGNo},
    {HGRedPacket, "SSWelfareExitWPageLocatePopupResourceHandler", "canDisplayExitWalfarePageLocatePopup:", "B24@0:8q16", (IMP)HGNoEpisodeIndex},
    {HGRedPacket, "SSWelfareExitWPageLocatePopupResourceHandler", "canShowExitWPageLocatePopup:", "B24@0:8q16", (IMP)HGNoEpisodeIndex},
    {HGMarketing, "SSBookMallLynxMarketingPopupContext", "validationFailureReason", "@16@0:8", (IMP)HGDeclineTheaterMarketing},
    // 7.5.1 keeps the adapter even though the MUnion service is gone.
    {HGFeed, "SSShortVideoAdapterService", "shouldDisableCurrentShortVideoFeedAdByBizRulesWithContext:", "B24@0:8@16", (IMP)HGYesObject},
    {HGFeed, "SSBizVideoAdCommonAdClient", "canDisableInsertAdInShortVideoWithVCContext:", "B24@0:8@16", (IMP)HGYesObject},
    {HGFeed, "SSBizVideoAdCommonAdClient", "canDisableInsertAdInMiddleVideoWithVCContext:", "B24@0:8@16", (IMP)HGYesObject},
    {HGFeed, "BDADShortVideoContainerPropAccessor", "shouldSkipCopyPortraitAdsOnEnterLandscapeWithContext:", "B24@0:8@16", (IMP)HGYesObject, YES},
};

enum {
    HGGateCount = sizeof(HGGates) / sizeof(HGGates[0]),
    HGGateBucketMask = 255
};

static inline NSUInteger HGGateSelectorBucket(SEL sel) {
    const unsigned char *s = (const unsigned char *)sel_getName(sel);
    if (!s) return 0;
    uint32_t h = 2166136261u;
    while (*s) {
        h ^= (uint32_t)(*s++);
        h *= 16777619u;
    }
    return (NSUInteger)(h & HGGateBucketMask);
}

static void HGAdDecision(id object, SEL selector, BOOL result) {
    if (!selector || !object) return;
    static atomic_ulong counts[HGGateCount];
    static _Atomic uint64_t nextLog[HGGateCount];
    static _Atomic Class classCache[HGGateCount];
    static SEL selectorTable[HGGateCount];
    static int16_t bucketHead[HGGateBucketMask + 1];
    static int16_t nextGate[HGGateCount];
    static dispatch_once_t indexOnce;
    dispatch_once(&indexOnce, ^{
        for (NSUInteger b = 0; b <= HGGateBucketMask; b++) bucketHead[b] = -1;
        // Insert in reverse index order so bucket chains traverse in ascending
        // 0..HGGateCount-1 rule precedence, matching the original table order in O(1).
        for (NSInteger i = (NSInteger)HGGateCount - 1; i >= 0; i--) {
            SEL sel = sel_registerName(HGGates[i].selector);
            selectorTable[i] = sel;
            NSUInteger bucket = HGGateSelectorBucket(sel);
            nextGate[i] = bucketHead[bucket];
            bucketHead[bucket] = (int16_t)i;
        }
    });
    NSUInteger bucket = HGGateSelectorBucket(selector);
    for (int16_t idx = bucketHead[bucket]; idx >= 0; idx = nextGate[idx]) {
        if (selectorTable[idx] != selector) continue;
        const HGGate *gate = &HGGates[idx];
        Class type = atomic_load_explicit(&classCache[idx], memory_order_relaxed);
        if (!type) {
            type = objc_lookUpClass(gate->className);
            if (type) atomic_store_explicit(&classCache[idx], type, memory_order_relaxed);
        }
        if (!type || !(gate->classMethod ? [object isSubclassOfClass:type] : [object isKindOfClass:type])) continue;
        unsigned long count = atomic_fetch_add_explicit(&counts[idx], 1, memory_order_relaxed) + 1;
        // Log cumulative counts at a bounded cadence even in enhanced mode.
        if (HGEnhancedDiagnostics() ? HGDiagnosticSample(&nextLog[idx]) : (count & (count - 1)) == 0)
            HGLog(@"ad.decision", @{@"rule": @((NSUInteger)idx), @"class": @(gate->className),
                @"requestGate": @(strstr(gate->selector, "Request") != NULL),
                @"selector": @(gate->selector), @"count": @(count), @"returnOrSkip": @(result)});
        return;
    }
}

#include "SidebarGame.inc"

// Raw cards from both disk and the network reach this same outer-feed builder
// before it generates mixed-page models and their parallel video indexes.
@protocol HGKeywordFeedResult <NSObject>
- (BOOL)isSuccess;
- (BOOL)hasMore;
- (NSInteger)nextOffset;
- (id)cellViewData;
@end
@protocol HGKeywordFeedSource <NSObject>
- (BOOL)hasMore;
- (NSInteger)nextOffset;
- (NSInteger)nextLoadMoreCellId;
- (BOOL)canHandleVideoFeedCellViewData:(id)cell;
- (BOOL)isRecommendPeopleCellViewData:(id)cell;
- (void)updatePagingWithCellChangeResult:(id)result;
- (void)requestLoadMoreDataWithCellId:(NSInteger)cellId completion:(void (^)(id<HGKeywordFeedResult>))completion;
@end

static BOOL HGFeedTextHasKeyword(id text, NSArray<NSString *> *keywords) {
    if (![text isKindOfClass:NSString.class]) return NO;
    for (NSString *keyword in keywords)
        if ([text rangeOfString:keyword options:NSCaseInsensitiveSearch|NSWidthInsensitiveSearch].location!=NSNotFound) return YES;
    return NO;
}

static BOOL HGFeedTagsHaveKeyword(id tags, NSArray<NSString *> *keywords) {
    if (![tags isKindOfClass:NSArray.class]) return HGFeedTextHasKeyword(tags,keywords);
    for (id tag in tags) {
        if (HGFeedTextHasKeyword(tag,keywords) || HGFeedTextHasKeyword(HGReadObjectGetter(tag,"categoryName"),keywords) ||
            HGFeedTextHasKeyword(HGReadObjectGetter(tag,"text"),keywords) ||
            HGFeedTextHasKeyword(HGReadObjectGetter(tag,"name"),keywords) ||
            HGFeedTextHasKeyword(HGReadObjectGetter(tag,"title"),keywords)) return YES;
    }
    return NO;
}

static BOOL HGFeedValueIsNonEmptyId(id value) {
    if ([value isKindOfClass:NSString.class]) {
        NSString *s=(NSString *)value;
        return s.length>0 && ![s isEqualToString:@"0"];
    }
    if ([value isKindOfClass:NSNumber.class]) return [(NSNumber *)value longLongValue]>0;
    return NO;
}

static BOOL HGFeedBoolGetter(id object, const char *name) {
    if (!object) return NO;
    SEL sel=sel_registerName(name);
    Method m=class_getInstanceMethod(object_getClass(object),sel);
    const char *enc=m ? method_getTypeEncoding(m) : NULL;
    if (!enc || (strcmp(enc,"B16@0:8") && strcmp(enc,"c16@0:8"))) return NO;
    return ((BOOL(*)(id,SEL))objc_msgSend)(object,sel);
}

static BOOL HGFeedIvarContainsAny(const char *ivarName, const char *const *tokens, NSUInteger count) {
    if (!ivarName || !ivarName[0]) return NO;
    NSString *lower=[@(ivarName) lowercaseString];
    for (NSUInteger i=0;i<count;i++)
        if ([lower containsString:@(tokens[i])]) return YES;
    return NO;
}

static BOOL HGFeedIsModelObject(id value) {
    return value && value!=NSNull.null && ![value isKindOfClass:NSString.class] &&
        ![value isKindOfClass:NSNumber.class] && ![value isKindOfClass:NSValue.class] &&
        ![value isKindOfClass:NSData.class] && ![value isKindOfClass:NSDate.class] &&
        ![value isKindOfClass:NSArray.class] && ![value isKindOfClass:NSDictionary.class] &&
        ![value isKindOfClass:NSSet.class] && ![value isKindOfClass:UIResponder.class];
}

static BOOL HGFeedCellMatchesKeywords(id root, NSArray<NSString *> *keywords, BOOL matchesAlbumBadge) {
    if (!HGFeedIsModelObject(root)) return NO;
    static const char *const textGetters[]={"title","subTitle","rawBookName","videoDesc","desc","authorNickname",
        "nickname","bookName","bookAbstract","author","albumName","albumTitle","mixName","seriesName","name",
        "text","content","reasonText","contentText","prefixText","leftText","tagText"};
    static const char *const tagGetters[]={"categoryList","recTags","tags","tagList","labelList"};
    static const char *const albumObjects[]={"albumInfo","albumData","albumModel","albumSeriesInfo","mixInfo",
        "mixStruct","ugcAlbumInfo","pugcAlbumInfo"};
    static const char *const albumIds[]={"albumId","albumName","albumTitle","mixId","mixName"};
    static const char *const albumFlags[]={"isAlbum","isAlbumSeries","isAlbumVideo","isMix","isMixVideo","isPugcAlbum"};
    static const char *const childGetters[]={"filterableSeriesVideoData","filterableEpisodeVideoData",
        "derivateVideoData","filterableDerivateVideoData","pugcVideoData","albumVideoData","videoData",
        "episodeVideoData","seriesVideoData","shortVideoModel","videoDataModel","bookData","seriesInfo",
        "albumInfo","albumData","albumModel","albumSeriesInfo","mixInfo","mixStruct","ugcAlbumInfo",
        "pugcAlbumInfo","distributionInfo","bottomDistributionInfo","bottomBarInfo","tagInfo"};
    static const char *const textIvarTokens[]={"title","name","desc","abstract","author","nick","text","reason","label","prefix"};
    static const char *const tagIvarTokens[]={"tag","category","label"};
    static const char *const albumIvarTokens[]={"album","mix"};
    static const char *const childIvarTokens[]={"video","episode","series","derivate","derivative","pugc","ugc","book","album","mix","distribution","bottom","tag"};

    NSMutableArray *queue=[NSMutableArray arrayWithObject:@[root,@0]];
    NSMutableSet *visited=[NSMutableSet setWithObject:[NSValue valueWithNonretainedObject:root]];
    for (NSUInteger q=0;q<queue.count && q<24;q++) {
        NSArray *entry=queue[q];
        id obj=entry[0];
        NSUInteger depth=[entry[1] unsignedIntegerValue];
        if (matchesAlbumBadge) {
            NSString *clsName=[NSStringFromClass(object_getClass(obj)) lowercaseString];
            if ([clsName containsString:@"album"] || [clsName containsString:@"mix"]) return YES;
            for (NSUInteger i=0;i<sizeof(albumFlags)/sizeof(albumFlags[0]);i++)
                if (HGFeedBoolGetter(obj,albumFlags[i])) return YES;
            for (NSUInteger i=0;i<sizeof(albumIds)/sizeof(albumIds[0]);i++)
                if (HGFeedValueIsNonEmptyId(HGReadObjectGetter(obj,albumIds[i]))) return YES;
            for (NSUInteger i=0;i<sizeof(albumObjects)/sizeof(albumObjects[0]);i++)
                if (HGFeedIsModelObject(HGReadObjectGetter(obj,albumObjects[i]))) return YES;
        }
        for (NSUInteger i=0;i<sizeof(textGetters)/sizeof(textGetters[0]);i++)
            if (HGFeedTextHasKeyword(HGReadObjectGetter(obj,textGetters[i]),keywords)) return YES;
        for (NSUInteger i=0;i<sizeof(tagGetters)/sizeof(tagGetters[0]);i++)
            if (HGFeedTagsHaveKeyword(HGReadObjectGetter(obj,tagGetters[i]),keywords)) return YES;

        void (^enqueue)(id)=^(id child) {
            if (depth>=3 || visited.count>=24 || !HGFeedIsModelObject(child)) return;
            NSValue *key=[NSValue valueWithNonretainedObject:child];
            if ([visited containsObject:key]) return;
            [visited addObject:key];
            [queue addObject:@[child,@(depth+1)]];
        };
        for (NSUInteger i=0;i<sizeof(childGetters)/sizeof(childGetters[0]);i++)
            enqueue(HGReadObjectGetter(obj,childGetters[i]));

        for (Class cls=object_getClass(obj);cls && cls!=NSObject.class;cls=class_getSuperclass(cls)) {
            unsigned int ivarCount=0;
            Ivar *ivars=class_copyIvarList(cls,&ivarCount);
            if (!ivars) continue;
            BOOL matched=NO;
            for (unsigned int i=0;i<ivarCount && i<96;i++) {
                const char *enc=ivar_getTypeEncoding(ivars[i]);
                if (!enc || enc[0]!='@') continue;
                const char *name=ivar_getName(ivars[i]);
                id val=object_getIvar(obj,ivars[i]);
                if (!val || val==NSNull.null) continue;
                if (matchesAlbumBadge && HGFeedIvarContainsAny(name,albumIvarTokens,2) &&
                    (HGFeedValueIsNonEmptyId(val) || HGFeedIsModelObject(val) ||
                     ([val isKindOfClass:NSDictionary.class] && [(NSDictionary *)val count]>0))) {
                    matched=YES;break;
                }
                if ([val isKindOfClass:NSString.class] &&
                    HGFeedIvarContainsAny(name,textIvarTokens,sizeof(textIvarTokens)/sizeof(textIvarTokens[0])) &&
                    HGFeedTextHasKeyword(val,keywords)) {
                    matched=YES;break;
                }
                if ([val isKindOfClass:NSArray.class] &&
                    HGFeedIvarContainsAny(name,tagIvarTokens,sizeof(tagIvarTokens)/sizeof(tagIvarTokens[0])) &&
                    HGFeedTagsHaveKeyword(val,keywords)) {
                    matched=YES;break;
                }
                if (HGFeedIsModelObject(val) &&
                    HGFeedIvarContainsAny(name,childIvarTokens,sizeof(childIvarTokens)/sizeof(childIvarTokens[0])))
                    enqueue(val);
            }
            free(ivars);
            if (matched) return YES;
        }
    }
    return NO;
}

static BOOL HGIsFilteredRecommendPeopleCell(id<HGKeywordFeedSource> source, id cell) {
    if (!cell || !HGAppearanceEnabled() || !HGAppearanceFlag(@"player.hideFollowRecommendUsers")) return NO;
    if (source && [source isRecommendPeopleCellViewData:cell]) return YES;
    NSString *clsName = NSStringFromClass(object_getClass(cell));
    return [clsName containsString:@"RecommendPeople"];
}

static BOOL HGStringContainsSurveyToken(NSString *text) {
    if (![text isKindOfClass:NSString.class] || !text.length) return NO;
    NSString *lower = text.lowercaseString;
    static NSArray<NSString *> *tokens;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        tokens = @[@"questionnaire", @"satisfactionsurvey", @"surveycard", @"surveydata",
            @"surveymodel", @"surveyinsert", @"emojifeedback", @"feedbacksurvey",
            @"feedbackcard", @"shortvideosurvey", @"videosurvey"];
    });
    for (NSString *token in tokens) {
        if ([lower containsString:token]) return YES;
    }
    return NO;
}

static BOOL HGValueIsPopulatedSurveyField(id value) {
    if (!value || value == NSNull.null) return NO;
    if ([value isKindOfClass:NSString.class]) return [(NSString *)value length] > 0;
    if ([value isKindOfClass:NSArray.class]) return [(NSArray *)value count] > 0;
    if ([value isKindOfClass:NSDictionary.class]) return [(NSDictionary *)value count] > 0;
    if ([value isKindOfClass:NSNumber.class]) return [(NSNumber *)value boolValue];
    return YES;
}

static BOOL HGIsFeedQuestionnaireModel(id root) {
    if (!root || !HGFeedIsModelObject(root)) return NO;
    static const char *const surveyBools[] = {"isQuestionnaire", "isSurvey", "isSurveyCard",
        "isSatisfactionSurvey", "isFeedSurvey"};
    static const char *const surveyObjects[] = {"questionnaireData", "questionnaireModel",
        "questionnaireInfo", "surveyData", "surveyModel", "surveyInfo",
        "satisfactionSurveyData", "satisfactionSurveyModel"};
    static const char *const typeGetters[] = {"cardType", "cellType", "bizType", "sceneType"};
    static const char *const childGetters[] = {"videoData", "shortVideoModel", "videoDataModel",
        "materielData", "insertModel", "insertData", "cardData", "extraInfoModel",
        "extraInfo", "businessData", "feedData", "insertView"};
    static const char *const surveyIvarTokens[] = {"questionnaire", "survey"};
    static const char *const childIvarTokens[] = {"questionnaire", "survey", "insert",
        "materiel", "card", "extra", "video", "feed", "data"};

    NSMutableArray *queue = [NSMutableArray arrayWithObject:@[root, @0]];
    NSMutableSet *visited = [NSMutableSet setWithObject:[NSValue valueWithNonretainedObject:root]];
    for (NSUInteger q = 0; q < queue.count && q < 24; q++) {
        NSArray *entry = queue[q];
        id obj = entry[0];
        NSUInteger depth = [entry[1] unsignedIntegerValue];
        if (HGStringContainsSurveyToken(NSStringFromClass(object_getClass(obj)))) return YES;

        Class objClass = object_getClass(obj);
        static const char *const classGetters[] = {"cellViewClass", "cellClass"};
        for (NSUInteger i = 0; i < sizeof(classGetters) / sizeof(classGetters[0]); i++) {
            SEL sel = sel_registerName(classGetters[i]);
            Method method = class_getInstanceMethod(objClass, sel);
            const char *enc = method ? method_getTypeEncoding(method) : NULL;
            if (!enc) continue;
            if (strcmp(enc, "#16@0:8") == 0) {
                Class cellCls = ((Class (*)(id, SEL))objc_msgSend)(obj, sel);
                if (cellCls && HGStringContainsSurveyToken(NSStringFromClass(cellCls))) return YES;
            } else if (strcmp(enc, "@16@0:8") == 0) {
                id cellClsObj = ((id (*)(id, SEL))objc_msgSend)(obj, sel);
                if ([cellClsObj isKindOfClass:NSString.class] && HGStringContainsSurveyToken((NSString *)cellClsObj)) return YES;
                if (cellClsObj && object_isClass(cellClsObj) && HGStringContainsSurveyToken(NSStringFromClass((Class)cellClsObj))) return YES;
            }
        }
        for (NSUInteger i = 0; i < sizeof(surveyBools) / sizeof(surveyBools[0]); i++) {
            if (HGFeedBoolGetter(obj, surveyBools[i])) return YES;
        }
        for (NSUInteger i = 0; i < sizeof(surveyObjects) / sizeof(surveyObjects[0]); i++) {
            if (HGValueIsPopulatedSurveyField(HGReadObjectGetter(obj, surveyObjects[i]))) return YES;
        }
        for (NSUInteger i = 0; i < sizeof(typeGetters) / sizeof(typeGetters[0]); i++) {
            id typeVal = HGReadObjectGetter(obj, typeGetters[i]);
            if ([typeVal isKindOfClass:NSString.class] && HGStringContainsSurveyToken((NSString *)typeVal)) return YES;
        }

        void (^enqueue)(id) = ^(id child) {
            if (depth >= 3 || visited.count >= 24 || !child) return;
            if ([child isKindOfClass:UIView.class]) {
                if (HGStringContainsSurveyToken(NSStringFromClass(object_getClass(child)))) {
                    [queue addObject:@[child, @(depth + 1)]];
                }
                return;
            }
            if (!HGFeedIsModelObject(child)) return;
            NSValue *key = [NSValue valueWithNonretainedObject:child];
            if ([visited containsObject:key]) return;
            [visited addObject:key];
            [queue addObject:@[child, @(depth + 1)]];
        };
        for (NSUInteger i = 0; i < sizeof(childGetters) / sizeof(childGetters[0]); i++) {
            enqueue(HGReadObjectGetter(obj, childGetters[i]));
        }

        for (Class cls = objClass; cls && cls != NSObject.class; cls = class_getSuperclass(cls)) {
            if ([cls isSubclassOfClass:UIResponder.class]) break;
            unsigned int ivarCount = 0;
            Ivar *ivars = class_copyIvarList(cls, &ivarCount);
            if (!ivars) continue;
            BOOL matched = NO;
            for (unsigned int i = 0; i < ivarCount && i < 96; i++) {
                const char *enc = ivar_getTypeEncoding(ivars[i]);
                if (!enc || enc[0] != '@') continue;
                const char *name = ivar_getName(ivars[i]);
                id val = object_getIvar(obj, ivars[i]);
                if (!val || val == NSNull.null) continue;
                if (HGFeedIvarContainsAny(name, surveyIvarTokens, sizeof(surveyIvarTokens) / sizeof(surveyIvarTokens[0])) &&
                        HGValueIsPopulatedSurveyField(val)) {
                    matched = YES;
                    break;
                }
                if (HGFeedIsModelObject(val) &&
                        HGFeedIvarContainsAny(name, childIvarTokens, sizeof(childIvarTokens) / sizeof(childIvarTokens[0]))) {
                    enqueue(val);
                }
            }
            free(ivars);
            if (matched) return YES;
        }
    }
    return NO;
}

static NSArray *HGFilterFeedPageForSource(id<HGKeywordFeedSource> source, NSArray *cells, NSArray<NSString *> *keywords) {
    if (![cells isKindOfClass:NSArray.class] || !cells.count) return cells;
    BOOL hideRecUsers = HGAppearanceEnabled() && HGAppearanceFlag(@"player.hideFollowRecommendUsers");
    BOOL hideSurvey = HGIsEnabled(HGSurvey);
    if (!keywords.count && !hideRecUsers && !hideSurvey) return cells;
    BOOL matchesAlbumBadge = keywords.count && HGFeedTextHasKeyword(@"合集",keywords);
    NSMutableIndexSet *hidden = nil;
    for (NSUInteger i = 0; i < cells.count; i++) {
        id cell = cells[i];
        BOOL drop = (hideRecUsers && HGIsFilteredRecommendPeopleCell(source, cell)) ||
            (hideSurvey && HGIsFeedQuestionnaireModel(cell)) ||
            (keywords.count && HGFeedCellMatchesKeywords(cell, keywords, matchesAlbumBadge));
        if (!drop) continue;
        if (!hidden) hidden = [NSMutableIndexSet indexSet];
        [hidden addIndex:i];
    }
    if (!hidden) return cells;
    NSMutableArray *kept = [cells mutableCopy];
    [kept removeObjectsAtIndexes:hidden];
    return kept;
}

typedef void (*HGKeywordFeedBuilder)(id, SEL, NSArray *, id, id);
static HGForwardingAdHook HGKeywordFeedHook;
@protocol HGKeywordFeedPage <NSObject>
- (BOOL)videoFeedRefreshing;
- (id)currentVideoFeedListDataSource;
- (void)commonRefreshPageWithReloadPage:(BOOL)reload clientReqType:(int)type withCallBack:(void (^)(void))callback;
@end
static NSHashTable<UIViewController<HGKeywordFeedPage> *> *HGKeywordFeedPages;
static NSUInteger HGKeywordRevision;
static char HGKeywordPageRevisionKey, HGKeywordPageVisibleKey, HGKeywordSourceRevisionKey, HGKeywordRefillPositionKey;
static char HGKeywordRefillStreakKey, HGKeywordRefillStreakStartKey, HGKeywordRefillSetRevisionKey;
static HGForwardingAdHook HGKeywordAppearHook, HGKeywordDisappearHook, HGKeywordFinishHook;

static void HGRefreshKeywordFeedIfNeeded(UIViewController<HGKeywordFeedPage> *page) {
    NSNumber *applied=objc_getAssociatedObject(page,&HGKeywordPageRevisionKey);
    if (!page.viewIfLoaded.window || ![objc_getAssociatedObject(page,&HGKeywordPageVisibleKey) boolValue] ||
        (applied && applied.unsignedIntegerValue==HGKeywordRevision) ||
        [page videoFeedRefreshing]) return;
    id source=[page currentVideoFeedListDataSource];
    if (![source isKindOfClass:objc_lookUpClass("SSShortVideoRecommendOutterListDataSource")]) return;
    objc_setAssociatedObject(page,&HGKeywordPageRevisionKey,@(HGKeywordRevision),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if(!applied) {
        NSNumber *buffered=objc_getAssociatedObject(source,&HGKeywordSourceRevisionKey);
        if(!buffered || buffered.unsignedIntegerValue==HGKeywordRevision)return;
    }
    // The container uses these same arguments to rebuild its existing feed
    // and publishes the new video and mixed-item indexes as one refresh.
    HGLog(@"feed.plugin-request",@{@"reason":@"filter-settings-refresh"});
    [page commonRefreshPageWithReloadPage:YES clientReqType:1 withCallBack:nil];
}
static void HGKeywordPageAppeared(UIViewController<HGKeywordFeedPage> *page, SEL cmd) {
    ((void(*)(id,SEL))atomic_load(&HGKeywordAppearHook.original))(page,cmd);
    if (!HGKeywordFeedPages) HGKeywordFeedPages=[NSHashTable weakObjectsHashTable];
    [HGKeywordFeedPages addObject:page];
    objc_setAssociatedObject(page,&HGKeywordPageVisibleKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    HGRefreshKeywordFeedIfNeeded(page);
}
static void HGKeywordPageDisappearing(id page, SEL cmd, NSUInteger reason) {
    objc_setAssociatedObject(page,&HGKeywordPageVisibleKey,@NO,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    ((void(*)(id,SEL,NSUInteger))atomic_load(&HGKeywordDisappearHook.original))(page,cmd,reason);
}
static void HGKeywordPageFinished(UIViewController<HGKeywordFeedPage> *page, SEL cmd, id context) {
    ((void(*)(id,SEL,id))atomic_load(&HGKeywordFinishHook.original))(page,cmd,context);
    HGRefreshKeywordFeedIfNeeded(page);
}

static void HGBuildKeywordFeedPage(id<HGKeywordFeedSource> source, SEL cmd, NSArray *cells, id beforeBuild, id completion) {
    HGKeywordFeedBuilder original=(HGKeywordFeedBuilder)atomic_load_explicit(&HGKeywordFeedHook.original,memory_order_acquire);
    objc_setAssociatedObject(source,&HGKeywordSourceRevisionKey,@(HGKeywordRevision),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    NSArray *kept=HGFilterFeedPageForSource(source,cells,HGVideoBlockedKeywords());
    if (kept==cells || kept.count || ![source hasMore]) {
        if (kept.count) {
            @synchronized(source) {
                objc_setAssociatedObject(source,&HGKeywordRefillStreakKey,@0,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
        }
        original(source,cmd,kept,beforeBuild,completion);
        return;
    }
    NSInteger offset=[source nextOffset], cellId=[source nextLoadMoreCellId];
    NSArray *position=@[@(offset),@(cellId)];
    BOOL skipRefill=NO;
    @synchronized(source) {
        NSNumber *setRev=objc_getAssociatedObject(source,&HGKeywordRefillSetRevisionKey);
        NSMutableSet *seen=objc_getAssociatedObject(source,&HGKeywordRefillPositionKey);
        if (![seen isKindOfClass:NSMutableSet.class] || !setRev || setRev.unsignedIntegerValue!=HGKeywordRevision) {
            seen=[NSMutableSet set];
            objc_setAssociatedObject(source,&HGKeywordRefillPositionKey,seen,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            objc_setAssociatedObject(source,&HGKeywordRefillSetRevisionKey,@(HGKeywordRevision),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            objc_setAssociatedObject(source,&HGKeywordRefillStreakKey,@0,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        CFAbsoluteTime now=CFAbsoluteTimeGetCurrent();
        NSNumber *streakStart=objc_getAssociatedObject(source,&HGKeywordRefillStreakStartKey);
        NSUInteger streak=[objc_getAssociatedObject(source,&HGKeywordRefillStreakKey) unsignedIntegerValue];
        if (!streakStart || now-streakStart.doubleValue>5.0) {
            streak=0;
            objc_setAssociatedObject(source,&HGKeywordRefillStreakStartKey,@(now),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        if ([seen containsObject:position] || streak>=4) {
            skipRefill=YES;
        } else {
            if (seen.count>=32) [seen removeAllObjects];
            [seen addObject:position];
            objc_setAssociatedObject(source,&HGKeywordRefillStreakKey,@(streak+1),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
    }
    if(skipRefill) {
        original(source,cmd,kept,beforeBuild,completion);
        return;
    }
    HGLog(@"feed.plugin-request",@{@"reason":@"filtered-page-refill"});
    [source requestLoadMoreDataWithCellId:cellId completion:^(id<HGKeywordFeedResult> result) {
        if (![result isKindOfClass:objc_lookUpClass("SSShortVideoRecommendOutterCellChangeResult")]) {
            // The 7.4.5 host also supplies alternate implementations of its load-more result protocol.
            Protocol *hostProtocol=objc_getProtocol("SSShortVideoRecommendOutterLoadMoreResultProtocol");
            if (!hostProtocol || ![result conformsToProtocol:hostProtocol]) {
                original(source,cmd,kept,beforeBuild,completion);
                return;
            }
        }
        id container=result.cellViewData;
        if (![result isSuccess] || [source nextOffset]!=offset || [source nextLoadMoreCellId]!=cellId ||
            !container || ![source canHandleVideoFeedCellViewData:container]) {
            original(source,cmd,kept,beforeBuild,completion);
            return;
        }
        NSArray *next=[source isRecommendPeopleCellViewData:container] ? @[container] : HGReadObjectGetter(container,"cellData");
        if (![next isKindOfClass:NSArray.class]) {
            original(source,cmd,kept,beforeBuild,completion);
            return;
        }
        NSInteger nextOffset=result.nextOffset;
        BOOL more=result.hasMore;
        if (more && nextOffset<offset) {
            original(source,cmd,kept,beforeBuild,completion);
            return;
        }
        [source updatePagingWithCellChangeResult:result];
        // One refill per native build. A second fully filtered page returns
        // through the host completion; subsequent paging belongs to the host.
        NSArray *filteredNext=HGFilterFeedPageForSource(source,next,HGVideoBlockedKeywords());
        if (filteredNext.count) {
            @synchronized(source) {
                objc_setAssociatedObject(source,&HGKeywordRefillStreakKey,@0,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
        }
        original(source,cmd,filteredNext,beforeBuild,completion);
    }];
}

static void HGInstallKeywordFeedFilter(void) {
    Class source=objc_lookUpClass("SSShortVideoRecommendOutterListDataSource");
    Class result=objc_lookUpClass("SSShortVideoRecommendOutterCellChangeResult");
    if (!HGAdMethodMatches(result,@selector(isSuccess),"B16@0:8") || !HGAdMethodMatches(result,@selector(hasMore),"B16@0:8") ||
        !HGAdMethodMatches(result,@selector(nextOffset),"q16@0:8") || !HGAdMethodMatches(result,@selector(cellViewData),"@16@0:8") ||
        !HGAdMethodMatches(source,@selector(hasMore),"B16@0:8") || !HGAdMethodMatches(source,@selector(nextOffset),"q16@0:8") ||
        !HGAdMethodMatches(source,@selector(nextLoadMoreCellId),"q16@0:8") ||
        !HGAdMethodMatches(source,@selector(canHandleVideoFeedCellViewData:),"B24@0:8@16") ||
        !HGAdMethodMatches(source,@selector(isRecommendPeopleCellViewData:),"B24@0:8@16") ||
        !HGAdMethodMatches(source,@selector(updatePagingWithCellChangeResult:),"v24@0:8@16") ||
        !HGAdMethodMatches(source,@selector(requestLoadMoreDataWithCellId:completion:),"v32@0:8q16@?24")) return;
    HGInstallForwardingAdHook(source,
        sel_registerName("reqVideoDataIfNeedWithCellViewDataArr:beforeBuild:completion:"),"v40@0:8@16@?24@?32",
        (IMP)HGBuildKeywordFeedPage,&HGKeywordFeedHook);
    Class page=objc_lookUpClass("SSVideoFeedContainerViewController");
    if (!HGKeywordFeedHook.installed || !HGAdMethodMatches(page,@selector(videoFeedRefreshing),"B16@0:8") ||
        !HGAdMethodMatches(page,@selector(currentVideoFeedListDataSource),"@16@0:8") ||
        !HGAdMethodMatches(page,@selector(commonRefreshPageWithReloadPage:clientReqType:withCallBack:),"v32@0:8B16i20@?24")) return;
    HGInstallForwardingAdHook(page,sel_registerName("feedHostDidAppear"),"v16@0:8",(IMP)HGKeywordPageAppeared,&HGKeywordAppearHook);
    HGInstallForwardingAdHook(page,sel_registerName("feedHostWillDisappearForReason:"),"v24@0:8Q16",(IMP)HGKeywordPageDisappearing,&HGKeywordDisappearHook);
    HGInstallForwardingAdHook(page,sel_registerName("videoListVCContextFinishRefreshingData:"),"v24@0:8@16",(IMP)HGKeywordPageFinished,&HGKeywordFinishHook);
    static dispatch_once_t once;
    dispatch_once(&once,^{
        [NSNotificationCenter.defaultCenter addObserverForName:HGVideoBlockedKeywordsDidChangeNotification
            object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) {
            HGKeywordRevision++;
            for (UIViewController<HGKeywordFeedPage> *page in HGKeywordFeedPages.allObjects)
                HGRefreshKeywordFeedIfNeeded(page);
        }];
    });
}

// The UUID copy into landscape uses insertItemArr: -> tryInsertModel:videoIndex:
// and never enters the single-item hooks. Filter before the host computes
// positions so a declined ad cannot leave an empty page or lock scrolling.
static void HGInstallHomepageAdModelFilter(void) {
    if (!HGNaturalAdDataClass) HGNaturalAdInsertSupported();
    Class adModel=objc_lookUpClass("SSBizVideoAdInsertMaterielData");
    SEL homepage=sel_registerName("isInShortVideoHomePage");
    if (!HGAdMethodMatches(adModel,homepage,"B16@0:8")) adModel=Nil;
    Class sdkModel=objc_lookUpClass("SSShortVideoInsertModel");
    if (!HGAdMethodMatches(sdkModel,sel_registerName("materielData"),"@16@0:8")) sdkModel=Nil;
    Class forceCard=objc_lookUpClass("SSEcomForceAdData");
    Class topView=objc_lookUpClass("SSBizVideoAdTopviewInsertMaterielData");
    Class uuidItem=objc_lookUpClass("SSShortVideoUUIDInsertItem");
    if (!HGAdMethodMatches(uuidItem,sel_registerName("insertModel"),"@16@0:8")) uuidItem=Nil;
    BOOL (^blocked)(id)=^BOOL(id model) {
        if (topView && [model isKindOfClass:topView]) return HGIsEnabled(HGTopView);
        if (HGIsEnabled(HGSurvey) && HGIsFeedQuestionnaireModel(model)) return YES;
        if (!HGIsEnabled(HGFeed)) return NO;
        if ((forceCard && [model isKindOfClass:forceCard]) || HGIsNaturalAd(model)) return YES;
        if (adModel && [model isKindOfClass:adModel]) return YES;
        return sdkModel && [model isKindOfClass:sdkModel] && HGReadObjectGetter(model,"materielData") != nil;
    };
    static BOOL installed[2][4];
    const char *owners[]={"FQVShortVideoListVCInsertComponent","FQVShortVideoListVCLandSpaceInsertComponent"};
    const char *selectors[]={"insertModel:videoDataModelUUID:","insertModel:videoIndex:isAfter:","insertModelArr:","insertItemArr:"};
    const char *encodings[]={"q32@0:8@16q24","q36@0:8@16q24B32","q24@0:8@16","q24@0:8@16"};
    for (NSUInteger c=0;c<2;c++) for (NSUInteger i=0;i<4;i++) {
        if (installed[c][i]) continue;
        Class owner=objc_lookUpClass(owners[c]);
        SEL sel=sel_registerName(selectors[i]);
        if (!HGAdMethodMatches(owner,sel,encodings[i])) continue;
        __block IMP original=class_getMethodImplementation(owner,sel);
        IMP hook;
        if (i>=2) hook=imp_implementationWithBlock(^NSInteger(id target,NSArray *batch) {
            if ([batch isKindOfClass:NSArray.class] && batch.count) {
                NSIndexSet *ads=[batch indexesOfObjectsPassingTest:^BOOL(id item, NSUInteger idx, BOOL *stop) {
                    id model=(i==3 && uuidItem && [item isKindOfClass:uuidItem]) ? HGReadObjectGetter(item,"insertModel") : item;
                    return blocked(model);
                }];
                // Native canInsertModel decline is 2. The landscape UUID
                // batch instead returns 4 when there is nothing to insert.
                if (ads.count==batch.count) return c==1 && i==3 ? 4 : 2;
                if (ads.count) {
                    NSMutableArray *kept=[batch mutableCopy];
                    [kept removeObjectsAtIndexes:ads];
                    batch=kept;
                }
            }
            return ((NSInteger(*)(id,SEL,id))original)(target,sel,batch);
        });
        else if (i==1) hook=imp_implementationWithBlock(^NSInteger(id target,id model,NSInteger index,BOOL after) {
            if (blocked(model)) return (NSInteger)2;
            return ((NSInteger(*)(id,SEL,id,NSInteger,BOOL))original)(target,sel,model,index,after);
        });
        else hook=imp_implementationWithBlock(^NSInteger(id target,id model,NSInteger uuid) {
            if (blocked(model)) return (NSInteger)2;
            return ((NSInteger(*)(id,SEL,id,NSInteger))original)(target,sel,model,uuid);
        });
        IMP prior=HGInstallVerifiedHook(owner,sel,encodings[i],hook,@"ads");
        if (prior) { original=prior; installed[c][i]=YES; }
        else imp_removeBlock(hook);
    }
}

static char HGCouponBubbleSuppressedKey;
static HGForwardingAdHook HGBubbleShouldDisplayHook;
static HGForwardingAdHook HGBubbleShowInQueueHook;
static HGForwardingAdHook HGBubbleShowWithContextHook;
static HGForwardingAdHook HGBubbleSetupConfigHook;
static HGForwardingAdHook HGBubbleDidMoveWindowHook;

static BOOL HGTextMatchesCouponBubblePrompt(NSString *text) {
    if (![text isKindOfClass:NSString.class] || !text.length) return NO;
    static NSArray<NSString *> *tokens;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        tokens = @[@"消费券", @"优惠券", @"代金券", @"神券", @"抵扣券",
            @"无门槛券", @"满减券", @"券待领取", @"元券", @"领券"];
    });
    for (NSString *token in tokens) {
        if ([text containsString:token]) return YES;
    }
    return NO;
}

static BOOL HGObjectHasCouponBubblePrompt(id obj, NSUInteger depth) {
    if (!obj || depth > 2) return NO;
    if ([obj isKindOfClass:NSString.class]) return HGTextMatchesCouponBubblePrompt((NSString *)obj);
    if ([obj isKindOfClass:NSAttributedString.class]) {
        return HGTextMatchesCouponBubblePrompt([(NSAttributedString *)obj string]);
    }
    static const char *const kGetters[] = {"text", "title", "content", "desc",
        "attributedText", "attributedString", "contentText", "bubbleText",
        "subTitle", "subtitle", "message", "contentLabel", "titleLabel",
        "label", "config", "bubbleConfig", "model", "data"};
    for (NSUInteger i = 0; i < sizeof(kGetters) / sizeof(kGetters[0]); i++) {
        id val = HGReadObjectGetter(obj, kGetters[i]);
        if (val && val != obj && HGObjectHasCouponBubblePrompt(val, depth + 1)) return YES;
    }
    if ([obj isKindOfClass:UIView.class]) {
        NSMutableArray<UIView *> *stack = [NSMutableArray arrayWithObject:(UIView *)obj];
        for (NSUInteger seen = 0; stack.count && seen < 32; seen++) {
            UIView *view = stack.lastObject;
            [stack removeLastObject];
            if ([view isKindOfClass:UILabel.class]) {
                UILabel *label = (UILabel *)view;
                if (HGTextMatchesCouponBubblePrompt(label.text) ||
                    HGTextMatchesCouponBubblePrompt(label.attributedText.string)) return YES;
            } else if ([view isKindOfClass:UIButton.class]) {
                UIButton *button = (UIButton *)view;
                if (HGTextMatchesCouponBubblePrompt(button.currentTitle) ||
                    HGTextMatchesCouponBubblePrompt(button.currentAttributedTitle.string)) return YES;
            }
            for (UIView *sub in view.subviews) [stack addObject:sub];
        }
    }
    return NO;
}

static void HGHiddenCouponBubbleView(id bubble) {
    if (![bubble isKindOfClass:UIView.class]) return;
    UIView *view = (UIView *)bubble;
    objc_setAssociatedObject(view, &HGCouponBubbleSuppressedKey, @YES, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    view.hidden = YES;
    view.alpha = 0.0;
    view.userInteractionEnabled = NO;
}

static BOOL HGBubbleShouldDisplay(id self, SEL cmd, id ctx) {
    if (HGIsEnabled(HGCouponBubble) &&
        (HGObjectHasCouponBubblePrompt(self, 0) || HGObjectHasCouponBubblePrompt(ctx, 0))) {
        HGHiddenCouponBubbleView(self);
        HGAdDecision(self, cmd, NO);
        return NO;
    }
    BOOL (*original)(id, SEL, id) = (BOOL (*)(id, SEL, id))atomic_load_explicit(
        &HGBubbleShouldDisplayHook.original, memory_order_acquire);
    return original ? original(self, cmd, ctx) : YES;
}

static void HGBubbleShowInGuideQueue(id self, SEL cmd, id queue) {
    if (HGIsEnabled(HGCouponBubble) &&
        (HGObjectHasCouponBubblePrompt(self, 0) || HGObjectHasCouponBubblePrompt(queue, 0))) {
        HGHiddenCouponBubbleView(self);
        HGAdDecision(self, cmd, NO);
        return;
    }
    void (*original)(id, SEL, id) = (void (*)(id, SEL, id))atomic_load_explicit(
        &HGBubbleShowInQueueHook.original, memory_order_acquire);
    if (original) original(self, cmd, queue);
}

static void HGBubbleShowWithContext(id self, SEL cmd, id ctx) {
    if (HGIsEnabled(HGCouponBubble) &&
        (HGObjectHasCouponBubblePrompt(self, 0) || HGObjectHasCouponBubblePrompt(ctx, 0))) {
        HGHiddenCouponBubbleView(self);
        HGAdDecision(self, cmd, NO);
        return;
    }
    void (*original)(id, SEL, id) = (void (*)(id, SEL, id))atomic_load_explicit(
        &HGBubbleShowWithContextHook.original, memory_order_acquire);
    if (original) original(self, cmd, ctx);
}

static void HGBubbleSetupWithConfig(id self, SEL cmd, id config) {
    void (*original)(id, SEL, id) = (void (*)(id, SEL, id))atomic_load_explicit(
        &HGBubbleSetupConfigHook.original, memory_order_acquire);
    if (original) original(self, cmd, config);
    if (HGIsEnabled(HGCouponBubble) &&
        (HGObjectHasCouponBubblePrompt(self, 0) || HGObjectHasCouponBubblePrompt(config, 0))) {
        HGHiddenCouponBubbleView(self);
        HGAdDecision(self, cmd, NO);
    } else if ([self isKindOfClass:UIView.class]) {
        objc_setAssociatedObject(self, &HGCouponBubbleSuppressedKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
}

static void HGBubbleDidMoveToWindow(id self, SEL cmd) {
    void (*original)(id, SEL) = (void (*)(id, SEL))atomic_load_explicit(
        &HGBubbleDidMoveWindowHook.original, memory_order_acquire);
    if (original) original(self, cmd);
    if (![self isKindOfClass:UIView.class] || ![(UIView *)self window]) return;
    if (HGIsEnabled(HGCouponBubble) &&
        (objc_getAssociatedObject(self, &HGCouponBubbleSuppressedKey) ||
         HGObjectHasCouponBubblePrompt(self, 0))) {
        HGHiddenCouponBubbleView(self);
        HGAdDecision(self, cmd, NO);
    }
}

// In 7.4.9 the insert service checks eligibility before downloading the image
// or creating the dialog. Only the snapshot and nonstandard ad paths are
// promotional. The book recommendation (6) and teen-mode prompt (8) share it.
static HGForwardingAdHook HGInsertEligibilityHook, HGInsertViewHook;
static BOOL HGCheckInsertMessage(id service, SEL cmd, id message, id page) {
    SEL type = sel_registerName("messageType");
    if (!HGAppearanceFlag(@"chrome.showTheaterPromotion") &&
        HGAdMethodMatches(object_getClass(message), type, "i16@0:8")) {
        int kind = ((int (*)(id, SEL))objc_msgSend)(message, type);
        if (kind == 2 || kind == 7) return NO;
    }
    BOOL (*original)(id, SEL, id, id) = (void *)atomic_load_explicit(&HGInsertEligibilityHook.original, memory_order_acquire);
    return original(service, cmd, message, page);
}

// The recorded 7.4.9.32 view can also be mounted without the Lynx context.
// Let the host close its own overlay, including the scrim and queue callbacks.
static void HGInsertViewMounted(UIView *view, SEL cmd) {
    HGVoidIMP original = (void *)atomic_load_explicit(&HGInsertViewHook.original, memory_order_acquire);
    original(view, cmd);
    UIView *dialog = view.superview;
    if (!view.window || ![dialog isKindOfClass:objc_lookUpClass("SSDialogView")] ||
        HGAppearanceFlag(@"chrome.showTheaterPromotion")) return;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (view.window && view.superview == dialog && !HGAppearanceFlag(@"chrome.showTheaterPromotion") &&
            ((id (*)(id, SEL))objc_msgSend)(view, sel_registerName("clickCloseAction")))
            ((void (*)(id, SEL))objc_msgSend)(view, sel_registerName("closeDidClciked"));
    });
}

static void HGInstallTheaterPromotionFilter(void) {
    Class service = objc_lookUpClass("SSInsertScreenRecommendService");
    SEL check = sel_registerName("checkMessage:shouldShowInVC:");
    if (HGAdMethodMatches(service, check, "B32@0:8@16@24"))
        HGInstallForwardingAdHook(service, check, "B32@0:8@16@24", (IMP)HGCheckInsertMessage, &HGInsertEligibilityHook);
    Class view = objc_lookUpClass("SSStartUpInsertScreenView");
    if ([view isSubclassOfClass:UIView.class] &&
        HGAdMethodMatches(view, sel_registerName("clickCloseAction"), "@?16@0:8") &&
        HGAdMethodMatches(view, sel_registerName("closeDidClciked"), "v16@0:8"))
        HGInstallForwardingAdHook(view, @selector(didMoveToWindow), "v16@0:8", (IMP)HGInsertViewMounted, &HGInsertViewHook);
}

static void HGInstallCouponBubbleFilter(void) {
    Class bubble = objc_lookUpClass("SSBubbleView");
    if (!bubble) return;
    static const struct {
        const char *selector;
        const char *encoding;
        IMP replacement;
        HGForwardingAdHook *hook;
    } hooks[] = {
        {"shouldDisplay:", "B24@0:8@16", (IMP)HGBubbleShouldDisplay, &HGBubbleShouldDisplayHook},
        {"showInGuideQueue:", "v24@0:8@16", (IMP)HGBubbleShowInGuideQueue, &HGBubbleShowInQueueHook},
        {"showWithContext:", "v24@0:8@16", (IMP)HGBubbleShowWithContext, &HGBubbleShowWithContextHook},
        {"setupWithConfig:", "v24@0:8@16", (IMP)HGBubbleSetupWithConfig, &HGBubbleSetupConfigHook},
        {"didMoveToWindow", "v16@0:8", (IMP)HGBubbleDidMoveToWindow, &HGBubbleDidMoveWindowHook},
    };
    for (NSUInteger i = 0; i < sizeof(hooks) / sizeof(hooks[0]); i++) {
        SEL sel = sel_registerName(hooks[i].selector);
        if (HGAdMethodMatches(bubble, sel, hooks[i].encoding)) {
            HGInstallForwardingAdHook(bubble, sel, hooks[i].encoding, hooks[i].replacement, hooks[i].hook);
        }
    }
}

static void HGInstallNewAdManagerRequestFilter(void) {
    Class strategy = objc_lookUpClass("BDADShortVideoAdStrategyImp");
    SEL typed = sel_registerName("shouldRequestShortVideoAd:adType:");
    if (HGAdMethodMatches(strategy, typed, "B32@0:8q16q24"))
        HGInstallForwardingAdHook(strategy, typed, "B32@0:8q16q24", (IMP)HGShouldRequestTypedAd, &HGTypedAdRequestHook);
    Class manager = objc_lookUpClass("BDADShortVideoNewManager");
    SEL disableSel = sel_registerName("isDisableRequestAd:reason:");
    if (HGAdMethodMatches(manager, disableSel, "B32@0:8q16^@24")) {
        HGInstallForwardingAdHook(manager, disableSel, "B32@0:8q16^@24",
            (IMP)HGIsDisableNewAdRequest, &HGNewManagerDisableHook);
    }
    SEL enableSel = sel_registerName("isEnableAd:reason:");
    if (HGAdMethodMatches(manager, enableSel, "B32@0:8q16^@24")) {
        HGInstallForwardingAdHook(manager, enableSel, "B32@0:8q16^@24",
            (IMP)HGIsEnableNewAd, &HGNewManagerEnableHook);
    }
}

void HGInstallAds(void) {
    HGInstallKeywordFeedFilter();
    HGInstallSidebarLists();
    HGInstallCouponBubbleFilter();
    HGInstallTheaterPromotionFilter();
    BOOL enabled[HGFeatureCount] = {NO};
    for (HGFeature feature = HGSplash; feature < HGFeatureCount; feature++) {
        enabled[feature] = HGIsEnabled(feature);
    }
    if (enabled[HGFeed] || enabled[HGSurvey] || enabled[HGTopView]) HGInstallHomepageAdModelFilter();
    if (enabled[HGFeed] || enabled[HGPause] || enabled[HGPatch]) HGInstallNewAdManagerRequestFilter();

    NSUInteger installed = 0;
    NSUInteger selected = 0;
    for (NSUInteger index = 0; index < sizeof(HGGates) / sizeof(HGGates[0]); index++) {
        const HGGate *gate = &HGGates[index];
        // Keep the older gate on hosts without the corresponding list getter.
        if (gate->feature==HGSidebarGameCenter) {
            BOOL handlesList=NO;
            for (NSUInteger j=0; j<sizeof(HGSidebarLists)/sizeof(*HGSidebarLists); j++) {
                const HGSidebarList *list=&HGSidebarLists[j];
                if (list->component && list->installed && !strcmp(list->owner,gate->className)) {handlesList=YES;break;}
            }
            if (handlesList) continue;
        }
        NSString *identifier = [NSString stringWithFormat:@"hook.ads.%@.%s.%s",
            gate->classMethod ? @"class" : @"instance", gate->className, gate->selector];
        if (!enabled[gate->feature]) {
            HGRecordCapability(identifier, @{@"module": @"ads", @"class": @(gate->className),
                @"selector": @(gate->selector), @"state": @"disabled", @"feature": @(gate->feature)});
            continue;
        }

        selected++;
        Class target = objc_lookUpClass(gate->className);
        if (gate->classMethod) {
            target = object_getClass(target);
        }
        if (!target) {
            HGRecordCapability(identifier, @{@"module": @"ads", @"class": @(gate->className),
                @"selector": @(gate->selector), @"state": @"missing-class",
                @"expected": @(gate->encoding), @"actual": @"missing", @"feature": @(gate->feature)});
            continue;
        }
        BOOL directGameDisplay = gate->replacement == (IMP)HGDirectGameDidDisplay;
        BOOL naturalAdInsert = gate->replacement == (IMP)HGNaturalAdInsert;
        SEL selector = sel_registerName(gate->selector);
        if (directGameDisplay && !HGDirectGameDisplaySupported(target)) {
            HGRecordCapability(identifier, @{@"module": @"ads", @"class": @(gate->className),
                @"selector": @(gate->selector), @"state": @"abi-mismatch",
                @"reason": @"direct-game host method ABI mismatch", @"feature": @(gate->feature)});
            HGLog(@"hook.skipped", @{@"class": @(gate->className), @"selector": @(gate->selector),
                @"reason": @"direct-game host method ABI mismatch"});
            continue;
        }
        if (naturalAdInsert && !HGNaturalAdInsertSupported()) {
            HGRecordCapability(identifier, @{@"module": @"ads", @"class": @(gate->className),
                @"selector": @(gate->selector), @"state": @"abi-mismatch",
                @"reason": @"natural ad data method ABI mismatch", @"feature": @(gate->feature)});
            HGLog(@"hook.skipped", @{@"class": @(gate->className), @"selector": @(gate->selector),
                @"reason": @"natural ad data method ABI mismatch"});
            continue;
        }
        HGForwardingAdHook *forwarding = gate->forwarding;
        if (!forwarding) {
            forwarding = gate->replacement == (IMP)HGForwardPatchPresentation ?
                &HGPatchPresentationHook : gate->replacement == (IMP)HGDirectGameInit ?
                &HGDirectGameInitHook : naturalAdInsert ? &HGNaturalAdInsertHook : NULL;
            if (gate->replacement == (IMP)HGSetSidebarLayout) forwarding = &HGSidebarLayoutHook;
        }
        IMP original = forwarding ?
            HGInstallForwardingAdHook(target, selector, gate->encoding, gate->replacement, forwarding) :
            HGInstallVerifiedHook(target, selector, gate->encoding, gate->replacement, @"ads");
        if (original) {
            if (directGameDisplay) HGOriginalDirectGameDidDisplay = (void (*)(id, SEL))original;
            if (class_getMethodImplementation(target, selector) == gate->replacement) installed++;
        } else {
            HGConsoleLog(@"[Honggo] 跳过不匹配的入口 %s %s", gate->className, gate->selector);
        }
    }

    HGRecordCapability(@"module.ads", @{@"module": @"ads",
        @"state": selected == 0 ? @"disabled" : installed == selected ? @"installed" : installed ? @"partial" : @"unavailable",
        @"selected": @(selected), @"installed": @(installed),
        @"reason": @"enabled advertisement rules install independently of appearance modules"});
    HGConsoleLog(@"[Honggo] 广告与营销入口 %lu/%lu", (unsigned long)installed, (unsigned long)selected);
}
