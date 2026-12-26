// Mounted action sheets cover the plugin's Dock while the host owns the panel.
// This noninteractive marker follows the sheet through interactive dismissal
// and also handles hosts that remove their content without a controller callback.
static void HGARefreshSheetDockVisibility(UIWindow *window);
static void HGARestoreSheetPresentation(UIView *root);
static NSHashTable<UIView *> *HGAMountedActionSheets;
static BOOL HGAWindowHasActionSheet(UIWindow *window) {
    if(!window)return NO;
    for(UIView *marker in HGAMountedActionSheets) {
        UIView *surface=marker.superview;
        if(surface.window!=window || !HGAVisible(surface))continue;
        CGRect rect=CGRectIntersection([surface convertRect:surface.bounds toView:window],window.bounds);
        CGFloat bottom=CGRectGetMaxY(window.bounds);
        if(rect.size.width>=window.bounds.size.width*0.8 &&
            CGRectGetMinY(rect)<bottom-48 && CGRectGetMaxY(rect)>=bottom-24)return YES;
    }
    return NO;
}
@interface HGAActionSheetMount : UIView
@property(nonatomic,weak) UIWindow *previousWindow;
@property(nonatomic,weak) UIView *sheetRoot;
@end
@implementation HGAActionSheetMount
- (void)didMoveToWindow {
    [super didMoveToWindow];
    UIWindow *old=self.previousWindow;
    self.previousWindow=self.window;
    if(self.window) {
        if(!HGAMountedActionSheets)HGAMountedActionSheets=[NSHashTable weakObjectsHashTable];
        [HGAMountedActionSheets addObject:self];
    } else [HGAMountedActionSheets removeObject:self];
    if(old && old!=self.window) {
        HGARestoreSheetPresentation(self.sheetRoot);
        HGARefreshSheetDockVisibility(old);
        HGAUpdateScopedStatusBar(old);
    }
    HGARefreshSheetDockVisibility(self.window);
    HGAUpdateScopedStatusBar(self.window);
}
@end

@interface HGAActionSheetPlate : NSObject
@property(nonatomic,weak) UIView *view;
@property(nonatomic,strong) UIColor *source;
@property(nonatomic,strong) UIColor *applied;
@property(nonatomic,copy) NSAttributedString *sourceText;
@property(nonatomic,copy) NSAttributedString *appliedText;
@end
@implementation HGAActionSheetPlate @end

static const CGFloat HGACommentContinuousTopRadius=34.0;

@interface HGASheetCornerBackup : NSObject
@property(nonatomic) CGFloat cornerRadius;
@property(nonatomic,copy) CALayerCornerCurve cornerCurve;
@property(nonatomic) CACornerMask maskedCorners;
@property(nonatomic) BOOL clipsToBounds;
@property(nonatomic) BOOL masksToBounds;
@property(nonatomic,strong) CALayer *layerMask;
@property(nonatomic) BOOL hadLayerMask;
@property(nonatomic,strong) id cornerConfiguration;
@property(nonatomic) BOOL hadCornerConfiguration;
@end
@implementation HGASheetCornerBackup @end

// A single material behind the sheet's native controls and content.
@interface HGAActionSheetState : NSObject
@property(nonatomic,weak) UIView *surface;
@property(nonatomic,weak) UITableView *settingsTable;
@property(nonatomic,strong) HGAActionSheetMount *dockMount;
@property(nonatomic,strong) NSMapTable<UIView *,UIColor *> *covers;
@property(nonatomic,strong) NSMapTable<UIView *,UIColor *> *ancestorCovers;
@property(nonatomic,strong) NSMapTable<UIVisualEffectView *,UIVisualEffect *> *effects;
@property(nonatomic,strong) NSHashTable<UIView *> *shareCells;
@property(nonatomic,strong) NSHashTable<UIView *> *adaptiveInkViews;
@property(nonatomic,strong) NSMapTable<CALayer *,HGAActionSheetPlate *> *plates;
@property(nonatomic,strong) NSMapTable<UILabel *,HGAActionSheetPlate *> *labels;
@property(nonatomic,strong) NSMapTable<UIView *,HGASheetCornerBackup *> *commentCornerBackups;
@property(nonatomic) BOOL isCommentSheet;
@property(nonatomic) CGFloat commentTopRadius;
@property(nonatomic,weak) UIView *dimmer;
@property(nonatomic,weak) UIView *bubbleArrow;
@property(nonatomic) BOOL bubbleArrowSourceHidden;
@property(nonatomic,weak) UIView *episodePreview;
@property(nonatomic) CGFloat previewOffset;
@property(nonatomic,strong) UIColor *dimmerPaint;
@property(nonatomic,strong) UIColor *overlay;
@property(nonatomic) CGFloat overlayOpacity;
@property(nonatomic,copy) NSString *overlayKey;
@property(nonatomic) BOOL nativeClear;
@property(nonatomic) BOOL unclipped;
@property(nonatomic) UIUserInterfaceStyle originalStyle;
@property(nonatomic) UIUserInterfaceStyle appliedStyle;
@property(nonatomic) BOOL rounding;
@property(nonatomic) CGFloat sourceRadius;
@property(nonatomic) CGFloat appliedRadius;
@property(nonatomic,copy) NSString *sourceCurve;
@property(nonatomic) CACornerMask sourceCorners;
@property(nonatomic) CACornerMask appliedCorners;
@property(nonatomic) BOOL sourceClips;
@property(nonatomic) BOOL borderOwned;
@property(nonatomic) CGFloat sourceBorderWidth;
@property(nonatomic,strong) UIColor *sourceBorderColor;
@end
@implementation HGAActionSheetState @end
static char HGAActionSheetKey;

static UIView *HGASheetTransition(UIView *surface) {
    Class type=objc_lookUpClass("FQVTransitionView");
    for(UIView *ancestor=surface.superview;ancestor;ancestor=ancestor.superview)
        if([ancestor isKindOfClass:type])return ancestor;
    return nil;
}

static UIView *HGASplitSheetContainer(UIView *surface) {
    if(!surface)return nil;
    Class splitSecondary=objc_lookUpClass("FQVSplitSecondaryViewController");
    Class splitBg=objc_lookUpClass("FQVSplitViewBackgroundViewController");
    for(UIViewController *vc=HGAOwner(surface);vc;vc=vc.parentViewController) {
        if(splitBg && [vc isKindOfClass:splitBg])return vc.viewIfLoaded;
        if(splitSecondary && [vc isKindOfClass:splitSecondary]) {
            UIViewController *bg=vc.parentViewController;
            if(splitBg && [bg isKindOfClass:splitBg] && bg.viewIfLoaded)return bg.viewIfLoaded;
            return vc.viewIfLoaded.superview ?: vc.viewIfLoaded;
        }
    }
    return nil;
}

static void HGARestoreSheetDimmer(HGAActionSheetState *state) {
    if([state.dimmer.backgroundColor isEqual:UIColor.clearColor])state.dimmer.backgroundColor=state.dimmerPaint;
    state.dimmer=nil;state.dimmerPaint=nil;
}
static void HGARestoreSheetBubbleArrow(HGAActionSheetState *state) {
    if(state.bubbleArrow && state.bubbleArrow.hidden && !state.bubbleArrowSourceHidden)
        state.bubbleArrow.hidden=NO;
    state.bubbleArrow=nil;state.bubbleArrowSourceHidden=NO;
}
static void HGASyncCommentContinuousTopCorners(HGAActionSheetState *state);
static void HGAMaintainTransitionBubbleArrow(UIView *transition) {
    if(!transition || !transition.window)return;
    UIView *arrow=HGAViewGetter(transition,"arrowView",transition);
    for(UIView *node in HGADescendants(transition,24)) {
        HGAActionSheetState *state=objc_getAssociatedObject(node,&HGAActionSheetKey);
        if(!state)continue;
        if(arrow && !arrow.hidden && state.bubbleArrow==arrow)arrow.hidden=YES;
        if(state.isCommentSheet && state.surface && [state.surface isDescendantOfView:transition])
            HGASyncCommentContinuousTopCorners(state);
    }
}

static void HGAAlignEpisodePreview(HGAActionSheetState *state,UIView *top) {
    UIView *previous=state.episodePreview;
    CGFloat oldOffset=state.previewOffset;
    CATransform3D applied=CATransform3DMakeTranslation(0,oldOffset,0);
    if(previous!=top) {
        if(previous && CATransform3DEqualToTransform(previous.layer.sublayerTransform,applied))
            previous.layer.sublayerTransform=CATransform3DIdentity;
        state.episodePreview=top;
        state.previewOffset=0;
    }
    if(!top)return;
    UIView *transition=top.superview;
    UIView *player=HGAViewGetter(top,"playerContainerView",top);
    CGFloat offset=0;
    if(player.superview==top && CGRectGetWidth(player.frame)>CGRectGetHeight(player.frame) &&
       fabs(CGRectGetWidth(player.frame)-CGRectGetWidth(top.bounds))<1) {
        // The native preview centers a full-width landscape movie above the
        // sheet. Translate only its visual contents to meet the card edge.
        CGRect sheet=[state.surface convertRect:state.surface.bounds toView:transition];
        CGFloat offscreen=MAX(0,CGRectGetMaxY(sheet)-CGRectGetMaxY(transition.bounds));
        offset=MAX(0,CGRectGetMaxY(top.bounds)-CGRectGetMaxY(player.frame)-offscreen);
    }
    CATransform3D current=top.layer.sublayerTransform;
    if(!CATransform3DIsIdentity(current) &&
       (previous!=top || !CATransform3DEqualToTransform(current,applied)))return;
    CATransform3D next=CATransform3DMakeTranslation(0,offset,0);
    if(!CATransform3DEqualToTransform(current,next))top.layer.sublayerTransform=next;
    state.previewOffset=offset;
}
static void HGARestoreSheetPresentation(UIView *root) {
    HGAActionSheetState *state=objc_getAssociatedObject(root,&HGAActionSheetKey);
    HGARestoreSheetDimmer(state);
    HGARestoreSheetBubbleArrow(state);
    HGAAlignEpisodePreview(state,nil);
}

@interface HGAShareInk : NSObject
@property(nonatomic,weak) UIImageView *icon;
@property(nonatomic,weak) UIView *plate;
@property(nonatomic,strong) UIImage *original;
@property(nonatomic,strong) UIImage *applied;
@property(nonatomic,strong) UIColor *tint;
@property(nonatomic,strong) UIColor *appliedTint;
@property(nonatomic,strong) UIColor *paint;
@end
@implementation HGAShareInk @end
static char HGAShareInkKey;

static UIColor *HGAShareForeground(void) {
    static UIColor *color;
    static dispatch_once_t once;
    dispatch_once(&once, ^{color=[UIColor colorWithDynamicProvider:^UIColor *(UITraitCollection *traits) {
        return traits.userInterfaceStyle==UIUserInterfaceStyleDark ? UIColor.whiteColor : UIColor.blackColor;
    }];});
    return color;
}

static UIColor *HGASharePlate(void) {
    static UIColor *color;
    static dispatch_once_t once;
    dispatch_once(&once, ^{color=[UIColor colorWithDynamicProvider:^UIColor *(UITraitCollection *traits) {
        return traits.userInterfaceStyle==UIUserInterfaceStyleDark
            ? [UIColor.whiteColor colorWithAlphaComponent:0.14] : [UIColor.blackColor colorWithAlphaComponent:0.07];
    }];});
    return color;
}

static UIColor *HGAActionSheetColor(CGFloat opacity) {
    return [UIColor colorWithDynamicProvider:^UIColor *(UITraitCollection *traits) {
        BOOL dark=traits.userInterfaceStyle==UIUserInterfaceStyleDark;
        // Over a black video surround, directly applying the opacity setting
        // leaves light-mode text on near-black glass. Keep a readable baseline
        // and map the setting over the remaining translucent range.
        CGFloat baseline=dark ? 0.54 : 0.62;
        CGFloat alpha=baseline+(1-baseline)*opacity;
        return [UIColor colorWithWhite:dark ? 0.10 : 1 alpha:alpha];
    }];
}

static BOOL HGASheetNeutralColor(UIColor *color,UITraitCollection *traits,CGFloat *white,CGFloat *alpha) {
    CGFloat red=0,green=0,blue=0;
    if(![[color resolvedColorWithTraitCollection:traits] getRed:&red green:&green blue:&blue alpha:alpha] ||
        MAX(red,MAX(green,blue))-MIN(red,MIN(green,blue))>=0.10)return NO;
    *white=0.2126*red+0.7152*green+0.0722*blue;
    return YES;
}

static void HGARestoreSheetLabel(HGAActionSheetState *state,UILabel *label) {
    HGAActionSheetPlate *ink=[state.labels objectForKey:label];
    if(ink) {
        BOOL restoreIgnoreCommon=HGAYYGetIgnoreCommonProperties(label);
        NSAttributedString *curText=HGAGetRichText(label);
        BOOL exactRich=ink.appliedText && (curText==ink.appliedText || [curText isEqual:ink.appliedText]);
        BOOL ownedRich=exactRich || (ink.appliedText && HGARichTextMatchesIgnoringAttributes(curText,ink.appliedText,HGAFontIgnoredKeys()));
        BOOL ownedColor=ink.applied && [label.textColor isEqual:ink.applied];
        if(ownedRich) {
            label.textColor=ink.source;
            if(ink.sourceText) {
                BOOL sameFonts=HGARichTextMatchesIgnoringAttributes(curText,ink.sourceText,HGAColorIgnoredKeys());
                if(exactRich && sameFonts)HGAWriteRichText(label,ink.sourceText);
                else HGAWriteRichText(label,HGARichTextMergeAttributes(curText,ink.sourceText,HGAColorIgnoredKeys()));
            }
        } else if(ownedColor && (!ink.appliedText || !curText)) {
            label.textColor=ink.source;
        }
        if(restoreIgnoreCommon)HGAYYSetIgnoreCommonProperties(label,YES);
    }
    [state.labels removeObjectForKey:label];
}

static BOOL HGASheetUsesConvertedInk(HGAActionSheetState *state) {
    return state && (state.nativeClear ||
        state.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
        state.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark);
}

static CGFloat HGASheetDirectAlpha(UIView *view) {
    if(!view || view.hidden || view.alpha<0.01)return 0;
    CGColorRef paint=view.layer.backgroundColor;
    CGFloat a=paint ? CGColorGetAlpha(paint) : 0;
    if(a<=0.82 && view.backgroundColor) {
        CGFloat pr=0,pg=0,pb=0,pa=0;
        if([[view.backgroundColor resolvedColorWithTraitCollection:view.traitCollection] getRed:&pr green:&pg blue:&pb alpha:&pa])
            a=pa;
    }
    return a*view.alpha;
}

static void HGAApplySheetLabel(HGAActionSheetState *state,UILabel *label) {
    if(!state.labels || !label)return;
    HGAActionSheetPlate *ink=[state.labels objectForKey:label];
    UIColor *current=label.textColor;
    NSAttributedString *text=HGAGetRichText(label);
    BOOL exactRich=ink.appliedText && (text==ink.appliedText || [text isEqual:ink.appliedText]);
    BOOL ownedRich=exactRich || (ink.appliedText && HGARichTextMatchesIgnoringAttributes(text,ink.appliedText,HGAFontIgnoredKeys()));
    BOOL ownedColor=ink.applied && [current isEqual:ink.applied];
    BOOL owned=ink && (ink.appliedText ? ownedRich : ownedColor);
    UIColor *original=owned ? ink.source : current;
    NSAttributedString *savedSourceText=owned ? ink.sourceText : [text copy];
    if(owned) {
        if(exactRich || !text || !ink.sourceText)text=ink.sourceText;
        else text=HGARichTextMergeAttributes(text,ink.sourceText,HGAColorIgnoredKeys());
    }
    BOOL settingsRow=[label isDescendantOfView:state.settingsTable];
    // Playback settings and night-mode sheets may pin child rows to light traits.
    // Glass contrast follows the sheet surface whenever it overrides to dark.
    BOOL dark=(settingsRow || state.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ?
        state.surface : label).traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
    if(state.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark)dark=YES;
    // Keep the text polarity supplied by the host for opaque selection chips
    // (including sibling background plates inside compact option cells).
    for(UIView *parent=label.superview;parent && parent!=state.surface;parent=parent.superview) {
        if(HGASheetDirectAlpha(parent)>0.82){HGARestoreSheetLabel(state,label);return;}
        if(CGRectGetWidth(parent.bounds)<=96 && CGRectGetHeight(parent.bounds)<=48) {
            for(UIView *sib in parent.subviews) {
                if(sib==label || [sib isKindOfClass:UILabel.class] || [sib isKindOfClass:UIImageView.class])continue;
                if(HGASheetDirectAlpha(sib)>0.82){HGARestoreSheetLabel(state,label);return;}
            }
        }
    }
    if(text.length) {
        __block NSMutableAttributedString *rewritten=nil;
        __block BOOL changedRich=NO;
        __block BOOL hasAnyRunColor=NO;
        [text enumerateAttribute:NSForegroundColorAttributeName inRange:NSMakeRange(0,text.length) options:0
            usingBlock:^(id value,NSRange range,__unused BOOL *stop) {
                UIColor *runColor=nil;
                if([value isKindOfClass:UIColor.class]) {
                    hasAnyRunColor=YES;
                    runColor=value;
                } else {
                    id ct=[text attribute:@"CTForegroundColor" atIndex:range.location effectiveRange:NULL];
                    if(ct && CFGetTypeID((__bridge CFTypeRef)ct)==CGColorGetTypeID()) {
                        hasAnyRunColor=YES;
                        runColor=[UIColor colorWithCGColor:(__bridge CGColorRef)ct];
                    } else {
                        runColor=original;
                    }
                }
                CGFloat rw=0,ra=0;
                if(!HGASheetNeutralColor(runColor,label.traitCollection,&rw,&ra) ||
                    (dark ? rw>=0.68 : rw<=0.40))return;
                CGFloat rLevel=dark ? (rw<0.24 ? 0.98 : 0.78) : (rw>0.80 ? 0.10 : 0.30);
                if(!rewritten)rewritten=[text mutableCopy];
                [rewritten addAttribute:NSForegroundColorAttributeName
                    value:[UIColor colorWithWhite:rLevel alpha:ra] range:range];
                // YYLabel/CoreText may store CTForegroundColor alongside NSForegroundColorAttributeName.
                [rewritten removeAttribute:@"CTForegroundColor" range:range];
                changedRich=YES;
            }];
        if(changedRich) {
            if(!ink){ink=[HGAActionSheetPlate new];[state.labels setObject:ink forKey:label];}
            ink.source=original;ink.sourceText=savedSourceText;
            CGFloat bw=0,ba=0;
            if(HGASheetNeutralColor(original,label.traitCollection,&bw,&ba) && (dark ? bw<0.68 : bw>0.40)) {
                CGFloat bLevel=dark ? (bw<0.24 ? 0.98 : 0.78) : (bw>0.80 ? 0.10 : 0.30);
                ink.applied=[UIColor colorWithWhite:bLevel alpha:ba];
            } else {
                ink.applied=original;
            }
            if(ink.applied && ![label.textColor isEqual:ink.applied])label.textColor=ink.applied;
            HGAWriteRichText(label,rewritten);
            ink.appliedText=[HGAGetRichText(label) copy] ?: [rewritten copy];
            return;
        }
        if(hasAnyRunColor) {
            HGARestoreSheetLabel(state,label);return;
        }
    }
    CGFloat white=0,alpha=0;
    if(!HGASheetNeutralColor(original,label.traitCollection,&white,&alpha) ||
        (dark ? white>=0.68 : white<=0.40)) {HGARestoreSheetLabel(state,label);return;}
    // Preserve disabled/secondary emphasis and any semantic colored text.
    CGFloat level=dark ? (white<0.24 ? 0.98 : 0.78) : (white>0.80 ? 0.10 : 0.30);
    if(!ink){ink=[HGAActionSheetPlate new];[state.labels setObject:ink forKey:label];}
    ink.source=original;ink.sourceText=savedSourceText;ink.applied=[UIColor colorWithWhite:level alpha:alpha];
    if(![label.textColor isEqual:ink.applied])label.textColor=ink.applied;
    ink.appliedText=[label.attributedText copy];
}

static void HGAClearSheetBackground(HGAActionSheetState *state,UIView *view) {
    UIColor *source=view.backgroundColor;
    if(source && ![source isEqual:UIColor.clearColor]) {
        [state.covers setObject:source forKey:view];view.backgroundColor=UIColor.clearColor;
    }
}

static void HGARestoreSheetPlate(HGAActionSheetState *state, CALayer *layer) {
    HGAActionSheetPlate *plate=[state.plates objectForKey:layer];
    if(plate) {
        if([plate.view isKindOfClass:UILabel.class]) {
            if(plate.view.backgroundColor && [plate.view.backgroundColor isEqual:plate.applied])
                plate.view.backgroundColor=plate.source;
        }
        if(layer.backgroundColor && CGColorEqualToColor(layer.backgroundColor,plate.applied.CGColor))
            layer.backgroundColor=plate.source.CGColor;
    }
    [state.plates removeObjectForKey:layer];
}

static void HGAApplySheetLayer(HGAActionSheetState *state, UIView *view,CALayer *layer, BOOL selected) {
    if(!layer)return;
    if(!selected){HGARestoreSheetPlate(state,layer);return;}
    HGAActionSheetPlate *plate=[state.plates objectForKey:layer];
    CGColorRef current=layer.backgroundColor;
    BOOL owned=plate && current && CGColorEqualToColor(current,plate.applied.CGColor);
    if(!owned && (!current || CGColorGetAlpha(current)<0.01)) {
        [state.plates removeObjectForKey:layer];return;
    }
    if(!plate) {
        plate=[HGAActionSheetPlate new];plate.view=view;
        [state.plates setObject:plate forKey:layer];
    }
    if(!owned)plate.source=[UIColor colorWithCGColor:current];
    BOOL dark=state.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
    plate.applied=[UIColor colorWithWhite:dark ? 1 : 0 alpha:dark ? 0.22 : 0.13];
    if(!CGColorEqualToColor(current,plate.applied.CGColor))layer.backgroundColor=plate.applied.CGColor;
}
static void HGAApplySheetPlate(HGAActionSheetState *state,UIView *view,BOOL selected) {
    if([view isKindOfClass:UILabel.class]) {
        CALayer *layer=view.layer;
        if(!layer)return;
        if(!selected){HGARestoreSheetPlate(state,layer);return;}
        HGAActionSheetPlate *plate=[state.plates objectForKey:layer];
        UIColor *current=view.backgroundColor;
        BOOL owned=plate && current && [current isEqual:plate.applied];
        if(!owned && (!current || CGColorGetAlpha(current.CGColor)<0.01)) {
            HGAApplySheetLayer(state,view,layer,selected);
            return;
        }
        if(!plate) {
            plate=[HGAActionSheetPlate new];plate.view=view;
            [state.plates setObject:plate forKey:layer];
        }
        if(!owned)plate.source=current;
        BOOL dark=state.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
        plate.applied=[UIColor colorWithWhite:dark ? 1 : 0 alpha:dark ? 0.22 : 0.13];
        if(![current isEqual:plate.applied])view.backgroundColor=plate.applied;
        if(layer.backgroundColor && !CGColorEqualToColor(layer.backgroundColor,plate.applied.CGColor))
            layer.backgroundColor=plate.applied.CGColor;
        return;
    }
    HGAApplySheetLayer(state,view,view.layer,selected);
}

static void HGAClearSheetCover(HGAActionSheetState *state,UIView *view) {
    UIColor *source=view.backgroundColor;
    CGFloat r=0,g=0,b=0,a=0;
    if([[source resolvedColorWithTraitCollection:view.traitCollection] getRed:&r green:&g blue:&b alpha:&a] &&
        a>0.8 && MAX(r,MAX(g,b))-MIN(r,MIN(g,b))<0.08) {
        HGAClearSheetBackground(state,view);
    }
}

static UIImage *HGAShareTemplate(UIImage *image) {
    UIImage *templated=[image imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];
    CGImageRef source=image.CGImage;
    if(!source || image.isSymbolImage || image.renderingMode==UIImageRenderingModeAlwaysTemplate)return templated;
    size_t width=CGImageGetWidth(source),height=CGImageGetHeight(source);
    if(width<8 || height<8 || width>256 || height>256)return templated;
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef context=CGBitmapContextCreate(NULL,width,height,8,width*4,space,
        kCGBitmapByteOrder32Big|kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    if(!context)return templated;
    CGContextDrawImage(context,CGRectMake(0,0,width,height),source);
    UInt8 *pixels=CGBitmapContextGetData(context);
    // Some destinations supply the glyph and a solid brand tile in one
    // asset. Only separate the glyph when the four inset corners agree.
    const UInt8 *samples[]={pixels+4*((height/5)*width+width/5),pixels+4*((height/5)*width+width*4/5),
        pixels+4*((height*4/5)*width+width/5),pixels+4*((height*4/5)*width+width*4/5)};
    int red=samples[0][0],green=samples[0][1],blue=samples[0][2];
    BOOL solid=YES;
    for(NSUInteger index=0;index<4;index++) {
        const UInt8 *pixel=samples[index];
        if(pixel[3]<245 || abs(pixel[0]-red)>20 || abs(pixel[1]-green)>20 || abs(pixel[2]-blue)>20)solid=NO;
    }
    if(solid) {
        NSUInteger marks=0,covered=0;
        for(size_t index=0;index<width*height;index++) {
            UInt8 *pixel=pixels+4*index;
            unsigned alpha=pixel[3];
            if(alpha>128)covered++;
            unsigned delta=MAX(abs(pixel[0]*255-(int)alpha*red),
                MAX(abs(pixel[1]*255-(int)alpha*green),abs(pixel[2]*255-(int)alpha*blue)))/255;
            alpha=delta>24 ? MIN(alpha,(delta-24)*3) : 0;
            if(alpha>64)marks++;
            pixel[0]=pixel[1]=pixel[2]=pixel[3]=alpha;
        }
        if(marks>width*height/80 && marks<covered*0.66) {
            CGImageRef glyph=CGBitmapContextCreateImage(context);
            if(glyph) {
                templated=[[UIImage imageWithCGImage:glyph scale:image.scale orientation:image.imageOrientation]
                    imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];
                CGImageRelease(glyph);
            }
        }
    }
    CGContextRelease(context);
    return templated;
}

static void HGARestoreShareInk(UIView *cell) {
    HGAShareInk *ink=objc_getAssociatedObject(cell,&HGAShareInkKey);
    if(!ink)return;
    if(ink.icon.image==ink.applied)ink.icon.image=ink.original;
    if([ink.icon.tintColor isEqual:ink.appliedTint])ink.icon.tintColor=ink.tint;
    if([ink.plate.backgroundColor isEqual:HGASharePlate()])ink.plate.backgroundColor=ink.paint;
    objc_setAssociatedObject(cell,&HGAShareInkKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

static void HGAApplyShareGlyph(UIView *cell,UIView *view,UIView *plate,UIColor *foreground) {
    UIImageView *icon=[view isKindOfClass:UIImageView.class] ? (id)view : nil;
    HGAShareInk *ink=objc_getAssociatedObject(cell,&HGAShareInkKey);
    if(ink && (ink.icon!=icon || ink.plate!=plate || !icon.image)) {
        HGARestoreShareInk(cell);ink=nil;
    }
    if(!icon.image || plate==icon)return;
    if(!ink) {
        ink=[HGAShareInk new];ink.icon=icon;ink.plate=plate;
        ink.tint=icon.tintColor;ink.paint=plate.backgroundColor;
        objc_setAssociatedObject(cell,&HGAShareInkKey,ink,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    if(icon.image!=ink.applied && icon.image!=ink.original) {
        ink.original=icon.image;
        ink.applied=HGAShareTemplate(icon.image);
    }
    if(![icon.tintColor isEqual:ink.appliedTint])ink.tint=icon.tintColor;
    ink.appliedTint=foreground;
    if(![icon.tintColor isEqual:foreground])icon.tintColor=foreground;
    if(plate && ![plate.backgroundColor isEqual:HGASharePlate()]) {
        ink.paint=plate.backgroundColor;plate.backgroundColor=HGASharePlate();
    }
    if(icon.image!=ink.applied)icon.image=ink.applied;
    ink.applied=icon.image;
}

static void HGAApplyShareInk(HGAActionSheetState *state,UIView *cell) {
    UIView *icon=HGAViewGetter(cell,"iconView",cell) ?: HGAViewGetter(cell,"iconImageView",cell);
    UIView *plate=HGAViewGetter(cell,"iconBackgroundView",cell) ?: HGAViewGetter(cell,"imageBottomMaskView",cell);
    BOOL settingsRow=HGASheetUsesConvertedInk(state) && [cell isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsCell")] &&
        [cell isDescendantOfView:state.settingsTable];
    BOOL sheetDark=state.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
        state.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
    UIColor *foreground=settingsRow ? (sheetDark ? UIColor.whiteColor : UIColor.blackColor) : HGAShareForeground();
    HGAApplyShareGlyph(cell,icon,plate,foreground);
    if(settingsRow) {
        UIView *arrow=HGAViewGetter(cell,"nextImageView",cell);
        if([arrow isKindOfClass:UIImageView.class]) {
            [state.shareCells addObject:arrow];
            HGAApplyShareGlyph(arrow,arrow,nil,[foreground colorWithAlphaComponent:0.64]);
        }
    }
}

static void HGARestoreCommentTopCorners(HGAActionSheetState *state) {
    if(!state.commentCornerBackups.count)return;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    for(UIView *view in state.commentCornerBackups.keyEnumerator.allObjects) {
        HGASheetCornerBackup *backup=[state.commentCornerBackups objectForKey:view];
        if(!backup)continue;
        if(@available(iOS 26.0,*)) {
            if(backup.hadCornerConfiguration && backup.cornerConfiguration)
                view.cornerConfiguration=backup.cornerConfiguration;
        }
        view.layer.cornerRadius=backup.cornerRadius;
        view.layer.cornerCurve=backup.cornerCurve;
        view.layer.maskedCorners=backup.maskedCorners;
        view.clipsToBounds=backup.clipsToBounds;
        view.layer.masksToBounds=backup.masksToBounds;
        if(backup.hadLayerMask && !view.layer.mask)view.layer.mask=backup.layerMask;
    }
    [state.commentCornerBackups removeAllObjects];
    [CATransaction commit];
}

static void HGAApplyCommentTopCornerView(HGAActionSheetState *state,UIView *view,CGFloat radius,CACornerMask corners,BOOL forceClip) {
    if(!state || !view)return;
    if(!state.commentCornerBackups)state.commentCornerBackups=[NSMapTable weakToStrongObjectsMapTable];
    HGASheetCornerBackup *backup=[state.commentCornerBackups objectForKey:view];
    if(!backup) {
        backup=[HGASheetCornerBackup new];
        backup.cornerRadius=view.layer.cornerRadius;
        backup.cornerCurve=view.layer.cornerCurve;
        backup.maskedCorners=view.layer.maskedCorners;
        backup.clipsToBounds=view.clipsToBounds;
        backup.masksToBounds=view.layer.masksToBounds;
        if(view.layer.mask) {
            backup.layerMask=view.layer.mask;
            backup.hadLayerMask=YES;
        }
        [state.commentCornerBackups setObject:backup forKey:view];
    } else if(view.layer.mask) {
        backup.layerMask=view.layer.mask;
        backup.hadLayerMask=YES;
    }
    if(view.layer.mask)view.layer.mask=nil;
    if(forceClip) {
        if(!view.clipsToBounds)view.clipsToBounds=YES;
        if(!view.layer.masksToBounds)view.layer.masksToBounds=YES;
    }
    if(fabs(view.layer.cornerRadius-radius)>0.01)view.layer.cornerRadius=radius;
    if(![view.layer.cornerCurve isEqual:kCACornerCurveContinuous])view.layer.cornerCurve=kCACornerCurveContinuous;
    if(view.layer.maskedCorners!=corners)view.layer.maskedCorners=corners;
}

static void HGASyncCommentContinuousTopCorners(HGAActionSheetState *state) {
    UIView *surface=state.surface;
    if(!state.isCommentSheet || !surface)return;
    UIView *splitContainer=HGASplitSheetContainer(surface);
    UIView *sheetBoundary=HGASheetTransition(surface) ?: splitContainer;
    CGFloat radius=MIN(state.commentTopRadius>0.0 ? state.commentTopRadius : HGACommentContinuousTopRadius,
                       MIN(CGRectGetWidth(surface.bounds),CGRectGetHeight(surface.bounds))*0.5);
    CACornerMask corners=splitContainer ? (kCALayerMinXMinYCorner|kCALayerMinXMaxYCorner) :
        (kCALayerMinXMinYCorner|kCALayerMaxXMinYCorner);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    HGAApplyCommentTopCornerView(state,surface,radius,corners,YES);
    HGAAppearanceMaterial *glass=HGAState(surface,NO).glass;
    if(glass) {
        if(state.nativeClear) {
            glass.materialCornerRadius=0;
            if(@available(iOS 26.0,*)) {
                UICornerRadius *topR=[UICornerRadius fixedRadius:radius];
                UICornerRadius *flatR=[UICornerRadius fixedRadius:0.0];
                UICornerConfiguration *cfg=splitContainer ?
                    [UICornerConfiguration configurationWithUniformRadius:topR] :
                    [UICornerConfiguration configurationWithUniformTopRadius:topR
                                                            bottomLeftRadius:flatR
                                                           bottomRightRadius:flatR];
                if(![glass.cornerConfiguration isEqual:cfg])glass.cornerConfiguration=cfg;
            }
        } else {
            glass.materialCornerRadius=radius;
            if(fabs(glass.layer.cornerRadius-radius)>0.01)glass.layer.cornerRadius=radius;
            if(![glass.layer.cornerCurve isEqual:kCACornerCurveContinuous])glass.layer.cornerCurve=kCACornerCurveContinuous;
            if(glass.layer.maskedCorners!=corners)glass.layer.maskedCorners=corners;
        }
    }
    if(sheetBoundary && !splitContainer) {
        for(UIView *anc=surface.superview;anc && anc!=sheetBoundary;anc=anc.superview) {
            BOOL hasMask=(anc.layer.mask!=nil);
            BOOL clips=anc.clipsToBounds || anc.layer.masksToBounds || anc.layer.cornerRadius>0.01 ||
                [state.commentCornerBackups objectForKey:anc]!=nil;
            if(!hasMask && !clips)continue;
            CGRect surfInAnc=[surface convertRect:surface.bounds toView:anc];
            if(fabs(CGRectGetMinY(surfInAnc))<=2.0 &&
               fabs(CGRectGetWidth(surfInAnc)-CGRectGetWidth(anc.bounds))<=4.0) {
                HGAApplyCommentTopCornerView(state,anc,radius,corners,anc.clipsToBounds || anc.layer.masksToBounds);
            }
        }
    }
    CGFloat surfW=CGRectGetWidth(surface.bounds);
    if(surfW>120.0 && !splitContainer) {
        for(UIView *sub in surface.subviews) {
            if(HGAOwnView(sub) || [sub isKindOfClass:HGAActionSheetMount.class])continue;
            if(CGRectGetMinY(sub.frame)<=1.5 && CGRectGetWidth(sub.bounds)>=surfW-2.0 &&
               CGRectGetHeight(sub.bounds)>=32.0) {
                if(sub.layer.mask || sub.clipsToBounds || sub.layer.masksToBounds ||
                   sub.layer.cornerRadius>0.01 || [state.commentCornerBackups objectForKey:sub]) {
                    HGAApplyCommentTopCornerView(state,sub,radius,corners,sub.clipsToBounds || sub.layer.masksToBounds);
                }
            }
        }
    }
    [CATransaction commit];
}

static void HGARestoreSheetRounding(HGAActionSheetState *state) {
    UIView *surface=state.surface;
    HGARestoreCommentTopCorners(state);
    if(state.borderOwned) {
        surface.layer.borderWidth=state.sourceBorderWidth;
        surface.layer.borderColor=state.sourceBorderColor.CGColor;
        state.borderOwned=NO;state.sourceBorderColor=nil;
    }
    if(!state.rounding)return;
    if(fabs(surface.layer.cornerRadius-state.appliedRadius)<0.01)surface.layer.cornerRadius=state.sourceRadius;
    if([surface.layer.cornerCurve isEqual:kCACornerCurveContinuous])surface.layer.cornerCurve=state.sourceCurve;
    if(surface.layer.maskedCorners==state.appliedCorners)surface.layer.maskedCorners=state.sourceCorners;
    if(surface.clipsToBounds)surface.clipsToBounds=state.sourceClips;
    state.rounding=NO;
}

static void HGARestoreSheetStyle(HGAActionSheetState *state) {
    UIView *surface=state.surface;
    if(state.appliedStyle!=UIUserInterfaceStyleUnspecified && surface.overrideUserInterfaceStyle==state.appliedStyle)
        surface.overrideUserInterfaceStyle=state.originalStyle;
    state.appliedStyle=UIUserInterfaceStyleUnspecified;
}

static void HGARestoreSheetOptics(HGAActionSheetState *state) {
    UIView *surface=state.surface;
    if(state.unclipped)surface.clipsToBounds=YES;
    state.unclipped=NO;
    HGARestoreSheetDimmer(state);
    HGARestoreSheetBubbleArrow(state);
}

static void HGAApplySheetAppearanceStyle(HGAActionSheetState *state,BOOL clear) {
    UIView *surface=state.surface;
    UIView *transition=HGASheetTransition(surface) ?: HGASplitSheetContainer(surface);

    BOOL hostDark=NO;
    BOOL hasHostTheme=HGAHostExplicitDarkMode(surface,&hostDark);
    UIUserInterfaceStyle desired=UIUserInterfaceStyleUnspecified;
    if(hasHostTheme && hostDark) {
        desired=UIUserInterfaceStyleDark;
    } else if(clear) {
        if(transition) {
            CGFloat red=0,green=0,blue=0,alpha=0;
            UIColor *surround=[transition.backgroundColor resolvedColorWithTraitCollection:transition.traitCollection];
            BOOL light=[surround getRed:&red green:&green blue:&blue alpha:&alpha] &&
                alpha>0.82 && 0.2126*red+0.7152*green+0.0722*blue>0.50;
            desired=light ? UIUserInterfaceStyleLight : UIUserInterfaceStyleDark;
        } else if(hasHostTheme) {
            desired=UIUserInterfaceStyleLight;
        } else if(surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark ||
                  surface.window.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark) {
            desired=UIUserInterfaceStyleDark;
        }
    } else if(!hasHostTheme) {
        UIUserInterfaceStyle baseline=state.appliedStyle!=UIUserInterfaceStyleUnspecified ?
            state.originalStyle : surface.overrideUserInterfaceStyle;
        if(baseline!=UIUserInterfaceStyleLight &&
           (baseline==UIUserInterfaceStyleDark || surface.window.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark))
            desired=UIUserInterfaceStyleDark;
    }

    if(desired==UIUserInterfaceStyleUnspecified) {
        HGARestoreSheetStyle(state);
        return;
    }
    if(surface.overrideUserInterfaceStyle!=desired) {
        if(state.appliedStyle==UIUserInterfaceStyleUnspecified || surface.overrideUserInterfaceStyle!=state.appliedStyle)
            state.originalStyle=surface.overrideUserInterfaceStyle;
        state.appliedStyle=desired;
        surface.overrideUserInterfaceStyle=desired;
        if(@available(iOS 17.0,*))[surface updateTraitsIfNeeded];
    }
}

static void HGAApplySheetOptics(HGAActionSheetState *state) {
    UIView *surface=state.surface;
    if(!state.isCommentSheet)HGARestoreSheetRounding(state);
    // The glass owns its optical shape. A host mask can belong to a transition.
    if(!state.isCommentSheet && !surface.layer.mask && surface.clipsToBounds){state.unclipped=YES;surface.clipsToBounds=NO;}
    UIView *transition=HGASheetTransition(surface);
    if(!transition)return;

    // The verified transition getter identifies the visual scrim. Keep its
    // UIView and gestures in place so touches outside the card still dismiss.
    UIView *dimmer=HGAViewGetter(transition,"bgView",transition);
    if(state.dimmer!=dimmer)HGARestoreSheetDimmer(state);
    CGFloat white=0,alpha=0;
    if(dimmer.superview==transition && dimmer.subviews.count==0 &&
        CGRectContainsRect(dimmer.frame,[surface convertRect:surface.bounds toView:transition]) &&
        HGASheetNeutralColor(dimmer.backgroundColor,dimmer.traitCollection,&white,&alpha) &&
        white<0.20 && alpha*dimmer.alpha>0.02 && alpha*dimmer.alpha<0.95) {
        state.dimmer=dimmer;state.dimmerPaint=dimmer.backgroundColor;dimmer.backgroundColor=UIColor.clearColor;
    }
}

static void HGARestoreActionSheet(UIView *root) {
    HGAActionSheetState *state=objc_getAssociatedObject(root,&HGAActionSheetKey);
    if(!state)return;
    UIView *surface=state.surface;
    [state.dockMount removeFromSuperview];
    HGAAlignEpisodePreview(state,nil);
    HGARemoveGlass(surface);
    HGARestoreSheetOptics(state);
    HGARestoreSheetStyle(state);
    for(UILabel *label in state.labels.keyEnumerator.allObjects)HGARestoreSheetLabel(state,label);
    for(UIView *cover in state.covers.keyEnumerator.allObjects) {
        if(HGAState(cover,NO).adaptiveInk)HGAApplyAdaptiveControlInk(cover,UIUserInterfaceStyleLight,NO);
        if([cover.backgroundColor isEqual:UIColor.clearColor])cover.backgroundColor=[state.covers objectForKey:cover];
    }
    for(UIView *cover in state.ancestorCovers.keyEnumerator.allObjects) {
        if([cover.backgroundColor isEqual:UIColor.clearColor])cover.backgroundColor=[state.ancestorCovers objectForKey:cover];
    }
    for(UIVisualEffectView *backing in state.effects.keyEnumerator)
        if(!backing.effect)backing.effect=[state.effects objectForKey:backing];
    for(UIView *cell in state.shareCells)HGARestoreShareInk(cell);
    for(UIView *hostView in state.adaptiveInkViews)HGAApplyAdaptiveControlInk(hostView,UIUserInterfaceStyleLight,NO);
    for(CALayer *layer in state.plates.keyEnumerator.allObjects)HGARestoreSheetPlate(state,layer);
    HGARestoreSheetRounding(state);
    objc_setAssociatedObject(root,&HGAActionSheetKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static UIView *HGAActionSheetSurface(UIView *root) {
    UIWindow *window=root.window;
    if(!window || CGRectIsEmpty(root.bounds))return nil;
    CGRect frame=[root convertRect:root.bounds toView:window];
    CGFloat windowWidth=CGRectGetWidth(window.bounds),windowHeight=CGRectGetHeight(window.bounds);
    if(frame.size.height<windowHeight*0.94)return root;
    if(HGASplitSheetContainer(root) && frame.size.width>=240 && frame.size.width<windowWidth*0.78)return root;
    // Some share implementations use a full-screen controller for their dim
    // and dismissal region. Only decorate a validated content getter there.
    UIViewController *owner=HGAOwner(root);
    for(NSString *name in @[@"panelView",@"containerView",@"contentView"]) {
        UIView *candidate=HGAViewGetter(owner,name.UTF8String,root);
        if(!candidate || candidate==root || [candidate isKindOfClass:UIScrollView.class])continue;
        CGRect rect=[candidate convertRect:candidate.bounds toView:window];
        if(rect.size.width>=windowWidth*0.8 && rect.size.height>=120 &&
            rect.size.height<windowHeight*0.94 && CGRectGetMaxY(rect)>=windowHeight-60 &&
            CGRectGetMaxY(rect)<=windowHeight+2)return candidate;
    }
    return nil;
}
static NSArray<NSString *> *HGAShareCells(void) {
    static NSArray<NSString *> *classes;
    static dispatch_once_t once;
    dispatch_once(&once, ^{classes=@[@"SSShortVideoMorePanelShareHeaderCell",@"SSVideoSharePanelControlCell",
        @"SSShortVideoShareActivityCell",@"SSShortVideoShareItemCell",@"FQVShortVideoSettingsShareCell",
        @"FQVShortVideoSettingsCell",@"FQVShortVideoSettingsFunCell"];});
    return classes;
}
static NSArray<NSString *> *HGAActionPanelSurfaces(void) {
    static NSArray<NSString *> *classes;
    static dispatch_once_t once;
    dispatch_once(&once, ^{classes=[@[@"SSShortVideoMorePanelShareHeaderView",@"SSVideoSharePanelView",@"SSVideoSharePanelControlView",
        @"FQVShortVideoSettingsOptionView",@"FQVShortVideoSettingsSwitchOptionView",
        @"FQVShortVideoSettingsSwitchOptionCell",@"FQVShortVideoSettingsOptionCell",
        @"FQVShortVideoSettingsSwitchOptionContainerView",@"FQVShortVideoSettingsBottomItemsView",
        @"SSShortVideoDefaultPlayRateEntranceView",@"FQVShortVideoSmartSpeedSelectCell",
        @"FQVShortVideoSelectViewControllerCell"]
        arrayByAddingObjectsFromArray:HGAShareCells()];});
    return classes;
}
static BOOL HGAPanelPart(UIView *view,NSArray<NSString *> *classes) {
    for(Class cls=object_getClass(view);cls && cls!=UIView.class;cls=class_getSuperclass(cls)) {
        if([classes containsObject:NSStringFromClass(cls)])return YES;
    }
    return NO;
}
static BOOL HGAIsShareCell(UIView *view) {
    return HGAPanelPart(view,HGAShareCells());
}
static BOOL HGAIsActionPanelSurface(UIView *view) {
    return HGAPanelPart(view,HGAActionPanelSurfaces());
}
// setupTabItems runs before the header takes its first countText snapshot.
// Seed only the current video's comment tab from the same opening parameter
// that the host passed for this panel. Later server counts still take priority.
static void HGAPrimeEpisodeCommentCount(id panel) {
    id param=HGReadObjectGetter(panel,"param");
    SEL countSel=sel_registerName("commentCount");
    Method countGetter=class_getInstanceMethod(object_getClass(param),countSel);
    if (!countGetter || strcmp(method_getTypeEncoding(countGetter),"q16@0:8")) return;
    NSInteger count=((NSInteger(*)(id,SEL))objc_msgSend)(param,countSel);
    if (count<=0) return;
    NSArray *items=HGReadObjectGetter(panel,"tabItems");
    if (![items isKindOfClass:NSArray.class]) return;
    SEL type=sel_registerName("type"),update=sel_registerName("updateCount:");
    for (id item in items) {
        Class cls=object_getClass(item);
        Method getType=class_getInstanceMethod(cls,type),setCount=class_getInstanceMethod(cls,update);
        if (!getType || strcmp(method_getTypeEncoding(getType),"Q16@0:8") ||
            !setCount || strcmp(method_getTypeEncoding(setCount),"v24@0:8q16") ||
            ((NSUInteger(*)(id,SEL))objc_msgSend)(item,type)!=0) continue;
        NSString *formatted=HGReadObjectGetter(item,"countText");
        if (!formatted || ([formatted isKindOfClass:NSString.class] && !formatted.length))
            ((void(*)(id,SEL,NSInteger))objc_msgSend)(item,update,count);
        return;
    }
}
static BOOL HGAIsCommentSurface(UIView *view) {
    return HGAPanelPart(view,HGACommentSurfaces());
}
static BOOL HGAIsCommentRow(UIView *view) {
    static Class cellClass,commonClass,replyClass,footerClass,introClass;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        cellClass=objc_lookUpClass("FQCShortVideoCommentCell");
        commonClass=objc_lookUpClass("FQCShortVideoCommentCommonCell");
        replyClass=objc_lookUpClass("FQCShortVideoCommentReplyCell");
        footerClass=objc_lookUpClass("FQCShortVideoCommentSectionFooterView");
        introClass=objc_lookUpClass("FQCShortVideoCommentSeriesIntroCell");
    });
    return (cellClass && [view isKindOfClass:cellClass]) ||
        (commonClass && [view isKindOfClass:commonClass]) ||
        (replyClass && [view isKindOfClass:replyClass]) ||
        (footerClass && [view isKindOfClass:footerClass]) ||
        (introClass && [view isKindOfClass:introClass]);
}
static BOOL HGAIsCommentTextView(UIView *view) {
    if(!view)return NO;
    if([view isKindOfClass:UILabel.class])return YES;
    Class yy=objc_lookUpClass("YYLabel");
    return yy && [view isKindOfClass:yy];
}
static BOOL HGAPanelWantsGlass(NSString *kind) {
    return HGAppearanceEnabled() && HGAppearanceFlag([@"panels." stringByAppendingString:kind]);
}

static void HGAApplyActionSheet(UIView *root,NSString *kind);
static void HGAEnsureCommentSheetAttached(UIView *view) {
    if(!view.window || !HGAPanelWantsGlass(@"comment"))return;
    for(UIView *ancestor=view.superview;ancestor;ancestor=ancestor.superview) {
        if(objc_getAssociatedObject(ancestor,&HGAActionSheetKey))return;
    }
    for(UIViewController *owner=HGAOwner(view);owner;owner=owner.parentViewController) {
        if([HGAPanelKind(owner) isEqual:@"comment"] && owner.isViewLoaded && owner.view.window) {
            HGAApplyActionSheet(owner.view,@"comment");
            HGAApplyTypography(owner.view);
            return;
        }
    }
}

static void HGAApplyCommentRow(HGAActionSheetState *state,UIView *row) {
    // Hosts paint the supplementary expand/collapse footer itself and reply
    // cells reuse a painted content view. Preserve their controls and separators.
    HGAClearSheetBackground(state,row);
    if([row isKindOfClass:UICollectionViewCell.class]) {
        UICollectionViewCell *cell=(id)row;
        HGAClearSheetBackground(state,cell.contentView);
        HGAClearSheetBackground(state,cell.backgroundView);
        for(UIView *sub in cell.contentView.subviews) {
            if(sub.class==UIView.class && !sub.hidden &&
               CGRectGetWidth(sub.bounds)>=CGRectGetWidth(cell.bounds)*0.85 &&
               CGRectGetHeight(sub.bounds)>=CGRectGetHeight(cell.bounds)*0.75) {
                HGAClearSheetCover(state,sub);
            }
        }
    }
}

static void HGAUpdateCommentRow(UIView *row) {
    if(!row.window || !HGAPanelWantsGlass(@"comment"))return;
    HGAEnsureCommentSheetAttached(row);
    for(UIView *ancestor=row.superview;ancestor;ancestor=ancestor.superview) {
        HGAActionSheetState *state=objc_getAssociatedObject(ancestor,&HGAActionSheetKey);
        if(!state || ![row isDescendantOfView:state.surface])continue;
        HGAApplyCommentRow(state,row);
        if(HGASheetUsesConvertedInk(state)) {
            for(UIView *child in HGADescendants(row,64))
                if(HGAIsCommentTextView(child) && HGAVisible(child))HGAApplySheetLabel(state,(UILabel *)child);
        }
        if(state.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark)
            HGAApplyAdaptiveControlInk(row,UIUserInterfaceStyleDark,YES);
        return;
    }
}
static void HGAApplyPageChromeIcons(UIView *owner,NSArray<UIView *> *candidates);
static void HGAApplyPageChromeIconsForStyle(UIView *owner,NSArray<UIView *> *candidates,UIUserInterfaceStyle style);

@interface HGACommentComposerState : NSObject
@property(nonatomic,strong) HGAAppearanceMaterial *primaryGlass;
@property(nonatomic,strong) HGAAppearanceMaterial *secondaryGlass;
@property(nonatomic,weak) UIView *activeInputCard;
@property(nonatomic,weak) UIView *scrimView;
@property(nonatomic,strong) NSMapTable<UIView *,UIColor *> *backgrounds;
@property(nonatomic,strong) NSMapTable<UIVisualEffectView *,UIVisualEffect *> *effects;
@property(nonatomic,strong) NSMapTable<UIView *,NSNumber *> *hiddenViews;
@property(nonatomic,strong) NSMapTable<UIView *,NSNumber *> *clips;
@property(nonatomic,strong) NSMapTable<CALayer *,NSNumber *> *layerMasksToBounds;
@property(nonatomic,strong) NSMapTable<UIView *,CALayer *> *layerMasks;
@property(nonatomic,strong) NSMapTable<CAShapeLayer *,UIColor *> *shapeFills;
@property(nonatomic,strong) NSMapTable<CALayer *,UIColor *> *layerPaints;
@property(nonatomic,strong) NSMapTable<CALayer *,NSNumber *> *borderWidths;
@property(nonatomic,strong) NSMapTable<UITextView *,UIColor *> *textViewColors;
@property(nonatomic,strong) NSMapTable<UITextView *,UIColor *> *placeholderColors;
@property(nonatomic,strong) NSHashTable<UIView *> *shiftedViews;
@property(nonatomic,weak) UIView *maskedStrip;
@property(nonatomic,strong) CAShapeLayer *stripMask;
@property(nonatomic) BOOL pendingPostLayout;
@end
@implementation HGACommentComposerState
- (instancetype)init {
    if((self=[super init])) {
        _backgrounds=[NSMapTable weakToStrongObjectsMapTable];
        _effects=[NSMapTable weakToStrongObjectsMapTable];
        _hiddenViews=[NSMapTable weakToStrongObjectsMapTable];
        _clips=[NSMapTable weakToStrongObjectsMapTable];
        _layerMasksToBounds=[NSMapTable weakToStrongObjectsMapTable];
        _layerMasks=[NSMapTable weakToStrongObjectsMapTable];
        _shapeFills=[NSMapTable weakToStrongObjectsMapTable];
        _layerPaints=[NSMapTable weakToStrongObjectsMapTable];
        _borderWidths=[NSMapTable weakToStrongObjectsMapTable];
        _textViewColors=[NSMapTable weakToStrongObjectsMapTable];
        _placeholderColors=[NSMapTable weakToStrongObjectsMapTable];
        _shiftedViews=[NSHashTable weakObjectsHashTable];
    }
    return self;
}
@end
static char HGACommentComposerKey;
static NSHashTable<UIView *> *HGALiveCommentEditors;
static BOOL HGAUpdatingCommentEditors;
static CGRect HGALastKeyboardScreenFrame;
static BOOL HGAKeyboardVisible;
static void HGAUpdateCommentDetachedEditor(UIView *editor);

static UIView *(*HGACommentEditorNativeHit)(id,SEL,CGPoint,UIEvent *);
static UIView *HGACommentEditorHit(UIView *self,SEL _cmd,CGPoint point,UIEvent *event) {
    UIView *nativeHit=HGACommentEditorNativeHit ? HGACommentEditorNativeHit(self,_cmd,point,event) : nil;
    if(NSThread.isMainThread && self.userInteractionEnabled && !self.hidden && self.alpha>0.01) {
        HGACommentComposerState *state=objc_getAssociatedObject(self,&HGACommentComposerKey);
        UIView *card=state.activeInputCard;
        if(card && card!=self && card.window==self.window && [card isDescendantOfView:self] &&
           !card.hidden && card.alpha>0.01 && card.userInteractionEnabled &&
           (!nativeHit || nativeHit==self || nativeHit==state.scrimView)) {
            CGPoint ptInCard=[self convertPoint:point toView:card];
            BOOL inCard=CGRectContainsPoint(card.bounds,ptInCard);
            BOOL inGlass=state.primaryGlass && state.primaryGlass.superview==card &&
                CGRectContainsPoint(state.primaryGlass.frame,ptInCard);
            if(inCard || inGlass) {
                UIView *hit=[card hitTest:ptInCard withEvent:event];
                return hit ?: card;
            }
        }
    }
    return nativeHit;
}

static void HGARefreshLiveCommentEditors(void) {
    if(!NSThread.isMainThread || HGAUpdatingCommentEditors || !HGALiveCommentEditors.count)return;
    HGAUpdatingCommentEditors=YES;
    @try {
        [UIView performWithoutAnimation:^{
            [CATransaction begin];
            [CATransaction setDisableActions:YES];
            for(UIView *editor in HGALiveCommentEditors.allObjects) {
                if(!editor.window || editor.hidden || CGRectIsEmpty(editor.bounds))continue;
                HGAUpdateCommentDetachedEditor(editor);
            }
            [CATransaction commit];
        }];
    } @finally {
        HGAUpdatingCommentEditors=NO;
    }
}

static void HGAEnsureCommentEditorSubviewHook(UIView *view) {
    if(!view || HGAOwnView(view))return;
    Class cls=view.class;
    if(!cls || cls==UIView.class || cls==UITextView.class || cls==UIScrollView.class)return;
    NSString *name=NSStringFromClass(cls);
    if(!name.length || [name hasPrefix:@"NSKVONotifying_"] || [name hasPrefix:@"_UI"])return;
    static NSMutableSet<NSString *> *hooked;
    static dispatch_once_t once;
    dispatch_once(&once,^{ hooked=[NSMutableSet set]; });
    if([hooked containsObject:name])return;
    [hooked addObject:name];
    void (^refreshIfLive)(UIView *)=^(UIView *subview) {
        if(!NSThread.isMainThread || HGAUpdatingCommentEditors || HGAApplying || !HGALiveCommentEditors.count)return;
        for(UIView *liveEditor in HGALiveCommentEditors.allObjects) {
            if(liveEditor.window && !liveEditor.hidden && [subview isDescendantOfView:liveEditor]) {
                HGARefreshLiveCommentEditors();
                return;
            }
        }
    };
    Method layoutM=class_getInstanceMethod(cls,@selector(layoutSubviews));
    const char *layoutEnc=layoutM ? method_getTypeEncoding(layoutM) : NULL;
    if(layoutEnc && !strcmp(layoutEnc,"v16@0:8")) {
        __block IMP origLayout=method_getImplementation(layoutM);
        IMP layoutRepl=imp_implementationWithBlock(^(UIView *selfView) {
            ((void (*)(id,SEL))origLayout)(selfView,@selector(layoutSubviews));
            refreshIfLive(selfView);
        });
        IMP installed=HGInstallVerifiedHook(cls,@selector(layoutSubviews),"v16@0:8",layoutRepl,@"appearance");
        if(installed)origLayout=installed;
        else imp_removeBlock(layoutRepl);
    }
    if([cls isSubclassOfClass:UITextView.class]) {
        Method contentM=class_getInstanceMethod(cls,@selector(setContentSize:));
        const char *contentEnc=contentM ? method_getTypeEncoding(contentM) : NULL;
        if(contentEnc && !strcmp(contentEnc,"v32@0:8{CGSize=dd}16")) {
            __block IMP origContent=method_getImplementation(contentM);
            IMP contentRepl=imp_implementationWithBlock(^(UIView *selfView,CGSize size) {
                ((void (*)(id,SEL,CGSize))origContent)(selfView,@selector(setContentSize:),size);
                refreshIfLive(selfView);
            });
            IMP installed=HGInstallVerifiedHook(cls,@selector(setContentSize:),"v32@0:8{CGSize=dd}16",contentRepl,@"appearance");
            if(installed)origContent=installed;
            else imp_removeBlock(contentRepl);
        }
    }
}

static void HGAEnsureCommentEditorKeyboardObserver(UIView *editor) {
    static dispatch_once_t once;
    static BOOL refreshPending;
    dispatch_once(&once,^{
        HGALiveCommentEditors=[NSHashTable weakObjectsHashTable];
        NSNotificationCenter *nc=NSNotificationCenter.defaultCenter;
        void (^scheduleRefresh)(void)=^{
            if(!HGALiveCommentEditors.count)return;
            HGARefreshLiveCommentEditors();
            if(refreshPending)return;
            refreshPending=YES;
            CFRunLoopPerformBlock(CFRunLoopGetMain(),kCFRunLoopCommonModes,^{
                refreshPending=NO;
                HGARefreshLiveCommentEditors();
            });
            CFRunLoopWakeUp(CFRunLoopGetMain());
        };
        void (^schedulePostAnimationRefresh)(void)=^{
            if(!HGALiveCommentEditors.count)return;
            dispatch_async(dispatch_get_main_queue(),^{ HGARefreshLiveCommentEditors(); });
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(150*NSEC_PER_MSEC)),dispatch_get_main_queue(),^{
                HGARefreshLiveCommentEditors();
            });
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(320*NSEC_PER_MSEC)),dispatch_get_main_queue(),^{
                HGARefreshLiveCommentEditors();
            });
        };
        // Typing or switching input modes re-lays out the host composer (text height,
        // btd_addCorner: mask on the sliding container, card frame) without a keyboard
        // notification. Re-run now, next run-loop pass, and after standard UIKit
        // animation durations so the card keeps its lift and unclipped corners.
        void (^onTextChange)(NSNotification *)=^(NSNotification *note) {
            if(!NSThread.isMainThread || !HGALiveCommentEditors.count)return;
            UIView *textView=[note.object isKindOfClass:UIView.class] ? note.object : nil;
            BOOL inEditor=NO;
            for(UIView *liveEditor in HGALiveCommentEditors.allObjects)
                if(textView && [textView isDescendantOfView:liveEditor]){inEditor=YES;break;}
            if(!inEditor)return;
            scheduleRefresh();
            schedulePostAnimationRefresh();
        };
        [nc addObserverForName:UITextViewTextDidBeginEditingNotification object:nil queue:nil usingBlock:onTextChange];
        [nc addObserverForName:UITextViewTextDidChangeNotification object:nil queue:nil usingBlock:onTextChange];
        [nc addObserverForName:UITextInputCurrentInputModeDidChangeNotification object:nil queue:nil usingBlock:^(__unused NSNotification *note) {
            if(!NSThread.isMainThread || !HGALiveCommentEditors.count)return;
            scheduleRefresh();
            schedulePostAnimationRefresh();
        }];
        void (^onKeyboardFrame)(NSNotification *)=^(NSNotification *note) {
            void (^apply)(void)=^{
                NSValue *endVal=note.userInfo[UIKeyboardFrameEndUserInfoKey];
                if([endVal isKindOfClass:NSValue.class]) {
                    CGRect kbEnd=endVal.CGRectValue;
                    if(!CGRectIsEmpty(kbEnd) && isfinite(kbEnd.origin.y) &&
                       isfinite(kbEnd.size.height) && kbEnd.size.height>=80.0) {
                        HGALastKeyboardScreenFrame=kbEnd;
                        HGAKeyboardVisible=YES;
                    } else {
                        HGALastKeyboardScreenFrame=CGRectZero;
                        HGAKeyboardVisible=NO;
                    }
                }
                scheduleRefresh();
                schedulePostAnimationRefresh();
            };
            if(NSThread.isMainThread)apply();
            else dispatch_async(dispatch_get_main_queue(),apply);
        };
        void (^onKeyboardHide)(NSNotification *)=^(__unused NSNotification *note) {
            void (^apply)(void)=^{
                HGALastKeyboardScreenFrame=CGRectZero;
                HGAKeyboardVisible=NO;
                scheduleRefresh();
            };
            if(NSThread.isMainThread)apply();
            else dispatch_async(dispatch_get_main_queue(),apply);
        };
        [nc addObserverForName:UIKeyboardWillShowNotification object:nil queue:nil usingBlock:onKeyboardFrame];
        [nc addObserverForName:UIKeyboardDidShowNotification object:nil queue:nil usingBlock:onKeyboardFrame];
        [nc addObserverForName:UIKeyboardWillChangeFrameNotification object:nil queue:nil usingBlock:onKeyboardFrame];
        [nc addObserverForName:UIKeyboardDidChangeFrameNotification object:nil queue:nil usingBlock:onKeyboardFrame];
        [nc addObserverForName:UIKeyboardWillHideNotification object:nil queue:nil usingBlock:onKeyboardHide];
        [nc addObserverForName:UIKeyboardDidHideNotification object:nil queue:nil usingBlock:onKeyboardHide];
    });
    if(editor)[HGALiveCommentEditors addObject:editor];
}

static CGFloat HGACurrentKeyboardTopInWindow(UIWindow *win) {
    if(!win)return NAN;
    CGFloat winH=CGRectGetHeight(win.bounds),winW=CGRectGetWidth(win.bounds);
    if(winH<240.0 || winW<200.0)return NAN;
    CGFloat bestTop=NAN;
    if(HGAKeyboardVisible && !CGRectIsEmpty(HGALastKeyboardScreenFrame)) {
        CGRect kbWin=[win convertRect:HGALastKeyboardScreenFrame fromWindow:nil];
        if(CGRectGetHeight(kbWin)>=80.0 && CGRectGetHeight(kbWin)<=winH*0.75 &&
           CGRectGetMinY(kbWin)>80.0 && CGRectGetMinY(kbWin)<winH-60.0 &&
           CGRectGetMaxY(kbWin)>=winH-48.0) {
            bestTop=CGRectGetMinY(kbWin);
        }
    }
    // A number/pinyin switch can update the docked keyboard guide without
    // changing the notification's end frame. Use the edge in this window.
    if(HGAUsesPhoneLayout(win)) {
        CGRect guide=win.keyboardLayoutGuide.layoutFrame;
        if(guide.size.width>=winW*0.70 && guide.size.height>=80 && guide.size.height<=winH*0.75 &&
           CGRectGetMaxY(guide)>=winH-48 && (!isfinite(bestTop) || CGRectGetMinY(guide)<bestTop))
            bestTop=CGRectGetMinY(guide);
    }
    // Inspect live system keyboard windows (UITextEffectsWindow / UIRemoteKeyboardWindow)
    // because on iOS 26/27 UIKeyboardItemContainerView can sit higher (e.g. Writing Tools /
    // Siri bar) than the host editor's cached keyboard inset.
    NSArray<UIWindow *> *sceneWindows=nil;
    if(@available(iOS 13.0,*))sceneWindows=win.windowScene.windows;
    for(UIWindow *kw in sceneWindows) {
        if(!kw || kw==win || kw.hidden || kw.alpha<0.01)continue;
        NSString *wname=NSStringFromClass(kw.class);
        if(![wname containsString:@"TextEffects"] && ![wname containsString:@"RemoteKeyboard"])continue;
        for(UIView *node in HGADescendants(kw,96)) {
            if(node.hidden || node.alpha<0.01)continue;
            NSString *nname=NSStringFromClass(node.class);
            if(![nname containsString:@"KeyboardItemContainer"] &&
               ![nname containsString:@"InputSetHost"] &&
               ![nname containsString:@"RemoteKeyboardPlaceholder"] &&
               ![nname containsString:@"KeyboardBackdrop"] &&
               ![nname containsString:@"KeyboardContainer"] &&
               ![nname containsString:@"UIKeyboardImpl"])continue;
            CGRect rInKw=[node convertRect:node.bounds toView:kw];
            CGRect rInWin=[win convertRect:rInKw fromWindow:kw];
            if(CGRectGetWidth(rInWin)>=winW*0.70 &&
               CGRectGetHeight(rInWin)>=80.0 && CGRectGetHeight(rInWin)<=winH*0.75 &&
               CGRectGetMinY(rInWin)>80.0 && CGRectGetMinY(rInWin)<winH-60.0 &&
               CGRectGetMaxY(rInWin)>=winH-48.0) {
                CGFloat top=CGRectGetMinY(rInWin);
                if(!isfinite(bestTop) || top<bestTop)bestTop=top;
            }
        }
    }
    return bestTop;
}

static void HGAComposerClearBackground(HGACommentComposerState *state,UIView *view,UIColor *replacement) {
    if(!view)return;
    UIColor *target=replacement ?: UIColor.clearColor;
    UIColor *current=view.backgroundColor;
    if(current && ![current isEqual:target]) {
        if(![state.backgrounds objectForKey:view])[state.backgrounds setObject:current forKey:view];
        view.backgroundColor=target;
    } else if(!current && ![target isEqual:UIColor.clearColor]) {
        if(![state.backgrounds objectForKey:view])[state.backgrounds setObject:UIColor.clearColor forKey:view];
        view.backgroundColor=target;
    }
}

static void HGAComposerClearLayerPaint(HGACommentComposerState *state,CALayer *layer) {
    if(!layer)return;
    if(layer.backgroundColor && CGColorGetAlpha(layer.backgroundColor)>0.001) {
        if(![state.layerPaints objectForKey:layer])
            [state.layerPaints setObject:[UIColor colorWithCGColor:layer.backgroundColor] forKey:layer];
        layer.backgroundColor=nil;
    }
    if(layer.borderWidth>0.001) {
        if(![state.borderWidths objectForKey:layer])
            [state.borderWidths setObject:@(layer.borderWidth) forKey:layer];
        layer.borderWidth=0;
    }
    for(CALayer *sub in layer.sublayers) {
        if(sub.delegate || sub==state.stripMask)continue;
        if([sub isKindOfClass:CAShapeLayer.class]) {
            CAShapeLayer *shape=(CAShapeLayer *)sub;
            if(shape.fillColor && CGColorGetAlpha(shape.fillColor)>0.001 &&
               CGRectGetWidth(shape.bounds)>=CGRectGetWidth(layer.bounds)*0.80) {
                if(![state.shapeFills objectForKey:shape])
                    [state.shapeFills setObject:[UIColor colorWithCGColor:shape.fillColor] forKey:shape];
                shape.fillColor=nil;
            }
        }
    }
}

static void HGAComposerSetUnclipped(HGACommentComposerState *state,UIView *view) {
    if(!view)return;
    if(![state.clips objectForKey:view])[state.clips setObject:@(view.clipsToBounds) forKey:view];
    if(view.clipsToBounds)view.clipsToBounds=NO;
    CALayer *layer=view.layer;
    if(layer) {
        if(![state.layerMasksToBounds objectForKey:layer])
            [state.layerMasksToBounds setObject:@(layer.masksToBounds) forKey:layer];
        if(layer.masksToBounds)layer.masksToBounds=NO;
        CALayer *mask=layer.mask;
        if(mask && mask!=state.stripMask) {
            if(![state.layerMasks objectForKey:view])[state.layerMasks setObject:mask forKey:view];
            layer.mask=nil;
        }
    }
}

static void HGAComposerStyleTextView(HGACommentComposerState *state,UITextView *tv,BOOL dark) {
    if(!tv)return;
    HGAComposerClearBackground(state,tv,UIColor.clearColor);
    HGAComposerClearLayerPaint(state,tv.layer);
    for(UIView *tvSub in tv.subviews) {
        NSString *subName=NSStringFromClass(tvSub.class);
        if([subName containsString:@"Selection"] || [subName containsString:@"Caret"] ||
           CGRectGetWidth(tvSub.bounds)<=8.0)continue;
        if([tvSub isKindOfClass:UILabel.class] || CGRectGetWidth(tvSub.bounds)>=CGRectGetWidth(tv.bounds)*0.70) {
            HGAComposerClearBackground(state,tvSub,UIColor.clearColor);
            HGAComposerClearLayerPaint(state,tvSub.layer);
        }
    }
    if(dark) {
        UIColor *currentColor=tv.textColor;
        if(!currentColor || ![currentColor isEqual:UIColor.whiteColor]) {
            if(![state.textViewColors objectForKey:tv])
                [state.textViewColors setObject:(currentColor ?: UIColor.labelColor) forKey:tv];
            tv.textColor=UIColor.whiteColor;
        }
    } else if([tv.textColor isEqual:UIColor.whiteColor] && [state.textViewColors objectForKey:tv]) {
        tv.textColor=[state.textViewColors objectForKey:tv];
    }
    SEL phGet=sel_registerName("placeholderColor");
    SEL phSet=sel_registerName("setPlaceholderColor:");
    Method mGet=class_getInstanceMethod(object_getClass(tv),phGet);
    Method mSet=class_getInstanceMethod(object_getClass(tv),phSet);
    if(mGet && mSet &&
       !strcmp(method_getTypeEncoding(mGet),"@16@0:8") &&
       !strcmp(method_getTypeEncoding(mSet),"v24@0:8@16")) {
        UIColor *phLight=[UIColor colorWithWhite:1.0 alpha:0.60];
        id curPh=((id (*)(id,SEL))objc_msgSend)(tv,phGet);
        if(dark) {
            if([curPh isKindOfClass:UIColor.class] && ![curPh isEqual:phLight]) {
                if(![state.placeholderColors objectForKey:tv])[state.placeholderColors setObject:curPh forKey:tv];
                ((void (*)(id,SEL,id))objc_msgSend)(tv,phSet,phLight);
            }
        } else if([curPh isEqual:phLight] && [state.placeholderColors objectForKey:tv]) {
            ((void (*)(id,SEL,id))objc_msgSend)(tv,phSet,[state.placeholderColors objectForKey:tv]);
        }
    }
}

static void HGARestoreCommentComposer(UIView *owner) {
    if(owner && HGALiveCommentEditors)[HGALiveCommentEditors removeObject:owner];
    HGACommentComposerState *state=objc_getAssociatedObject(owner,&HGACommentComposerKey);
    if(!state)return;
    [state.primaryGlass removeFromSuperview];
    [state.secondaryGlass removeFromSuperview];
    if(state.maskedStrip && state.maskedStrip.layer.mask==state.stripMask)
        state.maskedStrip.layer.mask=nil;
    for(UIView *shifted in state.shiftedViews.allObjects)HGARestoreGeometry(shifted);
    for(UIView *view in state.layerMasks.keyEnumerator.allObjects) {
        if(!view.layer.mask)view.layer.mask=[state.layerMasks objectForKey:view];
    }
    for(CALayer *layer in state.layerMasksToBounds.keyEnumerator.allObjects)
        layer.masksToBounds=[[state.layerMasksToBounds objectForKey:layer] boolValue];
    for(UIView *view in state.clips.keyEnumerator.allObjects)
        view.clipsToBounds=[[state.clips objectForKey:view] boolValue];
    for(UIView *view in state.hiddenViews.keyEnumerator.allObjects)
        if(view.hidden)view.hidden=[[state.hiddenViews objectForKey:view] boolValue];
    for(UIVisualEffectView *ev in state.effects.keyEnumerator.allObjects)
        if(!ev.effect)ev.effect=[state.effects objectForKey:ev];
    for(UIView *view in state.backgrounds.keyEnumerator.allObjects) {
        UIColor *saved=[state.backgrounds objectForKey:view];
        if(!view.backgroundColor || [view.backgroundColor isEqual:UIColor.clearColor])
            view.backgroundColor=saved;
    }
    for(CAShapeLayer *shape in state.shapeFills.keyEnumerator.allObjects)
        if(!shape.fillColor || CGColorGetAlpha(shape.fillColor)==0)
            shape.fillColor=[state.shapeFills objectForKey:shape].CGColor;
    for(CALayer *layer in state.layerPaints.keyEnumerator.allObjects)
        if(!layer.backgroundColor || CGColorGetAlpha(layer.backgroundColor)==0)
            layer.backgroundColor=[state.layerPaints objectForKey:layer].CGColor;
    for(CALayer *layer in state.borderWidths.keyEnumerator.allObjects)
        if(layer.borderWidth==0)layer.borderWidth=[[state.borderWidths objectForKey:layer] doubleValue];
    for(UITextView *tv in state.textViewColors.keyEnumerator.allObjects)
        if([tv.textColor isEqual:UIColor.whiteColor])tv.textColor=[state.textViewColors objectForKey:tv];
    SEL phSet=sel_registerName("setPlaceholderColor:");
    for(UITextView *tv in state.placeholderColors.keyEnumerator.allObjects) {
        Method mSet=class_getInstanceMethod(object_getClass(tv),phSet);
        if(mSet && !strcmp(method_getTypeEncoding(mSet),"v24@0:8@16"))
            ((void (*)(id,SEL,id))objc_msgSend)(tv,phSet,[state.placeholderColors objectForKey:tv]);
    }
    if(state.activeInputCard && state.activeInputCard!=owner)
        HGAApplyAdaptiveControlInk(state.activeInputCard,UIUserInterfaceStyleLight,NO);
    HGAApplyAdaptiveControlInk(owner,UIUserInterfaceStyleLight,NO);
    HGAApplyPageChromeIcons(owner,nil);
    objc_setAssociatedObject(owner,&HGACommentComposerKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

static UIUserInterfaceStyle HGACommentComposerAppearance(UIView *view) {
    for(UIView *ancestor=view.superview;ancestor;ancestor=ancestor.superview) {
        HGAActionSheetState *sheet=objc_getAssociatedObject(ancestor,&HGAActionSheetKey);
        if(sheet && [view isDescendantOfView:sheet.surface]) {
            if(sheet.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
               sheet.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark)
                return UIUserInterfaceStyleDark;
            break;
        }
    }
    // 7.4.7 mounts FQCShortVideoNewEditorView on SSTabBarController.view as a sibling
    // of FQVTransitionView rather than inside FQCShortVideoCommentListViewController.view.
    // Inherit Dark appearance from any visible comment/action sheet in the same container
    // or window, or from an active dark short-video player canvas behind the editor.
    UIWindow *win=view.window;
    if(win) {
        Class feedCls=objc_lookUpClass("FQVCollectionView");
        Class cellCanvasCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
        BOOL hasActiveVideoSurface=NO;
        NSArray<UIView *> *roots=(view.superview && view.superview!=win) ? @[view.superview,win] : @[win];
        for(UIView *searchRoot in roots) {
            for(UIView *node in HGADescendants(searchRoot,160)) {
                if(node==view || node.hidden || node.alpha<0.01)continue;
                HGAActionSheetState *sheet=objc_getAssociatedObject(node,&HGAActionSheetKey);
                if(sheet && sheet.surface && sheet.surface.window==win &&
                   !sheet.surface.hidden && sheet.surface.alpha>0.01) {
                    if(sheet.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
                       sheet.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark)
                        return UIUserInterfaceStyleDark;
                    return UIUserInterfaceStyleLight;
                }
                if(!hasActiveVideoSurface && !CGRectIsEmpty(node.bounds) &&
                   ((feedCls && [node isKindOfClass:feedCls]) ||
                    (cellCanvasCls && [node isKindOfClass:cellCanvasCls]))) {
                    hasActiveVideoSurface=YES;
                }
            }
        }
        Class editorCls=objc_lookUpClass("FQCShortVideoNewEditorView");
        if(hasActiveVideoSurface && editorCls && [view isKindOfClass:editorCls])
            return UIUserInterfaceStyleDark;
    }
    BOOL hostDark=NO;
    if(HGAHostExplicitDarkMode(view,&hostDark))return hostDark ? UIUserInterfaceStyleDark : UIUserInterfaceStyleLight;
    return view.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark ?
        UIUserInterfaceStyleDark : UIUserInterfaceStyleLight;
}

static HGAAppearanceMaterial *HGAConfigureComposerMaterial(HGAAppearanceMaterial *glass,NSString *identifier,
        CGRect frame,CGFloat radius,UIUserInterfaceStyle appearance,BOOL interactive,UIView *touchHost) {
    if(!glass) {
        glass=[[HGAAppearanceMaterial alloc] initWithEffect:nil];
        glass.accessibilityIdentifier=identifier;
        glass.accessibilityElementsHidden=YES;
        glass.userInteractionEnabled=NO;
        glass.layer.cornerCurve=kCACornerCurveContinuous;
    }
    BOOL useBlur=[HGAppearanceString(@"panels.commentInputMaterial") isEqual:@"blur"];
    NSString *style=useBlur ? (HGNativeGlassConfigured() ? @"frosted" : @"blur") : HGALiquidButtonMaterial();
    BOOL liquid=([style isEqual:@"regular"] || [style isEqual:@"clear"] || [style isEqual:@"frosted"]) &&
        HGNativeGlassConfigured() && !UIAccessibilityIsReduceTransparencyEnabled();
    glass.flexTouchHost=interactive ? touchHost : nil;
    glass.style=style;
    glass.overlayOpacity=0;
    glass.untintedGlass=liquid;
    glass.interactiveGlass=liquid && interactive;
    glass.lightContourRim=YES;
    if(!liquid)glass.clipsToBounds=YES;
    if(glass.overrideUserInterfaceStyle!=appearance) {
        glass.overrideUserInterfaceStyle=appearance;
        if(@available(iOS 17.0,*))[glass updateTraitsIfNeeded];
    }
    BOOL dark=(appearance==UIUserInterfaceStyleDark);
    glass.overlayColor=(UIAccessibilityIsReduceTransparencyEnabled() || [style isEqual:@"solid"]) ?
        UIColor.secondarySystemBackgroundColor :
        (liquid ? UIColor.clearColor : [UIColor colorWithWhite:(dark ? 0.12 : 0.98) alpha:(dark ? 0.24 : 0.26)]);
    if(!CGRectEqualToRect(glass.frame,frame))glass.frame=frame;
    CGFloat corner=MIN(radius,MIN(frame.size.width,frame.size.height)*0.5);
    glass.materialCornerRadius=corner;
    if(fabs(glass.layer.cornerRadius-corner)>0.001)glass.layer.cornerRadius=corner;
    if(!UIAccessibilityIsReduceTransparencyEnabled()) {
        glass.layer.shadowColor=UIColor.blackColor.CGColor;
        glass.layer.shadowOpacity=liquid ? 0.0f : (dark ? 0.28f : 0.11f);
        glass.layer.shadowRadius=9.0;
        glass.layer.shadowOffset=CGSizeMake(0,3.5);
    }
    glass.materialSignature=nil;
    [glass requestMaterialRefresh];
    if(glass.window && !CGRectIsEmpty(glass.bounds))[glass layoutIfNeeded];
    return glass;
}

static void HGAUpdateCommentBottomBar(UIView *toolbar) {
    BOOL enabled=toolbar.window && !CGRectIsEmpty(toolbar.bounds) &&
        HGAppearanceEnabled() && HGAppearanceFlag(@"panels.comment") &&
        HGAppearanceFlag(@"panels.commentFloatingBar");
    UIView *innerBox=nil;
    CGFloat barW=CGRectGetWidth(toolbar.bounds),barH=CGRectGetHeight(toolbar.bounds);
    if(enabled && barW>=180 && barH>=44) {
        // 7.4.7+ can wrap the tappable input pill in a UIControl, widen it across
        // the toolbar (up to barW - 8), or nest it inside a full-width container /
        // UIVisualEffectView.contentView. Exclude bare UITextField direct fixtures.
        for(UIView *cand in HGADescendants(toolbar,24)) {
            if(cand==toolbar || HGAOwnView(cand) || cand.hidden || cand.alpha<0.01 ||
               [cand isKindOfClass:UIVisualEffectView.class] ||
               [cand isKindOfClass:UITextField.class] ||
               [cand isKindOfClass:UITextView.class] ||
               [cand isKindOfClass:UILabel.class] ||
               [cand isKindOfClass:UIImageView.class] ||
               (cand.subviews.count==0 && ![cand isKindOfClass:UIControl.class]))continue;
            CGRect r=[cand convertRect:cand.bounds toView:toolbar];
            if(CGRectGetHeight(r)>=26 && CGRectGetHeight(r)<=50 &&
               CGRectGetWidth(r)>=barW*0.42 && CGRectGetWidth(r)<=barW-6) {
                innerBox=cand;
                break;
            }
        }
    }
    if(!enabled || !innerBox) {
        HGARestoreCommentComposer(toolbar);
        return;
    }
    HGACommentComposerState *state=objc_getAssociatedObject(toolbar,&HGACommentComposerKey);
    if(!state) {
        state=[HGACommentComposerState new];
        objc_setAssociatedObject(toolbar,&HGACommentComposerKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    HGAComposerClearBackground(state,toolbar,UIColor.clearColor);
    HGAComposerClearLayerPaint(state,toolbar.layer);
    for(UIView *wrap=innerBox.superview;wrap && wrap!=toolbar;wrap=wrap.superview) {
        if([wrap isKindOfClass:UIVisualEffectView.class]) {
            UIVisualEffectView *ev=(UIVisualEffectView *)wrap;
            if(ev.effect) {
                if(![state.effects objectForKey:ev])[state.effects setObject:ev.effect forKey:ev];
                ev.effect=nil;
            }
            HGAComposerClearBackground(state,ev,UIColor.clearColor);
            HGAComposerClearBackground(state,ev.contentView,UIColor.clearColor);
        } else {
            HGAComposerClearBackground(state,wrap,UIColor.clearColor);
            HGAComposerClearLayerPaint(state,wrap.layer);
        }
    }
    HGAComposerClearBackground(state,innerBox,UIColor.clearColor);
    HGAComposerClearLayerPaint(state,innerBox.layer);
    for(UIView *sub in innerBox.subviews) {
        if(sub.class==UIView.class && !sub.hidden &&
           CGRectGetWidth(sub.bounds)>=CGRectGetWidth(innerBox.bounds)*0.85 &&
           CGRectGetHeight(sub.bounds)>=CGRectGetHeight(innerBox.bounds)*0.75) {
            HGAComposerClearBackground(state,sub,UIColor.clearColor);
            HGAComposerClearLayerPaint(state,sub.layer);
        }
    }

    NSMutableArray<UIView *> *icons=[NSMutableArray array];
    NSMutableSet<UIView *> *currentShifted=[NSMutableSet set];
    NSUInteger insertIdx=0;
    for(NSUInteger idx=0;idx<toolbar.subviews.count;idx++) {
        UIView *sub=toolbar.subviews[idx];
        if(sub==state.primaryGlass || HGAOwnView(sub))continue;
        CGRect r=sub.frame;
        if([sub isKindOfClass:UIVisualEffectView.class] && CGRectGetWidth(r)>=barW*0.85) {
            UIVisualEffectView *ev=(UIVisualEffectView *)sub;
            if(ev.effect) {
                if(![state.effects objectForKey:ev])[state.effects setObject:ev.effect forKey:ev];
                ev.effect=nil;
            }
            HGAComposerClearBackground(state,ev,UIColor.clearColor);
            HGAComposerClearBackground(state,ev.contentView,UIColor.clearColor);
            if(![innerBox isDescendantOfView:sub])insertIdx=idx+1;
        } else if(sub.class==UIView.class && CGRectGetWidth(r)>=barW*0.85) {
            if(sub.subviews.count==0 && CGRectGetHeight(r)<=1.5) {
                if(![state.hiddenViews objectForKey:sub])[state.hiddenViews setObject:@(sub.hidden) forKey:sub];
                if(!sub.hidden)sub.hidden=YES;
            } else if(![innerBox isDescendantOfView:sub] && sub!=innerBox) {
                HGAComposerClearBackground(state,sub,UIColor.clearColor);
                HGAComposerClearLayerPaint(state,sub.layer);
                insertIdx=idx+1;
            }
        } else if([sub isKindOfClass:UIButton.class] && !sub.hidden && sub.alpha>0.01 &&
                  CGRectGetWidth(r)>0 && CGRectGetWidth(r)<=40) {
            UIButton *btn=(UIButton *)sub;
            HGAViewState *vs=HGAState(btn,NO);
            CGRect baseRect=(vs.geometry && CGAffineTransformEqualToTransform(btn.transform,vs.appliedTransform)) ?
                CGRectOffset(r,-(vs.appliedTransform.tx-vs.sourceTransform.tx),0) : r;
            if(CGRectGetMaxX(baseRect)>barW-22) {
                HGASetGeometry(btn,-6,0,1);
                [state.shiftedViews addObject:btn];
                [currentShifted addObject:btn];
            }
            if(btn.imageView)[icons addObject:btn.imageView];
        }
    }
    for(UIView *desc in HGADescendants(innerBox,16)) {
        if([desc isKindOfClass:UIImageView.class] && CGRectGetWidth(desc.bounds)<=32)[icons addObject:desc];
    }
    for(UIView *oldBtn in state.shiftedViews.allObjects) {
        if(![currentShifted containsObject:oldBtn]) {
            HGARestoreGeometry(oldBtn);
            [state.shiftedViews removeObject:oldBtn];
        }
    }

    UIUserInterfaceStyle appearance=HGACommentComposerAppearance(toolbar);
    CGRect innerInBar=[innerBox convertRect:innerBox.bounds toView:toolbar];
    CGFloat capsuleH=44.0;
    CGFloat capsuleY=MAX(4.0,CGRectGetMidY(innerInBar)-capsuleH*0.5);
    CGRect capsuleFrame=CGRectMake(12.0,capsuleY,barW-24.0,capsuleH);
    state.primaryGlass=HGAConfigureComposerMaterial(state.primaryGlass,@"honggo.appearance.comment.bar",
        capsuleFrame,capsuleH*0.5,appearance,YES,innerBox);
    if(state.primaryGlass.superview!=toolbar)
        [toolbar insertSubview:state.primaryGlass atIndex:MIN(insertIdx,toolbar.subviews.count)];
    HGAApplyAdaptiveControlInk(toolbar,appearance,appearance==UIUserInterfaceStyleDark);
    HGAApplyPageChromeIconsForStyle(toolbar,appearance==UIUserInterfaceStyleDark ? icons : nil,appearance);
}

static void HGAUpdateCommentDetachedEditor(UIView *editor) {
    BOOL enabled=editor.window && !CGRectIsEmpty(editor.bounds) &&
        HGAppearanceEnabled() && HGAppearanceFlag(@"panels.comment") &&
        HGAppearanceFlag(@"panels.commentDetachedInput");
    CGFloat edW=CGRectGetWidth(editor.bounds),edH=CGRectGetHeight(editor.bounds);
    UIView *scrim=nil,*sliding=nil,*inputCard=nil,*emoticonBoard=nil;
    UITextView *anchorText=nil;
    if(enabled && edW>=240 && edH>=44) {
        // Anchor on the live UITextView when present so 7.4.7+ layout changes
        // (direct inputCard without sliding wrapper, compact docked bar <240pt,
        // or keyboard-offset origin.y > 12) still detach cleanly.
        for(UIView *desc in HGADescendants(editor,96)) {
            if([desc isKindOfClass:UITextView.class] && !desc.hidden && desc.alpha>0.01) {
                anchorText=(UITextView *)desc;
                break;
            }
        }
        if(anchorText) {
            for(UIView *node=anchorText.superview;node && node!=editor;node=node.superview) {
                CGRect nr=node.bounds;
                if(CGRectGetWidth(nr)>=edW*0.85 && CGRectGetHeight(nr)>=40 && CGRectGetHeight(nr)<=380) {
                    inputCard=node;
                }
            }
            // Prefer the actual card over a temporary short sliding wrapper.
            UIView *nativeCard=HGAViewGetter(editor,"inputContainerView",editor);
            if(nativeCard && nativeCard!=inputCard && HGAUsesPhoneLayout(editor) &&
               [anchorText isDescendantOfView:nativeCard] && HGAViewGetter(editor,"sendButton",nativeCard) &&
               nativeCard.bounds.size.width>=edW*0.85 && nativeCard.bounds.size.height>=40 &&
               nativeCard.bounds.size.height<=380)inputCard=nativeCard;
            if(!inputCard && edH<=380)inputCard=editor;
            if(inputCard) {
                sliding=(inputCard!=editor && inputCard.superview && inputCard.superview!=editor) ?
                    inputCard.superview : editor;
                if(inputCard!=editor) {
                    for(UIView *sub in sliding.subviews) {
                        if(sub==inputCard || HGAOwnView(sub))continue;
                        CGRect r=sub.frame;
                        if(CGRectGetMinY(r)>=CGRectGetMaxY(inputCard.frame)-8 && CGRectGetHeight(r)>=140) {
                            emoticonBoard=sub;
                            break;
                        }
                    }
                    for(UIView *sub in editor.subviews) {
                        if(sub==sliding || sub==inputCard || HGAOwnView(sub))continue;
                        if(![inputCard isDescendantOfView:sub] &&
                           CGRectGetHeight(sub.frame)>=edH*0.85 && CGRectGetWidth(sub.frame)>=edW*0.85) {
                            scrim=sub;
                            break;
                        }
                    }
                }
            }
        }
        if(!inputCard && edH>=240) {
            for(UIView *sub in editor.subviews) {
                if(HGAOwnView(sub))continue;
                if(sub.subviews.count==0 && CGRectGetHeight(sub.frame)>=edH*0.88 && CGRectGetWidth(sub.frame)>=edW*0.88)
                    scrim=sub;
                else if(sub.subviews.count>0 && CGRectGetWidth(sub.frame)>=edW*0.88)
                    sliding=sub;
            }
            for(UIView *sub in sliding.subviews) {
                if(HGAOwnView(sub))continue;
                CGRect r=sub.frame;
                if(CGRectGetMinY(r)<=12 && CGRectGetHeight(r)>=52 && CGRectGetHeight(r)<=360 && sub.subviews.count>0)
                    inputCard=sub;
                else if(CGRectGetMinY(r)>=52 && CGRectGetHeight(r)>=140)
                    emoticonBoard=sub;
            }
        }
    }
    if(!enabled || !sliding || !inputCard) {
        HGARestoreCommentComposer(editor);
        return;
    }
    HGACommentComposerState *state=objc_getAssociatedObject(editor,&HGACommentComposerKey);
    if(!state) {
        state=[HGACommentComposerState new];
        objc_setAssociatedObject(editor,&HGACommentComposerKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    if(state.activeInputCard && state.activeInputCard!=inputCard) {
        HGARestoreGeometry(state.activeInputCard);
        [state.shiftedViews removeObject:state.activeInputCard];
    }
    state.activeInputCard=inputCard;
    state.scrimView=scrim;
    HGAEnsureCommentEditorKeyboardObserver(editor);
    HGAEnsureCommentEditorSubviewHook(sliding);
    HGAEnsureCommentEditorSubviewHook(inputCard);
    HGAEnsureCommentEditorSubviewHook(anchorText);
    // 7.5.1 lays out a FQCWTextView wrapper around the actual FQInnerTextView.
    if(HGAUsesPhoneLayout(editor) && [anchorText.superview isKindOfClass:objc_lookUpClass("FQCWTextView")])
        HGAEnsureCommentEditorSubviewHook(anchorText.superview);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if(scrim)HGAComposerClearBackground(state,scrim,UIColor.clearColor);
    HGAComposerSetUnclipped(state,editor);
    if(edH<=380 && editor.superview && CGRectGetHeight(editor.superview.bounds)<=420)
        HGAComposerSetUnclipped(state,editor.superview);
    if(sliding!=editor) {
        HGAComposerClearBackground(state,sliding,UIColor.clearColor);
        HGAComposerClearLayerPaint(state,sliding.layer);
        HGAComposerSetUnclipped(state,sliding);
    }
    for(UIView *anc=inputCard;anc;anc=anc.superview) {
        HGAComposerSetUnclipped(state,anc);
        if(anc==editor)break;
    }
    HGAComposerClearBackground(state,inputCard,UIColor.clearColor);
    HGAComposerClearLayerPaint(state,inputCard.layer);
    if(anchorText) {
        for(UIView *wrap=anchorText.superview;wrap && wrap!=inputCard;wrap=wrap.superview) {
            HGAComposerClearBackground(state,wrap,UIColor.clearColor);
            HGAComposerClearLayerPaint(state,wrap.layer);
            HGAComposerSetUnclipped(state,wrap);
        }
    }

    BOOL emojiOpen=emoticonBoard && !emoticonBoard.hidden && emoticonBoard.alpha>0.01;
    BOOL nativeEmoji=NO;
    if(emojiOpen && HGAUsesPhoneLayout(editor) && HGABoolGetter(editor,@"isShowEmoticonBoard",&nativeEmoji))
        emojiOpen=nativeEmoji;
    UIUserInterfaceStyle appearance=HGACommentComposerAppearance(editor);
    BOOL dark=(appearance==UIUserInterfaceStyleDark);
    CGFloat cardW=CGRectGetWidth(inputCard.bounds),cardH=CGRectGetHeight(inputCard.bounds);
    CGFloat insetX=12.0,radius=24.0;
    // Keep primaryGlass strictly inside inputCard.bounds (no negative Y overhang)
    // so host masks or clipsToBounds on inputCard can never slice its top corners.
    CGRect glassRect=CGRectMake(insetX,0.0,MAX(0,cardW-insetX*2.0),cardH);

    if(anchorText)HGAComposerStyleTextView(state,anchorText,dark);

    CGFloat liftY=emojiOpen ? -8.0 : -16.0;
    if(!emojiOpen) {
        HGAViewState *cardVS=HGAState(inputCard,NO);
        CGFloat currentAppliedTy=(cardVS.geometry &&
            CGAffineTransformEqualToTransform(inputCard.transform,cardVS.appliedTransform)) ?
            (cardVS.appliedTransform.ty-cardVS.sourceTransform.ty) : 0.0;
        CGRect currentCardInWin=[inputCard convertRect:inputCard.bounds toView:editor.window];
        CGRect baseCardInWin=CGRectOffset(currentCardInWin,0,-currentAppliedTy);
        CGFloat kbTop=HGACurrentKeyboardTopInWindow(editor.window);
        if(isfinite(kbTop)) {
            CGFloat overlap=CGRectGetMaxY(baseCardInWin)-kbTop;
            if(overlap>=-24.0 && overlap<=96.0) {
                CGFloat desiredBottom=kbTop-16.0;
                // A host-provided gap already contributes to the clearance.
                // Apply only the remaining displacement in window coordinates.
                liftY=MIN(0.0,desiredBottom-CGRectGetMaxY(baseCardInWin));
            }
        }
        CGFloat safeTop=editor.window.safeAreaInsets.top+8.0;
        CGFloat minLift=safeTop-CGRectGetMinY(baseCardInWin);
        if(liftY<minLift)liftY=MIN(0.0,minLift);
        if(liftY<-88.0)liftY=-88.0;
    }
    HGASetGeometry(inputCard,0,liftY,1.0);
    [state.shiftedViews addObject:inputCard];
    // Unclip any non-scrolling ancestor container (such as a sticky-top comment
    // container sitting directly below the shrunk video) that would clip the
    // lifted glass card at its top or bottom boundary.
    for(UIView *anc=editor.superview;anc && anc!=editor.window;anc=anc.superview) {
        if([anc isKindOfClass:UIScrollView.class])continue;
        CGRect glassInAnc=[inputCard convertRect:glassRect toView:anc];
        if((anc.clipsToBounds || anc.layer.masksToBounds || anc.layer.mask) &&
           (CGRectGetMinY(glassInAnc)<CGRectGetMinY(anc.bounds)+1.0 ||
            CGRectGetMaxY(glassInAnc)>CGRectGetMaxY(anc.bounds)-1.0)) {
            HGAComposerSetUnclipped(state,anc);
        }
    }
    if(anchorText && cardH>=96.0) {
        UIView *textTarget=anchorText;
        while(textTarget.superview && textTarget.superview!=inputCard)textTarget=textTarget.superview;
        HGAViewState *tvs=HGAState(textTarget,NO);
        CGRect textBase=(tvs.geometry && CGAffineTransformEqualToTransform(textTarget.transform,tvs.appliedTransform)) ?
            CGRectOffset(textTarget.frame,0,-(tvs.appliedTransform.ty-tvs.sourceTransform.ty)) : textTarget.frame;
        if(CGRectGetMinY(textBase)<16.0) {
            HGASetGeometry(textTarget,0,4.0,1.0);
            [state.shiftedViews addObject:textTarget];
        }
    }

    UIView *emojiStrip=nil;
    NSMutableArray<UIView *> *icons=[NSMutableArray array];
    UIView *tools=HGAViewGetter(editor,"funcView",inputCard);
    UIView *send=HGAViewGetter(editor,"sendButton",inputCard);
    for(UIView *child in inputCard.subviews) {
        if(HGAOwnView(child))continue;
        NSString *cname=NSStringFromClass(child.class);
        CGRect r=child.frame;
        HGAViewState *vs=HGAState(child,NO);
        BOOL ownsGeom=vs.geometry && CGAffineTransformEqualToTransform(child.transform,vs.appliedTransform);
        CGFloat curTx=ownsGeom ? (vs.appliedTransform.tx-vs.sourceTransform.tx) : 0.0;
        CGRect baseR=ownsGeom ? CGRectOffset(r,-curTx,0) : r;
        if(child.subviews.count==0 && CGRectGetWidth(baseR)>=cardW*0.80 && CGRectGetHeight(baseR)<=1.5) {
            if(![state.hiddenViews objectForKey:child])[state.hiddenViews setObject:@(child.hidden) forKey:child];
            if(!child.hidden)child.hidden=YES;
            continue;
        }
        if([child isKindOfClass:UITextView.class]) {
            if(child!=anchorText)HGAComposerStyleTextView(state,(UITextView *)child,dark);
        } else if([cname containsString:@"EmojiPanel"] ||
                  (![tools isDescendantOfView:child] && ![send isDescendantOfView:child] && CGRectGetMinY(baseR)>=70 && CGRectGetHeight(baseR)>=32 && CGRectGetHeight(baseR)<=64 && CGRectGetWidth(baseR)>=cardW*0.85)) {
            emojiStrip=child;
            HGAComposerClearBackground(state,child,UIColor.clearColor);
            HGAComposerClearLayerPaint(state,child.layer);
            for(UIView *inner in HGADescendants(child,20)) {
                if(inner==child || HGAOwnView(inner) || [inner isKindOfClass:UICollectionViewCell.class] ||
                   [inner isKindOfClass:UIImageView.class] || [inner isKindOfClass:UILabel.class])continue;
                if(inner.subviews.count==0 && CGRectGetWidth(inner.bounds)>=cardW*0.80 && CGRectGetHeight(inner.bounds)<=1.5) {
                    if(![state.hiddenViews objectForKey:inner])[state.hiddenViews setObject:@(inner.hidden) forKey:inner];
                    if(!inner.hidden)inner.hidden=YES;
                    continue;
                }
                if([inner isKindOfClass:UIScrollView.class] || CGRectGetWidth(inner.bounds)>=cardW*0.70) {
                    HGAComposerClearBackground(state,inner,UIColor.clearColor);
                    HGAComposerClearLayerPaint(state,inner.layer);
                }
            }
        } else if([cname containsString:@"InnerRightView"] ||
                  (CGRectGetMinX(baseR)<32 && CGRectGetHeight(baseR)<=40 && CGRectGetWidth(baseR)>=60 && CGRectGetWidth(baseR)<=cardW*0.65)) {
            HGAComposerClearBackground(state,child,UIColor.clearColor);
            if(!tools)tools=child;

        } else if([cname containsString:@"GradientButton"] ||
                  (CGRectGetMaxX(baseR)>cardW-24 && CGRectGetWidth(baseR)<=88 && CGRectGetHeight(baseR)<=40)) {
            if(!send)send=child;
        }
    }
    // 7.4.9 may nest the actions inside a row. Measure against the glass
    // and move each native control with its hit area.
    for(UIView *sub in HGADescendants(tools,24))
        if([sub isKindOfClass:UIImageView.class])[icons addObject:sub];
    UIView *actions[]={tools,send};
    for(NSUInteger i=0;i<2;i++) {
        UIView *button=actions[i];
        if(!button || button==inputCard)continue;
        CGRect frame=[button convertRect:button.bounds toView:inputCard];
        HGAViewState *vs=HGAState(button,NO);
        CGFloat applied=(vs.geometry && CGAffineTransformEqualToTransform(button.transform,vs.appliedTransform)) ?
            vs.appliedTransform.tx-vs.sourceTransform.tx : 0;
        CGFloat inset=18.0;
        CGFloat x=button==tools ? MAX(0,applied+CGRectGetMinX(glassRect)+inset-CGRectGetMinX(frame)) :
            MIN(0,applied+CGRectGetMaxX(glassRect)-inset-CGRectGetMaxX(frame));
        HGASetGeometry(button,x,0,1.0);
        [state.shiftedViews addObject:button];
    }

    if(emojiStrip && !emojiStrip.hidden) {
        if(CGRectGetWidth(emojiStrip.bounds)>cardW+2.0) {
            CGPoint savedCenter=emojiStrip.center;
            CGFloat savedH=CGRectGetHeight(emojiStrip.frame);
            HGARestoreGeometry(emojiStrip);
            emojiStrip.bounds=CGRectMake(0,0,cardW,savedH>16.0 ? savedH : 48.0);
            emojiStrip.center=savedCenter;
        }
        HGASetGeometry(emojiStrip,0,-2.0,0.93);
        [state.shiftedViews addObject:emojiStrip];
        if(!state.stripMask)state.stripMask=[CAShapeLayer layer];
        CGRect stripInCard=[emojiStrip convertRect:emojiStrip.bounds toView:inputCard];
        CGRect clipInCard=CGRectIntersection(stripInCard,CGRectMake(insetX,0,cardW-insetX*2.0,cardH));
        CGRect clipLocal=[inputCard convertRect:clipInCard toView:emojiStrip];
        UIBezierPath *maskPath=[UIBezierPath bezierPathWithRoundedRect:clipLocal
            byRoundingCorners:UIRectCornerBottomLeft|UIRectCornerBottomRight
            cornerRadii:CGSizeMake(radius,radius)];
        state.stripMask.path=maskPath.CGPath;
        if(emojiStrip.layer.mask!=state.stripMask)emojiStrip.layer.mask=state.stripMask;
        state.maskedStrip=emojiStrip;
    } else if(state.maskedStrip && state.maskedStrip.layer.mask==state.stripMask) {
        state.maskedStrip.layer.mask=nil;
        state.maskedStrip=nil;
    }

    state.primaryGlass=HGAConfigureComposerMaterial(state.primaryGlass,@"honggo.appearance.comment.editor",
        glassRect,radius,appearance,NO,nil);
    if(state.primaryGlass.superview!=inputCard)[inputCard insertSubview:state.primaryGlass atIndex:0];

    if(emojiOpen && CGRectGetWidth(emoticonBoard.bounds)>insetX*2.0) {
        HGAComposerClearBackground(state,emoticonBoard,UIColor.clearColor);
        for(UIView *sub in emoticonBoard.subviews) {
            if([sub isKindOfClass:UIScrollView.class] || sub.class==UIView.class)
                HGAComposerClearBackground(state,sub,UIColor.clearColor);
        }
        CGRect emoRect=CGRectMake(insetX,2.0,CGRectGetWidth(emoticonBoard.bounds)-insetX*2.0,
            MAX(0,CGRectGetHeight(emoticonBoard.bounds)-6.0));
        state.secondaryGlass=HGAConfigureComposerMaterial(state.secondaryGlass,@"honggo.appearance.comment.emoticon",
            emoRect,radius,appearance,NO,nil);
        if(state.secondaryGlass.superview!=emoticonBoard)[emoticonBoard insertSubview:state.secondaryGlass atIndex:0];
    } else if(state.secondaryGlass) {
        [state.secondaryGlass removeFromSuperview];
        state.secondaryGlass=nil;
    }

    HGAApplyAdaptiveControlInk(inputCard,appearance,dark);
    HGAApplyPageChromeIconsForStyle(editor,dark ? icons : nil,appearance);
    [CATransaction commit];
    if(!HGAUpdatingCommentEditors && !state.pendingPostLayout) {
        state.pendingPostLayout=YES;
        __weak UIView *weakEditor=editor;
        CFRunLoopPerformBlock(CFRunLoopGetMain(),kCFRunLoopCommonModes,^{
            UIView *liveEditor=weakEditor;
            if(!liveEditor)return;
            HGACommentComposerState *liveState=objc_getAssociatedObject(liveEditor,&HGACommentComposerKey);
            if(liveState)liveState.pendingPostLayout=NO;
            if(!liveEditor.window || liveEditor.hidden || CGRectIsEmpty(liveEditor.bounds))return;
            HGARefreshLiveCommentEditors();
        });
        CFRunLoopWakeUp(CFRunLoopGetMain());
    }
}

static char HGACommentChromeStateKey, HGACommentPlaceholderStateKey;

@interface HGACommentChromeState : NSObject
@property(nonatomic,strong) NSMapTable<UIView *, NSNumber *> *hiddenViews;
@property(nonatomic,weak) UIScrollView *insetScroll;
@property(nonatomic) BOOL ownsTopInset;
@property(nonatomic) CGFloat sourceTopInset;
@property(nonatomic) CGFloat appliedTopInset;
@end
@implementation HGACommentChromeState @end

static BOOL HGAButtonIsCommentCollapseButton(UIButton *button, UIView *root) {
    if (![button isKindOfClass:UIButton.class] || HGAOwnView(button)) return NO;
    CGRect inRoot = [button convertRect:button.bounds toView:root];
    if (CGRectGetMinX(inRoot) > 36.0 || CGRectGetMinY(inRoot) > 30.0 ||
        CGRectGetWidth(inRoot) < 12.0 || CGRectGetWidth(inRoot) > 48.0 ||
        CGRectGetHeight(inRoot) < 12.0 || CGRectGetHeight(inRoot) > 48.0) return NO;
    for (id target in button.allTargets) {
        NSArray<NSString *> *actions = [button actionsForTarget:target forControlEvent:UIControlEventTouchUpInside];
        for (NSString *action in actions) {
            NSString *lower = action.lowercaseString;
            if ([lower containsString:@"backbtn"] || [lower containsString:@"close"] ||
                [lower containsString:@"dismiss"] || [lower containsString:@"onleftclick"]) return YES;
        }
    }
    NSString *title = button.currentTitle ?: button.currentAttributedTitle.string;
    if (!title.length && button.superview == root &&
        CGRectGetMinX(inRoot) <= 28.0 && CGRectGetMinY(inRoot) <= 24.0 &&
        CGRectGetWidth(inRoot) <= 36.0 && CGRectGetHeight(inRoot) <= 36.0) {
        for (UIView *sub in button.subviews) {
            if ([sub isKindOfClass:UIImageView.class]) return YES;
        }
    }
    return NO;
}

static BOOL HGAViewIsCommentHotSearchBar(UIView *view, UIScrollView *collection) {
    if (!view || HGAOwnView(view)) return NO;
    if ([view isKindOfClass:objc_lookUpClass("FQCShortVideoCommentSearchEntranceView")]) return YES;
    if (collection && view.superview == collection &&
        ![view isKindOfClass:UICollectionViewCell.class] &&
        ![view isKindOfClass:UICollectionReusableView.class]) {
        NSString *clsName = NSStringFromClass(view.class);
        if ([clsName containsString:@"ScrollIndicator"] || [clsName containsString:@"Refresh"]) return NO;
        BOOL isCommentLabel = [view isKindOfClass:objc_lookUpClass("FQCShortVideoCommentContentLabel")] ||
            [view isKindOfClass:UILabel.class];
        if (isCommentLabel && CGRectGetMinY(view.frame) < -4.0 && CGRectGetHeight(view.frame) >= 12.0 &&
            CGRectGetHeight(view.frame) <= 44.0) return YES;
        NSString *text = [view isKindOfClass:UILabel.class] ?
            (((UILabel *)view).text ?: ((UILabel *)view).attributedText.string) : nil;
        if (!text.length) {
            id raw = HGReadObjectGetter(view, "text") ?: HGReadObjectGetter(view, "attributedText");
            if ([raw isKindOfClass:NSString.class]) text = raw;
            else if ([raw isKindOfClass:NSAttributedString.class]) text = [(NSAttributedString *)raw string];
        }
        if ([text containsString:@"大家都在搜"]) return YES;
    }
    return NO;
}

static void HGARestoreCommentChromeHidden(NSMapTable<UIView *, NSNumber *> *hiddenMap, NSSet<UIView *> *keepHidden) {
    for (UIView *view in hiddenMap.keyEnumerator.allObjects) {
        if ([keepHidden containsObject:view]) continue;
        NSNumber *saved = [hiddenMap objectForKey:view];
        if (saved) view.hidden = saved.boolValue;
        [hiddenMap removeObjectForKey:view];
    }
}

static void HGACommentHideTrackedView(NSMapTable<UIView *, NSNumber *> *hiddenMap, UIView *view) {
    if (!view) return;
    if (![hiddenMap objectForKey:view]) [hiddenMap setObject:@(view.hidden) forKey:view];
    if (!view.hidden) view.hidden = YES;
}

static void HGAUpdateCommentPlaceholderVisibility(UIView *toolbar) {
    if (!toolbar) return;
    BOOL hidePlaceholder = toolbar.window && HGAppearanceEnabled() &&
        HGAppearanceFlag(@"panels.commentHideInputPlaceholder");
    NSMapTable<UIView *, NSNumber *> *saved = objc_getAssociatedObject(toolbar, &HGACommentPlaceholderStateKey);
    NSMutableSet<UIView *> *targets = [NSMutableSet set];
    if (hidePlaceholder) {
        Class contentLabelCls = objc_lookUpClass("FQCShortVideoCommentContentLabel");
        // The host reuses its content label for the empty prompt and drafts.
        UIView *content=HGAViewGetter(toolbar,"contentLabel",toolbar);
        id rendered=HGReadObjectGetter(content,"attributedText");
        NSString *text=[rendered isKindOfClass:NSAttributedString.class] ? [rendered string] : HGReadObjectGetter(content,"text");
        id draft=HGReadObjectGetter(HGReadObjectGetter(toolbar,"cacheModel"),"content");
        if([text isKindOfClass:NSString.class] &&
           ([text isEqual:@"有趣评论千千万，不如你也来一条？"] || [text isEqual:@"有趣评论千千万，不如你也来一条?"]) &&
           !([draft respondsToSelector:@selector(length)] && [draft length]))[targets addObject:content];
        const char *getters[] = {"placeholderLabel", "placeHolderLabel", "tipLabel", "tipsLabel"};
        for (NSUInteger i = 0; i < sizeof(getters) / sizeof(getters[0]); i++) {
            UIView *cand = HGAViewGetter(toolbar, getters[i], toolbar);
            if ([cand isKindOfClass:UILabel.class] &&
                (!contentLabelCls || ![cand isKindOfClass:contentLabelCls])) {
                [targets addObject:cand];
            }
        }
        // Only hide plain placeholder UILabels inside the input area, never the
        // input box itself, glass capsule, buttons, or FQCShortVideoCommentContentLabel draft.
        for (UIView *node in HGADescendants(toolbar, 48)) {
            if (node == toolbar || node == content || HGAOwnView(node)) continue;
            if (![node isKindOfClass:UILabel.class]) continue;
            if (contentLabelCls && [node isKindOfClass:contentLabelCls]) continue;
            if ([NSStringFromClass(node.class) containsString:@"Button"]) continue;
            BOOL insideButton = NO;
            for (UIView *p = node.superview; p && p != toolbar; p = p.superview) {
                if ([p isKindOfClass:UIButton.class]) { insideButton = YES; break; }
            }
            if (insideButton) continue;
            CGRect inBar = [node convertRect:node.bounds toView:toolbar];
            if (CGRectGetWidth(inBar) < 40.0 || CGRectGetHeight(inBar) < 10.0 || CGRectGetHeight(inBar) > 40.0) continue;
            [targets addObject:node];
        }
    }
    if (saved) HGARestoreCommentChromeHidden(saved, targets);
    if (!targets.count) {
        if (saved && !saved.count)
            objc_setAssociatedObject(toolbar, &HGACommentPlaceholderStateKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        return;
    }
    if (!saved) {
        saved = [NSMapTable weakToStrongObjectsMapTable];
        objc_setAssociatedObject(toolbar, &HGACommentPlaceholderStateKey, saved, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    for (UIView *label in targets) HGACommentHideTrackedView(saved, label);
}

static void HGAUpdateCommentChromeElements(UIView *root) {
    if (!root) return;
    BOOL active = root.window != nil && HGAppearanceEnabled();
    BOOL hideClose = active && HGAppearanceFlag(@"panels.commentHideCloseButton");
    BOOL hideHotSearch = active && HGAppearanceFlag(@"panels.commentHideHotSearch");
    HGACommentChromeState *state = objc_getAssociatedObject(root, &HGACommentChromeStateKey);
    NSMutableSet<UIView *> *keepHidden = [NSMutableSet set];
    UIScrollView *hotSearchCollection = nil;
    CGFloat hotSearchCollapseTop = 0.0;

    Class navBarCls = objc_lookUpClass("FQReadingNavigationBar");
    Class listCls = objc_lookUpClass("FQCShortVideoCommentListCollectionView");
    Class searchEntranceCls = objc_lookUpClass("FQCShortVideoCommentSearchEntranceView");
    Class toolbarCls = objc_lookUpClass("FQCShortVideoBottomToolBar");

    for (UIView *sub in root.subviews) {
        if (HGAOwnView(sub)) continue;
        if (toolbarCls && [sub isKindOfClass:toolbarCls]) {
            HGAUpdateCommentPlaceholderVisibility(sub);
        }
        if (hideClose) {
            if ([sub isKindOfClass:UIButton.class] && HGAButtonIsCommentCollapseButton((UIButton *)sub, root)) {
                [keepHidden addObject:sub];
            } else if (navBarCls && [sub isKindOfClass:navBarCls]) {
                for (UIView *navChild in HGADescendants(sub, 20)) {
                    if ([navChild isKindOfClass:UIButton.class] &&
                        HGAButtonIsCommentCollapseButton((UIButton *)navChild, root)) {
                        [keepHidden addObject:navChild];
                    }
                }
            }
        }
        if (hideHotSearch) {
            if (searchEntranceCls && [sub isKindOfClass:searchEntranceCls]) {
                [keepHidden addObject:sub];
            } else if (listCls && [sub isKindOfClass:listCls] && [sub isKindOfClass:UIScrollView.class]) {
                UIScrollView *scroll = (UIScrollView *)sub;
                for (UIView *child in scroll.subviews) {
                    if (HGAViewIsCommentHotSearchBar(child, scroll)) {
                        [keepHidden addObject:child];
                        if (CGRectGetMinY(child.frame) < -4.0) {
                            hotSearchCollection = scroll;
                            hotSearchCollapseTop = MAX(hotSearchCollapseTop, fabs(CGRectGetMinY(child.frame)));
                        }
                    }
                }
            }
        }
    }
    // Also reconcile nested toolbars when comment panel nests a child list controller.
    if (toolbarCls) {
        for (UIView *node in HGADescendants(root, 48)) {
            if ([node isKindOfClass:toolbarCls]) HGAUpdateCommentPlaceholderVisibility(node);
            if (hideHotSearch && searchEntranceCls && [node isKindOfClass:searchEntranceCls]) [keepHidden addObject:node];
            if (hideHotSearch && listCls && [node isKindOfClass:listCls] && [node isKindOfClass:UIScrollView.class]) {
                UIScrollView *scroll = (UIScrollView *)node;
                for (UIView *child in scroll.subviews) {
                    if (HGAViewIsCommentHotSearchBar(child, scroll)) {
                        [keepHidden addObject:child];
                        if (CGRectGetMinY(child.frame) < -4.0) {
                            hotSearchCollection = scroll;
                            hotSearchCollapseTop = MAX(hotSearchCollapseTop, fabs(CGRectGetMinY(child.frame)));
                        }
                    }
                }
            }
        }
    }

    if (state.hiddenViews) HGARestoreCommentChromeHidden(state.hiddenViews, keepHidden);

    if (hotSearchCollection && hotSearchCollapseTop > 0.0) {
        if (!state) {
            state = [HGACommentChromeState new];
            state.hiddenViews = [NSMapTable weakToStrongObjectsMapTable];
            objc_setAssociatedObject(root, &HGACommentChromeStateKey, state, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        if (state.ownsTopInset && state.insetScroll && state.insetScroll != hotSearchCollection) {
            UIEdgeInsets prev = state.insetScroll.contentInset;
            if (fabs(prev.top - state.appliedTopInset) < 0.5) {
                prev.top = state.sourceTopInset;
                state.insetScroll.contentInset = prev;
            }
            state.ownsTopInset = NO;
        }
        UIEdgeInsets inset = hotSearchCollection.contentInset;
        CGFloat baseTop = (state.ownsTopInset && state.insetScroll == hotSearchCollection &&
            fabs(inset.top - state.appliedTopInset) < 0.5) ? state.sourceTopInset : inset.top;
        if (baseTop >= hotSearchCollapseTop - 4.0) {
            CGFloat targetTop = (baseTop <= hotSearchCollapseTop + 16.0) ? 0.0 : MAX(0.0, baseTop - hotSearchCollapseTop);
            state.insetScroll = hotSearchCollection;
            state.sourceTopInset = baseTop;
            state.appliedTopInset = targetTop;
            state.ownsTopInset = YES;
            if (fabs(inset.top - targetTop) > 0.5) {
                BOOL atTop = hotSearchCollection.contentOffset.y <= -inset.top + 1.0;
                inset.top = targetTop;
                hotSearchCollection.contentInset = inset;
                if (atTop) hotSearchCollection.contentOffset = CGPointMake(hotSearchCollection.contentOffset.x, -targetTop);
            }
        }
    } else if (state.ownsTopInset) {
        UIScrollView *scroll = state.insetScroll;
        if (scroll) {
            UIEdgeInsets inset = scroll.contentInset;
            if (fabs(inset.top - state.appliedTopInset) < 0.5) {
                BOOL atTop = scroll.contentOffset.y <= -inset.top + 1.0;
                inset.top = state.sourceTopInset;
                scroll.contentInset = inset;
                if (atTop) scroll.contentOffset = CGPointMake(scroll.contentOffset.x, -state.sourceTopInset);
            }
        }
        state.ownsTopInset = NO;
        state.insetScroll = nil;
    }

    if (!keepHidden.count) {
        if (state && !state.hiddenViews.count && !state.ownsTopInset)
            objc_setAssociatedObject(root, &HGACommentChromeStateKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        return;
    }
    if (!state) {
        state = [HGACommentChromeState new];
        state.hiddenViews = [NSMapTable weakToStrongObjectsMapTable];
        objc_setAssociatedObject(root, &HGACommentChromeStateKey, state, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    for (UIView *target in keepHidden) HGACommentHideTrackedView(state.hiddenViews, target);
}

static UIView *HGACommentRootForSurface(UIView *surfaceView) {
    for (UIView *node = surfaceView; node; node = node.superview) {
        UIResponder *resp = node.nextResponder;
        if ([resp isKindOfClass:UIViewController.class] &&
            [HGAPanelKind((UIViewController *)resp) isEqual:@"comment"]) {
            return ((UIViewController *)resp).viewIfLoaded ?: node;
        }
    }
    return surfaceView.superview;
}

static void HGAUpdateCommentSurface(UIView *surfaceView) {
    if([surfaceView isKindOfClass:objc_lookUpClass("FQCShortVideoNewEditorView")]) {
        HGAUpdateCommentDetachedEditor(surfaceView);
        return;
    }
    BOOL isBottomBar=[surfaceView isKindOfClass:objc_lookUpClass("FQCShortVideoBottomToolBar")];
    if(surfaceView.window && HGAPanelWantsGlass(@"comment"))HGAEnsureCommentSheetAttached(surfaceView);
    if(isBottomBar) {
        HGAUpdateCommentBottomBar(surfaceView);
        HGAUpdateCommentPlaceholderVisibility(surfaceView);
    } else if(surfaceView.window) {
        UIView *commentRoot=HGACommentRootForSurface(surfaceView);
        if(commentRoot)HGAUpdateCommentChromeElements(commentRoot);
    }
    if(!surfaceView.window || !HGAPanelWantsGlass(@"comment"))return;
    for(UIView *ancestor=surfaceView.superview;ancestor;ancestor=ancestor.superview) {
        HGAActionSheetState *state=objc_getAssociatedObject(ancestor,&HGAActionSheetKey);
        if(!state || ![surfaceView isDescendantOfView:state.surface])continue;
        if(!isBottomBar || !HGAppearanceFlag(@"panels.commentFloatingBar")) {
            if(state.nativeClear)HGAClearSheetBackground(state,surfaceView);
            else HGAClearSheetCover(state,surfaceView);
            if([surfaceView isKindOfClass:objc_lookUpClass("FQReadingNavigationBar")]) {
                UIView *navBg=HGAViewGetter(surfaceView,"backgroundView",surfaceView);
                if(navBg) {
                    if(state.nativeClear)HGAClearSheetBackground(state,navBg);
                    else HGAClearSheetCover(state,navBg);
                }
            }
            if([surfaceView isKindOfClass:objc_lookUpClass("FQCShortVideoCommentTitleView")]) {
                UIView *curItem=HGAViewGetter(surfaceView,"currentItemView",surfaceView);
                UIView *othItem=HGAViewGetter(surfaceView,"otherItemView",surfaceView);
                if(curItem) {
                    if(state.nativeClear)HGAClearSheetBackground(state,curItem);
                    else HGAClearSheetCover(state,curItem);
                }
                if(othItem) {
                    if(state.nativeClear)HGAClearSheetBackground(state,othItem);
                    else HGAClearSheetCover(state,othItem);
                }
            }
            for(UIView *sub in surfaceView.subviews) {
                if(sub.class==UIView.class && !sub.hidden &&
                   CGRectGetWidth(sub.bounds)>=CGRectGetWidth(surfaceView.bounds)*0.85 &&
                   CGRectGetHeight(sub.bounds)>=CGRectGetHeight(surfaceView.bounds)*0.75) {
                    if(state.nativeClear)HGAClearSheetBackground(state,sub);
                    else HGAClearSheetCover(state,sub);
                }
            }
        }
        if(HGASheetUsesConvertedInk(state)) {
            for(UIView *child in HGADescendants(surfaceView,64))
                if(HGAIsCommentTextView(child) && HGAVisible(child))HGAApplySheetLabel(state,(UILabel *)child);
        }
        return;
    }
}
static BOOL HGASheetReadBoolIvar(id object,Class stopBefore,const char *name,BOOL *outValue) {
    if(!object)return NO;
    for(Class cls=object_getClass(object);cls && cls!=stopBefore && cls!=UIView.class;cls=class_getSuperclass(cls)) {
        Ivar ivar=class_getInstanceVariable(cls,name);
        const char *type=ivar ? ivar_getTypeEncoding(ivar) : NULL;
        if(!type)continue;
        ptrdiff_t offset=ivar_getOffset(ivar);
        const uint8_t *raw=(const uint8_t *)(__bridge const void *)object;
        if(type[0]=='B') {
            *outValue=(*(const bool *)(raw+offset)) ? YES : NO;
            return YES;
        }
        if(type[0]=='c') {
            *outValue=(*(const signed char *)(raw+offset)!=0) ? YES : NO;
            return YES;
        }
    }
    return NO;
}

static BOOL HGASheetLayerHasBrightNeutralFill(HGAActionSheetState *state,CALayer *layer,UITraitCollection *traits) {
    if(!layer)return NO;
    HGAActionSheetPlate *plate=[state.plates objectForKey:layer];
    CGColorRef cg=layer.backgroundColor;
    if(plate && cg && CGColorEqualToColor(cg,plate.applied.CGColor))return YES;
    if(!cg || CGColorGetAlpha(cg)<=0.55)return NO;
    CGFloat w=0,a=0;
    return HGASheetNeutralColor([UIColor colorWithCGColor:cg],traits,&w,&a) && a>0.55 && w>0.72;
}

static BOOL HGASheetViewHasBrightNeutralFill(HGAActionSheetState *state,UIView *view) {
    if(!view || view.hidden || view.alpha<0.05)return NO;
    if(HGASheetLayerHasBrightNeutralFill(state,view.layer,view.traitCollection))return YES;
    HGAActionSheetPlate *plate=[state.plates objectForKey:view.layer];
    if(plate && view.backgroundColor && [view.backgroundColor isEqual:plate.applied])return YES;
    CGFloat w=0,a=0;
    return view.backgroundColor &&
        HGASheetNeutralColor(view.backgroundColor,view.traitCollection,&w,&a) && a>0.55 && w>0.72;
}

static BOOL HGAApplySettingsPanelPart(HGAActionSheetState *state, UIView *view) {
    if([view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsOptionView")]) {
        BOOL isCell=[view isKindOfClass:UICollectionViewCell.class];
        BOOL selected=NO;
        BOOL hasSelected=NO;
        if(isCell) {
            // On 7.4.7.32 FQVShortVideoSettingsOptionView subclasses UICollectionViewCell;
            // UICollectionView resets super.isSelected to NO right after cellForItemAtIndexPath:
            // calls setIsSelected:YES. Read the subclass ivar first and also inspect real fills.
            hasSelected=HGASheetReadBoolIvar(view,UICollectionViewCell.class,"_isSelected",&selected) ||
                HGASheetReadBoolIvar(view,UICollectionViewCell.class,"_optionSelected",&selected) ||
                HGABoolGetter(view,@"optionSelected",&selected);
        } else {
            hasSelected=HGABoolGetter(view,@"isSelected",&selected) ||
                HGABoolGetter(view,@"optionSelected",&selected) ||
                HGABoolGetter(view,@"selected",&selected);
        }
        Ivar field=class_getInstanceVariable(view.class,"_shadowLayer");
        const char *type=field ? ivar_getTypeEncoding(field) : NULL;
        CALayer *shadow=type && !strcmp(type,"@\"CALayer\"") ? object_getIvar(view,field) : nil;
        CGFloat vw=CGRectGetWidth(view.bounds),vh=CGRectGetHeight(view.bounds);
        if(!isCell && hasSelected) {
            HGAApplySheetPlate(state,view,selected);
            if(shadow.superlayer)HGAApplySheetLayer(state,view,shadow,selected);
            for(UIView *child in HGADescendants(view,16)) {
                if(child==view || [child isKindOfClass:UIImageView.class] || HGAOwnView(child))continue;
                if([child isKindOfClass:UILabel.class]) {
                    BOOL brightLabel=HGASheetViewHasBrightNeutralFill(state,child);
                    if(brightLabel || [state.plates objectForKey:child.layer])
                        HGAApplySheetPlate(state,child,selected && brightLabel);
                    continue;
                }
                if(CGRectGetWidth(child.bounds)<vw-8.0 || CGRectGetHeight(child.bounds)<vh-8.0)continue;
                HGAApplySheetPlate(state,child,selected);
                for(CALayer *sublayer in child.layer.sublayers) {
                    if([sublayer.delegate isKindOfClass:UILabel.class] || [sublayer.delegate isKindOfClass:UIImageView.class])continue;
                    if(sublayer.backgroundColor && CGColorGetAlpha(sublayer.backgroundColor)>0.01)
                        HGAApplySheetLayer(state,child,sublayer,selected);
                }
            }
            return YES;
        }
        BOOL anyBright=(hasSelected && selected) || HGASheetViewHasBrightNeutralFill(state,view) ||
            (shadow.superlayer && HGASheetLayerHasBrightNeutralFill(state,shadow,view.traitCollection));
        if(!anyBright) {
            for(UIView *desc in HGADescendants(view,16)) {
                if(desc==view || [desc isKindOfClass:UIImageView.class] || HGAOwnView(desc))continue;
                if(HGASheetViewHasBrightNeutralFill(state,desc)){anyBright=YES;break;}
                for(CALayer *sublayer in desc.layer.sublayers) {
                    if([sublayer.delegate isKindOfClass:UIView.class])continue;
                    if(HGASheetLayerHasBrightNeutralFill(state,sublayer,desc.traitCollection)){anyBright=YES;break;}
                }
                if(anyBright)break;
            }
        }
        HGAApplySheetPlate(state,view,anyBright && HGASheetViewHasBrightNeutralFill(state,view));
        if(shadow.superlayer)
            HGAApplySheetLayer(state,view,shadow,anyBright && HGASheetLayerHasBrightNeutralFill(state,shadow,view.traitCollection));
        for(UIView *desc in HGADescendants(view,16)) {
            if(desc==view || [desc isKindOfClass:UIImageView.class] || HGAOwnView(desc))continue;
            if(CGRectGetWidth(desc.bounds)<vw*0.55 || CGRectGetHeight(desc.bounds)<vh*0.55)continue;
            BOOL hasBrightFill=HGASheetViewHasBrightNeutralFill(state,desc);
            BOOL activePlate=anyBright && ([desc isKindOfClass:UILabel.class] ? hasBrightFill : (selected || hasBrightFill));
            if(activePlate || [state.plates objectForKey:desc.layer] || ![desc isKindOfClass:UILabel.class])
                HGAApplySheetPlate(state,desc,activePlate);
            for(CALayer *sublayer in desc.layer.sublayers) {
                if([sublayer.delegate isKindOfClass:UIView.class])continue;
                BOOL activeSub=anyBright && (selected || HGASheetLayerHasBrightNeutralFill(state,sublayer,desc.traitCollection));
                if(activeSub || [state.plates objectForKey:sublayer])
                    HGAApplySheetLayer(state,desc,sublayer,activeSub);
            }
        }
        return YES;
    }
    if([view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsSwitchOptionView")]) {
        BOOL selected=NO;
        BOOL hasOpt=HGABoolGetter(view,@"optionSelected",&selected) ||
            HGASheetReadBoolIvar(view,UICollectionViewCell.class,"_optionSelected",&selected);
        UIView *plate=HGAViewGetter(view,"selectionBackgroundView",view);
        if(plate) {
            BOOL active=(hasOpt && selected) || (!hasOpt && HGASheetViewHasBrightNeutralFill(state,plate));
            HGAApplySheetPlate(state,plate,active && !plate.hidden);
        }
        for(UIView *desc in HGADescendants(view,12)) {
            if(desc==view || desc==plate || [desc isKindOfClass:UIImageView.class] || HGAOwnView(desc))continue;
            if(HGASheetViewHasBrightNeutralFill(state,desc))HGAApplySheetPlate(state,desc,YES);
            else if([state.plates objectForKey:desc.layer])HGAApplySheetPlate(state,desc,NO);
        }
        return YES;
    }
    if([view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsSwitchOptionContainerView")]) {
        for(UIView *sub in view.subviews) {
            if([sub isKindOfClass:UIScrollView.class] || [sub isKindOfClass:UILabel.class] ||
               [sub isKindOfClass:UIImageView.class] || [sub isKindOfClass:UIControl.class] || HGAOwnView(sub))continue;
            if(CGRectGetWidth(sub.bounds)<=100 && CGRectGetHeight(sub.bounds)<=42 &&
               HGASheetViewHasBrightNeutralFill(state,sub)) {
                HGAApplySheetPlate(state,sub,YES);
            } else if([state.plates objectForKey:sub.layer]) {
                HGAApplySheetPlate(state,sub,NO);
            }
        }
        return YES;
    }
    if([view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsCell")]) {
        UITableViewCell *cell=(id)view;
        if(HGASheetUsesConvertedInk(state) && [cell isDescendantOfView:state.settingsTable]) {
            // The host repaints the entire row from its settings style model,
            // including translucent backgrounds below the old opacity cutoff.
            HGAClearSheetBackground(state,cell);
            HGAClearSheetBackground(state,cell.contentView);
            HGAClearSheetBackground(state,cell.backgroundView);
        } else {
            HGAClearSheetCover(state,cell);
            HGAClearSheetCover(state,cell.contentView);
            HGAClearSheetCover(state,cell.backgroundView);
        }
        if([view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsSwitchOptionCell")] ||
           [view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsOptionCell")]) {
            // Inspect mounted _dragView across the option-cell hierarchy without invoking lazy getters.
            for(Class cls=object_getClass(view);cls && cls!=UITableViewCell.class;cls=class_getSuperclass(cls)) {
                Ivar field=class_getInstanceVariable(cls,"_dragView");
                const char *type=field ? ivar_getTypeEncoding(field) : NULL;
                UIView *slider=type && !strcmp(type,"@\"UIView\"") ? object_getIvar(view,field) : nil;
                if([slider isKindOfClass:UIView.class] && [slider isDescendantOfView:view] && !slider.hidden) {
                    HGAApplySheetPlate(state,slider,YES);
                    break;
                }
            }
            for(Class cls=object_getClass(view);cls && cls!=UITableViewCell.class;cls=class_getSuperclass(cls)) {
                Ivar cField=class_getInstanceVariable(cls,"_containerView");
                const char *cType=cField ? ivar_getTypeEncoding(cField) : NULL;
                UIView *cont=cType && cType[0]=='@' ? object_getIvar(view,cField) : nil;
                if([cont isKindOfClass:UIView.class] && [cont isDescendantOfView:view]) {
                    for(UIView *sub in cont.subviews) {
                        if([sub isKindOfClass:UIScrollView.class] || [sub isKindOfClass:UILabel.class] ||
                           [sub isKindOfClass:UIImageView.class] || [sub isKindOfClass:UIControl.class] || HGAOwnView(sub))continue;
                        if(CGRectGetWidth(sub.bounds)<=100 && CGRectGetHeight(sub.bounds)<=42 &&
                           HGASheetViewHasBrightNeutralFill(state,sub))
                            HGAApplySheetPlate(state,sub,YES);
                    }
                    break;
                }
            }
            for(UIView *desc in HGADescendants(view,24)) {
                if([desc isKindOfClass:UICollectionView.class]) {
                    for(UIView *sub in desc.subviews) {
                        if([sub isKindOfClass:UICollectionViewCell.class] || [sub isKindOfClass:UIImageView.class] || HGAOwnView(sub))continue;
                        if(CGRectGetWidth(sub.bounds)<=100 && CGRectGetHeight(sub.bounds)<=42 &&
                           HGASheetViewHasBrightNeutralFill(state,sub))
                            HGAApplySheetPlate(state,sub,YES);
                    }
                    break;
                }
            }
        }
        return YES;
    }
    if([view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsBottomItemsView")]) {
        if(HGASheetUsesConvertedInk(state)) {
            HGAClearSheetBackground(state,view);
            HGAClearSheetBackground(state,HGAViewGetter(view,"containerView",view));
        } else {
            HGAClearSheetCover(state,view);
            HGAClearSheetCover(state,HGAViewGetter(view,"containerView",view));
        }
        return YES;
    }
    return NO;
}

static BOOL HGAApplySpeedPanelPart(HGAActionSheetState *state, UIView *view) {
    if(!state || !view)return NO;
    BOOL convertsInk=HGASheetUsesConvertedInk(state);
    if([view isKindOfClass:objc_lookUpClass("SSShortVideoDefaultPlayRateEntranceView")]) {
        if(convertsInk) {
            HGAClearSheetBackground(state,view);
            HGAClearSheetBackground(state,HGAViewGetter(view,"containerView",view));
            HGAClearSheetBackground(state,HGAViewGetter(view,"bgView",view));
        } else {
            HGAClearSheetCover(state,view);
            HGAClearSheetCover(state,HGAViewGetter(view,"containerView",view));
            HGAClearSheetCover(state,HGAViewGetter(view,"bgView",view));
        }
        for(UIView *sub in view.subviews) {
            if(sub.class==UIView.class && !sub.hidden && CGRectGetHeight(sub.bounds)>2.0) {
                if(convertsInk)HGAClearSheetBackground(state,sub);
                else HGAClearSheetCover(state,sub);
            }
        }
        if(convertsInk) {
            UIView *arrow=HGAViewGetter(view,"arrowImageView",view) ?: HGAIvarView(view,"_arrowImageView");
            if([arrow isKindOfClass:UIImageView.class]) {
                BOOL sheetDark=state.surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
                    state.surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
                UIColor *fg=sheetDark ? UIColor.whiteColor : UIColor.blackColor;
                [state.shareCells addObject:arrow];
                HGAApplyShareGlyph(arrow,arrow,nil,[fg colorWithAlphaComponent:0.64]);
            }
        }
        return YES;
    }
    BOOL isSelectCell=[view isKindOfClass:objc_lookUpClass("FQVShortVideoSelectViewControllerCell")];
    BOOL isSpeedCell=[view isKindOfClass:objc_lookUpClass("FQVShortVideoSmartSpeedSelectCell")];
    if(isSelectCell || isSpeedCell || [view isKindOfClass:UITableViewCell.class]) {
        UITableViewCell *cell=[view isKindOfClass:UITableViewCell.class] ? (UITableViewCell *)view : nil;
        if(convertsInk) {
            HGAClearSheetBackground(state,view);
            if(cell) {
                HGAClearSheetBackground(state,cell.contentView);
                HGAClearSheetBackground(state,cell.backgroundView);
                HGAClearSheetBackground(state,cell.selectedBackgroundView);
            }
        } else {
            HGAClearSheetCover(state,view);
            if(cell) {
                HGAClearSheetCover(state,cell.contentView);
                HGAClearSheetCover(state,cell.backgroundView);
                HGAClearSheetCover(state,cell.selectedBackgroundView);
            }
        }
        if(isSelectCell) {
            UIView *selView=HGAViewGetter(view,"selectedView",view) ?: HGAIvarView(view,"_selectedView");
            if(selView) {
                if(convertsInk)HGAClearSheetBackground(state,selView);
                else HGAClearSheetCover(state,selView);
            }
        }
        UIView *container=cell ? cell.contentView : view;
        for(UIView *sub in container.subviews) {
            if(sub.class==UIView.class && !sub.hidden && CGRectGetHeight(sub.bounds)>2.0) {
                if(convertsInk)HGAClearSheetBackground(state,sub);
                else HGAClearSheetCover(state,sub);
            }
        }
        return isSelectCell || isSpeedCell;
    }
    return NO;
}

static NSString *HGAEpisodesPanelMaterial(void) {
    NSString *material=HGAppearanceString(@"panels.material");
    NSString *choice=HGAppearanceString(@"panels.episodesMaterial");
    if(![choice isEqual:@"inherit"])
        material=([choice isEqual:@"blur"] && HGNativeGlassConfigured()) ? @"frosted" : choice;
    return material;
}

static void HGAApplyActionSheet(UIView *root,NSString *kind) {
    BOOL enabled=HGAPanelWantsGlass(kind) && root.window;
    UIView *surface=enabled?HGAActionSheetSurface(root):nil;
    BOOL comment=[kind isEqual:@"comment"];
    if(comment)HGAUpdateCommentChromeElements(root);
    BOOL episodes=[kind isEqual:@"episodes"];
    BOOL longPress=[kind isEqual:@"longpress"];
    BOOL speed=[kind isEqual:@"speed"];
    BOOL share=[kind isEqual:@"share"] || longPress;
    // A nested comment list can have a second controller. Use the outer sheet
    // if it already owns a bounded panel that contains the list.
    if(surface && comment) {
        for(UIViewController *parent=HGAOwner(root).parentViewController;parent;parent=parent.parentViewController) {
            if(![HGAPanelKind(parent) isEqual:@"comment"])continue;
            UIView *outer=HGAActionSheetSurface(parent.viewIfLoaded);
            if(outer && surface!=outer && [surface isDescendantOfView:outer]) {surface=nil;enabled=NO;break;}
        }
    }
    HGAActionSheetState *state=objc_getAssociatedObject(root,&HGAActionSheetKey);
    if(state && state.surface!=surface){HGARestoreActionSheet(root);state=nil;}
    if(!surface) {
        if(enabled)HGRecordCapability([@"appearance.panel.surface." stringByAppendingString:kind],
            @{@"module":@"appearance",@"state":@"unavailable",@"reason":@"full-screen dismissal region has no verified bounded sheet; native panel retained"});
        return;
    }
    if(!state) {
        state=[HGAActionSheetState new];state.surface=surface;
        state.covers=[NSMapTable weakToStrongObjectsMapTable];
        state.ancestorCovers=[NSMapTable weakToStrongObjectsMapTable];
        state.effects=[NSMapTable weakToStrongObjectsMapTable];
        state.shareCells=[NSHashTable weakObjectsHashTable];
        state.adaptiveInkViews=[NSHashTable weakObjectsHashTable];
        state.plates=[NSMapTable weakToStrongObjectsMapTable];
        state.labels=[NSMapTable weakToStrongObjectsMapTable];
        objc_setAssociatedObject(root,&HGAActionSheetKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    CGFloat targetRadius=comment ? HGACommentContinuousTopRadius : (speed ? 16 : 28);
    CGFloat radius=MIN(targetRadius,MIN(surface.bounds.size.width,surface.bounds.size.height)/2);
    state.isCommentSheet=comment;
    state.commentTopRadius=radius;
    BOOL reduceTransparency=UIAccessibilityIsReduceTransparencyEnabled();
    CGFloat opacity=reduceTransparency?1:HGAppearanceNumber(@"panels.opacity");
    NSString *material=HGAppearanceString(@"panels.material");
    if(share) {
        NSString *choice=HGAppearanceString(longPress ? @"panels.longpressMaterial" : @"panels.shareMaterial");
        if(![choice isEqual:@"inherit"])
            material=([choice isEqual:@"blur"] && HGNativeGlassConfigured()) ? @"frosted" : choice;
    }
    if(episodes) {
        material=HGAEpisodesPanelMaterial();
    }
    NSString *commentMaterial=comment ? HGAppearanceString(@"panels.commentMaterial") : nil;
    BOOL frosted=[commentMaterial isEqual:@"frosted"];
    if (comment && ![commentMaterial isEqual:@"inherit"])
        material=frosted ? (HGNativeGlassConfigured() ? @"frosted" : @"blur") : commentMaterial;
    BOOL clear=(share || comment || episodes || speed) && !reduceTransparency && HGNativeGlassConfigured() &&
        ([material isEqual:@"regular"] || [material isEqual:@"clear"] || [material isEqual:@"frosted"]);
    if(state.nativeClear && !clear) {
        HGARestoreSheetOptics(state);
    }
    state.nativeClear=clear;
    HGAApplySheetAppearanceStyle(state,clear || ((share || speed) && !reduceTransparency));
    NSString *renderStyle=material;
    HGAInstallGlass(surface,renderStyle,clear?0:radius,opacity);
    HGAAppearanceMaterial *glass=HGAState(surface,NO).glass;
    glass.panelSurface=YES;
    UIView *splitContainer=HGASplitSheetContainer(surface);
    UIView *sheetBoundary=HGASheetTransition(surface) ?: splitContainer;
    if((share || comment || episodes || speed) && sheetBoundary) {
        // Clear opaque modal/split navigation wrappers (e.g. FQVModalNavigationController,
        // FQVSplitSecondaryViewController) between the bounded sheet and the outer container
        // so real underlying video pixels refract through the glass.
        for(UIView *anc=surface.superview;anc && anc!=sheetBoundary;anc=anc.superview) {
            UIColor *src=anc.backgroundColor;
            CGFloat r=0,g=0,b=0,a=0;
            if(src && ![src isEqual:UIColor.clearColor] &&
               [[src resolvedColorWithTraitCollection:anc.traitCollection] getRed:&r green:&g blue:&b alpha:&a] &&
               a>0.8 && MAX(r,MAX(g,b))-MIN(r,MIN(g,b))<0.08) {
                if(![state.ancestorCovers objectForKey:anc])[state.ancestorCovers setObject:src forKey:anc];
                anc.backgroundColor=UIColor.clearColor;
            }
        }
    }
    if(speed && sheetBoundary && [sheetBoundary isKindOfClass:objc_lookUpClass("FQVTransitionView")]) {
        UIView *arrow=HGAViewGetter(sheetBoundary,"arrowView",sheetBoundary);
        if(state.bubbleArrow!=arrow) {
            HGARestoreSheetBubbleArrow(state);
            if(arrow) {
                state.bubbleArrow=arrow;
                state.bubbleArrowSourceHidden=arrow.hidden;
            }
        }
        if(arrow && !arrow.hidden)arrow.hidden=YES;
    } else if(state.bubbleArrow) {
        HGARestoreSheetBubbleArrow(state);
    }
    BOOL convertsInk=HGASheetUsesConvertedInk(state);
    if(!convertsInk) {
        for(UILabel *label in state.labels.keyEnumerator.allObjects)HGARestoreSheetLabel(state,label);
        for(UIView *entry in state.shareCells.allObjects) {
            if(![entry isKindOfClass:UIImageView.class])continue;
            HGARestoreShareInk(entry);[state.shareCells removeObject:entry];
        }
        for(UIView *hostView in state.adaptiveInkViews.allObjects) {
            HGAApplyAdaptiveControlInk(hostView,UIUserInterfaceStyleLight,NO);
            [state.adaptiveInkViews removeObject:hostView];
        }
    }
    BOOL frostedTranslucent=!reduceTransparency && HGNativeGlassConfigured() &&
        ([renderStyle isEqual:@"blur"] || [renderStyle isEqual:@"gaussian"]);
    NSString *nextOverlayKey=[NSString stringWithFormat:@"%d/%d/%.3f",comment||episodes,frostedTranslucent,opacity];
    if(!state.overlay || state.overlayOpacity!=opacity || ![state.overlayKey isEqualToString:nextOverlayKey]) {
        state.overlayOpacity=opacity;
        state.overlayKey=nextOverlayKey;
        if(frostedTranslucent) {
            state.overlay=[UIColor colorWithDynamicProvider:^UIColor *(UITraitCollection *traits) {
                BOOL dark=(traits.userInterfaceStyle==UIUserInterfaceStyleDark);
                CGFloat frostedAlpha=dark ? MIN(0.32,0.14+opacity*0.22) : MIN(0.36,0.16+opacity*0.24);
                return [UIColor colorWithWhite:(dark ? 0.10 : 0.96) alpha:frostedAlpha];
            }];
        } else {
            state.overlay=(comment || episodes) ? [UIColor colorWithDynamicProvider:^UIColor *(UITraitCollection *traits) {
                return [UIColor colorWithWhite:(traits.userInterfaceStyle==UIUserInterfaceStyleDark ? 0.08 : 1.0) alpha:opacity];
            }] : HGAActionSheetColor(opacity);
        }
    }
    glass.overlayColor=clear ? UIColor.clearColor : state.overlay;
    glass.clipsToBounds=!clear;
    [glass requestMaterialRefresh];
    if(clear) {
        if(state.borderOwned) {
            surface.layer.borderWidth=state.sourceBorderWidth;
            surface.layer.borderColor=state.sourceBorderColor.CGColor;
            state.borderOwned=NO;state.sourceBorderColor=nil;
        }
        glass.opaque=NO;
        HGAApplySheetOptics(state);
        if(comment) {
            HGASyncCommentContinuousTopCorners(state);
        } else if(@available(iOS 26.0,*)) {
            if(fabs([glass effectiveRadiusForCorner:UIRectCornerTopLeft]-radius)>0.01)
                glass.cornerConfiguration=[UICornerConfiguration configurationWithUniformRadius:[UICornerRadius fixedRadius:radius]];
        }
    } else if(comment) {
        HGASyncCommentContinuousTopCorners(state);
        if(frostedTranslucent) {
            if(!state.borderOwned) {
                state.sourceBorderWidth=surface.layer.borderWidth;
                state.sourceBorderColor=surface.layer.borderColor ? [UIColor colorWithCGColor:surface.layer.borderColor] : nil;
                state.borderOwned=YES;
            }
            BOOL darkSheet=surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
                surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
            surface.layer.borderWidth=0.5;
            surface.layer.borderColor=[UIColor colorWithWhite:(darkSheet ? 1.0 : 0.0) alpha:(darkSheet ? 0.16 : 0.10)].CGColor;
        } else if(state.borderOwned) {
            surface.layer.borderWidth=state.sourceBorderWidth;
            surface.layer.borderColor=state.sourceBorderColor.CGColor;
            state.borderOwned=NO;state.sourceBorderColor=nil;
        }
    } else if(!surface.layer.mask) {
        if(!state.rounding || fabs(surface.layer.cornerRadius-state.appliedRadius)>=0.01)state.sourceRadius=surface.layer.cornerRadius;
        if(!state.rounding || ![surface.layer.cornerCurve isEqual:kCACornerCurveContinuous])state.sourceCurve=surface.layer.cornerCurve;
        CACornerMask corners=splitContainer ? (kCALayerMinXMinYCorner|kCALayerMinXMaxYCorner) :
            (kCALayerMinXMinYCorner|kCALayerMaxXMinYCorner);
        if((share || speed) && !splitContainer)corners|=kCALayerMinXMaxYCorner|kCALayerMaxXMaxYCorner;
        if(!state.rounding || surface.layer.maskedCorners!=state.appliedCorners)state.sourceCorners=surface.layer.maskedCorners;
        if(!state.rounding || !surface.clipsToBounds)state.sourceClips=surface.clipsToBounds;
        state.rounding=YES;state.appliedRadius=radius;state.appliedCorners=corners;
        if(fabs(surface.layer.cornerRadius-radius)>=0.01)surface.layer.cornerRadius=radius;
        if(![surface.layer.cornerCurve isEqual:kCACornerCurveContinuous])surface.layer.cornerCurve=kCACornerCurveContinuous;
        if(surface.layer.maskedCorners!=corners)surface.layer.maskedCorners=corners;
        if(!surface.clipsToBounds)surface.clipsToBounds=YES;
        if(frostedTranslucent) {
            if(!state.borderOwned) {
                state.sourceBorderWidth=surface.layer.borderWidth;
                state.sourceBorderColor=surface.layer.borderColor ? [UIColor colorWithCGColor:surface.layer.borderColor] : nil;
                state.borderOwned=YES;
            }
            BOOL darkSheet=surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
                surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
            surface.layer.borderWidth=0.5;
            surface.layer.borderColor=[UIColor colorWithWhite:(darkSheet ? 1.0 : 0.0) alpha:(darkSheet ? 0.16 : 0.10)].CGColor;
        } else if(state.borderOwned) {
            surface.layer.borderWidth=state.sourceBorderWidth;
            surface.layer.borderColor=state.sourceBorderColor.CGColor;
            state.borderOwned=NO;state.sourceBorderColor=nil;
        }
    }
    for(UIView *cover in state.covers.keyEnumerator.allObjects) {
        if(![cover isDescendantOfView:surface]) {
            if([cover.backgroundColor isEqual:UIColor.clearColor])cover.backgroundColor=[state.covers objectForKey:cover];
            [state.covers removeObjectForKey:cover];
        }
    }
    for(UIVisualEffectView *backing in state.effects.keyEnumerator.allObjects) {
        if(![backing isDescendantOfView:surface]) {
            if(!backing.effect)backing.effect=[state.effects objectForKey:backing];
            [state.effects removeObjectForKey:backing];
        }
    }
    for(UIView *cell in state.shareCells.allObjects) {
        if(![cell isDescendantOfView:surface]){HGARestoreShareInk(cell);[state.shareCells removeObject:cell];}
    }
    if(longPress || speed) {
        UIViewController *owner=HGAOwner(root);
        UIView *tableView=HGAViewGetter(owner,"tableView",surface);
        if(longPress)state.settingsTable=[tableView isKindOfClass:UITableView.class] ? (UITableView *)tableView : nil;
        UITableView *table=[tableView isKindOfClass:UITableView.class] ? (UITableView *)tableView : nil;
        if(convertsInk && table) {
            HGAClearSheetBackground(state,table);
            HGAClearSheetBackground(state,table.backgroundView);
            // This inner UIKit wrapper is bounded to the observed settings/speed
            // table. It is not a generally hooked UIKit class.
            for(UIView *wrapper in table.subviews)
                if([NSStringFromClass(wrapper.class) isEqual:@"UITableViewWrapperView"])
                    HGAClearSheetBackground(state,wrapper);
        }
        BOOL usesBlur=NO;
        BOOL checkBlur=speed || (HGABoolGetter(owner,@"useBlurBackground",&usesBlur) && usesBlur);
        if(checkBlur) {
            UIView *backdrop=HGAViewGetter(owner,"blurView",surface);
            if([backdrop isKindOfClass:UIVisualEffectView.class]) {
                UIVisualEffectView *effectView=(id)backdrop;
                if(effectView.effect){[state.effects setObject:effectView.effect forKey:effectView];effectView.effect=nil;}
                HGAClearSheetBackground(state,effectView.contentView);
                HGAClearSheetBackground(state,HGAViewGetter(owner,"effectViewContentView",surface));
            }
        }
    }
    if(share || comment || episodes || speed) {
        if(!state.dockMount) {
            state.dockMount=[HGAActionSheetMount new];
            state.dockMount.sheetRoot=root;
            state.dockMount.accessibilityIdentifier=@"honggo.appearance.sheet.mount";
            state.dockMount.accessibilityElementsHidden=YES;state.dockMount.userInteractionEnabled=NO;
            [surface addSubview:state.dockMount];
        } else HGARefreshSheetDockVisibility(surface.window);
    }
    if(episodes) {
        UIView *transition=surface.superview;
        while(transition && ![transition isKindOfClass:objc_lookUpClass("FQVTransitionView")])
            transition=transition.superview;
        UIView *top=HGAViewGetter(transition,"topContentView",transition);
        HGAAlignEpisodePreview(state,[top isKindOfClass:objc_lookUpClass("FQVTransitionPlayerTopContentView")] ? top : nil);
    }
    for(CALayer *layer in state.plates.keyEnumerator.allObjects) {
        if(![[state.plates objectForKey:layer].view isDescendantOfView:surface])HGARestoreSheetPlate(state,layer);
    }
    BOOL compose=NO;
    NSArray<UIView *> *views=HGAPanelDescendants(surface,(comment || episodes) ? 960 : (share ? 640 : 240));
    for(UIView *view in views) {
        if(view==surface || HGAOwnView(view) || view.hidden)continue;
        if(share && [NSStringFromClass(view.class) hasPrefix:@"RKMPandroidx.compose.ui.window.ComposeView"])compose=YES;
        if(share && HGAIsShareCell(view)) {
            [state.shareCells addObject:view];HGAApplyShareInk(state,view);
        }
        if(share)HGAApplySettingsPanelPart(state,view);
        if(speed)HGAApplySpeedPanelPart(state,view);
        if(comment && HGAIsCommentRow(view))HGAApplyCommentRow(state,view);
        if(comment && [view isKindOfClass:NSClassFromString(@"FQCShortVideoBottomToolBar")])
            HGAUpdateCommentBottomBar(view);
        if((comment || episodes) && [view isKindOfClass:objc_lookUpClass("FQReadingNavigationBar")]) {
            UIView *navBg=HGAViewGetter(view,"backgroundView",view);
            if(navBg) {
                if(convertsInk)HGAClearSheetBackground(state,navBg);
                else HGAClearSheetCover(state,navBg);
            }
        }
        if(comment && [view isKindOfClass:objc_lookUpClass("FQCShortVideoCommentTitleView")]) {
            UIView *curItem=HGAViewGetter(view,"currentItemView",view);
            UIView *othItem=HGAViewGetter(view,"otherItemView",view);
            if(curItem) {
                if(convertsInk)HGAClearSheetBackground(state,curItem);
                else HGAClearSheetCover(state,curItem);
            }
            if(othItem) {
                if(convertsInk)HGAClearSheetBackground(state,othItem);
                else HGAClearSheetCover(state,othItem);
            }
        }
        if(CGRectGetHeight(view.bounds)<16 || CGRectGetHeight(view.bounds)>CGRectGetHeight(surface.bounds)+2 ||
            CGRectGetWidth(view.bounds)<CGRectGetWidth(surface.bounds)*0.8)continue;
        if(comment && view.class==UIVisualEffectView.class &&
            [view.superview isKindOfClass:NSClassFromString(@"FQCShortVideoBottomToolBar")]) {
            UIVisualEffectView *backing=(id)view;
            if(backing.effect){[state.effects setObject:backing.effect forKey:backing];backing.effect=nil;}
            HGAClearSheetBackground(state,backing.contentView);
            // Preserve editor controls hosted by the effect's content view.
        }
        BOOL episodeBacking=episodes && ([view isKindOfClass:UIScrollView.class] ||
            [view isKindOfClass:UICollectionReusableView.class] ||
            [view isKindOfClass:objc_lookUpClass("FQReadingNavigationBar")] ||
            [view isKindOfClass:objc_lookUpClass("FQRJXCategoryTitleView")] ||
            [view isKindOfClass:objc_lookUpClass("FQRJXCategoryListContainerView")] ||
            [view isKindOfClass:objc_lookUpClass("SSShortVideoEpisodesViewHeaderView")] ||
            [view isKindOfClass:objc_lookUpClass("SSShortVideoEpisodesRelatedInfoView")] ||
            [view isKindOfClass:objc_lookUpClass("SSShortVideoEpisodePanelCollectView")]);
        BOOL commentContainer=comment && ([view isKindOfClass:UIScrollView.class] ||
            [NSStringFromClass(view.class) containsString:@"CategoryListContainerView"] ||
            [NSStringFromClass(view.class) containsString:@"CommentPanel"]);
        BOOL backing=episodeBacking || commentContainer || view.class==UIView.class || view.class==UITableView.class ||
            view.class==UICollectionView.class || HGAIsActionPanelSurface(view) ||
            (share && view.class==UITableViewCell.class) ||
            (speed && ([view isKindOfClass:UIScrollView.class] || [view isKindOfClass:UITableViewCell.class])) ||
            (comment && (HGAIsCommentSurface(view) ||
                [view isKindOfClass:NSClassFromString(@"FQReadingNavigationBar")] ||
                [view isKindOfClass:NSClassFromString(@"FQCShortVideoCommentCell")]));
        if(backing) {
            if((comment && convertsInk && HGAIsCommentSurface(view)) || (speed && convertsInk) ||
               (episodes && convertsInk && episodeBacking))
                HGAClearSheetBackground(state,view);
            else HGAClearSheetCover(state,view);
        }
    }
    if(convertsInk) {
        for(UILabel *label in state.labels.keyEnumerator.allObjects)
            if(![label isDescendantOfView:surface])HGARestoreSheetLabel(state,label);
        BOOL sheetDark=surface.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
            surface.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
        Class navBarCls=objc_lookUpClass("FQReadingNavigationBar");
        Class epHeaderCls=objc_lookUpClass("SSShortVideoEpisodesViewHeaderView");
        Class epRelatedCls=objc_lookUpClass("SSShortVideoEpisodesRelatedInfoView");
        Class epCollectCls=objc_lookUpClass("SSShortVideoEpisodePanelCollectView");
        for(UIView *view in views) {
            // The episode heading, synopsis and comment content labels use YYLabel, with the
            // same textColor and attributedText getter/setter ABIs as UILabel in this host.
            if(([view isKindOfClass:UILabel.class] || ((comment || episodes) && HGAIsCommentTextView(view))) && HGAVisible(view))
                HGAApplySheetLabel(state,(UILabel *)view);
            if(episodes && sheetDark && HGAVisible(view)) {
                if((navBarCls && [view isKindOfClass:navBarCls]) ||
                   (epHeaderCls && [view isKindOfClass:epHeaderCls])) {
                    [state.adaptiveInkViews addObject:view];
                    HGAApplyAdaptiveControlInk(view,UIUserInterfaceStyleDark,YES);
                }
                if([view isKindOfClass:UIImageView.class]) {
                    UIImageView *img=(UIImageView *)view;
                    CGFloat iw=CGRectGetWidth(img.bounds),ih=CGRectGetHeight(img.bounds);
                    if(img.image && iw>4.0 && ih>4.0 && iw<=28.0 && ih<=28.0) {
                        BOOL inNav=NO,inHeaderOrRelated=NO,inCollect=NO,inButton=NO;
                        for(UIView *p=img.superview;p && p!=surface;p=p.superview) {
                            if(epCollectCls && [p isKindOfClass:epCollectCls]){inCollect=YES;break;}
                            if([p isKindOfClass:UIButton.class])inButton=YES;
                            if(navBarCls && [p isKindOfClass:navBarCls]){inNav=YES;break;}
                            if((epHeaderCls && [p isKindOfClass:epHeaderCls]) ||
                               (epRelatedCls && [p isKindOfClass:epRelatedCls]))inHeaderOrRelated=YES;
                        }
                        BOOL isChevron=(iw<=18.0 && ih<=18.0);
                        if(!inCollect && (inNav || (inHeaderOrRelated && (inButton || isChevron)))) {
                            [state.shareCells addObject:img];
                            HGAApplyShareGlyph(img,img,nil,[UIColor.whiteColor colorWithAlphaComponent:inNav ? 0.92 : 0.72]);
                        }
                    }
                }
            }
        }
    }
    HGRecordCapability([@"appearance.panel.surface." stringByAppendingString:kind],
        @{@"module":@"appearance",@"state":compose ? @"partial" : @"installed",
          @"material":reduceTransparency ? @"solid" : renderStyle,
          @"reason":compose ? @"bounded glass behind the host Compose canvas; in-canvas paint and icons are controlled by the host renderer" :
            @"single bounded glass sheet behind native content and actions"});
}
static void HGAUpdateActionPanelSurface(UIView *view) {
    UIViewController *owner=HGAOwner(view);
    NSString *kind=HGAPanelKind(owner);
    HGAActionSheetState *state=objc_getAssociatedObject(owner.viewIfLoaded,&HGAActionSheetKey);
    BOOL inActionSheet=([kind isEqual:@"share"] || [kind isEqual:@"longpress"] || [kind isEqual:@"speed"]) &&
        HGAPanelWantsGlass(kind) && view.window && [view isDescendantOfView:state.surface];
    BOOL settingsPart=inActionSheet && ![kind isEqual:@"speed"] && HGAApplySettingsPanelPart(state,view);
    BOOL speedPart=inActionSheet && [kind isEqual:@"speed"] && HGAApplySpeedPanelPart(state,view);
    if(settingsPart && ([view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsSwitchOptionCell")] ||
       [view isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsOptionCell")])) {
        for(UIView *child in HGADescendants(view,64)) {
            if(child==view || child.hidden)continue;
            if([child isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsOptionView")] ||
               [child isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsSwitchOptionView")] ||
               [child isKindOfClass:objc_lookUpClass("FQVShortVideoSettingsSwitchOptionContainerView")])
                HGAApplySettingsPanelPart(state,child);
        }
    }
    if(inActionSheet && HGASheetUsesConvertedInk(state) && (settingsPart || speedPart || HGAIsShareCell(view)))
        for(UIView *child in HGADescendants(view,64))
            if([child isKindOfClass:UILabel.class] && HGAVisible(child))HGAApplySheetLabel(state,(UILabel *)child);
    if(HGAIsShareCell(view)) {
        if(inActionSheet) {
            [state.shareCells addObject:view];HGAApplyShareInk(state,view);
        }else HGARestoreShareInk(view);
        return;
    }
    if(settingsPart || speedPart)return;
    if([@[@"share",@"longpress",@"speed"] containsObject:kind] && owner.isViewLoaded) {
        if(!HGAControllers)HGAControllers=[NSHashTable weakObjectsHashTable];
        [HGAControllers addObject:owner];
        HGAApplyActionSheet(owner.view,kind);
    }
}
