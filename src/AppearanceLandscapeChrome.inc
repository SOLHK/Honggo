// Landscape control surfaces confirmed in Eggplant 7.4.3.33. The native
// buttons, recognizers, title and scrub rail stay in their original views.
static NSDictionary<NSString *,NSArray<NSString *> *> *HGALandscapeTargetGetters(void) {
    static NSDictionary *getters;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        getters=@{
            @"FQVShortVideoPlayerLandscapeBaseInfoView":@[@"moreBtn",@"nextBtn"],
            @"FQVShortVideoPlayerLandscapeBaseControlView":@[@"screenLockBtn"],
            @"FQVShortVideoLandscapeNavBar":@[],
            @"FQVLandscapeVolumeButton":@[],
            @"FQVLandscapeBrightnessButton":@[],
            @"SSShortVideoLandscapeAutoInflowTipView":@[],
            @"FQVShortVideoLandscapeBottomRightView":@[@"playRateBtn",@"resolutionBtn",@"seriesBtn"],
            @"SSShortVideoLandscapeBizInteractionView":@[@"likeBtnView",@"commentBtnView",@"starBtnView",
                @"danmakuBtnView",@"danmakuInputView"]
        };
    });
    return getters;
}

static NSArray<NSString *> *HGALandscapeChromeClasses(void) {
    return HGALandscapeTargetGetters().allKeys;
}

static const CGFloat HGALandscapeButtonDiameter = 44;
static const CGFloat HGALandscapeGap = 10;
static const CGFloat HGALandscapeFooterLift = 2;
static const CGFloat HGALandscapeCompactFooterHeight = 40;
static const CGFloat HGALandscapeRowGap = 4;

// The host wins normal hit testing. The HUD can explicitly return this button
// for the extra rim of a nontracking playback option outside its native bounds.
@interface HGALandscapeButton : HGAPageGlassButton
@property(nonatomic,weak) UIButton *option;
- (void)activateOption;
@end
@implementation HGALandscapeButton
- (UIView *)hitTest:(CGPoint)point withEvent:(UIEvent *)event { return nil; }
- (void)activateOption {
    if (self.option.enabled) [self.option sendActionsForControlEvents:UIControlEventTouchUpInside];
}
@end

@interface HGALandscapeSurface : NSObject
@property(nonatomic,strong) HGALandscapeButton *glass;
@property(nonatomic,weak) UILabel *nativeOptionTitle;
@property(nonatomic,weak) UILabel *positionedLabel;
@property(nonatomic) CGRect hostLabelFrame;
@property(nonatomic) CGRect appliedLabelFrame;
@property(nonatomic) BOOL positionedTarget;
@property(nonatomic) CGPoint hostCenter;
@property(nonatomic) CGPoint appliedCenter;
@property(nonatomic,strong) UIColor *sourceBackground;
@property(nonatomic,weak) UIView *coveredPaint;
@property(nonatomic,weak) UILabel *counter;
@property(nonatomic,weak) UIView *counterIcon;
@property(nonatomic) BOOL clearsBackground;
@property(nonatomic) BOOL unclipped;
@property(nonatomic) BOOL clearedOpaque;
@end
@implementation HGALandscapeSurface
- (void)dealloc { [_glass removeFromSuperview]; }
@end
static char HGALandscapeSurfacesKey,HGALandscapeHitTargetsKey;
static UIView *(*HGALandscapeNativeHit)(UIView *,SEL,CGPoint,UIEvent *);

static UIView *HGALandscapeHit(UIView *hud,SEL cmd,CGPoint point,UIEvent *event) {
    UIView *native=HGALandscapeNativeHit(hud,cmd,point,event);
    if (!hud.window || hud.hidden || hud.alpha<=0.01 || !hud.userInteractionEnabled ||
        [native isKindOfClass:UIControl.class])return native;
    NSMapTable *targets=objc_getAssociatedObject(hud,&HGALandscapeHitTargetsKey);
    for(UIView *target in targets) {
        HGALandscapeButton *glass=[targets objectForKey:target];
        if (!glass.superview || ![glass isDescendantOfView:hud] || !HGAVisible(glass) ||
            (native && ![target isDescendantOfView:native]))continue;
        CGPoint p=[glass convertPoint:point fromView:hud];
        CGRect bounds=glass.bounds;
        if(!CGRectContainsPoint(bounds,p))continue;
        CGFloat radius=MIN(bounds.size.width,bounds.size.height)/2;
        CGFloat cx=MAX(CGRectGetMinX(bounds)+radius,MIN(p.x,CGRectGetMaxX(bounds)-radius));
        CGFloat cy=MAX(CGRectGetMinY(bounds)+radius,MIN(p.y,CGRectGetMaxY(bounds)-radius));
        if(hypot(p.x-cx,p.y-cy)>radius)continue;
        // Ask the original implementation who owns the control center. This
        // keeps a native long press, icon tap, and any covering overlay intact.
        CGPoint center=[target convertPoint:CGPointMake(CGRectGetMidX(target.bounds),CGRectGetMidY(target.bounds)) toView:hud];
        UIView *owner=HGALandscapeNativeHit(hud,cmd,center,event);
        if (!owner || ![owner isDescendantOfView:target])continue;
        if (glass.option && owner==glass.option && glass.option.enabled &&
            ![owner pointInside:[owner convertPoint:point fromView:hud] withEvent:event])return glass;
        return owner;
    }
    return native;
}

// A model refresh may change only the width. Don't adopt our last x/y as
// native coordinates when the host rewrites a different part of the frame.
static void HGALandscapePositionLabel(HGALandscapeSurface *state, UILabel *label, CGRect slot, BOOL centered) {
    UILabel *previous = state.positionedLabel;
    if (previous) {
        CGRect native=previous.frame, applied=state.appliedLabelFrame;
        if (native.origin.x==applied.origin.x) native.origin.x=state.hostLabelFrame.origin.x;
        if (native.origin.y==applied.origin.y) native.origin.y=state.hostLabelFrame.origin.y;
        if (native.size.width==applied.size.width) native.size.width=state.hostLabelFrame.size.width;
        if (previous!=label && !CGRectEqualToRect(previous.frame,native)) previous.frame=native;
        state.hostLabelFrame=native;
    }
    if (!label) { state.positionedLabel = nil; return; }
    if (previous!=label) state.hostLabelFrame=label.frame;
    CGRect adjusted = state.hostLabelFrame;
    adjusted.origin.y=CGRectGetMidY(slot)-adjusted.size.height/2;
    if (centered) {
        CGFloat textWidth=ceil([label sizeThatFits:CGSizeMake(CGFLOAT_MAX,adjusted.size.height)].width);
        adjusted.size.width=MIN(CGRectGetWidth(slot),textWidth>0 ? textWidth : adjusted.size.width);
        adjusted.origin.x=CGRectGetMidX(slot)-adjusted.size.width/2;
    } else {
        adjusted.origin.x=MAX(adjusted.origin.x,CGRectGetMinX(slot));
        adjusted.size.width=MIN(adjusted.size.width,MAX(0,CGRectGetMaxX(slot)-adjusted.origin.x));
    }
    state.positionedLabel = label;
    state.appliedLabelFrame = adjusted;
    if (!CGRectEqualToRect(label.frame, adjusted)) label.frame = adjusted;
}

static UILabel *HGALandscapeInputLabel(UIView *root,UIView *input) {
    UIView *label=HGAViewGetter(root,"danmakuInputLabel",input);
    if ([label isKindOfClass:UILabel.class]) return (UILabel *)label;
    // Some hosts expose just the input container. Accept only an unambiguous
    // static label, never the internal label of a button or editor.
    if ([input isKindOfClass:UITextField.class] || [input isKindOfClass:UITextView.class] ||
        [input isKindOfClass:UIButton.class]) return nil;
    UILabel *candidate=nil;
    for (UIView *child in input.subviews) {
        if (![child isKindOfClass:UILabel.class] || child.hidden) continue;
        if (candidate) return nil;
        candidate=(UILabel *)child;
    }
    return candidate;
}

// Host layout can rewrite just one axis (for example when the brightness
// slider expands). Remember each native coordinate independently.
static void HGALandscapeOffsetTarget(HGALandscapeSurface *state,UIView *target,CGFloat dx,CGFloat dy) {
    CGPoint current=target.center, source=state.hostCenter;
    if (!state.positionedTarget || current.x!=state.appliedCenter.x) source.x=current.x;
    if (!state.positionedTarget || current.y!=state.appliedCenter.y) source.y=current.y;
    CGPoint placed=CGPointMake(source.x+dx,source.y+dy);
    state.hostCenter=source;
    state.appliedCenter=placed;
    state.positionedTarget=dx!=0 || dy!=0;
    if (!CGPointEqualToPoint(placed,current)) target.center=placed;
}

static void HGARestoreLandscapeSurface(UIView *target,HGALandscapeSurface *state) {
    if(state.clearsBackground && [target.backgroundColor isEqual:UIColor.clearColor])
        target.backgroundColor=state.sourceBackground;
    if(state.unclipped)target.clipsToBounds=YES;
    if(state.clearedOpaque)target.opaque=YES;
    HGASetHidden(state.coveredPaint,NO);
    HGARestoreGeometry(state.counter);
    HGARestoreGeometry(state.counterIcon);
    HGALandscapePositionLabel(state,nil,CGRectZero,NO);
    if(state.positionedTarget)HGALandscapeOffsetTarget(state,target,0,0);
    HGASetHidden(state.nativeOptionTitle,NO);
    [state.glass.press.view removeGestureRecognizer:state.glass.press];
    [state.glass removeFromSuperview];
}

static void HGAPlaceLandscapeSurface(UIView *target,CGRect frame,BOOL inside,HGALandscapeSurface *state) {
    if(!state.glass) {
        state.glass=[[HGALandscapeButton alloc] initWithFrame:frame];
        state.glass.accessibilityIdentifier=@"honggo.appearance.landscape.chrome";
        state.glass.accessibilityElementsHidden=YES;
        state.glass.isAccessibilityElement=NO;
        state.glass.userInteractionEnabled=NO;
        state.glass.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
        state.glass.press=[[HGAPageButtonPress alloc] initWithTarget:nil action:NULL];
        state.glass.press.button=state.glass;
        state.glass.press.cancelsTouchesInView=NO;
        state.glass.press.delaysTouchesEnded=NO;
    }
    if(!state.clearsBackground || ![target.backgroundColor isEqual:UIColor.clearColor])
        state.sourceBackground=target.backgroundColor;
    state.clearsBackground=YES;
    if(target.opaque){state.clearedOpaque=YES;target.opaque=NO;}
    if(![target.backgroundColor isEqual:UIColor.clearColor])target.backgroundColor=UIColor.clearColor;
    HGAPageGlassButton *glass=state.glass;
    HGAConfigurePageButton(glass,HGALiquidButtonMaterial(),nil);
    UIButtonConfiguration *config=glass.configuration;
    UIBackgroundConfiguration *background=config.background;
    if (!NSDirectionalEdgeInsetsEqualToDirectionalEdgeInsets(background.backgroundInsets,NSDirectionalEdgeInsetsZero)) {
        background.backgroundInsets=NSDirectionalEdgeInsetsZero;
        config.background=background;
        glass.configuration=config;
    }
    if(!CGRectEqualToRect(glass.frame,frame))glass.frame=frame;
    UIView *pressHost=target.userInteractionEnabled ? target : target.superview;
    if(pressHost && glass.press.view!=pressHost)[pressHost addGestureRecognizer:glass.press];
    if(inside) {
        // Keep the glass with controls that have separate foreground views so
        // it follows their native hide and scale animations.
        if(target.clipsToBounds){state.unclipped=YES;target.clipsToBounds=NO;}
        if(glass.superview!=target)[target insertSubview:glass atIndex:0];
    } else if(glass.superview!=target.superview) {
        // A sibling sits behind UIImageView's own pixels as well as descendants.
        [target.superview insertSubview:glass belowSubview:target];
    }
    UIView *hud=HGAAncestorNamed(target,@"FQVShortVideoPlayerLandscapeBaseControlView");
    if(hud) {
        NSMapTable *targets=objc_getAssociatedObject(hud,&HGALandscapeHitTargetsKey);
        if(!targets) {
            targets=[NSMapTable weakToWeakObjectsMapTable];
            objc_setAssociatedObject(hud,&HGALandscapeHitTargetsKey,targets,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        if([targets objectForKey:target]!=glass)[targets setObject:glass forKey:target];
    }
    BOOL hidden=!inside && (target.hidden || target.alpha<0.01);
    if(glass.hidden!=hidden)glass.hidden=hidden;

}

// Take half the distance to either neighbouring center. Both buttons may grow
// without crossing this midpoint, even with a fourth arranged item or a compact row.
static CGFloat HGALandscapeSlotWidth(UIView *target, NSArray<UIView *> *peers, CGFloat preferred) {
    UIView *parent=target.superview;
    CGFloat center=CGRectGetMidX([target convertRect:target.bounds toView:parent]);
    CGFloat width=preferred;
    for (UIView *other in peers) {
        if (other==target || other.hidden || CGRectIsEmpty(other.bounds)) continue;
        CGFloat distance=fabs(CGRectGetMidX([other convertRect:other.bounds toView:parent])-center);
        width=MIN(width,MAX(0,distance-HGALandscapeGap));
    }
    return width;
}

// On the compact player the next glyph sits directly above Like, only 40pt
// between centers. Measure in the info view before applying any footer lift so
// repeated passes and the two independently refreshed footer groups agree.
static CGFloat HGALandscapeRowDistance(UIView *info) {
    UIView *next=HGAViewGetter(info,"nextBtn",info);
    if (!next || next.hidden || CGRectIsEmpty(next.bounds) || next.bounds.size.width>HGALandscapeButtonDiameter)
        return CGFLOAT_MAX;
    UIView *left=HGAViewGetter(info,"bottomLeftView",info);
    UIView *like=HGAViewGetter(left,"likeBtnView",left);
    if (!like || like.hidden || CGRectIsEmpty(like.bounds)) return CGFLOAT_MAX;
    NSMapTable *states=objc_getAssociatedObject(left,&HGALandscapeSurfacesKey);
    HGALandscapeSurface *state=[states objectForKey:like];
    CGPoint center=like.center;
    if (state.positionedTarget && center.y==state.appliedCenter.y) center.y=state.hostCenter.y;
    CGPoint lower=[like.superview convertPoint:center toView:info];
    CGPoint upper=[next.superview convertPoint:next.center toView:info];
    if (fabs(lower.x-upper.x)>=HGALandscapeButtonDiameter || lower.y<=upper.y) return CGFLOAT_MAX;
    return lower.y-upper.y;
}

// Narrow layouts let the compact input and the first playback option approach
// from different containers. Reserve a shared boundary for both sets of glass.
static CGFloat HGALandscapeFooterDivider(UIView *root,BOOL options) {
    UIView *left=options ? nil : root,*right=options ? root : nil;
    for(UIView *other in root.superview.subviews) {
        if(other.hidden)continue;
        if(options && [other isKindOfClass:objc_lookUpClass("SSShortVideoLandscapeBizInteractionView")])left=other;
        if(!options && [other isKindOfClass:objc_lookUpClass("FQVShortVideoLandscapeBottomRightView")])right=other;
    }
    if(!left || !right)return NAN;
    CGFloat end=-CGFLOAT_MAX,start=CGFLOAT_MAX;
    for(NSString *name in @[@"likeBtnView",@"commentBtnView",@"starBtnView",@"danmakuBtnView",@"danmakuInputView",@"danmakuPublishBtn"]) {
        UIView *v=HGAViewGetter(left,name.UTF8String,left);
        if(v && !v.hidden && !CGRectIsEmpty(v.bounds))end=MAX(end,CGRectGetMaxX([v convertRect:v.bounds toView:root.superview]));
    }
    UIView *rate=HGAViewGetter(right,"playRateBtn",right);
    UIStackView *stack=[rate.superview isKindOfClass:UIStackView.class] ? (UIStackView *)rate.superview : nil;
    for(UIView *v in stack.arrangedSubviews) {
        if(!v.hidden && !CGRectIsEmpty(v.bounds))start=MIN(start,CGRectGetMinX([v convertRect:v.bounds toView:root.superview]));
    }
    return (end==-CGFLOAT_MAX || start==CGFLOAT_MAX) ? NAN : (end+start)/2;
}

static CGRect HGALandscapeSurfaceFrame(UIView *target,CGSize size,BOOL inside) {
    UIView *parent=inside ? target : target.superview;
    CGRect frame=[target convertRect:target.bounds toView:parent];
    CGRect padded=CGRectMake(CGRectGetMidX(frame)-size.width/2,CGRectGetMidY(frame)-size.height/2,size.width,size.height);
    return !inside && parent.clipsToBounds ? CGRectIntersection(padded,parent.bounds) : padded;
}

static void HGALandscapeOptionTitle(UIButton *button,HGALandscapeSurface *state) {
    // The host fixes some button frames at 34pt. Keep its title for accessibility
    // and actions, and draw the complete current title inside the wider native capsule.
    UILabel *host=button.titleLabel;
    if(state.glass.option!=button) {
        state.glass.option=button;
        state.glass.userInteractionEnabled=YES;
        [state.glass addTarget:state.glass action:@selector(activateOption) forControlEvents:UIControlEventTouchUpInside];
    }
    if (state.nativeOptionTitle != host) HGASetHidden(state.nativeOptionTitle,NO);
    state.nativeOptionTitle=host;
    HGASetHidden(host,YES);
    NSAttributedString *title=button.currentAttributedTitle;
    if (!title.length) title=[[NSAttributedString alloc] initWithString:button.currentTitle ?: @""
        attributes:@{NSFontAttributeName:host.font, NSForegroundColorAttributeName:[button titleColorForState:button.state] ?: UIColor.whiteColor}];
    UIButtonConfiguration *config=state.glass.configuration;
    if (![config.attributedTitle isEqual:title]) {
        config.attributedTitle=title;
        config.contentInsets=NSDirectionalEdgeInsetsMake(0,7,0,7);
        config.titleLineBreakMode=NSLineBreakByClipping;
        state.glass.configuration=config;
    }
    state.glass.titleLabel.adjustsFontSizeToFitWidth=YES;
    state.glass.titleLabel.minimumScaleFactor=0.55;
}

static void HGAPlaceLandscapeCounter(UIView *target,UILabel *counter,UIView *icon,HGALandscapeSurface *state) {
    CGRect ink=counter ? [counter textRectForBounds:counter.bounds limitedToNumberOfLines:counter.numberOfLines] : CGRectZero;
    if(counter.superview!=target || icon.superview!=target || counter.hidden ||
        CGRectIsEmpty(ink) || CGRectIsEmpty(icon.bounds)) {
        counter=nil;icon=nil;
    }
    if(state.counter!=counter)HGARestoreGeometry(state.counter);
    if(state.counterIcon!=icon)HGARestoreGeometry(state.counterIcon);
    state.counter=counter;state.counterIcon=icon;
    if(!counter)return;
    CGFloat midX=CGRectGetMidX(target.bounds),midY=CGRectGetMidY(target.bounds);
    CGFloat iconScale=MIN(1,22/MAX(CGRectGetWidth(icon.bounds),CGRectGetHeight(icon.bounds)));
    // Center the original glyph above its count. Align the text's ink instead
    // of the original label frame, which is offset over the icon's corner.
    HGASetGeometry(icon,midX-icon.center.x,midY-7-icon.center.y,iconScale);
    CGFloat textScale=MIN(1,MIN(32/CGRectGetWidth(ink),12/CGRectGetHeight(ink)));
    CGFloat inkX=(CGRectGetMidX(ink)-CGRectGetMidX(counter.bounds))*textScale;
    CGFloat inkY=(CGRectGetMidY(ink)-CGRectGetMidY(counter.bounds))*textScale;
    HGASetGeometry(counter,midX-counter.center.x-inkX,midY+11-counter.center.y-inkY,textScale);
}

static void HGALandscapeApplyView(UIView *root) {
    NSString *kind=nil;
    NSDictionary<NSString *,NSArray<NSString *> *> *getters=HGALandscapeTargetGetters();
    for(Class cls=object_getClass(root);cls && cls!=UIView.class;cls=class_getSuperclass(cls)) {
        NSString *name=NSStringFromClass(cls);
        if(getters[name]) {kind=name;break;}
    }
    if(!kind)return;
    BOOL options=[kind isEqual:@"FQVShortVideoLandscapeBottomRightView"];
    NSMapTable<UIView *,HGALandscapeSurface *> *states=objc_getAssociatedObject(root,&HGALandscapeSurfacesKey);
    // Native landscape builds its HUD before revealing it through alpha-only
    // animations. Its original controls and groups own visibility.
    BOOL enabled=HGAppearanceEnabled() && HGAppearanceFlag(@"player.controlsGlass") && root.window;
    if(!enabled) {
        for(UIView *target in states)HGARestoreLandscapeSurface(target,[states objectForKey:target]);
        if(states)objc_setAssociatedObject(root,&HGALandscapeSurfacesKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        return;
    }

    HGARegisterView(root);
    BOOL control=[kind isEqual:@"FQVShortVideoPlayerLandscapeBaseControlView"];
    BOOL info=[kind isEqual:@"FQVShortVideoPlayerLandscapeBaseInfoView"];
    BOOL biz=[kind isEqual:@"SSShortVideoLandscapeBizInteractionView"];
    BOOL adjustmentButton=[kind isEqual:@"FQVLandscapeVolumeButton"] || [kind isEqual:@"FQVLandscapeBrightnessButton"];
    BOOL inflow=[kind isEqual:@"SSShortVideoLandscapeAutoInflowTipView"];
    if(control) {
        HGALandscapeApplyView(HGAViewGetter(root,"infoView",root));
        Class volumeClass=NSClassFromString(@"FQVLandscapeVolumeButton");
        Class brightnessClass=NSClassFromString(@"FQVLandscapeBrightnessButton");
        Class overlayClass=NSClassFromString(@"FQVTouchIgoringView");
        Class inflowClass=NSClassFromString(@"SSShortVideoLandscapeAutoInflowTipView");
        for(UIView *child in root.subviews) {
            if([child isKindOfClass:volumeClass] || [child isKindOfClass:brightnessClass])HGALandscapeApplyView(child);
            if([child isKindOfClass:overlayClass]) {
                for(UIView *entry in child.subviews)
                    if([entry isKindOfClass:inflowClass])HGALandscapeApplyView(entry);
            }
        }
    } else if(info) {
        HGALandscapeApplyView(HGAViewGetter(root,"navBar",root));
        HGALandscapeApplyView(HGAViewGetter(root,"bottomLeftView",root));
        HGALandscapeApplyView(HGAViewGetter(root,"bottomRightView",root));
    }

    NSMutableArray<UIView *> *targets=[NSMutableArray array];
    NSMapTable<UIView *,NSArray<UIView *> *> *counters=biz ? [NSMapTable strongToStrongObjectsMapTable] : nil;
    NSDictionary<NSString *,NSArray<NSString *> *> *countGetters=biz ? @{@"likeBtnView":@[@"likeCountLabel",@"likeIcon"],
        @"commentBtnView":@[@"commentCountLabel",@"commentIcon"],@"starBtnView":@[@"starCountLabel",@"starIcon"]} : nil;
    UIView *back=nil,*next=nil;
    UIView *input=nil,*inputPaint=nil;
    for(NSString *getter in getters[kind]) {
        UIView *target=HGAViewGetter(root,getter.UTF8String,root);
        if(!target || CGRectIsEmpty(target.bounds))continue;
        [targets addObject:target];
        NSArray<NSString *> *counterGetters=countGetters[getter];
        if(counterGetters) {
            UIView *label=HGAViewGetter(root,counterGetters[0].UTF8String,target);
            UIView *icon=HGAViewGetter(root,counterGetters[1].UTF8String,target);
            if([label isKindOfClass:UILabel.class] && icon)[counters setObject:@[label,icon] forKey:target];
        } else if(biz && [getter isEqual:@"danmakuInputView"]) {
            input=target;
            inputPaint=HGAViewGetter(root,"danmakuInputBGView",input);
        } else if(info && [getter isEqual:@"nextBtn"])next=target;
    }
    if(info) {
        back=HGAViewGetter(root,"navBackImageView",root);
        if(back && !CGRectIsEmpty(back.bounds))[targets addObject:back];
    } else if([kind isEqual:@"FQVShortVideoLandscapeNavBar"]) {
        id items=HGReadObjectGetter(root,"itemList");
        Class shareClass=NSClassFromString(@"SSShortVideoShareLandscapeNavBarItem");
        if([items isKindOfClass:NSArray.class]) {
            for(id item in items) {
                if(![item isKindOfClass:shareClass])continue;
                BOOL shown=NO;
                if(!HGABoolGetter(item,@"isShow",&shown) || !shown)continue;
                UIView *share=HGAViewGetter(item,"shareIconV",root);
                if(share && !CGRectIsEmpty(share.bounds))[targets addObject:share];
            }
        }
    } else if((adjustmentButton || inflow) && !CGRectIsEmpty(root.bounds)) {
        [targets addObject:root];
    }

    for(UIView *target in states.keyEnumerator.allObjects) {
        if([targets containsObject:target])continue;
        HGARestoreLandscapeSurface(target,[states objectForKey:target]);
        [states removeObjectForKey:target];
    }
    if(!targets.count)return;
    if(!states) {
        states=[NSMapTable weakToStrongObjectsMapTable];
        objc_setAssociatedObject(root,&HGALandscapeSurfacesKey,states,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    BOOL adjustment=control || adjustmentButton || inflow;
    CGFloat footerDivider=(biz || options) ? HGALandscapeFooterDivider(root,options) : NAN;
    UIView *playerInfo=info ? root : (biz || options) ? HGAAncestorNamed(root,@"FQVShortVideoPlayerLandscapeBaseInfoView") : nil;
    CGFloat rowDistance=playerInfo ? HGALandscapeRowDistance(playerInfo) : CGFLOAT_MAX;
    BOOL compact=rowDistance<HGALandscapeButtonDiameter+HGALandscapeRowGap+HGALandscapeFooterLift;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    for(UIView *target in targets) {
        if(!target.superview)continue;
        HGALandscapeSurface *state=[states objectForKey:target];
        if(!state){state=[HGALandscapeSurface new];[states setObject:state forKey:target];}
        if(target==back) HGALandscapeOffsetTarget(state,target,8,5);
        else if([kind isEqual:@"FQVShortVideoLandscapeNavBar"]) HGALandscapeOffsetTarget(state,target,-5,5);
        else if(info && target==HGAViewGetter(root,"moreBtn",root)) HGALandscapeOffsetTarget(state,target,5,5);
        else if(control) HGALandscapeOffsetTarget(state,target,6,-6);
        else if(adjustmentButton) HGALandscapeOffsetTarget(state,target,[kind isEqual:@"FQVLandscapeVolumeButton"] ? -6 : 6,4);
        else if(inflow) HGALandscapeOffsetTarget(state,target,4,-3);
        else if(biz || options) HGALandscapeOffsetTarget(state,target,0,compact ? 0 : -HGALandscapeFooterLift);
        NSArray<UIView *> *counter=[counters objectForKey:target];
        BOOL inside=adjustment || target==input || counter || (target!=back && !target.clipsToBounds &&
            ![target isKindOfClass:UIImageView.class] && ![target isKindOfClass:UILabel.class]);
        CGFloat diameter=compact && (biz || options) ? HGALandscapeCompactFooterHeight : HGALandscapeButtonDiameter;
        CGSize size=CGSizeMake(diameter,diameter);
        if (options && [target isKindOfClass:UIButton.class]) {
            UIButton *option=(UIButton *)target;
            UILabel *label=option.titleLabel;
            CGFloat text=option.currentAttributedTitle.length ? option.currentAttributedTitle.size.width :
                (label.font ? [option.currentTitle sizeWithAttributes:@{NSFontAttributeName:label.font}].width : 0);
            CGRect contentUnion=CGRectNull;
            if(option.imageView.image && !option.imageView.hidden && !CGRectIsEmpty(option.imageView.bounds))
                contentUnion=[option.imageView convertRect:option.imageView.bounds toView:option];
            if(label && !label.hidden && (option.currentTitle.length || option.currentAttributedTitle.length)) {
                CGRect lr=[label convertRect:label.bounds toView:option];
                lr.size.width=MAX(CGRectGetWidth(lr),ceil(text));
                contentUnion=CGRectIsNull(contentUnion) ? lr : CGRectUnion(contentUnion,lr);
            }
            CGFloat contentW=CGRectIsNull(contentUnion) ? ceil(text) : MAX(ceil(text),ceil(CGRectGetWidth(contentUnion)));
            UIStackView *stack=[target.superview isKindOfClass:UIStackView.class] ? (UIStackView *)target.superview : nil;
            size.width=HGALandscapeSlotWidth(target,stack.arrangedSubviews ?: targets,MAX(52,contentW+20));
        } else if (target==next && compact) {
            // Keep the icon, time and scrubber on their native baseline. If
            // even the icon won't fit, leave the native button undecorated.
            CGFloat available=2*(rowDistance-HGALandscapeRowGap)-HGALandscapeCompactFooterHeight;
            size.width=size.height=available<28 ? 0 : MIN(diameter,available);
        } else if (target==input || inflow || target==next) {
            size.width=MAX(diameter,CGRectGetWidth(target.bounds)+(target==input ? 0 : 8));
        } else if (biz) {
            NSMutableArray *icons=targets.mutableCopy;
            if(input)[icons removeObject:input];
            size.width=size.height=HGALandscapeSlotWidth(target,icons,diameter);
        } else if ([kind isEqual:@"FQVShortVideoLandscapeNavBar"] || (info && target!=back)) {
            // On 7.4.5.33 share and more are 44pt apart in the same navigation row.
            size.width=size.height=40;
        }
        CGRect frame=HGALandscapeSurfaceFrame(target,size,inside);
        if (target==input) {
            UIView *toggle=HGAViewGetter(root,"danmakuBtnView",root);
            if (toggle && !toggle.hidden) {
                CGRect slot=[toggle convertRect:toggle.bounds toView:input];
                CGFloat edge=CGRectGetMidX(slot)+diameter/2+HGALandscapeGap;
                if (CGRectGetMidX(slot)<CGRectGetMidX(frame) && edge>CGRectGetMinX(frame)) {
                    CGFloat x=MIN(edge,CGRectGetMaxX(frame));
                    frame=CGRectMake(x,CGRectGetMinY(frame),CGRectGetMaxX(frame)-x,frame.size.height);
                }
            }
        }
        if (isfinite(footerDivider)) {
            UIView *coordinateView=inside ? target : target.superview;
            CGFloat split=[coordinateView convertPoint:CGPointMake(footerDivider,0) fromView:root.superview].x;
            CGFloat edge=options ? MAX(CGRectGetMinX(frame),split+HGALandscapeGap/2) : CGRectGetMinX(frame);
            CGFloat end=options ? CGRectGetMaxX(frame) : MIN(CGRectGetMaxX(frame),split-HGALandscapeGap/2);
            frame=CGRectMake(edge,CGRectGetMinY(frame),MAX(0,end-edge),frame.size.height);
            if (biz && target!=input && frame.size.width<frame.size.height)
                frame=CGRectInset(frame,0,(frame.size.height-frame.size.width)/2);
        }
        if(CGRectIsEmpty(frame)) {
            HGARestoreLandscapeSurface(target,state);
            [states removeObjectForKey:target];
            continue;
        }
        if(target==input) {
            if(state.coveredPaint!=inputPaint)HGASetHidden(state.coveredPaint,NO);
            state.coveredPaint=inputPaint;
            if(inputPaint)HGASetHidden(inputPaint,YES);
        }
        if(counter || state.counter)HGAPlaceLandscapeCounter(target,(UILabel *)counter.firstObject,counter.lastObject,state);
        HGAPlaceLandscapeSurface(target,frame,inside,state);
        if (options && [target isKindOfClass:UIButton.class]) HGALandscapeOptionTitle((UIButton *)target,state);
        if (target==back) {
            UIView *title=HGAViewGetter(root,"titleL",root);
            UIView *nav=HGAViewGetter(root,"navBar",root);
            if ([title isKindOfClass:UILabel.class] && title.superview) {
                CGRect arrow=[state.glass convertRect:state.glass.bounds toView:title.superview];
                CGFloat edge=CGRectGetMaxX(title.superview.bounds);
                if (nav && !nav.hidden) {
                    CGRect right=[nav convertRect:nav.bounds toView:title.superview];
                    if (CGRectGetMinX(right)>CGRectGetMaxX(arrow))edge=MIN(edge,CGRectGetMinX(right)-12);
                }
                CGFloat start=CGRectGetMaxX(arrow)+14;
                CGRect slot=CGRectMake(start,arrow.origin.y,MAX(0,edge-start),arrow.size.height);
                HGALandscapePositionLabel(state,(UILabel *)title,slot,NO);
            } else HGALandscapePositionLabel(state,nil,CGRectZero,NO);
        } else if (target==input) {
            UILabel *placeholder=HGALandscapeInputLabel(root,input);
            CGRect slot=[input convertRect:frame toView:placeholder.superview];
            slot=CGRectInset(slot,MIN(10,CGRectGetWidth(slot)/2),0);
            HGALandscapePositionLabel(state,placeholder,slot,YES);
        }
    }
    [CATransaction commit];
}

static IMP HGALandscapeToastOriginal;
static const uintptr_t *HGALandscapeToastSites;

static const uintptr_t *HGALandscapeToastSitesForExecutable(void) {
    // These locations belong to the inspected executables, even if the IPA
    // has been repackaged with different version metadata.
    static const struct {
        uint8_t uuid[16];
        uintptr_t sites[6];
    } known[] = {
        {{0x43,0x0a,0xc0,0x1a,0x1a,0x01,0x3c,0x39,0xa3,0xfc,0xcc,0xb2,0x7f,0x7a,0x7b,0x0a},
            {0xf5c5b54,0xf5c5da4,0xf5c6454,0xf5c6730,0xf6491ac,0xf649364}},
        {{0xb0,0x67,0x06,0x6f,0xd7,0xf2,0x3d,0xf8,0x8e,0x5d,0xc1,0x81,0xf8,0xc7,0xce,0x1f},
            {0xfa06cb0,0xfa06f04,0xfa075b0,0xfa07890,0xfa8ccb0,0xfa8ce64}},
    };
    const struct mach_header_64 *header=(const struct mach_header_64 *)_dyld_get_image_header(0);
    if(!header || header->magic!=MH_MAGIC_64)return NULL;
    const uint8_t *cursor=(const uint8_t *)(header+1);
    for(uint32_t i=0;i<header->ncmds;i++) {
        const struct load_command *command=(const struct load_command *)cursor;
        if(command->cmd==LC_UUID && command->cmdsize==sizeof(struct uuid_command)) {
            const struct uuid_command *uuid=(const struct uuid_command *)cursor;
            for(NSUInteger index=0;index<sizeof(known)/sizeof(known[0]);index++)
                if(!memcmp(uuid->uuid,known[index].uuid,sizeof(uuid->uuid)))return known[index].sites;
            break;
        }
        cursor+=command->cmdsize;
    }
    return NULL;
}

static void HGALandscapeToast(id object,SEL command,id message) {
    if([message isKindOfClass:NSString.class] && [message isEqualToString:@"加载失败，请稍后重试"]) {
        static NSString *const stages[]={@"prepare-switch",@"select-target",@"complete-switch",
            @"prepare-direct",@"season-delegate-declined",@"season-route-failed"};
        uintptr_t executableBase=(uintptr_t)_dyld_get_image_header(0);
        NSArray<NSNumber *> *frames=NSThread.callStackReturnAddresses;
        NSString *stage=nil;
        for(NSUInteger i=0;i<MIN(frames.count,8) && !stage;i++) {
            uintptr_t offset=frames[i].unsignedLongLongValue-executableBase;
            for(NSUInteger index=0;index<sizeof(stages)/sizeof(stages[0]);index++) {
                if(offset==HGALandscapeToastSites[index]){stage=stages[index];break;}
            }
        }
        if(stage)HGLogCritical(@"playback.landscape-load-failed",@{@"stage":stage});
    }
    ((void(*)(id,SEL,id))HGALandscapeToastOriginal)(object,command,message);
}

static void HGAInstallLandscapeLoadFailureDiagnostic(void) {
    HGALandscapeToastSites=HGALandscapeToastSitesForExecutable();
    if(!HGALandscapeToastSites)return;
    Class toast=NSClassFromString(@"FQVShortVideoListVCToastComponent");
    if(toast)HGALandscapeToastOriginal=HGReplaceMethod(toast,sel_registerName("toast:"),"v24@0:8@16",(IMP)HGALandscapeToast);
}

// FQVPresentRotateScreen presents FQVShortVideoLandscapeViewController over
// SSRootViewController without ByteDance's ttv_transientAutoHideHomeIndicator
// coordination, and SSRootViewController omits childViewControllerForHomeIndicatorAutoHidden.
// At 120Hz ProMotion (when ReplayKit screen recording is inactive), the window
// orientation commit lands while SSRootViewController still reports a visible
// Home Indicator, causing the bottom grabber to flash out and reappear.
static char HGATransientHomeIndicatorHideKey;

static UIViewController *HGAResolveFullscreenRootController(id rotate, UIViewController *presenter) {
    UIWindow *win=presenter.viewIfLoaded.window;
    if(!win) {
        UIView *rotated=(id)HGReadObjectGetter(rotate,"rotatedView");
        if([rotated isKindOfClass:UIView.class])win=rotated.window;
    }
    return [win.rootViewController isKindOfClass:UIViewController.class] ? win.rootViewController : nil;
}

static void HGAArmTransientHomeIndicatorHide(id rotate) {
    if(!NSThread.isMainThread || !HGAppearanceEnabled())return;
    UIViewController *presenter=(id)HGReadObjectGetter(rotate,"topPresentedViewController");
    if(![presenter isKindOfClass:UIViewController.class])presenter=nil;
    UIViewController *rootVC=HGAResolveFullscreenRootController(rotate,presenter);
    if(!rootVC)return;
    const NSTimeInterval duration=1.25;
    NSNumber *deadline=@(CFAbsoluteTimeGetCurrent()+duration);
    objc_setAssociatedObject(rootVC,&HGATransientHomeIndicatorHideKey,deadline,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    [rootVC setNeedsUpdateOfHomeIndicatorAutoHidden];
    __weak UIViewController *weakRoot=rootVC;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(duration*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
        UIViewController *live=weakRoot;
        if(!live || objc_getAssociatedObject(live,&HGATransientHomeIndicatorHideKey)!=deadline)return;
        objc_setAssociatedObject(live,&HGATransientHomeIndicatorHideKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        [live setNeedsUpdateOfHomeIndicatorAutoHidden];
    });
}

static void HGAInstallLandscapeHomeIndicatorGuard(void) {
    static BOOL installedRoot=NO,installedRotate=NO,installedLandscapeVC=NO;
    Class rootCls=objc_lookUpClass("SSRootViewController");
    if(!installedRoot && [rootCls isSubclassOfClass:UIViewController.class]) {
        installedRoot=YES;
        __block IMP origChild=NULL;
        IMP childHook=imp_implementationWithBlock(^UIViewController *(UIViewController *self) {
            if(HGAppearanceEnabled()) {
                Class rotateBase=objc_lookUpClass("FQVRotateFullScreenViewController");
                UIViewController *presented=self.presentedViewController;
                if(rotateBase && [presented isKindOfClass:rotateBase] && !presented.isBeingDismissed) {
                    return presented;
                }
            }
            return origChild ? ((UIViewController *(*)(id,SEL))origChild)(self,@selector(childViewControllerForHomeIndicatorAutoHidden)) : nil;
        });
        origChild=HGInstallVerifiedHook(rootCls,@selector(childViewControllerForHomeIndicatorAutoHidden),
            "@16@0:8",childHook,@"appearance");
        if(!origChild)imp_removeBlock(childHook);

        __block IMP origPrefers=NULL;
        IMP prefersHook=imp_implementationWithBlock(^BOOL(UIViewController *self) {
            if(HGAppearanceEnabled()) {
                NSNumber *deadline=objc_getAssociatedObject(self,&HGATransientHomeIndicatorHideKey);
                if(deadline && CFAbsoluteTimeGetCurrent()<deadline.doubleValue)return YES;
                Class rotateBase=objc_lookUpClass("FQVRotateFullScreenViewController");
                UIViewController *presented=self.presentedViewController;
                if(rotateBase && [presented isKindOfClass:rotateBase] && !presented.isBeingDismissed) {
                    return [presented prefersHomeIndicatorAutoHidden];
                }
            }
            return origPrefers ? ((BOOL(*)(id,SEL))origPrefers)(self,@selector(prefersHomeIndicatorAutoHidden)) : NO;
        });
        origPrefers=HGInstallVerifiedHook(rootCls,@selector(prefersHomeIndicatorAutoHidden),
            "B16@0:8",prefersHook,@"appearance");
        if(!origPrefers)imp_removeBlock(prefersHook);
    }

    Class rotateCls=objc_lookUpClass("FQVPresentRotateScreen");
    if(!installedRotate && rotateCls) {
        installedRotate=YES;
        // The host invokes its completion with a result argument. Keep that
        // exact block (including nil) across the native transition.
        SEL sel=sel_registerName("_enterFullScreen:completion:");
        __block IMP origEnter=NULL;
        IMP enterHook=imp_implementationWithBlock(^(id self,BOOL animated,id completion) {
            HGAArmTransientHomeIndicatorHide(self);
            ((void(*)(id,SEL,BOOL,id))origEnter)(self,sel,animated,completion);
        });
        origEnter=HGInstallVerifiedHook(rotateCls,sel,"v28@0:8B16@?20",enterHook,@"appearance");
        if(!origEnter)imp_removeBlock(enterHook);
    }

    Class landscapeVC=objc_lookUpClass("FQVShortVideoLandscapeViewController");
    if(!installedLandscapeVC && [landscapeVC isSubclassOfClass:UIViewController.class]) {
        installedLandscapeVC=YES;
        for(NSString *selName in @[@"viewWillAppear:",@"viewDidAppear:"]) {
            SEL sel=NSSelectorFromString(selName);
            if(!class_getInstanceMethod(landscapeVC,sel))continue;
            BOOL isDidAppear=[selName isEqualToString:@"viewDidAppear:"];
            __block IMP origAppear=NULL;
            IMP appearHook=imp_implementationWithBlock(^(UIViewController *self,BOOL animated) {
                if(origAppear)((void(*)(id,SEL,BOOL))origAppear)(self,sel,animated);
                if(NSThread.isMainThread && HGAppearanceEnabled() && !self.isBeingDismissed) {
                    [self setNeedsUpdateOfHomeIndicatorAutoHidden];
                    if(isDidAppear) {
                        __weak UIViewController *weakVC=self;
                        dispatch_async(dispatch_get_main_queue(),^{
                            UIViewController *live=weakVC;
                            UIViewController *root=live.viewIfLoaded.window.rootViewController;
                            if(!root || live.isBeingDismissed)return;
                            if(objc_getAssociatedObject(root,&HGATransientHomeIndicatorHideKey)) {
                                objc_setAssociatedObject(root,&HGATransientHomeIndicatorHideKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                                [root setNeedsUpdateOfHomeIndicatorAutoHidden];
                            }
                            [live setNeedsUpdateOfHomeIndicatorAutoHidden];
                        });
                    }
                }
            });
            origAppear=HGInstallVerifiedHook(landscapeVC,sel,"v20@0:8B16",appearHook,@"appearance");
            if(!origAppear)imp_removeBlock(appearHook);
        }
        SEL didAnimSel=sel_registerName("enterFullscreenDidAnimated");
        if(class_getInstanceMethod(landscapeVC,didAnimSel)) {
            __block IMP origDidAnim=NULL;
            IMP didAnimHook=imp_implementationWithBlock(^(UIViewController *self) {
                if(origDidAnim)((void(*)(id,SEL))origDidAnim)(self,didAnimSel);
                if(NSThread.isMainThread && HGAppearanceEnabled() && !self.isBeingDismissed) {
                    [self setNeedsUpdateOfHomeIndicatorAutoHidden];
                    [self.presentingViewController setNeedsUpdateOfHomeIndicatorAutoHidden];
                }
            });
            origDidAnim=HGInstallVerifiedHook(landscapeVC,didAnimSel,"v16@0:8",didAnimHook,@"appearance");
            if(!origDidAnim)imp_removeBlock(didAnimHook);
        }
    }
}
