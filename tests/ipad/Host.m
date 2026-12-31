// Reuse the repository's controlled Objective-C host classes and real hook installation.
// This is a simulator fixture, not a copy of the host application.
#define main HGUnusedAppearanceMain
#import "../AppearanceIntegration.m"
#undef main

// Include hidden/clipped ancestors and missing presentation layers in each sample.
static CGFloat HGEdgeVisibility(UIView *view, UIWindow *window, CGRect *visible) {
    if(visible)*visible=CGRectZero;
    CALayer *layer=view.layer.presentationLayer;
    CALayer *root=window.layer.presentationLayer;
    if(!layer || !root || view.window!=window)return 0;
    CGRect rect=CGRectIntersection([layer convertRect:layer.bounds toLayer:root],root.bounds);
    CGFloat alpha=1;
    for(CALayer *p=layer;p;p=p.superlayer) {
        if(p.hidden)return 0;
        alpha*=p.opacity;
        if(p.masksToBounds)
            rect=CGRectIntersection(rect,[p convertRect:p.bounds toLayer:root]);
        if(CGRectIsEmpty(rect) || CGRectIsNull(rect))return 0;
        if(p==root || p.modelLayer==window.layer) {
            if(visible)*visible=rect;
            return alpha;
        }
    }
    return 0;
}

// Preserve normal delivery. Record only the synthetic simulator touch path.
static void HGEdgeTrace(NSString *message) {
    static NSFileHandle *file;
    if(!file) {
        NSURL *docs=[NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
        NSURL *url=[docs URLByAppendingPathComponent:@"edge-touch.txt"];
        [NSFileManager.defaultManager createFileAtPath:url.path contents:nil attributes:nil];
        file=[NSFileHandle fileHandleForWritingAtPath:url.path];
    }
    [file writeData:[[message stringByAppendingString:@"\n"] dataUsingEncoding:NSUTF8StringEncoding]];
}
@interface HGEdgeWindow : UIWindow @end
@implementation HGEdgeWindow
- (void)sendEvent:(UIEvent *)event {
    if(event.type==UIEventTypeTouches)for(UITouch *touch in event.allTouches) {
        CGPoint p=[touch locationInView:self];
        HGEdgeTrace([NSString stringWithFormat:@"touch %ld %.2f %.2f %@",(long)touch.phase,
            p.x,p.y,NSStringFromClass(touch.view.class)]);
    }
    [super sendEvent:event];
}
@end

@interface HGEdgeList : HGAPadRotationListFixture @end
@implementation HGEdgeList
- (UIRectEdge)preferredScreenEdgesDeferringSystemGestures { return UIRectEdgeRight; }
@end

@interface HGEdgeScene : UIResponder <UIWindowSceneDelegate,UIGestureRecognizerDelegate>
@property(nonatomic,strong) UIWindow *window;
@property(nonatomic,strong) HGAPadRotationListFixture *list;
@property(nonatomic,strong) FQVSplitSecondaryViewController *panel;
@property(nonatomic,strong) HGASplitTrayFixture *tray;
@property(nonatomic,strong) SSShortVideoBaseLeftContainerView *left;
@property(nonatomic,strong) UILabel *hot;
@property(nonatomic,strong) UILabel *hotExpand;
@property(nonatomic,strong) UILabel *status;
@property(nonatomic,strong) NSMutableDictionary *current;
@property(nonatomic,strong) NSURL *reportURL;
@property(nonatomic,strong) NSFileHandle *trace;
@property(nonatomic) CGFloat maxModelDrift, previousOffset;
@property(nonatomic) CGSize readySize;
@property(nonatomic) CGPoint touchStart;
@property(nonatomic) NSUInteger readyFrames, panelFrames;
@property(nonatomic) BOOL ready, unrelatedOK, disabledOK, finished;
@property(nonatomic,strong) NSMutableArray *records;
@property(nonatomic,strong) CADisplayLink *link;
@property(nonatomic) CGFloat fullWidth, maxDrift, maxOverlap, progress;
@property(nonatomic) NSUInteger frames, changes;
@property(nonatomic) BOOL opened, comments, sampling, returning, controlsOK;
@end

@implementation HGEdgeScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    checks=[NSMutableArray array];
    HGAppearanceReset();
    HGSetEnabled(HGGlass,YES);
    HGInstallAppearance();
    HGAppearanceApply(@{@"enabled":@YES,@"player.landscapeSplitMovesVideo":@NO},nil);
    self.records=[NSMutableArray array];
    NSURL *docs=[NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    self.reportURL=[docs URLByAppendingPathComponent:@"split.json"];
    NSURL *traceURL=[docs URLByAppendingPathComponent:@"frames.jsonl"];
    [NSFileManager.defaultManager createFileAtPath:traceURL.path contents:nil attributes:nil];
    self.trace=[NSFileHandle fileHandleForWritingAtPath:traceURL.path];
    self.window=[[HGEdgeWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.list=[HGEdgeList new];
    self.list.listPlayer=[HGAPadRotationPlayerFixture new];
    FQVShortVideoListVCUIComponent *ui=[FQVShortVideoListVCUIComponent new];
    ui.viewController=self.list;
    self.list.listPlayer.uiComponent=ui;
    self.window.rootViewController=self.list;
    [self.window makeKeyAndVisible];
    [self.list setNeedsUpdateOfScreenEdgesDeferringSystemGestures];
    self.status=[[UILabel alloc] initWithFrame:CGRectMake(60,50,300,50)];
    self.status.accessibilityIdentifier=@"result";
    self.status.text=@"waiting-landscape";
    [self.list.view addSubview:self.status];
    self.left=[[SSShortVideoBaseLeftContainerView alloc] initWithFrame:CGRectMake(60,450,400,48)];
    self.left.hasVisibleHotComment=YES;
    self.hot=[[UILabel alloc] initWithFrame:CGRectMake(0,0,130,44)];
    self.hot.text=@"热评  示例内容";
    [self.left addSubview:self.hot];
    self.hotExpand=[[UILabel alloc] initWithFrame:CGRectMake(130,0,70,44)];
    self.hotExpand.text=@"展开";
    [self.left addSubview:self.hotExpand];
    self.left.expandedLabel=[[UILabel alloc] initWithFrame:CGRectMake(130,0,70,44)];
    self.left.expandedLabel.text=@"展开";
    self.left.expandedLabel.alpha=0;
    [self.left addSubview:self.left.expandedLabel];
    [self.list.view addSubview:self.left];
    self.tray=[[HGASplitTrayFixture alloc] initWithFrame:CGRectMake(60,510,480,44)];
    self.tray.vcContext=self.list.listPlayer;
    self.tray.backgroundColor=UIColor.systemBlueColor;
    self.tray.layer.cornerRadius=22;
    [self.list.view addSubview:self.tray];
    // The host owns the outer 32pt. Its pan is emulated, the finger path is driven by XCUITest.
    UIPanGestureRecognizer *pan=[[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(drag:)];
    pan.delegate=self;
    [self.window addGestureRecognizer:pan];
    self.link=[CADisplayLink displayLinkWithTarget:self selector:@selector(sample:)];
    [self.link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    HGEdgeTrace(@"scene activated");
    [self saveReport];
}
- (void)saveReport {
    [self.current addEntriesFromDictionary:@{
        @"frames":@(self.frames),@"changes":@(self.changes),
        @"widthDrift":@(self.maxDrift),@"modelDrift":@(self.maxModelDrift),
        @"overlapAlpha":@(self.maxOverlap),@"panelFrames":@(self.panelFrames),
        @"controls":@(self.controlsOK),@"progress":@(self.progress)
    }];
    CGSize size=self.window.bounds.size;
    NSDictionary *report=@{
        @"runtime":UIDevice.currentDevice.systemVersion,
        @"width":@(size.width),@"height":@(size.height),
        @"ready":@(self.ready),@"finished":@(self.finished),
        @"unrelated":@(self.unrelatedOK),@"disabled":@(self.disabledOK),
        @"samples":self.records
    };
    NSData *data=[NSJSONSerialization dataWithJSONObject:report options:0 error:nil];
    if(![data writeToURL:self.reportURL atomically:YES])self.status.text=@"report-write-failed";
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture shouldReceiveTouch:(UITouch *)touch {
    self.touchStart=[touch locationInView:self.window];
    BOOL allowed=self.ready && !self.sampling && !self.returning && !self.finished &&
        (self.opened ? CGRectContainsPoint(self.panel.view.bounds,[touch locationInView:self.panel.view])
                     : self.touchStart.x>=self.window.bounds.size.width-32);
    HGEdgeTrace([NSString stringWithFormat:@"receive %.2f width %.2f open %d allowed %d",
        self.touchStart.x,self.window.bounds.size.width,self.opened,allowed]);
    return allowed;
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gesture {
    UIPanGestureRecognizer *pan=(UIPanGestureRecognizer *)gesture;
    CGPoint d=[pan translationInView:self.window], v=[pan velocityInView:self.window];
    CGPoint p=[pan locationInView:self.window];
    if(fabs(d.x)+fabs(d.y)<1)d=CGPointMake(p.x-self.touchStart.x,p.y-self.touchStart.y);
    if(fabs(d.x)+fabs(d.y)<1)d=v;
    BOOL allowed=fabs(d.x)>fabs(d.y) && (self.opened ? d.x>0 : d.x<0);
    HGEdgeTrace([NSString stringWithFormat:@"begin dx %.2f dy %.2f vx %.2f allowed %d",d.x,d.y,v.x,allowed]);
    return allowed;
}
- (void)mount:(UIViewController *)child {
    self.panel=[[FQVSplitSecondaryViewController alloc] initWithRootViewController:child];
    [self.list addChildViewController:self.panel];
    CGSize size=self.window.bounds.size;
    self.panel.view.frame=CGRectMake(size.width,0,390,size.height);
    self.panel.view.backgroundColor=UIColor.systemBackgroundColor;
    child.view.backgroundColor=UIColor.secondarySystemBackgroundColor;
    [self.list.view addSubview:self.panel.view];
    [self.panel didMoveToParentViewController:self.list];
    [self.panel beginAppearanceTransition:YES animated:NO];
    [self.panel endAppearanceTransition];
}
- (void)resize:(CGFloat)progress {
    self.progress=progress;
    CGSize size=self.window.bounds.size;
    CGFloat offset=390*progress;
    self.panel.view.frame=CGRectMake(size.width-offset,0,390,size.height);
    FQVShortVideoListVCUIComponent *ui=self.list.listPlayer.uiComponent;
    ui.landscapeOffsetX=offset;
    ui.nativeVideoSize=CGSizeMake(size.width-offset,size.height);
    CGFloat width=self.tray.bottomContainerViewWidth;
    self.controlsOK &= fabs(ui.videoSize.width-(size.width-offset))<0.5;
    self.maxModelDrift=MAX(self.maxModelDrift,fabs(width-self.fullWidth));
    self.tray.frame=CGRectMake(60,510,width,44);
    NSUInteger count=self.left.resizeCount;
    [UIView animateWithDuration:0.2 delay:0 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction
        animations:^{[self.left refreshLeftContainerViewLayoutForResizing];} completion:nil];
    self.controlsOK &= self.left.resizeCount==count+1 && self.left.expandedLabel.alpha==0;
    self.changes++;
}
- (void)sample:(CADisplayLink *)link {
    if(!self.ready) {
        CGSize size=self.window.bounds.size;
        BOOL landscape=self.window.isKeyWindow &&
            self.window.windowScene.activationState==UISceneActivationStateForegroundActive &&
            UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPad &&
            UIInterfaceOrientationIsLandscape(self.window.windowScene.interfaceOrientation) &&
            size.width>size.height && size.height>=600 &&
            fabs(self.list.view.bounds.size.width-size.width)<1 &&
            fabs(self.list.view.bounds.size.height-size.height)<1 &&
            self.tray.layer.presentationLayer && self.hot.layer.presentationLayer &&
            self.hotExpand.layer.presentationLayer;
        self.readyFrames=landscape && CGSizeEqualToSize(size,self.readySize) ? self.readyFrames+1 : 0;
        self.readySize=size;
        if(self.readyFrames>=3) {
            self.list.listPlayer.uiComponent.nativeVideoSize=size;
            self.fullWidth=self.tray.bottomContainerViewWidth;
            self.tray.frame=CGRectMake(60,510,self.fullWidth,44);
            self.ready=YES;
            self.status.text=@"ready";
            [self saveReport];
        }
        return;
    }
    if(!self.sampling)return;
    self.frames++;
    CALayer *tray=self.tray.layer.presentationLayer;
    CGFloat trayWidth=tray ? CGRectGetWidth(tray.bounds) : 0;
    CGFloat trayAlpha=HGEdgeVisibility(self.tray,self.window,NULL);
    if(tray)self.maxDrift=MAX(self.maxDrift,fabs(trayWidth-self.fullWidth));
    CGRect hotRect,expandRect,titleRect,panelRect;
    CGFloat hot=HGEdgeVisibility(self.hot,self.window,&hotRect);
    CGFloat expand=HGEdgeVisibility(self.hotExpand,self.window,&expandRect);
    CGFloat title=HGEdgeVisibility(self.left.expandedLabel,self.window,&titleRect);
    CGFloat overlap=CGRectIntersectsRect(titleRect,expandRect) ||
        CGRectIntersectsRect(titleRect,hotRect) ? title : 0;
    self.maxOverlap=MAX(self.maxOverlap,overlap);
    CGFloat panel=HGEdgeVisibility(self.panel.view,self.window,&panelRect);
    CGFloat child=HGEdgeVisibility(self.panel.topViewController.viewIfLoaded,self.window,NULL);
    CGFloat requested=390*self.progress;
    // Allow one transaction when first entering the screen.
    BOOL expected=MIN(requested,self.previousOffset)>1;
    BOOL lost=expected && (panel<0.95 || child<0.95 ||
        CGRectGetWidth(panelRect)<1 || CGRectGetHeight(panelRect)<self.window.bounds.size.height-1);
    if(expected)self.panelFrames++;
    self.previousOffset=requested;
    NSDictionary *frame=@{
        @"gesture":@(self.records.count),@"frame":@(self.frames),
        @"timestamp":@(link.timestamp),@"progress":@(self.progress),
        @"fullWidth":@(self.fullWidth),@"trayWidth":@(trayWidth),
        @"trayPresent":@(tray!=nil),@"trayAlpha":@(trayAlpha),
        @"hotAlpha":@(hot),@"expandAlpha":@(expand),
        @"titleAlpha":@(title),@"overlapAlpha":@(overlap),
        @"panelAlpha":@(panel),@"childAlpha":@(child),
        @"panelWidth":@(CGRectGetWidth(panelRect)),@"panelHeight":@(CGRectGetHeight(panelRect)),
        @"panelExpected":@(expected),@"panelLost":@(lost)
    };
    NSMutableData *line=[[NSJSONSerialization dataWithJSONObject:frame options:0 error:nil] mutableCopy];
    [line appendBytes:"\n" length:1];
    [self.trace writeData:line];
    if(self.frames==1 || self.frames%12==0)[self saveReport];
}
- (void)drag:(UIPanGestureRecognizer *)pan {
    if(self.returning)return;
    if(pan.state==UIGestureRecognizerStateBegan) {
        CGSize size=self.window.bounds.size;
        self.controlsOK=UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPad &&
            UIInterfaceOrientationIsLandscape(self.window.windowScene.interfaceOrientation) &&
            size.width>size.height && size.height>=600 && fabs(self.list.view.bounds.size.width-size.width)<1;
        self.sampling=YES;
        self.maxDrift=self.maxModelDrift=self.maxOverlap=0;
        self.panelFrames=self.frames=self.changes=0;
        self.previousOffset=self.opened ? 390 : 0;
        self.current=[@{
            @"panel":self.comments ? @"comment" : @"episodes",
            @"direction":self.opened ? @"close" : @"open",
            @"cancel":NSNull.null,@"complete":@NO
        } mutableCopy];
        [self.records addObject:self.current];
        self.status.text=[NSString stringWithFormat:@"drag-%lu",(unsigned long)self.records.count];
        [self saveReport];
        if(!self.opened) {
            self.list.listPlayer.uiComponent.nativeVideoSize=size;
            self.fullWidth=self.tray.bottomContainerViewWidth;
            [self mount:self.comments ? [FQCShortVideoCommentListViewController new] : [SSShortVideoIntroductionTabViewController new]];
        } else {
            [self.panel beginAppearanceTransition:NO animated:YES];
        }
    }
    if(!self.sampling)return;
    CGFloat dx=[pan translationInView:self.window].x;
    CGFloat distance=MAX(0,self.opened ? dx : -dx);
    CGFloat step=MIN(1,distance/390);
    [self resize:self.opened ? 1-step : step];
    if(pan.state!=UIGestureRecognizerStateEnded && pan.state!=UIGestureRecognizerStateCancelled)return;
    BOOL cancel=pan.state==UIGestureRecognizerStateCancelled || distance<170;
    BOOL target=cancel ? self.opened : !self.opened;
    self.current[@"cancel"]=@(cancel);
    self.current[@"distance"]=@(distance);
    self.current[@"systemCancelled"]=@(pan.state==UIGestureRecognizerStateCancelled);
    self.status.text=[NSString stringWithFormat:@"settle-%lu",(unsigned long)self.records.count];
    [self saveReport];
    self.returning=YES;
    [self settle:target cancel:cancel remaining:8];
}
- (void)settle:(BOOL)target cancel:(BOOL)cancel remaining:(int)n {
    if(n>0) {
        [self resize:self.progress+((CGFloat)target-self.progress)/n];
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,20*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
            [self settle:target cancel:cancel remaining:n-1];
        });
        return;
    }
    if(n==0) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,240*NSEC_PER_MSEC),
            dispatch_get_main_queue(),^{[self settle:target cancel:cancel remaining:-1];});
        return;
    }
    self.sampling=NO;
    NSUInteger count=self.left.resizeCount;
    self.left.titleHasExpanded=YES;
    [self.left refreshLeftContainerViewLayoutForResizing];
    self.controlsOK &= self.left.expandedLabel.alpha==1;
    self.left.titleHasExpanded=NO;
    self.left.hasVisibleHotComment=NO;
    [self.left refreshLeftContainerViewLayoutForResizing];
    self.controlsOK &= self.left.expandedLabel.alpha==1;
    self.left.hasVisibleHotComment=YES;
    [self.left refreshLeftContainerViewLayoutForResizing];
    self.controlsOK &= self.left.resizeCount==count+3 && self.left.expandedLabel.alpha==0;
    if(self.opened) {
        if(cancel)[self.panel beginAppearanceTransition:YES animated:YES];
        [self.panel endAppearanceTransition];
    }
    if(!target) {
        [self.panel willMoveToParentViewController:nil];
        [self.panel.view removeFromSuperview];
        [self.panel removeFromParentViewController];
        self.panel=nil;
        self.controlsOK &= fabs(self.tray.bottomContainerViewWidth-self.fullWidth)<0.5;
    }
    self.controlsOK &= fabs(self.progress-(CGFloat)target)<0.001 &&
        (target ? self.panel.view.window==self.window : self.panel==nil);
    self.current[@"complete"]=@YES;
    [self saveReport];
    self.current=nil;
    self.opened=target;
    if(self.records.count==4)self.comments=YES;
    if(self.records.count==8) {
        // An unrelated secondary and a disabled plugin must keep native tray sizing.
        CGSize size=self.window.bounds.size;
        FQVShortVideoListVCUIComponent *ui=self.list.listPlayer.uiComponent;
        [self mount:[UIViewController new]];
        [self resize:1];
        CGFloat native=self.fullWidth*(size.width-390)/size.width;
        BOOL untouched=fabs(self.tray.bottomContainerViewWidth-native)<0.5;
        HGAppearanceSet(@"enabled",@NO,nil);
        [self.panel setViewControllers:@[[SSShortVideoIntroductionTabViewController new]] animated:NO];
        BOOL disabled=fabs(self.tray.bottomContainerViewWidth-native)<0.5 && ui.landscapeOffsetX==390;
        self.unrelatedOK=untouched;
        self.disabledOK=disabled;
        self.finished=YES;
        [self.trace synchronizeFile];
        [self saveReport];
    }
    self.returning=NO;
    self.status.text=[NSString stringWithFormat:@"done-%lu",(unsigned long)self.records.count];
}
@end

@interface HGEdgeApp : UIResponder <UIApplicationDelegate> @end
@implementation HGEdgeApp
- (UISceneConfiguration *)application:(UIApplication *)app configurationForConnectingSceneSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    UISceneConfiguration *config=[[UISceneConfiguration alloc] initWithName:@"Split" sessionRole:session.role];
    config.delegateClass=HGEdgeScene.class;
    return config;
}
@end
int main(int argc,char **argv){@autoreleasepool{return UIApplicationMain(argc,argv,nil,NSStringFromClass(HGEdgeApp.class));}}
