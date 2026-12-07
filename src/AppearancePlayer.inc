// Keep the host's frame/bounds/center and UIView.transform entirely native.
// A borrowed TTPlayerView is laid out and reparented by the host; its frame is
// undefined while a nonidentity UIView transform is installed. Enlarge only
// the observed TTMetalView rendering subtree through its parent's compositor.
@interface HGAPlayerFillState : NSObject
@property(nonatomic) CATransform3D source;
@property(nonatomic) CATransform3D applied;
@property(nonatomic) BOOL ownsFill;
@property(nonatomic) BOOL hasChildFill;
@property(nonatomic) BOOL releasedClipping;
@property(nonatomic) BOOL sourceClipping;
@property(nonatomic) BOOL yieldedToHost;
@property(nonatomic) NSUInteger transferFlags;
@property(nonatomic) CFAbsoluteTime transferStartedAt;
@property(nonatomic) NSUInteger generation;
@property(nonatomic,weak) UIView *parent;
@property(nonatomic,weak) id<UIViewControllerTransitionCoordinator> transition;
@property(nonatomic,copy) NSString *lastStatus;
// Content identity resets compositor ownership when the native canvas is reused.
@property(nonatomic,weak) id contentModel;
@property(nonatomic) BOOL tracksModel;
@property(nonatomic) CGSize checkedLandscapePage;
@end
@implementation HGAPlayerFillState @end
static char HGAPlayerFillKey;
static HGAPlayerFillState *HGAPlayerState(UIView *view,BOOL create) {
    if(!view)return nil;
    HGAPlayerFillState *state=objc_getAssociatedObject(view,&HGAPlayerFillKey);
    if(!state && create) {
        state=[HGAPlayerFillState new];
        objc_setAssociatedObject(view,&HGAPlayerFillKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    return state;
}
static UIView *HGAPlayerCanvas(UIView *view) {
    Class canvasClass = objc_lookUpClass("FQVShortVideoPlayerCellView");
    for (NSUInteger i = 0; view && i < 13; i++, view = view.superview)
        if ([view isKindOfClass:canvasClass]) return view;
    return nil;
}
static BOOL HGAPadViewIsInPiP(UIView *view) {
    if(!view)return NO;
    UIWindow *win=view.window;
    if(win) {
        NSString *winCls=NSStringFromClass(win.class);
        if([winCls containsString:@"PGHosted"] || [winCls containsString:@"PiP"] ||
           [winCls containsString:@"PictureInPicture"])return YES;
    }
    Class pipContainerCls=objc_lookUpClass("FQVPiPPlayerContainer");
    for(UIView *node=view;node;node=node.superview) {
        if(pipContainerCls && [node isKindOfClass:pipContainerCls])return YES;
        if(!pipContainerCls) {
            NSString *cls=NSStringFromClass(node.class);
            if([cls containsString:@"PiPPlayerContainer"])return YES;
        }
    }
    return NO;
}
static BOOL HGAPruneStaleTransfer(UIView *view) {
    HGAPlayerFillState *state=HGAPlayerState(view,NO);
    if(!state || !state.transferFlags)return NO;
    if(view.window && view.superview && state.transferStartedAt>0 &&
       CFAbsoluteTimeGetCurrent()-state.transferStartedAt>0.22) {
        state.transferFlags=0;
        state.transferStartedAt=0;
        return NO;
    }
    return YES;
}
BOOL HGAppearancePlayerIsTransferring(UIView *view) {
    return HGAPruneStaleTransfer(view) || HGAPruneStaleTransfer(HGAPlayerCanvas(view));
}
static void HGAPlayerFillStatus(UIView *render,NSString *status,CGFloat zoom) {
    HGAPlayerFillState *state=HGAPlayerState(render,YES);
    if([state.lastStatus isEqual:status])return;
    state.lastStatus=status;
    if(HGEnhancedDiagnostics())HGLog(@"appearance.player-fill",@{
        @"mode":@"render-sublayers",@"status":status,@"scale":@(zoom),
        @"nativeViewTransform":@(CGAffineTransformIsIdentity(render.transform)),
        @"width":@(render.bounds.size.width),@"height":@(render.bounds.size.height)});
}
static void HGARestorePlayerFill(UIView *render) {
    HGAPlayerFillState *state=HGAPlayerState(render,NO);
    if(!state)return;
    BOOL owned=state.ownsFill && CATransform3DEqualToTransform(render.layer.sublayerTransform,state.applied);
    BOOL restoreClipping=state.releasedClipping && !render.layer.masksToBounds;
    CATransform3D source=state.source;
    BOOL sourceClipping=state.sourceClipping;
    // Relinquish ownership before any setter can synchronously call back.
    state.ownsFill=NO;state.releasedClipping=NO;state.parent=nil;
    if(owned || restoreClipping) {
        [CATransaction begin];[CATransaction setDisableActions:YES];
        if(owned)render.layer.sublayerTransform=source;
        if(restoreClipping)render.layer.masksToBounds=sourceClipping;
        [CATransaction commit];
    }
}
static void HGARegisterPlayerTransitionCompletion(UIView *render,id<UIViewControllerTransitionCoordinator> transition) {
    HGAPlayerFillState *state=HGAPlayerState(render,YES);
    if(state.transition==transition)return;
    state.transition=transition;
    NSUInteger generation=state.generation;
    __weak UIView *weakRender=render;
    __weak UIView *weakParent=render.superview;
    __weak id<UIViewControllerTransitionCoordinator> weakTransition=transition;
    // A completion may be retained even when no animation was queued.
    [transition animateAlongsideTransition:nil completion:^(id<UIViewControllerTransitionCoordinatorContext> context) {
        UIView *view=weakRender;
        HGAPlayerFillState *current=HGAPlayerState(view,NO);
        if(!current || current.transition!=weakTransition || current.generation!=generation)return;
        current.transition=nil;
        if(view.window && view.superview==weakParent)[view setNeedsLayout];
    }];
}
static BOOL HGAWaitForPlayerTransition(UIView *render,UIView *canvas) {
    UIViewController *owner=HGAOwner(canvas);
    id<UIViewControllerTransitionCoordinator> transition=owner.transitionCoordinator;
    if(!transition)return NO;
    // Interface rotation updates window/canvas/render bounds inside the rotation
    // pass without view transforms; keep compositor fill active during rotation
    // instead of dropping to 1.0x and snapping 1 frame after settlement.
    if(!CGAffineTransformIsIdentity(transition.targetTransform)) {
        HGARegisterPlayerTransitionCompletion(render,transition);
        return NO;
    }
    // A push/pop slides the containing controllers (or lends FQVPlayer to the
    // dedicated placeholder controller). Once attached, fill its canvas smoothly.
    if(transition.presentationStyle==UIModalPresentationNone || transition.presentationStyle==UIModalPresentationCustom) {
        if(canvas && canvas==HGPlayerPlaceholderPage(render.superview))return NO;
        if(HGVideoBackdropIsNavigationTransition(transition,owner)) {
            UIViewController *from=[transition viewControllerForKey:UITransitionContextFromViewControllerKey];
            UIViewController *to=[transition viewControllerForKey:UITransitionContextToViewControllerKey];
            if(from && to && from.presentingViewController!=to && to.presentingViewController!=from)return NO;
        }
    }
    HGARegisterPlayerTransitionCompletion(render,transition);
    return YES;
}
static void HGAPreparePlayerTransfer(UIView *view,SEL selector) {
    HGAPlayerFillState *state=HGAPlayerState(view,YES);
    state.transferFlags|=selector==@selector(willMoveToSuperview:)?1u:2u;
    state.transferStartedAt=CFAbsoluteTimeGetCurrent();
    state.generation++;state.transition=nil;state.yieldedToHost=NO;
    HGARestorePlayerFill(view);
    if([NSStringFromClass(view.class) isEqual:@"FQVShortVideoPlayerCellView"] && state.hasChildFill) {
        state.hasChildFill=NO;
        for(UIView *child in HGADescendants(view,100))
            if([NSStringFromClass(child.class) isEqual:@"TTPlayerView"]) {
                HGAPlayerFillState *childState=HGAPlayerState(child,YES);
                childState.generation++;
                childState.transition=nil;childState.yieldedToHost=NO;
                HGARestorePlayerFill(child);
            }
    }
}
static void HGAFinishPlayerTransfer(UIView *view,SEL selector) {
    HGAPlayerFillState *state=HGAPlayerState(view,NO);
    if(!state)return;
    state.transferFlags&=~(selector==@selector(didMoveToSuperview)?1u:2u);
    if(view.superview && view.window)state.transferFlags=0;
    if(!state.transferFlags)state.transferStartedAt=0;
}
static BOOL HGAIsKnownMetalSurface(UIView *view) {
    if(!view)return NO;
    Class metal=objc_lookUpClass("TTMetalView");
    Class metalNew=objc_lookUpClass("TTMetalViewNew");
    Class metalVP=objc_lookUpClass("TTMetalViewVP");
    return (metal && [view isKindOfClass:metal]) ||
        (metalNew && [view isKindOfClass:metalNew]) ||
        (metalVP && [view isKindOfClass:metalVP]);
}
static BOOL HGAHasKnownPlayerSurface(UIView *render) {
    // This hierarchy is present in the supplied 7.4.3.33 scene. Do not zoom
    // unknown renderers, mixed overlays, a host-owned layer mask or a custom
    // compositor transform. Keeping native size is the safe compatibility path.
    if(render.subviews.count!=1 || render.layer.sublayers.count!=1 || render.layer.mask)return NO;
    UIView *surface=render.subviews.firstObject;
    if(!HGAIsKnownMetalSurface(surface) ||
       surface.layer!=render.layer.sublayers.firstObject || surface.hidden || surface.alpha<=0.01 ||
       !CGPointEqualToPoint(render.layer.anchorPoint,CGPointMake(0.5,0.5)))return NO;
    // The supplied R12/iPad scenes have up to ~0.65-point Metal overscan on edges.
    // Accept sub-1.5pt edge alignment, or an active landscape resize transition
    // (e.g. closing iPad split comments where TTMetalView lags TTPlayerView by
    // one layout pass) so fill updates smoothly instead of dropping to 1.0x.
    CGFloat pixel=MAX(1.5,1.0/MAX(1.0,render.traitCollection.displayScale)+0.01);
    CGRect a=surface.frame,b=render.bounds;
    BOOL aligned=fabs(CGRectGetMinX(a)-CGRectGetMinX(b))<=pixel &&
        fabs(CGRectGetMaxX(a)-CGRectGetMaxX(b))<=pixel &&
        fabs(CGRectGetMinY(a)-CGRectGetMinY(b))<=pixel &&
        fabs(CGRectGetMaxY(a)-CGRectGetMaxY(b))<=pixel;
    if(aligned)return YES;
    // A genuinely inset/cropped surface has a shifted origin; only tolerate
    // live resize lag where TTMetalView remains anchored at (0,0) while its
    // size catches up to TTPlayerView.bounds (e.g. closing split comments).
    if(fabs(CGRectGetMinX(a)-CGRectGetMinX(b))>pixel || fabs(CGRectGetMinY(a)-CGRectGetMinY(b))>pixel)return NO;
    if(a.size.width<120 || a.size.height<90 || b.size.width<120 || b.size.height<90)return NO;
    if(a.size.width>a.size.height && b.size.width>b.size.height &&
       a.size.width>=b.size.width*0.45 && a.size.width<=b.size.width*1.65 &&
       a.size.height>=b.size.height*0.45 && a.size.height<=b.size.height*1.65) {
        return YES;
    }
    CGFloat ra=a.size.width/a.size.height,rb=b.size.width/b.size.height;
    return a.size.width>a.size.height && fabs(ra-rb)<=0.06 &&
        a.size.width>=b.size.width*0.50 && a.size.width<=b.size.width*1.55;
}
static BOOL HGAPlayerLandscapeSize(CGSize size) {
    return isfinite(size.width) && isfinite(size.height) && size.height>0 && size.width>size.height;
}
static BOOL HGAPlayerCanvasIsLandscapeSplit(UIView *canvas,UIWindow *window) {
    if(!canvas || !window || !HGAPlayerLandscapeSize(window.bounds.size))return NO;
    CGSize w=window.bounds.size,c=canvas.bounds.size;
    return MIN(w.width,w.height)>=600.0 && c.height>=w.height-160.0 &&
        c.width>=w.width*0.50 && c.width<w.width-100.0;
}
static CGRect HGALandscapeFeedFullCanvasRect(UIView *canvas) {
    CGRect base=canvas.bounds;
    UIWindow *window=canvas.window;
    if(!window || !HGAPlayerLandscapeSize(window.bounds.size) ||
       MIN(window.bounds.size.width,window.bounds.size.height)<600.0)return base;
    BOOL keepSplitFull=HGAPadKeepFullscreenOnLandscapeSplit(canvas,NULL);
    if(keepSplitFull && base.size.width<window.bounds.size.width-1.0)
        base.size.width=window.bounds.size.width;
    if(!(HGIsEnabled(HGGlass) || HGAppearanceDockEnabled()))return base;
    Class feedCls=objc_lookUpClass("FQVCollectionView");
    UICollectionView *feed=nil;
    for(UIView *node=canvas.superview;node && node!=window;node=node.superview) {
        if(feedCls && [node isKindOfClass:feedCls] && [node isKindOfClass:UICollectionView.class]) {
            feed=(UICollectionView *)node;
            break;
        }
    }
    UIView *parent=feed.superview;
    if(!feed || !parent || feed.layer.mask)return base;
    if((!keepSplitFull && fabs(CGRectGetWidth(base)-CGRectGetWidth(feed.bounds))>0.75) ||
       fabs(CGRectGetHeight(base)-CGRectGetHeight(feed.bounds))>0.75 ||
       fabs(CGRectGetMinX(feed.frame)-CGRectGetMinX(parent.bounds))>0.75 ||
       fabs(CGRectGetMinY(feed.frame)-CGRectGetMinY(parent.bounds))>0.75 ||
       fabs(CGRectGetMaxX(feed.frame)-CGRectGetMaxX(parent.bounds))>0.75)return base;
    CGFloat extra=CGRectGetMaxY(parent.bounds)-CGRectGetMaxY(feed.frame);
    if(extra<=0.75 || extra>160.0)return base;
    CGRect parentInWin=[parent convertRect:parent.bounds toView:window];
    if(fabs(CGRectGetMinY(parentInWin)-CGRectGetMinY(window.bounds))>0.75 ||
       fabs(CGRectGetMaxY(parentInWin)-CGRectGetMaxY(window.bounds))>0.75)return base;
    Class tabCtrlCls=objc_lookUpClass("SSTabBarController");
    BOOL inHomeTab=NO;
    for(UIResponder *resp=feed.nextResponder;resp;resp=resp.nextResponder) {
        if((tabCtrlCls && [resp isKindOfClass:tabCtrlCls]) || [resp isKindOfClass:UITabBarController.class]) {
            inHomeTab=YES;
            break;
        }
    }
    if(!inHomeTab)return base;
    base.size.height+=extra;
    return base;
}
static void HGAApplyFullScreen(UIView *render) {
    HGAPlayerFillState *state=HGAPlayerState(render,NO);
    UIView *canvas=HGAPlayerCanvas(render);
    if(!canvas && render.window) {
        UIView *placeholder=HGPlayerPlaceholderPage(render.superview);
        CGSize winSize=render.window.bounds.size;
        if(placeholder &&
           fabs(CGRectGetWidth(placeholder.bounds)-winSize.width)<=2.0 &&
           winSize.height-CGRectGetHeight(placeholder.bounds)>=-2.0 &&
           winSize.height-CGRectGetHeight(placeholder.bounds)<=160.0 &&
           fabs(CGRectGetMinX(render.superview.frame))<=2.0 &&
           fabs(CGRectGetMinY(render.superview.frame))<=2.0 &&
           fabs(CGRectGetWidth(render.superview.frame)-CGRectGetWidth(placeholder.bounds))<=2.0 &&
           CGRectGetHeight(placeholder.bounds)-CGRectGetHeight(render.superview.frame)>=-2.0 &&
           CGRectGetHeight(placeholder.bounds)-CGRectGetHeight(render.superview.frame)<=160.0)
            canvas=placeholder;
    }
    HGAPlayerFillState *canvasState=HGAPlayerState(canvas,NO);
    // Keep the existing preference key so an upgrade preserves the setting,
    // but fill is now strictly limited to landscape playback. A wide video
    // embedded in a portrait feed must never be enlarged by this preference.
    if(!HGAppearanceEnabled() || !HGAppearanceFlag(@"player.fullscreen")) {
        HGARestorePlayerFill(render);state.yieldedToHost=NO;return;
    }
    if(!render.window || state.transferFlags || HGAPadViewIsInPiP(render)) {
        HGARestorePlayerFill(render);return;
    }
    // Window, playback canvas and known native video geometry must all agree.
    // This also releases an owned fill as soon as a rotation returns to portrait.
    // Keep fill continuous while an iPad landscape split pane (e.g. comments)
    // narrows the canvas, and skip transient portrait-width renderers mid-rotation.
    BOOL landscapeCanvas=HGAPlayerLandscapeSize(canvas.bounds.size) ||
        HGAPlayerCanvasIsLandscapeSplit(canvas,render.window);
    BOOL stalePortraitRender=fabs(render.bounds.size.width-render.window.bounds.size.height)<=2.0 &&
        render.bounds.size.width<canvas.bounds.size.width-100.0;
    if(!canvas || canvasState.transferFlags || !CGAffineTransformIsIdentity(render.transform) ||
        !HGAPlayerLandscapeSize(render.window.bounds.size) ||
        !landscapeCanvas || stalePortraitRender ||
        !HGAPlayerLandscapeSize(render.bounds.size)) {
        HGARestorePlayerFill(render);return;
    }
    for(UIView *node=render.superview;node;node=node.superview) {
        if(!CGAffineTransformIsIdentity(node.transform)){HGARestorePlayerFill(render);return;}
        if(node==canvas)break;
    }
    if(HGAWaitForPlayerTransition(render,canvas)){HGARestorePlayerFill(render);return;}
    CGSize native=render.bounds.size;
    CGFloat pixel=1/MAX(1,render.traitCollection.displayScale)+0.01;
    if(native.width<120 || native.height<90 || native.width-native.height<=pixel) {
        HGARestorePlayerFill(render);return;
    }
    if(!HGAHasKnownPlayerSurface(render)) {
        HGARestorePlayerFill(render);HGAPlayerFillStatus(render,@"native-unknown-surface",1);return;
    }
    state=HGAPlayerState(render,YES);
    if(state.ownsFill && (!CATransform3DEqualToTransform(render.layer.sublayerTransform,state.applied) ||
            render.layer.masksToBounds)) {
        // A host overwrite, including identity, wins for this attachment.
        // Never compete with a native compositor by writing on every layout.
        state.yieldedToHost=YES;HGARestorePlayerFill(render);
    }
    if(state.yieldedToHost) {HGAPlayerFillStatus(render,@"native-host-override",1);return;}
    if(state.ownsFill && state.parent!=render.superview)HGARestorePlayerFill(render);
    CATransform3D source=state.ownsFill?state.source:render.layer.sublayerTransform;
    if(!CATransform3DIsIdentity(source)) {
        HGARestorePlayerFill(render);HGAPlayerFillStatus(render,@"native-host-compositor",1);return;
    }
    CGRect targetCanvasRect=HGALandscapeFeedFullCanvasRect(canvas);
    CGRect rect=[canvas convertRect:targetCanvasRect toView:render.superview];
    CGFloat zoom=MAX(rect.size.width/native.width,rect.size.height/native.height);
    CGFloat x=CGRectGetMidX(rect)-render.center.x,y=CGRectGetMidY(rect)-render.center.y;
    if(!isfinite(zoom)||!isfinite(x)||!isfinite(y)||zoom<1||zoom>6.0) {HGARestorePlayerFill(render);return;}
    if(fabs(zoom-1)<0.001 && fabs(x)<0.001 && fabs(y)<0.001) {HGARestorePlayerFill(render);return;}
    CATransform3D next=CATransform3DMakeScale(zoom,zoom,1);next.m41=x;next.m42=y;
    state.source=source;state.applied=next;state.ownsFill=YES;state.parent=render.superview;
    HGAPlayerState(canvas,YES).hasChildFill=YES;
    [CATransaction begin];[CATransaction setDisableActions:YES];
    if(!CATransform3DEqualToTransform(render.layer.sublayerTransform,next))render.layer.sublayerTransform=next;
    // The original view rect stays native; release only this renderer's crop
    // while its known video subtree is enlarged. The canvas still clips pages.
    if(render.layer.masksToBounds) {
        state.sourceClipping=YES;state.releasedClipping=YES;render.layer.masksToBounds=NO;
    }
    [CATransaction commit];
    HGAPlayerFillStatus(render,@"applied",zoom);
}

BOOL HGAppearancePlayerEnsureLandscapeFill(UIView *renderer) {
    if(![renderer isKindOfClass:UIView.class] || ![NSStringFromClass(renderer.class) isEqual:@"TTPlayerView"])return NO;
    HGAApplyFullScreen(renderer);
    HGAPlayerFillState *state=HGAPlayerState(renderer,NO);
    return state.ownsFill && !renderer.hidden && renderer.alpha>0.01;
}

static void HGAResetPlayerFillState(UIView *canvas) {
    HGAPlayerFillState *state=HGAPlayerState(canvas,NO);
    state.contentModel=nil;state.tracksModel=NO;
    if(!state.hasChildFill)return;
    state.hasChildFill=NO;
    for(UIView *render in HGADescendants(canvas,100))
        if([NSStringFromClass(render.class) isEqual:@"TTPlayerView"]) {
            HGAPlayerFillState *fill=HGAPlayerState(render,NO);
            fill.generation++;fill.transition=nil;fill.yieldedToHost=NO;
            HGARestorePlayerFill(render);
        }
}
static void HGAPlayerModelWillChange(UIView *canvas,id model) {
    HGAPlayerFillState *state=HGAPlayerState(canvas,YES);
    // Model identity is used in memory only. Do not retain or log content.
    if(!state.tracksModel || state.contentModel!=model) {
        HGVideoBackdropPrepareRendererTransfer(canvas);
        HGAResetPlayerFillState(canvas);
    }
    state.contentModel=model;state.tracksModel=YES;
}
