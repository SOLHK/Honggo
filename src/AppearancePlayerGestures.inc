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

static BOOL HGAWindowInManualClean(UIWindow *window) {
    if (!window || !HGACleanPages.count) return NO;
    HGACleanPlayback *state = [HGACleanPages objectForKey:window];
    return state && !state.automatic && state.page != nil;
}

static BOOL HGAProgressInCleanScrub(UIView *rail) {
    if (!HGACleanPages.count || !rail.window) return NO;
    UIView *page=[HGACleanPages objectForKey:rail.window].page;
    if (!page || ![rail isDescendantOfView:page]) return NO;
    UIView *hud=HGAAncestorNamed(rail,@"FQVShortVideoVPlayerControlView");
    BOOL dragging=NO;
    return HGABoolGetter(hud,@"isDragingProgress",&dragging) && dragging;
}

static void HGAApplyCleanView(UIView *view);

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
static BOOL HGAIsProgressFloatView(UIView *view) {
    if(!view)return NO;
    Class portraitCls=objc_lookUpClass("FQVShortVideoProgressFloatView");
    Class landscapeCls=objc_lookUpClass("FQVShortVideoLandscapeProgressFloatView");
    return (portraitCls && [view isKindOfClass:portraitCls]) ||
        (landscapeCls && [view isKindOfClass:landscapeCls]);
}
static BOOL HGAContainerHasScrubManagedDescendant(UIView *view,Class progCls) {
    if ([view isKindOfClass:progCls] || HGAIsProgressFloatView(view)) return YES;
    for (UIView *child in view.subviews)
        if (HGAContainerHasScrubManagedDescendant(child,progCls)) return YES;
    return NO;
}
static void HGACleanCoverContainerPreservingProgress(HGACleanPlayback *state,UIView *container,Class progCls) {
    if(!state || !container)return;
    if([container isKindOfClass:progCls] || HGAIsProgressFloatView(container)) {
        HGAApplyCleanView(container);
        return;
    }
    if(!HGAContainerHasScrubManagedDescendant(container,progCls)) {
        HGACleanCoverChrome(state,container);
        return;
    }
    HGACleanRestore(state,container);
    for(UIView *sub in container.subviews)
        HGACleanCoverContainerPreservingProgress(state,sub,progCls);
}
static NSArray<NSString *> *HGACleanControlClasses(void) {
    static NSArray *names;
    static dispatch_once_t once;
    dispatch_once(&once,^{ names=@[@"SSShortVideoRightInteractionView",@"SSShortVideoAboveLeftContainerView",
        @"SSShortVideoSingleSeriesInfoLeftContainerView",@"FQCShortVideoDanmakuContainerView",
        @"FQVShortVideoGradientLayerView",@"FQVShortVideoProgressFloatView",
        @"FQVShortVideoLandscapeProgressFloatView"]; });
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
            if([child isKindOfClass:objc_lookUpClass("FQVShortVideoProgressView")] ||
               HGAIsProgressFloatView(child))
                HGAApplyCleanView(child);
            else if(state.automatic && [child isKindOfClass:UIControl.class])HGACleanCoverInk(state,child);
        }
        UIView *info=HGAViewGetter(view,"baseInfoView",view);
        HGACleanCoverInk(state,HGAViewGetter(info,"leftContainer",info));
        HGACleanCoverInk(state,HGAViewGetter(info,"rightInteractionView",info));
        HGACleanCoverInk(state,HGAViewGetter(info,"aboveLeftContainerView",info));
        return;
    }
    if([view isKindOfClass:objc_lookUpClass("FQVShortVideoBaseInfoView")]) {
        HGACleanCoverInk(state,HGAViewGetter(view,"leftContainer",view));
        HGACleanCoverInk(state,HGAViewGetter(view,"rightInteractionView",view));
        HGACleanCoverInk(state,HGAViewGetter(view,"aboveLeftContainerView",view));
    }
    NSString *role=HGARole(view);
    // The full-screen "info" owner also contains loading / payment surfaces.
    // Its metadata column and action rail are independently addressable.
    BOOL metadata=role && (![role isEqual:@"info"] || [NSStringFromClass(view.class) hasSuffix:@"LeftContainerView"]);
    BOOL titleColumn=([role isEqual:@"info"] && [NSStringFromClass(view.class) hasSuffix:@"LeftContainerView"]) ||
        [view isKindOfClass:objc_lookUpClass("SSShortVideoSingleSeriesInfoLeftContainerView")];
    BOOL rightRail=[view isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionView")] ||
        (role && [@[@"avatar",@"collect",@"comment",@"like",@"share",@"more"] containsObject:role]);
    if([view isKindOfClass:objc_lookUpClass("FQCShortVideoDanmakuContainerView")]) {
        if(!state.automatic && HGAppearanceFlag(@"gestures.pinchCleanKeepDanmaku"))
            HGACleanRestore(state,view);
        else
            HGACleanCoverChrome(state,view);
        return;
    }
    // The native float starts with alpha zero. The HUD animates its preview and
    // time label through the entire seek, including its end-of-drag fade.
    if(HGAIsProgressFloatView(view) ||
       ([role isEqual:@"progress"] && HGAProgressInCleanScrub(view))) {
        HGACleanRestore(state,view);
        return;
    }
    if([role isEqual:@"progress"])
        HGACleanCoverInkWithInteraction(state,view,state.automatic);
    else if(titleColumn || rightRail)
        HGACleanCoverInk(state,view);
    else if([view isKindOfClass:objc_lookUpClass("FQVShortVideoPlayerBottomView")] ||
            [view isKindOfClass:objc_lookUpClass("SSShortVideoBottomInsertView")]) {
        Class progCls=(!state.automatic || HGAProgressInCleanScrub(view)) ? objc_lookUpClass("FQVShortVideoProgressView") : Nil;
        HGACleanCoverContainerPreservingProgress(state,view,progCls);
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
        Class rightCls=objc_lookUpClass("SSShortVideoRightInteractionView");
        Class baseInfoCls=objc_lookUpClass("FQVShortVideoBaseInfoView");
        Class controlCls=objc_lookUpClass("FQVShortVideoVPlayerControlView");
        for(UIView *node in HGADescendants(page,600)) {
            if((bottomCls && [node isKindOfClass:bottomCls]) ||
               (insertCls && [node isKindOfClass:insertCls]) ||
               (landRightCls && [node isKindOfClass:landRightCls]) ||
               (rightCls && [node isKindOfClass:rightCls]) ||
               (baseInfoCls && [node isKindOfClass:baseInfoCls]) ||
               (controlCls && [node isKindOfClass:controlCls]))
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
            Class rightCls=objc_lookUpClass("SSShortVideoRightInteractionView");
            Class baseInfoCls=objc_lookUpClass("FQVShortVideoBaseInfoView");
            Class controlCls=objc_lookUpClass("FQVShortVideoVPlayerControlView");
            for(UIView *desc in HGADescendants(state.page,600)) {
                if((danmakuCls && [desc isKindOfClass:danmakuCls]) ||
                   (bottomCls && [desc isKindOfClass:bottomCls]) ||
                   (insertCls && [desc isKindOfClass:insertCls]) ||
                   (landRightCls && [desc isKindOfClass:landRightCls]) ||
                   (rightCls && [desc isKindOfClass:rightCls]) ||
                   (baseInfoCls && [desc isKindOfClass:baseInfoCls]) ||
                   (controlCls && [desc isKindOfClass:controlCls]))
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
            [node isKindOfClass:objc_lookUpClass("FQVShortVideoBaseLeftContainerView")] ||
            [node isKindOfClass:objc_lookUpClass("SSShortVideoAboveLeftContainerView")] ||
            HGAIsCommentSurface(node) || HGAIsActionPanelSurface(node))return NO;
        NSString *role=HGARole(node);
        if(role && (![role isEqual:@"info"] || [NSStringFromClass(node.class) hasSuffix:@"LeftContainerView"]))return NO;
    }
    return YES;
}

static BOOL HGAHomePagerCanPageLeft(UIView *player);
static BOOL HGAIsPlayerProgressPan(UIGestureRecognizer *other);

static NSMapTable *HGALandscapeEpisodeManagers;
static void (*HGALandscapeEpisodeOriginalConfig)(id,SEL,id);
static void HGALandscapeEpisodeConfigured(id manager,SEL cmd,id config) {
    HGALandscapeEpisodeOriginalConfig(manager,cmd,config);
    id model=HGReadObjectGetter(manager,"videoDataModel");
    if(model)[HGALandscapeEpisodeManagers setObject:manager forKey:model];
}
static void HGAInstallLandscapeEpisodeRoute(void) {
    if(HGALandscapeEpisodeOriginalConfig)return;
    Class cls=objc_lookUpClass("SSShortVideoAboveProgressViewManager");
    if(!HGAPreviewMethod(cls,@"distributionViewDidClick","v16@0:8") ||
       !HGAPreviewMethod(cls,@"videoDataModel","@16@0:8") ||
       !HGAPreviewMethod(cls,@"distributionView","@16@0:8"))return;
    HGALandscapeEpisodeManagers=[NSMapTable weakToWeakObjectsMapTable];
    HGALandscapeEpisodeOriginalConfig=(void(*)(id,SEL,id))HGInstallVerifiedHook(cls,sel_registerName("configDistributionView:"),
        "v24@0:8@16",(IMP)HGALandscapeEpisodeConfigured,@"appearance");
}

static BOOL HGALandscapeEpisodeSwipeEnabled(UIView *player) {
    CGSize size=player.window.bounds.size;
    if(!HGALandscapeEpisodeOriginalConfig || size.width<=size.height ||
       !HGAppearanceFlag(@"gestures.landscapeRightEpisode"))return NO;
    if(HGAppearanceEnabled() && HGAppearanceFlag(@"player.disableEpisodeSwipe"))return NO;
    return YES;
}

static BOOL HGAPortraitEpisodeSwipeEnabled(UIView *player) {
    CGSize size=player.window.bounds.size;
    if(!HGALandscapeEpisodeOriginalConfig || !player.window || size.width>size.height)return NO;
    return !HGAppearanceFlag(@"player.disableEpisodeSwipe");
}

static BOOL HGAEpisodeSwipeGestureEnabled(UIView *player,BOOL portrait) {
    return portrait ? HGAPortraitEpisodeSwipeEnabled(player) : HGALandscapeEpisodeSwipeEnabled(player);
}

static id HGAEpisodeSwipeRouteForOrientation(UIView *player,BOOL portrait) {
    if(!HGAEpisodeSwipeGestureEnabled(player,portrait) ||
       HGAOwner(player).transitionCoordinator ||
       HGAOwner(player).navigationController.transitionCoordinator ||
       HGAWindowInManualClean(player.window))return nil;
    if(portrait) {
        Class detailCls=objc_lookUpClass("SSShortVideoDetailViewController");
        if(detailCls) {
            for(UIViewController *vc=HGAOwner(player);vc;vc=vc.parentViewController)
                if([vc isKindOfClass:detailCls])return nil;
        }
    }
    id model=HGReadObjectGetter(player,"videoDataModel");
    id manager=model ? [HGALandscapeEpisodeManagers objectForKey:model] : nil;
    if(!manager || HGReadObjectGetter(manager,"videoDataModel")!=model ||
       HGReadObjectGetter(HGReadObjectGetter(manager,"vcContext"),"currentPlayModel")!=model)return nil;
    UIView *entry=HGAViewGetter(manager,"distributionView",player);
    if(!entry || !HGAVisible(entry))return nil;
    BOOL series=NO;
    if(HGABoolGetter(manager,@"isSeriesEntryVisible",&series) && series)return manager;
    // The album variant uses the same native tap handler as books, reservations
    // and promotions. Only take it when its mounted title identifies episodes.
    UIView *content=HGAViewGetter(entry,"contentView",entry);
    UIView *title=HGAViewGetter(content,"titleView",content);
    id label=HGAViewGetter(title,"textLabel",title);
    NSString *text=HGReadObjectGetter(label,"text");
    if((![text isKindOfClass:NSString.class] || !text.length) &&
       HGAPreviewMethod(object_getClass(title),@"titleStringWithTextArray:","@24@0:8@16")) {
        NSArray *parts=HGReadObjectGetter(title,"textArray");
        if([parts isKindOfClass:NSArray.class])
            text=((id(*)(id,SEL,id))objc_msgSend)(title,sel_registerName("titleStringWithTextArray:"),parts);
    }
    if(![text isKindOfClass:NSString.class])return nil;
    text=[text stringByReplacingOccurrencesOfString:@" " withString:@""];
    BOOL episodes=[text hasPrefix:@"观看完整"] && ([text containsString:@"剧"] || [text containsString:@"集"]);
    return episodes || [text hasPrefix:@"合集·"] ? manager : nil;
}

@interface HGAPlayerGestures : NSObject <UIGestureRecognizerDelegate>
@property(nonatomic,weak) UIView *player;
@property(nonatomic,strong) UIPinchGestureRecognizer *pinch;
@property(nonatomic,strong) UITapGestureRecognizer *doubleTap;
@property(nonatomic,strong) UIPanGestureRecognizer *landscapeEpisode;
@property(nonatomic,strong) UIPanGestureRecognizer *portraitEpisode;
@property(nonatomic,weak) UIView *episodeHit;
@property(nonatomic,weak) id swipedModel;
@property(nonatomic) BOOL changedCleanMode;
@end

static BOOL HGAIsNativeHorizontalPushPan(UIGestureRecognizer *other,UIView *player) {
    if(![other isKindOfClass:UIPanGestureRecognizer.class] ||
       [other isKindOfClass:UIScreenEdgePanGestureRecognizer.class] ||
       [other isKindOfClass:NSClassFromString(@"HGAFixedChannelPan")])return NO;
    if([other.delegate isKindOfClass:HGAPlayerGestures.class])return NO;
    if([other.view isKindOfClass:UIScrollView.class] &&
       ((UIScrollView *)other.view).panGestureRecognizer==other)return NO;
    if([other.view.accessibilityIdentifier hasPrefix:@"honggo.appearance."])return NO;
    if(HGAIsPlayerProgressPan(other))return NO;
    return other.view && other.view.window && other.view.window==player.window &&
        ([player isDescendantOfView:other.view] || [other.view isDescendantOfView:player]);
}
@implementation HGAPlayerGestures
- (UIView *)commentAction {
    Class cls=objc_lookUpClass("SSShortVideoRightInteractionCommentView");
    return cls ? HGAPlayerCommentAction(self.player,cls) : nil;
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture shouldReceiveTouch:(UITouch *)touch {
    if(gesture==self.landscapeEpisode || gesture==self.portraitEpisode) {
        if(HGAHomePagerCanPageLeft(self.player))return NO;
        CGPoint point=[touch locationInView:self.player.window];
        CGFloat width=CGRectGetWidth(self.player.window.bounds);
        self.episodeHit=touch.view;
        return point.x>32 && point.x<width-32 &&
            [touch locationInView:self.player].y<CGRectGetMaxY(self.player.bounds)-44;
    }
    if(gesture==self.doubleTap) {
        UIView *info=HGAViewGetter(self.player,"baseInfoView",self.player);
        UIView *left=HGAViewGetter(info,"leftContainer",info);
        if(left && HGAVisible(left) && !CGRectIsEmpty(left.bounds)) {
            CGRect leftRect=[left convertRect:left.bounds toView:self.player];
            if(CGRectContainsPoint(leftRect,[touch locationInView:self.player]))return NO;
        }
    }
    UIView *page=[HGACleanPages objectForKey:self.player.window].page;
    BOOL canRestore=gesture==self.pinch && page && [self.player isDescendantOfView:page];
    return (canRestore || HGAPlayerIsSeries(self.player)) && HGAPlayerGestureSurface(self.player,touch.view);
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gesture {
    if(gesture==self.landscapeEpisode || gesture==self.portraitEpisode) {
        BOOL portrait=(gesture==self.portraitEpisode);
        UIPanGestureRecognizer *pan=(UIPanGestureRecognizer *)gesture;
        CGPoint velocity=[pan velocityInView:self.player];
        CGPoint travel=[pan translationInView:self.player];
        CGFloat dx=fabs(velocity.x)>1.0 ? velocity.x : travel.x;
        CGFloat dy=fabs(velocity.x)>1.0 ? velocity.y : travel.y;
        return dx<-fabs(dy)*1.4 && !HGAHomePagerCanPageLeft(self.player) &&
            HGAPlayerGestureSurface(self.player,self.episodeHit) &&
            HGAEpisodeSwipeRouteForOrientation(self.player,portrait)!=nil;
    }
    if(gesture==self.doubleTap) {
        UIView *page=[HGACleanPages objectForKey:self.player.window].page;
        return HGAppearanceFlag(@"gestures.doubleTapComments") && !(page && [self.player isDescendantOfView:page]) &&
            [self commentAction];
    }
    return HGAppearanceFlag(@"gestures.pinchClean");
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture shouldRequireFailureOfGestureRecognizer:(UIGestureRecognizer *)other {
    // In portrait, let the host's native interactive push run first when enabled;
    // only fall back to distributionViewDidClick if native left-push does not trigger.
    if(gesture==self.portraitEpisode && HGAIsNativeHorizontalPushPan(other,self.player))return YES;
    return NO;
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture shouldBeRequiredToFailByGestureRecognizer:(UIGestureRecognizer *)other {
    if(gesture==self.landscapeEpisode || gesture==self.portraitEpisode) {
        BOOL portrait=(gesture==self.portraitEpisode);
        if(HGAHomePagerCanPageLeft(self.player) || !HGAEpisodeSwipeRouteForOrientation(self.player,portrait))return NO;
        if(![other isKindOfClass:UIPanGestureRecognizer.class] ||
           [other isKindOfClass:UIScreenEdgePanGestureRecognizer.class] || ![self.player isDescendantOfView:other.view])return NO;
        if([other isKindOfClass:NSClassFromString(@"HGAFixedChannelPan")])return YES;
        UIScrollView *pager=(id)other.view;
        return [pager isKindOfClass:UIScrollView.class] && pager.panGestureRecognizer==other &&
            pager.contentSize.width>CGRectGetWidth(pager.bounds)+1;
    }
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
- (void)swipedLeft:(UIPanGestureRecognizer *)gesture {
    if(gesture.state==UIGestureRecognizerStateBegan) {
        self.swipedModel=HGReadObjectGetter(self.player,"videoDataModel");
        return;
    }
    if(gesture.state!=UIGestureRecognizerStateEnded) {
        if(gesture.state==UIGestureRecognizerStateCancelled || gesture.state==UIGestureRecognizerStateFailed)
            self.swipedModel=nil;
        return;
    }
    id start=self.swipedModel;
    self.swipedModel=nil;
    CGPoint travel=[gesture translationInView:self.player];
    BOOL portrait=(gesture==self.portraitEpisode);
    if(!start || start!=HGReadObjectGetter(self.player,"videoDataModel") ||
       travel.x>-48 || -travel.x<=fabs(travel.y)*1.4 || HGAHomePagerCanPageLeft(self.player))return;
    id manager=HGAEpisodeSwipeRouteForOrientation(self.player,portrait);
    if(manager)((void(*)(id,SEL))objc_msgSend)(manager,sel_registerName("distributionViewDidClick"));
}
@end

static char HGAPlayerGesturesKey;
static void HGAUpdatePlayerGestures(UIView *player) {
    BOOL pinch=player.window && HGAppearanceFlag(@"gestures.pinchClean");
    BOOL tap=player.window && HGAppearanceFlag(@"gestures.doubleTapComments");
    BOOL landscapeEpisode=HGALandscapeEpisodeSwipeEnabled(player);
    BOOL portraitEpisode=HGAPortraitEpisodeSwipeEnabled(player);
    HGAPlayerGestures *state=objc_getAssociatedObject(player,&HGAPlayerGesturesKey);
    if(!state) {
        if(!pinch && !tap && !landscapeEpisode && !portraitEpisode)return;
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
    if(landscapeEpisode && !state.landscapeEpisode) {
        state.landscapeEpisode=[[UIPanGestureRecognizer alloc] initWithTarget:state action:@selector(swipedLeft:)];
        state.landscapeEpisode.maximumNumberOfTouches=1; state.landscapeEpisode.cancelsTouchesInView=NO;
        state.landscapeEpisode.name=@"Honggo.LandscapeLeftEpisode"; state.landscapeEpisode.delegate=state;
        [player addGestureRecognizer:state.landscapeEpisode];
    }else if(!landscapeEpisode && state.landscapeEpisode){[player removeGestureRecognizer:state.landscapeEpisode];state.landscapeEpisode=nil;}
    if(portraitEpisode && !state.portraitEpisode) {
        state.portraitEpisode=[[UIPanGestureRecognizer alloc] initWithTarget:state action:@selector(swipedLeft:)];
        state.portraitEpisode.maximumNumberOfTouches=1; state.portraitEpisode.cancelsTouchesInView=NO;
        state.portraitEpisode.name=@"Honggo.PortraitLeftEpisode"; state.portraitEpisode.delegate=state;
        [player addGestureRecognizer:state.portraitEpisode];
    }else if(!portraitEpisode && state.portraitEpisode){[player removeGestureRecognizer:state.portraitEpisode];state.portraitEpisode=nil;}
    if(!pinch && !tap && !landscapeEpisode && !portraitEpisode)objc_setAssociatedObject(player,&HGAPlayerGesturesKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
