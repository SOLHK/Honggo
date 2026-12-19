#include "AppearancePlayerGestures.inc"
// Host 7.4.3.33 / 7.4.7.32: each named object getter has @16@0:8. Keep the original
// controls, gestures and labels; decorate only their existing bounds.

static NSDictionary<NSString *,NSArray<NSString *> *> *HGAPlayerControlGetters(void) {
    static NSDictionary *getters;static dispatch_once_t once;
    dispatch_once(&once,^{getters=@{
        @"FQVShortVideoVPlayerControlView":@[@"fullscreenBtn"],
        @"FQVShortVideoBaseLeftContainerView":@[],
        @"SSShortVideoPostVideoLeftContainerView":@[],
        @"SSShortVideoBottomInsertView":@[],
        @"SSShortVideoSingleBottomInsertView":@[@"episodeInfoView"],
        @"SSShortVideoAlbumSeriesBottomInsertView":@[@"containerView"],
        @"SSShortVideoPugcVideoBottomInsertView":@[@"commentContainerView"],
        @"SSShortVideoTagListBottomInsertView":@[@"episodeInfoView"],
        @"FQVShortVideoPlayerBottomView":@[],
        @"FQVShortVideoVPlayerEpisodeInfoView":@[],
        @"FQVShortVideoControlCleanSwitchView":@[],
        @"FQCShortVideoDanmakuEntranceView":@[],
        @"SSShortVideoRcmdReasonView":@[],
        @"SSShortVideoRcmdReasonTag":@[],
        @"SSShortVideoEpisodePanelCollectView":@[@"containerView",@"shareContainerView"],
        @"SSShortVideoEpisodesRelatedInfoView":@[@"contentView"],
        @"FQVShortVideoEpisodesNumberView":@[],
        @"FQVShortVideoEpisodesNumberCell":@[],
        @"SSShortVideoEpisodesViewItemCell":@[@"bgView"],
        @"SSShortVideoEpisodesViewSwitchView":@[@"bgView"]
    };});return getters;
}
static NSArray<NSString *> *HGAPlayerControlClasses(void) {return HGAPlayerControlGetters().allKeys;}
static BOOL HGAEpisodeControl(UIView *root) {
    return [@[@"SSShortVideoEpisodePanelCollectView",@"SSShortVideoEpisodesRelatedInfoView",
        @"FQVShortVideoEpisodesNumberView",@"FQVShortVideoEpisodesNumberCell",
        @"SSShortVideoEpisodesViewItemCell",@"SSShortVideoEpisodesViewSwitchView"] containsObject:NSStringFromClass(root.class)];
}
static void HGAApplyEpisodeController(UIViewController *controller);
static HGAActionSheetState *HGAEpisodeSheetForControl(UIView *control) {
    for(UIView *node=control.superview;node;node=node.superview) {
        HGAActionSheetState *state=objc_getAssociatedObject(node,&HGAActionSheetKey);
        if(state && [control isDescendantOfView:state.surface] && HGAIsEpisodesSheetController(HGAOwner(node)))
            return state;
    }
    return nil;
}
static void HGAEnsureEpisodeSheetAttached(UIView *control) {
    static BOOL attaching=NO;
    if(attaching || !control.window || !HGAPanelWantsGlass(@"episodes"))return;
    for(UIView *node=control.superview;node;node=node.superview) {
        if(objc_getAssociatedObject(node,&HGAActionSheetKey))return;
    }
    UIViewController *splitCandidate=nil;
    Class splitSecondary=objc_lookUpClass("FQVSplitSecondaryViewController");
    CGSize winSize=control.window.bounds.size;
    for(UIViewController *owner=HGAOwner(control);owner;owner=owner.parentViewController) {
        if(HGAIsEpisodesSheetController(owner) && owner.isViewLoaded && owner.view.window) {
            if(!HGAControllers)HGAControllers=[NSHashTable weakObjectsHashTable];
            [HGAControllers addObject:owner];
            attaching=YES;
            @try { HGAApplyEpisodeController(owner); }
            @finally { attaching=NO; }
            return;
        }
        if(splitSecondary && [owner isKindOfClass:splitSecondary])break;
        NSString *kind=HGAPanelKind(owner);
        if(kind && ![kind isEqual:@"episode-page"])continue;
        if(owner.isViewLoaded && owner.view.window && HGASplitSheetContainer(owner.view)) {
            CGRect r=[owner.view convertRect:owner.view.bounds toView:control.window];
            if(r.size.width>=240 && r.size.width<winSize.width*0.78)splitCandidate=owner;
        }
    }
    if(splitCandidate) {
        objc_setAssociatedObject(splitCandidate,&HGAEpisodeSheetControllerKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        if(!HGAControllers)HGAControllers=[NSHashTable weakObjectsHashTable];
        [HGAControllers addObject:splitCandidate];
        attaching=YES;
        @try { HGAApplyEpisodeController(splitCandidate); }
        @finally { attaching=NO; }
    }
}
@interface HGAEpisodeCollectInk : NSObject
@property(nonatomic,weak) UILabel *label;
@property(nonatomic,strong) UIColor *sourceColor;
@property(nonatomic,strong) UIColor *appliedColor;
@property(nonatomic,weak) UIImageView *icon;
@property(nonatomic,strong) UIImage *sourceImage;
@property(nonatomic,strong) UIImage *appliedImage;
@property(nonatomic,strong) UIColor *sourceTint;
@property(nonatomic,strong) UIColor *appliedTint;
@end
@implementation HGAEpisodeCollectInk @end
static char HGAEpisodeCollectInkKey;
static void HGAApplyEpisodeCollectInk(UIView *root,BOOL enabled) {
    HGAEpisodeCollectInk *state=objc_getAssociatedObject(root,&HGAEpisodeCollectInkKey);
    if(!enabled) {
        if(state.appliedColor && [state.label.textColor isEqual:state.appliedColor])state.label.textColor=state.sourceColor;
        if(state.appliedTint && [state.icon.tintColor isEqual:state.appliedTint])state.icon.tintColor=state.sourceTint;
        if(state.icon.image==state.appliedImage)state.icon.image=state.sourceImage;
        objc_setAssociatedObject(root,&HGAEpisodeCollectInkKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);return;
    }
    UIView *label=HGAViewGetter(root,"textL",root),*icon=HGAViewGetter(root,"iconImageView",root);
    if(![label isKindOfClass:UILabel.class] || ![icon isKindOfClass:UIImageView.class]) {
        HGAApplyEpisodeCollectInk(root,NO);return;
    }
    if(state && (state.label!=label || state.icon!=icon)){HGAApplyEpisodeCollectInk(root,NO);state=nil;}
    if(!state){
        state=[HGAEpisodeCollectInk new];
        state.sourceColor=((UILabel *)label).textColor;state.sourceTint=icon.tintColor;
        objc_setAssociatedObject(root,&HGAEpisodeCollectInkKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    state.label=(id)label;state.icon=(id)icon;
    if(!state.appliedColor || ![state.label.textColor isEqual:state.appliedColor])state.sourceColor=state.label.textColor;
    if(!state.appliedTint || ![state.icon.tintColor isEqual:state.appliedTint])state.sourceTint=state.icon.tintColor;
    if(state.icon.image!=state.appliedImage) {
        state.sourceImage=state.icon.image;
        state.appliedImage=[state.sourceImage imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];
    }
    HGAActionSheetState *sheet=HGAEpisodeSheetForControl(root);
    BOOL dark=(sheet && (sheet.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
        sheet.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark)) ||
        root.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
    BOOL hostDark=NO;
    if(HGAHostExplicitDarkMode(root,&hostDark) && hostDark)dark=YES;
    UIColor *desired=dark ? UIColor.whiteColor : UIColor.labelColor;
    state.appliedColor=desired;state.appliedTint=desired;
    if(![state.label.textColor isEqual:desired])state.label.textColor=desired;
    if(![state.icon.tintColor isEqual:desired])state.icon.tintColor=desired;
    if(state.icon.image!=state.appliedImage)state.icon.image=state.appliedImage;
}
static char HGAEpisodeLayerPaintKey;
static CGRect HGAPlayerDetailEntryFrame(UIView *view,BOOL disc) {
    CGRect bounds=view.bounds;
    CGRect visible=[view convertRect:bounds toView:view.window];
    CGFloat width=bounds.size.width,height=bounds.size.height;
    CGFloat rowHeight=40;
    if(visible.size.height>rowHeight)height*=rowHeight/visible.size.height;
    if(disc) {
        if(visible.size.width>rowHeight)width*=rowHeight/visible.size.width;
        width=height=MIN(width,height);
    }
    return CGRectInset(bounds,(bounds.size.width-width)/2,(bounds.size.height-height)/2);
}
static void HGARestorePlayerControlGlass(UIView *target) {
    HGARemoveGlass(target);
    UIColor *paint=objc_getAssociatedObject(target,&HGAEpisodeLayerPaintKey);
    if(!paint)return;
    CGColorRef current=target.layer.backgroundColor;
    if(!current || CGColorGetAlpha(current)==0)target.layer.backgroundColor=paint.CGColor;
    objc_setAssociatedObject(target,&HGAEpisodeLayerPaintKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static void HGAPlayerControlGlass(UIView *target,BOOL sheet,BOOL episodeEntry) {
    if(!target.window || CGRectIsEmpty(target.bounds)){HGARestorePlayerControlGlass(target);return;}
    CGRect frame=episodeEntry ? HGAPlayerDetailEntryFrame(target,NO) : target.bounds;
    CGFloat radius=MIN(22,MIN(frame.size.width,frame.size.height)/2);
    if(episodeEntry) {
        // The native episode entries paint their color directly onto CALayer.
        // Preserve that paint separately if UIView doesn't report the color.
        CGColorRef paint=target.layer.backgroundColor;
        UIColor *background=target.backgroundColor;
        if(paint && CGColorGetAlpha(paint)>0 && (!background || !CGColorEqualToColor(paint,background.CGColor)))
            objc_setAssociatedObject(target,&HGAEpisodeLayerPaintKey,[UIColor colorWithCGColor:paint],OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    if(sheet) {
        NSString *choice=HGAppearanceString(@"panels.episodesMaterial");
        NSString *panelStyle=HGAEpisodesPanelMaterial();
        HGAActionSheetState *epSheet=HGAEpisodeSheetForControl(target);
        BOOL epDark=epSheet && (epSheet.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
            epSheet.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark);
        if([target isKindOfClass:UIControl.class] ||
           [target.superview isKindOfClass:objc_lookUpClass("SSShortVideoEpisodePanelCollectView")]) {
            NSString *style=([choice isEqual:@"inherit"] && ([panelStyle isEqual:@"regular"] || [panelStyle isEqual:@"clear"])) ?
                HGALiquidButtonMaterial() : panelStyle;
            if(epDark) {
                HGAInstallButtonGlassWithAppearance(target,style,frame,radius,UIUserInterfaceStyleDark);
                HGAApplyAdaptiveControlInk(target,UIUserInterfaceStyleDark,HGAState(target,NO).glass!=nil);
            } else {
                HGAInstallAdaptiveButtonGlass(target,style,frame,radius);
            }
        } else {
            HGAInstallGlass(target,panelStyle,radius,0.04);
            HGAAppearanceMaterial *g=HGAState(target,NO).glass;
            if(g && epDark && g.overrideUserInterfaceStyle!=UIUserInterfaceStyleDark) {
                g.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
                if(@available(iOS 17.0,*))[g updateTraitsIfNeeded];
                [g requestMaterialRefresh];
            }
        }
    } else HGAInstallButtonGlass(target,HGAppearanceString(@"player.material"),frame,radius);
    if(episodeEntry && target.layer.backgroundColor && CGColorGetAlpha(target.layer.backgroundColor)>0)
        target.layer.backgroundColor=nil;
}

@interface HGADanmakuLegacyInk : NSObject
@property(nonatomic,weak) UIImageView *view;
@property(nonatomic,strong) UIImage *original;
@property(nonatomic,strong) UIImage *foreground;
@end
@implementation HGADanmakuLegacyInk @end
static char HGADanmakuLegacyInkKey;

// In combined mode the two buttons share one capsule. Limit its paint to the
// remaining action without moving the host's native control or its tap target.
static char HGADanmakuCropKey;
static UIView *HGAApplyDanmakuParts(UIView *root,BOOL *legacyIcon) {
    UIView *capsule=HGAViewGetter(root,"capsuleView",root);
    UIView *toggle=HGAViewGetter(root,"clickView",root);
    BOOL combined=HGAVisible(capsule);
    BOOL enabled=root.window && HGAppearanceEnabled();
    BOOL hideToggle=enabled && HGAppearanceFlag(@"player.hideFeedDanmakuToggle");
    BOOL hidePublish=enabled && HGAppearanceFlag(@"player.hideFeedDanmakuPublish");
    UIView *target=combined ? capsule : toggle;
    CALayer *crop=objc_getAssociatedObject(capsule,&HGADanmakuCropKey);
    if (hideToggle || hidePublish) {
        UIView *publish=HGAViewGetter(root,"publishButton",root);
        NSMutableArray *parts=[NSMutableArray array];
        if (hideToggle && toggle) [parts addObject:toggle];
        if (hidePublish && publish) [parts addObject:publish];
        for (NSString *key in @[@"dividerView",@"publishLabel",@"guideImageView",@"iconView"]) {
            if (([key isEqual:@"iconView"] && !hideToggle) || ([key isEqual:@"publishLabel"] && !hidePublish)) continue;
            UIView *part=HGAViewGetter(root,key.UTF8String,root);
            if (part) [parts addObject:part];
        }
        HGASetSuppressedFeedParts(root,parts);
        target=hideToggle ? (combined && !hidePublish ? publish : nil) : toggle;
    } else HGASetSuppressedFeedParts(root,nil);
    if (combined && (hideToggle || hidePublish) && (!capsule.layer.mask || capsule.layer.mask==crop)) {
        CGRect visible=HGAVisible(target) ? CGRectIntersection(capsule.bounds,[target convertRect:target.bounds toView:capsule]) : CGRectZero;
        if (CGRectIsNull(visible)) visible=CGRectZero;
        if (!crop) {
            crop=[CALayer layer];
            crop.backgroundColor=UIColor.whiteColor.CGColor;
            objc_setAssociatedObject(capsule,&HGADanmakuCropKey,crop,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        if (!CGRectEqualToRect(crop.frame,visible)) crop.frame=visible;
        crop.cornerRadius=MIN(visible.size.width,visible.size.height)/2;
        if (capsule.layer.mask!=crop) capsule.layer.mask=crop;
        [CATransaction commit];
    } else if (crop) {
        if (capsule.layer.mask==crop) capsule.layer.mask=nil;
        objc_setAssociatedObject(capsule,&HGADanmakuCropKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    *legacyIcon=!combined && target==toggle && HGAVisible(target);
    return target;
}

static UIImage *HGADanmakuForegroundImage(UIImage *image) {
    CGImageRef source=image.CGImage;
    if(!source)return nil;
    size_t width=CGImageGetWidth(source),height=CGImageGetHeight(source);
    if(!width || !height || width>256 || height>256)return nil;
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef context=CGBitmapContextCreate(NULL,width,height,8,width*4,space,
        kCGBitmapByteOrder32Big|kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    if(!context)return nil;
    CGContextDrawImage(context,CGRectMake(0,0,width,height),source);
    UInt8 *pixels=CGBitmapContextGetData(context);
    // The host's compact gray-and-alpha artwork contains a dark plate baked
    // into its pixels. Its white mark is the foreground of our new glass.
    for(size_t i=0;i<width*height;i++) {
        UInt8 *pixel=pixels+4*i;
        unsigned value=MAX(pixel[0],MAX(pixel[1],pixel[2]));
        UInt8 alpha=value>48 ? (UInt8)((value-48)*255/207) : 0;
        pixel[0]=pixel[1]=pixel[2]=pixel[3]=alpha;
    }
    CGImageRef foreground=CGBitmapContextCreateImage(context);
    UIImage *result=foreground ? [[UIImage imageWithCGImage:foreground scale:image.scale orientation:image.imageOrientation]
        imageWithRenderingMode:UIImageRenderingModeAlwaysOriginal] : nil;
    if(foreground)CGImageRelease(foreground);
    CGContextRelease(context);
    return result;
}

static void HGAApplyDanmakuLegacyInk(UIView *root,BOOL enabled) {
    HGADanmakuLegacyInk *state=objc_getAssociatedObject(root,&HGADanmakuLegacyInkKey);
    UIImageView *icon=(id)(enabled ? HGAViewGetter(root,"iconView",root) : nil);
    UIImage *legacy=enabled ? HGReadObjectGetter(root,"legacyImage") : nil;
    if(![legacy isKindOfClass:UIImage.class] || ![icon isKindOfClass:UIImageView.class])icon=nil;
    if(state && (state.view!=icon || ![state.original isEqual:legacy])) {
        if(state.view.image==state.foreground)state.view.image=state.original;
        objc_setAssociatedObject(root,&HGADanmakuLegacyInkKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        state=nil;
    }
    if(!icon || ![icon.image isEqual:legacy])return;
    if(!state) {
        UIImage *foreground=HGADanmakuForegroundImage(legacy);
        if(!foreground)return;
        state=[HGADanmakuLegacyInk new];
        state.view=icon;state.original=icon.image;state.foreground=foreground;
        objc_setAssociatedObject(root,&HGADanmakuLegacyInkKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    icon.image=state.foreground;
}
@interface HGAPlayerChromeState : NSObject
@property(nonatomic,strong) NSHashTable<UIView *> *targets;
@property(nonatomic,strong) NSHashTable<UIView *> *paints;
@end
@implementation HGAPlayerChromeState @end
static char HGAPlayerChromeKey;
static HGAPlayerChromeState *HGAPlayerChromeTargets(id owner,NSArray<UIView *> *targets,NSArray<UIView *> *paints) {
    HGAPlayerChromeState *state=objc_getAssociatedObject(owner,&HGAPlayerChromeKey);
    for(UIView *previous in state.targets)if(![targets containsObject:previous])HGARestorePlayerControlGlass(previous);
    for(UIView *previous in state.paints)if(![paints containsObject:previous])HGASetHidden(previous,NO);
    if(!targets.count && !paints.count){objc_setAssociatedObject(owner,&HGAPlayerChromeKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);return nil;}
    if(!state) {
        state=[HGAPlayerChromeState new];state.targets=[NSHashTable weakObjectsHashTable];state.paints=[NSHashTable weakObjectsHashTable];
        objc_setAssociatedObject(owner,&HGAPlayerChromeKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    [state.targets removeAllObjects];[state.paints removeAllObjects];
    for(UIView *target in targets)[state.targets addObject:target];
    for(UIView *paint in paints){[state.paints addObject:paint];HGASetHidden(paint,YES);}
    return state;
}

static UIView *HGALazyControlSubview(UIView *owner,const char *ivarName,const char *getterName) {
    if(!owner)return nil;
    Ivar ivar=ivarName ? class_getInstanceVariable(object_getClass(owner),ivarName) : NULL;
    const char *type=ivar ? ivar_getTypeEncoding(ivar) : NULL;
    if(type && type[0]=='@') {
        id value=object_getIvar(owner,ivar);
        return [value isKindOfClass:UIView.class] && (value==owner || [value isDescendantOfView:owner]) ? value : nil;
    }
    return getterName ? HGAViewGetter(owner,getterName,owner) : nil;
}

@interface HGATrayControlClipState : NSObject
@property(nonatomic) BOOL originalClipsToBounds;
@end
@implementation HGATrayControlClipState @end
static char HGATrayControlClipKey,HGABottomInsertTrayControlsKey;

static void HGARestoreBottomInsertTrayControl(UIView *control) {
    if(!control)return;
    HGATrayControlClipState *clip=objc_getAssociatedObject(control,&HGATrayControlClipKey);
    if(clip) {
        if(!control.clipsToBounds)control.clipsToBounds=clip.originalClipsToBounds;
        objc_setAssociatedObject(control,&HGATrayControlClipKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    HGARestoreGeometry(control);
    HGARestorePlayerControlGlass(control);
}

static CGRect HGABottomInsertControlContentUnion(UIView *control) {
    CGRect content=CGRectNull;
    for(UIView *node in HGADescendants(control,16)) {
        if(node==control || HGAOwnView(node) || node.hidden || node.alpha<=0.01)continue;
        if([node isKindOfClass:UIImageView.class]) {
            UIImageView *img=(UIImageView *)node;
            if(!img.image || CGRectIsEmpty(img.bounds))continue;
            CGRect r=[img convertRect:img.bounds toView:control];
            content=CGRectIsNull(content) ? r : CGRectUnion(content,r);
        } else if([node isKindOfClass:UILabel.class]) {
            UILabel *lbl=(UILabel *)node;
            NSString *plain=lbl.attributedText.string ?: lbl.text;
            if(!plain.length)continue;
            CGRect r=[lbl convertRect:lbl.bounds toView:control];
            CGFloat naturalW=0;
            if(lbl.attributedText.length)naturalW=ceil(lbl.attributedText.size.width);
            else if(lbl.font)naturalW=ceil([plain sizeWithAttributes:@{NSFontAttributeName:lbl.font}].width);
            if(naturalW>CGRectGetWidth(r))r.size.width=naturalW;
            if(CGRectGetHeight(r)<1 && lbl.font)r.size.height=ceil(lbl.font.lineHeight);
            if(!CGRectIsEmpty(r))content=CGRectIsNull(content) ? r : CGRectUnion(content,r);
        }
    }
    if(CGRectIsNull(content) || CGRectIsEmpty(content))content=control.bounds;
    return content;
}

static void HGAApplyPlayerControls(UIView *root);

static BOOL HGACleanSwitchOwnedByTrayPill(UIView *cleanSwitch) {
    Class insertCls=objc_lookUpClass("SSShortVideoBottomInsertView");
    if(!cleanSwitch || !insertCls)return NO;
    for(UIView *anc=cleanSwitch.superview;anc && anc!=cleanSwitch.window;anc=anc.superview) {
        if(![anc isKindOfClass:insertCls])continue;
        UIView *cleanScreen=HGALazyControlSubview(anc,"_cleanScreenView","cleanScreenView");
        if(cleanScreen && cleanScreen!=cleanSwitch && HGAVisible(cleanScreen) &&
           [cleanSwitch isDescendantOfView:cleanScreen])return YES;
    }
    return NO;
}

static void HGAApplyBottomInsertTrayControls(UIView *root,BOOL enabled) {
    NSHashTable<UIView *> *previous=objc_getAssociatedObject(root,&HGABottomInsertTrayControlsKey);
    UIView *cleanScreen=HGALazyControlSubview(root,"_cleanScreenView","cleanScreenView");
    UIView *nestedSwitch=HGALazyControlSubview(root,"_cleanSwitchView","cleanSwitchView");
    if(nestedSwitch && nestedSwitch!=root) {
        if(cleanScreen && cleanScreen!=nestedSwitch && HGAVisible(cleanScreen) &&
           [nestedSwitch isDescendantOfView:cleanScreen]) {
            HGARemoveGlass(nestedSwitch);
        } else {
            HGAApplyPlayerControls(nestedSwitch);
        }
    }
    if(!enabled || CGRectIsEmpty(root.bounds)) {
        for(UIView *old in previous.allObjects)HGARestoreBottomInsertTrayControl(old);
        if(previous)objc_setAssociatedObject(root,&HGABottomInsertTrayControlsKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        return;
    }
    const char *ivars[]={"_recoverPlayerCanvasView","_resolutionButton","_playRateButton","_cleanScreenView"};
    const char *getters[]={"recoverPlayerCanvasView","resolutionButton","playRateButton","cleanScreenView"};
    NSMutableArray<UIView *> *controls=[NSMutableArray arrayWithCapacity:4];
    for(NSUInteger i=0;i<4;i++) {
        UIView *v=HGALazyControlSubview(root,ivars[i],getters[i]);
        if(v && v!=root && HGAVisible(v) && !CGRectIsEmpty(v.bounds) && ![controls containsObject:v])
            [controls addObject:v];
    }
    for(UIView *old in previous.allObjects)
        if(![controls containsObject:old])HGARestoreBottomInsertTrayControl(old);
    if(!controls.count) {
        if(previous)objc_setAssociatedObject(root,&HGABottomInsertTrayControlsKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        return;
    }
    if(!previous) {
        previous=[NSHashTable weakObjectsHashTable];
        objc_setAssociatedObject(root,&HGABottomInsertTrayControlsKey,previous,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    [previous removeAllObjects];
    for(UIView *v in controls)[previous addObject:v];

    // Sort right-to-left by unshifted host center X so added capsule padding
    // shifts leftwards cleanly without overlapping neighbours or episodeInfoView.
    [controls sortUsingComparator:^NSComparisonResult(UIView *a,UIView *b) {
        HGAViewState *sa=HGAState(a,NO),*sb=HGAState(b,NO);
        CGFloat ax=[a.superview convertPoint:a.center toView:root].x - (sa.geometry ? (sa.appliedTransform.tx-sa.sourceTransform.tx) : 0);
        CGFloat bx=[b.superview convertPoint:b.center toView:root].x - (sb.geometry ? (sb.appliedTransform.tx-sb.sourceTransform.tx) : 0);
        return ax>bx ? NSOrderedAscending : (ax<bx ? NSOrderedDescending : NSOrderedSame);
    }];

    CGFloat minLeft=10.0;
    UIView *epInfo=HGALazyControlSubview(root,"_episodeInfoView","episodeInfoView");
    if(epInfo && epInfo!=root && HGAVisible(epInfo)) {
        CGRect epInRoot=[epInfo convertRect:epInfo.bounds toView:root];
        if(CGRectGetMaxX(epInRoot)<CGRectGetWidth(root.bounds)*0.75)
            minLeft=MAX(minLeft,CGRectGetMaxX(epInRoot)+10.0);
    }
    CGFloat cursorRight=CGRectGetWidth(root.bounds)-10.0;
    const CGFloat gap=8.0;
    NSString *material=HGAppearanceString(@"player.material");
    for(UIView *control in controls) {
        HGATrayControlClipState *clip=objc_getAssociatedObject(control,&HGATrayControlClipKey);
        if(!clip) {
            clip=[HGATrayControlClipState new];
            clip.originalClipsToBounds=control.clipsToBounds;
            objc_setAssociatedObject(control,&HGATrayControlClipKey,clip,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        if(control.clipsToBounds)control.clipsToBounds=NO;
        for(UIView *sub in HGADescendants(control,12)) {
            if(![sub isKindOfClass:UILabel.class] || sub.hidden || sub.alpha<=0.01)continue;
            UILabel *lbl=(UILabel *)sub;
            NSString *plain=lbl.attributedText.string ?: lbl.text;
            if(!plain.length)continue;
            CGFloat naturalW=lbl.attributedText.length ? ceil(lbl.attributedText.size.width)
                : (lbl.font ? ceil([plain sizeWithAttributes:@{NSFontAttributeName:lbl.font}].width) : 0);
            CGFloat naturalH=lbl.font ? ceil(lbl.font.lineHeight) : 0;
            CGRect f=lbl.frame;
            if(naturalW>CGRectGetWidth(f)+0.5 || naturalH>CGRectGetHeight(f)+0.5) {
                CGFloat nextW=MAX(CGRectGetWidth(f),naturalW);
                CGFloat nextH=MAX(CGRectGetHeight(f),naturalH);
                lbl.frame=CGRectMake(f.origin.x,CGRectGetMidY(f)-nextH*0.5,nextW,nextH);
            }
        }

        HGAViewState *st=HGAState(control,NO);
        CGFloat appliedDx=st.geometry ? (st.appliedTransform.tx-st.sourceTransform.tx) : 0.0;
        CGRect curInRoot=[control convertRect:control.bounds toView:root];
        CGRect hostInRoot=CGRectOffset(curInRoot,-appliedDx,0);
        CGRect content=HGABottomInsertControlContentUnion(control);
        CGRect span=CGRectUnion(control.bounds,content);
        CGFloat padX=10.0;
        CGFloat pillW=MAX(ceil(CGRectGetWidth(span))+padX*2.0,36.0);
        CGFloat pillH=MIN(38.0,MAX(34.0,MAX(CGRectGetHeight(control.bounds)+6.0,ceil(CGRectGetHeight(span))+10.0)));
        CGFloat localMidX=CGRectGetMidX(span),localMidY=CGRectGetMidY(span);
        CGRect pillLocal=CGRectMake(localMidX-pillW*0.5,localMidY-pillH*0.5,pillW,pillH);

        CGFloat hostPillMinX=CGRectGetMinX(hostInRoot)+CGRectGetMinX(pillLocal);
        CGFloat hostPillMaxX=hostPillMinX+pillW;
        CGFloat dx=0.0;
        if(hostPillMaxX>cursorRight)dx=cursorRight-hostPillMaxX;
        if(hostPillMinX+dx<minLeft)dx=minLeft-hostPillMinX;
        HGASetGeometry(control,dx,0,1.0);
        cursorRight=(hostPillMinX+dx)-gap;

        HGAInstallButtonGlass(control,material,pillLocal,pillH*0.5);
    }
}

// 7.4.5.33 exposes the portrait player's playBtn as a lazy UIButton getter that
// constructs and mounts the center button on first read, and hides it via
// alpha=0 during active playback. Read its ivar directly and hold only its
// layer presentation opacity at 0 during non-user startup/scroll handoffs so
// host-owned alpha=0/1 state is never overwritten.
@interface HGAPlaybackButtonSuppression : NSObject
@property(nonatomic) NSUInteger generation;
@property(nonatomic) CFAbsoluteTime scheduledUntil;
@end
@implementation HGAPlaybackButtonSuppression @end
static char HGAPlaybackButtonKey,HGAPlaybackButtonSuppressKey,HGACellPlayStartKey,HGACellUserPausedKey;
static CFAbsoluteTime HGAPlaybackLaunchTimestamp;
static NSString * const HGAPlaybackGraceOpacity = @"honggo.playback.grace.opacity";

static void HGARecordCellPlaybackStart(UIView *cell) {
    if(!cell)return;
    objc_setAssociatedObject(cell,&HGACellUserPausedKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    objc_setAssociatedObject(cell,&HGACellPlayStartKey,@(CFAbsoluteTimeGetCurrent()),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static void HGARecordUserTapPlay(UIView *hud,BOOL play) {
    UIView *cell=HGAPlayerCanvas(hud);
    if(!cell)return;
    if(play)HGARecordCellPlaybackStart(cell);
    else {
        objc_setAssociatedObject(cell,&HGACellUserPausedKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        objc_setAssociatedObject(cell,&HGACellPlayStartKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
}
static void HGARestorePlaybackButtonAlpha(UIButton *button) {
    if(!button)return;
    HGAPlaybackButtonSuppression *state=objc_getAssociatedObject(button,&HGAPlaybackButtonSuppressKey);
    if(state) {
        state.generation++;
        state.scheduledUntil=0;
    }
    if([button.layer animationForKey:HGAPlaybackGraceOpacity])
        [button.layer removeAnimationForKey:HGAPlaybackGraceOpacity];
}
static BOOL HGAPlaybackCanvasIsScrollingOrDisplaced(UIView *cell) {
    Class feedClass=objc_lookUpClass("FQVCollectionView");
    for(UIView *node=cell.superview;node && node!=cell.window;node=node.superview) {
        if(![node isKindOfClass:UIScrollView.class])continue;
        UIScrollView *scroll=(UIScrollView *)node;
        if(scroll.tracking || scroll.dragging || scroll.decelerating)return YES;
        if(feedClass && [scroll isKindOfClass:feedClass] && !CGRectIsEmpty(scroll.bounds)) {
            CGRect inFeed=[cell convertRect:cell.bounds toView:scroll];
            CGFloat minY=CGRectGetMinY(inFeed);
            CGFloat restY=CGRectGetMinY(scroll.bounds);
            CGFloat insetRestY=restY+scroll.adjustedContentInset.top;
            if(fabs(minY-restY)>1.5 && fabs(minY-insetRestY)>1.5)return YES;
        }
    }
    return NO;
}
static BOOL HGAPlaybackShouldCoverButton(UIView *root,NSTimeInterval *outGrace) {
    if(outGrace)*outGrace=0;
    if(!HGAppearanceEnabled() || !root.window)return NO;
    UIView *cell=HGAPlayerCanvas(root);
    if(!cell || [objc_getAssociatedObject(cell,&HGACellUserPausedKey) boolValue])return NO;
    BOOL playing=NO;
    if(HGABoolGetter(cell,@"isPlaying",&playing) && playing)return YES;
    if(HGAPlaybackCanvasIsScrollingOrDisplaced(cell))return YES;
    BOOL userPlaying=NO;
    if(!HGABoolGetter(cell,@"isUserPlaying",&userPlaying) || !userPlaying)return NO;
    if(!HGAPlaybackLaunchTimestamp)HGAPlaybackLaunchTimestamp=CFAbsoluteTimeGetCurrent();
    CFAbsoluteTime now=CFAbsoluteTimeGetCurrent();
    NSTimeInterval remaining=MAX(0,HGAPlaybackLaunchTimestamp+2.4-now);
    NSNumber *cellStart=objc_getAssociatedObject(cell,&HGACellPlayStartKey);
    if(cellStart)remaining=MAX(remaining,cellStart.doubleValue+1.25-now);
    if(remaining>0) {
        if(outGrace)*outGrace=remaining;
        return YES;
    }
    return NO;
}
static BOOL HGAPlaybackCanvasHasVisibleCover(UIView *cell) {
    if(!cell)return NO;
    UIView *cover=HGAViewGetter(cell,"coverImageView",cell);
    if(![cover isKindOfClass:UIImageView.class] || cover.hidden || cover.alpha<0.05)return NO;
    return ((UIImageView *)cover).image!=nil;
}
static BOOL HGAPlaybackShouldSuppressLoadingSpinner(UIView *spinner,NSTimeInterval *outGrace) {
    if(outGrace)*outGrace=0;
    if(!HGAppearanceEnabled() || !spinner.window)return NO;
    UIView *cell=HGAPlayerCanvas(spinner);
    if(!cell)return NO;
    BOOL playing=NO;
    if(HGABoolGetter(cell,@"isPlaying",&playing) && playing)return YES;
    if(HGAPlaybackCanvasIsScrollingOrDisplaced(cell))return YES;
    // Do not hide the loading indicator over a blank black canvas (e.g. cold segment jump
    // where episodeInfo is uncached and no coverImageView image is available yet).
    if(HGReadObjectGetter(cell,"coverImageView") && !HGAPlaybackCanvasHasVisibleCover(cell))return NO;
    CFAbsoluteTime now=CFAbsoluteTimeGetCurrent();
    NSTimeInterval remaining=0;
    NSNumber *cellStart=objc_getAssociatedObject(cell,&HGACellPlayStartKey);
    if(cellStart)remaining=MAX(remaining,cellStart.doubleValue+0.85-now);
    if(remaining>0) {
        if(outGrace)*outGrace=remaining;
        return YES;
    }
    return NO;
}
static void HGAApplyLoadingSpinner(UIView *spinner) {
    if(!spinner)return;
    NSTimeInterval grace=0;
    if(HGAPlaybackShouldSuppressLoadingSpinner(spinner,&grace)) {
        if(![spinner.layer animationForKey:HGAPlaybackGraceOpacity]) {
            CABasicAnimation *cover=[CABasicAnimation animationWithKeyPath:@"opacity"];
            cover.fromValue=@0;
            cover.toValue=@0;
            cover.duration=0.001;
            cover.fillMode=kCAFillModeBoth;
            cover.removedOnCompletion=NO;
            [spinner.layer addAnimation:cover forKey:HGAPlaybackGraceOpacity];
        }
        if(grace>0) {
            HGAPlaybackButtonSuppression *state=objc_getAssociatedObject(spinner,&HGAPlaybackButtonSuppressKey);
            if(!state) {
                state=[HGAPlaybackButtonSuppression new];
                objc_setAssociatedObject(spinner,&HGAPlaybackButtonSuppressKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
            CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+grace+0.04;
            if(deadline>state.scheduledUntil+0.02) {
                state.scheduledUntil=deadline;
                NSUInteger gen=++state.generation;
                __weak UIView *weakSpinner=spinner;
                __weak HGAPlaybackButtonSuppression *weakState=state;
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)((grace+0.04)*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
                    HGAPlaybackButtonSuppression *liveState=weakState;
                    UIView *liveSpinner=weakSpinner;
                    if(!liveState || liveState.generation!=gen)return;
                    liveState.scheduledUntil=0;
                    if(liveSpinner && !HGAApplying)HGAApplyLoadingSpinner(liveSpinner);
                });
            }
        }
    } else if([spinner.layer animationForKey:HGAPlaybackGraceOpacity]) {
        HGAPlaybackButtonSuppression *state=objc_getAssociatedObject(spinner,&HGAPlaybackButtonSuppressKey);
        if(state){state.generation++;state.scheduledUntil=0;}
        [spinner.layer removeAnimationForKey:HGAPlaybackGraceOpacity];
    }
}
static void HGAUpdateCellLoadingSpinners(UIView *owner) {
    Class loadingClass=objc_lookUpClass("FQVShortVideoLoadingView");
    if(!loadingClass || !owner)return;
    UIView *scope=HGAPlayerCanvas(owner) ?: owner;
    for(UIView *child in HGADescendants(scope,64))
        if([child isKindOfClass:loadingClass])HGAApplyLoadingSpinner(child);
}
static void HGAApplyPlaybackButton(UIView *root) {
    HGAUpdateCellLoadingSpinners(root);
    UIButton *mounted=root.window ? (id)HGALazyControlSubview(root,"_playBtn","playBtn") : nil;
    if(![mounted isKindOfClass:UIButton.class])mounted=nil;
    NSTimeInterval grace=0;
    BOOL shouldCover=mounted ? HGAPlaybackShouldCoverButton(root,&grace) : NO;
    if(mounted) {
        if(shouldCover) {
            if(![mounted.layer animationForKey:HGAPlaybackGraceOpacity]) {
                CABasicAnimation *cover=[CABasicAnimation animationWithKeyPath:@"opacity"];
                cover.fromValue=@0;
                cover.toValue=@0;
                cover.duration=0.001;
                cover.fillMode=kCAFillModeBoth;
                cover.removedOnCompletion=NO;
                [mounted.layer addAnimation:cover forKey:HGAPlaybackGraceOpacity];
            }
            if(grace>0) {
                HGAPlaybackButtonSuppression *state=objc_getAssociatedObject(mounted,&HGAPlaybackButtonSuppressKey);
                if(!state) {
                    state=[HGAPlaybackButtonSuppression new];
                    objc_setAssociatedObject(mounted,&HGAPlaybackButtonSuppressKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                }
                CFAbsoluteTime deadline=CFAbsoluteTimeGetCurrent()+grace+0.04;
                if(deadline>state.scheduledUntil+0.02) {
                    state.scheduledUntil=deadline;
                    NSUInteger gen=++state.generation;
                    __weak UIView *weakRoot=root;
                    __weak HGAPlaybackButtonSuppression *weakState=state;
                    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)((grace+0.04)*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
                        HGAPlaybackButtonSuppression *liveState=weakState;
                        UIView *liveRoot=weakRoot;
                        if(!liveState || liveState.generation!=gen)return;
                        liveState.scheduledUntil=0;
                        if(liveRoot.window && !HGAApplying)HGAApplyPlaybackButton(liveRoot);
                    });
                }
            }
        } else {
            HGARestorePlaybackButtonAlpha(mounted);
        }
    }
    BOOL styled=root.window && HGAppearanceEnabled() && HGAppearanceFlag(@"player.rightGlass");
    UIButton *button=(styled && mounted.currentImage) ? mounted : nil;
    UIButton *previous=objc_getAssociatedObject(root,&HGAPlaybackButtonKey);
    if(previous!=button) {
        if(previous) {
            HGARestorePlaybackButtonAlpha(previous);
            HGARemoveGlass(previous);
        }
        objc_setAssociatedObject(root,&HGAPlaybackButtonKey,button,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    if(!button)return;
    CGRect bounds=button.bounds;
    UIImageView *icon=button.imageView;
    CGRect glyph=icon.image ? [icon convertRect:icon.bounds toView:button] : bounds;
    CGFloat side=MIN(MIN(CGRectGetWidth(bounds),CGRectGetHeight(bounds)),
        MIN(64,MAX(44,MAX(CGRectGetWidth(glyph),CGRectGetHeight(glyph))+8)));
    CGRect frame=CGRectMake(CGRectGetMidX(glyph)-side/2,CGRectGetMidY(glyph)-side/2,side,side);
    if(HGFlatPlayerStyle())HGAInstallFlatPlaybackButton(button,frame);
    else HGAInstallButtonGlass(button,HGALiquidButtonMaterial(),frame,side/2);
}
#include "AppearancePlayerBadges.inc"
static void HGAApplyPlayerControls(UIView *root) {
    NSString *name=NSStringFromClass(root.class);
    if([name isEqual:@"SSShortVideoRcmdReasonView"] || [name isEqual:@"SSShortVideoRcmdReasonTag"]) {
        HGAApplyPlayerBadge(root,[name isEqual:@"SSShortVideoRcmdReasonTag"]);
        return;
    }
    if([root isKindOfClass:objc_lookUpClass("FQVTransitionPlayerTopContentView")]) {
        for(HGAActionSheetMount *mount in HGAMountedActionSheets) {
            HGAActionSheetState *state=objc_getAssociatedObject(mount.sheetRoot,&HGAActionSheetKey);
            if(state.episodePreview==root){HGAAlignEpisodePreview(state,root);break;}
            UIView *transition=root.superview;
            if(transition && HGASheetTransition(state.surface)==transition) {
                NSString *kind=HGAPanelKind(HGAOwner(mount.sheetRoot));
                if([kind isEqual:@"share"] || [kind isEqual:@"longpress"])
                    HGAApplyActionSheet(mount.sheetRoot,kind);
            }
        }
        return;
    }
    if([root isKindOfClass:objc_lookUpClass("FQVShortVideoBaseLeftContainerView")]) {
        BOOL enabled=root.window && HGAppearanceEnabled();
        BOOL singleSeries=[root isKindOfClass:objc_lookUpClass("SSShortVideoSingleSeriesInfoLeftContainerView")];
        BOOL author=enabled && !singleSeries && HGAppearanceFlag(@"player.hideFeedAuthor");
        BOOL description=enabled && HGAppearanceFlag(@"player.hideFeedDescription");
        HGASetHidden(HGALazyControlSubview(root,"_nameLabel","nameLabel"),author);
        HGASetHidden(HGALazyControlSubview(root,"_nextImageView","nextImageView"),author);
        HGASetHidden(HGALazyControlSubview(root,"_titleLabel","titleLabel"),description);
        HGASetHidden(HGALazyControlSubview(root,"_expandedLabel","expandedLabel"),description);
        HGASetHidden(HGALazyControlSubview(root,"_videoChapterInfoLabel",NULL),description);
        if([root isKindOfClass:objc_lookUpClass("SSShortVideoPostVideoLeftContainerView")]) {
            HGASetHidden(HGALazyControlSubview(root,"_postContentLabel",NULL),description);
            HGASetHidden(HGALazyControlSubview(root,"_quoteContentLabel",NULL),description);
        }
        HGAUpdateFictionNotice(HGAPlayerCanvas(root) ?: root);
        HGAApplyTypography(root);
        return;
    }
    if([root isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerControlView")]) {
        UIView *full=HGALazyControlSubview(root,"_fullscreenBtn","fullscreenBtn");
        if(full) {
            NSString *mode=root.window && HGAppearanceEnabled() ? HGAppearanceString(@"player.fullscreenEntry") : nil;
            HGASetHidden(full,[mode isEqual:@"hide"]);
            UIView *caption=HGALazyControlSubview(root,"_fullscreenLabel",NULL);
            if(caption && ![caption isDescendantOfView:full])
                HGASetHidden(caption,[mode isEqual:@"hide"] || [mode isEqual:@"invisible"]);
            // Presentation opacity does not alter UIView alpha, its accessibility
            // action or the original hit rectangle. The host still owns visibility.
            NSString *key=@"honggo.fullscreenEntry.opacity";
            if([mode isEqual:@"invisible"]) {
                if(![full.layer animationForKey:key]) {
                    CABasicAnimation *ink=[CABasicAnimation animationWithKeyPath:@"opacity"];
                    ink.fromValue=@0;ink.toValue=@0;ink.duration=0.001;
                    ink.fillMode=kCAFillModeBoth;ink.removedOnCompletion=NO;
                    [full.layer addAnimation:ink forKey:key];
                }
            } else if([full.layer animationForKey:key])[full.layer removeAnimationForKey:key];
        }
        HGAUpdatePlayerGestures(root);
        HGAApplyPlaybackButton(root);
    }
    BOOL danmaku=[name isEqual:@"FQCShortVideoDanmakuEntranceView"];
    BOOL legacyDanmaku=NO;
    UIView *danmakuTarget=danmaku ? HGAApplyDanmakuParts(root,&legacyDanmaku) : nil;
    BOOL sheet=HGAEpisodeControl(root);
    BOOL enabled=HGAppearanceEnabled() && HGAppearanceFlag(sheet?@"panels.episodes":@"player.controlsGlass") && root.window;
    if(sheet && enabled)HGAEnsureEpisodeSheetAttached(root);
    BOOL ranges=[name isEqual:@"FQVShortVideoEpisodesNumberView"];
    if(ranges || [name isEqual:@"FQVShortVideoEpisodesNumberCell"]) {
        HGAActionSheetState *state=enabled ? HGAEpisodeSheetForControl(root) : nil;
        if(ranges) {
            NSMutableArray *fades=[NSMutableArray array];
            if(state) {
                HGAClearSheetBackground(state,root);
                if([root.superview isKindOfClass:UICollectionReusableView.class])
                    HGAClearSheetCover(state,root.superview);
                UICollectionView *list=(id)HGAViewGetter(root,"collectionView",root);
                if([list isKindOfClass:UICollectionView.class]) {
                    HGAClearSheetBackground(state,list);
                    HGAClearSheetCover(state,list.backgroundView);
                }
                for(NSString *getter in @[@"leftGradientView",@"rightGradientView"]) {
                    UIView *fade=HGAViewGetter(root,getter.UTF8String,root);
                    if(fade)[fades addObject:fade];
                }
            }
            HGAPlayerChromeTargets(root,nil,fades);
        } else if(state) {
            UICollectionViewCell *cell=(id)root;
            HGAClearSheetCover(state,cell);
            HGAClearSheetCover(state,cell.contentView);
            HGAClearSheetCover(state,cell.backgroundView);
            UILabel *label=(id)HGAViewGetter(cell,"titleLabel",cell);
            if(HGASheetUsesConvertedInk(state) && [label isKindOfClass:UILabel.class])HGAApplySheetLabel(state,label);
        }
        return;
    }
    if([root isKindOfClass:NSClassFromString(@"FQVShortVideoVPlayerEpisodeInfoView")]) {
        HGARegisterView(root);
        HGAApplyTypography(root);
        if(enabled)HGAPlayerControlGlass(root,NO,YES);
        else HGARestorePlayerControlGlass(root);
        return;
    }
    if([root isKindOfClass:NSClassFromString(@"FQVShortVideoControlCleanSwitchView")]) {
        HGARegisterView(root);
        if(!enabled || CGRectIsEmpty(root.bounds) || HGACleanSwitchOwnedByTrayPill(root)){HGARemoveGlass(root);return;}
        CGRect frame=HGAPlayerDetailEntryFrame(root,YES);
        HGAInstallButtonGlass(root,HGALiquidButtonMaterial(),frame,frame.size.width/2);
        return;
    }
    if([root isKindOfClass:NSClassFromString(@"FQVShortVideoPlayerBottomView")]) {
        HGARegisterView(root);
        // This tray fades in after its native children have completed layout.
        // Attach to the existing controls even during that fade.
        for(UIView *child in root.subviews)
            if([child isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerEpisodeInfoView")] ||
               [child isKindOfClass:objc_lookUpClass("FQVShortVideoControlCleanSwitchView")])
                HGAApplyPlayerControls(child);
        HGRefreshVideoBackdropForPlayer(root);
        return;
    }
    if([root isKindOfClass:NSClassFromString(@"SSShortVideoBottomInsertView")]) {
        HGARegisterView(root);
        HGAApplyTypography(root);
        HGAApplyBottomInsertTrayControls(root,enabled);
    }
    if(!enabled) {
        HGAPlayerChromeTargets(root,nil,nil);HGAApplyEpisodeCollectInk(root,NO);
        if(danmaku)HGAApplyDanmakuLegacyInk(root,NO);
        return;
    }
    NSMutableArray *targets=[NSMutableArray array],*paints=[NSMutableArray array];
    UIView *episodeEntry=nil;
    for(Class cls=object_getClass(root);cls && cls!=UIView.class;cls=class_getSuperclass(cls)) {
        for(NSString *getter in HGAPlayerControlGetters()[NSStringFromClass(cls)]) {
            UIView *target=[getter isEqual:@"fullscreenBtn"] ?
                HGALazyControlSubview(root,"_fullscreenBtn","fullscreenBtn") :
                HGAViewGetter(root,getter.UTF8String,root);
            if(!target)continue;
            if([getter isEqual:@"episodeInfoView"]) {
                if([target isKindOfClass:NSClassFromString(@"FQVShortVideoVPlayerEpisodeInfoView")]) {
                    HGAApplyPlayerControls(target);
                    continue;
                }
                episodeEntry=target;
            }
            [targets addObject:target];
        }
    }
    if(danmaku) {
        if(HGAVisible(danmakuTarget))[targets addObject:danmakuTarget];
        HGAApplyDanmakuLegacyInk(root,legacyDanmaku);
    }
    if([name isEqual:@"SSShortVideoDanmakuLeftAboveView"]) {
        UIView *entrance=HGAViewGetter(root,"danmakuEntranceView",root);
        if(entrance)HGAApplyPlayerControls(entrance);
        else {UIView *target=HGAViewGetter(root,"clickView",root);if(target)[targets addObject:target];}
    }
    // The collect button's orange paint is a separate gradient view, not its
    // tappable container. Hide only that named paint carrier, retaining the
    // foreground and the host's selected-state label/icon updates.
    if([name isEqual:@"SSShortVideoEpisodePanelCollectView"]) {
        HGAApplyEpisodeCollectInk(root,enabled);
        for(NSString *getter in @[@"bgView",@"shareBgView"]) {
            UIView *paint=HGAViewGetter(root,getter.UTF8String,root);
            if(paint)[paints addObject:paint];
        }
    }
    HGAPlayerChromeTargets(root,targets,paints);
    for(UIView *target in targets)HGAPlayerControlGlass(target,sheet,target==episodeEntry);
    if([name isEqual:@"SSShortVideoEpisodesViewItemCell"]) {
        // The host's custom setIsSelected: paints bgView independently of
        // UICollectionViewCell.selected. Preserve that authored state as tint.
        for(UIView *target in targets)HGASetGlassOverlay(target,
            [HGAState(target,NO).background colorWithAlphaComponent:0.18] ?: UIColor.clearColor);
        HGAActionSheetState *state=HGAEpisodeSheetForControl(root);
        UILabel *label=(id)HGAViewGetter(root,"textLabel",root);
        if(HGASheetUsesConvertedInk(state) && [label isKindOfClass:UILabel.class])HGAApplySheetLabel(state,label);
    }
}

static CGRect HGAPlayerNavigationContent(UIView *view,UIView *bar) {
    if(!HGAVisible(view))return CGRectNull;
    if([view isKindOfClass:UIButton.class]) {
        UIImageView *image=((UIButton *)view).imageView;
        if(image.image && HGAVisible(image))view=image;
    }
    CGRect bounds=view.bounds;
    if([view isKindOfClass:UILabel.class]) {
        UILabel *label=(UILabel *)view;
        if(!label.text.length && !label.attributedText.length)return CGRectNull;
        bounds=[label textRectForBounds:bounds limitedToNumberOfLines:label.numberOfLines];
    }
    return CGRectIsEmpty(bounds) ? CGRectNull : [view convertRect:bounds toView:bar];
}

static UIViewController *HGAPlayerDetailNavigationOwner(UIView *bar) {
    Class detail=NSClassFromString(@"SSShortVideoDetailViewController");
    Class album=NSClassFromString(@"SSShortVideoAlbumDetailViewController");
    for(UIViewController *owner=HGAOwner(bar);owner;owner=owner.parentViewController) {
        if((detail && [owner isKindOfClass:detail]) || (album && [owner isKindOfClass:album]))
            return owner;
    }
    return nil;
}

static UIView *HGAPlayerDetailNavigationTitle(UIView *bar) {
    // Detail playback can put the episode label on the enclosing controller's
    // own navigation view. The player component owns the adjacent back arrow.
    UIViewController *owner=HGAPlayerDetailNavigationOwner(bar);
    if(!owner)return nil;
    UIView *label=HGAViewGetter(owner,"navLeftLabel",owner.view);
    return label.window==bar.window ? label : nil;
}

static BOOL HGAViewIsInCleanPlayback(UIView *view) {
    if(!HGACleanPages.count || !view.window)return NO;
    HGACleanPlayback *clean=[HGACleanPages objectForKey:view.window];
    return clean.page && [view isDescendantOfView:clean.page];
}

static NSString *HGAViewPlainTextOrAttributed(UIView *view) {
    if(!view)return nil;
    NSString *text=HGAViewPlainText(view);
    if(text.length)return text;
    if([view isKindOfClass:UILabel.class])return [(UILabel *)view attributedText].string;
    return nil;
}

static BOOL HGAIsEpisodeTitleSeparator(unichar ch) {
    if([NSCharacterSet.whitespaceAndNewlineCharacterSet characterIsMember:ch])return YES;
    switch(ch) {
        case '|': case 0xFF5C: case 0x00B7: case ':': case 0xFF1A:
        case ',': case 0xFF0C: case '.': case '/': case '-':
        case 0x3001: case 0x3002: case '!': case 0xFF01: case '?': case 0xFF1F:
        case 0x300A: case '[': case 0x3010: case '(': case 0xFF08:
            return YES;
        default:
            return NO;
    }
}

static NSString *HGAExtractLeadingEpisodeTitle(NSString *raw) {
    if(![raw isKindOfClass:NSString.class] || raw.length<3)return nil;
    NSUInteger start=0,rawLen=raw.length;
    while(start<rawLen) {
        unichar c=[raw characterAtIndex:start];
        if([NSCharacterSet.whitespaceAndNewlineCharacterSet characterIsMember:c] ||
           c==0xFFFC || c==0x200B || c==0xFEFF) {
            start++;
        } else break;
    }
    if(rawLen-start<3 || [raw characterAtIndex:start]!=0x7B2C)return nil; // '第'
    unichar first=[raw characterAtIndex:start+1];
    if(first<'1' || first>'9')return nil;
    NSInteger num=0;
    NSUInteger idx=start+1;
    while(idx<rawLen && idx-start<=6) {
        unichar c=[raw characterAtIndex:idx];
        if(c<'0' || c>'9')break;
        num=num*10+(NSInteger)(c-'0');
        idx++;
    }
    if(num<=0 || idx>=rawLen || [raw characterAtIndex:idx]!=0x96C6)return nil; // '集'
    NSUInteger after=idx+1;
    if(after<rawLen && !HGAIsEpisodeTitleSeparator([raw characterAtIndex:after]))return nil;
    return [NSString stringWithFormat:@"第%ld集",(long)num];
}

static NSString *HGAReadEpisodeNumberGetter(id object,const char *selectorName) {
    if(!object || !selectorName || !selectorName[0])return nil;
    SEL sel=sel_registerName(selectorName);
    Method method=class_getInstanceMethod(object_getClass(object),sel);
    const char *enc=method ? method_getTypeEncoding(method) : NULL;
    if(!enc)return nil;
    NSInteger value=0;
    if(!strcmp(enc,"q16@0:8") || !strcmp(enc,"Q16@0:8")) {
        value=((NSInteger(*)(id,SEL))objc_msgSend)(object,sel);
    } else if(!strcmp(enc,"i16@0:8") || !strcmp(enc,"I16@0:8")) {
        value=(NSInteger)((int(*)(id,SEL))objc_msgSend)(object,sel);
    } else if(!strcmp(enc,"@16@0:8")) {
        id raw=((id(*)(id,SEL))objc_msgSend)(object,sel);
        if([raw isKindOfClass:NSNumber.class]) {
            value=[(NSNumber *)raw integerValue];
        } else if([raw isKindOfClass:NSString.class]) {
            NSString *str=(NSString *)raw;
            NSString *leading=HGAExtractLeadingEpisodeTitle(str);
            if(leading)return leading;
            if(str.length>=1 && str.length<=6) {
                unichar c0=[str characterAtIndex:0];
                BOOL allDigits=(c0>='1' && c0<='9');
                for(NSUInteger i=1;allDigits && i<str.length;i++) {
                    unichar c=[str characterAtIndex:i];
                    if(c<'0' || c>'9')allDigits=NO;
                }
                if(allDigits)value=str.integerValue;
            }
        }
    }
    return (value>=1 && value<=999999) ? [NSString stringWithFormat:@"第%ld集",(long)value] : nil;
}

static NSString *HGAEpisodeTitleFromObject(id obj) {
    if(!obj)return nil;
    static const char *const textGetters[]={
        "episodeTitle","episodeName","episodeText","chapterTitle",
        "videoChapterInfo","navTitle","leftTitle","title","desc","content"
    };
    for(NSUInteger i=0;i<sizeof(textGetters)/sizeof(textGetters[0]);i++) {
        id val=HGReadObjectGetter(obj,textGetters[i]);
        NSString *str=[val isKindOfClass:NSString.class] ? val :
            ([val isKindOfClass:NSAttributedString.class] ? [(NSAttributedString *)val string] : nil);
        NSString *parsed=HGAExtractLeadingEpisodeTitle(str);
        if(parsed)return parsed;
    }
    static const char *const numGetters[]={
        "episodeIndexNumber","episodeNumber","episodeNum","episodeNo","episode"
    };
    for(NSUInteger i=0;i<sizeof(numGetters)/sizeof(numGetters[0]);i++) {
        NSString *parsed=HGAReadEpisodeNumberGetter(obj,numGetters[i]);
        if(parsed)return parsed;
    }
    return nil;
}

static NSString *HGAEpisodeTitleFromLeftContainer(UIView *scope) {
    if(!scope)return nil;
    Class leftCls=objc_lookUpClass("FQVShortVideoBaseLeftContainerView");
    Class cellCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
    UIView *left=(leftCls && [scope isKindOfClass:leftCls]) ? scope : nil;
    if(!left) {
        UIView *baseInfo=HGAViewGetter(scope,"baseInfoView",scope);
        left=HGAViewGetter(baseInfo,"leftContainer",baseInfo);
    }
    if(!left && cellCls && [scope isKindOfClass:cellCls]) {
        UIView *hud=HGAViewGetter(scope,"vPlayerControlView",scope);
        UIView *baseInfo=HGAViewGetter(hud,"baseInfoView",hud);
        left=HGAViewGetter(baseInfo,"leftContainer",baseInfo);
    }
    if(!left && leftCls) {
        UIView *fallback=nil;
        for(UIView *node in HGADescendants(scope,96)) {
            if(![node isKindOfClass:leftCls])continue;
            if(HGAVisible(node)){left=node;break;}
            if(!fallback)fallback=node;
        }
        if(!left)left=fallback;
    }
    if(!left)return nil;
    UIView *nameLabel=HGALazyControlSubview(left,"_nameLabel","nameLabel");
    static const struct { const char *ivar; const char *getter; } slots[]={
        {"_videoChapterInfoLabel",NULL},
        {"_titleLabel","titleLabel"},
        {"_expandedLabel","expandedLabel"}
    };
    for(NSUInteger i=0;i<sizeof(slots)/sizeof(slots[0]);i++) {
        UIView *candidate=HGALazyControlSubview(left,slots[i].ivar,slots[i].getter);
        if(!candidate || candidate==nameLabel)continue;
        NSString *parsed=HGAExtractLeadingEpisodeTitle(HGAViewPlainTextOrAttributed(candidate));
        if(parsed)return parsed;
    }
    for(UIView *node in HGADescendants(left,32)) {
        if(node==left || node==nameLabel || (nameLabel && [node isDescendantOfView:nameLabel]))continue;
        if(![node isKindOfClass:UILabel.class] && !HGAIsYYLabel(node))continue;
        NSString *parsed=HGAExtractLeadingEpisodeTitle(HGAViewPlainTextOrAttributed(node));
        if(parsed)return parsed;
    }
    return nil;
}

static NSString *HGAStringGetter(id obj,const char *name) {
    id val=HGReadObjectGetter(obj,name);
    return [val isKindOfClass:NSString.class] && [(NSString *)val length] ? val : nil;
}

static UIWindow *HGAFindWindowForNavPrime(UIView *sourceView,id model) {
    if(sourceView.window)return sourceView.window;
    if(model) {
        id cellCtx=HGReadObjectGetter(model,"cellViewContext");
        if([cellCtx isKindOfClass:UIView.class] && [(UIView *)cellCtx window])return [(UIView *)cellCtx window];
        id cellView=HGReadObjectGetter(model,"cellView");
        if([cellView isKindOfClass:UIView.class] && [(UIView *)cellView window])return [(UIView *)cellView window];
    }
    UIWindow *fallback=nil;
    for(UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if(![scene isKindOfClass:UIWindowScene.class])continue;
        for(UIWindow *w in ((UIWindowScene *)scene).windows) {
            if(w.hidden || w.windowLevel!=UIWindowLevelNormal)continue;
            if(w.isKeyWindow)return w;
            if(!fallback)fallback=w;
        }
    }
    return fallback;
}

@interface HGAPendingEpisodeNavTitle : NSObject
@property(nonatomic,copy) NSString *title;
@property(nonatomic,copy) NSString *seriesId;
@property(nonatomic,copy) NSString *vid;
@property(nonatomic,weak) UIWindow *window;
@property(nonatomic) CFTimeInterval capturedAt;
@end
@implementation HGAPendingEpisodeNavTitle @end

static HGAPendingEpisodeNavTitle *HGAPendingNavTitle;

static void HGACapturePendingNavEpisodeTitle(UIView *sourceView,id model,id params) {
    if(!NSThread.isMainThread)return;
    id clip=HGReadObjectGetter(model,"shortVideoModel");
    id sourceData=HGReadObjectGetter(clip,"videoData");
    id series=HGReadObjectGetter(model,"seriesShortVideoModel");
    id paramEpisodeInfo=HGReadObjectGetter(params,"episodeInfo");
    NSString *sourceVid=HGAStringGetter(sourceData,"vid");
    NSString *paramVid=HGAStringGetter(params,"vid") ?: HGAStringGetter(paramEpisodeInfo,"vid");
    NSString *targetVid=paramVid ?: sourceVid;
    NSString *seriesId=HGAStringGetter(params,"seriesId") ?: HGAStringGetter(series,"seriesId") ?: HGAStringGetter(sourceData,"seriesId");
    BOOL redirected=(params!=nil && paramVid.length && sourceVid.length && ![paramVid isEqualToString:sourceVid]);

    NSString *title=nil;
    if(params) {
        title=HGAReadEpisodeNumberGetter(params,"episodeIndexNumber");
        if(!title)title=HGAEpisodeTitleFromObject(paramEpisodeInfo);
        if(!title && targetVid.length) {
            id list=HGReadObjectGetter(series,"videoList");
            if([list isKindOfClass:NSArray.class]) {
                NSUInteger checked=0;
                for(id entry in (NSArray *)list) {
                    if(++checked>200)break;
                    id vdata=HGReadObjectGetter(entry,"videoData");
                    if([targetVid isEqualToString:HGAStringGetter(vdata,"vid")]) {
                        title=HGAEpisodeTitleFromObject(vdata) ?: HGAEpisodeTitleFromObject(entry);
                        break;
                    }
                }
            }
        }
    }
    if(!title && !redirected) {
        title=HGAEpisodeTitleFromObject(sourceData) ?: HGAEpisodeTitleFromObject(model);
        if(!title) {
            UIView *scope=sourceView;
            if(!scope && model) {
                id c=HGReadObjectGetter(model,"cellViewContext") ?: HGReadObjectGetter(model,"cellView");
                if([c isKindOfClass:UIView.class])scope=c;
            }
            if(scope)title=HGAEpisodeTitleFromLeftContainer(scope);
        }
    }
    UIWindow *win=HGAFindWindowForNavPrime(sourceView,model);
    CFTimeInterval now=CACurrentMediaTime();
    if(title.length) {
        HGAPendingEpisodeNavTitle *pending=[HGAPendingEpisodeNavTitle new];
        pending.title=title;
        pending.seriesId=seriesId;
        pending.vid=targetVid;
        pending.window=win;
        pending.capturedAt=now;
        HGAPendingNavTitle=pending;
    } else if(redirected) {
        HGAPendingNavTitle=nil;
    } else if(HGAPendingNavTitle && now-HGAPendingNavTitle.capturedAt<1.0 &&
              (!win || !HGAPendingNavTitle.window || HGAPendingNavTitle.window==win)) {
        BOOL seriesMismatch=(seriesId.length && HGAPendingNavTitle.seriesId.length &&
                             ![seriesId isEqualToString:HGAPendingNavTitle.seriesId]);
        BOOL vidMismatch=(targetVid.length && HGAPendingNavTitle.vid.length &&
                          ![targetVid isEqualToString:HGAPendingNavTitle.vid]);
        if(seriesMismatch || vidMismatch)HGAPendingNavTitle=nil;
        else {
            if(seriesId.length && !HGAPendingNavTitle.seriesId.length)HGAPendingNavTitle.seriesId=seriesId;
            if(targetVid.length && !HGAPendingNavTitle.vid.length)HGAPendingNavTitle.vid=targetVid;
            if(win && !HGAPendingNavTitle.window)HGAPendingNavTitle.window=win;
        }
    }
}

static void HGACapturePendingNavEpisodeTitleFromContext(id context,id params) {
    if(!NSThread.isMainThread)return;
    id model=HGReadObjectGetter(context,"currentPlayModel") ?:
        HGReadObjectGetter(context,"currentVideoDataModel") ?:
        HGReadObjectGetter(context,"currentModel");
    UIView *sourceView=nil;
    if(model) {
        id c=HGReadObjectGetter(model,"cellViewContext") ?: HGReadObjectGetter(model,"cellView");
        if([c isKindOfClass:UIView.class])sourceView=c;
    }
    if(!sourceView) {
        id vc=HGReadObjectGetter(context,"viewController");
        if([vc isKindOfClass:UIViewController.class])sourceView=[(UIViewController *)vc viewIfLoaded];
    }
    HGACapturePendingNavEpisodeTitle(sourceView,model,params);
}

static void (*HGAOriginalDistributionClick)(id,SEL);
static void (*HGAOriginalNavPrepareSeries)(id,SEL,id,id,NSInteger);

static void HGADistributionDidClickPrimed(id manager,SEL cmd) {
    if(NSThread.isMainThread) {
        id model=HGReadObjectGetter(manager,"videoDataModel");
        UIView *dist=HGReadObjectGetter(manager,"distributionView");
        UIView *scope=nil;
        if([dist isKindOfClass:UIView.class]) {
            Class hudCls=objc_lookUpClass("FQVShortVideoVPlayerControlView");
            Class cellCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
            for(UIView *anc=dist;anc;anc=anc.superview) {
                if((hudCls && [anc isKindOfClass:hudCls]) || (cellCls && [anc isKindOfClass:cellCls])) {
                    scope=anc;
                    break;
                }
            }
            if(!scope)scope=dist.superview ?: dist;
        }
        HGACapturePendingNavEpisodeTitle(scope,model,nil);
    }
    if(HGAOriginalDistributionClick)HGAOriginalDistributionClick(manager,cmd);
}

static void HGANavPrepareSeriesObserver(id manager,SEL cmd,id context,id params,NSInteger feedType) {
    if(HGAOriginalNavPrepareSeries)HGAOriginalNavPrepareSeries(manager,cmd,context,params,feedType);
    HGACapturePendingNavEpisodeTitleFromContext(context,params);
}

static void HGAInstallNavEpisodePrimingHooks(void) {
    Class distMgr=objc_lookUpClass("SSShortVideoAboveProgressViewManager");
    if(distMgr && !HGAOriginalDistributionClick) {
        HGAOriginalDistributionClick=(void(*)(id,SEL))HGInstallVerifiedHook(distMgr,
            sel_registerName("distributionViewDidClick"),"v16@0:8",(IMP)HGADistributionDidClickPrimed,@"appearance");
    }
    Class videoMgr=objc_lookUpClass("SSShortVideoManager");
    if(videoMgr && !HGAOriginalPrepareSeries && !HGAOriginalNavPrepareSeries) {
        HGAOriginalNavPrepareSeries=(void(*)(id,SEL,id,id,NSInteger))HGInstallVerifiedHook(videoMgr,
            sel_registerName("shortVideoListVCContext:willShowSingleShortVideoListVCWithParams:feedType:"),
            "v40@0:8@16@24q32",(IMP)HGANavPrepareSeriesObserver,@"appearance");
    }
}

static void HGAApplyPlayerNavigation(id component);
static char HGAPlayerNavPrimeKey;
static NSUInteger HGAPlayerNavActivePrimeCount;

static BOOL HGAHasActivePlayerNavPrime(void) {
    return HGAPlayerNavActivePrimeCount>0;
}

@interface HGAPlayerNavPrimeWatcher : NSObject
@property(nonatomic,weak) id component;
@property(nonatomic,weak) UIView *bar;
@property(nonatomic,strong) CADisplayLink *displayLink;
@property(nonatomic) CFTimeInterval deadline;
- (void)start;
- (void)stop;
@end

@interface HGAPlayerNavPrimeState : NSObject
@property(nonatomic,strong) UILabel *label;
@property(nonatomic,copy) NSString *primedTitle;
@property(nonatomic,weak) UIWindow *attachedWindow;
@property(nonatomic) BOOL nativeTitleObserved;
@property(nonatomic) BOOL activeCounted;
@property(nonatomic) CFTimeInterval armedAt;
@property(nonatomic,strong) HGAPlayerNavPrimeWatcher *watcher;
@end

@implementation HGAPlayerNavPrimeWatcher
- (void)start {
    if(self.displayLink || !NSThread.isMainThread)return;
    CADisplayLink *link=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];
    [link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    self.displayLink=link;
}
- (void)stop {
    CADisplayLink *link=self.displayLink;
    self.displayLink=nil;
    if(!link)return;
    if(NSThread.isMainThread)[link invalidate];
    else dispatch_async(dispatch_get_main_queue(),^{[link invalidate];});
}
- (void)tick:(__unused CADisplayLink *)link {
    if(!NSThread.isMainThread || HGAApplying)return;
    id comp=self.component;
    UIView *bar=self.bar;
    if(!comp || !bar || !bar.window) {
        [self stop];
        if(comp)HGAApplyPlayerNavigation(comp);
        return;
    }
    HGAPlayerNavPrimeState *prime=objc_getAssociatedObject(comp,&HGAPlayerNavPrimeKey);
    if(!prime || !prime.label) {[self stop];return;}
    if(!HGAppearanceEnabled() || HGAViewIsInCleanPlayback(bar)) {
        [self stop];
        HGAApplyPlayerNavigation(comp);
        return;
    }
    UIView *compNavTitle=HGAViewGetter(comp,"navLeftLabel",bar);
    UIView *detailNavTitle=HGAPlayerDetailNavigationTitle(bar);
    BOOL nativeReady=!CGRectIsNull(HGAPlayerNavigationContent(compNavTitle,bar)) ||
        !CGRectIsNull(HGAPlayerNavigationContent(detailNavTitle,bar));
    if(nativeReady || CACurrentMediaTime()>=self.deadline) {
        if(!nativeReady)prime.nativeTitleObserved=YES;
        [self stop];
        HGAApplyPlayerNavigation(comp);
    }
}
@end

@implementation HGAPlayerNavPrimeState
- (void)dealloc {
    HGAPlayerNavPrimeWatcher *w=_watcher;
    UILabel *l=_label;
    BOOL counted=_activeCounted;
    _watcher=nil;_label=nil;_activeCounted=NO;
    if(NSThread.isMainThread) {
        if(counted && HGAPlayerNavActivePrimeCount>0)HGAPlayerNavActivePrimeCount--;
        [w stop];
        [l removeFromSuperview];
    } else if(w || l || counted) {
        dispatch_async(dispatch_get_main_queue(),^{
            if(counted && HGAPlayerNavActivePrimeCount>0)HGAPlayerNavActivePrimeCount--;
            [w stop];
            [l removeFromSuperview];
        });
    }
}
@end

static void HGAClearPlayerNavPrime(HGAPlayerNavPrimeState *prime,BOOL resetObservation) {
    if(!prime)return;
    [prime.watcher stop];
    prime.watcher=nil;
    [prime.label removeFromSuperview];
    prime.label=nil;
    if(prime.activeCounted) {
        prime.activeCounted=NO;
        if(HGAPlayerNavActivePrimeCount>0)HGAPlayerNavActivePrimeCount--;
    }
    prime.primedTitle=nil;
    prime.armedAt=0;
    if(resetObservation)prime.nativeTitleObserved=NO;
}

static NSString *HGADirectEpisodeTitleForDetail(UIViewController *detailOwner,UIView *compNavTitle,UIView *detailNavTitle) {
    NSString *title=HGAExtractLeadingEpisodeTitle(HGAViewPlainTextOrAttributed(compNavTitle));
    if(title)return title;
    title=HGAExtractLeadingEpisodeTitle(HGAViewPlainTextOrAttributed(detailNavTitle));
    if(title)return title;
    if(!detailOwner)return nil;
    static const char *const paramGetters[]={"openParams","params","videoOpenParams"};
    for(NSUInteger i=0;i<sizeof(paramGetters)/sizeof(paramGetters[0]);i++) {
        id p=HGReadObjectGetter(detailOwner,paramGetters[i]);
        if(!p)continue;
        title=HGAReadEpisodeNumberGetter(p,"episodeIndexNumber") ?: HGAEpisodeTitleFromObject(HGReadObjectGetter(p,"episodeInfo"));
        if(title)return title;
    }
    return nil;
}

static NSString *HGAConsumePrimedNavTitle(UIViewController *detailOwner,UIView *bar,
                                          UIView *compNavTitle,UIView *detailNavTitle,CFTimeInterval now) {
    NSString *direct=HGADirectEpisodeTitleForDetail(detailOwner,compNavTitle,detailNavTitle);
    if(direct.length) {
        if(HGAPendingNavTitle && (!HGAPendingNavTitle.window || HGAPendingNavTitle.window==bar.window))
            HGAPendingNavTitle=nil;
        return direct;
    }
    HGAPendingEpisodeNavTitle *pending=HGAPendingNavTitle;
    if(!pending || !pending.title.length)return nil;
    if(now-pending.capturedAt>=2.0) {
        HGAPendingNavTitle=nil;
        return nil;
    }
    if(pending.window && bar.window && pending.window!=bar.window)return nil;
    NSString *detailSeries=HGAStringGetter(detailOwner,"seriesId") ?:
        HGAStringGetter(HGReadObjectGetter(detailOwner,"openParams"),"seriesId") ?:
        HGAStringGetter(HGReadObjectGetter(detailOwner,"params"),"seriesId");
    if(detailSeries.length && pending.seriesId.length && ![detailSeries isEqualToString:pending.seriesId])
        return nil;
    NSString *consumed=pending.title;
    HGAPendingNavTitle=nil;
    return consumed;
}

static UILabel *HGAPlacePrimedNavTitleLabel(HGAPlayerNavPrimeState *prime,UIView *bar,UIView *back,CGRect backInk,
                                            UIView *compNavTitle,UIView *detailNavTitle,NSString *text,
                                            CGFloat anchorMidY,CGFloat maxRight) {
    UILabel *hostLabel=[detailNavTitle isKindOfClass:UILabel.class] ? (UILabel *)detailNavTitle :
        ([compNavTitle isKindOfClass:UILabel.class] ? (UILabel *)compNavTitle : nil);
    UILabel *label=prime.label;
    if(!label) {
        label=[UILabel new];
        label.accessibilityIdentifier=@"honggo.appearance.primedNavTitle";
        label.accessibilityElementsHidden=YES;
        label.isAccessibilityElement=NO;
        label.userInteractionEnabled=NO;
        label.backgroundColor=UIColor.clearColor;
        label.numberOfLines=1;
        label.lineBreakMode=NSLineBreakByClipping;
        prime.label=label;
    }
    UIFont *font=hostLabel.font ?: HGADerivedTypographyFont([UIFont systemFontOfSize:15.5 weight:UIFontWeightMedium],
        15.5,HGAppearanceFlag(@"fonts.enabled"));
    if(font && ![label.font isEqual:font])label.font=font;
    UIColor *color=hostLabel.textColor;
    if(!color || CGColorGetAlpha(color.CGColor)<=0.05)color=UIColor.whiteColor;
    if(![label.textColor isEqual:color])label.textColor=color;
    if(![label.text isEqualToString:text])label.text=text;

    CGFloat originX=NAN,centerY=anchorMidY;
    UIView *posCandidates[2]={detailNavTitle,compNavTitle};
    for(NSUInteger i=0;i<2;i++) {
        UIView *cand=posCandidates[i];
        if(!cand || cand.window!=bar.window)continue;
        CGPoint originInBar=[cand convertPoint:CGPointZero toView:bar];
        if(originInBar.x>=CGRectGetMaxX(backInk)+2.0 && originInBar.x<=CGRectGetMaxX(backInk)+36.0) {
            originX=originInBar.x;
            if(CGRectGetHeight(cand.bounds)>=10.0) {
                CGFloat midY=[cand convertPoint:CGPointMake(0,CGRectGetMidY(cand.bounds)) toView:bar].y;
                if(fabs(midY-anchorMidY)<=8.0)centerY=midY;
            }
            break;
        }
    }
    if(isnan(originX)) {
        CGFloat backMaxX=back ? CGRectGetMaxX([back convertRect:back.bounds toView:bar]) : CGRectGetMaxX(backInk);
        originX=MAX(CGRectGetMaxX(backInk)+14.0,MIN(backMaxX+2.0,CGRectGetMaxX(backInk)+20.0));
    }
    CGSize fit=[label sizeThatFits:CGSizeMake(220.0,40.0)];
    CGFloat available=maxRight-originX;
    CGFloat width=MIN(ceil(fit.width),available);
    CGFloat height=MAX(ceil(fit.height),18.0);
    if(width<8.0) {
        [label removeFromSuperview];
        return nil;
    }
    CGRect frame=CGRectMake(originX,centerY-height*0.5,width,height);
    if(!CGRectEqualToRect(label.frame,frame))label.frame=frame;
    if(label.hidden)label.hidden=NO;
    if(label.alpha<0.99)label.alpha=1.0;
    if(label.superview!=bar)[bar addSubview:label];
    HGAAppearanceMaterial *glass=HGAState(bar,NO).glass;
    if(glass && glass.superview==bar) {
        NSUInteger li=[bar.subviews indexOfObjectIdenticalTo:label];
        NSUInteger gi=[bar.subviews indexOfObjectIdenticalTo:glass];
        if(li!=NSNotFound && gi!=NSNotFound && li<gi)[bar insertSubview:label aboveSubview:glass];
    }
    if(!prime.activeCounted) {
        prime.activeCounted=YES;
        HGAPlayerNavActivePrimeCount++;
    }
    return label;
}

static void HGAEnsurePlayerNavPrimeWatcher(HGAPlayerNavPrimeState *prime,id component,UIView *bar,CFTimeInterval deadline) {
    HGAPlayerNavPrimeWatcher *watcher=prime.watcher;
    if(!watcher) {
        watcher=[HGAPlayerNavPrimeWatcher new];
        prime.watcher=watcher;
    }
    watcher.component=component;
    watcher.bar=bar;
    watcher.deadline=deadline;
    [watcher start];
}

static BOOL HGAPlayerNavIsDetailContext(UIView *bar,UIViewController *detailOwner) {
    if(detailOwner)return YES;
    UIViewController *owner=HGAOwner(bar);
    if(!owner)return NO;
    Class tabCtrlCls=objc_lookUpClass("SSTabBarController");
    for(UIViewController *anc=owner;anc;anc=anc.parentViewController) {
        if((tabCtrlCls && [anc isKindOfClass:tabCtrlCls]) || [anc isKindOfClass:UITabBarController.class])
            return NO;
    }
    return YES;
}

static void HGAApplyPlayerNavigation(id component) {
    if(!NSThread.isMainThread || HGAApplying)return;
    HGAApplying=YES;
    @try {
        if(!HGAPlayerNavigations)HGAPlayerNavigations=[NSHashTable weakObjectsHashTable];
        [HGAPlayerNavigations addObject:component];
        HGAApplyCleanNavigation(component);
        HGAPlayerNavPrimeState *prime=objc_getAssociatedObject(component,&HGAPlayerNavPrimeKey);
        id candidate=HGReadObjectGetter(component,"navBar");
        if(![candidate isKindOfClass:UIView.class]) {
            HGAClearPlayerNavPrime(prime,YES);
            HGAPlayerChromeTargets(component,nil,nil);
            return;
        }
        UIView *bar=candidate;
        if(!bar.window) {
            HGAClearPlayerNavPrime(prime,YES);
            HGAPlayerChromeTargets(component,nil,nil);
            return;
        }
        if(prime && prime.attachedWindow!=bar.window) {
            HGAClearPlayerNavPrime(prime,YES);
            prime.attachedWindow=bar.window;
        }
        UIViewController *detailOwner=HGAPlayerDetailNavigationOwner(bar);
        UIView *compNavTitle=HGAViewGetter(component,"navLeftLabel",bar);
        UIView *detailNavTitle=HGAPlayerDetailNavigationTitle(bar);
        if(compNavTitle)objc_setAssociatedObject(compNavTitle,&HGAPlayerNavTitleTagKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        if(detailNavTitle)objc_setAssociatedObject(detailNavTitle,&HGAPlayerNavTitleTagKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        HGAApplyTypography(bar);
        if(detailNavTitle && ![detailNavTitle isDescendantOfView:bar])HGAApplyTypography(detailNavTitle);
        if(!HGAppearanceEnabled()) {
            HGAClearPlayerNavPrime(prime,NO);
            HGAPlayerChromeTargets(component,nil,nil);
            return;
        }
        [bar layoutIfNeeded];
        UIView *back=HGAViewGetter(component,"backBtn",bar);
        CGRect backInk=HGAPlayerNavigationContent(back,bar);
        UIView *rate=HGAViewGetter(component,"playRateView",bar);
        CGRect rateInk=rate ? CGRectUnion(HGAPlayerNavigationContent(HGAViewGetter(component,"playRateImgView",rate),bar),
            HGAPlayerNavigationContent(HGAViewGetter(component,"playRateLabel",rate),bar)) : CGRectNull;
        if(CGRectIsNull(rateInk))rateInk=HGAPlayerNavigationContent(rate,bar);
        UIView *more=HGAViewGetter(component,"moreBtn",bar);
        CGRect moreInk=HGAPlayerNavigationContent(more,bar);
        CGRect anchor=!CGRectIsNull(backInk) ? [back convertRect:back.bounds toView:bar] :
            (!CGRectIsNull(rateInk) ? rateInk : moreInk);
        CGRect nativeTitle=HGAPlayerNavigationContent(compNavTitle,bar);
        if(CGRectIsNull(nativeTitle))nativeTitle=HGAPlayerNavigationContent(detailNavTitle,bar);
        CGRect title=nativeTitle;
        if(!CGRectIsNull(nativeTitle)) {
            if(HGAPendingNavTitle && (!HGAPendingNavTitle.window || HGAPendingNavTitle.window==bar.window))
                HGAPendingNavTitle=nil;
            if(prime) {
                prime.nativeTitleObserved=YES;
                HGAClearPlayerNavPrime(prime,NO);
            }
        } else if(HGAPlayerNavIsDetailContext(bar,detailOwner) && !CGRectIsNull(backInk) && !CGRectIsNull(anchor) &&
                  !HGAViewIsInCleanPlayback(bar) && !prime.nativeTitleObserved) {
            CFTimeInterval now=CACurrentMediaTime();
            NSString *primedText=nil;
            if(prime.primedTitle.length && now-prime.armedAt<1.5) {
                primedText=prime.primedTitle;
            } else {
                primedText=HGAConsumePrimedNavTitle(detailOwner,bar,compNavTitle,detailNavTitle,now);
            }
            if(primedText.length) {
                if(!prime) {
                    prime=[HGAPlayerNavPrimeState new];
                    objc_setAssociatedObject(component,&HGAPlayerNavPrimeKey,prime,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                }
                prime.attachedWindow=bar.window;
                if(![prime.primedTitle isEqualToString:primedText]) {
                    prime.primedTitle=primedText;
                    prime.armedAt=now;
                }
                CGFloat maxRight=CGRectGetWidth(bar.bounds)-16.0;
                if(!CGRectIsNull(rateInk))maxRight=MIN(maxRight,CGRectGetMinX(rateInk)-12.0);
                if(!CGRectIsNull(moreInk))maxRight=MIN(maxRight,CGRectGetMinX(moreInk)-12.0);
                UILabel *primedLabel=HGAPlacePrimedNavTitleLabel(prime,bar,back,backInk,compNavTitle,detailNavTitle,
                    primedText,CGRectGetMidY(anchor),maxRight);
                if(primedLabel) {
                    title=HGAPlayerNavigationContent(primedLabel,bar);
                    HGAEnsurePlayerNavPrimeWatcher(prime,component,bar,prime.armedAt+1.5);
                } else {
                    HGAClearPlayerNavPrime(prime,NO);
                }
            } else if(prime) {
                HGAClearPlayerNavPrime(prime,NO);
            }
        } else if(prime) {
            HGAClearPlayerNavPrime(prime,NO);
        }
        if(!HGAppearanceFlag(@"player.controlsGlass")) {
            HGAPlayerChromeTargets(component,nil,nil);
            return;
        }
        if(CGRectIsNull(anchor)){HGAPlayerChromeTargets(component,nil,nil);return;}
        NSMutableArray *targets=[NSMutableArray array];
        CGRect left=CGRectIsNull(backInk) ? CGRectNull : CGRectUnion(backInk,title);
        CGFloat height=34,centerY=CGRectGetMidY(anchor);
        UIView *controls[]={bar,rate,more};
        CGRect content[]={left,rateInk,moreInk};
        NSString *style=HGAppearanceString(@"player.material");
        for(NSUInteger i=0;i<3;i++) {
            UIView *target=controls[i];
            if(CGRectIsNull(content[i]))continue;
            CGFloat width=MAX(height,CGRectGetWidth(content[i])+14);
            CGRect pill=CGRectMake(CGRectGetMidX(content[i])-width/2,centerY-height/2,width,height);
            HGAInstallButtonGlass(target,style,[bar convertRect:pill toView:target],height/2);
            if(i==0 && back)HGAState(target,NO).glass.flexTouchHost=back;
            [targets addObject:target];
        }
        HGAPlayerChromeTargets(component,targets,nil);
    } @finally {HGAApplying=NO;}
}

// The episode sheet owns a bounded content root in the exported hierarchy.
// Permit iPad split-view episode sheets while never decorating a full-screen
// modal dismissal window.
static void HGAApplyEpisodeController(UIViewController *controller) {
    UIView *root=controller.view;
    BOOL enabled=HGAppearanceEnabled() && HGAppearanceFlag(@"panels.episodes") && root.window;
    if(enabled) {
        CGRect rect=[root convertRect:root.bounds toView:root.window];
        CGSize win=root.window.bounds.size;
        BOOL splitPane=HGASplitSheetContainer(root)!=nil &&
            rect.size.width>=240 && rect.size.width<win.width*0.78;
        if(!splitPane && rect.size.height>win.height*0.94)enabled=NO;
    }
    if(enabled)HGAApplyActionSheet(root,@"episodes");
    else HGARestoreActionSheet(root);
    // Concrete surfaces receive their own layout hooks, including reused cells.
    for(UIView *child in HGADescendants(root,480))if(HGAEpisodeControl(child))HGAApplyPlayerControls(child);
}

static void HGARefreshEpisodePage(UIViewController *page) {
    // A child can repaint while its parent's glass is being removed.
    if(!page.viewIfLoaded.window || !HGAPanelWantsGlass(@"episodes"))return;
    HGAEnsureEpisodeSheetAttached(page.view);
    for(UIViewController *parent=page.parentViewController;parent;parent=parent.parentViewController) {
        HGAActionSheetState *state=objc_getAssociatedObject(parent.viewIfLoaded,&HGAActionSheetKey);
        if(!state || !HGAIsEpisodesSheetController(parent) ||
           ![page.view isDescendantOfView:state.surface])continue;
        // The host remounts and themes its active page after the encompassing
        // card has been styled. Walk only the ancestry of its own collection.
        UIView *collection=HGAViewGetter(page,"collectionView",page.view);
        if([collection isKindOfClass:UICollectionView.class]) {
            HGAClearSheetCover(state,((UICollectionView *)collection).backgroundView);
            for(UIView *node=collection;node && node!=state.surface;node=node.superview)
                HGAClearSheetCover(state,node);
        }
        return;
    }
}
