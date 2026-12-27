// Space the measured native rail and episode entry above the visible dock.
// The 7.4.3.33 feed uses VPlayerOutterMultiSeriesControlView, not the legacy
// ShortVideoControlView. Keep the playback canvas, native page stride and all
// control sizes intact; only bounded HUD positions belong to this adapter.
@interface HGABottomPosition : NSObject
@property(nonatomic,weak) UIView *view;
@property(nonatomic,weak) UIView *parent;
@property(nonatomic) CGPoint source;
@property(nonatomic) CGPoint applied;
@property(nonatomic) BOOL owned;
@end
@implementation HGABottomPosition @end
@interface HGABottomLayoutState : NSObject
@property(nonatomic,strong) HGABottomPosition *entry;
@property(nonatomic,strong) HGABottomPosition *info;
@property(nonatomic,strong) HGABottomPosition *progress;
@property(nonatomic,strong) NSArray<HGABottomPosition *> *groups;
@property(nonatomic) CGFloat lastLift;
@property(nonatomic) CGFloat lastProgressLift;
@property(nonatomic) CGFloat measuredDockLift;
@property(nonatomic,weak) UIWindow *resumeWindow;
@property(nonatomic) CGSize resumeSize;
- (CGFloat)dockLiftForOverlap:(CGFloat)overlap resuming:(BOOL)resuming movingSideways:(BOOL)moving;
@end
@implementation HGABottomLayoutState
- (CGFloat)dockLiftForOverlap:(CGFloat)overlap resuming:(BOOL)resuming movingSideways:(BOOL)moving {
    if(!isnan(overlap)) {
        CGFloat lift=isfinite(overlap) && overlap>0 && overlap<=64 ? overlap : 0;
        self.measuredDockLift=lift;
        return lift;
    }
    if(resuming)return self.measuredDockLift;
    return moving ? self.lastProgressLift : 0;
}
@end
static char HGABottomLayoutKey;

static NSArray<NSString *> *HGABottomControlClasses(void) {
    // Exact observed host identities; do not hook their common UIKit base.
    // Feed type 3 uses the inner multi-series control, a sibling of the
    // outer control responsible for home playback.
    static NSArray *classes;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        classes=@[@"FQVShortVideoDerivativeVideoControlView",@"FQVShortVideoControlView",
            @"FQVShortVideoVPlayerMultiSeriesControlView",@"FQVShortVideoVPlayerOutterMultiSeriesControlView"];
    });
    return classes;
}
static BOOL HGABottomViewIsC(UIView *view,const char *name,Class *cache) {
    if(!view)return NO;
    Class cls=*cache;
    if(!cls){cls=objc_lookUpClass(name);*cache=cls;}
    return cls && [view isKindOfClass:cls];
}
static BOOL HGAIsBottomControl(UIView *view) {
    if(!view)return NO;
    static Class c0,c1,c2,c3;
    return HGABottomViewIsC(view,"FQVShortVideoVPlayerOutterMultiSeriesControlView",&c0) ||
        HGABottomViewIsC(view,"FQVShortVideoDerivativeVideoControlView",&c1) ||
        HGABottomViewIsC(view,"FQVShortVideoVPlayerMultiSeriesControlView",&c2) ||
        HGABottomViewIsC(view,"FQVShortVideoControlView",&c3);
}
static UIView *HGABottomControlForView(UIView *view) {
    for(NSUInteger depth=0;view && depth<12;depth++,view=view.superview)
        if(HGAIsBottomControl(view))return view;
    return nil;
}
static void HGABeginBottomTransaction(BOOL *opened) {
    if(!opened || *opened)return;
    *opened=YES;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
}
static void HGARestoreBottomPositionInTransaction(HGABottomPosition *position,BOOL *opened) {
    UIView *view=position.view;
    BOOL owned=position.owned && view.superview==position.parent &&
        CGPointEqualToPoint(view.center,position.applied);
    CGPoint source=position.source;
    position.owned=NO;position.parent=nil;
    if(owned && !CGPointEqualToPoint(view.center,source)) {
        HGABeginBottomTransaction(opened);
        view.center=source;
    }
}
static void HGARestoreBottomPosition(HGABottomPosition *position) {
    HGARestoreBottomPositionInTransaction(position,NULL);
}
static void HGARestoreBottomState(HGABottomLayoutState *state) {
    if(!state)return;
    BOOL tx=NO;
    HGARestoreBottomPositionInTransaction(state.entry,&tx);
    HGARestoreBottomPositionInTransaction(state.info,&tx);
    HGARestoreBottomPositionInTransaction(state.progress,&tx);
    for(HGABottomPosition *position in state.groups)HGARestoreBottomPositionInTransaction(position,&tx);
    if(tx)[CATransaction commit];
    state.groups=nil;state.lastLift=0;state.lastProgressLift=0;
    state.measuredDockLift=0;state.resumeWindow=nil;
}
// Before the drawer starts moving the feed, give back only centers still
// owned by this adapter. The host may already have laid out a reused cell.
static void HGARelinquishBottomLayout(UIView *view) {
    HGABottomLayoutState *state = objc_getAssociatedObject(view, &HGABottomLayoutKey);
    if (state) HGARestoreBottomState(state);
}
static void HGARestoreBottomLayoutForView(UIView *view) {
    UIView *control=HGABottomControlForView(view);
    HGARestoreBottomState(objc_getAssociatedObject(control,&HGABottomLayoutKey));
}
static HGABottomPosition *HGABottomPositionForView(HGABottomPosition *old,UIView *view) {
    if(old.view!=view || (old.owned && old.parent!=view.superview)) {
        HGARestoreBottomPosition(old);old=nil;
    }
    if(!view)return nil;
    if(!old){old=[HGABottomPosition new];old.view=view;}
    if(!old.owned || !CGPointEqualToPoint(view.center,old.applied)) {
        // A later native frame/center update becomes the new layout baseline.
        old.source=view.center;old.owned=NO;
    }
    return old;
}
static CGRect HGABottomNativeRect(UIView *view,UIView *control,HGABottomPosition *position) {
    CGRect rect=[view convertRect:view.bounds toView:control];
    if(position.owned && CGPointEqualToPoint(view.center,position.applied)) {
        rect.origin.x+=position.source.x-position.applied.x;
        rect.origin.y+=position.source.y-position.applied.y;
    }
    return rect;
}
static void HGAApplyBottomPositionInTransaction(HGABottomPosition *position,CGFloat lift,BOOL *opened) {
    UIView *view=position.view;
    if(!view)return;
    if(fabs(lift)<0.01){HGARestoreBottomPositionInTransaction(position,opened);return;}
    CGPoint next=CGPointMake(position.source.x,position.source.y-lift);
    position.applied=next;position.parent=view.superview;position.owned=YES;
    if(!CGPointEqualToPoint(view.center,next)) {
        HGABeginBottomTransaction(opened);
        view.center=next;
    }
}
static BOOL HGABottomHasCustomGeometry(void) {
    for(NSString *role in @[@"episodes",@"progress",@"info"]) {
        NSString *prefix=[@"layout." stringByAppendingString:role];
        if(fabs(HGAppearanceNumber([prefix stringByAppendingString:@".x"]))>0.01 ||
            fabs(HGAppearanceNumber([prefix stringByAppendingString:@".y"]))>0.01 ||
            fabs(HGAppearanceNumber([prefix stringByAppendingString:@".scale"])-1)>0.01)return YES;
    }
    return NO;
}
static void HGASetFeedRailDrawing(CALayer *layer,CATransform3D transform) {
    if(CATransform3DEqualToTransform(layer.sublayerTransform,transform))return;
    [CATransaction begin];[CATransaction setDisableActions:YES];
    layer.sublayerTransform=transform;
    [CATransaction commit];
}
static void HGARestoreFeedRailDrawing(UIView *progress) {
    HGAViewState *state=HGAState(progress,NO);
    if(!state.matchesEpisodeRail)return;
    state.matchesEpisodeRail=NO;
    CALayer *layer=progress.layer;
    if(CATransform3DEqualToTransform(layer.sublayerTransform,CATransform3DMakeAffineTransform(state.railDrawingTransform)))
        HGASetFeedRailDrawing(layer,CATransform3DIdentity);
}
static UIView *HGAFeedRailBackground(UIView *progress) {
    UIView *rail=HGALazyControlSubview(progress,"_customizedProgressBarBackgroundView","customizedProgressBarBackgroundView");
    if(!HGAVisible(rail))rail=HGALazyControlSubview(progress,"_progressBarBackgroundView","progressBarBackgroundView");
    return rail.superview==progress && HGAVisible(rail) ? rail : nil;
}
// The host sizes the native rail from the progress owner's frame.width - 32
// whenever a press changes its style. Fit its drawing subtree so that each
// native layout and the HUD's pan recognizer still receive native coordinates.
static void HGAUpdateFeedProgressWidth(UIView *view) {
    BOOL isProgress=[view isKindOfClass:objc_lookUpClass("FQVShortVideoProgressView")];
    UIView *control=HGABottomControlForView(view);
    if(!control) {
        for(UIView *node=view.superview;node && node!=view.window;node=node.superview)
            if([node isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerControlView")]) {control=node;break;}
    }
    UIView *progress=isProgress ? view : HGALazyControlSubview(control,"_progressContainer","progressContainer");
    if(!progress)return;
    if(HGAProgressInCleanScrub(progress)) {
        HGARestoreFeedRailDrawing(progress);
        return;
    }
    BOOL enabled=HGAppearanceEnabled() && progress.window;
    CGFloat x=enabled ? HGAppearanceNumber(@"layout.progress.x") : 0;
    CGFloat y=enabled ? HGAppearanceNumber(@"layout.progress.y") : 0;
    CGFloat scale=enabled ? HGAppearanceNumber(@"layout.progress.scale") : 1;
    HGAViewState *state=HGAState(progress,NO);
    CGAffineTransform base=(state.geometry && CGAffineTransformEqualToTransform(progress.transform,state.appliedTransform))
        ? state.sourceTransform : progress.transform;
    CATransform3D drawing=progress.layer.sublayerTransform;
    BOOL available=CATransform3DIsIdentity(drawing) || (state.matchesEpisodeRail &&
        CATransform3DEqualToTransform(drawing,CATransform3DMakeAffineTransform(state.railDrawingTransform)));
    CGSize winSize=progress.window.bounds.size;
    BOOL canMatchFeedCapsule=winSize.height>winSize.width || MIN(winSize.width,winSize.height)>=600.0;
    if(enabled && available && canMatchFeedCapsule &&
        base.a>0 && base.b==0 && base.c==0) {
        UIView *wrapper=HGALazyControlSubview(control,"_insertAboveProgressView","insertAboveProgressView");
        UIView *entry=nil;
        for(UIView *child in wrapper.subviews) {
            if(![HGARole(child) isEqual:@"episodes"] || !HGAVisible(child))continue;
            if(entry){entry=nil;break;}
            entry=child;
        }
        UIView *rail=HGAFeedRailBackground(progress);
        if(rail && CGRectGetWidth(rail.frame)>1) {
            CGRect capsule=CGRectNull;
            if(entry) {
                capsule=[entry convertRect:HGAEpisodeGlassFrame(entry) toView:progress];
            } else if(MIN(winSize.width,winSize.height)>=600.0 && HGABottomControlForView(progress)!=nil) {
                CGRect visibleDock=HGADockRectInView(progress);
                if(!CGRectIsNull(visibleDock) && !CGRectIsEmpty(visibleDock)) {
                    CGRect dockWin=HGAExpandedCapsuleInWindow(progress.window);
                    CGRect cand=(!CGRectIsNull(dockWin) && !CGRectIsEmpty(dockWin)) ?
                        [progress convertRect:dockWin toView:progress] : visibleDock;
                    if(CGRectGetWidth(cand)>=160.0 && CGRectGetWidth(cand)<CGRectGetWidth(progress.bounds)-48.0)
                        capsule=cand;
                }
            }
            if(!CGRectIsNull(capsule) && CGRectGetWidth(capsule)>1) {
                HGASetGeometryXY(progress,0,y,1,scale);
                CGRect track=rail.frame;
                CGFloat scaleX=CGRectGetWidth(capsule)/CGRectGetWidth(track);
                CGFloat anchor=CGRectGetMinX(progress.bounds)+progress.layer.anchorPoint.x*CGRectGetWidth(progress.bounds);
                CGFloat shift=CGRectGetMidX(capsule)-anchor-(CGRectGetMidX(track)-anchor)*scaleX;
                CGAffineTransform fit=CGAffineTransformMake(scaleX,0,0,1,shift,0);
                state=HGAState(progress,YES);
                state.matchesEpisodeRail=YES;state.railDrawingTransform=fit;
                HGASetFeedRailDrawing(progress.layer,CATransform3DMakeAffineTransform(fit));
                return;
            }
        }
    }
    HGARestoreFeedRailDrawing(progress);
    HGASetGeometry(progress,x,y,scale);
}
static BOOL HGABottomNativeCoordinates(UIView *view,UIView *control) {
    for(NSUInteger depth=0;view && depth<12;depth++,view=view.superview) {
        if(view==control)return YES;
        if(!CGAffineTransformIsIdentity(view.transform))return NO;
    }
    return NO;
}
static char HGDeferredHUDsKey, HGCategoryFeedsKey;

static NSHashTable *HGADeferredViews(id owner, const void *key) {
    NSHashTable *views = objc_getAssociatedObject(owner, key);
    if (!views) {
        views = [NSHashTable weakObjectsHashTable];
        objc_setAssociatedObject(owner, key, views, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    return views;
}

static void HGARegisterCategoryFeed(UIScrollView *feed) {
    static Class pagerCls;
    for (UIView *node = feed.superview; node; node = node.superview) {
        if (HGABottomViewIsC(node, "FQRJXCategoryListContainerView", &pagerCls)) {
            [HGADeferredViews(node, &HGCategoryFeedsKey) addObject:feed];
            break;
        }
    }
}

static char HGCategoryScrollBucketKey;
static void HGAReconcileCategoryEpisodes(UIView *pager) {
    if (!NSThread.isMainThread || !pager.window || !HGAppearanceEnabled() ||
        HGFeedSidebarOwnsLayout(pager.window)) return;
    UIWindow *window = pager.window;
    for (UIView *view in HGAManaged.allObjects) {
        if (view.window != window || CGRectIsEmpty(view.bounds)) continue;
        if (![HGARole(view) isEqual:@"episodes"] || ![view isDescendantOfView:pager]) continue;
        CGRect inWindow = [view convertRect:view.bounds toView:window];
        if (CGRectIsEmpty(CGRectIntersection(inWindow, window.bounds))) continue;
        if (HGAApplying) HGAUpdateBottomLayoutForView(view);
        else HGAppearanceProcessView(view);
    }
}

static BOOL HGAIsFullWindowCategoryPager(UIView *pager) {
    UIWindow *window = pager.window;
    if (!window) return NO;
    CGRect rect = [pager convertRect:pager.bounds toView:window];
    CGRect bounds = window.bounds;
    CGFloat bottomGap = CGRectGetMaxY(bounds) - CGRectGetMaxY(rect);
    BOOL hasVideoFeed = [(NSHashTable *)objc_getAssociatedObject(pager, &HGCategoryFeedsKey) count] > 0;
    return fabs(CGRectGetMinX(rect) - CGRectGetMinX(bounds)) <= 1.0 &&
        fabs(CGRectGetMaxX(rect) - CGRectGetMaxX(bounds)) <= 1.0 &&
        fabs(CGRectGetMinY(rect) - CGRectGetMinY(bounds)) <= 1.0 &&
        (fabs(bottomGap) <= 1.0 || (hasVideoFeed && bottomGap >= -1.0 && bottomGap <= 120.0));
}

static void HGACategoryPagerDidScroll(UIView *pager, UIScrollView *scroll) {
    if (!NSThread.isMainThread || !pager.window || !HGAppearanceEnabled() ||
        HGFeedSidebarOwnsLayout(pager.window) || !HGAIsFullWindowCategoryPager(pager)) return;
    if (![scroll isKindOfClass:UIScrollView.class]) return;
    CGFloat width = CGRectGetWidth(scroll.bounds);
    if (width < 1.0) return;
    CGFloat offsetX = scroll.contentOffset.x;
    NSInteger page = (NSInteger)floor(offsetX / width);
    BOOL split = fabs(offsetX - round(offsetX / width) * width) > 0.75;
    NSInteger bucket = (page << 1) | (split ? 1 : 0);
    NSNumber *previous = objc_getAssociatedObject(pager, &HGCategoryScrollBucketKey);
    if (previous && previous.integerValue == bucket) return;
    objc_setAssociatedObject(pager, &HGCategoryScrollBucketKey, @(bucket), OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    HGRefreshVideoBackdropForCategoryPager(pager);
    HGAReconcileCategoryEpisodes(pager);
}

static void HGAResumeCategoryFeeds(UIView *pager) {
    if (!NSThread.isMainThread || !HGAIsFullWindowCategoryPager(pager)) return;
    objc_setAssociatedObject(pager, &HGCategoryScrollBucketKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    HGRefreshVideoBackdropForCategoryPager(pager);
    HGAReconcileCategoryEpisodes(pager);
    NSHashTable *feeds = objc_getAssociatedObject(pager, &HGCategoryFeedsKey);
    for (UIScrollView *feed in feeds.allObjects) {
        if (![feed isDescendantOfView:pager]) [feeds removeObject:feed];
        else HGScheduleFeedLayoutRefresh(feed);
    }
}

// A horizontal channel pager can carry the entire video feed, so its canvas
// and its vertical collection move together. Compare both coordinate spaces.
static BOOL HGABottomCanvasIsCurrent(UIView *control, UIScrollView **nativeFeed, CGFloat *pageOffset,
    BOOL *movingSideways) {
    UIView *canvas = HGAPlayerCanvas(control);
    UIWindow *window = control.window;
    if (!canvas || !window) return NO;
    UIScrollView *feed = nil;
    BOOL verticalScroll = NO, outerScroll = NO, horizontalScroll = NO;
    for (UIView *node = canvas.superview; node && node != window; node = node.superview) {
        if (![node isKindOfClass:UIScrollView.class]) continue;
        UIScrollView *scroll = (UIScrollView *)node;
        BOOL scrolling = scroll.tracking || scroll.dragging || scroll.decelerating;
        static Class feedCls;
        if (!feed && HGABottomViewIsC(scroll, "FQVCollectionView", &feedCls)) {
            feed = scroll;
            verticalScroll = scrolling;
        } else if (scrolling) {
            outerScroll = YES;
            horizontalScroll |= scroll.contentSize.width > scroll.bounds.size.width + 1;
        }
    }
    if(nativeFeed)*nativeFeed=feed;
    if (!CGAffineTransformEqualToTransform(canvas.transform, CGAffineTransformMakeTranslation(canvas.transform.tx, 0)) ||
        !HGABottomNativeCoordinates(control, canvas)) return NO;
    CGRect viewport = feed ? [feed convertRect:feed.bounds toView:window] : window.bounds;
    CGRect rect = [canvas convertRect:canvas.bounds toView:window];
    if (CGRectIsEmpty(rect)) return NO;
    BOOL aligned = fabs(CGRectGetMinX(rect) - CGRectGetMinX(viewport)) <= 1 &&
        fabs(CGRectGetMidX(viewport) - CGRectGetMidX(window.bounds)) <= 1;
    BOOL settledVertically = !verticalScroll && fabs(CGRectGetMinY(rect) - CGRectGetMinY(viewport)) <= 1;
    if (movingSideways) *movingSideways = (!aligned || horizontalScroll) && settledVertically &&
        !CGRectIsEmpty(CGRectIntersection(rect, window.bounds));
    if (pageOffset && feed && aligned && !outerScroll && !CGRectIsEmpty(CGRectIntersection(rect, viewport)))
        *pageOffset = CGRectGetMinY(rect) - CGRectGetMinY(viewport);
    return aligned && settledVertically && !outerScroll;
}

// A preloaded cell may not lay out again until the end of deceleration.
static void HGAResumeEnteringHUDs(UIScrollView *feed) {
    NSHashTable *pending=objc_getAssociatedObject(feed,&HGDeferredHUDsKey);
    if(!pending.count || HGAApplying || !HGAUsesPhoneLayout(feed) || HGFeedSidebarOwnsLayout(feed.window))return;
    for(UIView *control in pending.allObjects) {
        UIScrollView *owner=nil;
        CGFloat offset=NAN;
        HGABottomCanvasIsCurrent(control,&owner,&offset,NULL);
        if(owner!=feed || isfinite(offset))[pending removeObject:control];
        if(owner==feed && isfinite(offset))[control setNeedsLayout];
    }
}
static void HGAResumeSettledHUDs(UIScrollView *feed) {
    NSHashTable *pending=objc_getAssociatedObject(feed,&HGDeferredHUDsKey);
    for(UIView *control in pending.allObjects) {
        UIScrollView *owner=nil;
        BOOL current=HGABottomCanvasIsCurrent(control,&owner,NULL,NULL);
        if(owner!=feed || current)[pending removeObject:control];
        if(owner==feed && current)[control setNeedsLayout];
    }
    Class cellClass = objc_lookUpClass("FQVShortVideoPlayerCellView");
    Class hudClass = objc_lookUpClass("FQVShortVideoVPlayerControlView");
    if (cellClass && hudClass && !HGAApplying) {
        for (UIView *sub in feed.subviews) {
            if (![sub isKindOfClass:UICollectionViewCell.class] || sub.hidden) continue;
            for (UIView *canvas in ((UICollectionViewCell *)sub).contentView.subviews) {
                if (![canvas isKindOfClass:cellClass] || canvas.hidden) continue;
                for (UIView *child in canvas.subviews)
                    if ([child isKindOfClass:hudClass] && child.window) HGAApplyPlaybackButton(child);
            }
        }
    }
}
static HGABottomPosition *HGABottomGroupPosition(HGABottomLayoutState *state,UIView *view) {
    for(HGABottomPosition *old in state.groups)
        if(old.view==view)return HGABottomPositionForView(old,view);
    return HGABottomPositionForView(nil,view);
}

// The derivative feed's share button already ends at the bottom of the AI
// row. Bring the avatar down using only spare gaps above Share, preserving
// button sizes, order, touch targets and the clearance above the collection.
static void HGADropDerivativeAvatar(HGABottomLayoutState *state,UIView *rail,CGFloat drop,
    NSMutableArray<HGABottomPosition *> *next,BOOL *opened) {
    NSMutableArray<HGABottomPosition *> *items=[NSMutableArray array];
    for(UIView *child in rail.subviews) {
        if(!HGAVisible(child))continue;
        NSString *role=HGARole(child);
        if(![role isEqual:@"avatar"] && !HGAIsRightRailAction(role))return;
        CGAffineTransform transform=child.transform;
        transform.tx=0; // The safe trailing edge may already shift the icons horizontally.
        if(!CGAffineTransformIsIdentity(transform))return;
        [items addObject:HGABottomGroupPosition(state,child)];
    }
    [items sortUsingComparator:^NSComparisonResult(HGABottomPosition *a,HGABottomPosition *b) {
        return a.source.y<b.source.y ? NSOrderedAscending :
            a.source.y>b.source.y ? NSOrderedDescending : NSOrderedSame;
    }];
    if(![HGARole(items.firstObject.view) isEqual:@"avatar"] ||
       ![HGARole(items.lastObject.view) isEqual:@"share"])return;
    CGFloat spare=0;
    for(NSUInteger i=1;i<items.count;i++) {
        CGRect upper=HGABottomNativeRect(items[i-1].view,rail,items[i-1]);
        CGRect lower=HGABottomNativeRect(items[i].view,rail,items[i]);
        spare+=MAX(0,CGRectGetMinY(lower)-CGRectGetMaxY(upper)-4);
    }
    if(spare<=0)return;
    CGFloat fraction=MIN(1,drop/spare);
    for(NSUInteger i=1;i<items.count;i++) {
        HGABottomPosition *item=items[i-1];
        CGRect upper=HGABottomNativeRect(item.view,rail,item);
        CGRect lower=HGABottomNativeRect(items[i].view,rail,items[i]);
        [next addObject:item];
        HGAApplyBottomPositionInTransaction(item,-round(spare*fraction),opened);
        spare-=MAX(0,CGRectGetMinY(lower)-CGRectGetMaxY(upper)-4);
    }
}

static void HGAUpdateBottomInfoGroups(HGABottomLayoutState *state,UIView *info,
    UIView *control,CGRect entryRect,CGFloat lift,BOOL *opened) {
    // OutterSeriesInfoView spans almost the whole player and also owns VIP /
    // payment overlays. Leave that owner in place; move only its known bottom
    // metadata/action children, preserving their spacing with the episode row.
    if(!info) {
        for(HGABottomPosition *old in state.groups)HGARestoreBottomPositionInTransaction(old,opened);
        state.groups=nil;
        return;
    }
    static Class rightCls,aboveCls,leftCls,insertCls,derivativeLeftCls,derivativeInfoCls;
    BOOL derivative=HGABottomViewIsC(info,"SSShortVideoDerivateInfoView",&derivativeInfoCls);
    UIView *rail=nil;
    NSMutableArray<HGABottomPosition *> *next=[NSMutableArray arrayWithCapacity:4];
    for(UIView *child in info.subviews) {
        if(derivative && HGABottomViewIsC(child,"SSShortVideoRightInteractionView",&rightCls)) {
            if(HGAVisible(child))rail=child;
            continue;
        }
        BOOL known=HGABottomViewIsC(child,"SSShortVideoRightInteractionView",&rightCls) ||
            HGABottomViewIsC(child,"SSShortVideoDerivateLeftContainerView",&derivativeLeftCls) ||
            HGABottomViewIsC(child,"SSShortVideoAboveLeftContainerView",&aboveCls) ||
            HGABottomViewIsC(child,"SSShortVideoOutterSeriesLeftContainerView",&leftCls) ||
            (HGABottomViewIsC(child,"FQVShortVideoBaseInsertView",&insertCls) && child.subviews.count==1);
        if(!known || !HGAVisible(child) || !HGABottomNativeCoordinates(child,control))continue;
        HGABottomPosition *position=HGABottomGroupPosition(state,child);
        CGRect rect=HGABottomNativeRect(child,control,position);
        if(CGRectIsEmpty(rect) || CGRectGetMinY(rect)<control.bounds.size.height*0.20 ||
            CGRectGetMaxY(rect)>CGRectGetMinY(entryRect)+2 ||
            CGRectGetMaxY(rect)<CGRectGetMinY(entryRect)-180)continue;
        [next addObject:position];
    }
    // The hidden author row is a sibling of the title/tags/hot comment.
    // Measure native positions so a second layout cannot consume the gap again.
    CGFloat drop=0;
    if(HGAUsesPhoneLayout(info) && (HGAppearanceFlag(@"player.hideAIFictionNotice") ||
        HGAppearanceFlag(@"layout.notice.hidden"))) {
        for(HGABottomPosition *position in next) {
            if(!HGABottomViewIsC(position.view,"SSShortVideoOutterSeriesLeftContainerView",&leftCls) &&
               !HGABottomViewIsC(position.view,"SSShortVideoDerivateLeftContainerView",&derivativeLeftCls))continue;
            CGRect left=HGABottomNativeRect(position.view,control,position);
            for(UIView *row in info.subviews) {
                if(!HGABottomViewIsC(row,"FQVShortVideoBaseInsertView",&insertCls) ||
                   row.subviews.count!=1 || !(row.hidden || row.subviews.firstObject.hidden))continue;
                if(derivative && !HGAState(row,NO).visibility && !HGAState(row.subviews.firstObject,NO).visibility &&
                   ![HGARole(row.subviews.firstObject) isEqual:@"notice"])continue;
                CGRect slot=[row convertRect:row.bounds toView:control];
                CGFloat height=CGRectGetHeight(slot);
                if(height<1 || height>44 || fabs(CGRectGetMinX(slot)-CGRectGetMinX(left))>2 ||
                   fabs(CGRectGetWidth(slot)-CGRectGetWidth(left))>2 ||
                   CGRectGetMinY(slot)<CGRectGetMaxY(left)-2 || CGRectGetMaxY(slot)>CGRectGetMinY(entryRect)+2)continue;
                drop=MIN(height,MAX(0,CGRectGetMinY(entryRect)-CGRectGetMaxY(left)-12));
                break;
            }
        }
    }
    for(HGABottomPosition *position in next) {
        BOOL leftGroup=HGABottomViewIsC(position.view,"SSShortVideoAboveLeftContainerView",&aboveCls) ||
            HGABottomViewIsC(position.view,"SSShortVideoOutterSeriesLeftContainerView",&leftCls) ||
            HGABottomViewIsC(position.view,"SSShortVideoDerivateLeftContainerView",&derivativeLeftCls);
        HGAApplyBottomPositionInTransaction(position,lift-(leftGroup ? drop : 0),opened);
    }
    if(rail && drop>0)HGADropDerivativeAvatar(state,rail,drop,next,opened);
    for(HGABottomPosition *old in state.groups)
        if(![next containsObject:old])HGARestoreBottomPositionInTransaction(old,opened);
    state.groups=next;
}
static BOOL HGABottomTrackCandidate(CGRect rect,CGRect bounds) {
    return !CGRectIsEmpty(rect) && !CGRectIsInfinite(rect) &&
        isfinite(rect.origin.x) && isfinite(rect.origin.y) &&
        rect.size.width>=bounds.size.width*0.65 && rect.size.width<=bounds.size.width+1 &&
        rect.size.height>=0.5 && rect.size.height<=6 &&
        CGRectContainsRect(CGRectInset(bounds,-1,-1),rect);
}
typedef NS_ENUM(NSUInteger,HGABottomRailResult) {
    HGABottomRailUnknown,HGABottomRailMeasured,HGABottomRailHidden,HGABottomRailAmbiguous
};
static HGABottomRailResult HGABottomProgressRail(UIView *progress,UIView *control,CGRect *result) {
    // Scope this geometric reading to the verified native progress owner.
    // UIKit sliders expose a track rect; the host's custom rail is a broad,
    // thin view/layer inside that owner. Never resize or intercept either.
    UIView *back=HGAFeedRailBackground(progress);
    if(back && HGABottomTrackCandidate(back.frame,progress.bounds)) {
        // The dot, fill and highlight can overlap a different row while the host
        // animates a press. Only the background defines the visible rail's Y.
        *result=[back convertRect:back.bounds toView:control];
        return HGABottomRailMeasured;
    }
    CGRect rail=CGRectNull;BOOL hiddenRail=NO;
    for(UIView *candidate in HGADescendants(progress,48)) {
        if(!HGABottomNativeCoordinates(candidate,progress))continue;
        BOOL visible=HGAVisible(candidate);
        CGRect rect=CGRectNull;
        if([candidate isKindOfClass:UISlider.class]) {
            UISlider *slider=(id)candidate;
            rect=[slider convertRect:[slider trackRectForBounds:slider.bounds] toView:progress];
        } else if(candidate!=progress)rect=[candidate convertRect:candidate.bounds toView:progress];
        if(HGABottomTrackCandidate(rect,progress.bounds)) {
            if(!visible)hiddenRail=YES;
            else {
                if(!CGRectIsNull(rail) && fabs(CGRectGetMidY(rail)-CGRectGetMidY(rect))>2)return HGABottomRailAmbiguous;
                rail=CGRectIsNull(rail)?rect:CGRectUnion(rail,rect);
            }
        }
        // Some host builds draw their track directly with a CALayer.
        for(CALayer *layer in candidate.layer.sublayers) {
            if(!CATransform3DIsIdentity(layer.transform) ||
                !CATransform3DIsIdentity(candidate.layer.sublayerTransform))continue;
            CGRect layerRect=[layer convertRect:layer.bounds toLayer:progress.layer];
            if(!HGABottomTrackCandidate(layerRect,progress.bounds))continue;
            if(!visible || layer.hidden || layer.opacity<0.01){hiddenRail=YES;continue;}
            if(!CGRectIsNull(rail) && fabs(CGRectGetMidY(rail)-CGRectGetMidY(layerRect))>2)return HGABottomRailAmbiguous;
            rail=CGRectIsNull(rail)?layerRect:CGRectUnion(rail,layerRect);
        }
    }
    if(CGRectIsNull(rail))return hiddenRail?HGABottomRailHidden:HGABottomRailUnknown;
    if(rail.size.height>6)return HGABottomRailAmbiguous;
    *result=[progress convertRect:rail toView:control];
    return HGABottomRailMeasured;
}
static void HGAUpdateBottomLayoutForView(UIView *view) {
    if (HGFeedSidebarOwnsLayout(view.window)) return;
    BOOL isControl=HGAIsBottomControl(view);
    if (!isControl) {
        // Like counts, the share icon and unrelated player decorations can
        // relayout independently. Only owners whose geometry this adapter
        // measures or moves need to remeasure the HUD.
        NSString *role=HGARole(view);
        if (![role isEqual:@"episodes"] && ![role isEqual:@"progress"] && ![role isEqual:@"info"] &&
            ![view isKindOfClass:objc_lookUpClass("FQVShortVideoBaseInsertView")] &&
            ![view isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionView")] &&
            ![view.superview isKindOfClass:objc_lookUpClass("SSShortVideoOutterSeriesInfoView")]) return;
    }
    UIView *control=isControl ? view : HGABottomControlForView(view.superview);
    if(!control)return;
    if(view==control)HGAUpdateFeedProgressWidth(view);
    HGABottomLayoutState *state=objc_getAssociatedObject(control,&HGABottomLayoutKey);
    BOOL resuming=state.resumeWindow && state.resumeWindow==control.window &&
        CGSizeEqualToSize(state.resumeSize,control.bounds.size) && HGAppearanceDockEnabled();
    if(state.resumeWindow && !resuming){state.resumeWindow=nil;state.measuredDockLift=0;}
    BOOL separate=[HGAppearanceString(@"player.separateProgress") isEqual:@"show"];
    BOOL compactNotice=HGAUsesPhoneLayout(control) && (HGAppearanceFlag(@"player.hideAIFictionNotice") ||
        HGAppearanceFlag(@"layout.notice.hidden"));
    if(!HGAppearanceEnabled() || (!separate && !compactNotice) ||
        (control.bounds.size.height<=control.bounds.size.width &&
         MIN(control.bounds.size.width,control.bounds.size.height)<600.0) ||
        HGABottomHasCustomGeometry()) {HGARestoreBottomState(state);return;}
    if(!HGAVisible(control)) {if(!resuming)HGARestoreBottomState(state);return;}
    UIScrollView *feed = nil;
    CGFloat pageOffset = NAN;
    BOOL movingSideways = NO;
    BOOL currentCanvas = HGABottomCanvasIsCurrent(control, &feed, &pageOffset, &movingSideways);
    BOOL visibleInFeed=isfinite(pageOffset);
    BOOL phonePaging=visibleInFeed && HGAUsesPhoneLayout(control);
    if (feed && !currentCanvas && !phonePaging) {
        [HGADeferredViews(feed, &HGDeferredHUDsKey) addObject:control];
        HGARegisterCategoryFeed(feed);
        if (!visibleInFeed && !movingSideways) {
            if(!resuming)HGARestoreBottomState(state);
            return;
        }
    }
    UIView *progress=HGALazyControlSubview(control,"_progressContainer",NULL);
    UIView *wrapper=HGALazyControlSubview(control,"_insertAboveProgressView",NULL);
    UIView *info=nil;
    BOOL ambiguous=NO,ambiguousInfo=NO;
    // The host's mounted slots identify the active rail and episode row even
    // when inactive/prepared views occupy the same HUD. Older layouts need
    // the bounded search because they do not expose both slots.
    static Class progressCls,insertCls,derivateInfoCls,outterInfoCls;
    UIView *episode=wrapper.subviews.count==1 ? wrapper.subviews.firstObject : nil;
    BOOL bound=HGABottomViewIsC(progress,"FQVShortVideoProgressView",&progressCls) &&
        HGABottomViewIsC(wrapper,"FQVShortVideoBaseInsertView",&insertCls) &&
        [HGARole(episode) isEqual:@"episodes"] && HGAVisible(episode) && HGAVisible(progress) &&
        HGABottomControlForView(progress)==control && HGABottomControlForView(wrapper)==control;
    if (!bound) { progress=nil; wrapper=nil; }
    for(UIView *child in bound ? control.subviews : HGADescendants(control,96)) {
        if(child==control)continue;
        BOOL isProgress=!bound && HGABottomViewIsC(child,"FQVShortVideoProgressView",&progressCls);
        BOOL isWrapper=!bound && HGABottomViewIsC(child,"FQVShortVideoBaseInsertView",&insertCls) && child.subviews.count==1 &&
            [HGARole(child.subviews.firstObject) isEqual:@"episodes"];
        BOOL isInfo=child.superview==control && (HGABottomViewIsC(child,"SSShortVideoDerivateInfoView",&derivateInfoCls) ||
            HGABottomViewIsC(child,"SSShortVideoOutterSeriesInfoView",&outterInfoCls));
        if(!(isProgress || isWrapper || isInfo) || !HGAVisible(child) || HGABottomControlForView(child)!=control)continue;
        if(isProgress) {
            if(progress){ambiguous=YES;break;}progress=child;
        } else if(isWrapper && HGAVisible(child.subviews.firstObject)) {
            if(wrapper){ambiguous=YES;break;}wrapper=child;
        } else if(isInfo) {
            // Multiple independent HUD groups are left in their native place.
            if(info)ambiguousInfo=YES;else info=child;
        }
    }
    if(ambiguousInfo)info=nil;
    if(ambiguous || !progress || !wrapper || !HGABottomNativeCoordinates(wrapper,control) ||
        !HGABottomNativeCoordinates(progress,control)) {
        if(resuming && !ambiguous && (!wrapper || wrapper==state.entry.view) && (!progress || progress==state.progress.view) &&
            state.entry.view.superview==state.entry.parent && state.progress.view.superview==state.progress.parent)return;
        HGARestoreBottomState(state);return;
    }
    if(!state) {
        state=[HGABottomLayoutState new];
        objc_setAssociatedObject(control,&HGABottomLayoutKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        HGARegisterView(control);
    }
    if((state.entry.view && state.entry.view!=wrapper) || (state.progress.view && state.progress.view!=progress)) {
        state.measuredDockLift=0;state.resumeWindow=nil;resuming=NO;
    }
    state.entry=HGABottomPositionForView(state.entry,wrapper);
    state.info=HGABottomPositionForView(state.info,info);
    state.progress=HGABottomPositionForView(state.progress,progress);
    CGRect entryRect=HGABottomNativeRect(wrapper,control,state.entry);
    CGRect progressRect=HGABottomNativeRect(progress,control,state.progress);
    CGRect railRect=CGRectNull;
    CGFloat width=control.bounds.size.width,height=control.bounds.size.height;
    BOOL ordinary=entryRect.size.height>=32 && entryRect.size.height<=80 &&
        entryRect.size.width>=width*0.65 && progress.bounds.size.width>=width*0.65 &&
        progressRect.size.height>=6 && progressRect.size.height<=80 &&
        CGRectGetMinY(entryRect)>height*0.55 && CGRectGetMinY(progressRect)>height*0.60;
    if(!ordinary) {HGARestoreBottomState(state);return;}
    if(!separate) {
        BOOL tx=NO;
        HGARestoreBottomPositionInTransaction(state.progress,&tx);
        HGARestoreBottomPositionInTransaction(state.entry,&tx);
        HGARestoreBottomPositionInTransaction(state.info,&tx);
        HGAUpdateBottomInfoGroups(state,info,control,entryRect,0,&tx);
        if(tx)[CATransaction commit];
        return;
    }
    HGABottomRailResult railResult=HGABottomProgressRail(progress,control,&railRect);
    BOOL measured=railResult==HGABottomRailMeasured;
    // Measure against the host baseline even while our previous dock offset is
    // live. Repeated child layouts must never consume that offset a second time.
    if(measured && state.progress.owned && CGPointEqualToPoint(progress.center,state.progress.applied))
        railRect.origin.y+=state.progress.source.y-state.progress.applied.y;
    CGFloat needed=0;
    if(measured)needed=MAX(0,CGRectGetMaxY(entryRect)-CGRectGetMinY(railRect)+8);
    else if(railResult==HGABottomRailUnknown && progressRect.size.height>=20 && progressRect.size.height<=40 &&
        CGRectGetMaxY(entryRect)>=CGRectGetMinY(progressRect)+10 &&
        CGRectGetMaxY(entryRect)<=CGRectGetMaxY(progressRect)+4) {
        // The exact native progress owner can draw its rail directly. Only in
        // its observed compact geometry, use a bounded ten-point nudge; do not
        // infer a thin rail from the entire touch strip or reserve extra space.
        needed=10;
    } else {if(!resuming)HGARestoreBottomState(state);return;}
    if(!isfinite(needed) || needed>20) {HGARestoreBottomState(state);return;}
    // Measure the stationary Dock at each page's landing position. The raw
    // converted Y includes the inverse of the moving canvas offset.
    CGFloat overlap=NAN;
    CGRect dock=(currentCanvas || movingSideways || phonePaging) ? HGADockRectInView(control) : CGRectNull;
    if(phonePaging && !CGRectIsNull(dock))dock.origin.y+=pageOffset;
    if(measured && !CGRectIsNull(dock) && !CGRectIsEmpty(dock) &&
        CGRectGetMinY(dock)>height*0.65 && CGRectGetMinY(dock)<height+100 &&
        (movingSideways || (CGRectGetMaxX(dock)>width*0.25 && CGRectGetMinX(dock)<width*0.75))) {
        // Small dock-height/lift changes share one offset across the HUD. A
        // radically different host geometry remains native instead of moving
        // controls far into the video or modifying its paging viewport.
        overlap=CGRectGetMaxY(railRect)+10-CGRectGetMinY(dock);
    }
    CGFloat progressLift=[state dockLiftForOverlap:overlap resuming:resuming movingSideways:movingSideways && HGAppearanceDockEnabled()];
    CGFloat lift=MIN(16,needed)+progressLift;
    BOOL adjacentInfo=NO;
    if(info && HGABottomNativeCoordinates(info,control) && ![wrapper isDescendantOfView:info] &&
        ![progress isDescendantOfView:info]) {
        CGRect infoRect=HGABottomNativeRect(info,control,state.info);
        adjacentInfo=CGRectGetMaxY(infoRect)<=CGRectGetMinY(entryRect)+2 &&
            CGRectGetMaxY(infoRect)>=CGRectGetMinY(entryRect)-80;
    }
    BOOL outterGroups=HGABottomViewIsC(info,"SSShortVideoOutterSeriesInfoView",&outterInfoCls) &&
        info.bounds.size.height>height*0.5;
    BOOL tx=NO;
    HGAApplyBottomPositionInTransaction(state.progress,progressLift,&tx);
    HGAApplyBottomPositionInTransaction(state.entry,lift,&tx);
    // An overlay HUD can extend to the bottom of the canvas. Its bounds are
    // not the metadata's visible edge; leave it in place instead of abandoning
    // the episode correction or dragging the full-screen HUD upward.
    HGAApplyBottomPositionInTransaction(state.info,adjacentInfo && !outterGroups?lift:0,&tx);
    // Derivative metadata already inherits the parent's lift. Measure its
    // hidden row against the shifted entry without moving the children twice.
    BOOL derivativeGroups=compactNotice && adjacentInfo &&
        HGABottomViewIsC(info,"SSShortVideoDerivateInfoView",&derivateInfoCls);
    if(derivativeGroups)
        HGAUpdateBottomInfoGroups(state,info,control,CGRectOffset(entryRect,0,-lift),0,&tx);
    else HGAUpdateBottomInfoGroups(state,outterGroups?info:nil,control,entryRect,lift,&tx);
    if(tx)[CATransaction commit];
    static _Atomic uint64_t spacingSample;
    if((fabs(state.lastLift-lift)>0.01 || fabs(state.lastProgressLift-progressLift)>0.01) &&
       HGEnhancedDiagnostics() && HGDiagnosticSample(&spacingSample))
        HGLog(@"appearance.episode-spacing",@{@"lift":@(lift),@"targetGap":@8,
            @"measuredGap":measured?@(CGRectGetMinY(railRect)-progressLift-CGRectGetMaxY(entryRect)+lift):NSNull.null,
            @"progressLift":@(progressLift),@"dockGap":measured && !CGRectIsNull(dock)?
                @(CGRectGetMinY(dock)-CGRectGetMaxY(railRect)+progressLift):NSNull.null,
            @"controlClass":NSStringFromClass(control.class),@"infoGroups":@(state.groups.count),
            @"railMeasured":@(measured),@"capped":@(needed>16),
            @"sliderSizePreserved":@YES,@"mode":@"native-hud-centers"});
    state.lastLift=lift;state.lastProgressLift=progressLift;
}

// The multitasking card is drawn from the last settled player. When the app
// becomes live the Dock can be absent for one layout. Its 3pt clearance must
// not disappear from the episode row, action rail and progress rail together.
static NSUInteger HGABottomAppSwitch;
static void HGAPrepareAppSwitchHUDs(void) {
    HGABottomAppSwitch++;
    for(UIView *control in HGAManaged.allObjects) {
        HGABottomLayoutState *state=objc_getAssociatedObject(control,&HGABottomLayoutKey);
        if(state.measuredDockLift<=0 || !HGAVisible(control) || !HGABottomCanvasIsCurrent(control,NULL,NULL,NULL))continue;
        state.resumeWindow=control.window;state.resumeSize=control.bounds.size;
    }
}
static void HGASettleAppSwitchHUDs(BOOL release) {
    [UIView performWithoutAnimation:^{
        for(UIView *control in HGAManaged.allObjects) {
            HGABottomLayoutState *state=objc_getAssociatedObject(control,&HGABottomLayoutKey);
            UIWindow *window=state.resumeWindow;
            if(!window)continue;
            if(release)state.resumeWindow=nil;
            if(control.window!=window){HGARestoreBottomState(state);continue;}
            for(UIView *bar in HGABars.allObjects)
                if(bar.window==window && HGAVisible(bar)){[bar setNeedsLayout];[bar layoutIfNeeded];}
            [control setNeedsLayout];[control layoutIfNeeded];
        }
    }];
}
static void HGAInstallAppSwitchHUDs(void) {
    NSNotificationCenter *notes=NSNotificationCenter.defaultCenter;
    [notes addObserverForName:UIApplicationWillResignActiveNotification object:nil queue:NSOperationQueue.mainQueue
        usingBlock:^(NSNotification *note) { HGAPrepareAppSwitchHUDs(); }];
    [notes addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue
        usingBlock:^(NSNotification *note) {
            NSUInteger generation=HGABottomAppSwitch;
            [CATransaction begin];
            [CATransaction setCompletionBlock:^{
                dispatch_async(dispatch_get_main_queue(),^{
                    if(generation==HGABottomAppSwitch)HGASettleAppSwitchHUDs(YES);
                });
            }];
            HGASettleAppSwitchHUDs(NO);
            [CATransaction commit];
        }];
}
