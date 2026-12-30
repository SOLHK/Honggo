// Reuse the repository's controlled Objective-C host classes and real hook installation.
// This is a simulator fixture, not a copy of the host application.
#define main HGUnusedAppearanceMain
#import "../AppearanceIntegration.m"
#undef main

@interface HGEdgeScene : UIResponder <UIWindowSceneDelegate,UIGestureRecognizerDelegate>
@property(nonatomic,strong) UIWindow *window;
@property(nonatomic,strong) HGAPadRotationListFixture *list;
@property(nonatomic,strong) FQVSplitSecondaryViewController *panel;
@property(nonatomic,strong) HGASplitTrayFixture *tray;
@property(nonatomic,strong) SSShortVideoBaseLeftContainerView *left;
@property(nonatomic,strong) UILabel *hot;
@property(nonatomic,strong) UILabel *status;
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
    [NSFileManager.defaultManager removeItemAtURL:[docs URLByAppendingPathComponent:@"split.json"] error:nil];
    self.window=[[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.list=[HGAPadRotationListFixture new];
    self.list.listPlayer=[HGAPadRotationPlayerFixture new];
    FQVShortVideoListVCUIComponent *ui=[FQVShortVideoListVCUIComponent new];
    ui.viewController=self.list;
    self.list.listPlayer.uiComponent=ui;
    self.window.rootViewController=self.list;
    [self.window makeKeyAndVisible];
    self.status=[[UILabel alloc] initWithFrame:CGRectMake(60,50,300,50)];
    self.status.accessibilityIdentifier=@"result";
    self.status.text=@"ready";
    [self.list.view addSubview:self.status];
    self.left=[[SSShortVideoBaseLeftContainerView alloc] initWithFrame:CGRectMake(60,450,400,48)];
    self.left.hasVisibleHotComment=YES;
    self.hot=[[UILabel alloc] initWithFrame:CGRectMake(0,0,190,44)];
    self.hot.text=@"热评  示例内容  展开";
    [self.left addSubview:self.hot];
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
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture shouldReceiveTouch:(UITouch *)touch {
    return !self.sampling && [touch locationInView:self.window].x>=self.window.bounds.size.width-32;
}
- (void)mount:(UIViewController *)child {
    self.panel=[[FQVSplitSecondaryViewController alloc] initWithRootViewController:child];
    [self.list addChildViewController:self.panel];
    CGSize size=self.window.bounds.size;
    self.panel.view.frame=CGRectMake(size.width,0,390,size.height);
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
    self.maxDrift=MAX(self.maxDrift,fabs(width-self.fullWidth));
    self.tray.frame=CGRectMake(60,510,width,44);
    NSUInteger count=self.left.resizeCount;
    [UIView animateWithDuration:0.2 delay:0 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction
        animations:^{[self.left refreshLeftContainerViewLayoutForResizing];} completion:nil];
    self.controlsOK &= self.left.resizeCount==count+1 && self.left.expandedLabel.alpha==0;
    self.changes++;
}
- (void)sample:(CADisplayLink *)link {
    if(!self.sampling)return;
    CALayer *title=self.left.expandedLabel.layer.presentationLayer;
    CALayer *hot=self.hot.layer.presentationLayer;
    if(!title || !hot || hot.opacity<0.95 || self.left.hidden || self.left.alpha<0.95)return;
    self.frames++;
    self.maxOverlap=MAX(self.maxOverlap,title.opacity);
}
- (void)drag:(UIPanGestureRecognizer *)pan {
    if(self.returning)return;
    if(pan.state==UIGestureRecognizerStateBegan) {
        CGSize size=self.window.bounds.size;
        self.controlsOK=UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPad &&
            UIInterfaceOrientationIsLandscape(self.window.windowScene.interfaceOrientation) &&
            size.width>size.height && size.height>=600 && fabs(self.list.view.bounds.size.width-size.width)<1;
        self.sampling=YES;
        self.maxDrift=self.maxOverlap=self.frames=self.changes=0;
        if(!self.opened) {
            self.list.listPlayer.uiComponent.nativeVideoSize=size;
            self.fullWidth=self.tray.bottomContainerViewWidth;
            [self mount:self.comments ? [FQCShortVideoCommentListViewController new] : [SSShortVideoIntroductionTabViewController new]];
        } else {
            [self.panel beginAppearanceTransition:NO animated:YES];
        }
    }
    if(!self.sampling)return;
    CGFloat distance=MAX(0,-[pan translationInView:self.window].x);
    CGFloat step=MIN(1,distance/390);
    [self resize:self.opened ? 1-step : step];
    if(pan.state!=UIGestureRecognizerStateEnded && pan.state!=UIGestureRecognizerStateCancelled)return;
    BOOL cancel=pan.state==UIGestureRecognizerStateCancelled || distance<170;
    BOOL target=cancel ? self.opened : !self.opened;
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
    self.sampling=NO;
    self.left.titleHasExpanded=YES;
    [self.left refreshLeftContainerViewLayoutForResizing];
    self.controlsOK &= self.left.expandedLabel.alpha==1;
    self.left.titleHasExpanded=NO;
    self.left.hasVisibleHotComment=NO;
    [self.left refreshLeftContainerViewLayoutForResizing];
    self.controlsOK &= self.left.expandedLabel.alpha==1;
    self.left.hasVisibleHotComment=YES;
    [self.left refreshLeftContainerViewLayoutForResizing];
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
    [self.records addObject:@{@"panel":self.comments ? @"comment" : @"episodes",
        @"direction":self.opened ? @"close" : @"open", @"cancel":@(cancel),
        @"widthDrift":@(self.maxDrift),@"overlapAlpha":@(self.maxOverlap),
        @"frames":@(self.frames),@"changes":@(self.changes),@"controls":@(self.controlsOK)}];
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
        NSDictionary *report=@{@"samples":self.records,@"unrelated":@(untouched),@"disabled":@(disabled),
            @"runtime":UIDevice.currentDevice.systemVersion,@"width":@(size.width),@"height":@(size.height)};
        NSURL *dir=[NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
        [[NSJSONSerialization dataWithJSONObject:report options:0 error:nil]
            writeToURL:[dir URLByAppendingPathComponent:@"split.json"] atomically:YES];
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
