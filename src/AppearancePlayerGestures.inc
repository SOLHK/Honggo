// The live 7.4.5.33 feed mounts one comment action underneath each player's
// info view. Stay inside the touched player when neighbouring cells are loaded.
static UIView *HGAPlayerCommentAction(UIView *view,Class commentClass) {
    if(view.hidden || view.alpha<0.01)return nil;
    if([view isKindOfClass:commentClass]) {
        Method click=class_getInstanceMethod(object_getClass(view),sel_registerName("commentViewDidClicked"));
        if(click && !strcmp(method_getTypeEncoding(click),"v16@0:8") &&
            [HGReadObjectGetter(view,"delegate") respondsToSelector:sel_registerName("commentViewDidClick:")])return view;
        return nil;
    }
    for(UIView *child in view.subviews) {
        UIView *action=HGAPlayerCommentAction(child,commentClass);
        if(action)return action;
    }
    return nil;
}

static BOOL HGAPlayerIsSeries(UIView *player) {
    // The unqualified inner-series HUD is also a base of PUGC profile
    // controls. Match that concrete class; ask other subclasses for the model.
    if(player.class==objc_lookUpClass("FQVShortVideoVPlayerMultiSeriesControlView") ||
       [player isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerOutterMultiSeriesControlView")] ||
       [player isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerSingleSeriesControlView")] ||
       [player isKindOfClass:objc_lookUpClass("FQVShortVideoDerivativeVideoControlView")])return YES;
    id model=HGReadObjectGetter(player,"videoDataModel");
    BOOL series=NO;
    return (HGABoolGetter(model,@"isSeriesType",&series) && series) ||
        (HGABoolGetter(model,@"isEpisodeModel",&series) && series);
}

// The host recycles the gesture HUD on vertical paging. Own this mode on
// its list page, and suppress only playback chrome mounted on that page.
@interface HGACleanTarget : NSObject
@property(nonatomic) BOOL interaction;
@property(nonatomic) BOOL accessibilityHidden;
@property(nonatomic,strong) CALayer *nativeMask;
@property(nonatomic,strong) CALayer *cleanMask;
@end
@implementation HGACleanTarget @end
@interface HGACleanPlayback : NSObject
@property(nonatomic,weak) UIView *page;
@property(nonatomic) BOOL automatic;
@property(nonatomic,strong) NSMapTable<UIView *,HGACleanTarget *> *targets;
@end
@implementation HGACleanPlayback @end
static NSMapTable<UIWindow *,HGACleanPlayback *> *HGACleanPages;
static NSMapTable<UIView *,id> *HGACleanPausedModels;
static BOOL HGACleanTapInstalled;
static NSHashTable *HGAPlayerNavigations;
static UIView *HGAPlayerDetailNavigationTitle(UIView *bar);
static NSString * const HGACleanOpacity = @"honggo.clean.opacity";
static char HGAProgressScrubbingKey;

static BOOL HGAWindowInManualClean(UIWindow *window) {
    if (!window || !HGACleanPages.count) return NO;
    HGACleanPlayback *state = [HGACleanPages objectForKey:window];
    return state && !state.automatic && state.page != nil;
}

static BOOL HGAProgressInManualClean(UIView *view) {
    if (!view || !HGACleanPages.count || !view.window) return NO;
    HGACleanPlayback *state = [HGACleanPages objectForKey:view.window];
    return state && !state.automatic && state.page && [view isDescendantOfView:state.page];
}

static UIView *HGAProgressControlScope(UIView *view) {
    Class ctrlCls = objc_lookUpClass("FQVShortVideoVPlayerControlView");
    UIView *cur = view.superview;
    for (NSUInteger depth = 0; cur && depth < 8; depth++, cur = cur.superview) {
        if (ctrlCls && [cur isKindOfClass:ctrlCls]) return cur;
    }
    return view.superview;
}

static BOOL HGAProgressIsScrubbing(UIView *view) {
    if (!view) return NO;
    if ([objc_getAssociatedObject(view, &HGAProgressScrubbingKey) boolValue]) return YES;
    if ([view isKindOfClass:objc_lookUpClass("FQVShortVideoProgressFloatView")]) {
        Class progCls = objc_lookUpClass("FQVShortVideoProgressView");
        UIView *scope = HGAProgressControlScope(view);
        if (progCls && scope) {
            for (UIView *desc in HGADescendants(scope, 64)) {
                if ([desc isKindOfClass:progCls] &&
                    [objc_getAssociatedObject(desc, &HGAProgressScrubbingKey) boolValue]) return YES;
            }
        }
    }
    return NO;
}

static void HGACleanRestore(HGACleanPlayback *state,UIView *target);
static void HGAApplyCleanView(UIView *view);

static void HGAReconcileProgressScrubTargets(UIView *progress, BOOL active) {
    if (!progress || !HGACleanPages.count || !progress.window) return;
    HGACleanPlayback *state = [HGACleanPages objectForKey:progress.window];
    if (!state || state.automatic || !state.page || ![progress isDescendantOfView:state.page]) return;
    Class floatCls = objc_lookUpClass("FQVShortVideoProgressFloatView");
    NSMutableArray<UIView *> *targets = [NSMutableArray arrayWithObject:progress];
    UIView *scope = HGAProgressControlScope(progress);
    if (floatCls && scope) {
        for (UIView *desc in HGADescendants(scope, 64)) {
            if ([desc isKindOfClass:floatCls] && ![targets containsObject:desc]) [targets addObject:desc];
        }
    }
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    for (UIView *v in targets) {
        if (active) HGACleanRestore(state, v);
        else HGAApplyCleanView(v);
    }
    [CATransaction commit];
}

static void HGAProgressScrubStateChanged(UIView *progress, BOOL active) {
    if (!progress) return;
    BOOL prev = [objc_getAssociatedObject(progress, &HGAProgressScrubbingKey) boolValue];
    if (prev == active) return;
    objc_setAssociatedObject(progress, &HGAProgressScrubbingKey, active ? @YES : nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    HGAReconcileProgressScrubTargets(progress, active);
}

static void HGACleanCoverWithInteraction(HGACleanPlayback *state,UIView *target,BOOL disableInteraction) {
    if(!state || !target)return;
    HGACleanTarget *record=[state.targets objectForKey:target];
    if(!record) {
        record=[HGACleanTarget new];
        record.interaction=target.userInteractionEnabled;
        record.accessibilityHidden=target.accessibilityElementsHidden;
        [state.targets setObject:record forKey:target];
    }
    if(![target.layer animationForKey:HGACleanOpacity]) {
        // Hold the presentation at zero. Native alpha/hidden changes (including
        // updates made during cell reuse) remain intact when the cover is lifted.
        CABasicAnimation *cover=[CABasicAnimation animationWithKeyPath:@"opacity"];
        cover.fromValue=@0;cover.toValue=@0;cover.duration=0.001;
        cover.fillMode=kCAFillModeBoth;cover.removedOnCompletion=NO;
        [target.layer addAnimation:cover forKey:HGACleanOpacity];
    }
    if(disableInteraction) {
        if(target.userInteractionEnabled)target.userInteractionEnabled=NO;
    } else if(target.userInteractionEnabled!=record.interaction) {
        target.userInteractionEnabled=record.interaction;
    }
    if(state.automatic)target.accessibilityElementsHidden=YES;
}
static void HGACleanCover(HGACleanPlayback *state,UIView *target) {
    HGACleanCoverWithInteraction(state,target,YES);
}
// The host repaints the title column and progress rail during paging, including
// opacity animations. A transparent mask on these two ink surfaces stays in
// effect while the host changes its own visibility or clears layer animations.
static void HGACleanCoverInkWithInteraction(HGACleanPlayback *state,UIView *ink,BOOL disableInteraction) {
    if(!ink)return;
    HGACleanCoverWithInteraction(state,ink,disableInteraction);
    HGACleanTarget *record=[state.targets objectForKey:ink];
    if(!record.cleanMask) {
        record.cleanMask=[CALayer layer];
        record.cleanMask.backgroundColor=UIColor.blackColor.CGColor;
        record.cleanMask.opacity=0;
    }
    if(ink.layer.mask!=record.cleanMask || !CGRectEqualToRect(record.cleanMask.frame,ink.bounds)) {
        [CATransaction begin];[CATransaction setDisableActions:YES];
        record.cleanMask.frame=ink.bounds;
        if(ink.layer.mask!=record.cleanMask) {
            record.nativeMask=ink.layer.mask;
            ink.layer.mask=record.cleanMask;
        }
        [CATransaction commit];
    }
}
static void HGACleanCoverInk(HGACleanPlayback *state,UIView *ink) {
    HGACleanCoverInkWithInteraction(state,ink,YES);
}
static void HGACleanCoverChrome(HGACleanPlayback *state,UIView *view) {
    if(state.automatic)HGACleanCoverInk(state,view);
    else HGACleanCover(state,view);
}
static void HGACleanRestore(HGACleanPlayback *state,UIView *target) {
    HGACleanTarget *record=[state.targets objectForKey:target];
    if(!record)return;
    if(record.cleanMask && target.layer.mask==record.cleanMask) {
        [CATransaction begin];[CATransaction setDisableActions:YES];
        target.layer.mask=record.nativeMask;
        [CATransaction commit];
    }
    [target.layer removeAnimationForKey:HGACleanOpacity];
    target.userInteractionEnabled=record.interaction;
    if(state.automatic && target.accessibilityElementsHidden)target.accessibilityElementsHidden=record.accessibilityHidden;
    [state.targets removeObjectForKey:target];
}
static NSArray<NSString *> *HGAAutomaticCleanControlClasses(void) {
    return @[@"FQVShortVideoLoadingView",@"FQVShortVideoBottomFastPlayTipView",@"FQVShortVideoFastPlayTipView",
        @"FQVShortVideoLockPlayRateTipsView",@"FQVShortVideoPlayRateTipsView",@"FQVShortVideoResolutionTipsView"];
}
static void HGAEndCleanPlayback(UIWindow *window) {
    HGACleanPlayback *state=[HGACleanPages objectForKey:window];
    for(UIView *target in state.targets.keyEnumerator.allObjects)HGACleanRestore(state,target);
    if(window)[HGACleanPages removeObjectForKey:window];
}
static BOOL HGAContainerHasScrubManagedDescendant(UIView *view,Class progCls,Class floatCls) {
    if(!view)return NO;
    for(UIView *desc in HGADescendants(view,48)) {
        if((progCls && [desc isKindOfClass:progCls]) || (floatCls && [desc isKindOfClass:floatCls]))
            return YES;
    }
    return NO;
}
static void HGACleanCoverContainerPreservingProgress(HGACleanPlayback *state,UIView *container,Class progCls,Class floatCls) {
    if(!state || !container)return;
    if(state.automatic || !HGAContainerHasScrubManagedDescendant(container,progCls,floatCls)) {
        HGACleanCoverChrome(state,container);
        return;
    }
    if((progCls && [container isKindOfClass:progCls]) || (floatCls && [container isKindOfClass:floatCls])) {
        HGAApplyCleanView(container);
        return;
    }
    for(UIView *sub in container.subviews) {
        if((progCls && [sub isKindOfClass:progCls]) || (floatCls && [sub isKindOfClass:floatCls])) {
            HGAApplyCleanView(sub);
        } else if(HGAContainerHasScrubManagedDescendant(sub,progCls,floatCls)) {
            HGACleanCoverContainerPreservingProgress(state,sub,progCls,floatCls);
        } else {
            HGACleanCoverChrome(state,sub);
        }
    }
}
static NSArray<NSString *> *HGACleanControlClasses(void) {
    static NSArray *names;
    static dispatch_once_t once;
    dispatch_once(&once,^{ names=@[@"SSShortVideoRightInteractionView",@"SSShortVideoAboveLeftContainerView",
        @"SSShortVideoSingleSeriesInfoLeftContainerView",@"FQCShortVideoDanmakuContainerView",
        @"FQVShortVideoGradientLayerView",@"FQVShortVideoProgressFloatView"]; });
    return names;
}
static void HGAApplyCleanView(UIView *view) {
    if(!HGACleanPages.count)return;
    HGACleanPlayback *state=view.window ? [HGACleanPages objectForKey:view.window] : nil;
    BOOL inside=state.page && [view isDescendantOfView:state.page];
    BOOL bar=[view isKindOfClass:objc_lookUpClass("SSTabBar")] ||
        [view isKindOfClass:objc_lookUpClass("SSVideoSeriesFeedHeaderView")];
    UIView *barPage=bar ? HGAOwner(view).viewIfLoaded : nil;
    BOOL shared=barPage && state.page && [state.page isDescendantOfView:barPage];
    if(!inside && !shared) {
        for(HGACleanPlayback *old in HGACleanPages.objectEnumerator)HGACleanRestore(old,view);
        return;
    }
    if([view isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerControlView")]) {
        // Inspect installed controls; several host getters create views on read.
        const char *slots[]={"_fullscreenBtn","_playBtn","_cancelCleanScreenView","_cleanScreenModeRightInteractionView"};
        for(NSUInteger i=0;i<sizeof(slots)/sizeof(slots[0]);i++) {
            Ivar ivar=class_getInstanceVariable(object_getClass(view),slots[i]);
            id child=ivar && ivar_getTypeEncoding(ivar)[0]=='@' ? object_getIvar(view,ivar) : nil;
            if([child isKindOfClass:UIView.class] && [child isDescendantOfView:view])HGACleanCoverChrome(state,child);
        }
        for(UIView *child in view.subviews) {
            if([child isKindOfClass:objc_lookUpClass("FQVShortVideoProgressView")]) {
                if(!state.automatic && HGAProgressIsScrubbing(child))HGACleanRestore(state,child);
                else HGACleanCoverInkWithInteraction(state,child,state.automatic);
            } else if(state.automatic && [child isKindOfClass:UIControl.class])HGACleanCoverInk(state,child);
        }
        UIView *info=HGAViewGetter(view,"baseInfoView",view);
        HGACleanCoverInk(state,HGAViewGetter(info,"leftContainer",info));
        return;
    }
    if([view isKindOfClass:objc_lookUpClass("FQVShortVideoBaseInfoView")])
        HGACleanCoverInk(state,HGAViewGetter(view,"leftContainer",view));
    NSString *role=HGARole(view);
    // The full-screen "info" owner also contains loading / payment surfaces.
    // Its metadata column and action rail are independently addressable.
    BOOL metadata=role && (![role isEqual:@"info"] || [NSStringFromClass(view.class) hasSuffix:@"LeftContainerView"]);
    BOOL titleColumn=([role isEqual:@"info"] && [NSStringFromClass(view.class) hasSuffix:@"LeftContainerView"]) ||
        [view isKindOfClass:objc_lookUpClass("SSShortVideoSingleSeriesInfoLeftContainerView")];
    if([view isKindOfClass:objc_lookUpClass("FQCShortVideoDanmakuContainerView")]) {
        if(!state.automatic && HGAppearanceFlag(@"gestures.pinchCleanKeepDanmaku"))
            HGACleanRestore(state,view);
        else
            HGACleanCoverChrome(state,view);
        return;
    }
    if(!state.automatic && ([role isEqual:@"progress"] || [view isKindOfClass:objc_lookUpClass("FQVShortVideoProgressFloatView")]) &&
       HGAProgressIsScrubbing(view)) {
        HGACleanRestore(state,view);
        return;
    }
    if([role isEqual:@"progress"])
        HGACleanCoverInkWithInteraction(state,view,state.automatic);
    else if(titleColumn)
        HGACleanCoverInk(state,view);
    else if([view isKindOfClass:objc_lookUpClass("FQVShortVideoPlayerBottomView")] ||
            [view isKindOfClass:objc_lookUpClass("SSShortVideoBottomInsertView")]) {
        Class progCls=objc_lookUpClass("FQVShortVideoProgressView");
        Class floatCls=objc_lookUpClass("FQVShortVideoProgressFloatView");
        HGACleanCoverContainerPreservingProgress(state,view,progCls,floatCls);
    }
    else if(bar || metadata || [HGACleanControlClasses() containsObject:NSStringFromClass(view.class)] ||
       (state.automatic && [HGAAutomaticCleanControlClasses() containsObject:NSStringFromClass(view.class)]) ||
       [view isKindOfClass:objc_lookUpClass("FQVShortVideoLandscapeBottomRightView")] ||
       [view isKindOfClass:objc_lookUpClass("FQVShortVideoControlCleanSwitchView")] ||
       [view isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerEpisodeInfoView")])
        HGACleanCoverChrome(state,view);
}
static void HGAApplyCleanNavigation(id component) {
    if(!HGACleanPages.count)return;
    UIView *bar=HGReadObjectGetter(component,"navBar");
    if(![bar isKindOfClass:UIView.class] || !bar.window)return;
    HGACleanPlayback *state=[HGACleanPages objectForKey:bar.window];
    if(state.page && [bar isDescendantOfView:state.page]) {
        HGACleanCoverChrome(state,bar);
        HGACleanCoverChrome(state,HGAPlayerDetailNavigationTitle(bar));
    }
}
static UIView *HGACleanPageForPlayer(UIView *player,BOOL automatic) {
    UIViewController *owner=HGAOwner(player);
    UIView *list=nil;
    for(UIViewController *vc=owner;vc;vc=vc.parentViewController) {
        if(automatic && [vc isKindOfClass:objc_lookUpClass("SSShortVideoDetailViewController")])return vc.viewIfLoaded;
        if(!list && [vc isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")]) {
            list=vc.viewIfLoaded;
            if(!automatic)return list;
        }
    }
    return list ?: owner.viewIfLoaded;
}
static void HGABeginCleanPlayback(UIView *player,BOOL automatic) {
    UIWindow *window=player.window;
    UIView *page=HGACleanPageForPlayer(player,automatic);
    if(!window || !page)return;
    HGACleanPlayback *previous=[HGACleanPages objectForKey:window];
    if(previous.page==page && previous.automatic==automatic)return;
    if(!HGACleanPages)HGACleanPages=[NSMapTable weakToStrongObjectsMapTable];
    HGAEndCleanPlayback(window);
    HGACleanPlayback *state=[HGACleanPlayback new];
    state.page=page;state.automatic=automatic;state.targets=[NSMapTable weakToStrongObjectsMapTable];
    [HGACleanPages setObject:state forKey:window];
    for(UIView *node in HGAManaged.allObjects)if(node.window==window)HGAApplyCleanView(node);
    for(UIView *node in HGADescendants(player,300))HGAApplyCleanView(node);
    if(page!=player) {
        Class bottomCls=objc_lookUpClass("FQVShortVideoPlayerBottomView");
        Class insertCls=objc_lookUpClass("SSShortVideoBottomInsertView");
        Class landRightCls=objc_lookUpClass("FQVShortVideoLandscapeBottomRightView");
        for(UIView *node in HGADescendants(page,320)) {
            if((bottomCls && [node isKindOfClass:bottomCls]) ||
               (insertCls && [node isKindOfClass:insertCls]) ||
               (landRightCls && [node isKindOfClass:landRightCls]))
                HGAApplyCleanView(node);
        }
    }
    for(id component in HGAPlayerNavigations.allObjects)HGAApplyCleanNavigation(component);
}

static BOOL HGAAutomaticCleanEnabled(void) {
    return HGACleanTapInstalled && HGAppearanceFlag(@"gestures.cleanWhilePlaying");
}

static void HGAStartAutomaticCleanForCell(UIView *cell,BOOL waitingForFrame) {
    if(!NSThread.isMainThread || !HGAAutomaticCleanEnabled() ||
       ![cell isKindOfClass:objc_lookUpClass("FQVShortVideoPlayerCellView")] ||
       !HGAVisible(cell) || HGFeedSidebarOwnsLayout(cell.window))return;
    // Prefetch can prepare adjacent cells while a different scene owns the HUD.
    id model=HGReadObjectGetter(cell,"model");
    id context=HGReadObjectGetter(cell,"listVCContext");
    if(!model || model!=HGReadObjectGetter(context,"currentModel"))return;
    UIView *player=HGAViewGetter(cell,"vPlayerControlView",cell);
    if(!player || !HGAPlayerIsSeries(player))return;
    if(waitingForFrame) {
        BOOL playing=NO;
        id pausedModel=[HGACleanPausedModels objectForKey:player];
        if(!HGABoolGetter(cell,@"isUserPlaying",&playing) || !playing ||
           (pausedModel && pausedModel==HGReadObjectGetter(player,"videoDataModel")))return;
    }else [HGACleanPausedModels removeObjectForKey:player];
    HGABeginCleanPlayback(player,YES);
}

static void HGAApplyAutomaticCleanTap(id component,UIView *player,BOOL play,id model) {
    if(!NSThread.isMainThread || !HGAAutomaticCleanEnabled() || !HGAVisible(player) ||
       !HGAPlayerIsSeries(player) || !model || model!=HGReadObjectGetter(component,"currentVideoDataModel"))return;
    // The native action explicitly distinguishes click_pause and click_continue.
    // Buffering and scroll recycling do not take this path.
    if(play) {
        [HGACleanPausedModels removeObjectForKey:player];
        HGABeginCleanPlayback(player,YES);
    } else {
        if(!HGACleanPausedModels)HGACleanPausedModels=[NSMapTable weakToWeakObjectsMapTable];
        [HGACleanPausedModels setObject:model forKey:player];
        UIWindow *window=player.window;
        UIView *page=[HGACleanPages objectForKey:window].page;
        if(page && [player isDescendantOfView:page])HGAEndCleanPlayback(window);
    }
}

static void HGARefreshCleanPlayback(void) {
    BOOL automatic=HGAAutomaticCleanEnabled(),manual=HGAppearanceFlag(@"gestures.pinchClean");
    for(UIWindow *window in HGACleanPages.keyEnumerator.allObjects) {
        HGACleanPlayback *state=[HGACleanPages objectForKey:window];
        if(!(state.automatic ? automatic : manual)) {
            HGAEndCleanPlayback(window);
            continue;
        }
        for(UIView *target in state.targets.keyEnumerator.allObjects)HGAApplyCleanView(target);
        for(UIView *view in HGAManaged.allObjects)if(view.window==window)HGAApplyCleanView(view);
        if(state.page) {
            Class danmakuCls=objc_lookUpClass("FQCShortVideoDanmakuContainerView");
            Class bottomCls=objc_lookUpClass("FQVShortVideoPlayerBottomView");
            Class insertCls=objc_lookUpClass("SSShortVideoBottomInsertView");
            Class landRightCls=objc_lookUpClass("FQVShortVideoLandscapeBottomRightView");
            for(UIView *desc in HGADescendants(state.page,320)) {
                if((danmakuCls && [desc isKindOfClass:danmakuCls]) ||
                   (bottomCls && [desc isKindOfClass:bottomCls]) ||
                   (insertCls && [desc isKindOfClass:insertCls]) ||
                   (landRightCls && [desc isKindOfClass:landRightCls]))
                    HGAApplyCleanView(desc);
            }
        }
    }
    if(automatic)for(UIView *view in HGAManaged.allObjects)HGAStartAutomaticCleanForCell(view,YES);
    else HGACleanPausedModels=nil;
}

static BOOL HGAPlayerGestureSurface(UIView *player,UIView *hit) {
    if(![hit isDescendantOfView:player] || !HGAVisible(player) ||
       HGFeedSidebarOwnsLayout(player.window) || HGAWindowHasActionSheet(player.window))return NO;
    for(UIViewController *vc=HGAOwner(player);vc;vc=vc.parentViewController)
        if(vc.presentedViewController)return NO;
    for(UIView *node=hit;node && node!=player;node=node.superview) {
        if([node isKindOfClass:UIControl.class] || [node isKindOfClass:UIScrollView.class] ||
            [node isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionView")] ||
            HGAIsCommentSurface(node) || HGAIsActionPanelSurface(node))return NO;
        NSString *role=HGARole(node);
        if(role && (![role isEqual:@"info"] || [NSStringFromClass(node.class) hasSuffix:@"LeftContainerView"]))return NO;
    }
    return YES;
}

@interface HGAPlayerGestures : NSObject <UIGestureRecognizerDelegate>
@property(nonatomic,weak) UIView *player;
@property(nonatomic,strong) UIPinchGestureRecognizer *pinch;
@property(nonatomic,strong) UITapGestureRecognizer *doubleTap;
@property(nonatomic) BOOL changedCleanMode;
@end
@implementation HGAPlayerGestures
- (UIView *)commentAction {
    Class cls=objc_lookUpClass("SSShortVideoRightInteractionCommentView");
    return cls ? HGAPlayerCommentAction(self.player,cls) : nil;
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture shouldReceiveTouch:(UITouch *)touch {
    UIView *page=[HGACleanPages objectForKey:self.player.window].page;
    BOOL canRestore=gesture==self.pinch && page && [self.player isDescendantOfView:page];
    return (canRestore || HGAPlayerIsSeries(self.player)) && HGAPlayerGestureSurface(self.player,touch.view);
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gesture {
    if(gesture==self.doubleTap) {
        UIView *page=[HGACleanPages objectForKey:self.player.window].page;
        return HGAppearanceFlag(@"gestures.doubleTapComments") && !(page && [self.player isDescendantOfView:page]) &&
            [self commentAction];
    }
    return HGAppearanceFlag(@"gestures.pinchClean");
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture shouldBeRequiredToFailByGestureRecognizer:(UIGestureRecognizer *)other {
    // The native getters construct recognizers on access. Inspect the installed
    // ivars instead. Native single-tap playback still fires if the second tap never arrives.
    if(gesture==self.pinch) {
        if(![other isKindOfClass:UIPinchGestureRecognizer.class] || !other.view)return NO;
        if([other.view isDescendantOfView:self.player])return YES;
        for(UIView *node=self.player.superview;node;node=node.superview) {
            if([node isKindOfClass:objc_lookUpClass("FQVShortVideoPlayerCellView")])
                return [self.player isDescendantOfView:other.view] && [other.view isDescendantOfView:node];
        }
        return NO;
    }
    if(other.view!=self.player)return NO;
    const char *slots[2]={"_doubleTapGesture","_singleTapGesture"};
    for(NSUInteger i=0;i<2;i++) {
        Ivar ivar=class_getInstanceVariable(object_getClass(self.player),slots[i]);
        if(ivar && ivar_getTypeEncoding(ivar)[0]=='@' && object_getIvar(self.player,ivar)==other)return YES;
    }
    return NO;
}
- (void)pinched:(UIPinchGestureRecognizer *)gesture {
    if(gesture.state==UIGestureRecognizerStateBegan)self.changedCleanMode=NO;
    if(self.changedCleanMode || (gesture.state!=UIGestureRecognizerStateBegan &&
        gesture.state!=UIGestureRecognizerStateChanged && gesture.state!=UIGestureRecognizerStateEnded))return;
    UIView *page=[HGACleanPages objectForKey:self.player.window].page;
    BOOL clean=page && [self.player isDescendantOfView:page];
    if(!clean && gesture.scale>=1.15) {
        self.changedCleanMode=YES;
        HGABeginCleanPlayback(self.player,NO);
    }else if(gesture.scale<=0.85) {
        // Native clean mode can also have been selected from the playback menu.
        BOOL nativeClean=NO;
        SEL change=sel_registerName("enterCleanMode:");
        Method method=class_getInstanceMethod(object_getClass(self.player),change);
        if(HGABoolGetter(self.player,@"isCleanMode",&nativeClean) && nativeClean && method &&
            !strcmp(method_getTypeEncoding(method),"B20@0:8B16")) {
            ((BOOL(*)(id,SEL,BOOL))objc_msgSend)(self.player,change,NO);
            self.changedCleanMode=YES;
        }
        if(clean) {
            HGAEndCleanPlayback(self.player.window);
            self.changedCleanMode=YES;
        }
    }
}
- (void)tapped:(UITapGestureRecognizer *)gesture {
    if(gesture.state!=UIGestureRecognizerStateEnded)return;
    UIView *action=[self commentAction];
    if(action)((void(*)(id,SEL))objc_msgSend)(action,sel_registerName("commentViewDidClicked"));
}
@end

static char HGAPlayerGesturesKey;
static void HGAUpdatePlayerGestures(UIView *player) {
    BOOL pinch=player.window && HGAppearanceFlag(@"gestures.pinchClean");
    BOOL tap=player.window && HGAppearanceFlag(@"gestures.doubleTapComments");
    HGAPlayerGestures *state=objc_getAssociatedObject(player,&HGAPlayerGesturesKey);
    if(!state) {
        if(!pinch && !tap)return;
        state=[HGAPlayerGestures new]; state.player=player;
        objc_setAssociatedObject(player,&HGAPlayerGesturesKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    if(pinch && !state.pinch) {
        state.pinch=[[UIPinchGestureRecognizer alloc] initWithTarget:state action:@selector(pinched:)];
        state.pinch.name=@"Honggo.PlayerCleanPinch"; state.pinch.delegate=state;
        [player addGestureRecognizer:state.pinch];
    }else if(!pinch && state.pinch){[player removeGestureRecognizer:state.pinch];state.pinch=nil;}
    if(tap && !state.doubleTap) {
        state.doubleTap=[[UITapGestureRecognizer alloc] initWithTarget:state action:@selector(tapped:)];
        state.doubleTap.numberOfTapsRequired=2;
        state.doubleTap.name=@"Honggo.PlayerCommentDoubleTap"; state.doubleTap.delegate=state;
        [player addGestureRecognizer:state.doubleTap];
    }else if(!tap && state.doubleTap){[player removeGestureRecognizer:state.doubleTap];state.doubleTap=nil;}
    if(!pinch && !tap)objc_setAssociatedObject(player,&HGAPlayerGesturesKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
