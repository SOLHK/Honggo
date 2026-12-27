static BOOL HGTestPageGlassSurface(UIView *surface,UIView *touchHost) {
    if(![surface isKindOfClass:UIVisualEffectView.class] || surface.userInteractionEnabled ||
        surface.isAccessibilityElement || !surface.accessibilityElementsHidden ||
        !CGAffineTransformIsIdentity(surface.transform) ||
        [surface valueForKey:@"flexTouchHost"]!=touchHost)return NO;
    Layout(surface);
    UIVisualEffectView *effectView=(UIVisualEffectView *)surface;
    if(@available(iOS 26.0,*)) {
        if(HGTestOpenGlass(surface)) {
            CAShapeLayer *rim=[surface valueForKey:@"contourRimLayer"];
            CAGradientLayer *dome=[surface valueForKey:@"glassDomeLayer"];
            CAGradientLayer *specular=[surface valueForKey:@"glassSpecularLayer"];
            CAGradientLayer *meniscus=[surface valueForKey:@"glassMeniscusLayer"];
            BOOL pureNativeGlass=(rim==nil && dome==nil && specular==nil && meniscus==nil);
            if(!touchHost) {
                return HGTestButtonGlass(surface) && !((UIGlassEffect *)effectView.effect).interactive &&
                    [[surface valueForKey:@"localTouchFeedback"] boolValue] &&
                    [surface.cornerConfiguration isEqual:UICornerConfiguration.capsuleConfiguration] &&
                    pureNativeGlass;
            }
            UIView *gestureHost=((UIView *(*)(id,SEL))objc_msgSend)(surface,sel_registerName("_flexInteractionGestureView"));
            return HGTestButtonGlass(surface) && ((UIGlassEffect *)effectView.effect).interactive &&
                gestureHost==touchHost &&
                [surface.cornerConfiguration isEqual:UICornerConfiguration.capsuleConfiguration] &&
                pureNativeGlass;
        }
    }
    if(!surface.clipsToBounds ||
        !HGTestMaterialRadius(surface,MIN(CGRectGetWidth(surface.bounds),CGRectGetHeight(surface.bounds))/2))return NO;
    UIColor *background=effectView.contentView.backgroundColor;
    return UIAccessibilityIsReduceTransparencyEnabled() ?
        !effectView.effect && background && CGColorGetAlpha(background.CGColor)==1 :
        [effectView.effect isKindOfClass:UIBlurEffect.class];
}

@interface FQVShortVideoPlayerCellView (HGABeta9Fixture)
- (void)modelDidDisplay;
@end
@implementation FQVShortVideoPlayerCellView (HGABeta9Fixture)
- (void)modelDidDisplay {}
@end

@interface FQRJXCategoryTitleCell : UICollectionViewCell
@property(nonatomic,strong) UILabel *titleLabel;
@property(nonatomic,strong) CALayer *bgLayer;
- (void)reloadData:(id)model;
@end
@implementation FQRJXCategoryTitleCell
- (void)reloadData:(id)model {
    if([model isKindOfClass:NSString.class])self.titleLabel.text=model;
    if(self.bgLayer)self.bgLayer.hidden=NO;
}
@end
@interface FQRJXCategoryTitleView : UIView
@property(nonatomic,copy) NSArray *titles;
@property(nonatomic,copy) NSArray<UIView *> *indicators;
@property(nonatomic) NSInteger selectedIndex;
@end
@implementation FQRJXCategoryTitleView @end
@interface SSTagListViewEx : UIView @end
@implementation SSTagListViewEx @end
@interface SSHGBookStoreCategoryTitleCell : FQRJXCategoryTitleCell
- (void)reloadData:(NSString *)title;
@end
@implementation SSHGBookStoreCategoryTitleCell
- (void)layoutSubviews {
    [super layoutSubviews];
    self.titleLabel.bounds = CGRectMake(0,0,36,25);
    self.titleLabel.center = CGPointMake(CGRectGetMidX(self.contentView.bounds),CGRectGetMidY(self.contentView.bounds));
}
- (void)reloadData:(NSString *)title {
    self.hidden=NO;
    self.titleLabel.text=title;
}
@end
@interface FQRJXCategoryIndicatorLineView : UIView @end
@implementation FQRJXCategoryIndicatorLineView @end

@interface SSVideoSeriesFeedHeaderView (PageChromeFixture)
- (void)setupSideBarViewIfNeeded;
- (void)relayoutHeaderWithSearchBar;
- (void)tryShowSearchIconWithInteract:(BOOL)interactive ratio:(double)ratio toShowSearchIcon:(BOOL)visible animated:(BOOL)animated;
- (void)applySearchIconVisible:(BOOL)visible tabContainerTop:(double)top;
- (void)finishSearchIconVisibilityTransition:(BOOL)visible;
@end

@interface SSHGBookStoreCategoryTitleView : FQRJXCategoryTitleView <UICollectionViewDataSource,UICollectionViewDelegateFlowLayout>
@property(nonatomic,strong) UICollectionView *collectionView;
@property(nonatomic,strong) UIScrollView *contentScrollView;
@property(nonatomic,weak) FQRJXCategoryListContainerView *listContainer;
@property(nonatomic) NSInteger lastNativeTap;
@property(nonatomic) NSUInteger nativeSelections;
@property(nonatomic) BOOL nativeSelectionAnimated;
@property(nonatomic,weak) SSVideoSeriesFeedHeaderView *channelHeaderFixture;
- (BOOL)selectItemAtIndex:(NSInteger)index needAnimation:(BOOL)animated;
- (BOOL)selectCellAtIndex:(NSInteger)index selectedType:(NSUInteger)type needAnimation:(BOOL)animated;
- (CGRect)getTargetCellFrame:(NSInteger)index;
- (CGRect)getTargetSelectedCellFrame:(NSInteger)index selectedType:(NSUInteger)type;
- (void)refreshState;
- (void)refreshSelectedCellModel:(NSNumber *)selected unselectedCellModel:(NSNumber *)unselected;
@end
@implementation SSHGBookStoreCategoryTitleView
- (NSInteger)collectionView:(UICollectionView *)collection numberOfItemsInSection:(NSInteger)section { return self.titles.count; }
- (UICollectionViewCell *)collectionView:(UICollectionView *)collection cellForItemAtIndexPath:(NSIndexPath *)path {
    SSHGBookStoreCategoryTitleCell *cell = [collection dequeueReusableCellWithReuseIdentifier:@"channel" forIndexPath:path];
    if (!cell.titleLabel) {
        cell.titleLabel = [[UILabel alloc] initWithFrame:CGRectZero];
        [cell.contentView addSubview:cell.titleLabel];
    }
    [cell reloadData:self.titles[path.item]];
    return cell;
}
- (CGSize)collectionView:(UICollectionView *)collection layout:(UICollectionViewLayout *)layout sizeForItemAtIndexPath:(NSIndexPath *)path {
    return CGSizeMake(path.item==2 ? 54 : 36,44);
}
- (CGFloat)collectionView:(UICollectionView *)collection layout:(UICollectionViewLayout *)layout minimumLineSpacingForSectionAtIndex:(NSInteger)section { return 24; }
- (CGFloat)collectionView:(UICollectionView *)collection layout:(UICollectionViewLayout *)layout minimumInteritemSpacingForSectionAtIndex:(NSInteger)section { return 24; }
- (UIEdgeInsets)collectionView:(UICollectionView *)collection layout:(UICollectionViewLayout *)layout insetForSectionAtIndex:(NSInteger)section {
    return UIEdgeInsetsMake(0,16,0,16);
}
- (CGRect)getTargetCellFrame:(NSInteger)index {
    return CGRectMake(16+60*index+(index>2?18:0),0,index==2?54:36,44);
}
- (CGRect)getTargetSelectedCellFrame:(NSInteger)index selectedType:(NSUInteger)type {
    return [self getTargetCellFrame:index];
}
- (void)collectionView:(UICollectionView *)collection didSelectItemAtIndexPath:(NSIndexPath *)path {
    self.lastNativeTap = path.item;
    self.selectedIndex = path.item;
    CGPoint center = self.indicators.firstObject.center;
    center.x = CGRectGetMidX([self getTargetSelectedCellFrame:path.item selectedType:1]);
    self.indicators.firstObject.center = center;
}
- (BOOL)selectItemAtIndex:(NSInteger)index needAnimation:(BOOL)animated {
    return [self selectCellAtIndex:index selectedType:1 needAnimation:animated];
}
- (BOOL)selectCellAtIndex:(NSInteger)index selectedType:(NSUInteger)type needAnimation:(BOOL)animated {
    self.nativeSelections++;
    self.nativeSelectionAnimated=animated;
    [self.channelHeaderFixture tryShowSearchIconWithInteract:NO ratio:0.5 toShowSearchIcon:NO animated:YES];
    [self.contentScrollView setContentOffset:CGPointMake(self.contentScrollView.bounds.size.width*index,0) animated:animated];
    [self refreshSelectedCellModel:@(index) unselectedCellModel:@(self.selectedIndex)];
    [self.listContainer listDidAppear:index];
    return YES;
}
- (void)refreshState {self.indicators.firstObject.hidden=NO;}
- (void)refreshSelectedCellModel:(NSNumber *)selected unselectedCellModel:(NSNumber *)unselected {
    self.selectedIndex=selected.integerValue;
    [self refreshState];
}
@end

@interface HGATestChannelPan : UIPanGestureRecognizer
@property(nonatomic) UIGestureRecognizerState fixtureState;
@property(nonatomic) CGPoint fixtureTravel,fixtureVelocity,fixtureLocation;
@end

@protocol HGATestChannelPaging <UIGestureRecognizerDelegate>
- (void)page:(UIPanGestureRecognizer *)gesture;
- (void)scrubChannels:(UIPanGestureRecognizer *)gesture;
- (CGFloat)segmentForPageOffset:(CGFloat)page;
@end
@protocol HGATestHeaderToolPress <NSObject>
- (void)animatePressState:(BOOL)pressed offset:(CGPoint)offset;
@end

static void HGWaitForHeaderChannelLensToSettle(UIView *header) {
    id state=nil;
    for(UIView *sub in header.subviews) {
        if([sub isKindOfClass:UIControl.class] && [sub.accessibilityIdentifier isEqual:@"honggo.appearance.material"]) {
            for(id target in [(UIControl *)sub allTargets])
                if([target respondsToSelector:@selector(scrubChannels:)]) { state=target; break; }
            if(state)break;
        }
    }
    if(!state)return;
    [CATransaction flush];
    CFTimeInterval deadline=CACurrentMediaTime()+0.75;
    while([[state valueForKey:@"channelLensSettling"] boolValue] && CACurrentMediaTime()<deadline)
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
}
@implementation HGATestChannelPan
- (UIGestureRecognizerState)state { return self.fixtureState; }
- (CGPoint)translationInView:(UIView *)view { return self.fixtureTravel; }
- (CGPoint)velocityInView:(UIView *)view { return self.fixtureVelocity; }
- (CGPoint)locationInView:(UIView *)view { return self.fixtureLocation; }
@end

@interface HGATestEpisodeSwipeContext : NSObject
@property(nonatomic,weak) UIViewController *viewController;
@end
@implementation HGATestEpisodeSwipeContext @end

@interface SSVideoSeriesFeedViewController : UIViewController
@property(nonatomic,weak) UIView *containerView;
@property(nonatomic) NSUInteger menuTaps,searchTaps;
@end
@implementation SSVideoSeriesFeedViewController
- (void)simpleSideBarViewDidClicked { self.menuTaps++; }
- (void)simpleSearchViewDidClicked { self.searchTaps++; }
@end

@interface SSShortVideoPanGestureLeftTowardDelegate : NSObject
@property(nonatomic) NSUInteger calls;
- (BOOL)shouldLeftSlideEnterOtherPage:(id)navigation context:(id)context;
@end
@implementation SSShortVideoPanGestureLeftTowardDelegate
- (BOOL)shouldLeftSlideEnterOtherPage:(id)navigation context:(id)context { self.calls++;return YES; }
@end

@interface HGATestEpisodeSwipeOwner : UIViewController
@property(nonatomic,copy) BOOL (^ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock)(UIPanGestureRecognizer *);
@property(nonatomic) BOOL needsGesture;
@property(nonatomic) NSUInteger swipeChecks;
@property(nonatomic) NSUInteger episodeTaps;
- (void)installLeftSwipe;
- (void)openEpisodes:(UIControl *)sender;
@end
@implementation HGATestEpisodeSwipeOwner
- (void)installLeftSwipe {
    __weak HGATestEpisodeSwipeOwner *weakSelf=self;
    self.ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock=^BOOL(UIPanGestureRecognizer *pan) {
        HGATestEpisodeSwipeOwner *owner=weakSelf;
        owner.swipeChecks++;
        return !owner.needsGesture || pan!=nil;
    };
}
- (void)openEpisodes:(UIControl *)sender { self.episodeTaps++; }
@end

@interface SSBizVideoImpl : NSObject
+ (void)setLeftSlideToShortsListVCWithParentVC:(HGATestEpisodeSwipeOwner *)owner;
@end
@implementation SSBizVideoImpl
+ (void)setLeftSlideToShortsListVCWithParentVC:(HGATestEpisodeSwipeOwner *)owner { [owner installLeftSwipe]; }
@end

@interface SSShortVideoGestureComponent : NSObject
- (void)setupPanGestureTowardsLeftEnterOtherPage:(HGATestEpisodeSwipeContext *)context;
@end
@implementation SSShortVideoGestureComponent
- (void)setupPanGestureTowardsLeftEnterOtherPage:(HGATestEpisodeSwipeContext *)context {
    [(HGATestEpisodeSwipeOwner *)context.viewController installLeftSwipe];
}
@end

static void HGRunEpisodeSwipeDecisionChecks(void) {
    HGATestEpisodeSwipeOwner *home=[HGATestEpisodeSwipeOwner new];
    HGATestEpisodeSwipeOwner *list=[HGATestEpisodeSwipeOwner new];
    HGATestEpisodeSwipeContext *context=[HGATestEpisodeSwipeContext new];
    context.viewController=list;
    SSShortVideoGestureComponent *component=[SSShortVideoGestureComponent new];
    [SSBizVideoImpl setLeftSlideToShortsListVCWithParentVC:home];
    [component setupPanGestureTowardsLeftEnterOtherPage:context];
    home.needsGesture=YES;list.needsGesture=YES;
    UIPanGestureRecognizer *pan=[UIPanGestureRecognizer new];
    Check(home.ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock(pan) &&
        !list.ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock(nil) &&
        home.swipeChecks==1 && list.swipeChecks==1,
        @"both verified swipe setups preserve the native gesture decision and its argument by default");

    HGAppearanceSet(@"player.disableEpisodeSwipe",@YES,nil);
    Check(!home.ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock(pan) &&
        !list.ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock(pan) &&
        home.swipeChecks==1 && list.swipeChecks==1,
        @"changing the episode switch blocks both installed directional pushes before they call the original");
    UIControl *episodeButton=[UIControl new];
    [episodeButton addTarget:home action:@selector(openEpisodes:) forControlEvents:UIControlEventTouchUpInside];
    [episodeButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    Check(home.episodeTaps==1,@"the explicit episode button still opens the episode view");

    [SSBizVideoImpl setLeftSlideToShortsListVCWithParentVC:home];
    Check(!home.ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock(pan) && home.swipeChecks==1,
        @"a recreated home swipe preserves the current switch value");
    HGAppearanceSet(@"player.disableEpisodeSwipe",@NO,nil);
    Check(home.ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock(pan) &&
        list.ss_shouldBeginPushInteractiveTransitionDirectionHorizontalBlock(pan) && home.swipeChecks==2 && list.swipeChecks==2,
        @"switching back restores both native gesture decisions without recreating the screens");
}

@interface FQTheaterHeaderBgView : UIView @end
@implementation FQTheaterHeaderBgView @end

@interface HGAMineProfileHandleFixture : NSObject
@property(nonatomic,strong) UIView *titleBarView;
@property(nonatomic,strong) UIView *contentView;
@end
@implementation HGAMineProfileHandleFixture @end

@interface SSVideoSeriesFeedHeaderSearchView : UIView
@property(nonatomic,strong) UIView *searchView;
@property(nonatomic,strong) UIView *searchBgView;
@property(nonatomic,strong) UIView *imageSearchContainer;
@property(nonatomic,strong) UIView *searchButtonSlotView;
@end
@implementation SSVideoSeriesFeedHeaderSearchView @end
@interface HGAFinderRecognitionFixture : UIView
@property(nonatomic,strong) UIView *separatorView;
@property(nonatomic,strong) UIImageView *cameraIconView;
@property(nonatomic,strong) UILabel *textLabel;
@end
@implementation HGAFinderRecognitionFixture @end
static char HGAFixtureHeaderAnimationKey;
@implementation SSVideoSeriesFeedHeaderView (PageChromeFixture)
- (void)setupSideBarViewIfNeeded {self.sideBar.hidden=NO;}
- (void)relayoutHeaderWithSearchBar {
    SSVideoSeriesFeedHeaderSearchView *search=(id)self.searchViewContainer;
    search.searchButtonSlotView.hidden=NO;
}
- (BOOL)isHeaderViewLayoutAnimating {
    return [objc_getAssociatedObject(self,&HGAFixtureHeaderAnimationKey) boolValue];
}
- (void)tryShowSearchIconWithInteract:(BOOL)interactive ratio:(double)ratio toShowSearchIcon:(BOOL)visible animated:(BOOL)animated {
    objc_setAssociatedObject(self,&HGAFixtureHeaderAnimationKey,@(animated),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    [self applySearchIconVisible:visible tabContainerTop:0];
}
- (void)applySearchIconVisible:(BOOL)visible tabContainerTop:(double)top {
    SSVideoSeriesFeedHeaderSearchView *search=(id)self.searchViewContainer;
    self.sideBar.hidden=!visible;
    search.alpha=visible ? 1 : 0;
    search.searchButtonSlotView.hidden=!visible;
    if (!visible && [self isHeaderViewLayoutAnimating]) {
        CABasicAnimation *fade=[CABasicAnimation animationWithKeyPath:@"opacity"];
        fade.fromValue=@1;fade.toValue=@0;fade.duration=10;
        [self.sideBar.layer addAnimation:fade forKey:@"opacity"];
    }
}
- (void)finishSearchIconVisibilityTransition:(BOOL)visible {
    objc_setAssociatedObject(self,&HGAFixtureHeaderAnimationKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    [self applySearchIconVisible:visible tabContainerTop:0];
}
@end
@interface SSRootViewController : UIViewController
@property(nonatomic,strong) UIViewController *nativeStatusBarChild;
@end
@implementation SSRootViewController
- (UIViewController *)childViewControllerForStatusBarHidden { return self.nativeStatusBarChild; }
- (BOOL)prefersStatusBarHidden { return YES; }
@end

@interface HGAPadSceneWindowFixture : UIWindow
@property(nonatomic) CGRect mockSceneBounds;
- (CGRect)hga_effectiveSceneBounds;
@end
@implementation HGAPadSceneWindowFixture
- (CGRect)hga_effectiveSceneBounds { return self.mockSceneBounds; }
@end

@interface HGAPadInvalidateCountingFlowLayout : UICollectionViewFlowLayout
@property(nonatomic) NSUInteger invalidationCount;
@end
@implementation HGAPadInvalidateCountingFlowLayout
- (void)invalidateLayout {
    self.invalidationCount++;
    [super invalidateLayout];
}
@end

@interface HGASplashHeaderPadWindow : UIWindow
@property(nonatomic) UIEdgeInsets mockSafeInsets;
@end
@implementation HGASplashHeaderPadWindow
- (UIEdgeInsets)safeAreaInsets { return self.mockSafeInsets; }
@end
@interface FQVShortVideoCell : UICollectionViewCell
@end
@implementation FQVShortVideoCell
@end

@interface FQVShortVideoListVCUIComponent : NSObject
@property(nonatomic,weak) UIViewController *viewController;
@property(nonatomic) CGSize nativeVideoSize;
@property(nonatomic) CGFloat landscapeOffsetX;
- (CGSize)videoSize;
@end
@implementation FQVShortVideoListVCUIComponent
- (CGSize)videoSize { return self.nativeVideoSize; }
@end

@interface FQVShortVideoListVCViewControllerComponent : NSObject
@property(nonatomic,weak) UIViewController *viewController;
@property(nonatomic) BOOL isTransitioning;
@end
@implementation FQVShortVideoListVCViewControllerComponent @end

@interface HGAPadRotationPlayerFixture : NSObject
@property(nonatomic,strong) FQVShortVideoListVCViewControllerComponent *vcComponent;
@property(nonatomic,strong) FQVShortVideoListVCPlayerComponent *playerComponent;
@property(nonatomic,strong) FQVShortVideoListVCUIComponent *uiComponent;
@end
@implementation HGAPadRotationPlayerFixture
- (id)uiContext {return self.uiComponent;}
@end

@interface HGAPadRotationListFixture : FQVShortVideoListViewController
@property(nonatomic,strong) HGAPadRotationPlayerFixture *listPlayer;
@end
@implementation HGAPadRotationListFixture @end

@interface SSShortVideoBottomInsertView (HGASplitWidthFixture)
- (CGFloat)bottomContainerViewWidth;
@end
@implementation SSShortVideoBottomInsertView (HGASplitWidthFixture)
- (CGFloat)bottomContainerViewWidth {
    HGAPadRotationPlayerFixture *context=HGReadObjectGetter(self,"vcContext");
    return 480.0*context.uiComponent.videoSize.width/1180.0;
}
@end
@interface HGASplitTrayFixture : SSShortVideoBottomInsertView
@property(nonatomic,strong) HGAPadRotationPlayerFixture *vcContext;
@end
@implementation HGASplitTrayFixture @end

@interface SSShortVideoBaseLeftContainerView : FQVShortVideoBaseLeftContainerView
@property(nonatomic) BOOL hasVisibleHotComment,titleHasExpanded;
@property(nonatomic) NSUInteger resizeCount;
- (void)refreshLeftContainerViewLayoutForResizing;
@end
@implementation SSShortVideoBaseLeftContainerView
- (void)refreshLeftContainerViewLayoutForResizing {
    self.resizeCount++;
    self.expandedLabel.alpha=1;
    if(self.hasVisibleHotComment && !self.titleHasExpanded)self.expandedLabel.alpha=0;
}
@end

// The 7.4.5.33 list has one item per IGList section. Item sizes come from
// collection.bounds and the layout can still have its previous page attributes.
@interface HGAPadPageLayout : UICollectionViewLayout <UICollectionViewDataSource>
@property(nonatomic) CGSize pageSize;
@end
@implementation HGAPadPageLayout
- (NSInteger)numberOfSectionsInCollectionView:(UICollectionView *)collection { return 12; }
- (NSInteger)collectionView:(UICollectionView *)collection numberOfItemsInSection:(NSInteger)section { return 1; }
- (UICollectionViewCell *)collectionView:(UICollectionView *)collection cellForItemAtIndexPath:(NSIndexPath *)path {
    return [collection dequeueReusableCellWithReuseIdentifier:@"page" forIndexPath:path];
}
- (void)invalidateLayout {
    self.pageSize=CGSizeZero;
    [super invalidateLayout];
}
- (void)prepareLayout {
    [super prepareLayout];
    if(CGSizeEqualToSize(self.pageSize,CGSizeZero))self.pageSize=self.collectionView.bounds.size;
}
- (CGSize)collectionViewContentSize {
    return CGSizeMake(self.pageSize.width,self.pageSize.height*self.collectionView.numberOfSections);
}
- (UICollectionViewLayoutAttributes *)layoutAttributesForItemAtIndexPath:(NSIndexPath *)path {
    UICollectionViewLayoutAttributes *attributes=[UICollectionViewLayoutAttributes layoutAttributesForCellWithIndexPath:path];
    attributes.frame=CGRectMake(0,path.section*self.pageSize.height,self.pageSize.width,self.pageSize.height);
    return attributes;
}
- (NSArray<UICollectionViewLayoutAttributes *> *)layoutAttributesForElementsInRect:(CGRect)rect {
    NSMutableArray *result=[NSMutableArray array];
    for(NSInteger section=0;section<self.collectionView.numberOfSections;section++) {
        NSIndexPath *path=[NSIndexPath indexPathForItem:0 inSection:section];
        UICollectionViewLayoutAttributes *attributes=[self layoutAttributesForItemAtIndexPath:path];
        if(CGRectIntersectsRect(rect,attributes.frame))[result addObject:attributes];
    }
    return result;
}
@end

// setIsTransitioning:NO posts the final geometry pass on the main queue.
// A timed run-loop turn can expire before that block runs on a busy simulator.
static void HGATestDrainRotationSettlement(void) {
    __block BOOL drained=NO;
    dispatch_async(dispatch_get_main_queue(),^{ drained=YES; });
    CFTimeInterval limit=CACurrentMediaTime()+1.0;
    while(!drained && CACurrentMediaTime()<limit)
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,false);
    Check(drained,@"the native rotation completion returned before measuring the feed");
}

static void HGATestPadPageRotation(HGAPadSceneWindowFixture *window,UIViewController *host,
                                  CGFloat reservedHeight,BOOL viewportAlreadyResized,BOOL attributesAlreadyResized) {
    CGRect landscape=CGRectMake(0,0,1180,820),portrait=CGRectMake(0,0,820,1180);
    CGFloat oldHeight=820-reservedHeight,newHeight=1180-reservedHeight;
    window.mockSceneBounds=landscape;
    window.frame=landscape;
    HGAPadRotationListFixture *page=[HGAPadRotationListFixture new];
    page.listPlayer=[HGAPadRotationPlayerFixture new];
    FQVShortVideoListVCViewControllerComponent *rotation=[FQVShortVideoListVCViewControllerComponent new];
    rotation.viewController=page;
    page.listPlayer.vcComponent=rotation;
    [host addChildViewController:page];
    page.view.frame=landscape;
    [host.view addSubview:page.view];
    [page didMoveToParentViewController:host];
    HGAPadPageLayout *layout=[HGAPadPageLayout new];
    FQVCollectionView *feed=[[FQVCollectionView alloc] initWithFrame:CGRectMake(0,0,1180,oldHeight)
                                                collectionViewLayout:layout];
    feed.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    feed.pagingEnabled=YES;
    [feed registerClass:FQVShortVideoCell.class forCellWithReuseIdentifier:@"page"];
    feed.dataSource=layout;
    [page.view addSubview:feed];
    [feed reloadData];
    [feed layoutIfNeeded];
    NSInteger pageIndex=attributesAlreadyResized ? 10 : 4;
    NSIndexPath *current=[NSIndexPath indexPathForItem:0 inSection:pageIndex];
    [feed scrollToItemAtIndexPath:current atScrollPosition:UICollectionViewScrollPositionTop animated:NO];
    [feed layoutIfNeeded];
    [page viewDidLayoutSubviews];
    BOOL startedOnPage=CGPointEqualToPoint(feed.contentOffset,CGPointMake(0,pageIndex*oldHeight)) &&
        [feed cellForItemAtIndexPath:current]!=nil;

    FQVShortVideoListVCUIComponent *component=[FQVShortVideoListVCUIComponent new];
    component.viewController=page;
    component.nativeVideoSize=portrait.size;
    rotation.isTransitioning=YES;
    BOOL preservedNativeRotationTarget=CGSizeEqualToSize(component.videoSize,portrait.size);
    // UIKit may write the destination window rect before publishing scene geometry.
    window.frame=portrait;
    BOOL forwardedNativeWindowFrame=CGRectEqualToRect(window.frame,portrait) &&
        CGSizeEqualToSize(window.bounds.size,portrait.size);
    page.view.frame=portrait;
    feed.frame=CGRectMake(0,0,820,viewportAlreadyResized ? newHeight : oldHeight);
    // Recreate the last landscape layout transaction arriving after the resize.
    layout.pageSize=attributesAlreadyResized ? CGSizeMake(820,newHeight) : CGSizeMake(1180,oldHeight);
    feed.contentOffset=CGPointMake(0,pageIndex*oldHeight);
    CGRect nativeTransitionFrame=feed.frame;
    [page viewDidLayoutSubviews];
    BOOL deferredDuringNativeRotation=CGRectEqualToRect(feed.frame,nativeTransitionFrame) &&
        fabs(feed.contentOffset.y-pageIndex*oldHeight)<0.5;
    rotation.isTransitioning=NO;
    [page viewDidLayoutSubviews];
    BOOL waitedForCollectionLayout=fabs(feed.contentOffset.y-pageIndex*oldHeight)<0.5;
    HGATestDrainRotationSettlement();
    [window layoutSubviews];
    BOOL keptNativeWindowWhileSceneCatchesUp=CGRectEqualToRect(window.frame,portrait) &&
        CGSizeEqualToSize(window.bounds.size,portrait.size);
    window.mockSceneBounds=portrait;
    [window layoutSubviews];
    [page viewDidLayoutSubviews];
    Layout(feed);
    CGRect expectedPage=CGRectMake(0,pageIndex*newHeight,820,newHeight);
    UICollectionViewCell *visible=[feed cellForItemAtIndexPath:current];
    component.nativeVideoSize=CGSizeMake(1180,oldHeight);
    BOOL correctedNativeStride=CGSizeEqualToSize(component.videoSize,expectedPage.size);
    component.nativeVideoSize=CGSizeMake(820,newHeight-12);
    BOOL preservedNativeSize=CGSizeEqualToSize(component.videoSize,component.nativeVideoSize);
    BOOL anchored=CGSizeEqualToSize(feed.bounds.size,expectedPage.size) &&
        CGRectEqualToRect([layout layoutAttributesForItemAtIndexPath:current].frame,expectedPage) &&
        visible && CGRectEqualToRect(visible.frame,expectedPage) && fabs(feed.contentOffset.y-pageIndex*newHeight)<0.5;

    NSInteger nextIndex=pageIndex+1;
    NSIndexPath *next=[NSIndexPath indexPathForItem:0 inSection:nextIndex];
    [feed scrollToItemAtIndexPath:next atScrollPosition:UICollectionViewScrollPositionTop animated:NO];
    [feed layoutIfNeeded];
    UICollectionViewCell *nextCell=[feed cellForItemAtIndexPath:next];
    BOOL paged=nextCell && CGRectEqualToRect(nextCell.frame,CGRectMake(0,nextIndex*newHeight,820,newHeight)) &&
        fabs(feed.contentOffset.y-nextIndex*newHeight)<0.5;
    Check(startedOnPage && deferredDuringNativeRotation && waitedForCollectionLayout && anchored && paged,[NSString stringWithFormat:
        @"iPad portrait return preserves page %ld after the collection layout and scrolls to the next page with %.0f pt reservation and %@ viewport",
        (long)pageIndex,reservedHeight,attributesAlreadyResized ? @"resized with current attributes" :
            (viewportAlreadyResized ? @"resized" : @"width-first")]);
    Check(preservedNativeRotationTarget && forwardedNativeWindowFrame && keptNativeWindowWhileSceneCatchesUp,
        @"iPad portrait rotation preserves the native future stride and window geometry while the scene still reports landscape");
    window.mockSceneBounds=landscape;
    window.frame=landscape;
    page.view.frame=landscape;
    feed.frame=CGRectMake(0,0,1180,newHeight);
    layout.pageSize=CGSizeMake(820,newHeight);
    feed.contentOffset=CGPointMake(0,nextIndex*newHeight);
    [page viewDidLayoutSubviews];
    [feed layoutIfNeeded];
    [feed layoutIfNeeded];
    Check(fabs(feed.contentOffset.y-nextIndex*oldHeight)<0.5 &&
        CGRectEqualToRect([feed cellForItemAtIndexPath:next].frame,CGRectMake(0,nextIndex*oldHeight,1180,oldHeight)),
        @"a second rotation anchors the current selection on the new page stride");
    Check(correctedNativeStride && preservedNativeSize,
        @"the list component supplies portrait stride to native scroll targeting and preserves a current-orientation size");
    [page willMoveToParentViewController:nil];
    [page.view removeFromSuperview];
    [page removeFromParentViewController];
}

@interface HGAObservedHeaderFixture : SSVideoSeriesFeedHeaderView @end
@implementation HGAObservedHeaderFixture @end
@interface FQTheaterViewController : UIViewController
@property(nonatomic,strong) UIView *searchView;
@property(nonatomic,strong) UIView *searchBgView;
@property(nonatomic,strong) UIView *imageSearchContainer;
@property(nonatomic,strong) HGAFinderRecognitionFixture *normalImageSearchView;
@property(nonatomic,strong) UIView *aiSearchEntranceView;
@property(nonatomic,strong) UIImageView *aiSearchEntranceImageView;
@property(nonatomic,strong) UIView *tabContainer;
- (void)relayoutHeader;
@end
@implementation FQTheaterViewController
- (void)relayoutHeader {
    self.searchBgView.backgroundColor=UIColor.systemGrayColor;
    self.normalImageSearchView.separatorView.hidden=NO;
}
@end
@interface HGAObservedTheaterFixture : FQTheaterViewController @end
@implementation HGAObservedTheaterFixture @end
@interface SSBookStoreEntranceView : UIView
@property(nonatomic,strong) UILabel *nameLabel;
@property(nonatomic,strong) UIImageView *bgImgView;
@property(nonatomic,strong) UIImageView *iconImgView;
@property(nonatomic,copy) NSString *model;
@property(nonatomic) NSUInteger backgroundGetterCalls;
@end
@implementation SSBookStoreEntranceView
@synthesize bgImgView=_bgImgView;
- (UIImageView *)bgImgView {
    self.backgroundGetterCalls++;
    return _bgImgView;
}
- (void)setModel:(NSString *)model {
    _model=[model copy];
    self.nameLabel.text=model;
    _bgImgView.hidden=NO;
}
@end
@interface FQFeedTabFilterPanelEntranceView : UIView
@property(nonatomic,strong) UIImageView *backgroundView;
@end
@implementation FQFeedTabFilterPanelEntranceView @end
@interface HGAFinderGoldenItemFixture : NSObject
@property(nonatomic,copy) NSString *text;
@end
@implementation HGAFinderGoldenItemFixture @end
@interface SSVideoDistributionGoldenPositionModel : NSObject
@property(nonatomic,copy) NSArray *goldenLineItemArr;
@end
@implementation SSVideoDistributionGoldenPositionModel @end
@interface HGAFinderLayoutData : NSObject
@property(nonatomic,copy) NSArray *sectionModels;
@property(nonatomic,copy) NSArray *cellModels;
@end
@implementation HGAFinderLayoutData @end
@interface FQFeedListView : UIView
@property(nonatomic,strong) HGAFinderLayoutData *dataSource;
@end
@implementation FQFeedListView
- (CGFloat)heightForRowAtIndexPathWithCollectionView:(UICollectionView *)list layout:(id)layout indexPath:(NSIndexPath *)path itemWidth:(CGFloat)width { return 32; }
- (UIEdgeInsets)insetForSectionWithCollectionView:(UICollectionView *)list layout:(id)layout section:(NSInteger)section { return UIEdgeInsetsMake(0,12,12,12); }
@end
@interface SSVideoDistributionGoldenPositionSubCell : UICollectionViewCell
@property(nonatomic,strong) UIView *innerContentView;
@property(nonatomic,strong) UIImageView *backgroundImageView;
@property(nonatomic,strong) UIView *borderView;
@property(nonatomic,strong) UILabel *titleLabel;
@property(nonatomic,strong) UIImageView *iconImgView;
@property(nonatomic,strong) HGAFinderGoldenItemFixture *itemData;
- (void)setData:(HGAFinderGoldenItemFixture *)item styleConfig:(id)config;
- (void)onDarkModeChange:(BOOL)dark;
@end
@implementation SSVideoDistributionGoldenPositionSubCell
- (void)setData:(HGAFinderGoldenItemFixture *)item styleConfig:(id)config {
    self.itemData=item;
    self.titleLabel.text=item.text;
    [self onDarkModeChange:NO];
}
- (void)onDarkModeChange:(BOOL)dark {
    UIColor *paint=dark ? UIColor.systemGrayColor : UIColor.whiteColor;
    self.backgroundColor=paint;
    self.contentView.backgroundColor=paint;
    self.innerContentView.backgroundColor=paint;
    self.backgroundImageView.hidden=NO;
    self.borderView.hidden=NO;
}
@end
@interface SSVideoDistributionGoldenPositionCell : UICollectionViewCell <UICollectionViewDelegateFlowLayout>
@property(nonatomic,strong) UICollectionView *collectionView;
@property(nonatomic,strong) SSVideoDistributionGoldenPositionModel *model;
@end
@implementation SSVideoDistributionGoldenPositionCell
- (CGSize)collectionView:(UICollectionView *)collection layout:(UICollectionViewLayout *)layout
   sizeForItemAtIndexPath:(NSIndexPath *)path { return CGSizeMake(98,32); }
- (void)collectionView:(UICollectionView *)collection willDisplayCell:(UICollectionViewCell *)cell
    forItemAtIndexPath:(NSIndexPath *)indexPath {
    SSVideoDistributionGoldenPositionSubCell *shortcut=(id)cell;
    shortcut.contentView.backgroundColor=UIColor.systemGrayColor;
    shortcut.borderView.hidden=NO;
}
@end
@interface SSKMPRankDetailPageViewController : UIViewController
@property(nonatomic,strong) UIView *kmpContentView;
@end
@implementation SSKMPRankDetailPageViewController @end
@interface SSMine737KMPRootView : UIView
@property(nonatomic,strong) UIView *sidebarView;
@end
@implementation SSMine737KMPRootView @end
@interface SSMyUser637NestedContainerScrollView : UIScrollView @end
@implementation SSMyUser637NestedContainerScrollView @end
@interface HGAMineGridDataSourceFixture : NSObject <UICollectionViewDataSource>
@property(nonatomic) NSInteger count;
@end
@implementation HGAMineGridDataSourceFixture
- (NSInteger)collectionView:(UICollectionView *)collectionView numberOfItemsInSection:(NSInteger)section {
    return self.count;
}
- (__kindof UICollectionViewCell *)collectionView:(UICollectionView *)collectionView
                           cellForItemAtIndexPath:(NSIndexPath *)indexPath {
    UICollectionViewCell *cell=[collectionView dequeueReusableCellWithReuseIdentifier:@"mineCard" forIndexPath:indexPath];
    cell.contentView.backgroundColor=UIColor.systemBlueColor;
    return cell;
}
@end
@interface SSMyUser637TabsView : UIView
@property(nonatomic,strong) UIButton *searchBtn;
@property(nonatomic,weak) UIView *currentVCScrollView;
@property(nonatomic) NSUInteger listReads;
@end
@implementation SSMyUser637TabsView
@synthesize currentVCScrollView=_currentVCScrollView;
- (UIView *)currentVCScrollView { self.listReads++; return _currentVCScrollView; }
@end
@interface SSVideoFilterPanelEntranceView : UIView
@property(nonatomic,strong) UIView *backgroundView;
@end
@implementation SSVideoFilterPanelEntranceView @end
@interface FQReaderSaaSBaseButton : UIButton @end
@implementation FQReaderSaaSBaseButton @end

@interface SSMinePageKMPFunctionDepend : NSObject
@property(nonatomic,copy) NSArray *items;
- (NSArray *)functionItems;
- (NSArray *)getFunctionSnapshot;
@end
@implementation SSMinePageKMPFunctionDepend
- (NSArray *)functionItems { return self.items; }
- (NSArray *)getFunctionSnapshot { return self.functionItems; }
@end

@interface HGAMineShortcutFixture : NSObject
@property(nonatomic,copy) NSString *title;
@property(nonatomic,copy) NSString *subtitle;
@property(nonatomic,copy) NSString *backgroundPic;
@property(nonatomic,copy) NSString *imageUrl;
@end
@implementation HGAMineShortcutFixture @end

@interface HGAMineTitleHandleFixture : NSObject
@property(nonatomic,strong) UIView *titleBarView;
@end
@implementation HGAMineTitleHandleFixture @end

@interface HGAMineSidebarSnapshotFixture : NSObject
@property(nonatomic) signed char isVisible;
@property(nonatomic) signed char showRedDot;
@end
static id HGACopyMineSidebarFixture(id self,SEL cmd,signed char visible,signed char red) {
    HGAMineSidebarSnapshotFixture *result=[HGAMineSidebarSnapshotFixture new];
    result.isVisible=visible;result.showRedDot=red;
    return result;
}
@implementation HGAMineSidebarSnapshotFixture
+ (void)initialize {
    if(self==HGAMineSidebarSnapshotFixture.class)
        class_addMethod(self,sel_registerName("doCopyIsVisible:showRedDot:"),(IMP)HGACopyMineSidebarFixture,"@18@0:8c16c17");
}
@end
@interface SSMinePageKMPDepend : NSObject
@property(nonatomic,weak) UIViewController *host;
@property(nonatomic) CGFloat sidebarInset;
@property(nonatomic) NSUInteger sidebarInsetCalls;
- (void)updateSidebarTopInset:(CGFloat)inset;
@property(nonatomic,strong) NSMutableDictionary *controllerHandle;
@property(nonatomic,strong) NSMutableDictionary *badgeVisibility;
- (void)updateSidebarItemRedDotForCellType:(NSInteger)type show:(BOOL)shown;
- (void)attachControllerHandle:(NSMutableDictionary *)handle;
- (void)setSidebarItemVisibleForCellType:(NSInteger)type visible:(BOOL)visible;
- (void)notifyFunctionDataChanged;
- (void)notifySidebarEntryStateChanged;
@end
@implementation SSMinePageKMPDepend
- (void)updateSidebarTopInset:(CGFloat)inset { self.sidebarInset=inset; self.sidebarInsetCalls++; }
- (void)updateSidebarItemRedDotForCellType:(NSInteger)type show:(BOOL)shown { self.badgeVisibility[@(type)]=@(shown); }
- (void)attachControllerHandle:(NSMutableDictionary *)handle { self.controllerHandle=handle; }
- (void)setSidebarItemVisibleForCellType:(NSInteger)type visible:(BOOL)visible { self.controllerHandle[@(type)]=@(visible); }
- (void)notifyFunctionDataChanged {}
- (void)notifySidebarEntryStateChanged {}
@end
@interface SSMineWorksKMPPublishEntranceController : NSObject
@property(nonatomic,strong) UIView *hostView;
@property(nonatomic,strong) UIButton *publishButton;
@property(nonatomic) BOOL loggedIn;
- (void)updateVisibility;
@end
@implementation SSMineWorksKMPPublishEntranceController
- (void)updateVisibility { self.publishButton.hidden=!self.loggedIn; }
@end
@interface SSMineWorksKMPSubViewController : UIViewController
- (void)handleFirstFrameRendered;
@end
@implementation SSMineWorksKMPSubViewController
- (void)handleFirstFrameRendered {}
@end

@interface SSMine737KMPViewController : UIViewController
@property(nonatomic) CGFloat minePageKMPContentHeight;
@property(nonatomic) BOOL updatingMinePageKMPLayout;
@property(nonatomic,weak) UIScrollView *scrollView;
@property(nonatomic,weak) UIView *bottomView;
@property(nonatomic,strong) HGAMineTitleHandleFixture *minePageKMPHandle;
@property(nonatomic,strong) SSMinePageKMPDepend *minePageKMPDepend;
@property(nonatomic,strong) HGAMineSidebarSnapshotFixture *sidebarSnapshot;
@property(nonatomic) NSUInteger sidebarOpens;
@property(nonatomic) BOOL nativeSkinAvailable;
- (BOOL)shouldShowSkinSwitch;
- (HGAMineSidebarSnapshotFixture *)minePageKMPSidebarEntrySnapshot:(id)depend;
- (void)minePageKMPDepend:(id)depend setSidebarOpen:(BOOL)open;
@end
@implementation SSMine737KMPViewController
- (BOOL)shouldShowSkinSwitch { return self.nativeSkinAvailable; }
- (HGAMineSidebarSnapshotFixture *)minePageKMPSidebarEntrySnapshot:(id)depend {return self.sidebarSnapshot;}
- (void)minePageKMPDepend:(id)depend setSidebarOpen:(BOOL)open {
    if(depend==self.minePageKMPDepend && open)self.sidebarOpens++;
}
@end

@protocol HGATestComposeRenderer <NSObject>
@property(nonatomic) BOOL disableRendering;
@property(nonatomic) BOOL isApplicationActive;
@property(nonatomic,readonly) NSUInteger redrawCount;
- (void)needRedraw;
@end
static char HGATestComposeDisabledKey,HGATestComposeActiveKey,HGATestComposeRedrawsKey;
static BOOL HGATestComposeGetDisabled(id self,SEL cmd) {
    return [objc_getAssociatedObject(self,&HGATestComposeDisabledKey) boolValue];
}
static void HGATestComposeSetDisabled(id self,SEL cmd,BOOL disabled) {
    objc_setAssociatedObject(self,&HGATestComposeDisabledKey,@(disabled),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static BOOL HGATestComposeGetActive(id self,SEL cmd) {
    NSNumber *v=objc_getAssociatedObject(self,&HGATestComposeActiveKey);
    return v ? v.boolValue : YES;
}
static void HGATestComposeSetActive(id self,SEL cmd,BOOL active) {
    objc_setAssociatedObject(self,&HGATestComposeActiveKey,@(active),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static void HGATestComposeNeedRedraw(id self,SEL cmd) {
    if([objc_getAssociatedObject(self,&HGATestComposeDisabledKey) boolValue])return;
    NSUInteger n=[objc_getAssociatedObject(self,&HGATestComposeRedrawsKey) unsignedIntegerValue]+1;
    objc_setAssociatedObject(self,&HGATestComposeRedrawsKey,@(n),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static NSUInteger HGATestComposeRedrawCount(id self,SEL cmd) {
    return [objc_getAssociatedObject(self,&HGATestComposeRedrawsKey) unsignedIntegerValue];
}

static Class HGAPageFixtureViewClass(const char *name) {
    Class type=objc_getClass(name);
    if(type)return type;
    type=objc_allocateClassPair(UIView.class,name,0);
    if(!strcmp(name,"DanceUICompose.ComposeRenderingUIViewImpl")) {
        class_addMethod(type,sel_registerName("disableRendering"),(IMP)HGATestComposeGetDisabled,"B16@0:8");
        class_addMethod(type,sel_registerName("setDisableRendering:"),(IMP)HGATestComposeSetDisabled,"v20@0:8B16");
        class_addMethod(type,sel_registerName("isApplicationActive"),(IMP)HGATestComposeGetActive,"B16@0:8");
        class_addMethod(type,sel_registerName("setIsApplicationActive:"),(IMP)HGATestComposeSetActive,"v20@0:8B16");
        class_addMethod(type,sel_registerName("needRedraw"),(IMP)HGATestComposeNeedRedraw,"v16@0:8");
        class_addMethod(type,sel_registerName("redrawCount"),(IMP)HGATestComposeRedrawCount,"Q16@0:8");
    }
    objc_registerClassPair(type);
    return type;
}

static FQRJXCategoryTitleCell *PageChromeTitle(UIView *container,NSString *title,CGFloat x) {
    Class cellClass=[container isKindOfClass:SSHGBookStoreCategoryTitleView.class] ?
        SSHGBookStoreCategoryTitleCell.class : FQRJXCategoryTitleCell.class;
    FQRJXCategoryTitleCell *cell=[[cellClass alloc] initWithFrame:CGRectMake(x,0,52,32)];
    cell.titleLabel=[[UILabel alloc] initWithFrame:cell.contentView.bounds];
    cell.titleLabel.text=title;
    [cell.contentView addSubview:cell.titleLabel];[container addSubview:cell];Layout(cell);
    return cell;
}

static UIView *PageChromeControl(UIView *parent,CGRect frame) {
    UIView *view=[[UIView alloc] initWithFrame:frame];
    view.backgroundColor=UIColor.systemGrayColor;
    [parent addSubview:view];
    return view;
}

static void HGReportChannelLayout(NSString *phase, SSHGBookStoreCategoryTitleView *categories,
        UIView *header, UIView *line, UIView *pill) {
    UICollectionView *list = categories.collectionView;
    UICollectionViewFlowLayout *flow = (id)list.collectionViewLayout;
    NSIndexPath *comicPath = [NSIndexPath indexPathForItem:1 inSection:0];
    NSIndexPath *recPath = [NSIndexPath indexPathForItem:3 inSection:0];
    CGRect comic = [list layoutAttributesForItemAtIndexPath:comicPath].frame;
    CGRect rec = [list layoutAttributesForItemAtIndexPath:recPath].frame;
    FQRJXCategoryTitleCell *cell = (id)[list cellForItemAtIndexPath:recPath];
    NSIndexPath *hit = [list indexPathForItemAtPoint:CGPointMake(CGRectGetMidX(comic),CGRectGetMidY(comic))];
    NSLog(@"HEADER_GEOMETRY %@ titles=%@ bounds=%@ adjustedInset=%@ delegateMatch=%d direction=%ld estimate=%@ "
           "delegateComic=%@ delegateHidden=%@ lineSpacing=%g itemSpacing=%g inset=%@ attrs=%@/%@ target=%@/%@ "
           "label=%@ pill=%@ line=%@ centerInList=%@ lineAnimations=%@ hit=%@ nativeTap=%ld selected=%ld",
        phase, categories.titles, NSStringFromCGRect(list.bounds), NSStringFromUIEdgeInsets(list.adjustedContentInset),
        list.delegate == categories, (long)flow.scrollDirection, NSStringFromCGSize(flow.estimatedItemSize),
        NSStringFromCGSize([categories collectionView:list layout:flow sizeForItemAtIndexPath:comicPath]),
        NSStringFromCGSize([categories collectionView:list layout:flow sizeForItemAtIndexPath:[NSIndexPath indexPathForItem:0 inSection:0]]),
        [categories collectionView:list layout:flow minimumLineSpacingForSectionAtIndex:0],
        [categories collectionView:list layout:flow minimumInteritemSpacingForSectionAtIndex:0],
        NSStringFromUIEdgeInsets([categories collectionView:list layout:flow insetForSectionAtIndex:0]),
        NSStringFromCGRect(comic), NSStringFromCGRect(rec), NSStringFromCGRect([categories getTargetCellFrame:1]),
        NSStringFromCGRect([categories getTargetSelectedCellFrame:3 selectedType:1]),
        NSStringFromCGRect([cell.titleLabel convertRect:cell.titleLabel.bounds toView:header]),
        NSStringFromCGRect(pill.frame), NSStringFromCGRect([line convertRect:line.bounds toView:header]),
        NSStringFromCGPoint([line.superview convertPoint:line.center toView:list]), line.layer.animationKeys,
        hit, (long)categories.lastNativeTap, (long)categories.selectedIndex);
}

static void VerifyPageChrome(UIView *root,SSTabBar *bar,SSTabBarController *host) {
    NSString *material=@"honggo.appearance.material";
    SSVideoSeriesFeedHeaderView *header=[[HGAObservedHeaderFixture alloc]
        initWithFrame:CGRectMake(0,64,CGRectGetWidth(bar.bounds),44)];
    [root addSubview:header];
    header.sideBar=PageChromeControl(header,CGRectMake(16,10,24,24));
    UIView *tabContainer=PageChromeControl(header,CGRectMake((CGRectGetWidth(header.bounds)-266)/2,0,266,44));
    SSHGBookStoreCategoryTitleView *channels=[[SSHGBookStoreCategoryTitleView alloc] initWithFrame:tabContainer.bounds];
    header.tabContainer=tabContainer;[tabContainer addSubview:channels];
    SSVideoSeriesFeedHeaderSearchView *search=[[SSVideoSeriesFeedHeaderSearchView alloc] initWithFrame:header.bounds];
    header.searchViewContainer=search;[header addSubview:search];
    search.searchButtonSlotView=PageChromeControl(search,CGRectMake(CGRectGetWidth(header.bounds)-40,10,24,24));
    CGRect nativeSearch=search.frame,nativeTabs=tabContainer.frame;
    NSArray *titles=@[@"关注",@"漫剧",@"真人剧",@"推荐"];
    channels.titles=titles;channels.selectedIndex=3;
    FQRJXCategoryListContainerView *listContainer=[[FQRJXCategoryListContainerView alloc]
        initWithFrame:CGRectMake(0,108,CGRectGetWidth(root.bounds),300)];
    UIScrollView *pageScroll=[[UIScrollView alloc] initWithFrame:listContainer.bounds];
    CGFloat pageWidth=CGRectGetWidth(pageScroll.bounds);
    pageScroll.contentSize=CGSizeMake(pageWidth*titles.count,CGRectGetHeight(pageScroll.bounds));
    pageScroll.pagingEnabled=YES;
    pageScroll.contentOffset=CGPointMake(pageWidth*3,0);
    channels.listContainer=listContainer;
    channels.contentScrollView=pageScroll;
    listContainer.contentScrollView=pageScroll;
    [listContainer addSubview:pageScroll];
    [root insertSubview:listContainer belowSubview:header];
    NSUInteger stockGestures=pageScroll.gestureRecognizers.count;
    UICollectionViewFlowLayout *flow = [UICollectionViewFlowLayout new];
    flow.scrollDirection = UICollectionViewScrollDirectionHorizontal;
    UICollectionView *categoryList = [[UICollectionView alloc] initWithFrame:channels.bounds collectionViewLayout:flow];
    [categoryList registerClass:SSHGBookStoreCategoryTitleCell.class forCellWithReuseIdentifier:@"channel"];
    categoryList.dataSource=channels; categoryList.delegate=channels; channels.collectionView=categoryList;
    [channels addSubview:categoryList];
    [categoryList reloadData]; Layout(categoryList);
    FQRJXCategoryIndicatorLineView *underline = [[FQRJXCategoryIndicatorLineView alloc] initWithFrame:CGRectMake(224,39,16,2)];
    [categoryList addSubview:underline];
    channels.indicators=@[underline];
    NSMutableArray *controls=[NSMutableArray arrayWithObject:header.sideBar];
    for(NSUInteger i=0;i<titles.count;i++) {
        UICollectionViewCell *cell = [categoryList cellForItemAtIndexPath:[NSIndexPath indexPathForItem:i inSection:0]];
        if (!cell) { Check(NO,@"home header fixture realizes all four native channel cells"); return; }
        [controls addObject:cell];
    }
    [controls addObject:search.searchButtonSlotView];
    Layout(header);Layout(channels);HGAppearanceLayoutDock(bar,host);
    UIView *headerGlass=Find(header,material);
    UIView *sidebarGlass=Find(header,@"honggo.appearance.header.sidebar");
    UIView *searchGlassTop=Find(header,@"honggo.appearance.header.search");
    CGRect left=[header.sideBar convertRect:header.sideBar.bounds toView:header];
    CGRect right=[search.searchButtonSlotView convertRect:search.searchButtonSlotView.bounds toView:header];
    Check(headerGlass && sidebarGlass && searchGlassTop &&
        CGRectGetHeight(sidebarGlass.frame)==38 && CGRectGetHeight(headerGlass.frame)==38 &&
        fabs(CGRectGetWidth(sidebarGlass.frame)-CGRectGetHeight(sidebarGlass.frame))<0.5 &&
        fabs(CGRectGetWidth(searchGlassTop.frame)-CGRectGetHeight(searchGlassTop.frame))<0.5 &&
        CGRectGetMinX(headerGlass.frame)>=CGRectGetMaxX(sidebarGlass.frame)+7.5 &&
        CGRectGetMaxX(headerGlass.frame)<=CGRectGetMinX(searchGlassTop.frame)-7.5 &&
        fabs(CGRectGetMidX(sidebarGlass.frame)-CGRectGetMidX(left))<0.5 &&
        fabs(CGRectGetMidX(searchGlassTop.frame)-CGRectGetMidX(right))<0.5 &&
        left.size.width==24 && right.size.width==24 && CGRectEqualToRect(search.frame,nativeSearch) &&
        CGRectEqualToRect(tabContainer.frame,nativeTabs) &&
        CGAffineTransformIsIdentity(header.sideBar.transform) &&
        CGAffineTransformIsIdentity(search.searchButtonSlotView.transform),
        @"home header separates left menu circle, center channel capsule, and right search circle without moving native targets");
    HGAppearanceSet(@"player.headerGlass",@NO,nil);
    Check(!Find(header,material) && !Find(header,@"honggo.appearance.header.sidebar") &&
        !Find(header,@"honggo.appearance.header.search") &&
        CGAffineTransformIsIdentity(header.sideBar.transform) &&
        CGAffineTransformIsIdentity(search.searchButtonSlotView.transform),
        @"disabling header glass removes all three separated header surfaces");
    HGAppearanceSet(@"player.headerGlass",@YES,nil);

    if (HGNativeGlassConfigured()) {
        SSVideoSeriesFeedViewController *toolOwner=[SSVideoSeriesFeedViewController new];
        [host addChildViewController:toolOwner];
        toolOwner.view.frame=root.bounds;
        [root insertSubview:toolOwner.view belowSubview:header];
        [toolOwner.view addSubview:header];
        [toolOwner didMoveToParentViewController:host];
        Layout(header);
        UIButton *menu=(id)Find(header,@"honggo.appearance.header.sidebar");
        UIButton *searchButton=(id)Find(header,@"honggo.appearance.header.search");
        UIView *menuHit=[header hitTest:CGPointMake(CGRectGetMidX(menu.frame),CGRectGetMidY(menu.frame)) withEvent:nil];
        UIView *searchHit=[header hitTest:CGPointMake(CGRectGetMidX(searchButton.frame),CGRectGetMidY(searchButton.frame)) withEvent:nil];
        UIView *cornerHit=[header hitTest:CGPointMake(CGRectGetMinX(menu.frame)+1,CGRectGetMinY(menu.frame)+1) withEvent:nil];
        BOOL nativeTools=[menu isKindOfClass:UIButton.class] && [searchButton isKindOfClass:UIButton.class];
        Check(nativeTools &&
            (menuHit==menu || [menuHit isDescendantOfView:menu]) &&
            (searchHit==searchButton || [searchHit isDescendantOfView:searchButton]) &&
            cornerHit!=menu && ![cornerHit isDescendantOfView:menu] &&
            menu.layer.zPosition<0 && searchButton.layer.zPosition<0 &&
            !header.sideBar.hidden && !search.searchButtonSlotView.hidden &&
            header.sideBar.accessibilityElementsHidden && search.searchButtonSlotView.accessibilityElementsHidden,
            @"the native glass buttons receive touches in their circles and leave the original glyphs visible above");
        if (nativeTools && !UIAccessibilityIsReduceTransparencyEnabled()) {
            NSString *savedStyle=HGAppearanceString(@"player.headerStyle");
            NSString *savedMaterial=HGAppearanceString(@"player.material");
            BOOL oneSurface=YES;
            for (NSString *style in @[@"regular",@"clear",@"blur",@"regular"]) {
                HGAppearanceApply(@{@"player.headerStyle":@"glass",@"player.material":style},nil);
                Layout(header);
                for (UIButton *tool in @[menu,searchButton]) {
                    UIVisualEffectView *backdrop=(id)Find(tool,material);
                    Layout(backdrop);
                    oneSurface &= tool.superview==header && tool.maskView==nil && tool.cornerConfiguration!=nil;
                    if ([style isEqual:@"blur"])
                        oneSurface &= tool.configuration==nil && [backdrop.effect isKindOfClass:UIBlurEffect.class];
                    else {
                        oneSurface &= !tool.configuration && HGTestFullGlassEffect(backdrop) &&
                            [[backdrop valueForKey:@"style"] isEqual:HGALiquidButtonMaterial()] && tool.enabled &&
                            backdrop.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
                        if([backdrop isKindOfClass:NSClassFromString(@"HGAHeaderTouchGlass")])
                            oneSurface &= [backdrop valueForKey:@"channelControl"]==tool;
                    }
                }
            }
            Check(oneSurface,@"menu and search each have one untinted Clear surface over video; classic blur retains its own effect");
            HGAppearanceApply(@{@"player.headerStyle":savedStyle,@"player.material":savedMaterial},nil);
        }
        if (nativeTools) {
            [menu sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
            [searchButton sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
            if (!UIAccessibilityIsReduceMotionEnabled()) {
                NSString *savedStyle=HGAppearanceString(@"player.headerStyle");
                HGAppearanceSet(@"player.headerStyle",@"glass",nil);
                Layout(header);
                CGRect menuRest=menu.bounds;
                CGPoint menuCenter=menu.center;
                [(id<HGATestHeaderToolPress>)menu animatePressState:YES offset:CGPointMake(2,-1)];
                Layout(header);
                BOOL inflated=menu.transform.a>1.10 && CGSizeEqualToSize(menu.bounds.size,menuRest.size) &&
                    CGPointEqualToPoint(menu.center,menuCenter);
                [(id<HGATestHeaderToolPress>)menu animatePressState:NO offset:CGPointZero];
                Check(inflated && CGAffineTransformIsIdentity(menu.transform),
                    @"top side circle buttons spring-inflate with magnetic follow on hold, preserve bounds across layout, and restore to rest");
                HGAppearanceSet(@"player.headerStyle",savedStyle,nil);
                Layout(header);
            }
        }
        Check(toolOwner.menuTaps==1 && toolOwner.searchTaps==1,
            @"each top button runs its verified native action one time");
        if (nativeTools) {
            // Captured home variant: the header and search slot remain mounted
            // while the feed controller supplies no sidebar icon view.
            UIView *hostMenu=header.sideBar;
            [hostMenu removeFromSuperview];
            Layout(header);
            UIButton *replacement=(id)Find(header,@"honggo.appearance.header.sidebar");
            UIImageView *glyph=[replacement valueForKey:@"menuGlyph"];
            CGPoint center=replacement.center;
            UIView *hit=[header hitTest:center withEvent:nil];
            [replacement sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
            Check(replacement==menu && glyph.image && glyph.superview==replacement && hit==replacement &&
                !header.accessibilityElementsHidden && toolOwner.menuTaps==2,
                @"a header without its native left slot shows one actionable menu and leaves the rest accessible");
            HGAppearanceSet(@"layout.channels.hide.sidebar",@YES,nil);
            Layout(header);
            Check(!Find(header,@"honggo.appearance.header.sidebar"),@"the hide preference also removes the replacement menu");
            HGAppearanceSet(@"chrome.hideFeedSidebar",@YES,nil);
            HGAppearanceSet(@"layout.channels.hide.sidebar",@NO,nil);Layout(header);
            Check(!Find(header,@"honggo.appearance.header.sidebar"),@"the disabled drawer cannot regain a replacement button");
            HGAppearanceSet(@"chrome.hideFeedSidebar",@NO,nil);
            HGAppearanceSet(@"player.headerGlass",@NO,nil);
            Layout(header);
            UIButton *plain=(id)Find(header,@"honggo.appearance.header.sidebar");
            Check(plain && [plain valueForKey:@"menuGlyph"] && !Find(plain,material),
                @"turning off header glass leaves the missing menu as a plain glyph");
            HGAppearanceSet(@"player.headerGlass",@YES,nil);
            [header addSubview:hostMenu];
            Layout(header);
            UIButton *back=(id)Find(header,@"honggo.appearance.header.sidebar");
            Check(back && ![back valueForKey:@"menuGlyph"] && [back valueForKey:@"source"]==hostMenu,
                @"the host glyph takes over when its slot remounts");
        }
        HGAppearanceSet(@"player.headerGlass",@NO,nil);
        Check(!Find(header,@"honggo.appearance.header.sidebar") && !Find(header,@"honggo.appearance.header.search") &&
            !header.sideBar.accessibilityElementsHidden && !search.searchButtonSlotView.accessibilityElementsHidden,
            @"removing glass restores both native tools' accessibility");
        [root addSubview:header];
        [toolOwner willMoveToParentViewController:nil];
        [toolOwner.view removeFromSuperview];
        [toolOwner removeFromParentViewController];
        HGAppearanceSet(@"player.headerGlass",@YES,nil);
    }

    // During a new feed template's first layout, titles precede the native
    // collection delegate. The hidden title still has its original host index.
    categoryList.delegate=nil;
    HGAppearanceSet(@"layout.channels.hide.live",@YES,nil); Layout(header);
    UIView *initialRail=Find(header,material);
    Check([initialRail isKindOfClass:UIControl.class] && initialRail.bounds.size.width>=3*44 &&
        categoryList.hidden,
        @"a partially mounted home header shows one full-width group for the three visible titles");
    [channels refreshState];
    categoryList.delegate=channels;
    [channels refreshState]; [header layoutIfNeeded];
    Check(pageScroll.gestureRecognizers.count==stockGestures+1 && !pageScroll.panGestureRecognizer.enabled,
        @"attaching the channel delegate restores filtered paging with the same titles and dimensions");
    HGAppearanceSet(@"layout.channels.hide.live",@NO,nil); Layout(header);
    NSArray *keys=@[@"sidebar",@"follow",@"comic",@"live",@"recommend",@"search"];
    BOOL independent=YES;
    for(NSUInteger i=0;i<keys.count;i++) {
        NSString *key=[@"layout.channels.hide." stringByAppendingString:keys[i]];
        HGAppearanceSet(key,@YES,nil);
        [header setupSideBarViewIfNeeded];
        [header relayoutHeaderWithSearchBar];
        for(NSUInteger j=1;j<=titles.count;j++)[controls[j] reloadData:titles[j-1]];
        [channels refreshSelectedCellModel:@3 unselectedCellModel:@0];
        for(NSUInteger j=0;j<controls.count;j++)independent&=((UIView *)controls[j]).hidden==(i==j);
        independent&=underline.hidden==(i==4) && !search.hidden;
        HGAppearanceSet(key,@NO,nil);
        independent&=!((UIView *)controls[i]).hidden && !underline.hidden;
    }
    Check(independent,@"each of the six header controls hides and restores independently");

    // Reproduce the device capture: 266pt list, native line x=224..240,
    // two non-adjacent items visible. UIKit hit testing uses its layout map.
    HGAppearanceApply(@{@"layout.channels.hide.follow":@YES,@"layout.channels.hide.live":@YES},nil);
    Layout(header); Layout(categoryList);
    UIView *compactedPill=Find(header,material);
    UISegmentedControl *segments=[compactedPill isKindOfClass:UISegmentedControl.class] ? (id)compactedPill : nil;
    if (HGNativeGlassConfigured()) {
        UIView *segmentHit=[header hitTest:CGPointMake(CGRectGetMidX(segments.frame),CGRectGetMidY(segments.frame)) withEvent:nil];
        Check(segments.numberOfSegments==2 && [[segments titleForSegmentAtIndex:0] isEqual:@"漫剧"] &&
            [[segments titleForSegmentAtIndex:1] isEqual:@"推荐"] && segments.selectedSegmentIndex==1 &&
            categoryList.hidden && (segmentHit==segments || [segmentHit isDescendantOfView:segments]),
            @"flat channels retain the standard segmented control, direct touch target and original host indices");
    }
    NSIndexPath *comicPath=[NSIndexPath indexPathForItem:1 inSection:0];
    NSIndexPath *recPath=[NSIndexPath indexPathForItem:3 inSection:0];
    CGRect comic=[categoryList layoutAttributesForItemAtIndexPath:comicPath].frame;
    CGRect rec=[categoryList layoutAttributesForItemAtIndexPath:recPath].frame;
    CGFloat lineX=CGRectGetMidX([underline convertRect:underline.bounds toView:header]);
    FQRJXCategoryTitleCell *visibleRec = (id)[categoryList cellForItemAtIndexPath:recPath];
    FQRJXCategoryTitleCell *visibleComic = (id)[categoryList cellForItemAtIndexPath:comicPath];
    CGRect recLabel=[visibleRec.titleLabel convertRect:visibleRec.titleLabel.bounds toView:header];
    CGRect comicLabel=[visibleComic.titleLabel convertRect:visibleComic.titleLabel.bounds toView:header];
    CGFloat recX=CGRectGetMidX(recLabel);
    HGReportChannelLayout(@"compact",channels,header,underline,compactedPill);
    for (NSDictionary *entry in HGRuntimeSnapshot()[@"entries"]) {
        if ([entry[@"class"] isEqual:@"SSHGBookStoreCategoryTitleView"])
            NSLog(@"HEADER_ADAPTER %@ %@ %@",entry[@"selector"],entry[@"state"],entry[@"actual"]);
    }
    Check(compactedPill && CGRectContainsPoint(compactedPill.frame,CGPointMake(lineX,CGRectGetMidY(compactedPill.frame))) &&
        fabs(lineX-recX)<0.5 && fabs(CGRectGetMinX(recLabel)-CGRectGetMaxX(comicLabel)-20)<0.5,
        @"the compact capsule contains the native underline below the selected channel with a 20pt label gap");
    NSIndexPath *tap=[categoryList indexPathForItemAtPoint:CGPointMake(CGRectGetMidX(comic),CGRectGetMidY(comic))];
    if (tap) [categoryList.delegate collectionView:categoryList didSelectItemAtIndexPath:tap];
    HGReportChannelLayout(@"tap",channels,header,underline,compactedPill);
    Check([tap isEqual:comicPath] && channels.lastNativeTap==1 && channels.selectedIndex==1 &&
        fabs(underline.center.x-CGRectGetMidX(comic))<0.5 &&
        fabs(CGRectGetMidX([channels getTargetCellFrame:3])-CGRectGetMidX(rec))<0.5,
        @"native taps and the host click and swipe indicator coordinates use the original channel indices");
    UIPanGestureRecognizer *filterPan=nil;
    for (UIGestureRecognizer *gesture in pageScroll.gestureRecognizers)
        if ([NSStringFromClass(gesture.class) isEqual:@"HGAFixedChannelPan"]) filterPan=(id)gesture;
    id<HGATestChannelPaging> channelPaging=(id)filterPan.delegate;
    HGATestChannelPan *sample=[HGATestChannelPan new];
    sample.fixtureVelocity=CGPointMake(-60,450);
    BOOL vertical=[channelPaging gestureRecognizerShouldBegin:sample];
    sample.fixtureVelocity=CGPointMake(-450,60);
    BOOL horizontal=[channelPaging gestureRecognizerShouldBegin:sample];
    sample.fixtureVelocity=CGPointMake(450,60);
    BOOL yieldsAtFirst=![channelPaging gestureRecognizerShouldBegin:sample];
    FQVCollectionView *verticalFeed=[[FQVCollectionView alloc] initWithFrame:pageScroll.bounds
        collectionViewLayout:[UICollectionViewFlowLayout new]];
    [pageScroll addSubview:verticalFeed];
    BOOL sharesFeed=[channelPaging gestureRecognizer:filterPan shouldRecognizeSimultaneouslyWithGestureRecognizer:verticalFeed.panGestureRecognizer];
    [verticalFeed removeFromSuperview];
    Check(sharesFeed && yieldsAtFirst && ![channelPaging gestureRecognizer:filterPan
        shouldRecognizeSimultaneouslyWithGestureRecognizer:sample],
        @"a horizontal channel drag survives the nested vertical feed pan and yields at the first visible channel");
    Check(pageScroll.gestureRecognizers.count==stockGestures+1 && !pageScroll.panGestureRecognizer.enabled && !vertical && horizontal &&
        [channelPaging gestureRecognizer:filterPan shouldBeRequiredToFailByGestureRecognizer:pageScroll.panGestureRecognizer] &&
        ![channelPaging gestureRecognizer:filterPan shouldBeRequiredToFailByGestureRecognizer:sample],
        @"filtering prioritizes the horizontal channel gesture over the native pager only");
    FQVShortVideoVPlayerControlView *scrubCtrl=[[FQVShortVideoVPlayerControlView alloc] initWithFrame:pageScroll.bounds];
    [pageScroll addSubview:scrubCtrl];
    UIPanGestureRecognizer *scrubPan=scrubCtrl.progressPanGesture;
    Check(![filterPan canPreventGestureRecognizer:scrubPan] &&
        ![channelPaging gestureRecognizer:filterPan shouldBeRequiredToFailByGestureRecognizer:scrubPan],
        @"filtered channel pager never prevents or requires failure of the player's _progressPanGesture");
    [scrubCtrl removeFromSuperview];
    UIViewController *swipeOwner=[UIViewController new];
    swipeOwner.view.frame=pageScroll.bounds;
    [pageScroll addSubview:swipeOwner.view];
    HGATestEpisodeSwipeContext *swipeContext=[HGATestEpisodeSwipeContext new];
    swipeContext.viewController=swipeOwner;
    SSShortVideoPanGestureLeftTowardDelegate *episodePush=[SSShortVideoPanGestureLeftTowardDelegate new];
    Check(![episodePush shouldLeftSlideEnterOtherPage:nil context:swipeContext] && episodePush.calls==0,
        @"the native interactive series push yields inside the filtered pager");
    SSVideoSeriesFeedViewController *feedOwner=[SSVideoSeriesFeedViewController new];
    feedOwner.view.frame=root.bounds;
    [root insertSubview:feedOwner.view belowSubview:header];
    [feedOwner.view addSubview:listContainer];
    feedOwner.containerView=listContainer;swipeContext.viewController=feedOwner;
    Check(![episodePush shouldLeftSlideEnterOtherPage:nil context:swipeContext] && episodePush.calls==0,
        @"the home feed controller resolves its verified native channel scroll view for the push decision");
    [root insertSubview:listContainer belowSubview:header];
    [feedOwner.view removeFromSuperview];swipeContext.viewController=swipeOwner;
    [root addSubview:swipeOwner.view];
    Check([episodePush shouldLeftSlideEnterOtherPage:nil context:swipeContext] && episodePush.calls==1,
        @"the same delegate retains its native decision outside the home pager");
    [pageScroll addSubview:swipeOwner.view];
    sample.fixtureState=UIGestureRecognizerStateChanged;
    sample.fixtureTravel=CGPointMake(-64,2);
    [channelPaging page:sample];
    BOOL delayed=channels.nativeSelections==0;
    if (segments && !UIAccessibilityIsReduceMotionEnabled()) {
        UIView *lens=Find(header,@"honggo.appearance.header.swipeLens");
        CGFloat center=CGRectGetMidX(lens.frame)-CGRectGetMinX(segments.frame);
        Check(lens && !lens.hidden && [header.subviews indexOfObjectIdenticalTo:lens]>[header.subviews indexOfObjectIdenticalTo:segments] &&
            center>CGRectGetWidth(segments.bounds)*0.25 && center<CGRectGetWidth(segments.bounds)*0.75 &&
            fabs(CGRectGetHeight(lens.bounds)-(CGRectGetHeight(segments.bounds)-6))<0.51 &&
            segments.selectedSegmentIndex==UISegmentedControlNoSegment && delayed,
            @"a partially completed page-body swipe lifts the header lens between titles before any navigation");
    }
    sample.fixtureState=UIGestureRecognizerStateEnded;
    sample.fixtureVelocity=CGPointZero;
    [channelPaging page:sample];
    BOOL leftSwipe=channels.selectedIndex==3 && pageScroll.contentOffset.x==3*pageWidth &&
        channels.nativeSelections==1 && !channels.nativeSelectionAnimated;
    [channelPaging page:sample];
    BOOL edge=channels.nativeSelections==1;
    sample.fixtureTravel=CGPointMake(64,2);
    sample.fixtureVelocity=CGPointMake(450,40);
    Check([channelPaging gestureRecognizerShouldBegin:sample],
        @"the rightward body swipe can return from the last visible channel");
    [channelPaging page:sample];
    Check(delayed && leftSwipe && edge && channels.selectedIndex==1 && pageScroll.contentOffset.x==pageWidth &&
        channels.nativeSelections==2 && listContainer.nativeEnds==2 && channels.lastNativeTap==1,
        @"completed swipes skip hidden indices in both directions with immediate native selection and keep native taps unchanged");
    BOOL stableChannels=YES;
    NSUInteger originalSelections=channels.nativeSelections;
    UIView *stableLeft=Find(header,@"honggo.appearance.header.sidebar");
    UIView *stableRight=Find(header,@"honggo.appearance.header.search");
    channels.channelHeaderFixture=header;
    for (NSUInteger pass=0;pass<8;pass++) {
        NSInteger source=channels.selectedIndex, destination=source==1 ? 3 : 1;
        stableChannels &= ![channels selectCellAtIndex:2 selectedType:2 needAnimation:NO] && channels.selectedIndex==source;
        CGPoint seam=CGPointMake(CGRectGetMidX([channels getTargetCellFrame:2]),underline.center.y);
        underline.center=seam;
        CABasicAnimation *stale=[CABasicAnimation animationWithKeyPath:@"position.x"];
        stale.fromValue=@(seam.x);stale.duration=10;
        [underline.layer addAnimation:stale forKey:@"fixtureInterruptedUnderline"];
        sample.fixtureTravel=CGPointMake(destination==3 ? -70 : 70,0);
        sample.fixtureState=UIGestureRecognizerStateChanged;
        [channelPaging page:sample];
        sample.fixtureState=UIGestureRecognizerStateEnded;
        [channelPaging page:sample];
        [header applySearchIconVisible:NO tabContainerTop:0];
        [header finishSearchIconVisibilityTransition:NO];
        UIView *movingLens=Find(header,@"honggo.appearance.header.swipeLens");
        BOOL matchesPage=channels.selectedIndex==destination && pageScroll.contentOffset.x==pageWidth*destination &&
            fabs(underline.center.x-CGRectGetMidX([channels getTargetCellFrame:destination]))<0.5 &&
            ![underline.layer animationForKey:@"fixtureInterruptedUnderline"] &&
            (!segments || (Find(header,material)==segments &&
                (segments.selectedSegmentIndex==(destination==1 ? 0 : 1) ||
                 (segments.selectedSegmentIndex==UISegmentedControlNoSegment && movingLens && !movingLens.hidden))));
        BOOL matchesTools=!header.sideBar.hidden && search.alpha==1 && !search.searchButtonSlotView.hidden &&
            ![header.sideBar.layer animationForKey:@"opacity"] &&
            Find(header,@"honggo.appearance.header.sidebar")==stableLeft &&
            Find(header,@"honggo.appearance.header.search")==stableRight;
        if (!matchesPage || !matchesTools) NSLog(@"Channel swipe %lu page=%d tools=%d host=%ld segment=%ld underline=%.1f target=%.1f",
            (unsigned long)pass,matchesPage,matchesTools,(long)channels.selectedIndex,(long)segments.selectedSegmentIndex,
            underline.center.x,CGRectGetMidX([channels getTargetCellFrame:destination]));
        stableChannels &= matchesPage && matchesTools;
    }
    channels.channelHeaderFixture=nil;
    [CATransaction flush];
    CFTimeInterval settledDeadline=CACurrentMediaTime()+1.5;
    NSInteger settledIndex=channels.selectedIndex==1 ? 0 : 1;
    while (segments && segments.selectedSegmentIndex!=settledIndex && CACurrentMediaTime()<settledDeadline)
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    stableChannels &= !segments || segments.selectedSegmentIndex==settledIndex;
    Check(stableChannels && channels.nativeSelections==originalSelections+8 && !pageScroll.panGestureRecognizer.enabled,
        @"repeated alternating swipes keep the original side tools and glass mounted and settle the selected line");
    if (segments) {
        NSUInteger selections=channels.nativeSelections;
        segments.selectedSegmentIndex=1;
        [segments sendActionsForControlEvents:UIControlEventValueChanged];
        [segments sendActionsForControlEvents:UIControlEventValueChanged];
        Check(channels.nativeSelections==selections+1 && channels.selectedIndex==3 &&
            pageScroll.contentOffset.x==3*pageWidth && !channels.nativeSelectionAnimated,
            @"changing the second segment commits native channel three once and skips the hidden page");
        segments.selectedSegmentIndex=0;
        [segments sendActionsForControlEvents:UIControlEventValueChanged];
        Check(channels.nativeSelections==selections+2 && channels.selectedIndex==1 &&
            pageScroll.contentOffset.x==pageWidth,
            @"returning to the first segment commits native channel one");
        if (!UIAccessibilityIsReduceMotionEnabled()) {
            id<HGATestChannelPaging> scrubber=nil;
            for (UIGestureRecognizer *gesture in segments.gestureRecognizers) {
                if ([gesture.delegate respondsToSelector:@selector(scrubChannels:)]) scrubber=(id)gesture.delegate;
            }
            Check(scrubber && fabs([scrubber segmentForPageOffset:2]-0.5)<0.001 &&
                fabs([scrubber segmentForPageOffset:2.5]-0.75)<0.001 && [scrubber segmentForPageOffset:3]==1,
                @"a native pager coasting through pages one to three maps continuously onto two visible channels");
            sample.fixtureLocation=CGPointMake(segments.bounds.size.width*0.62,CGRectGetMidY(segments.bounds));
            sample.fixtureState=UIGestureRecognizerStateChanged;
            [scrubber scrubChannels:sample];
            UIView *lens=Find(header,@"honggo.appearance.header.swipeLens");
            Check(lens && !lens.hidden && !lens.userInteractionEnabled && ![lens isKindOfClass:UIVisualEffectView.class] &&
                [header.subviews indexOfObjectIdenticalTo:lens]>[header.subviews indexOfObjectIdenticalTo:segments] &&
                channels.nativeSelections==selections+2,@"flat tracking raises its temporary lens above the flat resting control");
            sample.fixtureState=UIGestureRecognizerStateCancelled;
            [scrubber scrubChannels:sample];
            if(UIView.areAnimationsEnabled)Check(!lens.hidden &&
                segments.selectedSegmentIndex==UISegmentedControlNoSegment,
                @"cancelling a header scrub retains one preview and delays thumb restoration until it reaches rest");
            sample.fixtureState=UIGestureRecognizerStateChanged;
            [scrubber scrubChannels:sample];
            Check(Find(header,@"honggo.appearance.header.swipeLens")==lens && !lens.hidden,
                @"a new header scrub interrupts the spring and reuses the existing lens");
            sample.fixtureState=UIGestureRecognizerStateCancelled;
            [scrubber scrubChannels:sample];
            [CATransaction flush];
            CFTimeInterval deadline=CACurrentMediaTime()+1.5;
            while(lens && !lens.hidden && CACurrentMediaTime()<deadline)
                CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
            if(!lens.hidden || segments.selectedSegmentIndex!=0 || channels.nativeSelections!=selections+2)
                NSLog(@"Cancelled header lens hidden=%d attached=%d segment=%ld host=%ld dispatches=%ld",lens.hidden,lens.window!=nil,
                    (long)segments.selectedSegmentIndex,(long)channels.selectedIndex,(long)(channels.nativeSelections-selections));
            Check(lens.hidden && segments.selectedSegmentIndex==0 && channels.nativeSelections==selections+2,
                @"cancelling and resuming a direct header scrub restores the selected page without sending its action");
        }
    }
    if (@available(iOS 26.0,*)) {
        if (HGNativeGlassConfigured() && !UIAccessibilityIsReduceTransparencyEnabled()) {
            HGAppearanceApply(@{@"player.headerStyle":@"glass",@"player.headerSelectionStyle":@"glass"},nil);
            Layout(header);
            UIView *group=Find(header,material);
            Layout(group);
            UIVisualEffectView *rail=(id)Find(group,@"honggo.appearance.header.channelRail");
            UIView *lens=Find(group,@"honggo.appearance.header.swipeLens");
            UIVisualEffectView *refraction=(id)Find(lens,@"honggo.appearance.header.refraction");
            Layout(rail);
            UIVisualEffect *effect=rail.effect;
            // UIKit copies UIVisualEffect. Track the installed surface and the
            // configuration token the renderer renews only when installing an effect.
            NSString *railInstallation=[rail valueForKey:@"materialSignature"];
            BOOL (^sameRail)(void)=^BOOL{
                return railInstallation && rail==Find(group,@"honggo.appearance.header.channelRail") &&
                    railInstallation==[rail valueForKey:@"materialSignature"] && HGTestFullGlassEffect(rail);
            };
            NSArray<UIButton *> *channelTitles=[group valueForKey:@"buttons"];
            UIButton *firstTitle=channelTitles.firstObject;
            Check(channelTitles.count==2 && firstTitle.titleLabel.font.pointSize==16 &&
                CGRectGetWidth(group.bounds)==96 && firstTitle.superview.superview==group,
                @"two short channel titles occupy a centered compact rail and render at 16 points");
            NSMutableArray<UIButton *> *buttons=[NSMutableArray array];
            for (NSUInteger i=0;i<2;i++) {
                CGPoint center=CGPointMake(CGRectGetWidth(group.bounds)*(0.25+0.5*i),CGRectGetMidY(group.bounds));
                UIView *hit=[header hitTest:[group convertPoint:center toView:header] withEvent:nil];
                while (hit && hit!=group && ![hit isKindOfClass:UIButton.class]) hit=hit.superview;
                if ([hit isKindOfClass:UIButton.class] && [hit isDescendantOfView:group]) [buttons addObject:(UIButton *)hit];
            }
            BOOL native=buttons.count==2 && buttons[0]!=buttons[1] && buttons[0].selected &&
                [[buttons[0] titleForState:UIControlStateNormal] isEqual:@"漫剧"] &&
                [[buttons[1] titleForState:UIControlStateNormal] isEqual:@"推荐"] &&
                buttons[0].buttonType==UIButtonTypeCustom && buttons[1].buttonType==UIButtonTypeCustom &&
                !buttons[0].configuration && !buttons[1].configuration;
            Check(native && !segments.window && categoryList.hidden && rail.superview==lens.superview && [rail isDescendantOfView:group] &&
                CGRectEqualToRect(rail.frame,group.bounds) && HGTestFullGlassEffect(rail) &&
                [[rail valueForKey:@"style"] isEqual:HGALiquidButtonMaterial()] && !rail.userInteractionEnabled &&
                refraction.hidden && ![(UIGlassEffect *)effect isInteractive] &&
                CGColorGetAlpha(lens.backgroundColor.CGColor)>0 && CGRectEqualToRect(refraction.frame,lens.bounds) &&
                [group.subviews indexOfObject:rail.superview]<[group.subviews indexOfObject:firstTitle.superview] &&
                !lens.hidden && [rail.superview.subviews indexOfObjectIdenticalTo:rail]<[rail.superview.subviews indexOfObjectIdenticalTo:lens],
                @"the idle channel strip shows one native rail with a recessed selection underneath the titles");
            if (native) {
                NSUInteger before=channels.nativeSelections;
                if (!UIAccessibilityIsReduceMotionEnabled()) {
                    CGFloat restingHeight=CGRectGetHeight(lens.frame);
                    UILongPressGestureRecognizer *hold=nil;
                    for (UIGestureRecognizer *g in buttons.firstObject.gestureRecognizers)
                        if ([g isKindOfClass:UILongPressGestureRecognizer.class]) hold=(id)g;
                    Check(hold && hold.minimumPressDuration==0 && !hold.delaysTouchesBegan,
                        @"the rail tracks from initial contact without gesture touch-delay buffering");
                    sample.fixtureState=UIGestureRecognizerStateBegan;
                    sample.fixtureLocation=CGPointMake(CGRectGetWidth(group.bounds)*0.25,CGRectGetMidY(group.bounds));
                    [(id<HGATestChannelPaging>)hold.delegate scrubChannels:sample];
                    SEL flexSource=NSSelectorFromString(@"_flexInteractionGestureView");
                    Method baseMethod=class_getInstanceMethod(UIVisualEffectView.class,flexSource);
                    BOOL routesTouch=YES;
                    if (baseMethod && !strcmp(method_getTypeEncoding(baseMethod),"@16@0:8"))
                        routesTouch=((id(*)(id,SEL))[refraction methodForSelector:flexSource])(refraction,flexSource)==group;
                    Check(refraction.superview==lens && !refraction.hidden && !rail.hidden && [rail.superview.subviews indexOfObject:rail]<[rail.superview.subviews indexOfObject:lens] &&
                        [group.subviews indexOfObject:rail.superview]<[group.subviews indexOfObject:buttons[0].superview] &&
                        HGTestFullGlassEffect(refraction) && [(UIGlassEffect *)refraction.effect isInteractive] && routesTouch &&
                        CGRectGetHeight(lens.bounds)>restingHeight+6 && firstTitle.titleLabel.transform.a>1.04 &&
                        channels.nativeSelections==before,
                        @"touch-down and long-press inflate the native Liquid Glass droplet above the rail with coordinated title lift");
                    // Capacitive micro-jitter (< 6pt) during a hold must not cancel the live inflation spring.
                    sample.fixtureState=UIGestureRecognizerStateChanged;
                    sample.fixtureLocation=CGPointMake(CGRectGetWidth(group.bounds)*0.25+2.0,CGRectGetMidY(group.bounds));
                    [(id<HGATestChannelPaging>)hold.delegate scrubChannels:sample];
                    Check(!UIView.areAnimationsEnabled || lens.layer.animationKeys.count>0,
                        @"sub-6pt thumb micro-jitter preserves the in-flight Liquid Glass press spring");
                    sample.fixtureState=UIGestureRecognizerStateCancelled;
                    [(id<HGATestChannelPaging>)hold.delegate scrubChannels:sample];
                    HGWaitForHeaderChannelLensToSettle(header);
                    Check(refraction.hidden && CGColorGetAlpha(lens.backgroundColor.CGColor)>0 &&
                        CGAffineTransformIsIdentity(firstTitle.titleLabel.transform) && channels.nativeSelections==before,
                        @"cancelling the hold springs back to the recessed selection without selecting another channel");
                }
                [buttons[1] sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
                [buttons[1] sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
                HGWaitForHeaderChannelLensToSettle(header);
                if (!buttons[1].selected || buttons[0].selected || channels.selectedIndex!=3 ||
                    channels.nativeSelections!=before+1 || pageScroll.contentOffset.x!=3*pageWidth || !sameRail())
                    NSLog(@"HEADER_ACTIVATE selected=%d/%d host=%ld calls=%ld offset=%.1f expected=%.1f mounted=%d rail=%d",
                        buttons[0].selected,buttons[1].selected,(long)channels.selectedIndex,(long)(channels.nativeSelections-before),
                        pageScroll.contentOffset.x,3*pageWidth,group.window!=nil,sameRail());
                Check(buttons[1].selected && !buttons[0].selected && channels.selectedIndex==3 &&
                    channels.nativeSelections==before+1 && pageScroll.contentOffset.x==3*pageWidth &&
                    sameRail() && Find(group,@"honggo.appearance.header.swipeLens")==lens,
                    @"glass channel activation selects the originally visible host page exactly once");
                [buttons[0] sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
                HGWaitForHeaderChannelLensToSettle(header);
                if (!UIAccessibilityIsReduceMotionEnabled()) {
                    id<HGATestChannelPaging> scrubber=nil;
                    for (UIGestureRecognizer *gesture in buttons.firstObject.gestureRecognizers)
                        if ([gesture.delegate respondsToSelector:@selector(scrubChannels:)]) scrubber=(id)gesture.delegate;
                    sample.fixtureState=UIGestureRecognizerStateChanged;
                    sample.fixtureLocation=CGPointMake(CGRectGetWidth(group.bounds)*0.50,CGRectGetMidY(group.bounds));
                    [scrubber scrubChannels:sample];
                    CGFloat midStretchWidth=CGRectGetWidth(lens.bounds);
                    sample.fixtureLocation=CGPointMake(CGRectGetWidth(group.bounds)*0.75,CGRectGetMidY(group.bounds));
                    [scrubber scrubChannels:sample];
                    CGFloat centeredWidth=CGRectGetWidth(lens.bounds);
                    Check(scrubber && sameRail() && !lens.hidden && !refraction.hidden &&
                        CGRectGetMidX(lens.frame)>CGRectGetMidX(group.bounds) && midStretchWidth>centeredWidth+2.0,
                        @"scrubbing the glass channel stretches the Liquid Glass droplet across the mid-gap and contracts over the next channel");
                    // Releasing with natural vertical thumb drift (y = +50pt below top edge of 38pt rail) still commits the dragged channel.
                    sample.fixtureLocation=CGPointMake(CGRectGetWidth(group.bounds)*0.75,CGRectGetHeight(group.bounds)+16);
                    sample.fixtureState=UIGestureRecognizerStateEnded;
                    [scrubber scrubChannels:sample];
                    BOOL selectedImmediatelyOnRelease=(channels.selectedIndex==3 && buttons[1].selected && !buttons[0].selected);
                    HGWaitForHeaderChannelLensToSettle(header);
                    Check(selectedImmediatelyOnRelease && channels.selectedIndex==3 && buttons[1].selected,
                        @"releasing a horizontal channel scrub commits and highlights the target channel immediately without waiting for spring settle");
                    [buttons[0] sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
                    HGWaitForHeaderChannelLensToSettle(header);
                    sample.fixtureState=UIGestureRecognizerStateChanged;
                    sample.fixtureTravel=CGPointMake(-pageWidth*0.25,0);
                    [channelPaging page:sample];
                    Check(sameRail() && !lens.hidden && !refraction.hidden && CGRectGetMidX(lens.frame)>CGRectGetMidX(group.bounds),
                        @"the feed swipe tracks the same native refraction between the non-adjacent host pages");
                    sample.fixtureState=UIGestureRecognizerStateBegan;
                    sample.fixtureLocation=CGPointMake(CGRectGetWidth(group.bounds)*0.25,CGRectGetMidY(group.bounds));
                    [scrubber scrubChannels:sample];
                    Check(CGRectGetMidX(lens.frame)<CGRectGetMidX(group.bounds) && channels.selectedIndex==1,
                        @"a rail touch takes the moving lens back from the page without prematurely selecting another page");
                    sample.fixtureState=UIGestureRecognizerStateCancelled;
                    [scrubber scrubChannels:sample];
                    [channelPaging page:sample];
                    HGWaitForHeaderChannelLensToSettle(header);
                }
            }
            HGAppearanceApply(@{@"player.headerStyle":@"flat",@"player.headerSelectionStyle":@"plain"},nil);
            Layout(header);
            UISegmentedControl *flat=(id)Find(header,material);
            Check([flat isKindOfClass:UISegmentedControl.class] && flat.selectedSegmentIndex==0 && !group.window,
                @"returning to flat restores the stock UIKit control and preserves the selected channel");
        }
    }
    [header applySearchIconVisible:NO tabContainerTop:0];
    Check(header.sideBar.hidden && search.alpha==0 && search.searchButtonSlotView.hidden,
        @"native visibility changes outside a channel transition still hide the home tools");
    [header applySearchIconVisible:YES tabContainerTop:0];
    listContainer.currentIndex=2;
    pageScroll.contentOffset=CGPointMake(pageWidth*2,0);
    NSUInteger beforeRepair=channels.nativeSelections;
    [listContainer scrollViewDidEndDecelerating:pageScroll];
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    Check(channels.selectedIndex==1 && pageScroll.contentOffset.x==pageWidth && listContainer.currentIndex==1 &&
        channels.nativeSelections==beforeRepair && listContainer.nativeSelectionRepairs==1,
        @"a native deceleration at a hidden physical page restores the visible selection without another tab action");
    [header removeFromSuperview];
    HGAppearanceProcessView(header);
    BOOL restoredPan=pageScroll.panGestureRecognizer.enabled && filterPan.view==nil;
    channels.selectedIndex=2;
    pageScroll.contentOffset=CGPointMake(pageWidth*2,0);
    [root addSubview:header];Layout(header);Layout(categoryList);
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    for (UIGestureRecognizer *gesture in pageScroll.gestureRecognizers)
        if ([NSStringFromClass(gesture.class) isEqual:@"HGAFixedChannelPan"]) filterPan=(id)gesture;
    Check(restoredPan && filterPan.view==pageScroll && !pageScroll.panGestureRecognizer.enabled &&
        channels.selectedIndex==1 && pageScroll.contentOffset.x==pageWidth && !underline.hidden &&
        fabs(underline.center.x-CGRectGetMidX([channels getTargetCellFrame:1]))<0.5,
        @"leaving restores the host pan and re-entering repairs a stale hidden channel and underline");
    HGAppearanceSet(@"player.headerGlass",@NO,nil);
    Layout(header);
    Check(filterPan.view==pageScroll && !Find(header,material) && !categoryList.hidden,
        @"disabling header glass restores the host titles and preserves filtered channel swipes");
    HGAppearanceSet(@"player.headerGlass",@YES,nil);
    CGPoint displaced = CGPointMake(CGRectGetMidX(comic)+31,underline.center.y);
    underline.center = displaced;
    CABasicAnimation *movingLine = [CABasicAnimation animationWithKeyPath:@"position.x"];
    movingLine.fromValue = @(displaced.x); movingLine.toValue = @(CGRectGetMidX(comic));
    movingLine.duration = 10;
    [underline.layer addAnimation:movingLine forKey:@"fixtureNativeScroll"];
    Layout(header);
    BOOL hostAnimationOwned = fabs(underline.center.x-displaced.x)<0.5;
    [underline.layer removeAnimationForKey:@"fixtureNativeScroll"];
    Layout(header);
    Check(hostAnimationOwned && fabs(underline.center.x-CGRectGetMidX([channels getTargetCellFrame:1]))<0.5,
        @"a later stationary layout realigns the selected line after leaving its host animation untouched");
    CGRect originalBounds=categoryList.bounds;
    categoryList.bounds=CGRectMake(0,0,300,44); Layout(header); Layout(categoryList);
    CGRect rotated=[categoryList layoutAttributesForItemAtIndexPath:comicPath].frame;
    HGReportChannelLayout(@"resized",channels,header,underline,Find(header,material));
    Check(fabs(underline.center.x-CGRectGetMidX(rotated))<0.5 && CGRectGetMidX(rotated)>CGRectGetMidX(comic)+10,
        @"resizing the category collection recenters the selected title and underline together");
    categoryList.bounds=originalBounds;
    HGAppearanceApply(@{@"layout.channels.hide.follow":@NO,@"layout.channels.hide.live":@NO},nil);
    Layout(header); Layout(categoryList);
    CGRect stock=[categoryList layoutAttributesForItemAtIndexPath:comicPath].frame;
    HGReportChannelLayout(@"stock",channels,header,underline,Find(header,material));
    Check(fabs(CGRectGetMidX(stock)-CGRectGetMidX([channels getTargetCellFrame:1]))<0.5 &&
        fabs(underline.center.x-CGRectGetMidX(stock))<0.5 &&
        !filterPan.view && pageScroll.panGestureRecognizer.enabled && pageScroll.gestureRecognizers.count==stockGestures &&
        CGAffineTransformIsIdentity(((UIView *)controls[2]).transform) &&
        CGAffineTransformIsIdentity(((UIView *)controls[4]).transform),
        @"restoring the four channels restores native layout, selection geometry and unmodified cell transforms");
    Check([episodePush shouldLeftSlideEnterOtherPage:nil context:swipeContext] && episodePush.calls==2,
        @"turning off channel filtering restores the interactive series push");
    HGAppearanceSet(@"player.disableEpisodeSwipe",@YES,nil);
    Check(![episodePush shouldLeftSlideEnterOtherPage:nil context:swipeContext] && episodePush.calls==2,
        @"the full episode swipe switch blocks the interactive push with the regular channel layout");
    HGAppearanceSet(@"player.disableEpisodeSwipe",@NO,nil);
    Check([episodePush shouldLeftSlideEnterOtherPage:nil context:swipeContext] && episodePush.calls==3,
        @"turning the full episode swipe switch back off immediately restores native swipe behavior");
    HGRunEpisodeSwipeDecisionChecks();
    if (@available(iOS 26.0,*)) {
        if(HGNativeGlassConfigured() && !UIAccessibilityIsReduceTransparencyEnabled()) {
            // Four visible channels with a three-character title. Check every hit
            // target against the host selection and the same lens at rest, and
            // that the resting lens keeps 4pt padding around every title.
            BOOL aligned=YES;
            for(NSArray *styles in @[@[@"glass",@"plain"],@[@"glass",@"glass"],@[@"flat",@"glass"]]) {
                NSString *selection=styles[1];
                HGAppearanceApply(@{@"player.headerStyle":styles[0],@"player.headerSelectionStyle":selection},nil);
                Layout(header);
                UIView *strip=Find(header,material);
                NSArray<UIButton *> *all=[strip respondsToSelector:NSSelectorFromString(@"buttons")] ? [strip valueForKey:@"buttons"] : nil;
                UIVisualEffectView *rail=(id)Find(strip,@"honggo.appearance.header.channelRail");
                Layout(rail);
                UIView *mark=Find(strip,@"honggo.appearance.header.swipeLens");
                UIVisualEffectView *glass=(id)Find(mark,@"honggo.appearance.header.refraction");
                BOOL styleOK=all.count==4 && mark && !mark.hidden && ([styles[0] isEqual:@"flat"] ? !rail.effect :
                    [rail.effect isKindOfClass:UIGlassEffect.class]) && ([selection isEqual:@"glass"] ?
                    (glass && glass.hidden) : glass==nil);
                if (!styleOK) NSLog(@"HEADER_STYLE %@/%@ count=%lu mark=%@ rail=%@ glass=%@",styles[0],selection,(unsigned long)all.count,mark,rail,glass);
                aligned &= styleOK;
                for(UIButton *button in all) {
                    [button sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
                    CGRect slot=[button convertRect:button.bounds toView:strip];
                    CGPoint center=CGPointMake(CGRectGetMidX(slot),CGRectGetMidY(slot));
                    UIView *hit=[strip hitTest:center withEvent:nil];
                    CGRect selected=[mark convertRect:mark.bounds toView:strip];
                    CGFloat titleW=ceil([button.currentTitle sizeWithAttributes:@{NSFontAttributeName:
                        [UIFont systemFontOfSize:16 weight:UIFontWeightSemibold]}].width);
                    BOOL slotOK=channels.selectedIndex==button.tag && [hit isDescendantOfView:button] &&
                        fabs(CGRectGetMidX(selected)-center.x)<0.51 &&
                        fabs(CGRectGetWidth(selected)-(CGRectGetWidth(slot)-8))<0.51 &&
                        fabs(CGRectGetHeight(selected)-(CGRectGetHeight(strip.bounds)-8))<0.51 &&
                        CGRectGetWidth(selected)+0.51>=titleW+12;
                    if (!slotOK) NSLog(@"HEADER_SLOT %@/%@ button=%ld host=%ld hit=%@ slot=%@ selected=%@ titleW=%.1f",styles[0],selection,
                        (long)button.tag,(long)channels.selectedIndex,hit,NSStringFromCGRect(slot),NSStringFromCGRect(selected),titleW);
                    aligned &= slotOK;
                }
                if (all.count==4) {
                    // Three-character "真人剧" gets a proportionally wider slot & lens than two-character titles.
                    aligned &= CGRectGetWidth(all[2].bounds)>CGRectGetWidth(all[1].bounds)+8.0;
                }
                if (all.count && !UIAccessibilityIsReduceMotionEnabled()) {
                    id<HGATestChannelPaging> scrubber=nil;
                    for (UIGestureRecognizer *recognizer in all.lastObject.gestureRecognizers)
                        if ([recognizer.delegate respondsToSelector:@selector(scrubChannels:)]) scrubber=(id)recognizer.delegate;
                    NSString *track=[rail valueForKey:@"materialSignature"];
                    sample.fixtureState=UIGestureRecognizerStateBegan;
                    sample.fixtureLocation=[all.lastObject convertPoint:CGPointMake(CGRectGetMidX(all.lastObject.bounds),
                        CGRectGetMidY(all.lastObject.bounds)) toView:strip];
                    [scrubber scrubChannels:sample];
                    BOOL pressed=scrubber && track && [rail valueForKey:@"materialSignature"]==track && ([selection isEqual:@"glass"] ?
                        (!glass.hidden && HGTestFullGlassEffect(glass)) : glass==nil);
                    if (!pressed) NSLog(@"HEADER_PRESS %@/%@ scrubber=%@ sameRail=%d glass=%@ hidden=%d full=%d",
                        styles[0],selection,scrubber,[rail valueForKey:@"materialSignature"]==track,glass,glass.hidden,HGTestFullGlassEffect(glass));
                    aligned &= pressed;
                    sample.fixtureState=UIGestureRecognizerStateCancelled;
                    [scrubber scrubChannels:sample];
                    HGWaitForHeaderChannelLensToSettle(header);
                    aligned &= rail==Find(strip,@"honggo.appearance.header.channelRail") && [rail valueForKey:@"materialSignature"]==track && (!glass || glass.hidden);
                }
            }
            Check(aligned,@"four visible channel titles, touch slots and both selected styles agree on every host index");
            // Verify 柔性粉雾 (softRoseMist) and 粉雾玻璃 (roseMistGlass) on top channel bar,
            // including flat+plain style override, dark charcoal ink contrast, and clean restore.
            HGAppearanceApply(@{@"player.headerStyle":@"flat",@"player.headerSelectionStyle":@"plain",
                @"player.headerSelectionColor":@"softRoseMist"},nil);
            Layout(header);
            UIView *roseStrip=Find(header,material);
            UIView *roseLens=Find(roseStrip,@"honggo.appearance.header.swipeLens");
            UIView *rosePill=Find(roseLens,@"honggo.appearance.header.selectionPill");
            NSArray<UIButton *> *roseButtons=[roseStrip respondsToSelector:NSSelectorFromString(@"buttons")] ? [roseStrip valueForKey:@"buttons"] : nil;
            CGFloat sr=1,sg=1,sb=1,sa=0;
            if (roseButtons.count) {
                UIColor *selColor=[[roseButtons.firstObject titleColorForState:UIControlStateSelected]
                    resolvedColorWithTraitCollection:roseButtons.firstObject.traitCollection];
                [selColor getRed:&sr green:&sg blue:&sb alpha:&sa];
            }
            Check(roseButtons.count==4 && rosePill && !rosePill.hidden &&
                rosePill.layer.sublayers.count>=2 &&
                CGColorGetAlpha(roseLens.backgroundColor.CGColor)<0.01 &&
                sr<0.15 && sg<0.15 && sb<0.15 && sa>0.95,
                @"softRoseMist renders silky matte sakura pill with dark charcoal selected text even on flat+plain top channels");
            HGAppearanceApply(@{@"player.headerStyle":@"glass",@"player.headerSelectionStyle":@"glass",
                @"player.headerSelectionColor":@"roseMistGlass"},nil);
            Layout(header);
            UIView *glassStrip=Find(header,material);
            UIView *glassLens=Find(glassStrip,@"honggo.appearance.header.swipeLens");
            UIView *glassPill=Find(glassLens,@"honggo.appearance.header.selectionPill");
            UIView *glassRefraction=Find(glassLens,@"honggo.appearance.header.refraction");
            NSArray<UIButton *> *glassButtons=[glassStrip respondsToSelector:NSSelectorFromString(@"buttons")] ? [glassStrip valueForKey:@"buttons"] : nil;
            CGFloat gr=0,gg=0,gb=0,ga=0;
            if (glassButtons.count) {
                UIColor *selColor=[[glassButtons.firstObject titleColorForState:UIControlStateSelected]
                    resolvedColorWithTraitCollection:glassButtons.firstObject.traitCollection];
                [selColor getRed:&gr green:&gg blue:&gb alpha:&ga];
            }
            Check(glassButtons.count==4 && glassPill && !glassPill.hidden &&
                glassPill.layer.sublayers.count>=2 &&
                (!glassRefraction || [glassLens.subviews indexOfObjectIdenticalTo:glassPill]>[glassLens.subviews indexOfObjectIdenticalTo:glassRefraction]) &&
                CGColorGetAlpha(glassLens.backgroundColor.CGColor)<0.01 &&
                gr>0.95 && gg>0.95 && gb>0.95 && ga>0.95,
                @"roseMistGlass renders translucent sakura glass pill above refraction with white selected text");
            // Episode push/pop regression: re-attaching inside a mid-slide navigation wrapper (minX=-120)
            // and settling to minX=0 without resizing header.bounds must restore liquid glass + rose mist,
            // and headerSelectionColor!=default also activates even if player.headerGlass was NO.
            HGAppearanceSet(@"player.headerGlass",@NO,nil);
            HGAppearanceSet(@"player.headerSelectionColor",@"softRoseMist",nil);
            Layout(header);
            BOOL activeWithoutHeaderGlassToggle=(Find(header,@"honggo.appearance.header.selectionPill")!=nil);
            HGAppearanceApply(@{@"player.headerGlass":@YES,@"player.headerStyle":@"glass",
                @"player.headerSelectionStyle":@"glass",@"player.headerSelectionColor":@"roseMistGlass"},nil);
            CGRect savedHeaderFrame=header.frame;
            UIView *slideWrap=[[UIView alloc] initWithFrame:CGRectMake(-120,0,CGRectGetWidth(root.bounds),100)];
            [root addSubview:slideWrap];
            [header removeFromSuperview];
            HGAppearanceProcessView(header);
            [slideWrap addSubview:header];
            Layout(header);
            slideWrap.frame=CGRectMake(0,0,CGRectGetWidth(root.bounds),100);
            CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.06,false);
            BOOL restoredAfterSlidePop=(Find(header,material)!=nil &&
                Find(header,@"honggo.appearance.header.selectionPill")!=nil && categoryList.hidden);
            [root addSubview:header];
            header.frame=savedHeaderFrame;
            [slideWrap removeFromSuperview];
            Check(activeWithoutHeaderGlassToggle && restoredAfterSlidePop,
                @"top channel glass and rose-mist pill work without separate headerGlass toggle and recover automatically after slide-in episode pop");
            HGAppearanceApply(@{@"player.headerStyle":@"flat",@"player.headerSelectionStyle":@"plain",
                @"player.headerSelectionColor":@"default"},nil);
            Layout(header);
            UIView *restoredFlat=Find(header,material);
            Check([restoredFlat isKindOfClass:UISegmentedControl.class] &&
                !Find(header,@"honggo.appearance.header.selectionPill"),
                @"restoring default header selection color returns cleanly to stock UISegmentedControl without leftover pills");
        }
    }
    [listContainer removeFromSuperview];
    [channels refreshSelectedCellModel:@3 unselectedCellModel:@1];

    NSMutableDictionary *allHidden=[NSMutableDictionary dictionary];
    for(NSString *key in keys)allHidden[[@"layout.channels.hide." stringByAppendingString:key]]=@YES;
    channels.titles=[@[@"年度大赏"] arrayByAddingObjectsFromArray:titles];
    [categoryList reloadData];Layout(categoryList);
    HGAppearanceApply(allHidden,nil);Layout(header);
    BOOL annualOnly=!header.hidden && Find(header,material)!=nil;
    HGAppearanceSet(@"layout.channels.hide.annual",@YES,nil);Layout(header);
    Check(annualOnly && header.hidden,@"seasonal channel survives hiding the six other tools and can be hidden independently");
    channels.titles=titles;
    [categoryList reloadData];Layout(categoryList);
    HGAppearanceSet(@"layout.channels.hide.annual",@NO,nil);
    HGAppearanceApply(allHidden,nil);
    Check(header.hidden && !Find(header,material) && !Find(header,@"honggo.appearance.header.sidebar") &&
        !Find(header,@"honggo.appearance.header.search"),
        @"hiding all six native home controls also removes all header glass surfaces");
    HGAppearanceSet(@"layout.channels.hide.search",@NO,nil);
    searchGlassTop=Find(header,@"honggo.appearance.header.search");
    Check(!header.hidden && !Find(header,material) && !Find(header,@"honggo.appearance.header.sidebar") &&
        searchGlassTop && !search.searchButtonSlotView.hidden && header.sideBar.hidden && underline.hidden,
        @"hiding sidebar and channels leaves only the separated right circular search glass");
    right=[search.searchButtonSlotView convertRect:search.searchButtonSlotView.bounds toView:header];
    Check(fabs(CGRectGetWidth(searchGlassTop.frame)-CGRectGetHeight(searchGlassTop.frame))<0.5 &&
        fabs(CGRectGetMidX(searchGlassTop.frame)-CGRectGetMidX(right))<0.5 &&
        CGRectEqualToRect(search.frame,nativeSearch) && right.size.width==24,
        @"a lone search uses its own round glass surface around the unchanged native target");
    HGAppearanceSet(@"layout.channels.hide.follow",@NO,nil);
    Check(Find(header,material)!=nil && Find(header,@"honggo.appearance.header.search")!=nil,
        @"restoring a channel restores the separate center pill alongside the search circle");
    for(NSString *key in allHidden.allKeys)allHidden[key]=@NO;
    HGAppearanceApply(allHidden,nil);

    search.searchBgView=PageChromeControl(search,search.bounds);
    search.searchView=PageChromeControl(search,CGRectMake(3,10,18,18));
    search.imageSearchContainer=PageChromeControl(search,CGRectMake(12,0,30,24));
    header.findDramaAIEntranceViewV731=PageChromeControl(header,CGRectMake(240,0,42,44));
    HGAppearanceSet(@"layout.channels.hide.search",@YES,nil);
    header.isFindDramaSearchPresentationActiveV731=YES;Layout(header);
    Check(!search.hidden && !search.searchButtonSlotView.hidden && Find(search.searchBgView,material) && !Find(search.searchView,material) && Find(search.imageSearchContainer,material) &&
        Find(header.findDramaAIEntranceViewV731,material) && ![header.subviews.firstObject.accessibilityIdentifier isEqual:material] &&
        !Find(header,@"honggo.appearance.header.sidebar") && !Find(header,@"honggo.appearance.header.search") &&
        CGAffineTransformIsIdentity(header.sideBar.transform) && CGAffineTransformIsIdentity(search.searchButtonSlotView.transform),
        @"finder mode restores the shared search control and removes separated home circles");
    HGAppearanceSet(@"layout.channels.hide.search",@NO,nil);[header removeFromSuperview];

    FQTheaterViewController *finder=[HGAObservedTheaterFixture new];
    [host addChildViewController:finder];finder.view.frame=CGRectMake(0,140,280,90);
    [root addSubview:finder.view];[finder didMoveToParentViewController:host];
    finder.searchBgView=PageChromeControl(finder.view,CGRectMake(0,0,180,34));
    finder.searchView=PageChromeControl(finder.view,CGRectMake(5,8,18,18));
    finder.imageSearchContainer=PageChromeControl(finder.view,CGRectMake(167,0,50,34));
    finder.normalImageSearchView=[[HGAFinderRecognitionFixture alloc] initWithFrame:finder.imageSearchContainer.bounds];
    finder.normalImageSearchView.separatorView=PageChromeControl(finder.normalImageSearchView,CGRectMake(2,7,1,20));
    UIImage *cameraOriginal=[[UIImage systemImageNamed:@"camera"] imageWithRenderingMode:UIImageRenderingModeAlwaysOriginal];
    UIImageView *camera=[[UIImageView alloc] initWithImage:cameraOriginal];
    camera.tintColor=UIColor.systemOrangeColor;
    [finder.normalImageSearchView addSubview:camera];finder.normalImageSearchView.cameraIconView=camera;
    [finder.imageSearchContainer addSubview:finder.normalImageSearchView];
    finder.aiSearchEntranceView=PageChromeControl(finder.view,CGRectMake(225,0,40,34));
    finder.aiSearchEntranceImageView=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"face.smiling"]];
    [finder.aiSearchEntranceView addSubview:finder.aiSearchEntranceImageView];
    CGRect nativeRecognition=finder.imageSearchContainer.frame,nativeSearchField=finder.searchBgView.frame;
    FQFeedTabFilterPanelEntranceView *filterShortcut=[[FQFeedTabFilterPanelEntranceView alloc] initWithFrame:CGRectMake(0,0,48,34)];
    filterShortcut.backgroundView=[[UIImageView alloc] initWithFrame:filterShortcut.bounds];
    [filterShortcut addSubview:filterShortcut.backgroundView];
    [finder.view addSubview:filterShortcut];
    Layout(filterShortcut);
    NSArray *labels=@[@"筛选",@"排行榜",@"新剧",@"预约",@"其他"];
    NSMutableArray *shortcuts=[NSMutableArray array];
    for(NSUInteger i=0;i<labels.count;i++) {
        SSBookStoreEntranceView *shortcut=[[SSBookStoreEntranceView alloc] initWithFrame:CGRectMake(i*55,44,52,34)];
        shortcut.bgImgView=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"rectangle.fill"]];
        shortcut.bgImgView.frame=shortcut.bounds;[shortcut addSubview:shortcut.bgImgView];
        shortcut.iconImgView=[[UIImageView alloc] initWithImage:cameraOriginal];
        shortcut.iconImgView.tintColor=UIColor.systemOrangeColor;
        [shortcut addSubview:shortcut.iconImgView];
        shortcut.nameLabel=[[UILabel alloc] initWithFrame:shortcut.bounds];shortcut.nameLabel.text=labels[i];
        [shortcut addSubview:shortcut.nameLabel];[finder.view addSubview:shortcut];[shortcuts addObject:shortcut];Layout(shortcut);
    }
    HGAppearanceProcessController(finder);
    UIView *searchGlass=Find(finder.searchBgView,material);
    UIView *recognitionGlass=Find(finder.imageSearchContainer,material);
    UIView *assistantGlass=Find(finder.aiSearchEntranceView,material);
    CGRect searchSurface=[searchGlass convertRect:searchGlass.bounds toView:finder.view];
    CGRect recognitionSurface=[recognitionGlass convertRect:recognitionGlass.bounds toView:finder.view];
    Check(searchGlass && recognitionGlass && assistantGlass && !Find(finder.searchView,material) &&
        fabs(CGRectGetMinX(recognitionSurface)-CGRectGetMaxX(searchSurface)-7)<0.01 &&
        CGRectGetHeight(searchGlass.frame)==34 && CGRectGetHeight(recognitionGlass.frame)==34 &&
        CGRectGetWidth(assistantGlass.frame)==34 && CGRectGetHeight(assistantGlass.frame)==34 &&
        CGRectEqualToRect(finder.searchBgView.frame,nativeSearchField) &&
        CGRectEqualToRect(finder.imageSearchContainer.frame,nativeRecognition) &&
        finder.normalImageSearchView.separatorView.hidden,
        @"finder search and recognition have separate glass with a seven-point gap and an independent round AI control");
    Check(HGTestPageGlassSurface(searchGlass,finder.view) && HGTestPageGlassSurface(recognitionGlass,finder.view) &&
        HGTestPageGlassSurface(assistantGlass,finder.view),
        @"Finder mounts full-size system glass behind its original input and gestures");
    UIImageView *aiGlyph=(id)Find(finder.aiSearchEntranceView,@"honggo.appearance.finder.ai");
    UIColor *light=[camera.tintColor resolvedColorWithTraitCollection:[UITraitCollection traitCollectionWithUserInterfaceStyle:UIUserInterfaceStyleLight]];
    UIColor *dark=[aiGlyph.tintColor resolvedColorWithTraitCollection:[UITraitCollection traitCollectionWithUserInterfaceStyle:UIUserInterfaceStyleDark]];
    CGFloat lightValue=1,darkValue=0;
    [light getRed:&lightValue green:NULL blue:NULL alpha:NULL];
    [dark getRed:&darkValue green:NULL blue:NULL alpha:NULL];
    Check(camera.image.renderingMode==UIImageRenderingModeAlwaysTemplate && lightValue<0.01 && darkValue>0.99 &&
        finder.aiSearchEntranceImageView.hidden && !aiGlyph.userInteractionEnabled,
        @"finder camera and independent AI glyph take light and dark ink without intercepting the native press");
    finder.view.alpha=0;
    [finder relayoutHeader];
    Check(Find(finder.searchBgView,material)==searchGlass && Find(finder.imageSearchContainer,material)==recognitionGlass &&
        Find(finder.aiSearchEntranceView,material)==assistantGlass && Find(finder.aiSearchEntranceView,@"honggo.appearance.finder.ai")==aiGlyph &&
        finder.normalImageSearchView.separatorView.hidden && [finder.searchBgView.backgroundColor isEqual:UIColor.clearColor],
        @"finder relayout keeps all three fitted surfaces while the host page is fading in");
    finder.view.alpha=1;
    [finder.view removeFromSuperview];
    HGAppearanceProcessController(finder);
    BOOL retained=searchGlass.superview==finder.searchBgView && recognitionGlass.superview==finder.imageSearchContainer &&
        assistantGlass.superview==finder.aiSearchEntranceView;
    [root addSubview:finder.view];
    [finder viewWillAppear:NO];
    Check(retained && Find(finder.searchBgView,material)==searchGlass && Find(finder.imageSearchContainer,material)==recognitionGlass &&
        Find(finder.aiSearchEntranceView,material)==assistantGlass && finder.normalImageSearchView.separatorView.hidden,
        @"finder page detachment and reappearance retain the three glass views and stock divider ownership");
    HGAppearanceSet(@"player.finderAI",@NO,nil);
    HGAppearanceProcessController(finder);
    CGRect moved=finder.imageSearchContainer.frame;
    HGAppearanceProcessController(finder);
    UIView *recognitionHit=[finder.view hitTest:CGPointMake(CGRectGetMidX(moved),CGRectGetMidY(moved)) withEvent:nil];
    Check(finder.aiSearchEntranceView.hidden && !Find(finder.aiSearchEntranceView,material) &&
        fabs(CGRectGetMaxX(moved)-CGRectGetMaxX(finder.aiSearchEntranceView.frame))<0.01 &&
        CGRectEqualToRect(moved,finder.imageSearchContainer.frame) &&
        (recognitionHit==finder.imageSearchContainer || [recognitionHit isDescendantOfView:finder.imageSearchContainer]) &&
        fabs(CGRectGetMaxX(searchGlass.frame)-CGRectGetMinX(moved)+7)<0.01,
        @"hiding AI shifts native recognition to the vacated slot and fills the search gap without cumulative movement");
    HGAppearanceSet(@"player.finderAI",@YES,nil);
    HGAppearanceProcessController(finder);
    Check(!finder.aiSearchEntranceView.hidden && Find(finder.aiSearchEntranceView,material) &&
        CGRectEqualToRect(finder.imageSearchContainer.frame,nativeRecognition),
        @"showing AI restores the original recognition layout and native entrance");
    finder.imageSearchContainer.hidden=YES;
    HGAppearanceProcessController(finder);
    Check(CGRectEqualToRect(searchGlass.frame,finder.searchBgView.bounds) &&
        !Find(finder.imageSearchContainer,material) && !finder.normalImageSearchView.separatorView.hidden,
        @"finder restores the full search surface when its recognition tool is unavailable");
    finder.imageSearchContainer.hidden=NO;
    HGAppearanceProcessController(finder);
    BOOL scoped=Find(filterShortcut,material)!=nil && filterShortcut.backgroundView.hidden;
    for(NSUInteger i=0;i<shortcuts.count;i++) {
        SSBookStoreEntranceView *shortcut=shortcuts[i];
        scoped&=(Find(shortcut,material)!=nil)==(i<4) && shortcut.bgImgView.hidden==(i<4) && !shortcut.nameLabel.hidden &&
            shortcut.iconImgView.image==cameraOriginal && [shortcut.iconImgView.tintColor isEqual:UIColor.systemOrangeColor];
    }
    SSBookStoreEntranceView *reused=shortcuts.firstObject;
    UIImageView *previousCover=reused.bgImgView;
    UIImageView *currentCover=[[UIImageView alloc] initWithImage:previousCover.image];
    currentCover.frame=previousCover.frame;
    [previousCover removeFromSuperview];
    [reused insertSubview:currentCover belowSubview:reused.nameLabel];
    reused.bgImgView=currentCover;
    Layout(reused);
    scoped&=!previousCover.hidden && currentCover.hidden;
    reused.model=@"其他";
    BOOL lateBinding=!currentCover.hidden && !Find(reused,material);
    reused.model=@"排行榜";
    Check(lateBinding && currentCover.hidden && Find(reused,material),
        @"reused catalogue shortcut reconciles its host paint when the model changes without a layout pass");
    NSUInteger getterCalls=reused.backgroundGetterCalls;
    HGAppearanceSet(@"player.finderGlass",@NO,nil);
    scoped&=reused.backgroundGetterCalls==getterCalls && !Find(finder.view,material) && !filterShortcut.backgroundView.hidden &&
        !finder.normalImageSearchView.separatorView.hidden &&
        [finder.searchBgView.backgroundColor isEqual:UIColor.systemGrayColor] && camera.image==cameraOriginal &&
        [camera.tintColor isEqual:UIColor.systemOrangeColor] && !finder.aiSearchEntranceImageView.hidden && !aiGlyph.superview;
    for(SSBookStoreEntranceView *shortcut in shortcuts)scoped&=!shortcut.bgImgView.hidden && shortcut.bgImgView.image!=nil;
    Check(scoped,@"finder glass keeps the four shortcut icons' native colors and restores search backgrounds on disable");
    HGAppearanceSet(@"player.finderAI",@NO,nil);
    HGAppearanceProcessController(finder);
    Check(finder.aiSearchEntranceView.hidden && !Find(finder.view,material) &&
        CGRectEqualToRect(moved,finder.imageSearchContainer.frame),
        @"finder AI visibility and recognition reflow also work without finder glass");
    HGAppearanceSet(@"player.finderAI",@YES,nil);
    HGAppearanceSet(@"player.finderGlass",@YES,nil);
    finder.view.frame=CGRectMake(0,140,440,180);
    finder.searchBgView.frame=CGRectMake(12,0,368,38);
    finder.aiSearchEntranceView.frame=CGRectMake(392,1,36,36);
    [finder.searchBgView addSubview:finder.imageSearchContainer];
    finder.imageSearchContainer.frame=CGRectMake(297.6666667,0,58.3333333,38);
    finder.searchBgView.clipsToBounds=YES;
    finder.imageSearchContainer.clipsToBounds=YES;
    finder.aiSearchEntranceView.clipsToBounds=YES;
    finder.normalImageSearchView.frame=CGRectMake(0,7.3333333,58.3333333,23.6666667);
    camera.frame=CGRectMake(12.3333333,3.6666667,16,16);
    UILabel *recognitionText=[[UILabel alloc] initWithFrame:CGRectMake(30.3333333,2,28,19.6666667)];
    finder.normalImageSearchView.textLabel=recognitionText;
    [finder.normalImageSearchView addSubview:recognitionText];
    finder.tabContainer=PageChromeControl(finder.view,CGRectMake(0,42,440,30));
    FQRJXCategoryTitleCell *novels=PageChromeTitle(finder.tabContainer,@"小说",10);
    FQRJXCategoryTitleCell *films=PageChromeTitle(finder.tabContainer,@"电影",64);
    HGAppearanceProcessController(finder);
    searchGlass=(id)Find(finder.searchBgView,material);
    recognitionGlass=Find(finder.imageSearchContainer,material);
    assistantGlass=Find(finder.aiSearchEntranceView,material);
    CGRect ink=CGRectUnion([recognitionText convertRect:recognitionText.bounds toView:finder.imageSearchContainer],
        [camera convertRect:camera.bounds toView:finder.imageSearchContainer]);
    CGRect recognizerRect=[finder.imageSearchContainer convertRect:finder.imageSearchContainer.bounds toView:finder.view];
    searchSurface=[searchGlass convertRect:searchGlass.bounds toView:finder.view];
    recognitionSurface=[recognitionGlass convertRect:recognitionGlass.bounds toView:finder.view];
    CGRect aiSurface=[assistantGlass convertRect:assistantGlass.bounds toView:finder.view];
    Check(searchGlass && recognitionGlass && assistantGlass &&
        fabs(finder.aiSearchEntranceView.frame.origin.x-CGRectGetMaxX(recognizerRect)-12)<0.01 &&
        fabs(CGRectGetMinX(aiSurface)-CGRectGetMaxX(recognitionSurface)-
            (CGRectGetMinX(recognitionSurface)-CGRectGetMaxX(searchSurface)))<0.01 &&
        fabs(CGRectGetMidY(searchSurface)-CGRectGetMidY(recognitionSurface))<0.01 &&
        fabs(CGRectGetMidY(aiSurface)-CGRectGetMidY(recognitionSurface))<0.01 &&
        CGRectGetHeight(searchSurface)==38 && CGRectGetHeight(recognitionSurface)==38 &&
        CGRectGetHeight(aiSurface)==36 && CGRectGetWidth(aiSurface)==36,
        @"the nested theatre glass keeps the native 38pt capsules and 36pt AI disc with even gaps");
    Check(recognitionGlass && CGRectGetMaxX(ink)<CGRectGetMaxX(recognitionGlass.frame)-5 &&
        fabs(CGRectGetMidX(ink)-CGRectGetMidX(recognitionGlass.frame))<0.1,
        @"the nested theatre centers camera and recognition text inside the capsule");
    UIView *cue=PageChromeControl(finder.searchBgView,CGRectMake(32,0,240,38));
    UITapGestureRecognizer *wordTap=[[UITapGestureRecognizer alloc] init];
    UITapGestureRecognizer *imageTap=[[UITapGestureRecognizer alloc] init];
    [finder.searchBgView addGestureRecognizer:wordTap];
    [finder.imageSearchContainer addGestureRecognizer:imageTap];
    BOOL finderButtonsIndependent=YES;
    for(NSUInteger mask=0;mask<8;mask++) {
        BOOL words=(mask&1)!=0,image=(mask&2)!=0,ai=(mask&4)!=0;
        HGAppearanceApply(@{@"player.finderSearch":@(words),@"player.finderRecognition":@(image),
            @"player.finderAI":@(ai)},nil);
        HGAppearanceProcessController(finder);
        finderButtonsIndependent &= finder.searchBgView.hidden==(!words && !image) && finder.searchView.hidden==!words &&
            (finder.searchBgView.hidden || cue.hidden==!words) && finder.imageSearchContainer.hidden==!image &&
            finder.aiSearchEntranceView.hidden==!ai && imageTap.enabled && wordTap.enabled==(words || !image);
        if(image) {
            UIView *slot=finder.imageSearchContainer;
            CGPoint center=[slot convertPoint:CGPointMake(CGRectGetMidX(slot.bounds),CGRectGetMidY(slot.bounds)) toView:finder.view];
            UIView *hit=[finder.view hitTest:center withEvent:nil];
            finderButtonsIndependent &= hit==slot || [hit isDescendantOfView:slot];
        }
    }
    Check(finderButtonsIndependent,@"all eight Finder visibility combinations preserve recognition hit-testing inside the search field and restore the host search tap");
    BOOL finderRimsOpen=!finder.searchBgView.clipsToBounds && !finder.imageSearchContainer.clipsToBounds &&
        !finder.aiSearchEntranceView.clipsToBounds;
    HGAppearanceSet(@"player.finderGlass",@NO,nil);
    Check(finderRimsOpen && finder.searchBgView.clipsToBounds && finder.imageSearchContainer.clipsToBounds &&
        finder.aiSearchEntranceView.clipsToBounds,
        @"Finder opens the native glass rim paths and restores the host clips when disabled");
    HGAppearanceSet(@"player.finderGlass",@YES,nil);
    HGAppearanceSet(@"finder.hide.category.novels",@YES,nil);
    HGAppearanceSet(@"finder.hide.shortcut.filter",@YES,nil);
    Check(novels.hidden && !films.hidden && filterShortcut.hidden && !((UIView *)shortcuts[1]).hidden,
        @"finder category and shortcut hide switches affect only their selected items");
    SSVideoDistributionGoldenPositionCell *golden=[[SSVideoDistributionGoldenPositionCell alloc] initWithFrame:CGRectMake(12,100,416,32)];
    UICollectionViewLayout *goldenLayout=[UICollectionViewFlowLayout new];
    golden.collectionView=[[UICollectionView alloc] initWithFrame:golden.bounds collectionViewLayout:goldenLayout];
    [golden.contentView addSubview:golden.collectionView];[finder.view addSubview:golden];
    HGAFinderGoldenItemFixture *goldenFilter=[HGAFinderGoldenItemFixture new];goldenFilter.text=@"筛选";
    HGAFinderGoldenItemFixture *goldenRank=[HGAFinderGoldenItemFixture new];goldenRank.text=@"排行榜";
    golden.model=[SSVideoDistributionGoldenPositionModel new];golden.model.goldenLineItemArr=@[goldenFilter,goldenRank];
    SSVideoDistributionGoldenPositionSubCell *entry=[[SSVideoDistributionGoldenPositionSubCell alloc]
        initWithFrame:CGRectMake(110,0,98,32)];
    entry.innerContentView=PageChromeControl(entry.contentView,CGRectMake(2,0,75,32));
    entry.backgroundImageView=[[UIImageView alloc] initWithFrame:entry.innerContentView.bounds];
    [entry.innerContentView addSubview:entry.backgroundImageView];
    entry.borderView=PageChromeControl(entry.innerContentView,entry.innerContentView.bounds);
    entry.iconImgView=[[UIImageView alloc] initWithImage:cameraOriginal];
    entry.iconImgView.frame=CGRectMake(4,6,20,20);
    [entry.innerContentView addSubview:entry.iconImgView];
    entry.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(28,0,47,32)];
    [entry.innerContentView addSubview:entry.titleLabel];
    [golden.contentView addSubview:entry];
    [entry setData:goldenRank styleConfig:nil];
    [entry onDarkModeChange:YES];
    NSIndexPath *rankIndex=[NSIndexPath indexPathForItem:1 inSection:0];
    [golden collectionView:golden.collectionView willDisplayCell:entry forItemAtIndexPath:rankIndex];
    UIVisualEffectView *entryGlass=(id)Find(entry.contentView,material);
    Layout(entryGlass);
    BOOL usesRequiredMaterial=!HGNativeGlassConfigured() || UIAccessibilityIsReduceTransparencyEnabled() ||
        [entryGlass.effect isKindOfClass:NSClassFromString(@"UIGlassEffect")];
    CGRect iconInk=[entry.iconImgView convertRect:entry.iconImgView.bounds toView:entry.contentView];
    CGRect titleInk=[entry.titleLabel convertRect:entry.titleLabel.bounds toView:entry.contentView];
    Check(fabs(CGRectGetMidX(CGRectUnion(iconInk,titleInk))-CGRectGetMidX(entryGlass.frame))<0.01 &&
        fabs(CGRectGetMinX(titleInk)-CGRectGetMaxX(iconInk)-4)<0.01,
        @"the theatre shortcut centers the icon and title as a group and preserves their native spacing");
    Check(entryGlass.superview==entry.contentView && CGRectEqualToRect(entryGlass.frame,CGRectInset(entry.contentView.bounds,1,0)) &&
        entryGlass.layer.cornerRadius==16 && usesRequiredMaterial &&
        !entryGlass.userInteractionEnabled && entry.backgroundImageView.hidden && entry.borderView.hidden &&
        [entry.backgroundColor isEqual:UIColor.clearColor] && [entry.contentView.backgroundColor isEqual:UIColor.clearColor] &&
        [entry.innerContentView.backgroundColor isEqual:UIColor.clearColor] && entry.iconImgView.image==cameraOriginal,
        @"the theatre shortcut glass surrounds the full cell after native display and theme updates and preserves its raster icon");
    HGAppearanceSet(@"player.finderGlass",@NO,nil);
    Check(!Find(entry,material) && !entry.backgroundImageView.hidden && !entry.borderView.hidden &&
        CGAffineTransformIsIdentity(entry.innerContentView.transform) &&
        [entry.backgroundColor isEqual:UIColor.systemGrayColor] && [entry.contentView.backgroundColor isEqual:UIColor.systemGrayColor],
        @"disabling theatre glass restores the last native shortcut fill and outline");
    HGAppearanceSet(@"player.finderGlass",@YES,nil);
    Layout(golden);
    NSIndexPath *filterIndex=[NSIndexPath indexPathForItem:0 inSection:0];
    Check([golden collectionView:golden.collectionView layout:goldenLayout sizeForItemAtIndexPath:filterIndex].width<0.1 &&
        [golden collectionView:golden.collectionView layout:goldenLayout sizeForItemAtIndexPath:rankIndex].width==98,
        @"the observed theatre shortcut row reclaims the hidden item without renumbering native actions");
    FQFeedListView *feedList=[FQFeedListView new];
    [finder.view addSubview:feedList];
    HGAFinderLayoutData *section=[HGAFinderLayoutData new];
    feedList.dataSource=[HGAFinderLayoutData new];
    feedList.dataSource.sectionModels=@[section];
    section.cellModels=@[golden.model];
    CGFloat (^rowHeight)(void)=^CGFloat{
        return [feedList heightForRowAtIndexPathWithCollectionView:golden.collectionView layout:goldenLayout indexPath:filterIndex itemWidth:416];
    };
    UIEdgeInsets (^padding)(void)=^UIEdgeInsets{
        return [feedList insetForSectionWithCollectionView:golden.collectionView layout:goldenLayout section:0];
    };
    Check(rowHeight()==32 && padding().bottom==12,@"a partially visible shortcut row keeps its native space");
    HGAppearanceSet(@"finder.hide.shortcut.ranking",@YES,nil);
    Check(rowHeight()==0 && UIEdgeInsetsEqualToEdgeInsets(padding(),UIEdgeInsetsMake(0,12,0,12)),
        @"hiding the last shortcut removes both its outer row height and vertical section insets");
    section.cellModels=@[golden.model,[NSObject new]];
    Check(rowHeight()==0 && padding().bottom==12,@"a mixed section keeps its content margins");
    HGAppearanceSet(@"finder.hide.shortcut.ranking",@NO,nil);
    Check(rowHeight()==32,@"re-enabling a shortcut restores the row even while its cell is offscreen");
    HGAppearanceSet(@"finder.hide.category.row",@YES,nil);
    Check(finder.tabContainer.hidden && !finder.searchBgView.hidden,@"finder hides its whole stock category row without affecting search");
    HGAppearanceSet(@"finder.hide.category.row",@NO,nil);
    HGAppearanceSet(@"finder.hide.category.novels",@NO,nil);
    HGAppearanceSet(@"finder.hide.shortcut.filter",@NO,nil);
    Check(!finder.tabContainer.hidden && !novels.hidden && !filterShortcut.hidden &&
        [golden collectionView:golden.collectionView layout:goldenLayout sizeForItemAtIndexPath:filterIndex].width==98,
        @"restoring finder switches reuses the original category and shortcut controls");
    [finder willMoveToParentViewController:nil];[finder.view removeFromSuperview];[finder removeFromParentViewController];

    SSMinePageKMPFunctionDepend *functions=[SSMinePageKMPFunctionDepend new];
    NSArray *mineNames=@[@"商城",@"消息",@"游戏",@"追更",@"更多\n功能",@"其他"];
    NSMutableArray *items=[NSMutableArray array];
    for(NSString *title in mineNames) {
        HGAMineShortcutFixture *item=[HGAMineShortcutFixture new];item.title=title;[items addObject:item];
    }
    functions.items=items;
    HGAppearanceSet(@"mine.hide.shortcut.games",@YES,nil);
    HGAppearanceSet(@"mine.hide.shortcut.more",@YES,nil);
    Check([functions.getFunctionSnapshot isEqual:@[items[0],items[1],items[3],items[5]]] && [functions.functionItems isEqual:items],
        @"Mine filters only the published navigation card snapshot and keeps its native route records");
    HGAppearanceSet(@"mine.hide.shortcut.games",@NO,nil);
    HGAppearanceSet(@"mine.hide.shortcut.more",@NO,nil);
    Check([functions.getFunctionSnapshot isEqual:items],@"Mine restores the original function card ordering");

    // 1.8.2 Mine shortcut promotional banner/card filter (e.g., 破200万预约 / 周末更多好剧 > / 周末追剧社):
    HGAMineShortcutFixture *promoReserve=[HGAMineShortcutFixture new];
    promoReserve.title=@"破200万预约";
    promoReserve.subtitle=@"周末更多好剧 >";
    HGAMineShortcutFixture *promoText=[HGAMineShortcutFixture new];
    promoText.title=@"周末追剧社";
    promoText.subtitle=@"破200万预约 周末更多好剧 >";
    HGAMineShortcutFixture *promoBanner=[HGAMineShortcutFixture new];
    promoBanner.title=@"";
    promoBanner.backgroundPic=@"https://example.invalid/weekend-banner.png";
    HGAMineShortcutFixture *promoImageOnly=[HGAMineShortcutFixture new];
    promoImageOnly.title=@"";
    promoImageOnly.imageUrl=@"https://example.invalid/weekend-drama-card.png";
    HGAMineShortcutFixture *welfare=[HGAMineShortcutFixture new];
    welfare.title=@"福利";
    welfare.subtitle=@"去领取";
    NSArray *mixedMineItems=@[promoReserve,promoText,promoBanner,promoImageOnly,welfare,items[0],items[1],items[5]];
    functions.items=mixedMineItems;
    BOOL savedMkt=HGIsEnabled(HGMarketing),savedFeed=HGIsEnabled(HGFeed),savedEcom=HGIsEnabled(HGEcommerce);
    HGSetEnabled(HGMarketing,YES);
    NSArray *filteredPromoSnap=functions.getFunctionSnapshot;
    BOOL promoFiltered=[filteredPromoSnap isEqual:@[welfare,items[0],items[1],items[5]]] &&
        [functions.functionItems isEqual:mixedMineItems];
    HGSetEnabled(HGMarketing,NO);HGSetEnabled(HGFeed,NO);HGSetEnabled(HGEcommerce,NO);
    BOOL promoRestored=[functions.getFunctionSnapshot isEqual:mixedMineItems];
    HGSetEnabled(HGMarketing,savedMkt);HGSetEnabled(HGFeed,savedFeed);HGSetEnabled(HGEcommerce,savedEcom);
    functions.items=items;
    Check(promoFiltered && promoRestored,
        @"Mine filters promotional shortcut cards like 破200万预约/周末更多好剧 and banner items while preserving standard shortcuts and restoring when ad switches are off");

    SSMineWorksKMPPublishEntranceController *publish=[SSMineWorksKMPPublishEntranceController new];
    publish.hostView=[UIView new];publish.publishButton=[UIButton new];
    [publish.hostView addSubview:publish.publishButton];
    publish.loggedIn=YES;
    [publish updateVisibility];
    HGAppearanceSet(@"mine.show.publish",@NO,nil);
    Check(publish.publishButton.hidden,@"turning off the floating publish entrance hides the mounted profile button");
    [publish updateVisibility];
    Check(publish.publishButton.hidden,@"profile visibility updates respect the publish switch");
    HGAppearanceSet(@"mine.show.publish",@YES,nil);
    Check(!publish.publishButton.hidden,@"re-enabling publish restores its native visibility");
    publish.loggedIn=NO;[publish updateVisibility];
    HGAppearanceSet(@"mine.show.publish",@NO,nil);HGAppearanceSet(@"mine.show.publish",@YES,nil);
    Check(publish.publishButton.hidden,@"re-enabling publish leaves a native signed-out entrance hidden");
    SSMine737KMPViewController *nativeMine=[SSMine737KMPViewController new];
    [host addChildViewController:nativeMine];
    nativeMine.view.frame=CGRectMake(0,0,440,150);[root addSubview:nativeMine.view];
    [nativeMine didMoveToParentViewController:host];
    nativeMine.minePageKMPHandle=[HGAMineTitleHandleFixture new];
    UIView *titleBar=PageChromeControl(nativeMine.view,CGRectMake(0,0,440,106));
    nativeMine.minePageKMPHandle.titleBarView=titleBar;
    Class rendererClass=HGAPageFixtureViewClass("DanceUICompose.ComposeRenderingUIViewImpl");
    Class glyphClass=HGAPageFixtureViewClass("DanceUI._InheritedView");
    if(UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPhone && root.window.safeAreaInsets.top>0 &&
       root.window.bounds.size.height>root.window.bounds.size.width) {
        CGFloat safe=root.window.safeAreaInsets.top;
        SSMine737KMPViewController *drawer=[SSMine737KMPViewController new];
        SSMine737KMPRootView *mineRoot=[[SSMine737KMPRootView alloc] initWithFrame:CGRectMake(-252,0,440,956)];
        drawer.view=mineRoot;
        Class drawerClass=HGAPageFixtureViewClass("RKMPandroidx.compose.ui.window.ComposeView4");
        mineRoot.sidebarView=[[drawerClass alloc] initWithFrame:CGRectMake(440,0,252,956)];
        [mineRoot addSubview:mineRoot.sidebarView];
        Class rowClass=HGAPageFixtureViewClass("DanceUI._RenderNodeLayerView");
        UIView *settingsRow=[[rowClass alloc] initWithFrame:CGRectMake(0,0,252,56)];
        [mineRoot.sidebarView addSubview:settingsRow];
        [root.window addSubview:mineRoot];
        SSMinePageKMPDepend *menu=[SSMinePageKMPDepend new];
        menu.host=drawer;drawer.minePageKMPDepend=menu;
        CGRect nativeFrame=mineRoot.sidebarView.frame;
        BOOL stable=YES;
        for(NSUInteger i=0;i<4;i++) {
            // The host reapplies the full-height frame even for a closed drawer.
            mineRoot.frame=CGRectMake(i%2 ? -252 : 0,0,440,956);
            [menu updateSidebarTopInset:0];
            mineRoot.sidebarView.frame=nativeFrame;
            [drawer viewDidLayoutSubviews];
            CGRect corrected=CGRectMake(440,safe,252,956-safe);
            stable &= CGRectEqualToRect(mineRoot.sidebarView.frame,corrected) &&
                mineRoot.frame.origin.x==(i%2 ? -252 : 0) && menu.sidebarInset==safe;
            mineRoot.sidebarView.frame=nativeFrame;
            stable &= CGRectEqualToRect(mineRoot.sidebarView.frame,corrected);
        }
        CGPoint hit=[settingsRow convertPoint:CGPointMake(80,28) toView:root.window];
        Check(stable && menu.sidebarInsetCalls==4 && hit.y==safe+28 &&
            CGRectContainsPoint(root.window.bounds,hit) &&
            [mineRoot.sidebarView hitTest:[mineRoot.sidebarView convertPoint:hit fromView:root.window] withEvent:nil]==settingsRow,
            @"Mine applies safe top before repeated native writes, keeping Settings tappable and the bottom fixed");
        settingsRow.frame=CGRectMake(0,safe,252,56);
        [drawer viewDidLayoutSubviews];
        Check(CGRectEqualToRect(mineRoot.sidebarView.frame,nativeFrame),
            @"an inset supplied by Compose replaces the drawer correction without double padding");
        [menu updateSidebarTopInset:safe+12];
        Check(menu.sidebarInset==safe+12 && menu.sidebarInsetCalls==5,
            @"Mine preserves an already larger native drawer inset");
        [mineRoot removeFromSuperview];
        SSKMPRankDetailPageViewController *rank=[SSKMPRankDetailPageViewController new];
        rank.view=[[UIView alloc] initWithFrame:CGRectMake(0,0,440,956)];
        rank.kmpContentView=[[UIView alloc] initWithFrame:rank.view.bounds];
        [rank.view addSubview:rank.kmpContentView];
        UIView *back=[[glyphClass alloc] initWithFrame:CGRectMake(20,10,24,24)];
        UIView *share=[[glyphClass alloc] initWithFrame:CGRectMake(400,10,24,24)];
        [rank.kmpContentView addSubview:back];[rank.kmpContentView addSubview:share];
        [root.window addSubview:rank.view];HGAppearanceProcessController(rank);HGAppearanceProcessController(rank);
        Check([rank.view hitTest:CGPointMake(32,safe+22) withEvent:nil]==back &&
            [rank.view hitTest:CGPointMake(412,safe+22) withEvent:nil]==share &&
            CGRectGetMaxY(rank.kmpContentView.frame)==956,@"rank return and share hit targets move together below the cutout");
        back.frame=CGRectOffset(back.frame,0,safe);share.frame=CGRectOffset(share.frame,0,safe);
        HGAppearanceProcessController(rank);
        Check(CGRectEqualToRect(rank.kmpContentView.frame,rank.view.bounds),@"a native rank inset replaces the correction");
        [rank.view removeFromSuperview];
    }
    UIView *renderer=[[rendererClass alloc] initWithFrame:titleBar.bounds];[titleBar addSubview:renderer];
    UIView *moon=[[glyphClass alloc] initWithFrame:CGRectMake(360,72,24,24)];[renderer addSubview:moon];
    UIView *menu=[[glyphClass alloc] initWithFrame:CGRectMake(400,72,24,24)];[renderer addSubview:menu];
    moon.clipsToBounds=YES;menu.clipsToBounds=YES;
    HGAppearanceProcessController(nativeMine);
    BOOL moonGlass=NO,menuGlass=NO;
    for(UIView *backing in titleBar.subviews) {
        UIView *glass=Find(backing,material);
        if(!HGTestPageGlassSurface(glass,nil) || backing.userInteractionEnabled)continue;
        CGRect frame=[glass convertRect:glass.bounds toView:titleBar];
        moonGlass|=CGRectEqualToRect(frame,CGRectMake(357,69,30,30));
        menuGlass|=CGRectEqualToRect(frame,CGRectMake(397,69,30,30));
    }
    Check(moonGlass && menuGlass && titleBar.subviews.lastObject==renderer &&
        moon.clipsToBounds && menu.clipsToBounds && CGRectEqualToRect(moon.frame,CGRectMake(360,72,24,24)) &&
        CGRectEqualToRect(menu.frame,CGRectMake(400,72,24,24)),
        @"Mine places equal 30pt non-overlapping glass behind both 40pt-spaced clipped title glyphs while keeping the native frames");
    HGAppearanceSet(@"player.mineGlass",@NO,nil);
    Check(!Find(nativeMine.view,material),@"Mine's title-bar materials restore together with the appearance switch");
    nativeMine.minePageKMPDepend=[SSMinePageKMPDepend new];
    SSMinePageKMPDepend *drawer=nativeMine.minePageKMPDepend;
    [drawer attachControllerHandle:[NSMutableDictionary dictionary]];
    BOOL drawerItemsIndependent=drawer.controllerHandle.count==0 && HGMineDrawerEntries().count==12;
    for(NSDictionary *entry in HGMineDrawerEntries()) {
        HGAppearanceSet(entry[@"key"],@YES,nil);
        [drawer attachControllerHandle:[NSMutableDictionary dictionary]];
        drawerItemsIndependent &= drawer.controllerHandle.count==[entry[@"types"] count];
        for(NSNumber *type in entry[@"types"])
            drawerItemsIndependent &= [drawer.controllerHandle[type] isEqual:@NO];
        HGAppearanceSet(entry[@"key"],@NO,nil);
    }
    Check(drawerItemsIndependent,@"each of the twelve profile drawer switches independently hides only its own native rows on mount");
    HGAppearanceSet(@"mine.drawer.scan",@YES,nil);
    [drawer setSidebarItemVisibleForCellType:129 visible:YES];
    [drawer setSidebarItemVisibleForCellType:999 visible:YES];
    Check([drawer.controllerHandle[@129] isEqual:@NO] && [drawer.controllerHandle[@999] isEqual:@YES],
          @"host refresh cannot re-show a hidden scanner or remove an unrelated action");
    [drawer setSidebarItemVisibleForCellType:129 visible:NO];
    HGAppearanceSet(@"mine.drawer.scan",@NO,nil);
    Check([drawer.controllerHandle[@129] isEqual:@NO],@"restoring the scanner preserves the host's own hidden state");
    [drawer setSidebarItemVisibleForCellType:129 visible:YES];
    Check([drawer.controllerHandle[@129] isEqual:@YES],@"host can show the scanner again after its switch is cleared");
    drawer.badgeVisibility=[NSMutableDictionary dictionary];
    [drawer updateSidebarItemRedDotForCellType:135 show:YES];
    [drawer updateSidebarItemRedDotForCellType:105 show:YES];
    [drawer updateSidebarItemRedDotForCellType:129 show:YES];
    HGAppearanceSet(@"chrome.hideMessageRedDot",@YES,nil);
    Check([drawer.badgeVisibility[@135] isEqual:@NO] && [drawer.badgeVisibility[@105] isEqual:@NO] && [drawer.badgeVisibility[@129] isEqual:@YES],
        @"the drawer suppresses comment and game dots while preserving other rows");
    [drawer updateSidebarItemRedDotForCellType:135 show:NO];
    HGAppearanceSet(@"chrome.hideMessageRedDot",@NO,nil);
    Check([drawer.badgeVisibility[@135] isEqual:@NO] && [drawer.badgeVisibility[@105] isEqual:@YES],
        @"each drawer row restores its latest native unread visibility");
    [drawer attachControllerHandle:nil];
    nativeMine.sidebarSnapshot=[HGAMineSidebarSnapshotFixture new];
    nativeMine.sidebarSnapshot.isVisible=1;nativeMine.sidebarSnapshot.showRedDot=1;
    HGAppearanceSet(@"chrome.hideMessageRedDot",@YES,nil);
    HGAMineSidebarSnapshotFixture *noBadge=[nativeMine minePageKMPSidebarEntrySnapshot:nativeMine.minePageKMPDepend];
    Check(noBadge.isVisible && !noBadge.showRedDot && nativeMine.sidebarSnapshot.showRedDot,
        @"the visible profile menu suppresses its own aggregate dot without modifying the original snapshot");
    HGAppearanceSet(@"chrome.hideMessageRedDot",@NO,nil);
    BOOL originalMaster=HGAppearanceEnabled();
    HGAppearanceApply(@{@"enabled":@NO,@"mine.hide.shortcut.more":@YES},nil);
    HGAppearanceProcessController(nativeMine);
    HGAMineSidebarSnapshotFixture *filtered=[nativeMine minePageKMPSidebarEntrySnapshot:nativeMine.minePageKMPDepend];
    HGAppearanceProcessController(nativeMine);
    Check(!filtered.isVisible && nativeMine.sidebarSnapshot.isVisible &&
        !Find(titleBar,@"honggo.appearance.mine.menu") && ![functions.getFunctionSnapshot containsObject:items[4]],
        @"hiding More filters the separate Compose entry and preserves the original sidebar state and visible title buttons");
    [menu removeFromSuperview];
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    UIButton *titleMenu=(id)Find(titleBar,@"honggo.appearance.mine.menu");
    [titleMenu sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
    UIView *menuBadge=Find(titleMenu,@"honggo.appearance.mine.menu.badge");
    CGRect glyphInMenu=[titleMenu.imageView convertRect:titleMenu.imageView.bounds toView:titleMenu];
    Check(titleMenu && !CGRectIntersectsRect(moon.frame,[titleMenu.superview convertRect:titleMenu.frame toView:renderer]) &&
        CGRectGetWidth(glyphInMenu)<=24 && !CGRectIntersectsRect(glyphInMenu,menuBadge.frame) &&
        [titleMenu.accessibilityValue isEqual:@"有新消息"] && nativeMine.sidebarOpens==1,
        @"the title menu uses a balanced glyph clear of its badge and remains actionable after Compose removes the shared menu glyph");
    nativeMine.sidebarSnapshot.showRedDot=0;
    [nativeMine minePageKMPSidebarEntrySnapshot:nativeMine.minePageKMPDepend];
    HGAppearanceProcessController(nativeMine);
    Check(!titleMenu.accessibilityValue && Find(titleMenu,@"honggo.appearance.mine.menu.badge").hidden,
        @"changes in the native sidebar snapshot update the replacement menu badge");
    HGAppearanceApply(@{@"enabled":@YES,@"player.mineGlass":@YES},nil);
    HGAppearanceProcessController(nativeMine);
    Check(titleMenu.configuration && titleMenu.configuration.image && titleMenu.userInteractionEnabled,
        @"the actionable replacement Mine menu uses a configured UIKit glass button");
    HGAppearanceApply(@{@"enabled":@NO,@"player.mineGlass":@NO},nil);
    HGAppearanceProcessController(nativeMine);
    Check(!titleMenu.configuration && [titleMenu imageForState:UIControlStateNormal],
        @"turning off Mine glass restores the plain menu glyph");
    HGAppearanceApply(@{@"mine.hide.shortcut.more":@NO,@"mine.hide.shortcut.row":@YES},nil);
    Check(!functions.getFunctionSnapshot.count && ![nativeMine minePageKMPSidebarEntrySnapshot:nativeMine.minePageKMPDepend].isVisible &&
        [functions.functionItems isEqual:items],@"hiding the whole row filters every card and the separate More entry without modifying route data");
    HGAppearanceApply(@{@"mine.hide.shortcut.row":@NO,@"enabled":@(originalMaster)},nil);
    HGAppearanceProcessController(nativeMine);
    Check([nativeMine minePageKMPSidebarEntrySnapshot:nativeMine.minePageKMPDepend]==nativeMine.sidebarSnapshot &&
        [functions.getFunctionSnapshot isEqual:items] && !Find(titleBar,@"honggo.appearance.mine.menu"),
        @"restoring the row returns both original snapshots and releases the temporary menu");
    HGAppearanceSet(@"player.mineGlass",@YES,nil);
    [nativeMine willMoveToParentViewController:nil];[nativeMine.view removeFromSuperview];[nativeMine removeFromParentViewController];

    // Tight 32pt Compose title glyph spacing (7.4.7.32) + shared flexTouchHost recognizer isolation:
    SSMine737KMPViewController *tightMine=[SSMine737KMPViewController new];
    [host addChildViewController:tightMine];
    tightMine.view.frame=CGRectMake(0,0,440,150);[root addSubview:tightMine.view];
    [tightMine didMoveToParentViewController:host];
    tightMine.minePageKMPHandle=[HGAMineTitleHandleFixture new];
    UIView *tightTitle=PageChromeControl(tightMine.view,CGRectMake(0,0,440,106));
    tightMine.minePageKMPHandle.titleBarView=tightTitle;
    UIView *tightRenderer=[[rendererClass alloc] initWithFrame:tightTitle.bounds];[tightTitle addSubview:tightRenderer];
    UIView *tightMoon=[[glyphClass alloc] initWithFrame:CGRectMake(368,72,24,24)];[tightRenderer addSubview:tightMoon];
    UIView *tightMenu=[[glyphClass alloc] initWithFrame:CGRectMake(400,72,24,24)];[tightRenderer addSubview:tightMenu];
    HGAppearanceProcessController(tightMine);
    NSMutableArray<UIView *> *tightBackings=[NSMutableArray array];
    NSMutableArray<UIView *> *tightMaterials=[NSMutableArray array];
    for(UIView *b in tightTitle.subviews) {
        UIView *g=Find(b,material);
        if(g && !b.userInteractionEnabled) {
            Layout(g);
            [tightBackings addObject:b];
            [tightMaterials addObject:g];
        }
    }
    BOOL tightNonOverlapping=(tightBackings.count==2 && !CGRectIntersectsRect(tightBackings[0].frame,tightBackings[1].frame));
    BOOL isolatedMineGlass=YES;
    NSUInteger hostGRCount=tightTitle.gestureRecognizers.count;
    if(tightMaterials.count==2) {
        for(UIView *m in tightMaterials) {
            BOOL interactive=[[m valueForKey:@"interactiveGlass"] boolValue];
            BOOL localFB=[[m valueForKey:@"localTouchFeedback"] boolValue];
            id hostRef=[m valueForKey:@"flexTouchHost"];
            if(interactive || !localFB || hostRef!=nil)isolatedMineGlass=NO;
        }
    } else isolatedMineGlass=NO;
    Check(tightNonOverlapping && isolatedMineGlass && hostGRCount==0,
        [NSString stringWithFormat:@"tight 32pt Mine title glyphs use non-overlapping isolated Liquid Glass with local touch feedback and zero shared host recognizers (backings=%lu hostGR=%lu)",
         (unsigned long)tightBackings.count,(unsigned long)hostGRCount]);
    [tightMine willMoveToParentViewController:nil];[tightMine.view removeFromSuperview];[tightMine removeFromParentViewController];

    // iPad 40pt Compose Mine title glyphs ([1078,24] & [1118,24]) must shrink glass circles
    // below 32pt (leaving >=10pt edge gap) so interactive expansion never overlaps adjacent buttons.
    SSMine737KMPViewController *padMine=[SSMine737KMPViewController new];
    [host addChildViewController:padMine];
    padMine.view.frame=CGRectMake(0,0,1180,150);[root addSubview:padMine.view];
    [padMine didMoveToParentViewController:host];
    padMine.minePageKMPHandle=[HGAMineTitleHandleFixture new];
    UIView *padTitle=PageChromeControl(padMine.view,CGRectMake(0,0,1180,64));
    padMine.minePageKMPHandle.titleBarView=padTitle;
    UIView *padRenderer=[[rendererClass alloc] initWithFrame:padTitle.bounds];[padTitle addSubview:padRenderer];
    UIView *padMoon=[[glyphClass alloc] initWithFrame:CGRectMake(1084,30,24,24)];[padRenderer addSubview:padMoon];
    UIView *padMenu=[[glyphClass alloc] initWithFrame:CGRectMake(1124,30,24,24)];[padRenderer addSubview:padMenu];
    HGAppearanceProcessController(padMine);
    NSMutableArray<UIView *> *padBackings=[NSMutableArray array];
    for(UIView *b in padTitle.subviews)
        if([b.accessibilityIdentifier isEqual:@"honggo.appearance.mine.title"])[padBackings addObject:b];
    CGFloat padGap=0;
    if(padBackings.count==2) {
        CGRect f0=padBackings[0].frame,f1=padBackings[1].frame;
        CGRect left=f0.origin.x<f1.origin.x ? f0 : f1;
        CGRect right=f0.origin.x<f1.origin.x ? f1 : f0;
        padGap=CGRectGetMinX(right)-CGRectGetMaxX(left);
    }
    Check(padBackings.count==2 && CGRectGetWidth(padBackings[0].frame)<=30.5 && padGap>=9.5,
        [NSString stringWithFormat:@"40pt Mine title glyphs shrink glass circles to keep >=10pt clearance (w=%.1f gap=%.1f)",
         padBackings.count ? CGRectGetWidth(padBackings[0].frame) : 0.0, padGap]);
    [padMine willMoveToParentViewController:nil];[padMine.view removeFromSuperview];[padMine removeFromParentViewController];

    HGAppearanceApply(@{@"mine.show.theme":@NO,@"mine.hide.shortcut.more":@YES},nil);
    SSMine737KMPViewController *skinHidden=[SSMine737KMPViewController new];
    skinHidden.nativeSkinAvailable=YES;
    BOOL createsSkin=[skinHidden shouldShowSkinSwitch];
    skinHidden.minePageKMPDepend=[SSMinePageKMPDepend new];
    skinHidden.sidebarSnapshot=[HGAMineSidebarSnapshotFixture new];
    skinHidden.sidebarSnapshot.isVisible=1;
    [host addChildViewController:skinHidden];
    skinHidden.view.frame=CGRectMake(0,0,440,150);[root addSubview:skinHidden.view];
    [skinHidden didMoveToParentViewController:host];
    skinHidden.minePageKMPHandle=[HGAMineTitleHandleFixture new];
    UIView *singleTitle=PageChromeControl(skinHidden.view,CGRectMake(0,0,440,106));
    skinHidden.minePageKMPHandle.titleBarView=singleTitle;
    UIView *singleRenderer=[[rendererClass alloc] initWithFrame:singleTitle.bounds];[singleTitle addSubview:singleRenderer];
    UIView *nativeMenu=[[glyphClass alloc] initWithFrame:CGRectMake(400,72,24,24)];[singleRenderer addSubview:nativeMenu];
    HGAppearanceProcessController(skinHidden);
    [skinHidden minePageKMPSidebarEntrySnapshot:skinHidden.minePageKMPDepend];
    HGAppearanceProcessController(skinHidden);
    BOOL waitsForMenuRemoval=!Find(singleTitle,@"honggo.appearance.mine.menu");
    [nativeMenu removeFromSuperview];
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    UIButton *singleMenu=(id)Find(singleTitle,@"honggo.appearance.mine.menu");
    [singleMenu sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
    Check(!createsSkin && waitsForMenuRemoval && singleMenu && CGRectGetMidX(singleMenu.frame)==412 && skinHidden.sidebarOpens==1,
        @"a profile launched without its moon keeps the independent menu in the native right slot after hiding More");
    HGAppearanceSet(@"mine.show.theme",@YES,nil);
    SSMine737KMPViewController *skinRestored=[SSMine737KMPViewController new];
    skinRestored.nativeSkinAvailable=YES;
    SSMine737KMPViewController *skinUnavailable=[SSMine737KMPViewController new];
    Check([skinRestored shouldShowSkinSwitch] && ![skinUnavailable shouldShowSkinSwitch] && singleMenu.superview==singleTitle,
        @"the next profile launch restores the theme control only when supported by the host");
    HGAppearanceSet(@"mine.hide.shortcut.more",@NO,nil);
    [skinHidden willMoveToParentViewController:nil];[skinHidden.view removeFromSuperview];[skinHidden removeFromParentViewController];

    SSMyUser637TabsView *mine=[[SSMyUser637TabsView alloc] initWithFrame:CGRectMake(0,230,290,80)];
    [root addSubview:mine];mine.searchBtn=[[UIButton alloc] initWithFrame:CGRectMake(255,7,25,25)];
    mine.searchBtn.clipsToBounds=YES;
    [mine addSubview:mine.searchBtn];
    UIView *toolbar=PageChromeControl(mine,CGRectMake(0,40,285,38));
    UIScrollView *categoryWrapper=[[UIScrollView alloc] initWithFrame:CGRectMake(0,0,190,34)];
    [toolbar addSubview:categoryWrapper];
    FQRJXCategoryTitleView *categories=[[FQRJXCategoryTitleView alloc] initWithFrame:categoryWrapper.bounds];
    [categoryWrapper addSubview:categories];
    SSVideoFilterPanelEntranceView *filter=[[SSVideoFilterPanelEntranceView alloc] initWithFrame:CGRectMake(192,0,42,34)];
    [toolbar addSubview:filter];
    filter.backgroundView=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"rectangle.fill"]];
    filter.backgroundView.frame=filter.bounds;[filter addSubview:filter.backgroundView];
    FQReaderSaaSBaseButton *edit=[[FQReaderSaaSBaseButton alloc] initWithFrame:CGRectMake(239,0,46,34)];
    [edit setTitle:@"编辑" forState:UIControlStateNormal];[toolbar addSubview:edit];
    FQRJXCategoryTitleCell *all=PageChromeTitle(categories,@"全部",0);
    FQRJXCategoryTitleCell *watched=PageChromeTitle(categories,@"已看完",54);
    FQRJXCategoryTitleCell *unwatched=PageChromeTitle(categories,@"未看完",110);
    Layout(filter);Layout(mine);
    UIView *mineSearchGlass=Find(mine.searchBtn,material);
    BOOL history=mineSearchGlass && !mine.searchBtn.clipsToBounds && CGAffineTransformIsIdentity(mine.searchBtn.transform) &&
        mineSearchGlass.frame.size.height==34 && mineSearchGlass.frame.size.width==34 &&
        Find(filter,material) && filter.backgroundView.hidden && Find(edit,material) &&
        Find(all,material) && Find(watched,material) && Find(unwatched,material);
    for (UIView *target in @[mine.searchBtn, filter, edit, all, watched, unwatched]) {
        UIView *surface=Find(target,material);
        history &= HGTestPageGlassSurface(surface,target);
    }
    HGAppearanceSet(@"player.mineGlass",@NO,nil);
    Check(history && mine.searchBtn.clipsToBounds && !Find(mine,material) && !filter.backgroundView.hidden,
        @"Mine chrome follows native history controls and replaces and restores the filter background image");
    HGAppearanceSet(@"player.mineGlass",@YES,nil);[mine removeFromSuperview];

    // 7.4.5.33 wide-screen Mine -> History capture: left cells carry host pill
    // bgLayers inside a clipped inner collection (28pt) and outer scroll strip (32pt),
    // while right Filter | Edit buttons are narrow 30x32 text controls separated by a 0.5pt divider.
    SSMyUser637TabsView *wideMine=[[SSMyUser637TabsView alloc] initWithFrame:CGRectMake(0,240,440,120)];
    [root addSubview:wideMine];
    FQRJXCategoryTitleView *wideTopTabs=[[FQRJXCategoryTitleView alloc] initWithFrame:CGRectMake(16,16,375,30)];
    [wideMine addSubview:wideTopTabs];
    wideMine.searchBtn=[[UIButton alloc] initWithFrame:CGRectMake(399,18.5,25,25)];
    wideMine.searchBtn.clipsToBounds=YES;
    [wideMine addSubview:wideMine.searchBtn];
    UIView *wideBar=PageChromeControl(wideMine,CGRectMake(0,50,440,42));
    UIScrollView *wideScroll=[[UIScrollView alloc] initWithFrame:CGRectMake(0,6,331.5,32)];
    wideScroll.clipsToBounds=YES;[wideBar addSubview:wideScroll];
    UIView *wideLeftFade=[[UIView alloc] initWithFrame:CGRectMake(0,6,16,32)];
    [wideLeftFade.layer addSublayer:[CAGradientLayer layer]];
    [wideBar addSubview:wideLeftFade];
    UIView *wideRightFade=[[UIView alloc] initWithFrame:CGRectMake(315.5,6,16,32)];
    [wideRightFade.layer addSublayer:[CAGradientLayer layer]];
    [wideBar addSubview:wideRightFade];
    SSHGBookStoreCategoryTitleView *wideCats=[[SSHGBookStoreCategoryTitleView alloc] initWithFrame:CGRectMake(0,1,331.5,30)];
    wideCats.clipsToBounds=YES;[wideScroll addSubview:wideCats];
    UICollectionView *wideCollection=[[UICollectionView alloc] initWithFrame:CGRectMake(0,1,331.5,28)
        collectionViewLayout:[UICollectionViewFlowLayout new]];
    wideCollection.clipsToBounds=YES;wideCats.collectionView=wideCollection;[wideCats addSubview:wideCollection];
    SSVideoFilterPanelEntranceView *wideFilter=[[SSVideoFilterPanelEntranceView alloc] initWithFrame:CGRectMake(339.5,6,30,32)];
    wideFilter.backgroundView=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"rectangle.fill"]];
    wideFilter.backgroundView.frame=wideFilter.bounds;[wideFilter addSubview:wideFilter.backgroundView];
    [wideBar addSubview:wideFilter];
    UIView *wideDivider=[[UIView alloc] initWithFrame:CGRectMake(381.5,12,0.5,20)];
    wideDivider.backgroundColor=[UIColor colorWithWhite:0 alpha:0.10];
    [wideBar addSubview:wideDivider];
    FQReaderSaaSBaseButton *wideEdit=[[FQReaderSaaSBaseButton alloc] initWithFrame:CGRectMake(394,6,30,32)];
    [wideEdit setTitle:@"编辑" forState:UIControlStateNormal];[wideBar addSubview:wideEdit];
    FQRJXCategoryTitleCell *wideAll=[[FQRJXCategoryTitleCell alloc] initWithFrame:CGRectMake(16,0,56,28)];
    wideAll.clipsToBounds=YES;wideAll.contentView.clipsToBounds=YES;
    wideAll.bgLayer=[CALayer layer];wideAll.bgLayer.frame=wideAll.bounds;wideAll.bgLayer.cornerRadius=14;
    wideAll.bgLayer.backgroundColor=[UIColor colorWithWhite:0 alpha:0.06].CGColor;
    [wideAll.contentView.layer insertSublayer:wideAll.bgLayer atIndex:0];
    wideAll.titleLabel=[[UILabel alloc] initWithFrame:wideAll.contentView.bounds];
    [wideAll.contentView addSubview:wideAll.titleLabel];[wideCollection addSubview:wideAll];
    [wideAll reloadData:@"全部"];
    FQRJXCategoryTitleCell *wideWatched=[[FQRJXCategoryTitleCell alloc] initWithFrame:CGRectMake(78,0,70,28)];
    wideWatched.clipsToBounds=YES;wideWatched.contentView.clipsToBounds=YES;
    wideWatched.bgLayer=[CALayer layer];wideWatched.bgLayer.frame=wideWatched.bounds;wideWatched.bgLayer.cornerRadius=14;
    wideWatched.bgLayer.borderWidth=1;
    [wideWatched.contentView.layer insertSublayer:wideWatched.bgLayer atIndex:0];
    wideWatched.titleLabel=[[UILabel alloc] initWithFrame:wideWatched.contentView.bounds];
    [wideWatched.contentView addSubview:wideWatched.titleLabel];[wideCollection addSubview:wideWatched];
    [wideWatched reloadData:@"已看完"];
    for(NSUInteger pass=0;pass<12;pass++) {
        wideFilter.frame=CGRectMake(339.5,6,30,32);
        wideEdit.frame=CGRectMake(394,6,30,32);
        Layout(wideBar);Layout(wideFilter);Layout(wideCats);Layout(wideMine);
    }
    UIView *wideSearchPill=Find(wideMine.searchBtn,material);
    UIView *allPill=Find(wideAll,material),*watchedPill=Find(wideWatched,material);
    UIView *filterPill=Find(wideFilter,material),*editPill=Find(wideEdit,material);
    CGRect filterInBar=[filterPill convertRect:filterPill.bounds toView:wideBar];
    CGRect editInBar=[editPill convertRect:editPill.bounds toView:wideBar];
    BOOL genuine3DGlass=YES;
    if(@available(iOS 26.0,*)) {
        if(HGTestOpenGlass(allPill)) {
            for(UIView *pill in @[wideSearchPill,allPill,watchedPill,filterPill,editPill]) {
                UIGlassEffect *ge=[((UIVisualEffectView *)pill).effect isKindOfClass:UIGlassEffect.class] ?
                    (UIGlassEffect *)((UIVisualEffectView *)pill).effect : nil;
                genuine3DGlass &= ge!=nil && !ge.tintColor &&
                    ![pill valueForKey:@"contourRimLayer"] &&
                    ![pill valueForKey:@"glassDomeLayer"] &&
                    ![pill valueForKey:@"glassSpecularLayer"] &&
                    ![pill valueForKey:@"glassMeniscusLayer"];
            }
        }
    }
    Check(wideAll.bgLayer.hidden && wideWatched.bgLayer.hidden && genuine3DGlass &&
        CGRectEqualToRect(wideTopTabs.frame,CGRectMake(16,9.5,375,30)) &&
        CGRectEqualToRect(wideMine.searchBtn.frame,CGRectMake(399,12,25,25)) &&
        CGAffineTransformIsIdentity(wideTopTabs.transform) &&
        CGAffineTransformIsIdentity(wideMine.searchBtn.transform) &&
        fabs(CGRectGetWidth(wideSearchPill.frame)-34)<0.01 && fabs(CGRectGetHeight(wideSearchPill.frame)-34)<0.01 &&
        !wideScroll.clipsToBounds && wideLeftFade.hidden && wideRightFade.hidden &&
        !wideCats.clipsToBounds && !wideCollection.clipsToBounds &&
        !wideAll.clipsToBounds && !wideAll.contentView.clipsToBounds &&
        fabs(CGRectGetWidth(allPill.frame)-52)<0.01 && fabs(CGRectGetHeight(allPill.frame)-30)<0.01 &&
        fabs(CGRectGetWidth(watchedPill.frame)-66)<0.01 && fabs(CGRectGetHeight(watchedPill.frame)-30)<0.01 &&
        wideDivider.hidden && fabs(CGRectGetWidth(filterInBar)-44)<0.01 && fabs(CGRectGetHeight(filterInBar)-30)<0.01 &&
        fabs(CGRectGetWidth(editInBar)-44)<0.01 && fabs(CGRectGetHeight(editInBar)-30)<0.01 &&
        HGTestPageGlassSurface(wideSearchPill,wideMine.searchBtn) &&
        HGTestPageGlassSurface(allPill,wideAll) && HGTestPageGlassSurface(watchedPill,wideWatched) &&
        HGTestPageGlassSurface(filterPill,wideFilter) && HGTestPageGlassSurface(editPill,wideEdit) &&
        CGAffineTransformIsIdentity(wideFilter.transform) && CGAffineTransformIsIdentity(wideEdit.transform) &&
        CGRectEqualToRect(wideFilter.frame,CGRectMake(339.5,6,30,32)) &&
        CGRectEqualToRect(wideEdit.frame,CGRectMake(394,6,30,32)) &&
        CGRectGetMinX(editInBar)>=CGRectGetMaxX(filterInBar)+10.0,
        @"wide Mine lifts non-glass header text tabs upward, harmonizes search to 34pt circle and History capsules to 30pt native iOS 26 Liquid Glass");
    HGAppearanceSet(@"player.mineGlass",@NO,nil);
    Check(!wideAll.bgLayer.hidden && !wideWatched.bgLayer.hidden && !wideDivider.hidden &&
        CGRectEqualToRect(wideTopTabs.frame,CGRectMake(16,16,375,30)) &&
        CGRectEqualToRect(wideMine.searchBtn.frame,CGRectMake(399,18.5,25,25)) &&
        wideScroll.clipsToBounds && !wideLeftFade.hidden && !wideRightFade.hidden &&
        wideCats.clipsToBounds && wideCollection.clipsToBounds && wideAll.clipsToBounds && wideAll.contentView.clipsToBounds &&
        CGAffineTransformIsIdentity(wideFilter.transform) && CGAffineTransformIsIdentity(wideEdit.transform) &&
        CGRectEqualToRect(wideFilter.frame,CGRectMake(339.5,6,30,32)) &&
        CGRectEqualToRect(wideEdit.frame,CGRectMake(394,6,30,32)) && !Find(wideMine,material),
        @"disabling Mine glass restores header tab/search frames, edge fades, strip clipping, cell bgLayers, divider and native Filter/Edit frames");
    HGAEnsureNightThemeCenterRegistered();
    UIColor *darkHistoryGray=[UIColor colorWithWhite:0.16 alpha:1];
    UIColor *darkEditBlack=[UIColor colorWithWhite:0.10 alpha:1];
    wideAll.titleLabel.textColor=UIColor.systemOrangeColor;
    wideWatched.titleLabel.textColor=darkHistoryGray;
    [wideEdit setTitleColor:darkEditBlack forState:UIControlStateNormal];
    UIUserInterfaceStyle prevHostStyle=host.overrideUserInterfaceStyle;
    NSUInteger prevTabIndex=host.selectedIndex;
    host.overrideUserInterfaceStyle=UIUserInterfaceStyleLight;
    host.selectedIndex=1;
    HGANightThemeEnabledForTests=YES;
    HGAppearanceSet(@"player.mineGlass",@YES,nil);
    Layout(wideBar);Layout(wideFilter);Layout(wideCats);Layout(wideMine);
    Layout(wideAll);Layout(wideWatched);Layout(wideEdit);
    UIView *nightAllPill=Find(wideAll,material),*nightFilterPill=Find(wideFilter,material),*nightEditPill=Find(wideEdit,material);
    BOOL nightRimsCleared=![nightAllPill valueForKey:@"contourRimLayer"] &&
        ![nightAllPill valueForKey:@"glassDomeLayer"] &&
        ![nightAllPill valueForKey:@"glassSpecularLayer"] &&
        ![nightAllPill valueForKey:@"glassMeniscusLayer"] &&
        ![nightFilterPill valueForKey:@"contourRimLayer"] &&
        ![nightEditPill valueForKey:@"contourRimLayer"];
    CGFloat watchedNightWhite=0,editNightWhite=0;
    [wideWatched.titleLabel.textColor getWhite:&watchedNightWhite alpha:NULL];
    [[wideEdit titleColorForState:UIControlStateNormal] getWhite:&editNightWhite alpha:NULL];
    NSString *prevDockMaterial=HGAppearanceString(@"dock.material");
    HGAppearanceApply(@{@"dock.enabled":@YES,@"dock.style":@"glass",@"dock.material":@"blur"},nil);
    HGAppearanceLayoutDock(bar,host);Layout(bar);
    UIView *nightDockCapsule=Find(bar,@"honggo.appearance.dock.capsule");
    UIButton *nightTheaterBtn=(id)Find(bar,@"honggo.appearance.tab.theater");
    CGFloat dockBtnWhite=0;
    [[nightTheaterBtn titleColorForState:UIControlStateNormal] getWhite:&dockBtnWhite alpha:NULL];
    Check([wideAll.titleLabel.textColor isEqual:UIColor.systemOrangeColor] &&
        nightRimsCleared && watchedNightWhite>0.75 && editNightWhite>0.90 &&
        nightDockCapsule.overrideUserInterfaceStyle==UIUserInterfaceStyleDark && dockBtnWhite>0.95,
        @"Night Mode turns Mine history pills and blur Dock captions crisp white while preserving orange selected accents");
    HGANightThemeEnabledForTests=NO;
    HGAppearanceSet(@"player.mineGlass",@NO,nil);
    Check([wideWatched.titleLabel.textColor isEqual:darkHistoryGray] &&
        [[wideEdit titleColorForState:UIControlStateNormal] isEqual:darkEditBlack],
        @"exiting Night Mode or disabling Mine glass restores original history pill text colors");
    host.selectedIndex=prevTabIndex;
    host.overrideUserInterfaceStyle=prevHostStyle;
    HGAppearanceSet(@"dock.material",prevDockMaterial,nil);
    HGAppearanceLayoutDock(bar,host);
    HGAppearanceSet(@"player.mineGlass",@YES,nil);[wideMine removeFromSuperview];

    // 7.4.9.32 device Mine -> History toolbar regression: offscreen SSVideoFilterPanelEntranceView
    // (frame x=-54.5) + live SSMineHistoryActionControlsView (84x40 with 28x40 sortButton,
    // 1x12 divider, and 36x40 "管理" managementButton).
    {
        BOOL savedControls=HGIsEnabled(HGGlassControls);
        HGSetEnabled(HGGlassControls,YES);
        HGInstallControls();
        SSMyUser637TabsView *modernMine=[[SSMyUser637TabsView alloc] initWithFrame:CGRectMake(0,110,440,120)];
        [root addSubview:modernMine];
        UIView *modernBar=[[UIView alloc] initWithFrame:CGRectMake(0,60,440,44)];
        [modernMine addSubview:modernBar];
        UIScrollView *modernScroll=[[UIScrollView alloc] initWithFrame:CGRectMake(0,6,336,32)];
        modernScroll.clipsToBounds=YES;
        [modernBar addSubview:modernScroll];
        SSHGBookStoreCategoryTitleView *modernCats=[[SSHGBookStoreCategoryTitleView alloc] initWithFrame:CGRectMake(0,1,336,30)];
        modernCats.clipsToBounds=YES;
        modernCats.collectionView=[[UICollectionView alloc] initWithFrame:CGRectMake(0,1,336,28) collectionViewLayout:[UICollectionViewFlowLayout new]];
        modernCats.collectionView.clipsToBounds=YES;
        [modernCats addSubview:modernCats.collectionView];
        [modernScroll addSubview:modernCats];
        FQRJXCategoryTitleCell *modernAll=[[FQRJXCategoryTitleCell alloc] initWithFrame:CGRectMake(16,0,56,28)];
        modernAll.clipsToBounds=YES;modernAll.contentView.clipsToBounds=YES;
        modernAll.titleLabel=[[UILabel alloc] initWithFrame:modernAll.bounds];modernAll.titleLabel.text=@"全部";
        [modernAll.contentView addSubview:modernAll.titleLabel];
        [modernCats.collectionView addSubview:modernAll];
        SSVideoFilterPanelEntranceView *offFilter=[[SSVideoFilterPanelEntranceView alloc] initWithFrame:CGRectMake(-54.5,6,30,32)];
        offFilter.hidden=YES;
        [modernBar addSubview:offFilter];
        Class actionsCls=HGAPageFixtureViewClass("SSMineHistoryActionControlsView");
        UIView *actionsBox=[[actionsCls alloc] initWithFrame:CGRectMake(340,2,84,40)];
        actionsBox.clipsToBounds=YES;
        [modernBar addSubview:actionsBox];
        UIButton *mSort=[UIButton buttonWithType:UIButtonTypeCustom];
        mSort.frame=CGRectMake(0,0,28,40);mSort.clipsToBounds=YES;
        [mSort setImage:[UIImage systemImageNamed:@"arrow.up.arrow.down"] forState:UIControlStateNormal];
        [mSort layoutIfNeeded];
        mSort.imageView.frame=CGRectMake(2,8,24,24);
        UIView *mDiv=[[UIView alloc] initWithFrame:CGRectMake(39,14,1,12)];
        mDiv.backgroundColor=[UIColor colorWithWhite:0 alpha:0.08];
        UIButton *mManage=[UIButton buttonWithType:UIButtonTypeCustom];
        mManage.frame=CGRectMake(48,0,36,40);mManage.clipsToBounds=YES;
        [mManage setTitle:@"管理" forState:UIControlStateNormal];
        [mManage setTitleColor:UIColor.blackColor forState:UIControlStateNormal];
        [mManage layoutIfNeeded];
        mManage.titleLabel.frame=CGRectMake(4,10,28,20);
        [actionsBox addSubview:mSort];[actionsBox addSubview:mDiv];[actionsBox addSubview:mManage];
        Layout(modernBar);Layout(offFilter);Layout(modernCats);Layout(modernAll);
        HGStyleControl(mSort);HGStyleControl(mManage);
        UIView *modernAllPill=Find(modernAll,material);
        UIView *sortPlatter=mSort.subviews.firstObject;
        UIView *managePlatter=mManage.subviews.firstObject;
        BOOL controlsOK=!HGNativeGlassConfigured() ||
            ([sortPlatter.accessibilityIdentifier isEqual:@"honggo.control.glass"] &&
             [managePlatter.accessibilityIdentifier isEqual:@"honggo.control.glass"] &&
             fabs(CGRectGetWidth(sortPlatter.frame)-30.0)<0.01 &&
             fabs(CGRectGetHeight(sortPlatter.frame)-30.0)<0.01 &&
             CGRectGetWidth(managePlatter.frame)>=50.0 &&
             fabs(CGRectGetHeight(managePlatter.frame)-30.0)<0.01 &&
             mDiv.hidden && !mSort.clipsToBounds && !mManage.clipsToBounds && !actionsBox.clipsToBounds);
        Check(modernAllPill!=nil && !Find(offFilter,material) && !modernScroll.clipsToBounds &&
            !modernCats.clipsToBounds && !modernCats.collectionView.clipsToBounds &&
            fabs(CGRectGetWidth(modernAllPill.frame)-52.0)<0.01 &&
            fabs(CGRectGetHeight(modernAllPill.frame)-30.0)<0.01 &&
            controlsOK,
            @"7.4.9.32 History toolbar recognizes SSMineHistoryActionControlsView, skips offscreen filter entrance, and reshapes 28x40 sort + 36x40 manage into 30x30 circle + 50x30 horizontal capsule");
        HGSetEnabled(HGGlassControls,NO);
        if(HGNativeGlassConfigured()) {
            Check(!mDiv.hidden && mSort.clipsToBounds && mManage.clipsToBounds && actionsBox.clipsToBounds,
                @"disabling control glass restores SSMineHistoryActionControlsView divider and clipping");
        }
        HGSetEnabled(HGGlassControls,savedControls);
        [modernMine removeFromSuperview];
    }

    // 7.4.7 Mine -> History scrolling bottom white-mask regression: when outer
    // header collapses (tabs at y=106, inner 689pt UICollectionView at win_y=198..887
    // inside 956pt SSMine737KMPRootView), cells in win_y=887..956 behind the Dock
    // must stay mounted and unhidden during up/down scrolling without resizing grid.
    SSMine737KMPViewController *scrollMineVC=[SSMine737KMPViewController new];
    SSMine737KMPRootView *scrollMineRoot=[[SSMine737KMPRootView alloc] initWithFrame:CGRectMake(0,0,440,956)];
    scrollMineVC.view=scrollMineRoot;
    [host addChildViewController:scrollMineVC];
    [root insertSubview:scrollMineRoot belowSubview:bar];
    [scrollMineVC didMoveToParentViewController:host];
    SSMyUser637NestedContainerScrollView *mineOuterScroll=[[SSMyUser637NestedContainerScrollView alloc]
        initWithFrame:CGRectMake(0,0,440,872)];
    mineOuterScroll.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    mineOuterScroll.contentSize=CGSizeMake(440,2400);
    mineOuterScroll.clipsToBounds=YES;
    scrollMineVC.scrollView=mineOuterScroll;
    [scrollMineRoot addSubview:mineOuterScroll];
    SSMyUser637TabsView *pinnedTabs=[[SSMyUser637TabsView alloc] initWithFrame:CGRectMake(0,106,440,781)];
    pinnedTabs.clipsToBounds=YES;
    scrollMineVC.bottomView=pinnedTabs;
    [mineOuterScroll addSubview:pinnedTabs];
    UIView *historySubVCView=[[UIView alloc] initWithFrame:CGRectMake(0,92,440,689)];
    [pinnedTabs addSubview:historySubVCView];
    UICollectionViewFlowLayout *historyGridLayout=[UICollectionViewFlowLayout new];
    historyGridLayout.scrollDirection=UICollectionViewScrollDirectionVertical;
    historyGridLayout.itemSize=CGSizeMake(130,234);
    historyGridLayout.minimumLineSpacing=14;
    historyGridLayout.minimumInteritemSpacing=9;
    historyGridLayout.sectionInset=UIEdgeInsetsMake(11,16,0,16);
    UICollectionView *historyGrid=[[UICollectionView alloc] initWithFrame:historySubVCView.bounds
        collectionViewLayout:historyGridLayout];
    historyGrid.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    historyGrid.contentInset=UIEdgeInsetsMake(0,0,80,0);
    historyGrid.clipsToBounds=YES;
    [historyGrid registerClass:UICollectionViewCell.class forCellWithReuseIdentifier:@"mineCard"];
    HGAMineGridDataSourceFixture *gridDS=[HGAMineGridDataSourceFixture new];
    gridDS.count=18;
    historyGrid.dataSource=gridDS;
    [historySubVCView addSubview:historyGrid];
    pinnedTabs.currentVCScrollView=historyGrid;
    [historyGrid reloadData];
    if(UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPhone) {
        scrollMineVC.updatingMinePageKMPLayout=YES;
        pinnedTabs.listReads=0;
        [mineOuterScroll layoutSubviews];
        Check(pinnedTabs.listReads==0 && historyGrid.clipsToBounds,
            @"Mine nested host layout neither traverses currentVCScrollView nor changes the pending list");
        scrollMineVC.updatingMinePageKMPLayout=NO;
    }
    [mineOuterScroll layoutSubviews];
    [historyGrid setContentOffset:CGPointMake(0,38) animated:NO];
    [historyGrid layoutIfNeeded];
    // Row 3 (items 9..11) starts at y = 11 + 3*(234+14) = 755 (> 38+689 = 727, win_y = 198+755-38 = 915 < 956)
    UICollectionViewCell *dockBehindCell=[historyGrid cellForItemAtIndexPath:[NSIndexPath indexPathForItem:9 inSection:0]];
    Check(pinnedTabs.listReads>0 && CGRectEqualToRect(historyGrid.frame,CGRectMake(0,0,440,689)) &&
        !historyGrid.clipsToBounds && dockBehindCell!=nil && !dockBehindCell.hidden,
        @"Mine History UICollectionView mounts and keeps bottom Dock-region cells visible during scrolling without mutating list frame");
    [scrollMineRoot removeFromSuperview];
    [scrollMineVC willMoveToParentViewController:nil];
    [scrollMineVC removeFromParentViewController];

    // 7.4.5.33 Mine profile hierarchy, including the runtime name of the text drawing view.
    SSMine737KMPViewController *profileMine=[SSMine737KMPViewController new];
    [host addChildViewController:profileMine];
    profileMine.view.frame=CGRectMake(0,0,440,260);[root addSubview:profileMine.view];
    [profileMine didMoveToParentViewController:host];
    HGAMineProfileHandleFixture *profileHandle=[HGAMineProfileHandleFixture new];
    UIView *profileHeader=PageChromeControl(profileMine.view,CGRectMake(0,0,440,240));
    profileHandle.contentView=profileHeader;
    profileMine.minePageKMPHandle=(id)profileHandle;
    UIView *profileRenderer=[[rendererClass alloc] initWithFrame:profileHeader.bounds];
    [profileHeader addSubview:profileRenderer];
    UIView *editProfile=[[glyphClass alloc] initWithFrame:CGRectMake(352,193,72,28)];
    editProfile.clipsToBounds=YES;
    Class graphicsClass=HGAPageFixtureViewClass("DanceUI._UIGraphicsView");
    Class drawingClass=HGAPageFixtureViewClass("_TtCOCV7DanceUI11DisplayList11ViewUpdater8Platform13CGDrawingView");
    UIView *editFill=[[graphicsClass alloc] initWithFrame:editProfile.bounds];
    UIView *editText=[[drawingClass alloc] initWithFrame:CGRectMake(12,6,48,16)];
    [editProfile addSubview:editText];
    [editProfile addSubview:editFill];
    [profileRenderer addSubview:editProfile];
    HGAppearanceProcessController(profileMine);
    UIView *editBacking=Find(profileHeader,@"honggo.appearance.mine.editProfile");
    UIView *editGlass=editBacking ? Find(editBacking,material) : nil;
    Check(editBacking && editBacking.superview==profileHeader &&
        [profileHeader.subviews indexOfObjectIdenticalTo:editBacking]==0 &&
        HGTestPageGlassSurface(editGlass,nil) && editFill.hidden && !editText.hidden && editProfile.clipsToBounds &&
        CGRectEqualToRect(editBacking.frame,CGRectMake(351,192,74,30)) &&
        CGRectEqualToRect(editGlass.frame,editBacking.bounds) &&
        [profileHeader hitTest:editProfile.center withEvent:nil]!=editGlass,
        @"the device's Compose Edit label keeps its original hit owner and clipping above an unclipped 74x30 native iOS 26 Liquid Glass capsule in profileHeader");
    HGAppearanceSet(@"player.mineGlass",@NO,nil);
    HGAppearanceProcessController(profileMine);
    Check(!editFill.hidden && editProfile.clipsToBounds && !Find(profileHeader,@"honggo.appearance.mine.editProfile") && !editGlass.superview,
        @"disabling Mine glass restores the native Compose Edit button fill and removes the profileHeader backing");
    // Captured 7.4.9.32 profile row. There is no title or shortcut model.
    Class nodeClass=HGAPageFixtureViewClass("DanceUI._RenderNodeLayerView");
    profileHeader.frame=CGRectMake(0,0,440,310);profileRenderer.frame=profileHeader.bounds;
    profileMine.minePageKMPContentHeight=310;
    UIView *strip=[[nodeClass alloc] initWithFrame:CGRectMake(0,240,440,54)];
    UIView *viewport=[[glyphClass alloc] initWithFrame:strip.bounds];
    UIView *promoRow=[[nodeClass alloc] initWithFrame:viewport.bounds];
    UIView *card=[[nodeClass alloc] initWithFrame:CGRectMake(16,0,140,54)];
    [card addSubview:[[nodeClass alloc] initWithFrame:card.bounds]];
    [promoRow addSubview:card];[viewport addSubview:promoRow];[strip addSubview:viewport];[profileRenderer addSubview:strip];
    HGSetEnabled(HGMarketing,YES);
    HGAppearanceProcessController(profileMine);
    BOOL onlyPicture=card.hidden && !editProfile.hidden && !editFill.hidden && profileMine.minePageKMPContentHeight==240;
    UIView *ordinaryItem=[[nodeClass alloc] initWithFrame:CGRectMake(164,0,72,54)];
    [promoRow addSubview:ordinaryItem];
    HGAppearanceProcessController(profileMine);
    BOOL mixed=card.hidden && !ordinaryItem.hidden && profileMine.minePageKMPContentHeight==310;
    HGSetEnabled(HGMarketing,NO);HGSetEnabled(HGFeed,NO);HGSetEnabled(HGEcommerce,NO);
    HGAppearanceProcessController(profileMine);
    Check(onlyPicture && mixed && !card.hidden && profileMine.minePageKMPContentHeight==310,
        @"Mine Compose picture promotion collapses only an exclusive row, independently of glass, and restores on disable");
    HGSetEnabled(HGMarketing,savedMkt);HGSetEnabled(HGFeed,savedFeed);HGSetEnabled(HGEcommerce,savedEcom);
    HGAppearanceSet(@"player.mineGlass",@YES,nil);
    [profileMine willMoveToParentViewController:nil];[profileMine.view removeFromSuperview];[profileMine removeFromParentViewController];

    SSMineWorksKMPSubViewController *worksPage=[SSMineWorksKMPSubViewController new];
    worksPage.overrideUserInterfaceStyle=UIUserInterfaceStyleLight;
    [host addChildViewController:worksPage];
    worksPage.view.frame=CGRectMake(0,0,440,731);[root addSubview:worksPage.view];
    [worksPage didMoveToParentViewController:host];
    UIView *worksRenderer=[[rendererClass alloc] initWithFrame:worksPage.view.bounds];
    [worksPage.view addSubview:worksRenderer];
    UIView *worksBackground=[[graphicsClass alloc] initWithFrame:worksRenderer.bounds];
    worksBackground.backgroundColor=UIColor.whiteColor;
    [worksRenderer addSubview:worksBackground];
    NSMutableArray<UIView *> *workFills=[NSMutableArray array],*workItems=[NSMutableArray array];
    NSArray *names=@[@"全部",@"剧作",@"合集",@"写剧评",@"去发表",@"创建合集"];
    BOOL worksOK=YES;
    UIView *lastAction=nil;
    for(NSUInteger i=0;i<names.count;i++) {
        CGRect frame=i<3 ? CGRectMake(16+i*58,4.33,52,29) :
            i==3 ? CGRectMake(187,280,66,33) : i==4 ? CGRectMake(159,246,122,36) : CGRectMake(180,371,80,40);
        UIView *item=[[glyphClass alloc] initWithFrame:frame];
        item.clipsToBounds=YES;
        UIView *fill=[[graphicsClass alloc] initWithFrame:item.bounds];
        UIView *glyph=[[drawingClass alloc] initWithFrame:CGRectInset(item.bounds,10,6)];
        if(i==4) {
            glyph.frame=CGRectMake(50,8,42,20);
            UIView *play=[[graphicsClass alloc] initWithFrame:CGRectMake(30,10,16,16)];
            play.userInteractionEnabled=NO;
            play.backgroundColor=glyph.backgroundColor=UIColor.whiteColor;
            [item addSubview:play];
            // A redraw replaces one filter with a title-only variant and
            // moves another control above the previously installed backings.
            [workFills[0] removeFromSuperview];
            [worksRenderer bringSubviewToFront:workItems[1]];
        }
        if(i==5)[workItems[0] addSubview:workFills[0]];
        glyph.userInteractionEnabled=NO;fill.userInteractionEnabled=NO;
        [item addSubview:glyph];[item addSubview:fill];
        [worksRenderer addSubview:item];[workFills addObject:fill];[workItems addObject:item];
        if(i<3)continue;
        [lastAction removeFromSuperview];lastAction=item;
        [worksPage handleFirstFrameRendered];
        HGAppearanceProcessController(worksPage);
        worksOK &= Count(worksPage.view,@"honggo.appearance.mine.works")==4 && fill.hidden &&
            !glyph.hidden && !Find(item,material) && [worksRenderer hitTest:item.center withEvent:nil]==item;
        NSUInteger matched=0;
        NSArray<UIView *> *order=worksRenderer.subviews;
        for(UIView *back in order) {
            if(![back.accessibilityIdentifier isEqual:@"honggo.appearance.mine.works"])continue;
            UIView *surface=Find(back,material);
            NSUInteger index=[order indexOfObjectIdenticalTo:back];
            worksOK &= index>[order indexOfObjectIdenticalTo:worksBackground] &&
                HGTestPageGlassSurface(surface,nil) && !back.userInteractionEnabled && !back.layer.filters.count;
            for(UIView *target in workItems)if(target.window && index+1==[order indexOfObjectIdenticalTo:target] &&
                fabs(back.center.x-target.center.x)<0.01 && fabs(back.center.y-target.center.y)<0.01 &&
                CGSizeEqualToSize(back.bounds.size,target.bounds.size))matched++;
        }
        worksOK &= matched==4;
        for(NSUInteger chip=0;chip<3;chip++) {
            UIView *target=workItems[chip];
            worksOK &= workFills[chip].hidden==(workFills[chip].superview!=nil) &&
                !target.layer.filters.count && !Find(target,material) &&
                [worksRenderer hitTest:target.center withEvent:nil]==target;
        }
        if(i==4) {
            BOOL lightInk=item.layer.filters.count==1 && !worksRenderer.layer.filters.count;
            HGANightThemeEnabledForTests=YES;HGAppearanceProcessController(worksPage);
            BOOL nightInk=!item.layer.filters.count && fill.hidden;
            HGANightThemeEnabledForTests=NO;HGAppearanceProcessController(worksPage);
            Check(lightInk && nightInk && item.layer.filters.count==1 && !glyph.hidden,
                @"Works publish changes only the white icon and title in Day mode, retaining white in Night mode");
        }
        if(i==5)worksOK &= !workItems[4].layer.filters.count;
    }
    HGAppearanceSet(@"player.mineGlass",@NO,nil);HGAppearanceProcessController(worksPage);
    for(UIView *fill in workFills)worksOK &= !fill.hidden;
    Check(worksOK && !Find(worksPage.view,@"honggo.appearance.mine.works"),
        @"Works glass sits above opaque Compose content and below native targets across missing fills, redraws and restoration");
    [worksPage willMoveToParentViewController:nil];[worksPage.view removeFromSuperview];[worksPage removeFromParentViewController];
    HGAppearanceSet(@"player.mineGlass",@YES,nil);

    // 7.4.9.32 Mine sub-category pills (收藏 / 点赞 / 预约) inside FQRJXCategoryListContainerView:
    // Every sub-tab category pill becomes native Liquid Glass while top Mine tabs stay native.
    SSMyUser637TabsView *subTabsMine=[[SSMyUser637TabsView alloc] initWithFrame:CGRectMake(0,110,440,560)];
    [root addSubview:subTabsMine];
    FQRJXCategoryTitleView *subTopTabs=[[FQRJXCategoryTitleView alloc] initWithFrame:CGRectMake(16,12,375,30)];
    [subTabsMine addSubview:subTopTabs];
    FQRJXCategoryTitleCell *topTabCell=PageChromeTitle(subTopTabs,@"收藏",0);
    FQRJXCategoryListContainerView *subPager=[[FQRJXCategoryListContainerView alloc] initWithFrame:CGRectMake(0,50,440,510)];
    [subTabsMine addSubview:subPager];
    // 收藏 tab: horizontal UIScrollView wrapper with overflowing pills
    UIView *favPage=[[UIView alloc] initWithFrame:subPager.bounds];
    favPage.clipsToBounds=YES;
    [subPager addSubview:favPage];
    UIScrollView *favScroll=[[UIScrollView alloc] initWithFrame:CGRectMake(0,6,386,32)];
    favScroll.clipsToBounds=YES;
    favScroll.contentSize=CGSizeMake(560,32);
    [favPage addSubview:favScroll];
    FQRJXCategoryTitleView *favCategories=[[FQRJXCategoryTitleView alloc] initWithFrame:favScroll.bounds];
    favCategories.clipsToBounds=YES;
    [favScroll addSubview:favCategories];
    FQRJXCategoryTitleCell *favDrama=[[FQRJXCategoryTitleCell alloc] initWithFrame:CGRectMake(0,0,52,32)];
    favDrama.titleLabel=[[UILabel alloc] initWithFrame:favDrama.contentView.bounds];
    favDrama.titleLabel.text=@"短剧";
    favDrama.contentView.backgroundColor=[UIColor colorWithWhite:0.92 alpha:1];
    [favDrama.contentView addSubview:favDrama.titleLabel];
    [favCategories addSubview:favDrama];
    FQRJXCategoryTitleCell *favComic=PageChromeTitle(favCategories,@"漫剧",60);
    // 点赞 tab: direct FQRJXCategoryTitleView child of full-height UIView (no compact UIScrollView wrapper)
    UIView *likePage=[[UIView alloc] initWithFrame:subPager.bounds];
    likePage.clipsToBounds=YES;
    [subPager addSubview:likePage];
    FQRJXCategoryTitleView *likeCategories=[[FQRJXCategoryTitleView alloc] initWithFrame:CGRectMake(0,5,440,32)];
    likeCategories.clipsToBounds=YES;
    [likePage addSubview:likeCategories];
    FQRJXCategoryTitleCell *likeLive=PageChromeTitle(likeCategories,@"真人剧",0);
    Layout(subTabsMine);Layout(favCategories);Layout(favDrama);Layout(favComic);Layout(likeCategories);Layout(likeLive);Layout(topTabCell);
    BOOL subTabGlassOK=!Find(topTabCell,material) &&
        HGTestPageGlassSurface(Find(favDrama,material),favDrama) &&
        HGTestPageGlassSurface(Find(favComic,material),favComic) &&
        HGTestPageGlassSurface(Find(likeLive,material),likeLive) &&
        CGColorGetAlpha(favDrama.contentView.backgroundColor.CGColor)<0.01 &&
        !favScroll.clipsToBounds && favScroll.layer.mask!=nil &&
        likePage.clipsToBounds && !likeCategories.clipsToBounds;
    HGAppearanceSet(@"player.mineGlass",@NO,nil);
    Layout(favCategories);Layout(favDrama);Layout(likeCategories);Layout(likeLive);
    BOOL subTabRestored=!Find(favDrama,material) && !Find(likeLive,material) &&
        favScroll.clipsToBounds && favScroll.layer.mask==nil &&
        likeCategories.clipsToBounds && CGColorGetAlpha(favDrama.contentView.backgroundColor.CGColor)>0.9;
    Check(subTabGlassOK && subTabRestored,
        @"Mine Favorites/Likes/Reservations sub-category pills receive native Liquid Glass with clean scroll masking while top tabs stay native and restore cleanly");
    HGAppearanceSet(@"player.mineGlass",@YES,nil);
    [subTabsMine removeFromSuperview];

    // 7.4.5.33 Theater pull-down header backdrop & 7.4.9.32 dark-mode unification + sticky tag bar occlusion:
    FQTheaterViewController *pullTheater=[HGAObservedTheaterFixture new];
    [host addChildViewController:pullTheater];
    pullTheater.view.frame=CGRectMake(0,0,440,956);[root addSubview:pullTheater.view];
    [pullTheater didMoveToParentViewController:host];
    UIView *theaterContainer=[[UIView alloc] initWithFrame:pullTheater.view.bounds];
    [pullTheater.view addSubview:theaterContainer];
    FQTheaterHeaderBgView *theaterBg=[[FQTheaterHeaderBgView alloc] initWithFrame:CGRectMake(0,0,440,100)];
    theaterBg.backgroundColor=UIColor.whiteColor;
    [theaterContainer addSubview:theaterBg];
    FQRJXCategoryListContainerView *theaterPager=[[FQRJXCategoryListContainerView alloc] initWithFrame:theaterContainer.bounds];
    UIView *theaterTabPage=[[UIView alloc] initWithFrame:theaterPager.bounds];
    FQFeedListView *overscrolledFeed=[[FQFeedListView alloc] initWithFrame:CGRectMake(0,70,440,886)];
    [theaterTabPage addSubview:overscrolledFeed];
    UIScrollView *tagBarHost=[[UIScrollView alloc] initWithFrame:CGRectMake(0,100,440,46)];
    tagBarHost.backgroundColor=UIColor.clearColor;
    SSTagListViewEx *theaterTagList=[[SSTagListViewEx alloc] initWithFrame:tagBarHost.bounds];
    [tagBarHost addSubview:theaterTagList];
    [theaterTabPage addSubview:tagBarHost];
    [theaterPager addSubview:theaterTabPage];
    [theaterContainer addSubview:theaterPager];
    UIView *theaterHeaderRow=[[UIView alloc] initWithFrame:CGRectMake(0,62,440,38)];
    theaterHeaderRow.clipsToBounds=YES;
    [theaterContainer addSubview:theaterHeaderRow];
    pullTheater.searchBgView=PageChromeControl(theaterHeaderRow,CGRectMake(12,0,368,38));
    pullTheater.searchView=PageChromeControl(theaterHeaderRow,CGRectMake(12,0,300,38));
    HGAppearanceProcessController(pullTheater);
    UIView *headerBackdrop=Find(theaterContainer,@"honggo.appearance.finder.headerBackdrop");
    NSUInteger pagerZ=[theaterContainer.subviews indexOfObjectIdenticalTo:theaterPager];
    NSUInteger backdropZ=[theaterContainer.subviews indexOfObjectIdenticalTo:headerBackdrop];
    NSUInteger rowZ=[theaterContainer.subviews indexOfObjectIdenticalTo:theaterHeaderRow];
    Check(headerBackdrop && !headerBackdrop.userInteractionEnabled &&
        CGRectEqualToRect(headerBackdrop.frame,CGRectMake(0,0,440,100)) &&
        CGColorGetAlpha(headerBackdrop.backgroundColor.CGColor)>=0.99 &&
        backdropZ>pagerZ && backdropZ<rowZ &&
        [tagBarHost.backgroundColor isEqual:headerBackdrop.backgroundColor],
        @"Theater pull-down places an opaque adaptive header backdrop above the overscrolled feed and matches the sticky tag bar fill to prevent card bleed-through");
    // Dark mode unification: header backdrop and sticky tag bar both match pure #000000 feed background (no #121214 seam).
    BOOL savedTheaterNight=HGANightThemeEnabledForTests;
    HGANightThemeEnabledForTests=YES;
    pullTheater.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    pullTheater.view.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    if(@available(iOS 17.0,*))[pullTheater.view updateTraitsIfNeeded];
    theaterBg.backgroundColor=nil;
    overscrolledFeed.backgroundColor=UIColor.blackColor;
    HGAppearanceProcessController(pullTheater);
    CGFloat dr=1,dg=1,db=1,da=0;
    BOOL gotDarkRGB=[headerBackdrop.backgroundColor getRed:&dr green:&dg blue:&db alpha:&da];
    if(!gotDarkRGB){CGFloat w=1;[headerBackdrop.backgroundColor getWhite:&w alpha:&da];dr=dg=db=w;}
    Check(da>=0.99 && dr<0.01 && dg<0.01 && db<0.01 &&
        [tagBarHost.backgroundColor isEqual:headerBackdrop.backgroundColor],
        @"Theater dark mode unifies header backdrop and sticky tag bar to pure #000000 matching the feed with zero color seam");
    HGANightThemeEnabledForTests=savedTheaterNight;
    HGAppearanceSet(@"player.finderGlass",@NO,nil);
    HGAppearanceProcessController(pullTheater);
    Check(!Find(theaterContainer,@"honggo.appearance.finder.headerBackdrop") &&
        [tagBarHost.backgroundColor isEqual:UIColor.clearColor],
        @"disabling Theater glass removes the pull-down header backdrop and restores the sticky tag bar background cleanly");
    HGAppearanceSet(@"player.finderGlass",@YES,nil);
    [pullTheater willMoveToParentViewController:nil];[pullTheater.view removeFromSuperview];[pullTheater removeFromParentViewController];

    // 7.4.5.33 Mine offscreen Compose quiescence & detached category pager guard:
    // Works even when Appearance master switch is OFF, never touches non-Mine Compose views.
    BOOL savedEnabledForQuiesce=HGAppearanceEnabled();
    HGAppearanceSet(@"enabled",@NO,nil);
    SSMine737KMPViewController *quiesceMine=[SSMine737KMPViewController new];
    [host addChildViewController:quiesceMine];
    quiesceMine.view.frame=CGRectMake(0,0,440,320);
    [root addSubview:quiesceMine.view];
    [quiesceMine didMoveToParentViewController:host];
    UIView<HGATestComposeRenderer> *mineCompose=(id)[[rendererClass alloc] initWithFrame:CGRectMake(0,0,440,240)];
    UIView<HGATestComposeRenderer> *otherCompose=(id)[[rendererClass alloc] initWithFrame:CGRectMake(0,0,440,80)];
    [quiesceMine.view addSubview:mineCompose];
    [root addSubview:otherCompose];
    [quiesceMine viewWillAppear:NO];
    [quiesceMine viewDidAppear:NO];
    HGAppearanceProcessController(quiesceMine);
    Check(!mineCompose.disableRendering && mineCompose.isApplicationActive &&
        !otherCompose.disableRendering && otherCompose.isApplicationActive,
        @"visible Mine Compose renderer and unrelated Compose views start active");
    [quiesceMine.view removeFromSuperview];
    [quiesceMine viewDidDisappear:NO];
    Check(mineCompose.disableRendering && !mineCompose.isApplicationActive &&
        !otherCompose.disableRendering && otherCompose.isApplicationActive,
        @"leaving Mine quiesces only Mine's Compose renderers even when Appearance is disabled");
    [mineCompose setIsApplicationActive:YES];
    Check(!mineCompose.isApplicationActive && mineCompose.disableRendering,
        @"foreground notifications cannot re-wake an offscreen Mine Compose scheduler");
    NSUInteger redrawsBeforeReturn=mineCompose.redrawCount;
    [quiesceMine viewWillAppear:NO];
    [root addSubview:quiesceMine.view];
    [quiesceMine viewDidAppear:NO];
    Check(!mineCompose.disableRendering && mineCompose.isApplicationActive &&
        mineCompose.redrawCount>redrawsBeforeReturn,
        @"returning to Mine immediately restores active rendering and schedules frame-0 redraw");
    [otherCompose removeFromSuperview];
    [quiesceMine willMoveToParentViewController:nil];
    [quiesceMine.view removeFromSuperview];
    [quiesceMine removeFromParentViewController];
    HGAppearanceSet(@"enabled",@(savedEnabledForQuiesce),nil);

    FQRJXCategoryListContainerView *detachedPager=[[FQRJXCategoryListContainerView alloc] initWithFrame:CGRectMake(0,0,440,300)];
    UIScrollView *detachedScroll=[[UIScrollView alloc] initWithFrame:detachedPager.bounds];
    detachedPager.contentScrollView=detachedScroll;
    [detachedPager addSubview:detachedScroll];
    [detachedPager listDidAppear:1];
    [detachedPager scrollViewDidEndDecelerating:detachedScroll];
    [detachedPager scrollViewDidEndDragging:detachedScroll willDecelerate:NO];
    Check(detachedPager.nativeEnds==3 && detachedPager.currentIndex==1,
        @"detached Mine history category pagers preserve native callbacks while skipping foreground channel settlement");

    // iPad 7.4.7 official landscape launch transposed window ([0,0,820,1180] in [0,0,1180,820] scene)
    // and portrait rotation split-black-block regression ([-360,0,1180,820] in [0,0,820,1180] scene)
    // plus FQVCollectionView stale width sync and cold-start splash y=20->32 top-bar jump guard:
    HGAPadSceneWindowFixture *padWin=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    padWin.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSRootViewController *padRoot=[SSRootViewController new];
    padWin.rootViewController=padRoot;
    padWin.hidden=NO;
    [padRoot loadViewIfNeeded];
    padWin.frame=CGRectMake(0,0,820,1180);
    BOOL clampedLandscapeLaunch=CGRectEqualToRect(padWin.frame,CGRectMake(0,0,1180,820)) &&
        CGRectEqualToRect(padWin.bounds,CGRectMake(0,0,1180,820));
    FQVShortVideoListViewController *padList=[FQVShortVideoListViewController new];
    [padRoot addChildViewController:padList];
    padList.view.frame=CGRectMake(0,0,1180,820);
    [padRoot.view addSubview:padList.view];
    [padList didMoveToParentViewController:padRoot];
    FQVShortVideoListVCPlayerComponent *startup=[FQVShortVideoListVCPlayerComponent new];
    startup.viewController=padList;startup.videoSize=CGSizeMake(820,1120);
    startup.startupFrame=CGRectMake(0,0,820,1120);
    Check(CGRectEqualToRect([startup videoPlayerViewFrameWithModel:nil],CGRectMake(0,0,1180,760)),
        @"a horizontal cold launch prepares a full-width first frame before the video cell has a window");
    startup.startupFrame=CGRectMake(0,329.375,820,461.25);
    Check(CGRectEqualToRect([startup videoPlayerViewFrameWithModel:nil],CGRectMake(0,48.125,1180,663.75)),
        @"the first cached 16:9 portrait-page letterbox retains its aspect in the launching landscape scene");
    startup.startupFrame=CGRectMake(0,74,820,461.25);
    Check(CGRectEqualToRect([startup videoPlayerViewFrameWithModel:nil],CGRectMake(0,48.125,1180,663.75)) &&
        CGRectEqualToRect([startup videoPlayerViewFrameWithModel:nil sourcePlayer:nil inheritedOriginY:@74],CGRectMake(0,48.125,1180,663.75)),
        @"top-avoidance 16:9 horizontal video inheriting stale 820pt portrait width centers cleanly across both frame entry points");
    // iPad portrait horizontal-video avoidance pinning 16:9 video to y=0 (overlapping status bar/pills)
    // must fall back to defaultFrame while allowing normal shifts >= 88pt; returning to landscape with
    // a stale 820x820 listRoot must expand back to 1180x820.
    CGRect savedPadWin=padWin.frame;
    padWin.mockSceneBounds=CGRectMake(0,0,820,1180);
    padWin.frame=CGRectMake(0,0,820,1180);padRoot.view.frame=padWin.bounds;padList.view.frame=padWin.bounds;
    CGRect portraitDefault=CGRectMake(0,329.375,820,461.25);
    startup.avoidanceResult=CGRectMake(0,0,820,461.25);
    CGRect blockedPin=[startup horizontalVideoAvoidanceFrameFromDefaultFrame:portraitDefault model:nil];
    startup.avoidanceResult=CGRectMake(0,220,820,461.25);
    CGRect allowedShift=[startup horizontalVideoAvoidanceFrameFromDefaultFrame:portraitDefault model:nil];
    padWin.mockSceneBounds=savedPadWin;
    padWin.frame=savedPadWin;padRoot.view.frame=padWin.bounds;
    padList.view.frame=CGRectMake(0,0,820,820);
    [padList viewDidLayoutSubviews];
    Check(CGRectEqualToRect(blockedPin,portraitDefault) &&
        CGRectEqualToRect(allowedShift,CGRectMake(0,220,820,461.25)) &&
        CGRectEqualToRect(padList.view.frame,CGRectMake(0,0,1180,820)),
        @"portrait avoidance rejects y=0 status-bar overlap while preserving gentle shifts, and stale 820x820 listRoot expands to 1180x820 on landscape return");
    UICollectionViewFlowLayout *padFlow=[UICollectionViewFlowLayout new];
    padFlow.itemSize=CGSizeMake(820,1120);
    FQVCollectionView *padCollection=[[FQVCollectionView alloc] initWithFrame:CGRectMake(0,0,1180,1120)
        collectionViewLayout:padFlow];
    padCollection.contentSize=CGSizeMake(1180,3360);
    padCollection.contentOffset=CGPointMake(0,1120);
    [padList.view addSubview:padCollection];
    FQVShortVideoCell *padCell=[[FQVShortVideoCell alloc] initWithFrame:CGRectMake(0,1120,1180,1120)];
    [padCollection addSubview:padCell];
    FQVShortVideoPlayerCellView *padCellView=[[FQVShortVideoPlayerCellView alloc] initWithFrame:CGRectMake(0,0,1180,1120)];
    [padCell.contentView addSubview:padCellView];
    FQVShortVideoVPlayerOutterMultiSeriesControlView *padControl=[[FQVShortVideoVPlayerOutterMultiSeriesControlView alloc]
        initWithFrame:CGRectMake(0,0,820,1120)];
    UIView *padPlayerWrap=[[UIView alloc] initWithFrame:CGRectMake(0,0,1180,1120)];
    FQVPlayer *padPlayer=[[FQVPlayer alloc] initWithFrame:CGRectMake(0,0,820,1120)];
    [padPlayerWrap addSubview:padPlayer];
    [padCellView addSubview:padPlayerWrap];
    [padCellView addSubview:padControl];
    [padList viewDidLayoutSubviews];
    BOOL reconciledLandscapeCells=CGRectEqualToRect(padCollection.frame,CGRectMake(0,0,1180,760)) &&
        CGSizeEqualToSize(padFlow.itemSize,CGSizeMake(1180,760)) &&
        fabs(padCollection.contentOffset.y-760.0)<0.5 &&
        CGRectEqualToRect(padCell.frame,CGRectMake(0,760,1180,760)) &&
        CGRectEqualToRect(padCellView.frame,CGRectMake(0,0,1180,760)) &&
        CGRectEqualToRect(padPlayerWrap.frame,CGRectMake(0,0,1180,760)) &&
        CGRectEqualToRect(padControl.frame,CGRectMake(0,0,1180,760)) &&
        CGRectEqualToRect(padPlayer.frame,CGRectMake(0,0,1180,760));
    CGRect stalePicture=CGRectMake(0,0,820,760), wholePage=CGRectMake(0,0,1180,760);
    CGRect bootRect=CGRectMake(0,0,820,1120);
    UIImageView *cellPoster=[[UIImageView alloc] initWithFrame:bootRect];
    [padCellView addSubview:cellPoster];padCellView.coverImageView=cellPoster;
    [padCellView refreshCoverImageView];
    Check(CGRectEqualToRect(cellPoster.frame,wholePage),@"the visible cell poster fills the landscape page before the engine provides a frame");
    [cellPoster removeFromSuperview];padCellView.coverImageView=nil;
    UIView *bootPosterHolder=[[UIView alloc] initWithFrame:bootRect];
    UIImageView *bootPoster=[[UIImageView alloc] initWithFrame:bootPosterHolder.bounds];
    [bootPosterHolder addSubview:bootPoster]; padPlayer.coverImageView=bootPoster;[padPlayer addSubview:bootPosterHolder];
    TTPlayerView *bootRenderer=[[TTPlayerView alloc] initWithFrame:bootRect];
    TTMetalView *bootMetal=[[TTMetalView alloc] initWithFrame:CGRectMake(0,-334.083333,820,1428.166666)];
    [bootRenderer addSubview:bootMetal];[padPlayer addSubview:bootRenderer];
    [padPlayer videoEngineReadyToDisPlay:nil];[padPlayer layoutSubviews];
    Check(CGRectEqualToRect(bootRenderer.frame,wholePage) && CGRectEqualToRect(bootPosterHolder.frame,wholePage) &&
        CGRectEqualToRect(bootPoster.frame,bootPosterHolder.bounds) && fabs(bootMetal.frame.size.width-1180)<0.01 &&
        fabs(CGRectGetMidY(bootMetal.frame)-380)<0.01 && fabs(bootMetal.frame.size.height/1180-1428.166666/820)<0.0001,
        @"the first attached renderer, already-allocated Metal image and poster use the landscape page without a rotation");
    bootRenderer.frame=bootRect;
    bootMetal.frame=CGRectMake(0,-334.083333,820,1428.166666);
    Check(CGRectEqualToRect(bootRenderer.frame,wholePage) && fabs(bootMetal.frame.size.width-1180)<0.01,
        @"a late engine write cannot reintroduce the left-aligned portrait width");
    [bootRenderer removeFromSuperview];[bootPosterHolder removeFromSuperview];padPlayer.coverImageView=nil;
    padCellView.nativeMediaRect=stalePicture;
    padPlayer.playerViewFrame=stalePicture;padPlayer.containerViewFrame=stalePicture;
    [padCellView refreshUIWithPlayViewFrame:stalePicture];
    Check(CGRectEqualToRect(padCellView.getPlayerViewFrame,wholePage) &&
        CGRectEqualToRect(padPlayer.playerViewFrame,wholePage) && CGRectEqualToRect(padPlayer.containerViewFrame,wholePage) &&
        CGRectEqualToRect(padCellView.refreshedMediaRect,wholePage),
        @"on a settled 7.4.7 landscape page the cover, renderer and refresh all use the full 1180pt canvas");
    CGRect centeredColumn=CGRectMake(376.25,0,427.5,760);
    padPlayer.playerViewFrame=centeredColumn;
    Check(CGRectEqualToRect(padPlayer.playerViewFrame,centeredColumn),
        @"a native height-fitted vertical video already centered on the iPad keeps its aspect and position");
    padPlayer.playerViewFrame=CGRectMake(0,(760-461.25)/2,820,461.25);
    CGRect wide=padPlayer.playerViewFrame;
    Check(fabs(wide.size.width-1180)<0.01 && fabs(wide.size.height-663.75)<0.01 &&
        fabs(CGRectGetMidY(wide)-380)<0.01,@"a stale width-fit landscape video stays 16:9 on the new viewport");
    padWin.mockSceneBounds=CGRectMake(0,0,820,1180);
    padWin.frame=CGRectMake(-360,0,1180,820);
    padPlayer.playerViewFrame=stalePicture;
    Check(CGRectEqualToRect(padPlayer.playerViewFrame,stalePicture),@"the portrait renderer reads its native geometry again");
    padList.view.frame=CGRectMake(0,0,820,1180);
    [padList viewDidLayoutSubviews];
    BOOL clampedPortraitRotation=CGRectEqualToRect(padWin.frame,CGRectMake(0,0,820,1180)) &&
        CGRectEqualToRect(padWin.bounds,CGRectMake(0,0,820,1180)) &&
        fabs(CGRectGetWidth(padCollection.frame)-820.0)<0.5 &&
        fabs(CGRectGetHeight(padCollection.frame)-1120.0)<0.5;
    [padList willMoveToParentViewController:nil];
    [padList.view removeFromSuperview];
    [padList removeFromParentViewController];
    HGATestPadPageRotation(padWin,padRoot,85,NO,NO);
    HGATestPadPageRotation(padWin,padRoot,0,NO,NO);
    HGATestPadPageRotation(padWin,padRoot,85,YES,NO);
    HGATestPadPageRotation(padWin,padRoot,0,YES,YES);
    padWin.hidden=YES;
    padWin.rootViewController=nil;
    padWin.windowScene=nil;
    Check(clampedLandscapeLaunch && reconciledLandscapeCells && clampedPortraitRotation,
        @"iPad 7.4.7 landscape launch reconciles transposed 820x1120 collection/cell/HUD/player geometry to 1180x760 and restores on portrait rotation");

    // iPad pushed Single-Series detail (landscape 1180x820 -> portrait 820x1180 where flexible-width
    // autoresizing already resized FQVCollectionView to 820x820 while flow.itemSize became 820x1180):
    // must stretch FQVCollectionView + cell to full 820x1180 without 360pt bottom black gap or layout spin.
    HGAPadSceneWindowFixture *detailWin=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    detailWin.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSRootViewController *detailRoot=[SSRootViewController new];
    detailWin.rootViewController=detailRoot;
    detailWin.hidden=NO;
    [detailRoot loadViewIfNeeded];
    detailWin.frame=CGRectMake(0,0,1180,820);
    FQVShortVideoListViewController *detailList=[FQVShortVideoListViewController new];
    [detailRoot addChildViewController:detailList];
    detailList.view.frame=CGRectMake(0,0,1180,820);
    [detailRoot.view addSubview:detailList.view];
    [detailList didMoveToParentViewController:detailRoot];
    FQVTouchIgoringView *detailTouchOverlay=[[FQVTouchIgoringView alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    [detailList.view addSubview:detailTouchOverlay];
    HGAPadInvalidateCountingFlowLayout *detailFlow=[HGAPadInvalidateCountingFlowLayout new];
    detailFlow.itemSize=CGSizeMake(1180,820);
    FQVCollectionView *detailCol=[[FQVCollectionView alloc] initWithFrame:CGRectMake(0,0,1180,820)
        collectionViewLayout:detailFlow];
    detailCol.contentSize=CGSizeMake(1180,2460);
    detailCol.contentOffset=CGPointMake(0,820);
    [detailList.view addSubview:detailCol];
    FQVShortVideoCell *detailCell=[[FQVShortVideoCell alloc] initWithFrame:CGRectMake(0,820,1180,820)];
    [detailCol addSubview:detailCell];
    FQVShortVideoPlayerCellView *detailCellView=[[FQVShortVideoPlayerCellView alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    [detailCell.contentView addSubview:detailCellView];
    FQVPlayer *detailPlayer=[[FQVPlayer alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    [detailCellView addSubview:detailPlayer];
    // Simulate rotating iPad from landscape (1180x820) to portrait (820x1180) where flexible-width
    // autoresizing already shrank col.frame.width & overlay.width to 820, leaving height stuck at 820.
    detailWin.mockSceneBounds=CGRectMake(0,0,820,1180);
    detailWin.frame=CGRectMake(0,0,820,1180);
    detailList.view.frame=CGRectMake(0,0,820,1180);
    detailTouchOverlay.frame=CGRectMake(0,0,820,820);
    detailCol.frame=CGRectMake(0,0,820,820);
    detailFlow.itemSize=CGSizeMake(820,1180);
    detailCell.frame=CGRectMake(0,1180,820,1180);
    detailFlow.invalidationCount=0;
    Layout(detailCol);
    NSUInteger invalidationsAfterFirstReconcile=detailFlow.invalidationCount;
    for(NSUInteger pass=0;pass<8;pass++)Layout(detailCol);
    BOOL reconciledPushedPortrait=CGRectEqualToRect(detailCol.frame,CGRectMake(0,0,820,1180)) &&
        CGRectEqualToRect(detailTouchOverlay.frame,CGRectMake(0,0,820,1180)) &&
        CGSizeEqualToSize(detailFlow.itemSize,CGSizeMake(820,1180)) &&
        fabs(detailCol.contentOffset.y-1180.0)<0.5 &&
        CGRectEqualToRect(detailCell.frame,CGRectMake(0,1180,820,1180)) &&
        CGRectEqualToRect(detailCellView.frame,CGRectMake(0,0,820,1180)) &&
        CGRectEqualToRect(detailPlayer.frame,CGRectMake(0,0,820,1180)) &&
        detailFlow.invalidationCount==invalidationsAfterFirstReconcile &&
        detailFlow.invalidationCount<=2;
    [detailList willMoveToParentViewController:nil];
    [detailList.view removeFromSuperview];
    [detailList removeFromParentViewController];
    detailWin.hidden=YES;
    detailWin.rootViewController=nil;
    detailWin.windowScene=nil;
    Check(reconciledPushedPortrait,
        @"iPad pushed full-episodes rotation from landscape to portrait stretches half-resized 820x820 collection/cell to 820x1180 without bottom black gap or layout invalidation loops");

    // iPad landscape Home feed (1180x735 above Clear Liquid Glass Dock in 1180x820 scene):
    // Fullscreen video extends across the full 1180x820 window (matching Episode Detail zoom=820/663.75)
    // so Clear Liquid Glass refracts continuous video without a y=735 black-edge jitter or push/pop jump.
    NSDictionary *savedForPadBackdrop=[HGAppearanceValues() copy];
    HGAppearanceApply(@{@"enabled":@YES,@"dock.enabled":@YES,@"player.fullscreen":@YES},nil);
    HGAPadSceneWindowFixture *padFeedWin=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    padFeedWin.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSTabBarController *padTab=[SSTabBarController new];
    padFeedWin.rootViewController=padTab;
    padFeedWin.hidden=NO;
    [padTab loadViewIfNeeded];
    padFeedWin.frame=CGRectMake(0,0,1180,820);
    padTab.view.frame=CGRectMake(0,0,1180,820);
    [padTab.customTabBar removeFromSuperview];
    padTab.customTabBar=nil;
    UIView *padBar=[[UIView alloc] initWithFrame:CGRectMake(0,766,1180,54)];
    padBar.userInteractionEnabled=NO;
    [padTab.view addSubview:padBar];
    FQVShortVideoListViewController *padHomeList=[FQVShortVideoListViewController new];
    [padTab addChildViewController:padHomeList];
    padHomeList.view.frame=padFeedWin.bounds;
    [padTab.view insertSubview:padHomeList.view belowSubview:padBar];
    [padHomeList didMoveToParentViewController:padTab];
    UICollectionViewFlowLayout *padHomeFlow=[UICollectionViewFlowLayout new];
    padHomeFlow.itemSize=CGSizeMake(1180,735);
    FQVCollectionView *padHomeFeed=[[FQVCollectionView alloc] initWithFrame:CGRectMake(0,0,1180,735)
        collectionViewLayout:padHomeFlow];
    padHomeFeed.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    padHomeFeed.clipsToBounds=YES;
    [padHomeList.view addSubview:padHomeFeed];
    FQVShortVideoCell *padHomeCell=[[FQVShortVideoCell alloc] initWithFrame:CGRectMake(0,0,1180,735)];
    padHomeCell.clipsToBounds=YES;
    [padHomeCell.contentView setFrame:padHomeCell.bounds];
    [padHomeFeed addSubview:padHomeCell];
    FQVShortVideoPlayerCellView *padHomeCanvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:CGRectMake(0,0,1180,735)];
    padHomeCanvas.clipsToBounds=YES;
    [padHomeCell.contentView addSubview:padHomeCanvas];
    UIView *padHomeWrapper=[[UIView alloc] initWithFrame:CGRectMake(0,0,1180,735)];
    padHomeWrapper.clipsToBounds=YES;
    FQVPlayer *padHomeMedia=[[FQVPlayer alloc] initWithFrame:CGRectMake(0,0,1180,735)];
    padHomeMedia.clipsToBounds=YES;
    [padHomeWrapper addSubview:padHomeMedia];
    [padHomeCanvas addSubview:padHomeWrapper];
    TTPlayerView *padHomeRender=[[TTPlayerView alloc] initWithFrame:CGRectMake(0,35.625,1180,663.75)];
    padHomeRender.clipsToBounds=YES;
    [padHomeMedia addSubview:padHomeRender];
    FQVShortVideoVPlayerOutterMultiSeriesControlView *padHomeHud=[[FQVShortVideoVPlayerOutterMultiSeriesControlView alloc]
        initWithFrame:padHomeCanvas.bounds];
    FQVShortVideoGradientLayerView *padHomeGrad=[[FQVShortVideoGradientLayerView alloc] initWithFrame:CGRectMake(0,455,1180,280)];
    ((CAGradientLayer *)padHomeGrad.layer).colors=@[(__bridge id)UIColor.clearColor.CGColor,
        (__bridge id)[UIColor colorWithWhite:0 alpha:0.25].CGColor];
    padHomeHud.bottomGradientView=padHomeGrad;
    [padHomeHud addSubview:padHomeGrad];
    [padHomeCanvas addSubview:padHomeHud];
    Layout(padHomeCanvas);
    Layout(padHomeRender);
    UIView *padMetal=padHomeRender.subviews.firstObject;
    padMetal.frame=CGRectInset(padHomeRender.bounds,-0.640625,-0.640625);
    HGAppearanceProcessView(padHomeRender);
    HGVideoBackdrop *padBackdrop=[HGVideoBackdrop new];
    [padBackdrop refreshWithBranches:@[padHomeList.view] root:padTab.view bar:padBar active:YES];
    CGFloat expectedPadZoom=820.0/663.75;
    CGRect mappedVideo=[padMetal.layer convertRect:padMetal.layer.bounds toLayer:padFeedWin.layer];
    BOOL extendedToFullWindow=fabs(padHomeRender.layer.sublayerTransform.m11-expectedPadZoom)<0.002 &&
        CGRectGetMinY(mappedVideo)<=0.5 && CGRectGetMaxY(mappedVideo)>=819.5 &&
        !padHomeFeed.clipsToBounds && !padHomeCanvas.clipsToBounds &&
        !padHomeWrapper.clipsToBounds && !padHomeMedia.clipsToBounds && !padHomeRender.clipsToBounds &&
        padHomeGrad.layer.opacity==0;
    [padBackdrop restore];
    HGAppearanceSet(@"player.fullscreen",@NO,nil);
    BOOL restoredLandscapeClips=CATransform3DIsIdentity(padHomeRender.layer.sublayerTransform) &&
        padHomeRender.clipsToBounds && padHomeFeed.clipsToBounds && padHomeCanvas.clipsToBounds && padHomeWrapper.clipsToBounds;
    if (!extendedToFullWindow || !restoredLandscapeClips) {
        NSLog(@"PAD_LANDSCAPE_EXTEND win=%@ zoom=%.4f/%.4f mapped=%@ clips=%d/%d/%d/%d/%d grad=%.2f restored=%d",
            NSStringFromCGRect(padFeedWin.bounds),padHomeRender.layer.sublayerTransform.m11,expectedPadZoom,
            NSStringFromCGRect(mappedVideo),padHomeFeed.clipsToBounds,padHomeCanvas.clipsToBounds,
            padHomeWrapper.clipsToBounds,padHomeMedia.clipsToBounds,padHomeRender.clipsToBounds,
            padHomeGrad.layer.opacity,restoredLandscapeClips);
    }
    // The landscape home feed also plays a vertical, height-fitted picture.
    // Reverse-drag and settle on the same episode as in the device recording.
    padHomeFeed.contentSize=CGSizeMake(1180,3*735);
    padHomeCell.frame=CGRectMake(0,735,1180,735);
    padHomeCanvas.backgroundColor=[UIColor colorWithWhite:0.1 alpha:1];
    CGFloat columnWidth=735.0*9/16;
    padHomeRender.frame=CGRectMake((1180-columnWidth)/2,0,columnWidth,735);
    padMetal.frame=padHomeRender.bounds;
    BOOL continuousColumn=YES;
    for(NSNumber *offset in @[@735,@700,@470,@700,@735]) {
        padHomeFeed.contentOffset=CGPointMake(0,offset.doubleValue);
        [padBackdrop refreshWithBranches:@[padHomeList.view] root:padTab.view bar:padBar active:YES];
        CGRect picture=[padMetal.layer convertRect:padMetal.bounds toLayer:padHomeCanvas.layer];
        continuousColumn &= !padHomeFeed.clipsToBounds && fabs(CGRectGetMidX(picture)-590)<0.75 &&
            fabs(picture.size.width-820.0*9/16)<0.75 &&
            fabs(CGRectGetMinY(picture))<0.75 && fabs(CGRectGetMaxY(picture)-820)<0.75;
    }
    Check(continuousColumn,@"a pillarboxed iPad picture reaches the Dock at the same width before, during and after a reverse drag");
    [padHomeRender removeFromSuperview];
    UIImage *poster=[[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(9,16)]
        imageWithActions:^(UIGraphicsImageRendererContext *ctx){ [UIColor.greenColor setFill]; UIRectFill(CGRectMake(0,0,9,16)); }];
    UIImageView *posterView=[[UIImageView alloc] initWithImage:poster];
    posterView.frame=padHomeCanvas.bounds;
    posterView.contentMode=UIViewContentModeScaleAspectFit;
    padHomeMedia.coverImageView=posterView;
    [padHomeMedia addSubview:posterView];
    [padBackdrop updateFeed];
    Check(!padHomeFeed.clipsToBounds && posterView.contentMode==UIViewContentModeScaleAspectFit &&
        fabs(CGRectGetMaxY(posterView.frame)-820)<0.75,
        @"the native aspect-fit poster keeps the same side bars when the renderer is transferred");
    [posterView removeFromSuperview];
    padHomeMedia.coverImageView=nil;
    padHomeFeed.contentOffset=CGPointMake(0,700);
    [padBackdrop updateFeed];
    UIView *fallback=Find(padHomeList.view,@"honggo.video.matte");
    Check(padHomeFeed.clipsToBounds && fallback && !fallback.hidden &&
        [fallback.backgroundColor isEqual:padHomeCanvas.backgroundColor],
        @"without a usable picture the moving landscape page keeps its matte and its captions clipped");
    [padBackdrop restore];
    [padHomeList willMoveToParentViewController:nil];
    [padHomeList.view removeFromSuperview];
    [padHomeList removeFromParentViewController];
    padFeedWin.hidden=YES;
    padFeedWin.rootViewController=nil;
    padFeedWin.windowScene=nil;
    HGAppearanceApply(savedForPadBackdrop,nil);
    Check(extendedToFullWindow && restoredLandscapeClips,
        @"iPad landscape Home feed extends 16:9 fullscreen video to the full 1180x820 window under Clear Liquid Glass Dock and restores cleanly");

    // Top bar Liquid Glass + Soft Rose Mist retention across Episode Detail push/pop
    // (windowless detachment + slow >0.6s displaced interactive swipe-back) & cold-launch zero-bounds pass:
    NSDictionary *savedForHeaderPop=[HGAppearanceValues() copy];
    HGAppearanceApply(@{@"enabled":@YES,@"player.headerGlass":@YES,@"player.headerStyle":@"glass",
        @"player.headerSelectionStyle":@"plain",@"player.headerSelectionColor":@"softRoseMist",
        @"layout.channels.hide.follow":@NO,@"layout.channels.hide.live":@NO},nil);
    header.isFindDramaSearchPresentationActiveV731=NO;
    CGRect savedHeaderFrame=CGRectMake(0,64,CGRectGetWidth(bar.bounds),44);
    header.frame=savedHeaderFrame;
    [root addSubview:header];
    Layout(header);
    UIView *mountedStrip=Find(header,material);
    UIVisualEffectView *mountedRail=(id)Find(mountedStrip,@"honggo.appearance.header.channelRail");
    UIView *mountedLens=Find(mountedStrip,@"honggo.appearance.header.swipeLens");
    [header removeFromSuperview];
    HGAppearanceProcessView(header);
    BOOL preservedWhileDetached=(Find(header,material)==mountedStrip && mountedStrip!=nil && categoryList.hidden);
    header.frame=CGRectMake(-354,savedHeaderFrame.origin.y,savedHeaderFrame.size.width,savedHeaderFrame.size.height);
    [root addSubview:header];
    if (mountedRail) Layout(mountedRail);
    BOOL immediateEffectOnPop=(Find(header,material)==mountedStrip && categoryList.hidden &&
        (!mountedRail || !HGNativeGlassConfigured() || UIAccessibilityIsReduceTransparencyEnabled() ||
         [mountedRail.effect isKindOfClass:NSClassFromString(@"UIGlassEffect")]));
    CFTimeInterval slowPopUntil=CACurrentMediaTime()+0.68;
    while (CACurrentMediaTime()<slowPopUntil)
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    header.frame=savedHeaderFrame;
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.08,false);
    BOOL settledAfterSlowPop=(Find(header,material)==mountedStrip && categoryList.hidden &&
        (!mountedLens || !mountedLens.hidden));
    [header removeFromSuperview];

    SSVideoSeriesFeedHeaderView *coldHeader=[[SSVideoSeriesFeedHeaderView alloc]
        initWithFrame:CGRectMake(0,64,CGRectGetWidth(bar.bounds),44)];
    UIView *coldTabs=[[UIView alloc] initWithFrame:CGRectZero];
    coldHeader.tabContainer=coldTabs;
    [coldHeader addSubview:coldTabs];
    SSHGBookStoreCategoryTitleView *coldCategories=[[SSHGBookStoreCategoryTitleView alloc] initWithFrame:CGRectZero];
    coldCategories.titles=@[@"关注",@"漫剧",@"真人剧",@"推荐"];
    coldCategories.selectedIndex=3;
    UICollectionViewFlowLayout *coldFlow=[UICollectionViewFlowLayout new];
    coldFlow.scrollDirection=UICollectionViewScrollDirectionHorizontal;
    UICollectionView *coldCollection=[[UICollectionView alloc] initWithFrame:CGRectZero collectionViewLayout:coldFlow];
    coldCategories.collectionView=coldCollection;
    [coldCategories addSubview:coldCollection];
    [coldTabs addSubview:coldCategories];
    [root addSubview:coldHeader];
    Layout(coldHeader);
    UIView *coldStrip=Find(coldHeader,material);
    UIVisualEffectView *coldRail=(id)Find(coldStrip,@"honggo.appearance.header.channelRail");
    if (coldRail) Layout(coldRail);
    BOOL coldZeroDelayMounted=(coldStrip!=nil && coldCollection.hidden &&
        (!coldRail || !HGNativeGlassConfigured() || UIAccessibilityIsReduceTransparencyEnabled() ||
         [coldRail.effect isKindOfClass:NSClassFromString(@"UIGlassEffect")]));
    [coldHeader removeFromSuperview];
    HGAppearanceApply(savedForHeaderPop,nil);
    Check(preservedWhileDetached && immediateEffectOnPop && settledAfterSlowPop && coldZeroDelayMounted,
        @"top bar Liquid Glass and Soft Rose Mist stay mounted across Episode Detail push/pop, slow interactive swipe-back, and zero-bounds cold launch");

    BOOL savedMasterForSplash=HGAppearanceEnabled();
    HGAppearanceApply(@{@"enabled":@YES,@"layout.channels.y":@0,@"layout.channels.scale":@1.0},nil);
    HGASplashHeaderPadWindow *splashWin=[[HGASplashHeaderPadWindow alloc] initWithWindowScene:root.window.windowScene];
    splashWin.frame=CGRectMake(0,0,820,1180);
    splashWin.mockSafeInsets=UIEdgeInsetsZero;
    UIViewController *splashVC=[UIViewController new];
    splashWin.rootViewController=splashVC;
    splashWin.hidden=NO;
    [splashVC loadViewIfNeeded];
    splashVC.view.frame=splashWin.bounds;
    SSVideoSeriesFeedHeaderView *splashHeader=[[SSVideoSeriesFeedHeaderView alloc] initWithFrame:CGRectMake(0,20,820,44)];
    [splashVC.view addSubview:splashHeader];
    HGAppearanceProcessView(splashHeader);
    CGFloat splashFrameZeroY=CGRectGetMinY(splashHeader.frame);
    splashWin.mockSafeInsets=UIEdgeInsetsMake(24,0,20,0);
    splashHeader.transform=CGAffineTransformIdentity;
    splashHeader.frame=CGRectMake(0,32,820,44);
    HGAppearanceProcessView(splashHeader);
    CGFloat steadyPostSplashY=CGRectGetMinY(splashHeader.frame);
    [splashHeader removeFromSuperview];
    splashWin.hidden=YES;
    splashWin.rootViewController=nil;
    splashWin.windowScene=nil;
    HGAppearanceSet(@"enabled",@(savedMasterForSplash),nil);
    Check(fabs(splashFrameZeroY-32.0)<0.5 && fabs(steadyPostSplashY-32.0)<0.5,
        @"iPad cold-launch splash safeAreaInsets.top=0 header at y=20 pins steady at y=32 with zero vertical jump when status bar appears");

    // 1.5.6beta9 regressions:
    // (1) iPad landscape split-view episodes panel (100% window height, ~390pt width) supports selectable Liquid Glass / Blur Glass
    //     both for SSShortVideoIntroductionTabViewController and dynamic split child controllers hosting episode controls.
    NSDictionary *savedBeta9=[HGAppearanceValues() copy];
    HGAPadSceneWindowFixture *b9Win=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    b9Win.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSRootViewController *b9Root=[SSRootViewController new];
    b9Win.rootViewController=b9Root;
    b9Win.hidden=NO;[b9Root loadViewIfNeeded];
    b9Win.frame=CGRectMake(0,0,1180,820);b9Root.view.frame=b9Win.bounds;

    BOOL nativeGlassB9=HGNativeGlassConfigured() && !UIAccessibilityIsReduceTransparencyEnabled();
    HGAppearanceApply(@{@"enabled":@YES,@"panels.episodes":@YES,@"panels.episodesMaterial":@"clear",@"panels.material":@"regular"},nil);
    FQVSplitViewBackgroundViewController *epSplitBg=[FQVSplitViewBackgroundViewController new];
    epSplitBg.view=[[UIView alloc] initWithFrame:b9Win.bounds];
    epSplitBg.view.backgroundColor=UIColor.clearColor;
    [b9Root addChildViewController:epSplitBg];[b9Root.view addSubview:epSplitBg.view];[epSplitBg didMoveToParentViewController:b9Root];
    SSShortVideoIntroductionTabViewController *splitEpVC=[SSShortVideoIntroductionTabViewController new];
    [splitEpVC loadViewIfNeeded];
    splitEpVC.view.frame=CGRectMake(0,0,390,820);splitEpVC.view.backgroundColor=UIColor.whiteColor;
    FQReadingNavigationBar *epNav=[[FQReadingNavigationBar alloc] initWithFrame:CGRectMake(0,0,390,48)];
    epNav.backgroundColor=UIColor.whiteColor;
    epNav.backgroundView=[[UIView alloc] initWithFrame:epNav.bounds];epNav.backgroundView.backgroundColor=UIColor.whiteColor;
    [epNav addSubview:epNav.backgroundView];
    UIImageView *epBackIcon=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"chevron.left"]];
    epBackIcon.frame=CGRectMake(14,14,16,20);epBackIcon.tintColor=UIColor.blackColor;
    [epNav addSubview:epBackIcon];
    SSShortVideoEpisodesViewHeaderView *epHdr=[[SSShortVideoEpisodesViewHeaderView alloc] initWithFrame:CGRectMake(0,48,390,120)];
    epHdr.backgroundColor=UIColor.whiteColor;
    YYLabel *epTitle=[[YYLabel alloc] initWithFrame:CGRectMake(72,8,300,24)];
    epTitle.textColor=[UIColor colorWithWhite:0.08 alpha:1];
    epTitle.attributedText=[[NSAttributedString alloc] initWithString:@"穿成傻女后我靠美食养旺了全家"
        attributes:@{NSForegroundColorAttributeName:[UIColor colorWithWhite:0.08 alpha:1]}];
    epHdr.titleLabel=epTitle;
    YYLabel *epSynopsis=[[YYLabel alloc] initWithFrame:CGRectMake(12,64,366,44)];
    epSynopsis.textColor=[UIColor colorWithWhite:0.12 alpha:1];
    epSynopsis.attributedText=[[NSAttributedString alloc] initWithString:@"国宴主厨意外穿越，成为小溪村落水后苏醒的苏家傻女"
        attributes:@{NSForegroundColorAttributeName:[UIColor colorWithWhite:0.12 alpha:1]}];
    [epHdr addSubview:epTitle];[epHdr addSubview:epSynopsis];
    SSShortVideoEpisodesRelatedInfoView *epRel=[[SSShortVideoEpisodesRelatedInfoView alloc] initWithFrame:CGRectMake(12,172,366,40)];
    epRel.backgroundColor=UIColor.whiteColor;
    epRel.contentView=[[UIView alloc] initWithFrame:epRel.bounds];epRel.contentView.backgroundColor=UIColor.whiteColor;
    [epRel addSubview:epRel.contentView];
    SSShortVideoEpisodesViewItemCell *epItem=[[SSShortVideoEpisodesViewItemCell alloc] initWithFrame:CGRectMake(16,230,48,48)];
    epItem.bgView=[[UIView alloc] initWithFrame:epItem.bounds];epItem.bgView.backgroundColor=UIColor.lightGrayColor;
    [epItem.contentView addSubview:epItem.bgView];
    [splitEpVC.view addSubview:epNav];[splitEpVC.view addSubview:epHdr];[splitEpVC.view addSubview:epRel];[splitEpVC.view addSubview:epItem];
    FQVSplitSecondaryViewController *epSplit=[[FQVSplitSecondaryViewController alloc] initWithRootViewController:splitEpVC];
    epSplit.navigationBarHidden=YES;
    [epSplitBg addChildViewController:epSplit];[epSplit loadViewIfNeeded];
    epSplit.view.frame=CGRectMake(790,0,390,820);epSplit.view.backgroundColor=UIColor.whiteColor;
    [epSplitBg.view addSubview:epSplit.view];[epSplit didMoveToParentViewController:epSplitBg];
    [epSplit beginAppearanceTransition:YES animated:NO];[epSplit endAppearanceTransition];
    [b9Win layoutIfNeeded];Layout(epSplit.view);[epSplit viewDidLayoutSubviews];Layout(epRel);Layout(epItem);
    UIVisualEffectView *splitEpMat=(id)Find(splitEpVC.view,@"honggo.appearance.material");Layout(splitEpMat);
    CGFloat synW=0;[((UIColor *)[epSynopsis.attributedText attribute:NSForegroundColorAttributeName atIndex:0 effectiveRange:NULL]) getWhite:&synW alpha:NULL];
    CGFloat backW=0;[epBackIcon.tintColor getWhite:&backW alpha:NULL];
    BOOL splitEpClearOK=splitEpMat.superview==splitEpVC.view &&
        [epNav.backgroundView.backgroundColor isEqual:UIColor.clearColor] &&
        [epHdr.backgroundColor isEqual:UIColor.clearColor] &&
        Find(epItem.bgView,@"honggo.appearance.material")!=nil &&
        (!nativeGlassB9 || ([[splitEpMat valueForKey:@"style"] isEqual:@"clear"] && synW>0.90 && backW>0.85));
    HGAppearanceSet(@"panels.episodesMaterial",@"blur",nil);[epSplit viewDidLayoutSubviews];Layout(splitEpMat);
    BOOL splitEpBlurOK=nativeGlassB9 ? [[splitEpMat valueForKey:@"style"] isEqual:@"frosted"] :
        [splitEpMat.effect isKindOfClass:UIBlurEffect.class];
    HGAppearanceSet(@"panels.episodes",@NO,nil);[epSplit viewDidLayoutSubviews];
    CGFloat synRestoredW=1;[((UIColor *)[epSynopsis.attributedText attribute:NSForegroundColorAttributeName atIndex:0 effectiveRange:NULL]) getWhite:&synRestoredW alpha:NULL];
    BOOL splitEpRestored=Find(splitEpVC.view,@"honggo.appearance.material")==nil &&
        [epNav.backgroundView.backgroundColor isEqual:UIColor.whiteColor] &&
        synRestoredW<0.20 && [epBackIcon.tintColor isEqual:UIColor.blackColor];
    [epSplit.view removeFromSuperview];[epSplit removeFromParentViewController];
    // Unrecognized split-view child controller hosting episode controls still attaches episodes glass dynamically:
    HGAppearanceApply(@{@"enabled":@YES,@"panels.episodes":@YES,@"panels.episodesMaterial":@"clear"},nil);
    UIViewController *genericSplitEpVC=[UIViewController new];
    [genericSplitEpVC loadViewIfNeeded];
    genericSplitEpVC.view.frame=CGRectMake(0,0,390,820);genericSplitEpVC.view.backgroundColor=UIColor.whiteColor;
    SSShortVideoEpisodesViewItemCell *dynItem=[[SSShortVideoEpisodesViewItemCell alloc] initWithFrame:CGRectMake(16,120,48,48)];
    dynItem.bgView=[[UIView alloc] initWithFrame:dynItem.bounds];dynItem.bgView.backgroundColor=UIColor.lightGrayColor;
    [dynItem.contentView addSubview:dynItem.bgView];[genericSplitEpVC.view addSubview:dynItem];
    FQVSplitSecondaryViewController *dynSplit=[[FQVSplitSecondaryViewController alloc] initWithRootViewController:genericSplitEpVC];
    dynSplit.navigationBarHidden=YES;
    [epSplitBg addChildViewController:dynSplit];[dynSplit loadViewIfNeeded];
    dynSplit.view.frame=CGRectMake(790,0,390,820);dynSplit.view.backgroundColor=UIColor.whiteColor;
    [epSplitBg.view addSubview:dynSplit.view];[dynSplit didMoveToParentViewController:epSplitBg];
    [dynSplit beginAppearanceTransition:YES animated:NO];[dynSplit endAppearanceTransition];
    [b9Win layoutIfNeeded];Layout(dynItem);
    BOOL dynamicSplitAttached=Find(genericSplitEpVC.view,@"honggo.appearance.material").superview==genericSplitEpVC.view;
    HGAppearanceSet(@"panels.episodes",@NO,nil);
    BOOL dynamicSplitRestored=Find(genericSplitEpVC.view,@"honggo.appearance.material")==nil;
    [dynSplit.view removeFromSuperview];[dynSplit removeFromParentViewController];
    [epSplitBg.view removeFromSuperview];[epSplitBg removeFromParentViewController];
    Check(splitEpClearOK && splitEpBlurOK && splitEpRestored && dynamicSplitAttached && dynamicSplitRestored,
        @"iPad full-height split episodes panel supports selectable Liquid Glass and Blur Glass, adapts YYLabel synopsis and nav icons, attaches dynamically, and restores cleanly");

    // (2) Sibling hot comment label inside FQVShortVideoBaseInfoView harmonizes and survives next-episode modelDidDisplay:
    HGAppearanceApply(@{@"enabled":@YES,@"fonts.enabled":@NO},nil);
    FQVShortVideoPlayerCellView *hotCell=[[FQVShortVideoPlayerCellView alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    FQVShortVideoBaseInfoView *hotInfo=[[FQVShortVideoBaseInfoView alloc] initWithFrame:CGRectMake(16,600,480,140)];
    UIView *hotWrap=[[UIView alloc] initWithFrame:CGRectMake(0,80,360,28)];
    UILabel *hotTag=[[UILabel alloc] initWithFrame:CGRectMake(0,0,48,24)];hotTag.font=[UIFont systemFontOfSize:18];hotTag.text=@"热评：";
    UILabel *hotText=[[UILabel alloc] initWithFrame:CGRectMake(48,0,300,24)];hotText.font=[UIFont systemFontOfSize:18];hotText.text=@"短剧里最最最好的大伯娘";
    [hotWrap addSubview:hotTag];[hotWrap addSubview:hotText];[hotInfo addSubview:hotWrap];[hotCell addSubview:hotInfo];
    [b9Root.view addSubview:hotCell];
    Layout(hotCell);
    BOOL hotSiblingHarmonized=fabs(hotTag.font.pointSize-13.5)<0.01 && fabs(hotText.font.pointSize-13.5)<0.01;
    hotText.font=[UIFont systemFontOfSize:19];hotText.text=@"下一集热评";
    [hotCell modelDidDisplay];
    BOOL hotSiblingAfterNext=fabs(hotText.font.pointSize-13.5)<0.01;
    [hotCell removeFromSuperview];
    Check(hotSiblingHarmonized && hotSiblingAfterNext,
        @"sibling hot comment labels outside leftContainer harmonize to 13.5pt and stay consistent across next-episode modelDidDisplay");

    // (3) iPad landscape wide-video vertical centering when player.fullscreen is OFF (matching symmetric top/bottom bars):
    HGAppearanceApply(@{@"enabled":@YES,@"dock.enabled":@YES,@"player.fullscreen":@NO},nil);
    FQVShortVideoListViewController *cenDetail=[FQVShortVideoListViewController new];
    [b9Root addChildViewController:cenDetail];[cenDetail loadViewIfNeeded];
    cenDetail.view.frame=CGRectMake(0,0,1180,820);
    [b9Root.view addSubview:cenDetail.view];[cenDetail didMoveToParentViewController:b9Root];
    FQVShortVideoListVCPlayerComponent *cenComp=[FQVShortVideoListVCPlayerComponent new];
    cenComp.viewController=cenDetail;cenComp.videoSize=CGSizeMake(1180,820);
    cenComp.startupFrame=CGRectMake(0,36.9,1180,663.75);
    cenComp.avoidanceResult=CGRectMake(0,36.9,1180,663.75);
    CGRect cenInit=[cenComp videoPlayerViewFrameWithModel:nil];
    CGRect cenAvoid=[cenComp horizontalVideoAvoidanceFrameFromDefaultFrame:CGRectMake(0,78.125,1180,663.75) model:nil];
    FQVShortVideoPlayerCellView *cenCanvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    UIView *cenWrap=[[UIView alloc] initWithFrame:cenCanvas.bounds];
    FQVPlayer *cenPlayer=[[FQVPlayer alloc] initWithFrame:cenCanvas.bounds];
    TTPlayerView *cenRender=[[TTPlayerView alloc] initWithFrame:CGRectMake(0,36.9,1180,663.75)];
    FQVShortVideoVPlayerControlView *cenHud=[[FQVShortVideoVPlayerControlView alloc] initWithFrame:cenCanvas.bounds];
    [cenPlayer addSubview:cenRender];[cenWrap addSubview:cenPlayer];[cenCanvas addSubview:cenWrap];[cenCanvas addSubview:cenHud];
    [cenDetail.view addSubview:cenCanvas];
    cenRender.frame=CGRectMake(0,36.9,1180,663.75);
    [cenHud setPlayerViewFrame:CGRectMake(0,36.9,1180,663.75)];
    BOOL detailCenteredOK=fabs(cenInit.origin.y-78.125)<0.05 &&
        fabs(cenAvoid.origin.y-78.125)<0.05 &&
        fabs(cenRender.frame.origin.y-78.125)<0.05 &&
        fabs(cenHud.playerViewFrame.origin.y-78.125)<0.05;
    // Full-canvas TTPlayerView containing a top-shifted wide TTMetalView also centers TTMetalView:
    cenRender.frame=CGRectMake(0,0,1180,820);
    UIView *cenMetal=cenRender.subviews.firstObject;
    cenMetal.frame=CGRectMake(0,36.9,1180,663.75);
    BOOL fullRenderMetalCentered=fabs(cenMetal.frame.origin.y-78.125)<0.05;
    // Portrait column stays untouched:
    CGRect colFrame=CGRectMake(376.25,0,427.5,820);
    cenRender.frame=colFrame;
    BOOL portraitColumnUntouched=CGRectEqualToRect(cenRender.frame,colFrame);
    // Split-view landscape (790x820) centers top-shifted 16:9 (790x444.375 -> y=187.8125):
    cenCanvas.frame=CGRectMake(0,0,790,820);cenWrap.frame=cenCanvas.bounds;cenPlayer.frame=cenCanvas.bounds;cenHud.frame=cenCanvas.bounds;
    cenRender.frame=CGRectMake(0,110,790,444.375);
    BOOL splitCenteredOK=fabs(cenRender.frame.origin.y-(820.0-444.375)*0.5)<0.05;
    // Live toggle player.fullscreen YES -> NO centers mounted top-shifted renderer immediately:
    cenCanvas.frame=CGRectMake(0,0,1180,820);cenWrap.frame=cenCanvas.bounds;cenPlayer.frame=cenCanvas.bounds;cenHud.frame=cenCanvas.bounds;
    HGAppearanceSet(@"player.fullscreen",@YES,nil);
    cenRender.frame=CGRectMake(0,36.9,1180,663.75);cenMetal.frame=cenRender.bounds;
    HGAppearanceProcessView(cenRender);
    HGAppearanceSet(@"player.fullscreen",@NO,nil);
    BOOL liveToggleCentered=CATransform3DIsIdentity(cenRender.layer.sublayerTransform) &&
        fabs(cenRender.frame.origin.y-78.125)<0.05;
    [cenDetail.view removeFromSuperview];[cenDetail removeFromParentViewController];
    b9Win.hidden=YES;b9Win.rootViewController=nil;b9Win.windowScene=nil;

    // Home feed (1180x735 above Glass/Dock in 1180x820 window) centers 16:9 to full-window center (y=78.125..741.875)
    // and HGVideoBackdrop releases clipping for the 6.875pt overhang cleanly:
    HGAPadSceneWindowFixture *cenFeedWin=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    cenFeedWin.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSTabBarController *cenTab=[SSTabBarController new];
    cenFeedWin.rootViewController=cenTab;cenFeedWin.hidden=NO;[cenTab loadViewIfNeeded];
    cenFeedWin.frame=CGRectMake(0,0,1180,820);cenTab.view.frame=CGRectMake(0,0,1180,820);
    [cenTab.customTabBar removeFromSuperview];cenTab.customTabBar=nil;
    UIView *cenBar=[[UIView alloc] initWithFrame:CGRectMake(0,766,1180,54)];cenBar.userInteractionEnabled=NO;
    [cenTab.view addSubview:cenBar];
    FQVShortVideoListViewController *cenHomeList=[FQVShortVideoListViewController new];
    [cenTab addChildViewController:cenHomeList];cenHomeList.view.frame=cenFeedWin.bounds;
    [cenTab.view insertSubview:cenHomeList.view belowSubview:cenBar];[cenHomeList didMoveToParentViewController:cenTab];
    UICollectionViewFlowLayout *cenFlow=[UICollectionViewFlowLayout new];cenFlow.itemSize=CGSizeMake(1180,735);
    FQVCollectionView *cenFeed=[[FQVCollectionView alloc] initWithFrame:CGRectMake(0,0,1180,735) collectionViewLayout:cenFlow];
    cenFeed.clipsToBounds=YES;[cenHomeList.view addSubview:cenFeed];
    FQVShortVideoCell *cenCell=[[FQVShortVideoCell alloc] initWithFrame:CGRectMake(0,0,1180,735)];cenCell.clipsToBounds=YES;
    [cenCell.contentView setFrame:cenCell.bounds];[cenFeed addSubview:cenCell];
    FQVShortVideoPlayerCellView *cenHomeCanvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:CGRectMake(0,0,1180,735)];
    cenHomeCanvas.clipsToBounds=YES;[cenCell.contentView addSubview:cenHomeCanvas];
    UIView *cenHomeWrap=[[UIView alloc] initWithFrame:cenHomeCanvas.bounds];cenHomeWrap.clipsToBounds=YES;
    FQVPlayer *cenHomePlayer=[[FQVPlayer alloc] initWithFrame:cenHomeWrap.bounds];cenHomePlayer.clipsToBounds=YES;
    [cenHomeWrap addSubview:cenHomePlayer];[cenHomeCanvas addSubview:cenHomeWrap];
    TTPlayerView *cenHomeRender=[[TTPlayerView alloc] initWithFrame:CGRectMake(0,35.625,1180,663.75)];
    cenHomeRender.clipsToBounds=YES;[cenHomePlayer addSubview:cenHomeRender];
    cenHomeRender.frame=CGRectMake(0,35.625,1180,663.75);
    HGVideoBackdrop *cenBackdrop=[HGVideoBackdrop new];
    [cenBackdrop refreshWithBranches:@[cenHomeList.view] root:cenTab.view bar:cenBar active:YES];
    BOOL homeFeedCenteredOK=fabs(cenHomeRender.frame.origin.y-78.125)<0.05 &&
        !cenFeed.clipsToBounds && !cenHomeCanvas.clipsToBounds && !cenHomeWrap.clipsToBounds && !cenHomePlayer.clipsToBounds;
    [cenBackdrop restore];
    BOOL homeFeedRestoredOK=cenFeed.clipsToBounds && cenHomeCanvas.clipsToBounds && cenHomeWrap.clipsToBounds && cenHomePlayer.clipsToBounds;
    [cenHomeList willMoveToParentViewController:nil];[cenHomeList.view removeFromSuperview];[cenHomeList removeFromParentViewController];
    cenFeedWin.hidden=YES;cenFeedWin.rootViewController=nil;cenFeedWin.windowScene=nil;
    HGAppearanceApply(savedBeta9,nil);
    if(!(detailCenteredOK && fullRenderMetalCentered && portraitColumnUntouched && splitCenteredOK &&
         liveToggleCentered && homeFeedCenteredOK && homeFeedRestoredOK)) {
        NSLog(@"BETA9_CENTER detail=%d metal=%d col=%d split=%d toggle=%d home=%d restore=%d initY=%.3f avoidY=%.3f renderY=%.3f hudY=%.3f homeY=%.3f",
            detailCenteredOK,fullRenderMetalCentered,portraitColumnUntouched,splitCenteredOK,
            liveToggleCentered,homeFeedCenteredOK,homeFeedRestoredOK,
            cenInit.origin.y,cenAvoid.origin.y,cenRender.frame.origin.y,cenHud.playerViewFrame.origin.y,cenHomeRender.frame.origin.y);
    }
    Check(detailCenteredOK && fullRenderMetalCentered && portraitColumnUntouched && splitCenteredOK &&
        liveToggleCentered && homeFeedCenteredOK && homeFeedRestoredOK,
        @"iPad landscape with player.fullscreen OFF centers 16:9 video symmetrically across detail, split-view, Metal subview, live toggle, and Home feed under Dock");

    // === 1.5.6beta11 regressions ===
    NSDictionary *savedBeta11=[HGAppearanceValues() copy];
    // (A) Mine shared Compose title buttons isolate press feedback (zero adjacent crosstalk):
    HGAppearanceApply(@{@"enabled":@YES,@"player.mineGlass":@YES,@"player.material":@"clear"},nil);
    SSMine737KMPViewController *isoMine=[SSMine737KMPViewController new];
    [host addChildViewController:isoMine];
    isoMine.view.frame=CGRectMake(0,0,1180,150);[root addSubview:isoMine.view];
    [isoMine didMoveToParentViewController:host];
    isoMine.minePageKMPHandle=[HGAMineTitleHandleFixture new];
    UIView *isoTitle=PageChromeControl(isoMine.view,CGRectMake(0,0,1180,64));
    isoMine.minePageKMPHandle.titleBarView=isoTitle;
    UIView *isoRenderer=[[rendererClass alloc] initWithFrame:isoTitle.bounds];[isoTitle addSubview:isoRenderer];
    UIView *isoEnv=[[glyphClass alloc] initWithFrame:CGRectMake(1084,30,24,24)];[isoRenderer addSubview:isoEnv];
    UIView *isoMenu=[[glyphClass alloc] initWithFrame:CGRectMake(1124,30,24,24)];[isoRenderer addSubview:isoMenu];
    HGAppearanceProcessController(isoMine);
    NSMutableArray<UIView *> *isoMats=[NSMutableArray array];
    for(UIView *b in isoTitle.subviews) {
        if([b.accessibilityIdentifier isEqual:@"honggo.appearance.mine.title"]) {
            UIView *g=Find(b,material);
            if(g){Layout(g);[isoMats addObject:g];}
        }
    }
    BOOL isoPropsOK=isoMats.count==2 && isoTitle.gestureRecognizers.count==0;
    if(isoPropsOK) {
        for(UIView *m in isoMats) {
            if([[m valueForKey:@"interactiveGlass"] boolValue] ||
               ![[m valueForKey:@"localTouchFeedback"] boolValue] ||
               [m valueForKey:@"flexTouchHost"]!=nil)isoPropsOK=NO;
        }
        SEL pressSel=sel_registerName("setLocalPressed:animated:");
        ((void(*)(id,SEL,BOOL,BOOL))objc_msgSend)(isoMats[1],pressSel,YES,NO);
        BOOL onlyPressedScales=CGAffineTransformIsIdentity(isoMats[0].transform) &&
            !CGAffineTransformIsIdentity(isoMats[1].transform);
        ((void(*)(id,SEL,BOOL,BOOL))objc_msgSend)(isoMats[1],pressSel,NO,NO);
        BOOL resetIdentity=CGAffineTransformIsIdentity(isoMats[0].transform) &&
            CGAffineTransformIsIdentity(isoMats[1].transform);
        isoPropsOK=isoPropsOK && onlyPressedScales && resetIdentity;
    }
    Check(isoPropsOK,
        @"Mine title Liquid Glass buttons disable shared-host interactive glass and isolate press scale strictly to the tapped button");
    [isoMine willMoveToParentViewController:nil];[isoMine.view removeFromSuperview];[isoMine removeFromParentViewController];

    // (B) Cold-launch video expansion strips bounds/position CAAnimations on FQVPlayer, TTPlayerView, and TTMetalView:
    HGAPadSceneWindowFixture *b11Win=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    b11Win.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSRootViewController *b11Root=[SSRootViewController new];
    b11Win.rootViewController=b11Root;b11Win.hidden=NO;[b11Root loadViewIfNeeded];
    b11Win.frame=CGRectMake(0,0,1180,820);b11Root.view.frame=b11Win.bounds;
    HGAPadRotationListFixture *b11List=[HGAPadRotationListFixture new];
    [b11Root addChildViewController:b11List];[b11List loadViewIfNeeded];
    b11List.view.frame=b11Win.bounds;[b11Root.view addSubview:b11List.view];[b11List didMoveToParentViewController:b11Root];
    FQVShortVideoCell *b11Cell=[[FQVShortVideoCell alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    b11Cell.contentView.frame=b11Cell.bounds;[b11List.view addSubview:b11Cell];
    FQVShortVideoPlayerCellView *b11Canvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    [b11Cell.contentView addSubview:b11Canvas];
    UIView *b11Wrap=[[UIView alloc] initWithFrame:CGRectMake(0,0,1180,820)];[b11Canvas addSubview:b11Wrap];
    FQVPlayer *b11Player=[[FQVPlayer alloc] initWithFrame:CGRectMake(0,0,820,495)];[b11Wrap addSubview:b11Player];
    TTPlayerView *b11Render=[[TTPlayerView alloc] initWithFrame:CGRectMake(0,0,820,495)];[b11Player addSubview:b11Render];
    UIView *b11Metal=b11Render.subviews.firstObject;
    b11Metal.frame=CGRectMake(0,0,820,495);
    CABasicAnimation *coldAnim=[CABasicAnimation animationWithKeyPath:@"bounds"];
    coldAnim.duration=0.35;
    [b11Player.layer addAnimation:coldAnim forKey:@"bounds"];
    [b11Render.layer addAnimation:coldAnim forKey:@"bounds"];
    [b11Metal.layer addAnimation:coldAnim forKey:@"bounds"];
    b11Player.frame=CGRectMake(0,0,1180,820);
    b11Render.frame=CGRectMake(0,78.125,1180,663.75);
    b11Metal.frame=CGRectMake(0,0,1180,663.75);
    Check(!b11Player.layer.animationKeys.count && !b11Render.layer.animationKeys.count && !b11Metal.layer.animationKeys.count,
        @"iPad cold-launch video expansion strips bounds/position animations on FQVPlayer, TTPlayerView, and TTMetalView");

    // (C) player.landscapeSplitMovesVideo = @NO keeps video fullscreen without shifting left when opening Comments/Episodes/Detail:
    HGAppearanceApply(@{@"enabled":@YES,@"player.fullscreen":@NO,@"player.landscapeSplitMovesVideo":@NO},nil);
    FQVShortVideoVPlayerControlView *b11Hud=[[FQVShortVideoVPlayerControlView alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    [b11Canvas addSubview:b11Hud];
    FQVSplitViewBackgroundViewController *b11SplitBg=[FQVSplitViewBackgroundViewController new];
    [b11List addChildViewController:b11SplitBg];[b11SplitBg loadViewIfNeeded];
    b11SplitBg.view.frame=CGRectMake(0,0,1180,820);[b11List.view addSubview:b11SplitBg.view];
    [b11SplitBg didMoveToParentViewController:b11List];
    FQCShortVideoCommentListViewController *b11SplitComment=[FQCShortVideoCommentListViewController new];
    FQVSplitSecondaryViewController *b11Split=[[FQVSplitSecondaryViewController alloc] initWithRootViewController:b11SplitComment];
    [b11SplitBg addChildViewController:b11Split];[b11Split loadViewIfNeeded];
    b11Split.view.frame=CGRectMake(790,0,390,820);[b11SplitBg.view addSubview:b11Split.view];
    [b11Split didMoveToParentViewController:b11SplitBg];
    [b11Split viewWillAppear:NO];[b11Split viewDidAppear:NO];
    // Host attempts to shrink wrapper/FQVPlayer/TTPlayerView/TTMetalView & HUD to 790pt:
    b11Wrap.frame=CGRectMake(0,0,790,820);
    b11Player.frame=CGRectMake(0,0,790,820);
    b11Render.frame=CGRectMake(0,187.8125,790,444.375);
    b11Metal.frame=CGRectMake(0,0,790,444.375);
    [b11Hud setPlayerViewFrame:CGRectMake(0,187.8125,790,444.375)];
    [b11Canvas layoutSubviews];
    BOOL splitWideFullOK=fabs(b11Wrap.frame.size.width-1180.0)<0.5 &&
        fabs(b11Player.frame.size.width-1180.0)<0.5 &&
        fabs(b11Render.frame.size.width-1180.0)<0.5 &&
        fabs(b11Render.frame.origin.y-78.125)<0.5 &&
        fabs(b11Metal.frame.size.width-1180.0)<0.5 &&
        fabs(b11Hud.playerViewFrame.size.width-790.0)<0.5;
    // Portrait 9:16 video stays centered at x=(1180-461)/2=359.5 instead of shifting left to 164.5:
    b11Render.frame=CGRectMake(164.5,0,461.0,820.0);
    BOOL splitPortraitCenterOK=fabs(b11Render.frame.origin.x-359.5)<0.5 && fabs(b11Render.frame.size.width-461.0)<0.5;
    // The drag reports its new viewport before moving the comment panel. Include
    // a reversal, the old portrait width and the last few points of dismissal.
    b11List.listPlayer=[HGAPadRotationPlayerFixture new];
    FQVShortVideoListVCUIComponent *pane=[FQVShortVideoListVCUIComponent new];
    pane.viewController=b11List;b11List.listPlayer.uiComponent=pane;
    HGASplitTrayFixture *tray=[[HGASplitTrayFixture alloc] initWithFrame:CGRectMake(0,744,1180,62)];
    tray.vcContext=b11List.listPlayer;[b11Hud addSubview:tray];
    SSShortVideoBaseLeftContainerView *leftMeta=[[SSShortVideoBaseLeftContainerView alloc] initWithFrame:CGRectMake(0,640,500,60)];
    leftMeta.expandedLabel=[UILabel new];[leftMeta addSubview:leftMeta.expandedLabel];
    leftMeta.hasVisibleHotComment=YES;[b11Hud addSubview:leftMeta];
    [b11Split viewWillDisappear:YES];
    BOOL dragOK=YES;
    for(NSNumber *width in @[@724,@820,@961,@884,@1148,@1176]) {
        CGFloat w=width.doubleValue,h=w*9.0/16.0;
        pane.landscapeOffsetX=1180-w;pane.nativeVideoSize=CGSizeMake(w,820);
        b11Render.frame=CGRectMake(0,(820-h)/2,w,h);
        b11Metal.frame=CGRectMake(0,0,w,h);
        dragOK &= fabs(b11Render.frame.size.width-1180)<0.5 && fabs(b11Render.frame.origin.y-78.125)<0.5 &&
            fabs(b11Metal.frame.size.width-1180)<0.5 && fabs(tray.bottomContainerViewWidth-480)<0.5 &&
            fabs(pane.videoSize.width-w)<0.5;
        b11Split.view.frame=CGRectMake(w,0,456,820);
    }
    CABasicAnimation *ghost=[CABasicAnimation animationWithKeyPath:@"opacity"];ghost.duration=0.3;
    [leftMeta.expandedLabel.layer addAnimation:ghost forKey:@"opacity"];
    [leftMeta refreshLeftContainerViewLayoutForResizing];
    Check(dragOK && leftMeta.resizeCount==1 && leftMeta.expandedLabel.alpha==0 &&
        ![leftMeta.expandedLabel.layer animationForKey:@"opacity"],
        @"interactive comment dismissal keeps the picture and episode width steady without flashing the title over the hot comment");
    leftMeta.titleHasExpanded=YES;
    [leftMeta refreshLeftContainerViewLayoutForResizing];
    Check(leftMeta.expandedLabel.alpha==1,@"explicit title expansion still uses the host control");
    pane.landscapeOffsetX=0;pane.nativeVideoSize=CGSizeMake(1180,820);
    b11Split.view.frame=CGRectMake(790,0,390,820);
    [b11Split viewWillAppear:NO];[b11Split viewDidAppear:NO];
    [tray removeFromSuperview];[leftMeta removeFromSuperview];
    // With player.fullscreen = @YES, zoomed fill stays at full 1180x820 across split:
    HGAppearanceSet(@"player.fullscreen",@YES,nil);
    b11Render.frame=CGRectMake(0,187.8125,790,444.375);
    b11Metal.frame=b11Render.bounds;
    HGAppearanceProcessView(b11Render);
    BOOL splitZoomFillOK=fabs(b11Render.frame.size.width-1180.0)<0.5 &&
        !CATransform3DIsIdentity(b11Render.layer.sublayerTransform) &&
        fabs(b11Render.layer.sublayerTransform.m11-(820.0/663.75))<0.02;
    // Also works for Episodes panel inside FQVSplitSecondaryViewController:
    SSShortVideoIntroductionTabViewController *b11SplitEp=[SSShortVideoIntroductionTabViewController new];
    [b11Split setViewControllers:@[b11SplitEp] animated:NO];
    [b11Split viewDidLayoutSubviews];
    b11Player.frame=CGRectMake(0,0,790,820);
    BOOL splitEpisodesOK=fabs(b11Player.frame.size.width-1180.0)<0.5;
    // Toggling player.landscapeSplitMovesVideo back to @YES while split is open restores 790pt split geometry:
    HGAppearanceApply(@{@"player.fullscreen":@NO,@"player.landscapeSplitMovesVideo":@YES},nil);
    [b11Canvas layoutSubviews];
    BOOL splitToggleRestoreOK=fabs(b11Wrap.frame.size.width-790.0)<0.5 &&
        fabs(b11Player.frame.size.width-790.0)<0.5 &&
        fabs(b11Render.frame.size.width-790.0)<0.5;
    Check(splitWideFullOK && splitPortraitCenterOK && splitZoomFillOK && splitEpisodesOK && splitToggleRestoreOK,
        [NSString stringWithFormat:@"disabling player.landscapeSplitMovesVideo keeps wide/portrait/fullscreen video full-width while keeping HUD at 790pt and restores cleanly on toggle (wide=%d port=%d zoom=%d ep=%d restore=%d)",
         splitWideFullOK,splitPortraitCenterOK,splitZoomFillOK,splitEpisodesOK,splitToggleRestoreOK]);
    [b11Split willMoveToParentViewController:nil];[b11Split.view removeFromSuperview];[b11Split removeFromParentViewController];
    [b11SplitBg willMoveToParentViewController:nil];[b11SplitBg.view removeFromSuperview];[b11SplitBg removeFromParentViewController];
    [b11List willMoveToParentViewController:nil];[b11List.view removeFromSuperview];[b11List removeFromParentViewController];
    b11Win.hidden=YES;b11Win.rootViewController=nil;b11Win.windowScene=nil;

    // (D) Exiting a pushed full drama closes lingering/auto-reopened Home Feed split comments while preserving manual opens:
    HGAPadSceneWindowFixture *exitWin=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    exitWin.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSTabBarController *exitTab=[SSTabBarController new];
    UINavigationController *exitNav=[[UINavigationController alloc] initWithRootViewController:exitTab];
    exitWin.rootViewController=exitNav;exitWin.hidden=NO;[exitNav loadViewIfNeeded];[exitTab loadViewIfNeeded];
    exitWin.frame=CGRectMake(0,0,1180,820);exitNav.view.frame=exitWin.bounds;exitTab.view.frame=exitWin.bounds;
    SSVideoSeriesFeedViewController *exitHomeFeed=[SSVideoSeriesFeedViewController new];
    [exitTab addChildViewController:exitHomeFeed];[exitHomeFeed loadViewIfNeeded];
    exitHomeFeed.view.frame=exitWin.bounds;[exitTab.view addSubview:exitHomeFeed.view];
    [exitHomeFeed didMoveToParentViewController:exitTab];
    FQVShortVideoListViewController *exitHomeList=[FQVShortVideoListViewController new];
    [exitHomeFeed addChildViewController:exitHomeList];[exitHomeList loadViewIfNeeded];
    exitHomeList.view.frame=exitWin.bounds;[exitHomeFeed.view addSubview:exitHomeList.view];
    [exitHomeList didMoveToParentViewController:exitHomeFeed];
    FQVSplitViewBackgroundViewController *homeSplitBg=[FQVSplitViewBackgroundViewController new];
    [exitHomeList addChildViewController:homeSplitBg];[homeSplitBg loadViewIfNeeded];
    homeSplitBg.view.frame=exitWin.bounds;[exitHomeList.view addSubview:homeSplitBg.view];
    [homeSplitBg didMoveToParentViewController:exitHomeList];
    FQCShortVideoCommentListViewController *homeCommentVC=[FQCShortVideoCommentListViewController new];
    FQVSplitSecondaryViewController *homeSplit=[[FQVSplitSecondaryViewController alloc] initWithRootViewController:homeCommentVC];
    [homeSplitBg addChildViewController:homeSplit];[homeSplit loadViewIfNeeded];[homeCommentVC loadViewIfNeeded];
    homeSplit.view.frame=CGRectMake(790,0,390,820);homeCommentVC.view.frame=CGRectMake(0,0,390,820);
    [homeSplitBg.view addSubview:homeSplit.view];[homeSplit didMoveToParentViewController:homeSplitBg];
    __block NSUInteger homeCommentCloseCount=0;
    UIButton *homeCloseBtn=[UIButton buttonWithType:UIButtonTypeCustom primaryAction:[UIAction actionWithHandler:^(__unused UIAction *a) {
        homeCommentCloseCount++;
        homeSplit.view.hidden=YES;
    }]];
    homeCloseBtn.frame=CGRectMake(16,12,34,34);
    [homeCommentVC.view addSubview:homeCloseBtn];
    // 1. Entering a pushed full drama closes lingering Home Feed split comment:
    FQVShortVideoListViewController *pushedDrama=[FQVShortVideoListViewController new];
    [exitNav pushViewController:pushedDrama animated:NO];
    [pushedDrama loadViewIfNeeded];pushedDrama.view.frame=exitWin.bounds;
    [pushedDrama viewWillAppear:NO];[pushedDrama viewDidAppear:NO];
    BOOL closedOnDramaEnter=(homeCommentCloseCount==1 && homeSplit.view.hidden);
    // 2. Host auto-reopening Home Feed comment while popping back from full drama is immediately closed:
    // Let the initial close debounce expire before popping. A busy UIKit
    // run-loop turn can outlast the entire 0.65s return guard.
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.18,false);
    [exitNav popViewControllerAnimated:NO];
    [exitNav.view layoutIfNeeded];
    [pushedDrama viewWillDisappear:NO];[pushedDrama viewDidDisappear:NO];
    homeSplit.view.hidden=NO;
    [homeSplit viewWillAppear:NO];[homeSplit viewDidAppear:NO];
    BOOL closedAutoReopenOnPop=(homeCommentCloseCount==2 && homeSplit.view.hidden);
    // 3. After return guard expires, manually opening Home Feed comments stays open:
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.73,false);
    homeSplit.view.hidden=NO;
    [homeSplit viewWillAppear:NO];[homeSplit viewDidAppear:NO];
    BOOL manualOpenPreserved=(homeCommentCloseCount==2 && !homeSplit.view.hidden);
    Check(closedOnDramaEnter && closedAutoReopenOnPop && manualOpenPreserved,
        [NSString stringWithFormat:@"entering/exiting pushed full drama closes lingering or auto-reopened Home Feed split comments while preserving manual opens (enter=%d pop=%d manual=%d closes=%lu)",
         closedOnDramaEnter,closedAutoReopenOnPop,manualOpenPreserved,(unsigned long)homeCommentCloseCount]);
    exitWin.hidden=YES;exitWin.rootViewController=nil;exitWin.windowScene=nil;
    HGAppearanceApply(savedBeta11,nil);

    // === 1.6.1beta2 regressions: full-series push/pop placeholder handoff & outer/inner rotation jumps ===
    NSDictionary *saved161b2=[HGAppearanceValues() copy];
    HGAPadSceneWindowFixture *jumpWin=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    jumpWin.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSTabBarController *jumpTab=[SSTabBarController new];
    jumpWin.rootViewController=jumpTab;jumpWin.hidden=NO;[jumpTab loadViewIfNeeded];
    jumpWin.frame=CGRectMake(0,0,1180,820);jumpTab.view.frame=jumpWin.bounds;
    [jumpTab.customTabBar removeFromSuperview];jumpTab.customTabBar=nil;
    UIView *jumpBar=[[UIView alloc] initWithFrame:CGRectMake(0,766,1180,54)];jumpBar.userInteractionEnabled=NO;
    [jumpTab.view addSubview:jumpBar];

    HGAPadRotationListFixture *jumpHomeList=[HGAPadRotationListFixture new];
    jumpHomeList.listPlayer=[HGAPadRotationPlayerFixture new];
    FQVShortVideoListVCViewControllerComponent *jumpHomeRot=[FQVShortVideoListVCViewControllerComponent new];
    jumpHomeRot.viewController=jumpHomeList;
    jumpHomeList.listPlayer.vcComponent=jumpHomeRot;
    [jumpTab addChildViewController:jumpHomeList];[jumpHomeList loadViewIfNeeded];
    jumpHomeList.view.frame=jumpWin.bounds;
    [jumpTab.view insertSubview:jumpHomeList.view belowSubview:jumpBar];
    [jumpHomeList didMoveToParentViewController:jumpTab];

    UICollectionViewFlowLayout *jumpHomeFlow=[UICollectionViewFlowLayout new];
    jumpHomeFlow.itemSize=CGSizeMake(1180,766);
    FQVCollectionView *jumpHomeFeed=[[FQVCollectionView alloc] initWithFrame:CGRectMake(0,0,1180,766) collectionViewLayout:jumpHomeFlow];
    [jumpHomeList.view addSubview:jumpHomeFeed];
    FQVShortVideoCell *jumpHomeCell=[[FQVShortVideoCell alloc] initWithFrame:CGRectMake(0,0,1180,766)];
    jumpHomeCell.contentView.frame=jumpHomeCell.bounds;[jumpHomeFeed addSubview:jumpHomeCell];
    FQVShortVideoPlayerCellView *jumpHomeCanvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:jumpHomeCell.bounds];
    [jumpHomeCell.contentView addSubview:jumpHomeCanvas];
    UIView *jumpHomeWrap=[[UIView alloc] initWithFrame:jumpHomeCanvas.bounds];
    FQVPlayer *jumpMedia=[[FQVPlayer alloc] initWithFrame:jumpHomeWrap.bounds];
    TTPlayerView *jumpRender=[[TTPlayerView alloc] initWithFrame:CGRectMake(0,35.625,1180,663.75)];
    UIView *jumpMetal=jumpRender.subviews.firstObject;
    jumpMetal.frame=jumpRender.bounds;
    [jumpMedia addSubview:jumpRender];[jumpHomeWrap addSubview:jumpMedia];[jumpHomeCanvas addSubview:jumpHomeWrap];

    // Separate mounted inner-drama window (matching pushed full-series VC without SSTabBarController ancestor):
    HGAPadSceneWindowFixture *jumpInnerWin=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    jumpInnerWin.mockSceneBounds=CGRectMake(0,0,1180,820);
    SSRootViewController *jumpInnerRoot=[SSRootViewController new];
    jumpInnerWin.rootViewController=jumpInnerRoot;jumpInnerWin.hidden=NO;[jumpInnerRoot loadViewIfNeeded];
    jumpInnerWin.frame=CGRectMake(0,0,1180,820);jumpInnerRoot.view.frame=jumpInnerWin.bounds;
    HGAPadRotationListFixture *jumpInnerDrama=[HGAPadRotationListFixture new];
    jumpInnerDrama.listPlayer=[HGAPadRotationPlayerFixture new];
    FQVShortVideoListVCViewControllerComponent *jumpInnerRot=[FQVShortVideoListVCViewControllerComponent new];
    jumpInnerRot.viewController=jumpInnerDrama;
    jumpInnerDrama.listPlayer.vcComponent=jumpInnerRot;
    [jumpInnerRoot addChildViewController:jumpInnerDrama];[jumpInnerDrama loadViewIfNeeded];
    jumpInnerDrama.view.frame=jumpInnerWin.bounds;
    [jumpInnerRoot.view addSubview:jumpInnerDrama.view];[jumpInnerDrama didMoveToParentViewController:jumpInnerRoot];
    FQVShortVideoCell *jumpInnerCell=[[FQVShortVideoCell alloc] initWithFrame:CGRectMake(0,0,1180,820)];
    jumpInnerCell.contentView.frame=jumpInnerCell.bounds;[jumpInnerDrama.view addSubview:jumpInnerCell];
    FQVShortVideoPlayerCellView *jumpInnerCanvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:jumpInnerCell.bounds];
    UIView *jumpInnerWrap=[[UIView alloc] initWithFrame:jumpInnerCanvas.bounds];
    [jumpInnerCanvas addSubview:jumpInnerWrap];[jumpInnerCell.contentView addSubview:jumpInnerCanvas];

    FQVShortVideoPlayerPlaceholderViewController *jumpPlaceholder=[FQVShortVideoPlayerPlaceholderViewController new];
    [jumpTab addChildViewController:jumpPlaceholder];[jumpPlaceholder loadViewIfNeeded];
    jumpPlaceholder.view.frame=CGRectMake(0,0,1180,820);
    [jumpTab.view addSubview:jumpPlaceholder.view];[jumpPlaceholder didMoveToParentViewController:jumpTab];

    // (1) Enter/Exit full series with player.fullscreen = OFF keeps y = 78.125pt across placeholder & cells:
    HGAppearanceApply(@{@"enabled":@YES,@"dock.enabled":@YES,@"player.fullscreen":@NO},nil);
    jumpRender.frame=CGRectMake(0,35.625,1180,663.75);
    jumpMetal.frame=jumpRender.bounds;
    BOOL homeStartCentered=fabs(jumpRender.frame.origin.y-78.125)<0.5 && fabs(jumpMetal.frame.origin.y)<0.5;
    // Borrow FQVPlayer (still 1180x766!) into 1180x820 placeholder and rewrite top-shifted frame:
    jumpPlaceholder.playerView=jumpMedia;
    [jumpPlaceholder.view addSubview:jumpMedia];
    jumpRender.frame=CGRectMake(0,36.9,1180,663.75);
    jumpMetal.frame=jumpRender.bounds;
    CGRect pushMetalInWin=[jumpMetal convertRect:jumpMetal.bounds toView:jumpWin];
    BOOL pushPlaceholderCentered=fabs(jumpRender.frame.origin.y-78.125)<0.5 &&
        fabs(jumpMetal.frame.origin.y)<0.5 && fabs(pushMetalInWin.origin.y-78.125)<0.5;
    // Adopt into pushed drama cell (1180x820):
    [jumpInnerWrap addSubview:jumpMedia];jumpMedia.frame=jumpInnerWrap.bounds;
    jumpRender.frame=CGRectMake(0,36.9,1180,663.75);
    jumpMetal.frame=jumpRender.bounds;
    BOOL innerDramaCentered=fabs(jumpRender.frame.origin.y-78.125)<0.5 && fabs(jumpMetal.frame.origin.y)<0.5;
    // Pop back through placeholder -> Home cell (1180x766):
    [jumpPlaceholder.view addSubview:jumpMedia];
    jumpRender.frame=CGRectMake(0,36.9,1180,663.75);
    jumpMetal.frame=jumpRender.bounds;
    CGRect popMetalInWin=[jumpMetal convertRect:jumpMetal.bounds toView:jumpWin];
    BOOL popPlaceholderCentered=fabs(jumpRender.frame.origin.y-78.125)<0.5 &&
        fabs(jumpMetal.frame.origin.y)<0.5 && fabs(popMetalInWin.origin.y-78.125)<0.5;
    [jumpHomeWrap addSubview:jumpMedia];jumpMedia.frame=jumpHomeWrap.bounds;
    jumpRender.frame=CGRectMake(0,35.625,1180,663.75);
    jumpMetal.frame=jumpRender.bounds;
    BOOL homeReturnCentered=fabs(jumpRender.frame.origin.y-78.125)<0.5 && fabs(jumpMetal.frame.origin.y)<0.5;

    // (2) Enter/Exit full series with player.fullscreen = ON keeps 1.2354x fill across 1180x766 placeholder & resize lag:
    HGAppearanceApply(@{@"enabled":@YES,@"dock.enabled":@YES,@"player.fullscreen":@YES},nil);
    jumpMetal.frame=jumpRender.bounds;
    HGAppearanceProcessView(jumpRender);
    CGFloat expectedZoom=820.0/663.75;
    BOOL homeStartZoomed=fabs(jumpRender.layer.sublayerTransform.m11-expectedZoom)<0.02;
    // Borrow 1180x766 FQVPlayer into 1180x820 placeholder:
    jumpMedia.frame=CGRectMake(0,0,1180,766);
    [jumpPlaceholder.view addSubview:jumpMedia];
    BOOL pushPlaceholderZoomed=fabs(jumpRender.layer.sublayerTransform.m11-expectedZoom)<0.02;
    // Adopt into inner drama with transient origin-aligned TTMetalView lag (1180x766 on 1180x663.75 render):
    [jumpInnerWrap addSubview:jumpMedia];jumpMedia.frame=jumpInnerWrap.bounds;
    jumpMetal.frame=CGRectMake(0,0,1180,766);
    HGAppearanceProcessView(jumpRender);
    BOOL innerLagZoomed=fabs(jumpRender.layer.sublayerTransform.m11-expectedZoom)<0.02;
    jumpMetal.frame=jumpRender.bounds;
    // Pop back via placeholder -> Home cell:
    [jumpPlaceholder.view addSubview:jumpMedia];
    BOOL popPlaceholderZoomed=fabs(jumpRender.layer.sublayerTransform.m11-expectedZoom)<0.02;
    [jumpHomeWrap addSubview:jumpMedia];jumpMedia.frame=jumpHomeWrap.bounds;
    BOOL homeReturnZoomed=fabs(jumpRender.layer.sublayerTransform.m11-expectedZoom)<0.02;
    Check(homeStartCentered && pushPlaceholderCentered && innerDramaCentered && popPlaceholderCentered && homeReturnCentered &&
          homeStartZoomed && pushPlaceholderZoomed && innerLagZoomed && popPlaceholderZoomed && homeReturnZoomed,
        [NSString stringWithFormat:@"entering and exiting full series keeps landscape video continuous across placeholder handoff in both centered and fullscreen modes (off=%d/%d/%d/%d/%d on=%d/%d/%d/%d/%d)",
         homeStartCentered,pushPlaceholderCentered,innerDramaCentered,popPlaceholderCentered,homeReturnCentered,
         homeStartZoomed,pushPlaceholderZoomed,innerLagZoomed,popPlaceholderZoomed,homeReturnZoomed]);

    // (2b) 1.6.1beta6 regressions: detached detailListVC viewDidLoad (window==nil),
    // FQVPlayer setPlayerViewFrame:/setContainerViewFrame:, Masonry AutoLayout
    // translatesAutoresizingMaskIntoConstraints=NO zero-collapse in PlaceholderVC,
    // and TTMetalViewNew surface support.
    HGAppearanceApply(@{@"enabled":@YES,@"dock.enabled":@YES,@"player.fullscreen":@NO},nil);
    HGAPadRotationListFixture *detachedDetail=[HGAPadRotationListFixture new];
    detachedDetail.listPlayer=[HGAPadRotationPlayerFixture new];
    FQVShortVideoListVCPlayerComponent *detachedComp=[FQVShortVideoListVCPlayerComponent new];
    detachedComp.viewController=detachedDetail;
    detachedComp.startupFrame=CGRectMake(0,38.125,1180,663.75);
    detachedComp.avoidanceResult=CGRectMake(0,38.125,1180,663.75);
    CGRect detachedInitial=[detachedComp videoPlayerViewFrameWithModel:nil sourcePlayer:nil inheritedOriginY:nil];
    CGRect detachedAvoid=[detachedComp horizontalVideoAvoidanceFrameFromDefaultFrame:CGRectMake(0,78.125,1180,663.75) model:nil];
    BOOL detachedDetailCentered=fabs(detachedInitial.origin.y-78.125)<0.5 && fabs(detachedAvoid.origin.y-78.125)<0.5;

    // Portrait detached controller must NOT be rewritten using an active landscape window:
    HGAPadRotationListFixture *detachedPortrait=[HGAPadRotationListFixture new];
    [detachedPortrait loadViewIfNeeded];
    detachedPortrait.view.frame=CGRectMake(0,0,820,1180);
    FQVShortVideoListVCPlayerComponent *detachedPortraitComp=[FQVShortVideoListVCPlayerComponent new];
    detachedPortraitComp.viewController=detachedPortrait;
    detachedPortraitComp.startupFrame=CGRectMake(0,180.0,820,461.25);
    CGRect detachedPortraitRect=[detachedPortraitComp videoPlayerViewFrameWithModel:nil sourcePlayer:nil inheritedOriginY:nil];
    BOOL detachedPortraitUntouched=fabs(detachedPortraitRect.origin.y-180.0)<0.5;

    // Detached FQVPlayer setters & TTPlayerView+TTMetalViewNew pre-mount centering:
    FQVPlayer *coldMedia=[[FQVPlayer alloc] initWithFrame:CGRectMake(0,0,1180,766)];
    TTPlayerView *coldRender=[[TTPlayerView alloc] initWithFrame:CGRectMake(0,38.125,1180,663.75)];
    for(UIView *sub in coldRender.subviews.copy)[sub removeFromSuperview];
    TTMetalViewNew *coldMetalNew=[[TTMetalViewNew alloc] initWithFrame:coldRender.bounds];
    [coldRender addSubview:coldMetalNew];
    [coldMedia addSubview:coldRender];
    coldMedia.playerViewFrame=CGRectMake(0,38.125,1180,663.75);
    coldMedia.containerViewFrame=CGRectMake(0,38.125,1180,663.75);
    coldRender.frame=CGRectMake(0,38.125,1180,663.75);
    BOOL detachedSettersCentered=fabs(coldMedia.playerViewFrame.origin.y-78.125)<0.5 &&
        fabs(coldMedia.containerViewFrame.origin.y-78.125)<0.5 &&
        fabs(coldRender.frame.origin.y-78.125)<0.5;

    // PlaceholderVC viewDidLoad/viewDidLayoutSubviews rescues Masonry translatesAutoresizingMaskIntoConstraints=NO
    // and prevents AutoLayout CGRectZero collapse while zooming TTMetalViewNew in fullscreen mode:
    FQVShortVideoPlayerPlaceholderViewController *coldPlaceholder=[FQVShortVideoPlayerPlaceholderViewController new];
    [coldPlaceholder loadViewIfNeeded];
    coldPlaceholder.view.frame=CGRectMake(0,0,1180,820);
    coldPlaceholder.playerView=coldMedia;
    coldMedia.translatesAutoresizingMaskIntoConstraints=NO;
    coldMedia.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    [coldPlaceholder.view addSubview:coldMedia];
    // Guard against AutoLayout CGRectZero write before viewDidLayoutSubviews runs:
    coldMedia.frame=CGRectZero;
    BOOL zeroCollapseBlocked=fabs(CGRectGetWidth(coldMedia.frame)-1180.0)<0.5 &&
        fabs(CGRectGetHeight(coldMedia.frame)-820.0)<0.5;
    [coldPlaceholder viewDidLayoutSubviews];
    BOOL autoresizingRestored=coldMedia.translatesAutoresizingMaskIntoConstraints &&
        fabs(CGRectGetHeight(coldMedia.frame)-820.0)<0.5 &&
        fabs(coldRender.frame.origin.y-78.125)<0.5;
    [jumpTab addChildViewController:coldPlaceholder];
    [jumpTab.view addSubview:coldPlaceholder.view];
    [coldPlaceholder didMoveToParentViewController:jumpTab];
    [coldPlaceholder viewWillAppear:NO];
    [coldPlaceholder viewDidLayoutSubviews];
    // 1.6.1beta7 regression: TTMetalViewNew inside an already-centered 16:9 TTPlayerView (1180x663.75)
    // must stay at y=0 (window y=78.125), NEVER double-shifted by +78.125pt to window y=156.25.
    coldMetalNew.frame=coldRender.bounds;
    CGRect coldMetalInWin=[coldMetalNew convertRect:coldMetalNew.bounds toView:jumpWin];
    BOOL mountedPlaceholderCentered=fabs(coldRender.frame.origin.y-78.125)<0.5 &&
        fabs(coldMetalNew.frame.origin.y)<0.5 && fabs(coldMetalInWin.origin.y-78.125)<0.5;
    HGAppearanceSet(@"player.fullscreen",@YES,nil);
    coldMetalNew.frame=coldRender.bounds;
    [coldPlaceholder viewDidLayoutSubviews];
    BOOL metalNewPlaceholderZoomed=fabs(coldRender.layer.sublayerTransform.m11-expectedZoom)<0.02;
    [coldPlaceholder willMoveToParentViewController:nil];
    [coldPlaceholder.view removeFromSuperview];
    [coldPlaceholder removeFromParentViewController];
    Check(detachedDetailCentered && detachedPortraitUntouched && detachedSettersCentered &&
          zeroCollapseBlocked && autoresizingRestored && mountedPlaceholderCentered && metalNewPlaceholderZoomed,
        [NSString stringWithFormat:@"detached detailListVC viewDidLoad, FQVPlayer frame setters, PlaceholderVC Masonry guard and TTMetalViewNew prevent push/pop jumps (detail=%d portrait=%d setters=%d zero=%d auto=%d mounted=%d metalY=%.2f winY=%.2f metalNew=%d)",
         detachedDetailCentered,detachedPortraitUntouched,detachedSettersCentered,
         zeroCollapseBlocked,autoresizingRestored,mountedPlaceholderCentered,
         coldMetalNew.frame.origin.y,coldMetalInWin.origin.y,metalNewPlaceholderZoomed]);

    // (2c) 1.6.1beta7 regressions: full-canvas TTPlayerView metal centering, clipped Home no-clip guard, and PiP isolation:
    HGAppearanceApply(@{@"enabled":@YES,@"dock.enabled":@YES,@"player.fullscreen":@NO},nil);
    FQVShortVideoPlayerPlaceholderViewController *fullCanvasPlaceholder=[FQVShortVideoPlayerPlaceholderViewController new];
    [jumpTab addChildViewController:fullCanvasPlaceholder];[fullCanvasPlaceholder loadViewIfNeeded];
    fullCanvasPlaceholder.view.frame=CGRectMake(0,0,1180,820);
    FQVPlayer *fullCanvasMedia=[[FQVPlayer alloc] initWithFrame:fullCanvasPlaceholder.view.bounds];
    TTPlayerView *fullCanvasRender=[[TTPlayerView alloc] initWithFrame:fullCanvasMedia.bounds];
    UIView *fullCanvasMetal=fullCanvasRender.subviews.firstObject;
    fullCanvasMetal.frame=CGRectMake(0,40.0,1180,663.75);
    [fullCanvasMedia addSubview:fullCanvasRender];
    fullCanvasPlaceholder.playerView=fullCanvasMedia;
    [fullCanvasPlaceholder.view addSubview:fullCanvasMedia];
    [jumpTab.view addSubview:fullCanvasPlaceholder.view];
    [fullCanvasPlaceholder didMoveToParentViewController:jumpTab];
    [fullCanvasPlaceholder viewDidLayoutSubviews];
    fullCanvasMetal.frame=CGRectMake(0,40.0,1180,663.75);
    BOOL fullCanvasMetalCentered=fabs(fullCanvasRender.frame.origin.y)<0.5 &&
        fabs(fullCanvasMetal.frame.origin.y-78.125)<0.5;
    [fullCanvasPlaceholder willMoveToParentViewController:nil];
    [fullCanvasPlaceholder.view removeFromSuperview];
    [fullCanvasPlaceholder removeFromParentViewController];

    // Clipped Home full-canvas TTPlayerView (1180x766) must stay at y=0 (not shifted +27pt)
    // and must not push a 16:10 surface past its 766pt bottom edge when clipsToBounds is YES:
    FQVPlayer *clippedMedia=[[FQVPlayer alloc] initWithFrame:jumpHomeWrap.bounds];
    TTPlayerView *clippedRender=[[TTPlayerView alloc] initWithFrame:clippedMedia.bounds];
    UIView *clippedMetal=clippedRender.subviews.firstObject;
    [clippedMedia addSubview:clippedRender];
    [jumpHomeWrap addSubview:clippedMedia];
    clippedRender.clipsToBounds=YES;
    clippedMetal.frame=CGRectMake(0,10.0,1180,737.5);
    BOOL clippedHomeNoOverflow=fabs(clippedRender.frame.origin.y)<0.5 &&
        CGRectGetMaxY(clippedMetal.frame)<=766.5 && fabs(clippedMetal.frame.origin.y-14.25)<0.5;
    [clippedMedia removeFromSuperview];

    // PiP container isolation: FQVPlayer/TTPlayerView/TTMetalView inside FQVPiPPlayerContainer are never rewritten:
    FQVPiPPlayerContainer *pipContainer=[[FQVPiPPlayerContainer alloc] initWithFrame:CGRectMake(0,0,1180,663.75)];
    FQVPlayer *pipMedia=[[FQVPlayer alloc] initWithFrame:CGRectMake(0,0,1180,663.75)];
    TTPlayerView *pipRender=[[TTPlayerView alloc] initWithFrame:CGRectMake(0,20.0,1180,663.75)];
    UIView *pipMetal=pipRender.subviews.firstObject;
    [pipMedia addSubview:pipRender];
    [pipContainer addSubview:pipMedia];
    pipMedia.playerViewFrame=CGRectMake(0,20.0,1180,663.75);
    pipMedia.containerViewFrame=CGRectMake(0,20.0,1180,663.75);
    pipRender.frame=CGRectMake(0,20.0,1180,663.75);
    pipMetal.frame=CGRectMake(0,0,1180,663.75);
    BOOL pipUntouched=fabs(pipMedia.playerViewFrame.origin.y-20.0)<0.5 &&
        fabs(pipMedia.containerViewFrame.origin.y-20.0)<0.5 &&
        fabs(pipRender.frame.origin.y-20.0)<0.5 &&
        fabs(pipMetal.frame.origin.y)<0.5;
    Check(fullCanvasMetalCentered && clippedHomeNoOverflow && pipUntouched,
        [NSString stringWithFormat:@"full-canvas metal centering, clipped Home no-clip guard, and PiP isolation hold (fullCanvas=%d noClip=%d(rendY=%.2f,metalY=%.2f,clips=%d) pip=%d)",
         fullCanvasMetalCentered,clippedHomeNoOverflow,clippedRender.frame.origin.y,clippedMetal.frame.origin.y,clippedRender.clipsToBounds,pipUntouched]);

    // (3) Inner drama & Outer Home rotation (Portrait <-> Landscape) eliminates post-settlement jumps:
    // 3a. Inner drama Portrait -> Landscape while isTransitioning=YES (player.fullscreen = OFF):
    HGAppearanceApply(@{@"enabled":@YES,@"dock.enabled":@YES,@"player.fullscreen":@NO},nil);
    [jumpInnerWrap addSubview:jumpMedia];jumpMedia.frame=CGRectMake(0,0,1180,820);
    jumpInnerRot.isTransitioning=YES;
    FQVShortVideoListVCPlayerComponent *innerPlayerComp=[FQVShortVideoListVCPlayerComponent new];
    innerPlayerComp.viewController=jumpInnerDrama;
    innerPlayerComp.avoidanceResult=CGRectMake(0,36.9,1180,663.75);
    CGRect innerRotAvoid=[innerPlayerComp horizontalVideoAvoidanceFrameFromDefaultFrame:CGRectMake(0,78.125,1180,663.75) model:nil];
    jumpRender.frame=CGRectMake(0,36.9,1180,663.75);
    BOOL innerRotCenteredImmediately=fabs(innerRotAvoid.origin.y-78.125)<0.5 && fabs(jumpRender.frame.origin.y-78.125)<0.5;
    jumpInnerRot.isTransitioning=NO;
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);

    // 3b. Rotation coordinator with non-identity targetTransform keeps player.fullscreen = ON zoomed during rotation:
    HGAppearanceSet(@"player.fullscreen",@YES,nil);
    HGPlaybackTransitionOwner *rotCoordOwner=[HGPlaybackTransitionOwner new];
    [jumpInnerDrama addChildViewController:rotCoordOwner];[rotCoordOwner loadViewIfNeeded];
    rotCoordOwner.view.frame=CGRectMake(0,0,1180,820);
    [jumpInnerDrama.view addSubview:rotCoordOwner.view];[rotCoordOwner didMoveToParentViewController:jumpInnerDrama];
    FQVShortVideoPlayerCellView *rotCoordCanvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:rotCoordOwner.view.bounds];
    TTPlayerView *rotCoordRender=[[TTPlayerView alloc] initWithFrame:CGRectMake(0,78.125,1180,663.75)];
    rotCoordRender.subviews.firstObject.frame=rotCoordRender.bounds;
    [rotCoordCanvas addSubview:rotCoordRender];[rotCoordOwner.view addSubview:rotCoordCanvas];
    HGPlaybackTransitionCoordinator *rotCoord=[HGPlaybackTransitionCoordinator new];
    rotCoord.acceptsAnimations=YES;rotCoord.containerView=rotCoordOwner.view;
    rotCoord.customTargetTransform=CGAffineTransformMakeRotation(M_PI_2);
    rotCoordOwner.fixtureTransition=rotCoord;
    Layout(rotCoordCanvas);Layout(rotCoordRender);
    BOOL rotationKeptZoomFill=fabs(rotCoordRender.layer.sublayerTransform.m11-expectedZoom)<0.02;
    rotCoordOwner.fixtureTransition=nil;[rotCoord finishCancelled:NO];
    [rotCoordOwner willMoveToParentViewController:nil];[rotCoordOwner.view removeFromSuperview];[rotCoordOwner removeFromParentViewController];

    // 3c. Outer Home feed Landscape -> Portrait while isTransitioning=YES & settlement pending:
    // Host sets wrapper & FQVPlayer to 820x1180 inside 820x1126 cell; both must reconcile immediately
    // before CFRunLoopRunInMode so TTPlayerView never lands 27pt low and jumps up 2 frames later!
    HGAppearanceSet(@"player.fullscreen",@NO,nil);
    [jumpHomeWrap addSubview:jumpMedia];
    jumpHomeRot.isTransitioning=YES;
    jumpWin.mockSceneBounds=CGRectMake(0,0,820,1180);
    jumpWin.frame=CGRectMake(0,0,820,1180);
    jumpTab.view.frame=jumpWin.bounds;
    jumpBar.frame=CGRectMake(0,1126,820,54);
    jumpHomeList.view.frame=jumpWin.bounds;
    jumpHomeFeed.frame=CGRectMake(0,0,820,1126);
    jumpHomeCell.frame=CGRectMake(0,0,820,1126);
    jumpHomeCell.contentView.frame=jumpHomeCell.bounds;
    jumpHomeCanvas.frame=jumpHomeCell.bounds;
    // Host writes full-window 820x1180 onto wrapper & FQVPlayer mid-rotation:
    jumpHomeWrap.frame=CGRectMake(0,0,820,1180);
    jumpMedia.frame=CGRectMake(0,0,820,1180);
    [jumpHomeCanvas refreshCellViewLayoutForResizing];
    BOOL outerPortraitClampedMidRotation=fabs(CGRectGetHeight(jumpHomeWrap.frame)-1126.0)<0.5 &&
        fabs(CGRectGetHeight(jumpMedia.frame)-1126.0)<0.5;
    jumpHomeRot.isTransitioning=NO;
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    Check(innerRotCenteredImmediately && rotationKeptZoomFill && outerPortraitClampedMidRotation,
        [NSString stringWithFormat:@"outer and inner rotation reconciles landscape centering, fullscreen zoom, and Home 1126pt player height during rotation without post-settlement jumps (innerOff=%d rotZoom=%d outerPort=%d)",
         innerRotCenteredImmediately,rotationKeptZoomFill,outerPortraitClampedMidRotation]);

    // === 1.6.1beta5 regression: outer Home feed landscape -> portrait avoidance jump ===
    // Reproduces 6.mp4: in outer Home feed (820x1126 cell inside 820x1180 window), a 16:9
    // horizontal video settles at y=314.67 (17.7pt above defaultFrame y=332.375) due to bottom
    // metadata avoidance. Rotating landscape -> portrait must animate directly to y=314.67
    // during isTransitioning=YES instead of landing at 332.375 and snapping up 1 frame later.
    FQVShortVideoListVCPlayerComponent *homeAvoidComp=[FQVShortVideoListVCPlayerComponent new];
    homeAvoidComp.viewController=jumpHomeList;
    jumpHomeList.listPlayer.playerComponent=homeAvoidComp;
    NSObject *homeModelA=[NSObject new];
    jumpHomeCanvas.model=homeModelA;
    // Settle portrait avoidance (y=314.67 vs centered defaultFrame y=332.375):
    jumpHomeRot.isTransitioning=NO;
    jumpRender.frame=CGRectMake(0,314.67,820,461.25);
    homeAvoidComp.avoidanceResult=CGRectMake(0,314.67,820,461.25);
    CGRect settledPortraitAvoid=[homeAvoidComp horizontalVideoAvoidanceFrameFromDefaultFrame:CGRectMake(0,332.375,820,461.25) model:homeModelA];
    BOOL portraitSettledCaptured=fabs(settledPortraitAvoid.origin.y-314.67)<0.2;
    // Rotate Portrait (820x1180) -> Landscape (1180x820):
    jumpHomeRot.isTransitioning=YES;
    jumpWin.mockSceneBounds=CGRectMake(0,0,1180,820);
    jumpWin.frame=CGRectMake(0,0,1180,820);
    jumpTab.view.frame=jumpWin.bounds;
    jumpBar.frame=CGRectMake(0,766,1180,54);
    jumpHomeList.view.frame=jumpWin.bounds;
    jumpHomeFeed.frame=CGRectMake(0,0,1180,766);
    jumpHomeCell.frame=CGRectMake(0,0,1180,766);
    jumpHomeCell.contentView.frame=jumpHomeCell.bounds;
    jumpHomeCanvas.frame=jumpHomeCell.bounds;
    jumpHomeWrap.frame=jumpHomeCanvas.bounds;
    jumpMedia.frame=jumpHomeWrap.bounds;
    jumpRender.frame=CGRectMake(0,78.125,1180,663.75);
    [jumpHomeCanvas refreshCellViewLayoutForResizing];
    jumpHomeRot.isTransitioning=NO;
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    HGAppearanceProcessController(jumpHomeList);
    // Rotate Landscape (1180x820) -> Portrait (820x1180) while isTransitioning=YES:
    homeAvoidComp.avoidanceResets=0;
    jumpHomeCanvas.avoidanceResets=0;
    jumpHomeRot.isTransitioning=YES;
    jumpWin.mockSceneBounds=CGRectMake(0,0,820,1180);
    jumpWin.frame=CGRectMake(0,0,820,1180);
    jumpTab.view.frame=jumpWin.bounds;
    jumpBar.frame=CGRectMake(0,1126,820,54);
    jumpHomeList.view.frame=jumpWin.bounds;
    jumpHomeFeed.frame=CGRectMake(0,0,820,1126);
    jumpHomeCell.frame=CGRectMake(0,0,820,1126);
    jumpHomeCell.contentView.frame=jumpHomeCell.bounds;
    jumpHomeCanvas.frame=jumpHomeCell.bounds;
    jumpHomeWrap.frame=jumpHomeCanvas.bounds;
    jumpMedia.frame=jumpHomeWrap.bounds;
    // Host returns broken y=0 avoidance during rotation: must return cached y=314.67 (not 0 or 332.375):
    homeAvoidComp.avoidanceResult=CGRectMake(0,0,820,461.25);
    CGRect rotBrokenAvoid=[homeAvoidComp horizontalVideoAvoidanceFrameFromDefaultFrame:CGRectMake(0,332.375,820,461.25) model:homeModelA];
    // Host returns un-avoided defaultFrame during rotation: must return cached y=314.67:
    homeAvoidComp.avoidanceResult=CGRectMake(0,332.375,820,461.25);
    CGRect rotDefaultAvoid=[homeAvoidComp horizontalVideoAvoidanceFrameFromDefaultFrame:CGRectMake(0,332.375,820,461.25) model:homeModelA];
    // Host queries videoPlayerViewFrameWithModel: returning defaultFrame during rotation: must return y=314.67:
    homeAvoidComp.startupFrame=CGRectMake(0,332.375,820,461.25);
    CGRect rotInitFrame=[homeAvoidComp videoPlayerViewFrameWithModel:homeModelA];
    // Host writes un-avoided defaultFrame to TTPlayerView mid-rotation: must land at y=314.67 immediately:
    jumpRender.frame=CGRectMake(0,332.375,820,461.25);
    BOOL midRotRendererAvoided=fabs(jumpRender.frame.origin.y-314.67)<0.2;
    [jumpHomeCanvas refreshCellViewLayoutForResizing];
    BOOL midRotResetCalled=(homeAvoidComp.avoidanceResets==1 && jumpHomeCanvas.avoidanceResets==1);
    // Rotation settles: post-settlement reconciliation must NOT re-reset or snap TTPlayerView:
    jumpHomeRot.isTransitioning=NO;
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    HGAppearanceProcessController(jumpHomeList);
    BOOL postSettleNoJump=fabs(jumpRender.frame.origin.y-314.67)<0.2 &&
        homeAvoidComp.avoidanceResets==1 && jumpHomeCanvas.avoidanceResets==1;
    // A separate non-avoided model (settled at centered y=332.375) must NOT inherit modelA's shift:
    NSObject *homeModelB=[NSObject new];
    jumpHomeCanvas.model=homeModelB;
    jumpRender.frame=CGRectMake(0,332.375,820,461.25);
    homeAvoidComp.avoidanceResult=CGRectMake(0,332.375,820,461.25);
    [homeAvoidComp horizontalVideoAvoidanceFrameFromDefaultFrame:CGRectMake(0,332.375,820,461.25) model:homeModelB];
    jumpHomeRot.isTransitioning=YES;
    jumpRender.frame=CGRectMake(0,332.375,820,461.25);
    BOOL nonAvoidedUntouched=fabs(jumpRender.frame.origin.y-332.375)<0.2;
    jumpHomeRot.isTransitioning=NO;
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.02,false);
    Check(portraitSettledCaptured &&
          fabs(rotBrokenAvoid.origin.y-314.67)<0.2 &&
          fabs(rotDefaultAvoid.origin.y-314.67)<0.2 &&
          fabs(rotInitFrame.origin.y-314.67)<0.2 &&
          midRotRendererAvoided && midRotResetCalled && postSettleNoJump && nonAvoidedUntouched,
        [NSString stringWithFormat:@"outer Home feed landscape->portrait rotation preserves settled horizontal avoidance during rotation with zero post-settlement snap while leaving non-avoided videos centered (cap=%d brk=%.2f def=%.2f init=%.2f rend=%d rst=%d post=%d nonAv=%d)",
         portraitSettledCaptured,rotBrokenAvoid.origin.y,rotDefaultAvoid.origin.y,rotInitFrame.origin.y,
         midRotRendererAvoided,midRotResetCalled,postSettleNoJump,nonAvoidedUntouched]);

    jumpInnerWin.hidden=YES;jumpInnerWin.rootViewController=nil;jumpInnerWin.windowScene=nil;
    jumpWin.hidden=YES;jumpWin.rootViewController=nil;jumpWin.windowScene=nil;

    // 1.8.1 iPad 7.4.9 5-video outer-feed (剧集外) vs inner-drama (剧集内) rotation regression:
    // Reproduces rotating across 5 videos in outer Home feed (SSVideoSeriesFeedViewController ->
    // FQRJXCategoryListContainerView at page index 3 "推荐" with "真人剧" index 2 hidden ->
    // page wrapper -> FQVShortVideoListViewController reserving 60pt tab bar: 820x1120 <-> 1180x760),
    // including lagging 1180x1120 portrait / 820x760 landscape intermediate frames, overflowing
    // episode capsules, <200pt short overlays, stale videoSize, and mid-rotation channel offsets.
    HGAppearanceApply(@{@"enabled":@YES,@"dock.enabled":@YES,@"player.fullscreen":@YES,
        @"player.episodeGlass":@YES,@"chrome.hideChannel.drama":@YES},nil);
    HGAPadSceneWindowFixture *rot5Win=[[HGAPadSceneWindowFixture alloc] initWithWindowScene:root.window.windowScene];
    rot5Win.mockSceneBounds=CGRectMake(0,0,820,1180);
    SSTabBarController *rot5Tab=[SSTabBarController new];
    rot5Win.rootViewController=rot5Tab;
    rot5Win.hidden=NO;
    [rot5Tab loadViewIfNeeded];
    rot5Win.frame=CGRectMake(0,0,820,1180);
    rot5Tab.view.frame=rot5Win.bounds;
    [rot5Tab.customTabBar removeFromSuperview];
    rot5Tab.customTabBar=nil;
    SSTabBar *rot5Bar=[[SSTabBar alloc] initWithFrame:CGRectMake(0,1126,820,54)];
    [rot5Tab.view addSubview:rot5Bar];
    HGAppearanceLayoutDock(rot5Bar,rot5Tab);

    SSVideoSeriesFeedViewController *rot5FeedVC=[SSVideoSeriesFeedViewController new];
    [rot5Tab addChildViewController:rot5FeedVC];
    rot5FeedVC.view.frame=CGRectMake(0,0,820,1120);
    [rot5Tab.view insertSubview:rot5FeedVC.view belowSubview:rot5Bar];
    [rot5FeedVC didMoveToParentViewController:rot5Tab];

    FQRJXCategoryListContainerView *rot5Pager=[[FQRJXCategoryListContainerView alloc] initWithFrame:CGRectMake(0,0,820,1120)];
    rot5Pager.currentIndex=3;
    UIScrollView *rot5PagerScroll=[[UIScrollView alloc] initWithFrame:rot5Pager.bounds];
    rot5PagerScroll.pagingEnabled=YES;
    rot5PagerScroll.contentSize=CGSizeMake(820*4,1120);
    rot5PagerScroll.contentOffset=CGPointMake(820*3,0);
    rot5Pager.contentScrollView=rot5PagerScroll;
    [rot5Pager addSubview:rot5PagerScroll];
    [rot5FeedVC.view addSubview:rot5Pager];

    HGAObservedHeaderFixture *rot5Header=[[HGAObservedHeaderFixture alloc] initWithFrame:CGRectMake(0,24,820,44)];
    UIView *rot5TabBox=[[UIView alloc] initWithFrame:CGRectMake(120,0,580,44)];
    rot5Header.tabContainer=rot5TabBox;[rot5Header addSubview:rot5TabBox];
    SSHGBookStoreCategoryTitleView *rot5Channels=[[SSHGBookStoreCategoryTitleView alloc] initWithFrame:rot5TabBox.bounds];
    rot5Channels.titles=@[@"关注",@"漫剧",@"真人剧",@"推荐"];
    rot5Channels.selectedIndex=3;
    rot5Channels.listContainer=rot5Pager;
    rot5Channels.contentScrollView=rot5PagerScroll;
    UICollectionViewFlowLayout *rot5ChanFlow=[UICollectionViewFlowLayout new];
    rot5ChanFlow.scrollDirection=UICollectionViewScrollDirectionHorizontal;
    UICollectionView *rot5ChanCol=[[UICollectionView alloc] initWithFrame:rot5Channels.bounds collectionViewLayout:rot5ChanFlow];
    [rot5ChanCol registerClass:SSHGBookStoreCategoryTitleCell.class forCellWithReuseIdentifier:@"channel"];
    rot5ChanCol.dataSource=rot5Channels;rot5ChanCol.delegate=rot5Channels;
    rot5Channels.collectionView=rot5ChanCol;
    [rot5Channels addSubview:rot5ChanCol];[rot5TabBox addSubview:rot5Channels];
    [rot5FeedVC.view addSubview:rot5Header];
    [rot5ChanCol reloadData];Layout(rot5ChanCol);Layout(rot5Header);

    UIView *rot5PageSlot=[[UIView alloc] initWithFrame:CGRectMake(820*3,0,820,1120)];
    [rot5PagerScroll addSubview:rot5PageSlot];
    HGAPadRotationListFixture *rot5List=[HGAPadRotationListFixture new];
    rot5List.listPlayer=[HGAPadRotationPlayerFixture new];
    FQVShortVideoListVCViewControllerComponent *rot5RotComp=[FQVShortVideoListVCViewControllerComponent new];
    rot5RotComp.viewController=rot5List;
    rot5List.listPlayer.vcComponent=rot5RotComp;
    FQVShortVideoListVCUIComponent *rot5UIComp=[FQVShortVideoListVCUIComponent new];
    rot5UIComp.viewController=rot5List;
    [rot5FeedVC addChildViewController:rot5List];
    rot5List.view.frame=rot5PageSlot.bounds;
    [rot5PageSlot addSubview:rot5List.view];
    [rot5List didMoveToParentViewController:rot5FeedVC];
    rot5Pager.validListDict=@{@3:rot5List};

    UICollectionViewFlowLayout *rot5ColFlow=[UICollectionViewFlowLayout new];
    rot5ColFlow.itemSize=CGSizeMake(820,1120);
    rot5ColFlow.minimumLineSpacing=0;
    FQVCollectionView *rot5Col=[[FQVCollectionView alloc] initWithFrame:CGRectMake(0,0,820,1120) collectionViewLayout:rot5ColFlow];
    rot5Col.pagingEnabled=YES;
    rot5Col.contentSize=CGSizeMake(820,1120*5);
    [rot5List.view addSubview:rot5Col];

    NSMutableArray<FQVShortVideoCell *> *rot5Cells=[NSMutableArray array];
    NSMutableArray<FQVShortVideoPlayerCellView *> *rot5Canvases=[NSMutableArray array];
    NSMutableArray<FQVPlayer *> *rot5Players=[NSMutableArray array];
    NSMutableArray<UIView *> *rot5ShortOverlays=[NSMutableArray array];
    NSArray<NSString *> *rot5Titles=@[
        @"观看完整短剧 · 全60集",
        @"观看完整短剧 · 全75集",
        @"观看完整短剧 · 全88集",
        @"无尽之海生存规则 · 观看完整短剧 · 全62集",
        @"别人末世我重生 · 观看完整短剧 · 全212集",
    ];
    for(NSUInteger idx=0;idx<5;idx++) {
        FQVShortVideoCell *c=[[FQVShortVideoCell alloc] initWithFrame:CGRectMake(0,1120*idx,820,1120)];
        c.contentView.frame=c.bounds;
        FQVShortVideoPlayerCellView *cv=[[FQVShortVideoPlayerCellView alloc] initWithFrame:c.bounds];
        UIView *shortOv=[[UIView alloc] initWithFrame:CGRectMake(0,0,820,64)];
        [cv addSubview:shortOv];
        FQVPlayer *pl=[[FQVPlayer alloc] initWithFrame:cv.bounds];
        [cv addSubview:pl];
        FQVShortVideoVPlayerControlView *hud=[[FQVShortVideoVPlayerControlView alloc] initWithFrame:cv.bounds];
        FQVShortVideoBaseInsertView *ins=[[FQVShortVideoBaseInsertView alloc] initWithFrame:CGRectMake(0,1040,820,62)];
        SSShortVideoBottomDistributionView *ep=[[SSShortVideoBottomDistributionView alloc] initWithFrame:ins.bounds];
        SSShortVideoDistributionContentView *epC=[[SSShortVideoDistributionContentView alloc] initWithFrame:ep.bounds];
        UILabel *epL=[[UILabel alloc] initWithFrame:CGRectMake(36,18,420,24)];
        epL.text=rot5Titles[idx];
        [epC addSubview:epL];ep.defaultContentView=epC;[ep addSubview:epC];
        [ins addSubview:ep];[hud addSubview:ins];[cv addSubview:hud];
        [c.contentView addSubview:cv];
        [rot5Col addSubview:c];
        [rot5Cells addObject:c];[rot5Canvases addObject:cv];
        [rot5Players addObject:pl];[rot5ShortOverlays addObject:shortOv];
    }

    BOOL allFiveLandscapeClean=YES,allFivePortraitClean=YES,noFalseChannelJump=YES,shortOverlaysIntact=YES;
    for(NSUInteger idx=0;idx<5;idx++) {
        // Scroll to video idx in Portrait (820x1120):
        rot5Col.contentOffset=CGPointMake(0,1120.0*idx);
        [rot5List viewDidLayoutSubviews];

        // Begin P -> L rotation (1180x820, outer feed 1180x760):
        // Simulate mid-rotation stride=1180 while contentOffset.x is still 2460 (2460/1180 = 2.08 -> hidden index 2!):
        rot5RotComp.isTransitioning=YES;
        rot5Win.mockSceneBounds=CGRectMake(0,0,1180,820);
        rot5Win.frame=CGRectMake(0,0,1180,820);
        rot5Tab.view.frame=rot5Win.bounds;
        rot5Bar.frame=CGRectMake(0,766,1180,54);
        rot5FeedVC.view.frame=CGRectMake(0,0,1180,760);
        rot5Pager.frame=CGRectMake(0,0,1180,760);
        rot5PagerScroll.frame=rot5Pager.bounds;
        // Mid-rotation: contentOffset.x still 2460 at new stride 1180 must NOT trigger hidden-channel click:
        NSUInteger repairsBefore=rot5Pager.nativeSelectionRepairs;
        Layout(rot5Header);
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.01,false);
        noFalseChannelJump &= (rot5Pager.nativeSelectionRepairs==repairsBefore);

        // Simulate 7.4.9 lagging pageSlot/listRoot stuck at portrait width 820x760 (the 360pt right black-bar bug!):
        rot5PageSlot.frame=CGRectMake(820*3,0,820,760);
        rot5List.view.frame=CGRectMake(0,0,820,760);
        rot5RotComp.isTransitioning=NO;
        HGATestDrainRotationSettlement();
        [rot5List viewDidLayoutSubviews];
        Layout(rot5Col);
        rot5UIComp.nativeVideoSize=CGSizeMake(820,1120);
        CGSize landVideoSize=rot5UIComp.videoSize;
        FQVShortVideoCell *curCell=rot5Cells[idx];
        FQVShortVideoPlayerCellView *curCanvas=rot5Canvases[idx];
        FQVPlayer *curPlayer=rot5Players[idx];
        allFiveLandscapeClean &= fabs(rot5PageSlot.frame.origin.x-1180.0*3)<0.5 &&
            fabs(CGRectGetWidth(rot5List.view.bounds)-1180.0)<0.5 &&
            fabs(CGRectGetHeight(rot5List.view.bounds)-760.0)<0.5 &&
            fabs(CGRectGetWidth(rot5Col.frame)-1180.0)<0.5 &&
            fabs(CGRectGetHeight(rot5Col.frame)-760.0)<0.5 &&
            fabs(CGRectGetWidth(curCell.frame)-1180.0)<0.5 &&
            fabs(CGRectGetHeight(curCell.frame)-760.0)<0.5 &&
            fabs(CGRectGetWidth(curCanvas.frame)-1180.0)<0.5 &&
            fabs(CGRectGetHeight(curCanvas.frame)-760.0)<0.5 &&
            fabs(CGRectGetWidth(curPlayer.frame)-1180.0)<0.5 &&
            fabs(CGRectGetHeight(curPlayer.frame)-760.0)<0.5 &&
            fabs(landVideoSize.width-1180.0)<0.5 &&
            fabs(landVideoSize.height-760.0)<0.5;
        shortOverlaysIntact &= fabs(CGRectGetHeight(rot5ShortOverlays[idx].frame)-64.0)<0.5;

        // Rotate L -> P (820x1180, outer feed 820x1120):
        // Simulate 7.4.9 lagging pageSlot/listRoot/cell stuck at 1180x1120 (the 275pt left black-bar bug on Video 5!):
        rot5RotComp.isTransitioning=YES;
        rot5Win.mockSceneBounds=CGRectMake(0,0,820,1180);
        rot5Win.frame=CGRectMake(0,0,820,1180);
        rot5Tab.view.frame=rot5Win.bounds;
        rot5Bar.frame=CGRectMake(0,1126,820,54);
        rot5FeedVC.view.frame=CGRectMake(0,0,820,1120);
        rot5Pager.frame=CGRectMake(0,0,820,1120);
        rot5PagerScroll.frame=rot5Pager.bounds;
        rot5PageSlot.frame=CGRectMake(1180*3,0,1180,1120);
        rot5List.view.frame=CGRectMake(0,0,1180,1120);
        curCell.frame=CGRectMake(0,curCell.frame.origin.y,1180,1120);
        curCanvas.frame=CGRectMake(0,0,1180,1120);
        rot5RotComp.isTransitioning=NO;
        HGATestDrainRotationSettlement();
        [rot5List viewDidLayoutSubviews];
        Layout(rot5Col);
        rot5UIComp.nativeVideoSize=CGSizeMake(1180,760);
        CGSize portVideoSize=rot5UIComp.videoSize;
        BOOL portraitClean=fabs(rot5PageSlot.frame.origin.x-820.0*3)<0.5 &&
            fabs(CGRectGetWidth(rot5List.view.bounds)-820.0)<0.5 &&
            fabs(CGRectGetHeight(rot5List.view.bounds)-1120.0)<0.5 &&
            fabs(CGRectGetWidth(rot5Col.frame)-820.0)<0.5 &&
            fabs(CGRectGetHeight(rot5Col.frame)-1120.0)<0.5 &&
            fabs(CGRectGetWidth(curCell.frame)-820.0)<0.5 &&
            fabs(CGRectGetHeight(curCell.frame)-1120.0)<0.5 &&
            fabs(CGRectGetWidth(curCanvas.frame)-820.0)<0.5 &&
            fabs(CGRectGetHeight(curCanvas.frame)-1120.0)<0.5 &&
            fabs(CGRectGetWidth(curPlayer.frame)-820.0)<0.5 &&
            fabs(CGRectGetHeight(curPlayer.frame)-1120.0)<0.5 &&
            fabs(portVideoSize.width-820.0)<0.5 &&
            fabs(portVideoSize.height-1120.0)<0.5;
        if(!portraitClean)NSLog(@"Portrait %lu slot %@ root %@ list %@ cell %@ canvas %@ player %@ video %@",
            (unsigned long)idx,NSStringFromCGRect(rot5PageSlot.frame),NSStringFromCGRect(rot5List.view.frame),
            NSStringFromCGRect(rot5Col.frame),NSStringFromCGRect(curCell.frame),NSStringFromCGRect(curCanvas.frame),
            NSStringFromCGRect(curPlayer.frame),NSStringFromCGSize(portVideoSize));
        allFivePortraitClean &= portraitClean;
        shortOverlaysIntact &= fabs(CGRectGetHeight(rot5ShortOverlays[idx].frame)-64.0)<0.5;
    }

    // Also verify out-of-bounds lazy contentSize on FQRJXCategoryListContainerView never scrolls past contentSize:
    FQRJXCategoryListContainerView *lazyPager=[[FQRJXCategoryListContainerView alloc] initWithFrame:CGRectMake(0,0,1180,760)];
    lazyPager.currentIndex=2;
    UIScrollView *lazyScroll=[[UIScrollView alloc] initWithFrame:lazyPager.bounds];
    lazyScroll.pagingEnabled=YES;
    lazyScroll.contentSize=CGSizeMake(1180,760);
    lazyScroll.contentOffset=CGPointZero;
    lazyPager.contentScrollView=lazyScroll;
    [lazyPager addSubview:lazyScroll];
    SSVideoSeriesFeedViewController *lazyFeedVC=[SSVideoSeriesFeedViewController new];
    [rot5Tab addChildViewController:lazyFeedVC];
    lazyFeedVC.view.frame=CGRectMake(0,0,1180,760);
    [lazyFeedVC.view addSubview:lazyPager];
    [rot5Tab.view addSubview:lazyFeedVC.view];
    [lazyFeedVC didMoveToParentViewController:rot5Tab];
    HGAppearanceProcessController(lazyFeedVC);
    BOOL clampedLazyPager=fabs(lazyScroll.contentOffset.x)<0.5;

    [lazyFeedVC willMoveToParentViewController:nil];[lazyFeedVC.view removeFromSuperview];[lazyFeedVC removeFromParentViewController];
    [rot5List willMoveToParentViewController:nil];[rot5List.view removeFromSuperview];[rot5List removeFromParentViewController];
    [rot5FeedVC willMoveToParentViewController:nil];[rot5FeedVC.view removeFromSuperview];[rot5FeedVC removeFromParentViewController];
    rot5Win.hidden=YES;rot5Win.rootViewController=nil;rot5Win.windowScene=nil;
    Check(allFiveLandscapeClean && allFivePortraitClean && noFalseChannelJump && shortOverlaysIntact && clampedLazyPager,
        [NSString stringWithFormat:@"iPad 7.4.9 outer-feed 5-video rotation reconciles portrait 820x1120 and landscape 1180x760 without black borders, preserves pager origin and <200pt overlays, and suppresses mid-rotation hidden-channel jumps (land=%d port=%d ch=%d ov=%d lazy=%d)",
         allFiveLandscapeClean,allFivePortraitClean,noFalseChannelJump,shortOverlaysIntact,clampedLazyPager]);

    HGAppearanceApply(saved161b2,nil);
}
