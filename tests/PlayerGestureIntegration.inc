@interface HGAGesturePlayerFixture : FQVShortVideoVPlayerControlView
@property(nonatomic,strong) UITapGestureRecognizer *singleTapGesture;
@property(nonatomic,strong) UIGestureRecognizer *doubleTapGesture;
@property(nonatomic,strong) UIPinchGestureRecognizer *pinch;
@property(nonatomic) BOOL isCleanMode;
@property(nonatomic) BOOL isSeriesType;
@property(nonatomic) NSUInteger cleanChanges;
@end
@implementation HGAGesturePlayerFixture
- (id)videoDataModel {return self;}
- (BOOL)enterCleanMode:(BOOL)enabled {self.cleanChanges++;self.isCleanMode=enabled;return YES;}
@end
@interface SSShortVideoAboveProgressViewManager : NSObject
@property(nonatomic,weak) id videoDataModel,currentPlayModel;
@property(nonatomic,weak) UIView *distributionView;
@property(nonatomic) BOOL isSeriesEntryVisible;
@property(nonatomic) NSUInteger opens;
- (void)configDistributionView:(id)config;
- (void)distributionViewDidClick;
@end
@implementation SSShortVideoAboveProgressViewManager
- (id)vcContext {return self;}
- (void)configDistributionView:(id)config {}
- (void)distributionViewDidClick {self.opens++;}
@end
@interface HGALandscapeEpisodePanFixture : UIPanGestureRecognizer
@property(nonatomic) UIGestureRecognizerState phase;
@property(nonatomic) CGPoint travel;
@property(nonatomic) CGPoint vel;
@end
@implementation HGALandscapeEpisodePanFixture
- (UIGestureRecognizerState)state {return self.phase;}
- (CGPoint)translationInView:(UIView *)view {return self.travel;}
- (CGPoint)velocityInView:(UIView *)view {return self.vel;}
@end
@interface HGAGestureCommentFixture : SSShortVideoRightInteractionCommentView
@property(nonatomic) NSUInteger opens;
@end
@implementation HGAGestureCommentFixture
- (id)delegate {return self;}
- (void)commentViewDidClick:(id)view {self.opens++;}
- (void)commentViewDidClicked {[self commentViewDidClick:self];}
@end
@interface HGAGestureTouchFixture : UITouch
@property(nonatomic,weak) UIView *hit;
@property(nonatomic) CGPoint point;
@end
@implementation HGAGestureTouchFixture
- (UIView *)view {return self.hit;}
- (CGPoint)locationInView:(UIView *)view {return self.point;}
@end
@interface HGAGesturePinchFixture : UIPinchGestureRecognizer
@property(nonatomic) UIGestureRecognizerState phase;
@end
@implementation HGAGesturePinchFixture
- (UIGestureRecognizerState)state {return self.phase;}
@end
@interface HGAGestureDoubleTapFixture : UITapGestureRecognizer @end
@implementation HGAGestureDoubleTapFixture
- (UIGestureRecognizerState)state {return UIGestureRecognizerStateEnded;}
@end
@interface FQVShortVideoBaseInfoView : UIView
@property(nonatomic,strong) UIView *leftContainer;
@property(nonatomic,strong) UIView *rightInteractionView;
@end
@implementation FQVShortVideoBaseInfoView @end
@protocol HGAGestureFixtureActions <UIGestureRecognizerDelegate>
- (void)pinched:(UIPinchGestureRecognizer *)pinch;
- (void)tapped:(UITapGestureRecognizer *)tap;
- (void)swipedLeft:(UIPanGestureRecognizer *)pan;
@end
static void HGACheckLandscapeEpisodeAndTray(void) {
    NSDictionary *saved=HGAppearanceValues();
    HGAppearanceApply(@{@"enabled":@YES,@"gestures.landscapeRightEpisode":@YES,@"player.disableEpisodeSwipe":@NO,@"fonts.enabled":@NO},nil);
    CGRect landscape=CGRectMake(0,0,1180,820),portrait=CGRectMake(0,0,820,1180);
    UIWindow *window=[[UIWindow alloc] initWithFrame:landscape];
    window.rootViewController=[UIViewController new];window.hidden=NO;window.bounds=landscape;
    UIScrollView *pager=[[UIScrollView alloc] initWithFrame:landscape];
    pager.contentSize=CGSizeMake(landscape.size.width*4,landscape.size.height);
    pager.contentOffset=CGPointMake(landscape.size.width*3,0);
    [window.rootViewController.view addSubview:pager];
    HGAGesturePlayerFixture *player=[[HGAGesturePlayerFixture alloc] initWithFrame:CGRectMake(landscape.size.width*3,0,landscape.size.width,landscape.size.height)];
    [pager addSubview:player];
    UIView *entry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(100,700,282,36)];
    [player addSubview:entry];
    SSShortVideoAboveProgressViewManager *manager=[SSShortVideoAboveProgressViewManager new];
    manager.videoDataModel=player;manager.currentPlayModel=player;manager.distributionView=entry;manager.isSeriesEntryVisible=YES;
    [manager configDistributionView:nil];HGAppearanceProcessView(player);
    UIPanGestureRecognizer *installed=nil;
    for(UIGestureRecognizer *gesture in player.gestureRecognizers)
        if([gesture.name isEqual:@"Honggo.LandscapeLeftEpisode"])installed=(id)gesture;
    __block id<HGAGestureFixtureActions> driver=(id)installed.delegate;
    HGALandscapeEpisodePanFixture *pan=[HGALandscapeEpisodePanFixture new];
    void (^swipe)(CGFloat,CGFloat)=^(CGFloat x,CGFloat y){
        pan.phase=UIGestureRecognizerStateBegan;[driver swipedLeft:pan];
        pan.travel=CGPointMake(x,y);pan.phase=UIGestureRecognizerStateEnded;[driver swipedLeft:pan];
    };
    swipe(84,4);swipe(-12,92);swipe(-20,2);swipe(-84,4);
    Check(installed && manager.opens==1,@"only a deliberate landscape left swipe opens the mounted native series entry");
    HGAGestureTouchFixture *touch=[HGAGestureTouchFixture new];
    touch.hit=player;touch.point=CGPointMake(600,360);
    [(NSObject *)driver setValue:pan forKey:@"landscapeEpisode"];
    BOOL receivesRightmost=[driver gestureRecognizer:pan shouldReceiveTouch:touch];
    BOOL blocksPagerAtRightmost=[driver gestureRecognizer:pan shouldBeRequiredToFailByGestureRecognizer:pager.panGestureRecognizer];
    pan.vel=CGPointMake(-260,10);pan.travel=CGPointMake(-20,1);
    BOOL beginsLeft=[driver gestureRecognizerShouldBegin:pan];
    pan.vel=CGPointMake(260,10);pan.travel=CGPointMake(20,1);
    BOOL beginsRight=[driver gestureRecognizerShouldBegin:pan];
    pan.vel=CGPointMake(-10,-260);pan.travel=CGPointMake(-1,-20);
    BOOL beginsVertical=[driver gestureRecognizerShouldBegin:pan];
    pager.contentOffset=CGPointMake(landscape.size.width,0);
    pan.vel=CGPointMake(-260,10);pan.travel=CGPointMake(-20,1);
    BOOL yieldsToNextChannel=![driver gestureRecognizer:pan shouldReceiveTouch:touch] &&
        ![driver gestureRecognizer:pan shouldBeRequiredToFailByGestureRecognizer:pager.panGestureRecognizer] &&
        ![driver gestureRecognizerShouldBegin:pan];
    swipe(-84,4);
    pager.contentOffset=CGPointMake(landscape.size.width*3,0);
    [(NSObject *)driver setValue:installed forKey:@"landscapeEpisode"];
    Check(receivesRightmost && blocksPagerAtRightmost && beginsLeft && !beginsRight && !beginsVertical &&
        yieldsToNextChannel && manager.opens==1,
        @"landscape left episode swipe begins only on leftward drags at the rightmost channel and yields to channel paging when a right channel exists");
    HGAppearanceSet(@"player.disableEpisodeSwipe",@YES,nil);
    HGAppearanceProcessView(player);
    swipe(-84,4);
    BOOL blockedByMasterSwipeOff=![player.gestureRecognizers containsObject:installed] && manager.opens==1;
    HGAppearanceSet(@"player.disableEpisodeSwipe",@NO,nil);
    HGAppearanceProcessView(player);
    installed=nil;
    for(UIGestureRecognizer *gesture in player.gestureRecognizers)
        if([gesture.name isEqual:@"Honggo.LandscapeLeftEpisode"])installed=(id)gesture;
    driver=(id)installed.delegate;
    swipe(-84,4);
    Check(blockedByMasterSwipeOff && installed!=nil && manager.opens==2,
        @"disabling the master left-swipe switch removes and blocks the landscape left episode gesture and re-enabling restores it");
    manager.currentPlayModel=nil;swipe(-84,4);manager.currentPlayModel=player;
    entry.hidden=YES;swipe(-84,4);entry.hidden=NO;manager.isSeriesEntryVisible=NO;swipe(-84,4);
    Check(manager.opens==2,@"hidden, non-episode, and recycled entries cannot handle a left swipe");
    HGAPadTrayFixture *tray=[[HGAPadTrayFixture alloc] initWithFrame:CGRectMake(0,650,1180,80)];
    [player addSubview:tray];
    tray.resolutionButton=[UIButton buttonWithType:UIButtonTypeCustom];
    tray.playRateButton=[UIButton buttonWithType:UIButtonTypeCustom];
    [tray.resolutionButton setTitle:@"1080P" forState:UIControlStateNormal];
    [tray.playRateButton setTitle:@"1.25x" forState:UIControlStateNormal];
    tray.cleanScreenView=[[UIView alloc] initWithFrame:CGRectMake(1106,21,58,28)];
    tray.cleanSwitchView=[[FQVShortVideoControlCleanSwitchView alloc] initWithFrame:CGRectMake(0,6,16,16)];
    tray.cleanSwitchLabel=[[UILabel alloc] initWithFrame:CGRectMake(20,4,38,20)];
    tray.cleanSwitchLabel.text=@"清屏";
    [tray.cleanScreenView addSubview:tray.cleanSwitchView];
    [tray.cleanScreenView addSubview:tray.cleanSwitchLabel];
    tray.resolutionButton.frame=CGRectMake(927,21,69,28);
    tray.playRateButton.frame=CGRectMake(1020,21,62,28);
    tray.resolutionButton.clipsToBounds=YES;
    tray.playRateButton.clipsToBounds=YES;
    tray.cleanScreenView.clipsToBounds=YES;
    [tray addSubview:tray.resolutionButton];
    [tray addSubview:tray.playRateButton];
    [tray addSubview:tray.cleanScreenView];
    UIFont *original=[UIFont boldSystemFontOfSize:16];
    NSArray<UILabel *> *labels=@[tray.playRateButton.titleLabel,tray.resolutionButton.titleLabel,tray.cleanSwitchLabel];
    for(UILabel *label in labels)label.font=original;
    HGAppearanceSet(@"player.controlsGlass",@YES,nil);
    HGAppearanceProcessView(tray);
    Layout(tray.cleanSwitchView);
    UIView *resGlass=Find(tray.resolutionButton,@"honggo.appearance.material");
    UIView *rateGlass=Find(tray.playRateButton,@"honggo.appearance.material");
    UIView *cleanGlass=Find(tray.cleanScreenView,@"honggo.appearance.material");
    CGRect resInTray=resGlass ? [resGlass convertRect:resGlass.bounds toView:tray] : CGRectZero;
    CGRect rateInTray=rateGlass ? [rateGlass convertRect:rateGlass.bounds toView:tray] : CGRectZero;
    CGRect cleanInTray=cleanGlass ? [cleanGlass convertRect:cleanGlass.bounds toView:tray] : CGRectZero;
    Check(fabs(labels[0].font.pointSize-13.5)<0.01 && fabs(labels[1].font.pointSize-13.5)<0.01 && fabs(labels[2].font.pointSize-13.5)<0.01 &&
        resGlass && rateGlass && cleanGlass && !Find(tray.cleanSwitchView,@"honggo.appearance.material") &&
        !tray.resolutionButton.clipsToBounds && !tray.playRateButton.clipsToBounds && !tray.cleanScreenView.clipsToBounds &&
        CGRectGetWidth(resInTray)>=CGRectGetWidth(tray.resolutionButton.bounds)+16 &&
        CGRectGetWidth(rateInTray)>=CGRectGetWidth(tray.playRateButton.bounds)+16 &&
        CGRectGetWidth(cleanInTray)>=CGRectGetWidth(tray.cleanScreenView.bounds)+16 &&
        CGRectGetMinX(rateInTray)-CGRectGetMaxX(resInTray)>=7.5 &&
        CGRectGetMinX(cleanInTray)-CGRectGetMaxX(rateInTray)>=7.5,
        @"iPad landscape tray harmonizes all three captions to 13.5pt, wraps non-overlapping padded capsules, and suppresses nested cleanSwitch disc");
    HGAppearanceApply(@{@"fonts.enabled":@YES,@"fonts.scale":@1.15},nil);
    HGAppearanceProcessView(tray);
    Check(fabs(labels[0].font.pointSize-13.5*1.15)<0.05 && fabs(labels[1].font.pointSize-13.5*1.15)<0.05 && fabs(labels[2].font.pointSize-13.5*1.15)<0.05,
        @"custom font scale applies uniformly to bottom-right tray captions");
    HGAppearanceSet(@"fonts.enabled",@NO,nil);
    HGAppearanceProcessView(tray);
    Class listUICfgCls=NSClassFromString(@"FQVShortVideoListUIConfig");
    id listUICfg=[listUICfgCls new];
    BOOL previewEnabledWithAppearance=((BOOL (*)(id,SEL))objc_msgSend)(listUICfg,sel_registerName("shouldShowProgressPreviewImage"));
    HGAppearanceSet(@"enabled",@NO,nil);
    BOOL previewDisabledWithoutAppearance=!((BOOL (*)(id,SEL))objc_msgSend)(listUICfg,sel_registerName("shouldShowProgressPreviewImage"));
    BOOL restoredTrayFonts=[labels[0].font isEqual:original] && [labels[1].font isEqual:original] && [labels[2].font isEqual:original];
    HGAppearanceSet(@"enabled",@YES,nil);
    Check(previewEnabledWithAppearance && previewDisabledWithoutAppearance && restoredTrayFonts,
        @"FQVShortVideoListUIConfig enables scrub thumbnail preview when appearance is active and disabling restores native preview and tray fonts");
    window.bounds=portrait;manager.isSeriesEntryVisible=YES;swipe(-84,4);
    HGAppearanceProcessView(player);HGAppearanceProcessView(tray);
    Check(manager.opens==2 && ![player.gestureRecognizers containsObject:installed] &&
        fabs(labels[0].font.pointSize-13.5)<0.01 && fabs(labels[1].font.pointSize-13.5)<0.01 && fabs(labels[2].font.pointSize-13.5)<0.01,
        @"portrait matches landscape 13.5pt tray captions and removes the landscape left episode gesture");

    // 1.8.0 Portrait left-swipe fallback (works even with Appearance master OFF,
    // yields to channel pager when a right channel exists, yields to native horizontal
    // interactive push pan, disables inside detail VC, and honors disableEpisodeSwipe):
    HGAppearanceApply(@{@"enabled":@NO,@"gestures.landscapeRightEpisode":@NO,@"player.disableEpisodeSwipe":@NO},nil);
    pager.frame=portrait;
    pager.contentSize=CGSizeMake(portrait.size.width*4,portrait.size.height);
    pager.contentOffset=CGPointMake(portrait.size.width*3,0);
    player.frame=CGRectMake(portrait.size.width*3,0,portrait.size.width,portrait.size.height);
    HGAppearanceProcessView(player);
    UIPanGestureRecognizer *portraitInstalled=nil;
    for(UIGestureRecognizer *gesture in player.gestureRecognizers)
        if([gesture.name isEqual:@"Honggo.PortraitLeftEpisode"])portraitInstalled=(id)gesture;
    id<HGAGestureFixtureActions> pDriver=(id)portraitInstalled.delegate;
    HGALandscapeEpisodePanFixture *pPan=[HGALandscapeEpisodePanFixture new];
    [(NSObject *)pDriver setValue:pPan forKey:@"portraitEpisode"];
    touch.hit=player;touch.point=CGPointMake(400,500);
    BOOL pRecvRightmost=[pDriver gestureRecognizer:pPan shouldReceiveTouch:touch];
    BOOL pBlocksPager=[pDriver gestureRecognizer:pPan shouldBeRequiredToFailByGestureRecognizer:pager.panGestureRecognizer];
    UIPanGestureRecognizer *nativePushPan=[UIPanGestureRecognizer new];
    [window.rootViewController.view addGestureRecognizer:nativePushPan];
    BOOL pYieldsToNativePush=[pDriver gestureRecognizer:pPan shouldRequireFailureOfGestureRecognizer:nativePushPan];
    [window.rootViewController.view removeGestureRecognizer:nativePushPan];
    pPan.vel=CGPointMake(-260,10);pPan.travel=CGPointMake(-20,1);
    BOOL pBeginsLeft=[pDriver gestureRecognizerShouldBegin:pPan];
    pPan.vel=CGPointMake(260,10);pPan.travel=CGPointMake(20,1);
    BOOL pBlocksRight=![pDriver gestureRecognizerShouldBegin:pPan];
    pPan.phase=UIGestureRecognizerStateBegan;[pDriver swipedLeft:pPan];
    pPan.travel=CGPointMake(-84,4);pPan.phase=UIGestureRecognizerStateEnded;[pDriver swipedLeft:pPan];
    BOOL pOpenedRightmost=(manager.opens==3);
    pager.contentOffset=CGPointMake(portrait.size.width,0);
    pPan.vel=CGPointMake(-260,10);pPan.travel=CGPointMake(-20,1);
    BOOL pYieldsToChannel=![pDriver gestureRecognizer:pPan shouldReceiveTouch:touch] &&
        ![pDriver gestureRecognizerShouldBegin:pPan];
    pager.contentOffset=CGPointMake(portrait.size.width*3,0);
    [(NSObject *)pDriver setValue:portraitInstalled forKey:@"portraitEpisode"];
    HGAppearanceSet(@"player.disableEpisodeSwipe",@YES,nil);
    HGAppearanceProcessView(player);
    BOOL pRemovedWhenOff=![player.gestureRecognizers containsObject:portraitInstalled];
    Check(portraitInstalled!=nil && pRecvRightmost && pBlocksPager && pYieldsToNativePush &&
        pBeginsLeft && pBlocksRight && pOpenedRightmost && pYieldsToChannel && pRemovedWhenOff,
        [NSString stringWithFormat:@"portrait left-swipe opens full episodes even when Appearance master is OFF, yields to native push and right channels, and removes when disableEpisodeSwipe is ON (inst=%d recv=%d pg=%d push=%d l=%d r=%d open=%d ch=%d off=%d)",
         portraitInstalled!=nil,pRecvRightmost,pBlocksPager,pYieldsToNativePush,pBeginsLeft,pBlocksRight,pOpenedRightmost,pYieldsToChannel,pRemovedWhenOff]);

    window.hidden=YES;HGAppearanceApply(saved,nil);
}
static BOOL HGAGestureChromeCovered(UIView *view) {
    CABasicAnimation *opacity=(id)[view.layer animationForKey:@"honggo.clean.opacity"];
    return [opacity.keyPath isEqual:@"opacity"] && [opacity.toValue isEqual:@0] && !view.userInteractionEnabled;
}
@interface HGAAutoCleanContextFixture : NSObject
@property(nonatomic,strong) id currentModel;
@end
@implementation HGAAutoCleanContextFixture @end

@interface FQVShortVideoPlayerCellView (HGAAutoCleanFixture)
- (void)playWithType:(NSInteger)reason;
- (void)resumeWithType:(NSInteger)reason;
- (void)pauseWhenPlayNext;
@end
@implementation FQVShortVideoPlayerCellView (HGAAutoCleanFixture)
- (void)playWithType:(NSInteger)reason {}
- (void)resumeWithType:(NSInteger)reason {}
- (void)pauseWhenPlayNext {}
@end

@interface HGAAutoCleanCellFixture : FQVShortVideoPlayerCellView
@property(nonatomic,strong) UIImageView *coverImageView;
@property(nonatomic,strong) HGAAutoCleanContextFixture *listVCContext;
@property(nonatomic,strong) UIView *vPlayerControlView;
@property(nonatomic) BOOL isPlaying;
@property(nonatomic) BOOL isUserPlaying;
@end
@implementation HGAAutoCleanCellFixture @end

@interface FQVShortVideoListVCControlViewComponent : NSObject
@property(nonatomic,strong) id currentVideoDataModel;
@property(nonatomic) NSUInteger taps;
- (void)controlView:(UIView *)hud singleTapPlay:(BOOL)play model:(id)model;
@end
@implementation FQVShortVideoListVCControlViewComponent
- (void)controlView:(UIView *)hud singleTapPlay:(BOOL)play model:(id)model { self.taps++; }
@end

@interface FQCShortVideoDanmakuContainerView : UIView @end
@implementation FQCShortVideoDanmakuContainerView @end
@interface FQVShortVideoLoadingView : UIView @end
@implementation FQVShortVideoLoadingView @end
@interface FQVShortVideoProgressFloatView : UIView @end
@implementation FQVShortVideoProgressFloatView @end
@interface FQVShortVideoLandscapeProgressFloatView : UIView @end
@implementation FQVShortVideoLandscapeProgressFloatView @end
@interface FQVShortVideoListUIConfig : NSObject
@property(nonatomic) BOOL nativeShowPreview;
- (BOOL)shouldShowProgressPreviewImage;
@end
@implementation FQVShortVideoListUIConfig
- (BOOL)shouldShowProgressPreviewImage { return self.nativeShowPreview; }
@end

typedef NS_ENUM(NSUInteger,HGATestSeekMode) { HGATestSeekNormal,HGATestSeekManualClean,HGATestSeekAutomaticClean };
static void HGATestSeekThumbnail(FQVShortVideoVPlayerControlView *hud,FQVShortVideoProgressView *rail,
                                 CALayer *nativeMask,HGATestSeekMode mode) {
    BOOL clean=mode!=HGATestSeekNormal,automatic=mode==HGATestSeekAutomaticClean;
    FQVShortVideoProgressFloatView *preview=[[FQVShortVideoProgressFloatView alloc] initWithFrame:CGRectMake(20,220,66,96)];
    UIImageView *thumbnail=[[UIImageView alloc] initWithFrame:preview.bounds];
    [preview addSubview:thumbnail];preview.alpha=0.83;preview.hidden=YES;
    hud.progressContainer=rail;hud.progressFloatView=preview;[hud addSubview:preview];
    Layout(preview);
    FQVShortVideoVPlayerControlView *neighbor=[FQVShortVideoVPlayerControlView new];
    FQVShortVideoProgressFloatView *other=[FQVShortVideoProgressFloatView new];
    FQVShortVideoProgressView *otherRail=[[FQVShortVideoProgressView alloc] initWithFrame:rail.frame];
    other.hidden=YES;other.alpha=0.25;neighbor.progressFloatView=other;neighbor.progressContainer=otherRail;
    [neighbor addSubview:other];[neighbor addSubview:otherRail];[hud.superview addSubview:neighbor];
    Layout(other);Layout(otherRail);
    CALayer *otherMask=otherRail.layer.mask;
    [rail updateProgressViewWithActivatedState:1];
    BOOL atRest=preview.hidden && !preview.layer.mask && ![preview.layer animationForKey:@"honggo.clean.opacity"] &&
        (rail.userInteractionEnabled==!automatic) && ((rail.layer.mask!=nativeMask)==clean);
    [hud beginSlideProgressBar];
    preview.hidden=NO;
    BOOL visible=hud.isDragingProgress && ![preview.layer animationForKey:@"honggo.clean.opacity"] &&
        !preview.layer.mask && rail.layer.mask==nativeMask && rail.userInteractionEnabled;
    UIImage *first=[UIImage systemImageNamed:@"photo"],*second=[UIImage systemImageNamed:@"film"];
    for(NSNumber *style in @[@2,@0,@1,@2]) {
        double value=0.25+style.doubleValue*0.1;
        [hud changeSlideProgressBarWithProgress:value];
        thumbnail.image=style.integerValue==1 ? first : second;
        [rail updateProgressViewWithActivatedState:style.unsignedIntegerValue];
        Layout(rail);Layout(preview);
        visible=visible && !preview.hidden && !preview.layer.mask && fabs(preview.alpha-0.83)<0.001 &&
            thumbnail.image && ![preview.layer animationForKey:@"honggo.clean.opacity"] &&
            rail.layer.mask==nativeMask && hud.lastNativeSeek==value &&
            other.hidden && fabs(other.alpha-0.25)<0.001 && otherRail.layer.mask==otherMask;
    }
    // A preview produced late in the same drag receives its own native layout.
    [preview removeFromSuperview];
    FQVShortVideoProgressFloatView *late=[[FQVShortVideoProgressFloatView alloc] initWithFrame:preview.frame];
    hud.progressFloatView=late;[late addSubview:thumbnail];[hud addSubview:late];Layout(late);
    visible=visible && thumbnail.image && !late.hidden && !late.layer.mask && ![late.layer animationForKey:@"honggo.clean.opacity"];
    late.alpha=0.65;
    [hud endSlideProgressBar];
    BOOL released=!hud.isDragingProgress && fabs(late.alpha-0.65)<0.001 && (rail.userInteractionEnabled==!automatic) &&
        !late.hidden && !late.layer.mask && ![late.layer animationForKey:@"honggo.clean.opacity"] &&
        ((rail.layer.mask!=nativeMask)==clean);
    late.alpha=0.12;Layout(late);
    released=released && !late.hidden && fabs(late.alpha-0.12)<0.001 && !late.layer.mask &&
        ![late.layer animationForKey:@"honggo.clean.opacity"];
    late.hidden=YES;
    [rail updateProgressViewWithActivatedState:1];Layout(late);
    released=released && late.hidden && fabs(late.alpha-0.12)<0.001 && !late.layer.mask &&
        ![late.layer animationForKey:@"honggo.clean.opacity"];
    NSArray *expectations=@[@"normal playback preserves the native thumbnail, rail mask and seek callbacks",
        @"manual clean-screen keeps just the active HUD's thumbnail visible across rail repaints and delayed attachment",
        @"automatic clean-screen honors a host-accepted drag and restores the hidden rail and disabled interaction after release"];
    Check(atRest && visible && released,expectations[mode]);
    hud.progressFloatView=nil;
    [late removeFromSuperview];[neighbor removeFromSuperview];
}

static void RunAutomaticCleanChecks(UIView *root) {
    HGAppearanceApply(@{@"enabled":@NO,@"gestures.cleanWhilePlaying":@YES,@"gestures.pinchClean":@YES,
        @"player.highestQuality":@NO},nil);
    SSTabBarController *host=(id)root.nextResponder;
    UIViewController *list=[NSClassFromString(@"FQVShortVideoListViewController") new];
    [host addChildViewController:list];list.view.frame=root.bounds;[root addSubview:list.view];
    [list didMoveToParentViewController:host];
    HGAAutoCleanCellFixture *cell=[[HGAAutoCleanCellFixture alloc] initWithFrame:list.view.bounds];
    HGAGesturePlayerFixture *hud=[[HGAGesturePlayerFixture alloc] initWithFrame:cell.bounds];
    hud.isSeriesType=YES;
    cell.model=hud;cell.vPlayerControlView=hud;
    cell.listVCContext=[HGAAutoCleanContextFixture new];
    cell.listVCContext.currentModel=[NSObject new];
    [cell addSubview:hud];[list.view addSubview:cell];
    TTMetalView *picture=[[TTMetalView alloc] initWithFrame:cell.bounds];[cell insertSubview:picture belowSubview:hud];
    FQVShortVideoProgressView *progress=[[FQVShortVideoProgressView alloc] initWithFrame:CGRectMake(10,310,240,24)];
    FQCShortVideoDanmakuContainerView *comments=[[FQCShortVideoDanmakuContainerView alloc] initWithFrame:hud.bounds];
    FQVShortVideoLoadingView *loading=[[FQVShortVideoLoadingView alloc] initWithFrame:hud.bounds];
    UIButton *play=[UIButton buttonWithType:UIButtonTypeCustom];
    SSShortVideoBottomDistributionView *entry=[SSShortVideoBottomDistributionView new];
    for(UIView *control in @[progress,comments,loading,play,entry])[hud addSubview:control];
    UIView *dock=host.customTabBar;
    FQVShortVideoListVCControlViewComponent *tap=[FQVShortVideoListVCControlViewComponent new];
    tap.currentVideoDataModel=hud;
    [cell playWithType:10];
    Check(!HGAGestureChromeCovered(progress),@"an adjacent prepared cell does not enter playback clean mode");
    cell.listVCContext.currentModel=cell.model;
    [cell playWithType:10];
    Check(HGAGestureChromeCovered(dock) && HGAGestureChromeCovered(progress) && HGAGestureChromeCovered(entry) &&
        HGAGestureChromeCovered(comments) && HGAGestureChromeCovered(loading) && HGAGestureChromeCovered(play) &&
        play.accessibilityElementsHidden && !picture.layer.mask && !hud.layer.mask && hud.userInteractionEnabled,
        @"the current episode starts clean with playback controls, danmaku and loading ink hidden while original taps and video stay available");
    [entry.layer removeAllAnimations];
    Check(entry.layer.mask.opacity==0 && entry.layer.mask && !entry.isHidden && entry.alpha==1,
        @"host animation resets cannot flash the episode entry during clean playback");
    [tap controlView:hud singleTapPlay:NO model:[NSObject new]];
    Check(HGAGestureChromeCovered(progress),@"a stale tap from another episode cannot expose the active HUD");
    HGATestSeekThumbnail(hud,progress,nil,HGATestSeekAutomaticClean);
    [tap controlView:hud singleTapPlay:NO model:hud];
    Check(!HGAGestureChromeCovered(dock) && !entry.layer.mask && !progress.layer.mask && play.userInteractionEnabled &&
        !play.accessibilityElementsHidden && tap.taps==2,@"the native tap pause restores controls and accessibility immediately");
    cell.isUserPlaying=YES;
    id ready=[NSClassFromString(@"FQVShortVideoListVCPlayComponent") new];
    SEL shown=NSSelectorFromString(@"cellView:vPlayerReadyToDisplay:");
    ((void(*)(id,SEL,id,id))[ready methodForSelector:shown])(ready,shown,cell,nil);
    Check(!HGAGestureChromeCovered(dock),@"a late first-frame callback cannot re-hide a user-paused episode");
    [tap controlView:hud singleTapPlay:YES model:hud];
    Check(HGAGestureChromeCovered(dock) && HGAGestureChromeCovered(play) && tap.taps==3,
        @"the native continue action re-enters automatic clean mode");
    [list viewDidDisappear:NO];
    Check(!HGAGestureChromeCovered(dock) && !entry.layer.mask,@"leaving the feed releases all shared and episode controls");

    SSShortVideoDetailViewController *detail=[SSShortVideoDetailViewController new];
    [host addChildViewController:detail];detail.view.frame=root.bounds;[root addSubview:detail.view];
    [detail didMoveToParentViewController:host];
    UIViewController *episodeList=[NSClassFromString(@"FQVShortVideoListViewController") new];
    [detail addChildViewController:episodeList];episodeList.view.frame=detail.view.bounds;
    [detail.view addSubview:episodeList.view];[episodeList didMoveToParentViewController:detail];
    [episodeList.view addSubview:cell];
    FQVShortVideoListVCNavBarComponent *navigation=[FQVShortVideoListVCNavBarComponent new];
    navigation.navBar=[[UIView alloc] initWithFrame:CGRectMake(0,0,360,44)];
    [detail.view addSubview:navigation.navBar];[navigation updateNavgationBarLeftView];
    [cell resumeWithType:2];
    Check(HGAGestureChromeCovered(navigation.navBar) && HGAGestureChromeCovered(progress),
        @"detail resume covers its local navigation and the next episode's controls");
    HGAppearanceSet(@"gestures.cleanWhilePlaying",@NO,nil);
    Check(!HGAGestureChromeCovered(navigation.navBar) && !HGAGestureChromeCovered(dock) && !progress.layer.mask,
        @"disabling auto clean restores detail chrome even if the manual gesture remains enabled");
    [detail willMoveToParentViewController:nil];[detail.view removeFromSuperview];[detail removeFromParentViewController];
    [list willMoveToParentViewController:nil];[list.view removeFromSuperview];[list removeFromParentViewController];
}
static void RunTransientPauseFlashChecks(UIView *root) {
    NSDictionary *saved=HGAppearanceValues();
    HGAppearanceApply(@{@"enabled":@YES,@"gestures.cleanWhilePlaying":@NO,@"player.rightGlass":@YES,@"player.actionStyle":@"glass"},nil);
    HGAAutoCleanCellFixture *cell=[[HGAAutoCleanCellFixture alloc] initWithFrame:CGRectMake(0,0,360,640)];
    cell.isUserPlaying=YES;
    cell.isPlaying=NO;
    cell.model=[NSObject new];
    FQVShortVideoVPlayerControlView *hud=[[FQVShortVideoVPlayerControlView alloc] initWithFrame:cell.bounds];
    cell.vPlayerControlView=hud;
    UIButton *play=[UIButton buttonWithType:UIButtonTypeCustom];
    play.frame=CGRectMake(156,296,48,48);
    [play setImage:[UIImage systemImageNamed:@"play.fill"] forState:UIControlStateNormal];
    hud.playBtn=play;
    [hud addSubview:play];
    [cell addSubview:hud];
    [root addSubview:cell];
    [cell playWithType:0];
    HGAppearanceProcessView(hud);
    CABasicAnimation *graceCover=(id)[play.layer animationForKey:@"honggo.playback.grace.opacity"];
    BOOL suppressedTransientFlash=([graceCover.keyPath isEqual:@"opacity"] && [graceCover.toValue isEqual:@0] &&
        fabs(play.alpha-1.0)<0.001);
    // Simulate host hiding _playBtn via alpha=0 once playback starts, then grace expiring:
    // releasing the presentation cover must NEVER overwrite host alpha=0 back to 1.0!
    play.alpha=0.0;
    cell.isUserPlaying=NO;
    HGAppearanceProcessView(hud);
    BOOL preservesHostZeroAlphaAfterGrace=(![play.layer animationForKey:@"honggo.playback.grace.opacity"] &&
        fabs(play.alpha)<0.001);
    // Simulate host calling pauseWhenPlayNext (alpha=1) while cell is displaced in a vertical feed swipe:
    FQVCollectionView *feed=[[FQVCollectionView alloc] initWithFrame:CGRectMake(0,0,360,640)
        collectionViewLayout:[UICollectionViewFlowLayout new]];
    [root addSubview:feed];
    UICollectionViewCell *wrapperCell=[[UICollectionViewCell alloc] initWithFrame:CGRectMake(0,-120,360,640)];
    [wrapperCell.contentView addSubview:cell];
    [feed addSubview:wrapperCell];
    play.alpha=1.0;
    [cell pauseWhenPlayNext];
    BOOL suppressedOutgoingSwipePause=([play.layer animationForKey:@"honggo.playback.grace.opacity"]!=nil &&
        fabs(play.alpha-1.0)<0.001);
    wrapperCell.frame=CGRectMake(0,0,360,640);
    FQVShortVideoListVCControlViewComponent *tap=[FQVShortVideoListVCControlViewComponent new];
    tap.currentVideoDataModel=cell.model;
    [tap controlView:hud singleTapPlay:NO model:cell.model];
    BOOL revealedOnUserPause=(![play.layer animationForKey:@"honggo.playback.grace.opacity"] &&
        fabs(play.alpha-1.0)<0.001 && Find(play,@"honggo.appearance.material")!=nil);
    FQVShortVideoLoadingView *coldSpinner=[[FQVShortVideoLoadingView alloc] initWithFrame:CGRectMake(164,304,32,32)];
    [hud addSubview:coldSpinner];
    UIImageView *blankCover=[[UIImageView alloc] initWithFrame:cell.bounds];
    [cell insertSubview:blankCover atIndex:0];
    cell.coverImageView=blankCover;
    cell.isPlaying=NO;
    [cell playWithType:0];
    HGAppearanceProcessView(hud);
    BOOL spinnerVisibleWithoutCover=(![coldSpinner.layer animationForKey:@"honggo.playback.grace.opacity"]);
    blankCover.image=[UIImage systemImageNamed:@"photo"];
    HGAppearanceProcessView(hud);
    BOOL spinnerSuppressedWithCover=([coldSpinner.layer animationForKey:@"honggo.playback.grace.opacity"]!=nil);
    cell.coverImageView=nil;
    [blankCover removeFromSuperview];
    [coldSpinner removeFromSuperview];
    Check(suppressedTransientFlash && preservesHostZeroAlphaAfterGrace &&
        suppressedOutgoingSwipePause && revealedOnUserPause &&
        spinnerVisibleWithoutCover && spinnerSuppressedWithCover,
        @"playback grace covers transient/scroll playBtn flashes via presentation opacity, keeps loading spinner visible on cold coverless jumps, never overwrites host alpha=0 to 1, and reveals immediately on manual pause");
    [cell removeFromSuperview];
    [feed removeFromSuperview];
    HGAppearanceApply(saved,nil);
}
static void RunPlayerGestureChecks(UIView *root) {
    HGACheckLandscapeEpisodeAndTray();
    NSDictionary *saved=HGAppearanceValues();
    HGAppearanceApply(@{@"enabled":@NO,@"gestures.landscapeRightEpisode":@NO,@"gestures.pinchClean":@YES,@"gestures.doubleTapComments":@YES},nil);
    UIViewController *host=(id)root.nextResponder;
    UIViewController *list=[NSClassFromString(@"FQVShortVideoListViewController") new];
    [host addChildViewController:list];list.view.frame=root.bounds;[root addSubview:list.view];
    [list didMoveToParentViewController:host];
    FQVShortVideoPlayerCellView *canvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:list.view.bounds];
    [list.view addSubview:canvas];
    HGAGesturePlayerFixture *player=[[HGAGesturePlayerFixture alloc] initWithFrame:CGRectMake(0,0,260,360)];
    player.isSeriesType=YES;
    player.singleTapGesture=[UITapGestureRecognizer new];[player addGestureRecognizer:player.singleTapGesture];
    player.doubleTapGesture=[UITapGestureRecognizer new];[player addGestureRecognizer:player.doubleTapGesture];
    player.pinch=[UIPinchGestureRecognizer new];[player addGestureRecognizer:player.pinch];
    HGAGestureCommentFixture *comment=[[HGAGestureCommentFixture alloc] initWithFrame:CGRectMake(200,200,46,62)];
    [player addSubview:comment];[canvas addSubview:player];
    player.fullscreenBtn=[UIButton buttonWithType:UIButtonTypeSystem];[player addSubview:player.fullscreenBtn];
    SSShortVideoBottomDistributionView *entry=[SSShortVideoBottomDistributionView new];[player addSubview:entry];
    FQVShortVideoBaseInfoView *info=[[FQVShortVideoBaseInfoView alloc] initWithFrame:player.bounds];[player addSubview:info];
    UIView *titleColumn=[UIView new];[info addSubview:titleColumn];info.leftContainer=titleColumn;
    SSShortVideoRightInteractionView *rightRail=[[SSShortVideoRightInteractionView alloc] initWithFrame:CGRectMake(210,120,46,200)];
    [info addSubview:rightRail];info.rightInteractionView=rightRail;
    FQVShortVideoProgressView *progress=[FQVShortVideoProgressView new];[player addSubview:progress];
    CALayer *nativeMask=[CALayer layer];progress.layer.mask=nativeMask;
    SSShortVideoBottomDistributionView *otherEntry=[SSShortVideoBottomDistributionView new];[root addSubview:otherEntry];
    SSVideoSeriesFeedHeaderView *header=[SSVideoSeriesFeedHeaderView new];[root addSubview:header];
    HGAppearanceProcessView(header);HGAppearanceProcessView(otherEntry);
    UIView *dock=[(SSTabBarController *)host customTabBar];
    HGAppearanceProcessView(player);HGAppearanceProcessView(player);
    NSPredicate *plugin=[NSPredicate predicateWithBlock:^BOOL(UIGestureRecognizer *g,NSDictionary *bindings){
        return [g.name hasPrefix:@"Honggo.Player"];
    }];
    NSArray *gestures=[player.gestureRecognizers filteredArrayUsingPredicate:plugin];
    UIPinchGestureRecognizer *pinch=nil;UITapGestureRecognizer *tap=nil;
    for(UIGestureRecognizer *g in gestures) {
        if([g isKindOfClass:UIPinchGestureRecognizer.class])pinch=(id)g;
        if([g isKindOfClass:UITapGestureRecognizer.class])tap=(id)g;
    }
    id<HGAGestureFixtureActions> driver=(id)pinch.delegate;
    Check(gestures.count==2 && tap.numberOfTapsRequired==2 && [driver gestureRecognizerShouldBegin:tap] &&
        [driver gestureRecognizerShouldBegin:pinch],@"both gestures attach once and run without the appearance master");
    Check([driver gestureRecognizer:tap shouldBeRequiredToFailByGestureRecognizer:player.doubleTapGesture] &&
        [driver gestureRecognizer:tap shouldBeRequiredToFailByGestureRecognizer:player.singleTapGesture] &&
        [driver gestureRecognizer:pinch shouldBeRequiredToFailByGestureRecognizer:player.pinch],
        @"enabled player gestures have priority over their original playback recognizers");
    UIPinchGestureRecognizer *canvasPinch=[UIPinchGestureRecognizer new];[canvas addGestureRecognizer:canvasPinch];
    UIPinchGestureRecognizer *pagePinch=[UIPinchGestureRecognizer new];[list.view addGestureRecognizer:pagePinch];
    Check([driver gestureRecognizer:pinch shouldBeRequiredToFailByGestureRecognizer:canvasPinch] &&
        ![driver gestureRecognizer:pinch shouldBeRequiredToFailByGestureRecognizer:pagePinch],
        @"a native pinch on the cell yields to its HUD; unrelated ancestor gestures keep their priority");
    HGAGestureTouchFixture *touch=[HGAGestureTouchFixture new];touch.hit=player;
    BOOL surface=[driver gestureRecognizer:tap shouldReceiveTouch:touch];
    player.isSeriesType=NO;
    BOOL other=[driver gestureRecognizer:tap shouldReceiveTouch:touch];
    player.isSeriesType=YES;touch.hit=comment;
    Check(surface && !other && ![driver gestureRecognizer:tap shouldReceiveTouch:touch],
        @"non-drama surfaces and the native action rail retain their touches");
    FQCShortVideoDanmakuContainerView *danmaku=[[FQCShortVideoDanmakuContainerView alloc] initWithFrame:player.bounds];
    [player addSubview:danmaku];HGAppearanceProcessView(danmaku);
    HGAGesturePinchFixture *sample=[HGAGesturePinchFixture new];
    sample.phase=UIGestureRecognizerStateBegan;sample.scale=1.05;[driver pinched:sample];
    sample.phase=UIGestureRecognizerStateChanged;sample.scale=1.3;[driver pinched:sample];
    sample.scale=0.7;[driver pinched:sample];
    Check(HGAGestureChromeCovered(comment) && HGAGestureChromeCovered(player.fullscreenBtn) &&
        HGAGestureChromeCovered(danmaku) &&
        HGAGestureChromeCovered(entry) && HGAGestureChromeCovered(header) && HGAGestureChromeCovered(dock) &&
        !HGAGestureChromeCovered(otherEntry) && player.userInteractionEnabled && ![driver gestureRecognizerShouldBegin:tap],
        @"spread covers only this list's HUD, danmaku when keep-danmaku is off, and enclosing header and dock; the paging surface stays interactive");
    HGAppearanceSet(@"gestures.pinchCleanKeepDanmaku",@YES,nil);
    Check(!HGAGestureChromeCovered(danmaku) && HGAGestureChromeCovered(comment) && HGAGestureChromeCovered(dock),
        @"enabling pinchCleanKeepDanmaku live immediately reveals danmaku while keeping other clean-screen HUD hidden");
    HGAppearanceSet(@"gestures.pinchCleanKeepDanmaku",@NO,nil);
    Check(HGAGestureChromeCovered(danmaku) && HGAGestureChromeCovered(comment),
        @"disabling pinchCleanKeepDanmaku live hides danmaku again during active pinch clean");
    [progress.layer removeAllAnimations];[titleColumn.layer removeAllAnimations];[rightRail.layer removeAllAnimations];
    Check(titleColumn.layer.mask && rightRail.layer.mask && comment.layer.mask && progress.layer.mask &&
        progress.layer.mask!=nativeMask && !info.layer.mask && progress.userInteractionEnabled,
        @"a host fade reset cannot reveal the progress rail, title column, or right interaction rail during manual pinch clean-screen");
    HGATestSeekThumbnail(player,progress,nativeMask,HGATestSeekManualClean);
    [player removeFromSuperview];
    HGAGesturePlayerFixture *nextPlayer=[[HGAGesturePlayerFixture alloc] initWithFrame:player.frame];
    nextPlayer.isSeriesType=YES;[list.view addSubview:nextPlayer];
    FQVShortVideoBaseInfoView *nextInfo=[[FQVShortVideoBaseInfoView alloc] initWithFrame:nextPlayer.bounds];
    SSShortVideoRightInteractionView *nextRail=[[SSShortVideoRightInteractionView alloc] initWithFrame:CGRectMake(210,120,46,200)];
    [nextInfo addSubview:nextRail];[nextPlayer addSubview:nextInfo];
    nextInfo.rightInteractionView=nextRail;
    HGAppearanceProcessView(nextPlayer);
    [nextRail.layer removeAllAnimations];
    Check(nextRail.layer.mask && !nextRail.userInteractionEnabled,
        @"swiping to the next episode while pinch-clean is active keeps the newly bound right interaction rail masked and non-interactive");
    FQVShortVideoPlayerBottomView *bottom=[[FQVShortVideoPlayerBottomView alloc] initWithFrame:CGRectMake(0,300,260,60)];
    UIView *bottomContent=[[UIView alloc] initWithFrame:bottom.bounds];
    FQVShortVideoProgressView *nestedProgress=[[FQVShortVideoProgressView alloc] initWithFrame:CGRectMake(0,48,260,12)];
    UIButton *resMenu=[UIButton buttonWithType:UIButtonTypeSystem];resMenu.frame=CGRectMake(110,8,48,28);
    UIButton *rateMenu=[UIButton buttonWithType:UIButtonTypeSystem];rateMenu.frame=CGRectMake(162,8,44,28);
    UIButton *cleanMenu=[UIButton buttonWithType:UIButtonTypeSystem];cleanMenu.frame=CGRectMake(210,8,42,28);
    [bottomContent addSubview:nestedProgress];
    [bottomContent addSubview:resMenu];[bottomContent addSubview:rateMenu];[bottomContent addSubview:cleanMenu];
    [bottom addSubview:bottomContent];
    SSShortVideoBottomInsertView *detailInsert=[[SSShortVideoBottomInsertView alloc] initWithFrame:CGRectMake(0,260,260,40)];
    UIButton *insertRes=[UIButton buttonWithType:UIButtonTypeSystem];insertRes.frame=CGRectMake(110,4,48,32);
    UIButton *insertRate=[UIButton buttonWithType:UIButtonTypeSystem];insertRate.frame=CGRectMake(162,4,44,32);
    detailInsert.cleanScreenView=[[UIView alloc] initWithFrame:CGRectMake(210,4,42,32)];
    [detailInsert addSubview:insertRes];[detailInsert addSubview:insertRate];[detailInsert addSubview:detailInsert.cleanScreenView];
    HGAppearanceSet(@"player.controlsGlass",@NO,nil);
    [nextPlayer addSubview:bottom];[nextPlayer addSubview:detailInsert];
    HGAppearanceProcessView(bottom);HGAppearanceProcessView(detailInsert);HGAppearanceProcessView(nestedProgress);
    UIPinchGestureRecognizer *nextPinch=nil;
    for(UIGestureRecognizer *g in nextPlayer.gestureRecognizers)
        if([g.name isEqual:@"Honggo.PlayerCleanPinch"])nextPinch=(id)g;
    id<HGAGestureFixtureActions> nextDriver=(id)nextPinch.delegate;
    Check(HGAGestureChromeCovered(resMenu) && HGAGestureChromeCovered(rateMenu) && HGAGestureChromeCovered(cleanMenu) &&
        HGAGestureChromeCovered(detailInsert) && nestedProgress.userInteractionEnabled &&
        HGAGestureChromeCovered(dock) && nextPlayer.userInteractionEnabled &&
        [nextDriver gestureRecognizerShouldBegin:nextPinch],
        @"pinch clean covers nested bottom-right 清晰度/倍速/清屏 controls and detail insert view while keeping nested progress interactive");
    bottom.hidden=YES;bottom.alpha=0.6;
    sample.phase=UIGestureRecognizerStateBegan;[nextDriver pinched:sample];
    Check(!HGAGestureChromeCovered(dock) && !HGAGestureChromeCovered(resMenu) && !HGAGestureChromeCovered(rateMenu) &&
        !HGAGestureChromeCovered(cleanMenu) && !HGAGestureChromeCovered(detailInsert) &&
        resMenu.userInteractionEnabled && rateMenu.userInteractionEnabled && cleanMenu.userInteractionEnabled &&
        detailInsert.userInteractionEnabled && bottom.hidden &&
        !titleColumn.layer.mask && progress.layer.mask==nativeMask &&
        fabs(bottom.alpha-0.6)<0.01 && bottom.userInteractionEnabled && nextPlayer.cleanChanges==0 && player.cleanChanges==0,
        @"contracting on the next episode restores bottom-right menus and native visibility without changing either model's clean state");
    nextPlayer.isCleanMode=YES;[nextDriver pinched:sample];
    Check(!nextPlayer.isCleanMode && nextPlayer.cleanChanges==1,@"contracting also exits clean mode selected in the host menu");
    sample.scale=1.3;[nextDriver pinched:sample];
    [list viewDidDisappear:NO];
    Check(!HGAGestureChromeCovered(dock) && !HGAGestureChromeCovered(header),
        @"leaving the list releases shared navigation even when its last episode was clean");
    [list.view addSubview:player];HGAppearanceProcessView(player);
    HGATestSeekThumbnail(player,progress,nativeMask,HGATestSeekNormal);
    for(UIGestureRecognizer *g in player.gestureRecognizers) {
        if([g.name isEqual:@"Honggo.PlayerCommentDoubleTap"])tap=(id)g;
        if([g.name isEqual:@"Honggo.PlayerCleanPinch"])pinch=(id)g;
    }
    driver=(id)pinch.delegate;
    [driver tapped:[HGAGestureDoubleTapFixture new]];
    comment.hidden=YES;
    Check(comment.opens==1 && ![driver gestureRecognizerShouldBegin:tap],
        @"double tap invokes the current player's real comment action and yields when the action is unavailable");
    sample.scale=1.3;[driver pinched:sample];
    HGAppearanceSet(@"gestures.pinchClean",@NO,nil);
    Check(!pinch.view && tap.view==player && !HGAGestureChromeCovered(dock) &&
        comment.hidden && comment.userInteractionEnabled,@"disabling clean mode restores chrome and leaves the comment gesture active");
    HGAppearanceSet(@"gestures.doubleTapComments",@NO,nil);
    Check(!tap.view && player.pinch.view==player && player.doubleTapGesture.view==player,
        @"disabling both removes only plugin recognizers");
    [list willMoveToParentViewController:nil];[list.view removeFromSuperview];[list removeFromParentViewController];
    [header removeFromSuperview];[otherEntry removeFromSuperview];
    RunAutomaticCleanChecks(root);
    RunTransientPauseFlashChecks(root);
    HGAppearanceApply(saved,nil);
}
