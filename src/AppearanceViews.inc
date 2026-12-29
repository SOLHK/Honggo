// Scoped appearance operations. Values are restored only while they are still
// owned by Honggo; a later host/third-party update becomes the new baseline.
static BOOL HGAUsesNativeGlass(NSString *style) {
    return ([style isEqual:@"regular"] || [style isEqual:@"clear"] || [style isEqual:@"frosted"]) &&
        HGNativeGlassConfigured() && !UIAccessibilityIsReduceTransparencyEnabled();
}

@interface HGAAppearanceMaterial : UIVisualEffectView
@property(nonatomic,copy) NSString *style;
@property(nonatomic,copy) NSString *materialSignature;
@property(nonatomic) CGFloat overlayOpacity;
@property(nonatomic,strong) UIColor *overlayColor;
@property(nonatomic) BOOL interactiveGlass;
@property(nonatomic) BOOL localTouchFeedback;
@property(nonatomic) BOOL localPressed;
@property(nonatomic) BOOL untintedGlass;
@property(nonatomic) BOOL panelSurface;
@property(nonatomic) BOOL lightContourRim;
@property(nonatomic) CGFloat materialCornerRadius;
@property(nonatomic,strong) CALayer *gaussianBackdrop;
@property(nonatomic,strong) CAShapeLayer *contourRimLayer;
@property(nonatomic,strong) CAShapeLayer *contourShadowClipLayer;
@property(nonatomic,strong) CAGradientLayer *glassDomeLayer;
@property(nonatomic,strong) CAShapeLayer *glassDomeMaskLayer;
@property(nonatomic,strong) CAGradientLayer *glassSpecularLayer;
@property(nonatomic,strong) CAShapeLayer *glassSpecularMaskLayer;
@property(nonatomic,strong) CAGradientLayer *glassMeniscusLayer;
@property(nonatomic,strong) CAShapeLayer *glassMeniscusMaskLayer;
@property(nonatomic,weak) UIView *flexTouchHost;
@property(nonatomic,weak) UIView *trackedFlexHost;
@property(nonatomic,copy) NSSet<UIGestureRecognizer *> *ownedFlexRecognizers;
- (void)requestMaterialRefresh;
- (void)restoreOwnedFlexRecognizers;
- (void)setLocalPressed:(BOOL)pressed animated:(BOOL)animated;
@end
static NSHashTable<HGAAppearanceMaterial *> *HGASharedFlexMaterials;
static NSHashTable<HGAAppearanceMaterial *> *HGALocalTouchMaterials;
// Only the backing pixels enter this filter. Comment text, avatars and the
// composer stay in the ordinary view hierarchy above the material.
static CALayer *HGACreateGaussianBackdrop(void) {
    Class backdropType=objc_lookUpClass("CABackdropLayer");
    Class filterType=objc_lookUpClass("CAFilter");
    SEL factory=sel_registerName("filterWithType:");
    Method method=class_getClassMethod(filterType,factory);
    if (![backdropType isSubclassOfClass:CALayer.class] || !method ||
        strcmp(method_getTypeEncoding(method),"@24@0:8@16")) return nil;
    id gaussian=((id (*)(id,SEL,id))objc_msgSend)(filterType,factory,@"gaussianBlur");
    if (!gaussian) return nil;
    [gaussian setValue:@16 forKey:@"inputRadius"];
    CALayer *backdrop=[backdropType layer];
    backdrop.filters=@[gaussian];
    return backdrop;
}

static BOOL HGAHostExplicitDarkMode(UIView *view,BOOL *isDark) {
    static Protocol *adapter;
    static Class centerCls;
    static SEL defaultCenterSel,getServiceSel,isDarkModeSel;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        defaultCenterSel=sel_registerName("defaultCenter");
        getServiceSel=sel_registerName("getProtocolService:");
        isDarkModeSel=sel_registerName("isCurrentDarkMode");
    });
    if(!adapter)adapter=objc_getProtocol("SSAdaptiveUIColorProtocol");
    if(!centerCls)centerCls=objc_lookUpClass("HTSServiceCenter");
    id center=nil;
    if(adapter && centerCls) {
        static _Thread_local const void *verifiedCenterMeta;
        static _Thread_local BOOL centerMetaValid;
        Class meta=object_getClass(centerCls);
        const void *metaPtr=(__bridge const void *)meta;
        if(metaPtr!=verifiedCenterMeta) {
            Method cm=class_getInstanceMethod(meta,defaultCenterSel);
            centerMetaValid=(cm && !strcmp(method_getTypeEncoding(cm),"@16@0:8"));
            verifiedCenterMeta=metaPtr;
        }
        if(centerMetaValid)center=((id (*)(id,SEL))objc_msgSend)(centerCls,defaultCenterSel);
    }
    id themeManager=nil;
    if(center) {
        static _Thread_local const void *verifiedServiceCls;
        static _Thread_local BOOL serviceClsValid;
        Class cCls=object_getClass(center);
        const void *cClsPtr=(__bridge const void *)cCls;
        if(cClsPtr!=verifiedServiceCls) {
            Method sm=class_getInstanceMethod(cCls,getServiceSel);
            serviceClsValid=(sm && !strcmp(method_getTypeEncoding(sm),"@24@0:8@16"));
            verifiedServiceCls=cClsPtr;
        }
        if(serviceClsValid)themeManager=((id (*)(id,SEL,Protocol *))objc_msgSend)(center,getServiceSel,adapter);
    }
    if(themeManager) {
        static _Thread_local const void *verifiedThemeCls;
        static _Thread_local int themeDarkKind; // 0=invalid, 1=BOOL, 2=signed char
        Class tCls=object_getClass(themeManager);
        const void *tClsPtr=(__bridge const void *)tCls;
        if(tClsPtr!=verifiedThemeCls) {
            Method dm=class_getInstanceMethod(tCls,isDarkModeSel);
            const char *enc=dm ? method_getTypeEncoding(dm) : NULL;
            themeDarkKind=!enc ? 0 : (!strcmp(enc,"B16@0:8") ? 1 : (!strcmp(enc,"c16@0:8") ? 2 : 0));
            verifiedThemeCls=tClsPtr;
        }
        if(themeDarkKind) {
            BOOL dark=(themeDarkKind==2) ?
                (((signed char (*)(id,SEL))objc_msgSend)(themeManager,isDarkModeSel)!=0) :
                ((BOOL (*)(id,SEL))objc_msgSend)(themeManager,isDarkModeSel);
            if(isDark)*isDark=dark;
            return YES;
        }
    }
    UIWindow *window=view.window;
    BOOL dark=NO;
    if(window && HGABoolGetter(window,@"isDark",&dark)) {
        if(isDark)*isDark=dark;
        return YES;
    }
    return NO;
}

static UIUserInterfaceStyle HGAAdaptivePageStyle(UIViewController *controller,UIView *bar) {
    // Catalogue, profile and modal sheets follow the host's Day/Night theme.
    BOOL dark=NO;
    if(HGAHostExplicitDarkMode(bar ?: controller.viewIfLoaded,&dark))
        return dark ? UIUserInterfaceStyleDark : UIUserInterfaceStyleLight;
    UIUserInterfaceStyle appStyle=controller.viewIfLoaded.traitCollection.userInterfaceStyle;
    if(appStyle==UIUserInterfaceStyleUnspecified)appStyle=bar.window.traitCollection.userInterfaceStyle;
    return appStyle!=UIUserInterfaceStyleUnspecified ? appStyle : bar.traitCollection.userInterfaceStyle;
}

@implementation HGAAppearanceMaterial {
    uint64_t _materialKey;
    CGRect _lastRimBounds;
    CGFloat _lastRimRadius;
    BOOL _lastRimClips;
    BOOL _lastRimNative;
}
- (void)setMaterialSignature:(NSString *)materialSignature {
    _materialSignature=[materialSignature copy];
    if(!materialSignature)_materialKey=0;
}
- (void)restoreOwnedFlexRecognizers {
    for(UIGestureRecognizer *gr in self.ownedFlexRecognizers) {
        if(!gr.enabled)gr.enabled=YES;
    }
    self.ownedFlexRecognizers=nil;
    self.trackedFlexHost=nil;
}
- (void)setFlexTouchHost:(UIView *)flexTouchHost {
    if(_flexTouchHost==flexTouchHost)return;
    [self restoreOwnedFlexRecognizers];
    _flexTouchHost=flexTouchHost;
    if(self.effect) {
        self.effect=nil;
        self.materialSignature=nil;
    }
    [self setNeedsLayout];
}
- (void)setLocalTouchFeedback:(BOOL)localTouchFeedback {
    if(_localTouchFeedback==localTouchFeedback)return;
    _localTouchFeedback=localTouchFeedback;
    if(localTouchFeedback) {
        if(!HGALocalTouchMaterials)HGALocalTouchMaterials=[NSHashTable weakObjectsHashTable];
        [HGALocalTouchMaterials addObject:self];
    } else {
        [HGALocalTouchMaterials removeObject:self];
        [self setLocalPressed:NO animated:NO];
    }
}
- (void)setLocalPressed:(BOOL)pressed animated:(BOOL)animated {
    if(_localPressed==pressed)return;
    _localPressed=pressed;
    CGAffineTransform next=pressed ? CGAffineTransformMakeScale(1.08,1.08) : CGAffineTransformIdentity;
    if(!animated || !self.window) {
        self.transform=next;
        return;
    }
    if(pressed) {
        [UIView animateWithDuration:0.09 delay:0
            options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction|UIViewAnimationOptionCurveEaseOut
            animations:^{ self.transform=next; } completion:nil];
    } else {
        [UIView animateWithDuration:0.24 delay:0 usingSpringWithDamping:0.78 initialSpringVelocity:0.4
            options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction
            animations:^{ self.transform=next; } completion:nil];
    }
}
- (BOOL)usesSharedFlexTouchHost:(UIView *)host {
    if(!host || host==self || !self.window || host.window!=self.window)return NO;
    if(host!=self.superview)return YES;
    return CGRectGetWidth(host.bounds)>CGRectGetWidth(self.bounds)+12.0 ||
        CGRectGetHeight(host.bounds)>CGRectGetHeight(self.bounds)+12.0;
}
- (UIView *)_flexInteractionGestureView {
    UIView *host=self.flexTouchHost;
    if(host.window && host.window==self.window && host.userInteractionEnabled)return host;
    IMP inherited=class_getMethodImplementation(UIVisualEffectView.class,_cmd);
    return ((UIView *(*)(id,SEL))inherited)(self,_cmd);
}
- (void)setMaterialCornerRadius:(CGFloat)radius {
    if(fabs(_materialCornerRadius-radius)<0.001)return;
    _materialCornerRadius=radius;
    [self setNeedsLayout];
}
- (void)setUntintedGlass:(BOOL)untintedGlass {
    if(_untintedGlass==untintedGlass)return;
    _untintedGlass=untintedGlass;self.materialSignature=nil;[self setNeedsLayout];
}
- (void)setPanelSurface:(BOOL)panelSurface {
    if(_panelSurface==panelSurface)return;
    _panelSurface=panelSurface;self.materialSignature=nil;[self setNeedsLayout];
}
- (void)setLightContourRim:(BOOL)lightContourRim {
    if(_lightContourRim==lightContourRim)return;
    _lightContourRim=lightContourRim;self.materialSignature=nil;[self setNeedsLayout];
}
- (void)setOverlayColor:(UIColor *)color {
    if(_overlayColor==color || [_overlayColor isEqual:color])return;
    _overlayColor=color;self.materialSignature=nil;[self setNeedsLayout];
}
- (void)willMoveToWindow:(UIWindow *)window {
    // A live glass effect must never be carried into a detached scene. Its
    // replacement is created only after attachment with final, nonzero bounds.
    if(window!=self.window){
        [self restoreOwnedFlexRecognizers];
        [self setLocalPressed:NO animated:NO];
        [self.gaussianBackdrop removeFromSuperlayer];
        self.gaussianBackdrop=nil;
        self.effect=nil;self.materialSignature=nil;
    }
    [super willMoveToWindow:window];
}
- (void)didMoveToWindow {
    [super didMoveToWindow];
    if(self.window)[self setNeedsLayout];
}
- (uint64_t)currentMaterialKey {
    uint64_t styleBits=1;
    NSString *s=self.style;
    if([s isEqual:@"regular"])styleBits=2;
    else if([s isEqual:@"clear"])styleBits=3;
    else if([s isEqual:@"blur"])styleBits=4;
    else if([s isEqual:@"gaussian"])styleBits=5;
    else if([s isEqual:@"solid"])styleBits=6;
    else if([s isEqual:@"frosted"])styleBits=7;
    else if(s.length)styleBits=8u ^ ((s.hash & 0xFFFFu) << 3);
    uint64_t opacityBits=(uint64_t)((NSInteger)llround(MAX(0.0,MIN(4.0,self.overlayOpacity))*1000.0) & 0xFFFF);
    uint64_t effectiveStyle=(uint64_t)(((self.overrideUserInterfaceStyle!=UIUserInterfaceStyleUnspecified ?
        self.overrideUserInterfaceStyle : self.traitCollection.userInterfaceStyle) + 1) & 0xF);
    return (1ULL << 63) | (styleBits << 28) | (opacityBits << 12) | (effectiveStyle << 8) |
        ((self.lightContourRim ? 1ULL : 0ULL) << 5) |
        ((self.panelSurface ? 1ULL : 0ULL) << 4) |
        ((HGNativeGlassConfigured() ? 1ULL : 0ULL) << 3) |
        ((self.interactiveGlass ? 1ULL : 0ULL) << 2) |
        ((UIAccessibilityIsReduceTransparencyEnabled() ? 1ULL : 0ULL) << 1) |
        (self.untintedGlass ? 1ULL : 0ULL);
}
- (NSString *)currentMaterialSignature {
    NSInteger effectiveStyle=(NSInteger)(self.overrideUserInterfaceStyle!=UIUserInterfaceStyleUnspecified ?
        self.overrideUserInterfaceStyle : self.traitCollection.userInterfaceStyle);
    return [NSString stringWithFormat:@"%@/%d/%d/%ld/%d/%.3f/%d/%d/%d",self.style,
        HGNativeGlassConfigured(),self.interactiveGlass,(long)effectiveStyle,
        UIAccessibilityIsReduceTransparencyEnabled(),self.overlayOpacity,self.untintedGlass,self.panelSurface,self.lightContourRim];
}
- (void)requestMaterialRefresh {
    if(!_materialSignature || [self currentMaterialKey]!=_materialKey)[self setNeedsLayout];
}
- (void)captureFlexRecognizersOnHost:(UIView *)gestureHost before:(NSSet<UIGestureRecognizer *> *)beforeGRs {
    if(!gestureHost || !self.effect)return;
    NSMutableSet<UIGestureRecognizer *> *added=[NSMutableSet set];
    for(UIGestureRecognizer *gr in gestureHost.gestureRecognizers) {
        if(![beforeGRs containsObject:gr])[added addObject:gr];
    }
    if(added.count) {
        if(self.ownedFlexRecognizers.count && self.trackedFlexHost==gestureHost)
            [added unionSet:self.ownedFlexRecognizers];
        self.ownedFlexRecognizers=added;
        self.trackedFlexHost=gestureHost;
        if(!HGASharedFlexMaterials)HGASharedFlexMaterials=[NSHashTable weakObjectsHashTable];
        [HGASharedFlexMaterials addObject:self];
    }
}
- (void)layoutSubviews {
    UIView *preHost=self.interactiveGlass ? [self _flexInteractionGestureView] : nil;
    BOOL preShared=[self usesSharedFlexTouchHost:preHost] && self.effect!=nil;
    NSSet<UIGestureRecognizer *> *preGRs=preShared ?
        [NSSet setWithArray:preHost.gestureRecognizers ?: @[]] : nil;
    [super layoutSubviews];
    if(preShared)[self captureFlexRecognizersOnHost:preHost before:preGRs];
    if(!self.window || CGRectIsEmpty(self.bounds))return;
    BOOL native=self.untintedGlass && HGAUsesNativeGlass(self.style);
    if (@available(iOS 26.0,*)) {
        if(self.untintedGlass) {
            CGFloat radius=self.materialCornerRadius;
            UICornerConfiguration *corners=nil;
            if(native)corners=radius<=0 || radius>=MIN(self.bounds.size.width,self.bounds.size.height)*0.5-0.5 ?
                UICornerConfiguration.capsuleConfiguration :
                [UICornerConfiguration configurationWithUniformRadius:[UICornerRadius fixedRadius:radius]];
            if(corners && ![self.cornerConfiguration isEqual:corners])
                self.cornerConfiguration=corners;
            if(self.clipsToBounds==native)self.clipsToBounds=!native;
        }
    }
    if (self.gaussianBackdrop && !CGRectEqualToRect(self.gaussianBackdrop.frame,self.bounds))
        self.gaussianBackdrop.frame=self.bounds;
    UIUserInterfaceStyle effectiveRimStyle=self.overrideUserInterfaceStyle!=UIUserInterfaceStyleUnspecified ?
        self.overrideUserInterfaceStyle : self.traitCollection.userInterfaceStyle;
    // On iOS 26+ native Liquid Glass (UIGlassEffect), light page controls promote
    // UIGlassEffectStyleClear -> UIGlassEffectStyleRegular directly so UIKit's native
    // Solarium compositor renders authentic 360° dispersion, specular meniscus, and
    // elevation without artificial CoreAnimation gradient layers covering the glass.
    BOOL wantsRim=!native && self.lightContourRim && effectiveRimStyle!=UIUserInterfaceStyleDark &&
        !UIAccessibilityIsReduceTransparencyEnabled();
    if(wantsRim) {
        BOOL created=!self.contourRimLayer || !self.glassDomeLayer ||
            !self.glassSpecularLayer || !self.glassMeniscusLayer;
        if(!self.contourRimLayer) {
            self.contourRimLayer=[CAShapeLayer layer];
            self.contourRimLayer.zPosition=-16;
            self.contourShadowClipLayer=[CAShapeLayer layer];
            self.contourShadowClipLayer.fillRule=kCAFillRuleEvenOdd;
            _lastRimBounds=CGRectNull;
        }
        if(!self.glassDomeLayer) {
            self.glassDomeLayer=[CAGradientLayer layer];
            self.glassDomeLayer.zPosition=997;
            self.glassDomeLayer.startPoint=CGPointMake(0.32,0.0);
            self.glassDomeLayer.endPoint=CGPointMake(0.68,1.0);
            self.glassDomeLayer.colors=@[
                (id)[UIColor colorWithWhite:1.0 alpha:0.42].CGColor,
                (id)[UIColor colorWithRed:0.886 green:0.925 blue:0.973 alpha:0.18].CGColor,
                (id)[UIColor colorWithRed:0.776 green:0.835 blue:0.910 alpha:0.24].CGColor,
                (id)[UIColor colorWithRed:0.729 green:0.800 blue:0.886 alpha:0.27].CGColor,
                (id)[UIColor colorWithRed:0.961 green:0.984 blue:1.000 alpha:0.36].CGColor
            ];
            self.glassDomeLayer.locations=@[@0.0,@0.24,@0.54,@0.80,@1.0];
            self.glassDomeMaskLayer=[CAShapeLayer layer];
            self.glassDomeLayer.mask=self.glassDomeMaskLayer;
        }
        if(!self.glassSpecularLayer) {
            self.glassSpecularLayer=[CAGradientLayer layer];
            self.glassSpecularLayer.zPosition=998;
            self.glassSpecularLayer.startPoint=CGPointMake(0.25,0.0);
            self.glassSpecularLayer.endPoint=CGPointMake(0.75,1.0);
            self.glassSpecularLayer.colors=@[
                (id)[UIColor colorWithWhite:1.0 alpha:0.98].CGColor,
                (id)[UIColor colorWithWhite:1.0 alpha:0.78].CGColor,
                (id)[UIColor colorWithWhite:1.0 alpha:0.35].CGColor,
                (id)[UIColor colorWithWhite:1.0 alpha:0.88].CGColor,
                (id)[UIColor colorWithWhite:1.0 alpha:0.95].CGColor
            ];
            self.glassSpecularLayer.locations=@[@0.0,@0.32,@0.56,@0.84,@1.0];
            self.glassSpecularMaskLayer=[CAShapeLayer layer];
            self.glassSpecularMaskLayer.fillRule=kCAFillRuleEvenOdd;
            self.glassSpecularLayer.mask=self.glassSpecularMaskLayer;
        }
        if(!self.glassMeniscusLayer) {
            self.glassMeniscusLayer=[CAGradientLayer layer];
            self.glassMeniscusLayer.zPosition=999;
            self.glassMeniscusLayer.startPoint=CGPointMake(0.15,0.0);
            self.glassMeniscusLayer.endPoint=CGPointMake(0.85,1.0);
            self.glassMeniscusLayer.colors=@[
                (id)[UIColor colorWithRed:0.588 green:0.753 blue:0.871 alpha:0.36].CGColor,
                (id)[UIColor colorWithRed:0.635 green:0.706 blue:0.800 alpha:0.28].CGColor,
                (id)[UIColor colorWithRed:0.580 green:0.659 blue:0.769 alpha:0.32].CGColor,
                (id)[UIColor colorWithRed:0.518 green:0.612 blue:0.753 alpha:0.42].CGColor
            ];
            self.glassMeniscusLayer.locations=@[@0.0,@0.38,@0.72,@1.0];
            self.glassMeniscusMaskLayer=[CAShapeLayer layer];
            self.glassMeniscusMaskLayer.fillRule=kCAFillRuleEvenOdd;
            self.glassMeniscusLayer.mask=self.glassMeniscusMaskLayer;
        }
        if(self.contourRimLayer.superlayer!=self.layer)
            [self.layer insertSublayer:self.contourRimLayer atIndex:0];
        if(self.glassDomeLayer.superlayer!=self.layer)
            [self.layer addSublayer:self.glassDomeLayer];
        if(self.glassSpecularLayer.superlayer!=self.layer)
            [self.layer addSublayer:self.glassSpecularLayer];
        if(self.glassMeniscusLayer.superlayer!=self.layer)
            [self.layer addSublayer:self.glassMeniscusLayer];
        CGRect rimBounds=self.bounds;
        CGFloat minDim=MIN(rimBounds.size.width,rimBounds.size.height);
        CGFloat rimRadius=self.materialCornerRadius>0 ?
            MIN(self.materialCornerRadius,minDim*0.5) : minDim*0.5;
        if(created || !CGRectEqualToRect(_lastRimBounds,rimBounds) ||
           fabs(_lastRimRadius-rimRadius)>0.01 || _lastRimClips!=self.clipsToBounds ||
           _lastRimNative!=native) {
            _lastRimBounds=rimBounds;
            _lastRimRadius=rimRadius;
            _lastRimClips=self.clipsToBounds;
            _lastRimNative=native;
            // Render colorless 3D Liquid Glass crystal optics on #FFFFFF light pages:
            // (1) an outer-masked compact cool floating contact shadow without muddy spill,
            // (2) a low-alpha S-curve refractive glass volume so #FFFFFF highlights have
            //     real luminance contrast while colorful scrolling content refracts through,
            // (3) an asymmetric curved #FFFFFF Fresnel inner specular crest + bottom caustic,
            // (4) a 0.72pt micro-prismatic crystal dispersion contour closing top/bottom edges.
            const CGFloat shadowPad=14.0;
            CGRect clipFrame=CGRectInset(rimBounds,-shadowPad,-shadowPad);
            CGRect clipBounds=CGRectMake(0.0,0.0,CGRectGetWidth(clipFrame),CGRectGetHeight(clipFrame));
            CGRect cutoutRect=CGRectMake(shadowPad,shadowPad,CGRectGetWidth(rimBounds),CGRectGetHeight(rimBounds));
            UIBezierPath *capsulePath=[UIBezierPath bezierPathWithRoundedRect:rimBounds cornerRadius:rimRadius];
            UIBezierPath *outerShadowClip=[UIBezierPath bezierPathWithRect:clipBounds];
            [outerShadowClip appendPath:[UIBezierPath bezierPathWithRoundedRect:cutoutRect cornerRadius:rimRadius]];
            outerShadowClip.usesEvenOddFillRule=YES;

            CGFloat specOuterInset=MIN(0.65,minDim*0.08);
            CGRect specOuterRect=CGRectInset(rimBounds,specOuterInset,specOuterInset);
            CGFloat specOuterRadius=MAX(0.0,rimRadius-specOuterInset);
            CGFloat specSideInset=MIN(2.15,minDim*0.24);
            CGFloat specTopInset=MIN(3.55,minDim*0.32);
            CGFloat specBottomInset=MIN(2.10,minDim*0.24);
            CGRect specInnerRect=CGRectMake(rimBounds.origin.x+specSideInset,
                rimBounds.origin.y+specTopInset,
                MAX(1.0,rimBounds.size.width-specSideInset*2.0),
                MAX(1.0,rimBounds.size.height-specTopInset-specBottomInset));
            CGFloat specInnerRadius=MIN(MAX(0.0,rimRadius-specSideInset),
                MIN(specInnerRect.size.width,specInnerRect.size.height)*0.5);
            UIBezierPath *specularRing=[UIBezierPath bezierPathWithRoundedRect:specOuterRect cornerRadius:specOuterRadius];
            [specularRing appendPath:[UIBezierPath bezierPathWithRoundedRect:specInnerRect cornerRadius:specInnerRadius]];
            specularRing.usesEvenOddFillRule=YES;

            CGFloat ringWidth=MIN(0.72,minDim*0.14);
            CGRect innerRect=CGRectInset(rimBounds,ringWidth,ringWidth);
            CGFloat innerRadius=MAX(0.0,rimRadius-ringWidth);
            UIBezierPath *meniscusRing=[UIBezierPath bezierPathWithRoundedRect:rimBounds cornerRadius:rimRadius];
            [meniscusRing appendPath:[UIBezierPath bezierPathWithRoundedRect:innerRect cornerRadius:innerRadius]];
            meniscusRing.usesEvenOddFillRule=YES;
            [CATransaction begin];[CATransaction setDisableActions:YES];
            self.contourRimLayer.frame=rimBounds;
            self.contourRimLayer.path=capsulePath.CGPath;
            self.contourRimLayer.lineWidth=0.0;
            self.contourRimLayer.strokeColor=NULL;
            self.contourRimLayer.fillColor=(native ? UIColor.clearColor : [UIColor colorWithWhite:1.0 alpha:0.16]).CGColor;
            self.contourRimLayer.shadowColor=[UIColor colorWithRed:0.07 green:0.13 blue:0.24 alpha:1.0].CGColor;
            self.contourRimLayer.shadowOpacity=self.clipsToBounds ? 0.0f : (native ? 0.105f : 0.115f);
            self.contourRimLayer.shadowRadius=native ? 2.6 : 3.0;
            self.contourRimLayer.shadowOffset=CGSizeMake(0.0,native ? 1.35 : 1.5);
            self.contourRimLayer.shadowPath=capsulePath.CGPath;
            self.contourShadowClipLayer.fillColor=UIColor.blackColor.CGColor;
            self.contourShadowClipLayer.frame=clipFrame;
            self.contourShadowClipLayer.path=outerShadowClip.CGPath;
            self.contourRimLayer.mask=self.clipsToBounds ? nil : self.contourShadowClipLayer;
            self.contourRimLayer.hidden=NO;
            self.glassDomeLayer.frame=rimBounds;
            self.glassDomeMaskLayer.frame=rimBounds;
            self.glassDomeMaskLayer.path=capsulePath.CGPath;
            self.glassDomeLayer.hidden=NO;
            self.glassSpecularLayer.frame=rimBounds;
            self.glassSpecularMaskLayer.frame=rimBounds;
            self.glassSpecularMaskLayer.path=specularRing.CGPath;
            self.glassSpecularLayer.hidden=NO;
            self.glassMeniscusLayer.frame=rimBounds;
            self.glassMeniscusMaskLayer.frame=rimBounds;
            self.glassMeniscusMaskLayer.path=meniscusRing.CGPath;
            self.glassMeniscusLayer.hidden=NO;
            [CATransaction commit];
        }
    } else if(self.contourRimLayer || self.glassDomeLayer ||
              self.glassSpecularLayer || self.glassMeniscusLayer) {
        [self.contourRimLayer removeFromSuperlayer];
        self.contourRimLayer=nil;
        self.contourShadowClipLayer=nil;
        [self.glassDomeLayer removeFromSuperlayer];
        self.glassDomeLayer=nil;
        self.glassDomeMaskLayer=nil;
        [self.glassSpecularLayer removeFromSuperlayer];
        self.glassSpecularLayer=nil;
        self.glassSpecularMaskLayer=nil;
        [self.glassMeniscusLayer removeFromSuperlayer];
        self.glassMeniscusLayer=nil;
        self.glassMeniscusMaskLayer=nil;
        _lastRimBounds=CGRectNull;
    }
    uint64_t key=[self currentMaterialKey];
    if(_materialSignature && key==_materialKey)return;
    _materialKey=key;
    _materialSignature=[[self currentMaterialSignature] copy];
    BOOL gaussian=[self.style isEqual:@"gaussian"] && !UIAccessibilityIsReduceTransparencyEnabled();
    if (gaussian && !self.gaussianBackdrop) {
        self.gaussianBackdrop=HGACreateGaussianBackdrop();
        if (self.gaussianBackdrop) {
            self.effect=nil;
            self.gaussianBackdrop.frame=self.bounds;
            [self.layer insertSublayer:self.gaussianBackdrop atIndex:0];
        }
    } else if (!gaussian && self.gaussianBackdrop) {
        [self.gaussianBackdrop removeFromSuperlayer];
        self.gaussianBackdrop=nil;
    }
    NSString *effectiveEffectStyle=gaussian ? @"blur" :
        ((native && self.lightContourRim && effectiveRimStyle!=UIUserInterfaceStyleDark && [self.style isEqual:@"clear"]) ?
         @"regular" : self.style);
    UIVisualEffect *effect=self.gaussianBackdrop ? nil : HGAppearanceMaterial(effectiveEffectStyle);
    UIColor *color=native ? UIColor.clearColor : self.overlayColor ?: [UIColor.secondarySystemBackgroundColor colorWithAlphaComponent:
        effect ? self.overlayOpacity : 1];
    if(@available(iOS 26.0,*)) {
        if([effect isKindOfClass:UIGlassEffect.class]) {
            UIGlassEffect *glassEffect=(UIGlassEffect *)effect;
            if(self.interactiveGlass)glassEffect.interactive=YES;
            if([self.style isEqual:@"frosted"]) {
                BOOL dark=(self.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
                    (self.overrideUserInterfaceStyle==UIUserInterfaceStyleUnspecified &&
                     self.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark));
                glassEffect.tintColor=[UIColor colorWithWhite:(dark ? 0.78 : 1.0) alpha:(dark ? 0.22 : 0.30)];
            } else if(self.panelSurface && [self.style isEqual:@"regular"]) {
                BOOL dark=(self.overrideUserInterfaceStyle==UIUserInterfaceStyleDark ||
                    (self.overrideUserInterfaceStyle==UIUserInterfaceStyleUnspecified &&
                     self.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark));
                glassEffect.tintColor=[UIColor colorWithWhite:(dark ? 0.14 : 0.96) alpha:(dark ? 0.28 : 0.34)];
            }
        }
    }
    [self restoreOwnedFlexRecognizers];
    UIView *gestureHost=self.interactiveGlass ? [self _flexInteractionGestureView] : nil;
    BOOL sharedHost=[self usesSharedFlexTouchHost:gestureHost];
    NSSet<UIGestureRecognizer *> *beforeGRs=sharedHost ?
        [NSSet setWithArray:gestureHost.gestureRecognizers ?: @[]] : nil;
    self.effect=effect;
    if(sharedHost && effect) {
        // UIKit attaches UIGlassEffect's interactive flex recognizer to
        // _flexInteractionGestureView during UIVisualEffectView's layout pass.
        [super layoutSubviews];
        [self captureFlexRecognizersOnHost:gestureHost before:beforeGRs];
    }
    if(![self.contentView.backgroundColor isEqual:color])self.contentView.backgroundColor=color;
}
@end

static void HGAGateSharedFlexGlassTouches(UIWindow *win,UIEvent *event,BOOL afterSend) {
    if(!win || (!HGASharedFlexMaterials.count && !HGALocalTouchMaterials.count))return;
    if(afterSend) {
        BOOL anyGatedOrPressed=NO;
        for(HGAAppearanceMaterial *mat in HGALocalTouchMaterials) {
            if(mat.window==win && mat.localPressed){anyGatedOrPressed=YES;break;}
        }
        if(!anyGatedOrPressed) {
            for(HGAAppearanceMaterial *mat in HGASharedFlexMaterials) {
                if(mat.window!=win)continue;
                for(UIGestureRecognizer *gr in mat.ownedFlexRecognizers) {
                    if(!gr.enabled){anyGatedOrPressed=YES;break;}
                }
                if(anyGatedOrPressed)break;
            }
        }
        if(!anyGatedOrPressed)return;
        NSSet<UITouch *> *touches=[event touchesForWindow:win];
        BOOL anyActive=NO;
        for(UITouch *t in touches) {
            UITouchPhase ph=t.phase;
            if(ph==UITouchPhaseBegan || ph==UITouchPhaseMoved || ph==UITouchPhaseStationary){anyActive=YES;break;}
        }
        if(!anyActive) {
            for(HGAAppearanceMaterial *mat in HGASharedFlexMaterials.allObjects) {
                if(mat.window!=win)continue;
                for(UIGestureRecognizer *gr in mat.ownedFlexRecognizers)
                    if(!gr.enabled)gr.enabled=YES;
            }
            for(HGAAppearanceMaterial *mat in HGALocalTouchMaterials.allObjects) {
                if(mat.window==win && mat.localPressed)[mat setLocalPressed:NO animated:YES];
            }
        } else if(HGALocalTouchMaterials.count) {
            for(HGAAppearanceMaterial *mat in HGALocalTouchMaterials.allObjects) {
                if(mat.window!=win || !mat.localPressed)continue;
                BOOL inside=NO;
                for(UITouch *t in touches) {
                    UITouchPhase ph=t.phase;
                    if(ph!=UITouchPhaseBegan && ph!=UITouchPhaseMoved && ph!=UITouchPhaseStationary)continue;
                    if(CGRectContainsPoint(CGRectInset(mat.bounds,-10.0,-10.0),[t locationInView:mat])){inside=YES;break;}
                }
                if(!inside)[mat setLocalPressed:NO animated:YES];
            }
        }
        return;
    }
    NSSet<UITouch *> *touches=[event touchesForWindow:win];
    NSMutableArray<UITouch *> *began=nil;
    for(UITouch *t in touches) {
        if(t.phase==UITouchPhaseBegan) {
            if(!began)began=[NSMutableArray arrayWithCapacity:touches.count];
            [began addObject:t];
        }
    }
    if(!began.count)return;

    if(HGALocalTouchMaterials.count) {
        NSMutableArray<HGAAppearanceMaterial *> *localCandidates=[NSMutableArray array];
        for(HGAAppearanceMaterial *mat in HGALocalTouchMaterials.allObjects) {
            if(mat.localTouchFeedback && mat.window==win && HGAVisible(mat))
                [localCandidates addObject:mat];
        }
        if(localCandidates.count) {
            NSMutableSet<HGAAppearanceMaterial *> *localHits=[NSMutableSet set];
            for(UITouch *t in began) {
                CGPoint ptWin=[t locationInView:win];
                UIView *hitView=t.view;
                HGAAppearanceMaterial *winner=nil;
                CGFloat bestDist=CGFLOAT_MAX;
                for(HGAAppearanceMaterial *mat in localCandidates) {
                    if([hitView isKindOfClass:UIControl.class] &&
                       ![mat isDescendantOfView:hitView] && ![hitView isDescendantOfView:mat.superview])continue;
                    CGPoint local=[t locationInView:mat];
                    if(!CGRectContainsPoint(mat.bounds,local))continue;
                    CGPoint centerWin=[mat convertPoint:CGPointMake(CGRectGetMidX(mat.bounds),CGRectGetMidY(mat.bounds)) toView:win];
                    CGFloat dx=ptWin.x-centerWin.x,dy=ptWin.y-centerWin.y;
                    CGFloat distSq=dx*dx+dy*dy;
                    if(distSq<bestDist){bestDist=distSq;winner=mat;}
                }
                if(winner)[localHits addObject:winner];
            }
            for(HGAAppearanceMaterial *mat in localCandidates)
                [mat setLocalPressed:[localHits containsObject:mat] animated:YES];
        }
    }

    if(!HGASharedFlexMaterials.count)return;
    NSMutableArray<HGAAppearanceMaterial *> *candidates=[NSMutableArray array];
    for(HGAAppearanceMaterial *mat in HGASharedFlexMaterials.allObjects) {
        if(mat.window==win && mat.ownedFlexRecognizers.count && HGAVisible(mat))
            [candidates addObject:mat];
    }
    if(!candidates.count)return;

    NSMutableSet<HGAAppearanceMaterial *> *hitSet=[NSMutableSet set];
    for(UITouch *t in began) {
        CGPoint ptWin=[t locationInView:win];
        UIView *hitView=t.view;
        NSMapTable<UIView *,HGAAppearanceMaterial *> *bestByHost=[NSMapTable weakToWeakObjectsMapTable];
        NSMapTable<UIView *,NSNumber *> *bestDistByHost=[NSMapTable weakToStrongObjectsMapTable];
        for(HGAAppearanceMaterial *mat in candidates) {
            UIView *host=mat.trackedFlexHost ?: mat.flexTouchHost;
            if(!host)continue;
            // If an explicit sibling UIControl (e.g. replacement Mine menu button)
            // received the touch directly and is unrelated to this material, skip it.
            if([hitView isKindOfClass:UIControl.class] && hitView!=host &&
               ![mat isDescendantOfView:hitView] && ![hitView isDescendantOfView:mat.superview])continue;
            CGPoint centerWin=[mat convertPoint:CGPointMake(CGRectGetMidX(mat.bounds),CGRectGetMidY(mat.bounds)) toView:win];
            CGFloat hitInset=-3.0;
            for(HGAAppearanceMaterial *other in candidates) {
                if(other==mat)continue;
                UIView *otherHost=other.trackedFlexHost ?: other.flexTouchHost;
                if(otherHost!=host)continue;
                CGPoint otherCenter=[other convertPoint:CGPointMake(CGRectGetMidX(other.bounds),CGRectGetMidY(other.bounds)) toView:win];
                if(hypot(otherCenter.x-centerWin.x,otherCenter.y-centerWin.y)<52.0){hitInset=0.0;break;}
            }
            CGPoint local=[t locationInView:mat];
            if(!CGRectContainsPoint(CGRectInset(mat.bounds,hitInset,hitInset),local))continue;
            CGFloat dx=ptWin.x-centerWin.x,dy=ptWin.y-centerWin.y;
            CGFloat distSq=dx*dx+dy*dy;
            NSNumber *prevDist=[bestDistByHost objectForKey:host];
            if(!prevDist || distSq<prevDist.doubleValue) {
                [bestDistByHost setObject:@(distSq) forKey:host];
                [bestByHost setObject:mat forKey:host];
            }
        }
        for(UIView *host in bestByHost.keyEnumerator) {
            HGAAppearanceMaterial *winner=[bestByHost objectForKey:host];
            if(winner)[hitSet addObject:winner];
        }
    }

    for(HGAAppearanceMaterial *mat in candidates) {
        BOOL hit=[hitSet containsObject:mat];
        for(UIGestureRecognizer *gr in mat.ownedFlexRecognizers) {
            UIGestureRecognizerState st=gr.state;
            if(st==UIGestureRecognizerStateBegan || st==UIGestureRecognizerStateChanged)continue;
            if(gr.enabled!=hit)gr.enabled=hit;
        }
    }
}
@interface HGAAdaptiveInkEntry : NSObject
@property(nonatomic,strong) UIColor *sourceColor;
@property(nonatomic,strong) UIColor *appliedColor;
@property(nonatomic,copy) NSAttributedString *sourceText;
@property(nonatomic,copy) NSAttributedString *appliedText;
@end
@implementation HGAAdaptiveInkEntry @end

@interface HGAViewState : NSObject
@property(nonatomic) CGAffineTransform sourceTransform;
@property(nonatomic) CGAffineTransform appliedTransform;
@property(nonatomic) BOOL geometry;
@property(nonatomic) BOOL transferring;
@property(nonatomic) BOOL matchesEpisodeRail;
@property(nonatomic) CGAffineTransform railDrawingTransform;
@property(nonatomic,weak) UIView *geometrySuperview;
@property(nonatomic,weak) id<UIViewControllerTransitionCoordinator> transition;
@property(nonatomic) BOOL sourceHidden;
@property(nonatomic) BOOL appliedHidden;
@property(nonatomic) BOOL visibility;
@property(nonatomic,strong) UIColor *background;
@property(nonatomic) BOOL clearsBackground;
@property(nonatomic,strong) HGAAppearanceMaterial *glass;
@property(nonatomic,strong) NSMapTable<UIView *,HGAAdaptiveInkEntry *> *adaptiveInk;
@end
@implementation HGAViewState @end
static char HGAViewStateKey;
static HGAViewState *HGAState(UIView *view,BOOL create) {
    HGAViewState *state=objc_getAssociatedObject(view,&HGAViewStateKey);
    if(!state && create){state=[HGAViewState new];objc_setAssociatedObject(view,&HGAViewStateKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);}
    return state;
}
static void HGARestoreGeometry(UIView *view) {
    HGAViewState *state=HGAState(view,NO);
    if(!state.geometry)return;
    BOOL owned=CGAffineTransformEqualToTransform(view.transform,state.appliedTransform);
    CGAffineTransform source=state.sourceTransform;
    // Relinquish ownership before invoking a host setter, which may itself
    // synchronously request layout while a player is being transferred.
    state.geometry=NO;state.geometrySuperview=nil;
    if(owned && !CGAffineTransformEqualToTransform(view.transform,source))view.transform=source;
}
static void HGASetGeometryXY(UIView *view,CGFloat x,CGFloat y,CGFloat scaleX,CGFloat scaleY) {
    if(fabs(x)<0.001 && fabs(y)<0.001 && fabs(scaleX-1)<0.001 && fabs(scaleY-1)<0.001){HGARestoreGeometry(view);return;}
    if(!isfinite(x)||!isfinite(y)||!isfinite(scaleX)||!isfinite(scaleY))return;
    HGAViewState *state=HGAState(view,YES);
    if(state.geometry && state.geometrySuperview!=view.superview)HGARestoreGeometry(view);
    // Reuse the unmodified baseline while we still own the current value.
    // Restoring and reapplying on every layout invalidates native player layout.
    if(!state.geometry || !CGAffineTransformEqualToTransform(view.transform,state.appliedTransform))
        state.sourceTransform=view.transform;
    CGAffineTransform next=CGAffineTransformScale(state.sourceTransform,scaleX,scaleY);
    next.tx+=x;next.ty+=y;
    state.appliedTransform=next;state.geometry=YES;state.geometrySuperview=view.superview;
    if(!CGAffineTransformEqualToTransform(view.transform,next))view.transform=next;
}
static void HGASetGeometry(UIView *view,CGFloat x,CGFloat y,CGFloat scale) {
    HGASetGeometryXY(view,x,y,scale,scale);
}
static void HGASetHidden(UIView *view,BOOL hide) {
    if(!view)return;
    HGAViewState *state=HGAState(view,hide);
    if(!state)return;
    if(!hide && state.visibility) {
        if(view.hidden==state.appliedHidden)view.hidden=state.sourceHidden;
        state.visibility=NO;
    }
    if(hide){
        if(!state.visibility || view.hidden!=state.appliedHidden)state.sourceHidden=view.hidden;
        state.appliedHidden=YES;state.visibility=YES;
        if(!view.hidden)view.hidden=YES;
    }
}
// The host owns hidden for these controls (for example, after following an author).
// Suppress alpha so native hidden changes still take effect when a switch is restored.
static char HGAFeedPartsKey;
static void HGASetSuppressedFeedParts(UIView *owner, NSArray<UIView *> *parts) {
    NSMapTable<UIView *,NSNumber *> *alphas=objc_getAssociatedObject(owner,&HGAFeedPartsKey);
    for (UIView *view in alphas.keyEnumerator.allObjects) {
        if ([parts containsObject:view]) continue;
        if (view.alpha==0) view.alpha=[alphas objectForKey:view].doubleValue;
        [alphas removeObjectForKey:view];
    }
    if (!parts.count) {
        if (alphas) objc_setAssociatedObject(owner,&HGAFeedPartsKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        return;
    }
    if (!alphas) {
        alphas=[NSMapTable weakToStrongObjectsMapTable];
        objc_setAssociatedObject(owner,&HGAFeedPartsKey,alphas,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    for (UIView *view in parts) {
        if (view.alpha!=0 || ![alphas objectForKey:view]) [alphas setObject:@(view.alpha) forKey:view];
        if (view.alpha!=0) view.alpha=0;
    }
}

static UIView *HGALazyControlSubview(UIView *owner,const char *ivarName,const char *getterName);
static void HGAApplyFeedActionCaption(UIView *action,NSString *role,BOOL enabled) {
    static NSDictionary *options;
    static dispatch_once_t once;
    dispatch_once(&once,^{options=@{
        @"collect":@[@"player.hideFeedCollectCount",@"_starCountLabel",@"_collectCountLabel"],
        @"comment":@[@"player.hideFeedCommentCount",@"_commentCountLabel"],
        @"like":@[@"player.hideFeedLikeCount",@"_likeCountLabel"],
        @"share":@[@"player.hideFeedShareCaption",@"_shareCountLabel"]
    };});
    NSArray *fields=options[role];
    if (!fields) return;
    NSMutableArray *parts=nil;
    if (enabled && HGAppearanceFlag(fields.firstObject)) {
        parts=[NSMutableArray array];
        for (NSUInteger i=1;i<fields.count;i++) {
            UIView *label=HGALazyControlSubview(action,[fields[i] UTF8String],NULL);
            if (label) [parts addObject:label];
        }
    }
    HGASetSuppressedFeedParts(action,parts);
}
static void HGAApplyRailAvatarVisibility(UIView *avatar,BOOL enabled) {
    BOOL hidePhoto=enabled && HGAppearanceFlag(@"player.hideFeedAvatarPhoto");
    BOOL hideFollow=enabled && HGAppearanceFlag(@"player.hideFeedFollow");
    BOOL hide=(hidePhoto && hideFollow) || (enabled && HGAppearanceFlag(@"layout.avatar.hidden"));
    UIView *rail=avatar.superview;UIWindow *window=avatar.window;
    if(enabled && !hide && window && [rail isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionView")] &&
        !CGRectIsEmpty(rail.bounds) && CGRectGetMinX(avatar.frame)>=CGRectGetMaxX(rail.bounds)) {
        // The host parks this 46pt avatar at x=53 in a 46pt rail. Its follow
        // border then leaks a few pixels into the screen from the right.
        CGRect frame=[avatar convertRect:avatar.bounds toView:window];
        CGFloat edge=CGRectGetMaxX(window.bounds);
        hide=CGRectGetMinX(frame)<edge && CGRectGetMidX(frame)>=edge;
    }
    HGASetHidden(avatar,hide);
    NSMutableArray *parts=nil;
    if (hidePhoto || hideFollow) {
        parts=[NSMutableArray array];
        for (NSString *ivar in hidePhoto ? @[@"_avatarView",@"_circleBorder",@"_liveDecoration",@"_decorationView"] : @[]) {
            UIView *part=HGALazyControlSubview(avatar,ivar.UTF8String,NULL);
            if (part) [parts addObject:part];
        }
        for (NSString *ivar in hideFollow ? @[@"_followButtonBgView",@"_followImageView",@"_followedImageView",@"_followGuideBubbleView"] : @[]) {
            UIView *part=HGALazyControlSubview(avatar,ivar.UTF8String,NULL);
            if (part) [parts addObject:part];
        }
    }
    HGASetSuppressedFeedParts(avatar,parts);
}
static void HGASetGlassHostBackground(UIView *view,BOOL clear) {
    HGAViewState *state=HGAState(view,clear);
    if(clear) {
        if(!state.clearsBackground || ![view.backgroundColor isEqual:UIColor.clearColor])state.background=view.backgroundColor;
        state.clearsBackground=YES;
        if(![view.backgroundColor isEqual:UIColor.clearColor])view.backgroundColor=UIColor.clearColor;
    } else if(state.clearsBackground) {
        if([view.backgroundColor isEqual:UIColor.clearColor])view.backgroundColor=state.background;
        state.clearsBackground=NO;state.background=nil;
    }
}
static BOOL HGANeutralColorComponents(UIColor *color,UITraitCollection *traits,CGFloat *white,CGFloat *alpha) {
    CGFloat r=0,g=0,b=0;
    if(!color || ![[color resolvedColorWithTraitCollection:traits] getRed:&r green:&g blue:&b alpha:alpha] ||
        MAX(r,MAX(g,b))-MIN(r,MIN(g,b))>=0.10)return NO;
    *white=0.2126*r+0.7152*g+0.0722*b;
    return YES;
}
static void HGARestoreAdaptiveInkEntry(UIView *node,HGAAdaptiveInkEntry *entry) {
    if(!node || !entry)return;
    if([node isKindOfClass:UILabel.class]) {
        UILabel *label=(UILabel *)node;
        if(entry.appliedText && (label.attributedText==entry.appliedText || [label.attributedText isEqual:entry.appliedText])) {
            label.textColor=entry.sourceColor;
            if(entry.sourceText)label.attributedText=entry.sourceText;
        } else if(entry.appliedColor && [label.textColor isEqual:entry.appliedColor]) {
            label.textColor=entry.sourceColor;
        }
    } else if([node isKindOfClass:UIButton.class]) {
        UIButton *button=(UIButton *)node;
        if(entry.appliedColor && [[button titleColorForState:UIControlStateNormal] isEqual:entry.appliedColor])
            [button setTitleColor:entry.sourceColor forState:UIControlStateNormal];
    }
}
static void HGAApplyAdaptiveControlInk(UIView *view,UIUserInterfaceStyle appearance,BOOL enabled) {
    if(!view)return;
    HGAViewState *state=HGAState(view,enabled && appearance==UIUserInterfaceStyleDark);
    if(!enabled || appearance!=UIUserInterfaceStyleDark) {
        for(UIView *node in state.adaptiveInk.keyEnumerator.allObjects)
            HGARestoreAdaptiveInkEntry(node,[state.adaptiveInk objectForKey:node]);
        state.adaptiveInk=nil;
        return;
    }
    if(!state.adaptiveInk)state.adaptiveInk=[NSMapTable weakToStrongObjectsMapTable];
    NSHashTable<UIView *> *seen=[NSHashTable weakObjectsHashTable];
    for(UIView *node in HGADescendants(view,64)) {
        if([node isKindOfClass:UILabel.class]) {
            UILabel *label=(UILabel *)node;
            HGAAdaptiveInkEntry *entry=[state.adaptiveInk objectForKey:label];
            BOOL ownedColor=entry.appliedColor && [label.textColor isEqual:entry.appliedColor];
            BOOL ownedRich=entry.appliedText && (label.attributedText==entry.appliedText || [label.attributedText isEqual:entry.appliedText]);
            UIColor *baseColor=(ownedColor || ownedRich) ? entry.sourceColor : label.textColor;
            NSAttributedString *baseText=(ownedColor || ownedRich) ? entry.sourceText : label.attributedText;
            CGFloat white=0,alpha=0;
            __block BOOL changedRich=NO;
            __block NSMutableAttributedString *rewritten=nil;
            if(baseText.length) {
                [baseText enumerateAttribute:NSForegroundColorAttributeName inRange:NSMakeRange(0,baseText.length) options:0
                    usingBlock:^(id value,NSRange range,__unused BOOL *stop) {
                        UIColor *run=[value isKindOfClass:UIColor.class] ? value : baseColor;
                        CGFloat rw=0,ra=0;
                        if(!HGANeutralColorComponents(run,label.traitCollection,&rw,&ra) || rw>=0.66)return;
                        if(!rewritten)rewritten=[baseText mutableCopy];
                        [rewritten addAttribute:NSForegroundColorAttributeName
                            value:[UIColor colorWithWhite:(rw<0.24 ? 0.98 : 0.80) alpha:ra] range:range];
                        changedRich=YES;
                    }];
            }
            if(changedRich) {
                if(!entry){entry=[HGAAdaptiveInkEntry new];[state.adaptiveInk setObject:entry forKey:label];}
                entry.sourceColor=baseColor;entry.sourceText=[baseText copy];
                entry.appliedColor=(HGANeutralColorComponents(baseColor,label.traitCollection,&white,&alpha) && white<0.66) ?
                    [UIColor colorWithWhite:(white<0.24 ? 0.98 : 0.80) alpha:alpha] : baseColor;
                if(entry.appliedColor && ![label.textColor isEqual:entry.appliedColor])label.textColor=entry.appliedColor;
                label.attributedText=rewritten;
                entry.appliedText=[label.attributedText copy];
                [seen addObject:label];
            } else if(HGANeutralColorComponents(baseColor,label.traitCollection,&white,&alpha) && white<0.66) {
                if(!entry){entry=[HGAAdaptiveInkEntry new];[state.adaptiveInk setObject:entry forKey:label];}
                entry.sourceColor=baseColor;entry.sourceText=baseText;
                entry.appliedColor=[UIColor colorWithWhite:(white<0.24 ? 0.98 : 0.80) alpha:alpha];
                if(![label.textColor isEqual:entry.appliedColor])label.textColor=entry.appliedColor;
                entry.appliedText=label.attributedText;
                [seen addObject:label];
            }
        } else if([node isKindOfClass:UIButton.class]) {
            UIButton *button=(UIButton *)node;
            HGAAdaptiveInkEntry *entry=[state.adaptiveInk objectForKey:button];
            UIColor *current=[button titleColorForState:UIControlStateNormal];
            BOOL owned=entry.appliedColor && [current isEqual:entry.appliedColor];
            UIColor *baseColor=owned ? entry.sourceColor : current;
            CGFloat white=0,alpha=0;
            if(HGANeutralColorComponents(baseColor,button.traitCollection,&white,&alpha) && white<0.66) {
                if(!entry){entry=[HGAAdaptiveInkEntry new];[state.adaptiveInk setObject:entry forKey:button];}
                entry.sourceColor=baseColor;
                entry.appliedColor=[UIColor colorWithWhite:(white<0.24 ? 0.98 : 0.80) alpha:alpha];
                if(![current isEqual:entry.appliedColor])[button setTitleColor:entry.appliedColor forState:UIControlStateNormal];
                [seen addObject:button];
            }
        }
    }
    for(UIView *previous in state.adaptiveInk.keyEnumerator.allObjects) {
        if(![seen containsObject:previous]) {
            HGARestoreAdaptiveInkEntry(previous,[state.adaptiveInk objectForKey:previous]);
            [state.adaptiveInk removeObjectForKey:previous];
        }
    }
    if(!state.adaptiveInk.count)state.adaptiveInk=nil;
}
static void HGARemoveGlass(UIView *view) {
    HGAViewState *state=HGAState(view,NO);
    if(!state)return;
    if(state.adaptiveInk)HGAApplyAdaptiveControlInk(view,UIUserInterfaceStyleLight,NO);
    [state.glass removeFromSuperview];state.glass=nil;
    HGASetGlassHostBackground(view,NO);
}
static void HGAInstallGlassInRectWithHost(UIView *view,NSString *style,CGRect frame,CGFloat radius,CGFloat opacity,UIView *flexTouchHost) {
    if(!view.window || CGRectIsEmpty(frame)){HGARemoveGlass(view);return;}
    HGAViewState *state=HGAState(view,YES);
    HGASetGlassHostBackground(view,YES);
    if(!state.glass) {
        state.glass=[[HGAAppearanceMaterial alloc] initWithEffect:nil];
        state.glass.accessibilityIdentifier=@"honggo.appearance.material";
        state.glass.accessibilityElementsHidden=YES;
        state.glass.userInteractionEnabled=NO;
        state.glass.layer.cornerCurve=kCACornerCurveContinuous;
        state.glass.clipsToBounds=YES;
    }
    HGAAppearanceMaterial *glass=state.glass;
    glass.flexTouchHost=flexTouchHost;
    if(![glass.style isEqual:style] || fabs(glass.overlayOpacity-opacity)>0.001) {
        glass.style=style;glass.overlayOpacity=opacity;glass.materialSignature=nil;[glass setNeedsLayout];
    }
    if(!CGRectEqualToRect(glass.frame,frame))glass.frame=frame;
    CGFloat corner=MIN(radius,MIN(frame.size.width,frame.size.height)/2);
    glass.materialCornerRadius=corner;
    if(fabs(glass.layer.cornerRadius-corner)>0.001)glass.layer.cornerRadius=corner;
    UIViewAutoresizing mask=CGRectEqualToRect(frame,view.bounds) ?
        UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight : UIViewAutoresizingNone;
    if(glass.autoresizingMask!=mask)glass.autoresizingMask=mask;
    // Insert once. Reordering on every native layout can fight the host's own
    // background ordering indefinitely while opening the episode detail page.
    if(glass.superview!=view)[view insertSubview:glass atIndex:0];
    [glass requestMaterialRefresh];
}
static void HGAInstallGlassInRect(UIView *view,NSString *style,CGRect frame,CGFloat radius,CGFloat opacity) {
    HGAInstallGlassInRectWithHost(view,style,frame,radius,opacity,view);
}
static void HGAInstallGlass(UIView *view,NSString *style,CGFloat radius,CGFloat opacity) {
    HGAInstallGlassInRect(view,style,view.bounds,radius,opacity);
}
static void HGASetGlassOverlay(UIView *view,UIColor *color) {
    HGAState(view,NO).glass.overlayColor=color;
}
static void HGAInstallFlatPlaybackButton(UIView *view,CGRect frame) {
    CGFloat radius=MIN(CGRectGetWidth(frame),CGRectGetHeight(frame))/2;
    HGAInstallGlassInRect(view,@"solid",frame,radius,0);
    // The solid glyph keeps its contrast as the video beneath it changes.
    HGASetGlassOverlay(view,[UIColor colorWithWhite:0.16 alpha:UIAccessibilityIsReduceTransparencyEnabled() ? 1 : 0.74]);
}
static void HGAConfigureButtonGlassWithAppearanceInteractive(HGAAppearanceMaterial *glass,NSString *style,UIUserInterfaceStyle appearance,BOOL interactive) {
    BOOL liquid=[style isEqual:@"clear"] || [style isEqual:@"regular"];
    glass.untintedGlass=liquid;
    if(!liquid) glass.clipsToBounds=YES;
    glass.interactiveGlass=liquid && interactive;
    glass.localTouchFeedback=!interactive;
    if(glass.overrideUserInterfaceStyle!=appearance) {
        glass.overrideUserInterfaceStyle=appearance;
        if(@available(iOS 17.0,*))[glass updateTraitsIfNeeded];
    }
    glass.overlayColor=(UIAccessibilityIsReduceTransparencyEnabled() || [style isEqual:@"solid"]) ?
        UIColor.secondarySystemBackgroundColor : UIColor.clearColor;
    [glass requestMaterialRefresh];
}
static void HGAInstallButtonGlassWithAppearanceHost(UIView *view,NSString *style,CGRect frame,CGFloat radius,UIUserInterfaceStyle appearance,UIView *pressHost,BOOL interactive) {
    HGAInstallGlassInRectWithHost(view,style,frame,radius,0,interactive ? pressHost : nil);
    HGAAppearanceMaterial *glass=HGAState(view,NO).glass;
    if(glass)HGAConfigureButtonGlassWithAppearanceInteractive(glass,style,appearance,interactive);
}
static void HGAInstallButtonGlassWithAppearance(UIView *view,NSString *style,CGRect frame,CGFloat radius,UIUserInterfaceStyle appearance) {
    HGAInstallButtonGlassWithAppearanceHost(view,style,frame,radius,appearance,view,YES);
}
static void HGAInstallButtonGlass(UIView *view,NSString *style,CGRect frame,CGFloat radius) {
    HGAInstallButtonGlassWithAppearance(view,style,frame,radius,UIUserInterfaceStyleDark);
}
static void HGAInstallAdaptiveButtonGlass(UIView *view,NSString *style,CGRect frame,CGFloat radius) {
    UIUserInterfaceStyle appearance=HGAAdaptivePageStyle(HGAOwner(view),view);
    HGAInstallButtonGlassWithAppearance(view,style,frame,radius,appearance);
    HGAAppearanceMaterial *glass=HGAState(view,NO).glass;
    if(glass)glass.lightContourRim=YES;
    HGAApplyAdaptiveControlInk(view,appearance,glass!=nil);
}
static NSDictionary<NSString *,NSString *> *HGAViewRoles(void) {
    static NSDictionary *roles;static dispatch_once_t once;
    dispatch_once(&once,^{roles=@{
        @"SSShortVideoRightInteractionAvatarView":@"avatar",
        @"SSShortVideoRightInteractionCollectView":@"collect",
        @"SSShortVideoRightInteractionCommentView":@"comment",
        @"SSShortVideoRightInteractionLikeView":@"like",
        @"SSShortVideoRightInteractionShareView":@"share",
        @"SSShortVideoRightInteractionMoreView":@"more",
        @"SSVideoSeriesFeedHeaderView":@"channels",
        @"SSShortVideoOutterSeriesInfoView":@"info",
        @"SSShortVideoDerivateInfoView":@"info",
        @"SSShortVideoDerivateLeftContainerView":@"info",
        @"SSShortVideoOutterSeriesLeftContainerView":@"info",
        @"FQVTagListView":@"tags",
        @"FQVShortVideoProgressView":@"progress",
        @"SSShortVideoDanmakuLeftAboveView":@"danmaku",
        @"FQCShortVideoDanmakuEntranceView":@"danmaku",
        @"SSShortVideoBottomDistributionTextView":@"episodes",
        @"SSShortVideoBottomDistributionView":@"episodes",
        @"SSShortVideoAiUsageView":@"notice"
    };});return roles;
}
static NSString *HGARole(UIView *view) {
    if(!view)return nil;
    Class viewCls=object_getClass(view);
    static NSMapTable *roleCache;
    if(NSThread.isMainThread) {
        if(!roleCache)roleCache=[NSMapTable mapTableWithKeyOptions:NSPointerFunctionsOpaqueMemory|NSPointerFunctionsObjectPointerPersonality
            valueOptions:NSPointerFunctionsStrongMemory];
        id cached=[roleCache objectForKey:viewCls];
        if(cached)return cached==NSNull.null ? nil : cached;
    }
    NSString *resolved=nil;
    NSDictionary<NSString *,NSString *> *roles=HGAViewRoles();
    for(Class cls=viewCls;cls && cls!=UIView.class;cls=class_getSuperclass(cls)) {
        NSString *role=roles[NSStringFromClass(cls)];
        if(role){resolved=role;break;}
    }
    if(NSThread.isMainThread)[roleCache setObject:resolved ?: NSNull.null forKey:viewCls];
    return resolved;
}
static BOOL HGAHasRoleAncestor(UIView *view,NSString *role) {
    UIView *parent=view.superview;
    for(NSUInteger i=0;parent && i<12;i++,parent=parent.superview)
        if([HGARole(parent) isEqual:role])return YES;
    return NO;
}
static UIView *HGAOuterSeriesMetadata(UIView *view) {
    if(![view isKindOfClass:objc_lookUpClass("SSShortVideoOutterSeriesInfoView")])return nil;
    Class leftClass=objc_lookUpClass("SSShortVideoOutterSeriesLeftContainerView");
    for(UIView *child in view.subviews)
        if([child isKindOfClass:leftClass])return child;
    return nil;
}
#include "AppearanceEpisode.inc"

@interface HGAIconState : NSObject
@property(nonatomic,weak) UIImageView *imageView;
@property(nonatomic,strong) UIImage *source;
@property(nonatomic,strong) UIImage *applied;
@property(nonatomic,strong) UIColor *tint;
@property(nonatomic,strong) UIColor *appliedTint;
@property(nonatomic) UIViewContentMode contentMode;
@property(nonatomic) UIViewContentMode appliedContentMode;
@property(nonatomic) BOOL ownsContentMode;
@property(nonatomic) UIViewTintAdjustmentMode tintAdjustmentMode;
@property(nonatomic) BOOL ownsTintAdjustmentMode;
@property(nonatomic,strong) id sparkleIdentity;
@property(nonatomic,strong) id sparkleTapIdentity;
@property(nonatomic,strong) id sparkleAnimationIdentity;
@property(nonatomic) BOOL sparkleSelected;
@end
@implementation HGAIconState @end
static char HGAIconKey;
static NSString *const HGASparklePulse=@"honggo.collect.pulse";
static NSString *const HGASparkleFill=@"honggo.collect.fill";
static void HGARestoreIcon(UIView *root) {
    HGAIconState *s=objc_getAssociatedObject(root,&HGAIconKey);
    if(s.sparkleAnimationIdentity) {
        [s.imageView.layer removeAnimationForKey:HGASparklePulse];
        [s.imageView.layer removeAnimationForKey:HGASparkleFill];
    }
    HGARestoreGeometry(s.imageView);
    BOOL ownedImage=s.imageView.image==s.applied || [s.imageView.image isEqual:s.applied];
    if(s.appliedTint && [s.imageView.tintColor isEqual:s.appliedTint])s.imageView.tintColor=s.tint;
    if(s.ownsTintAdjustmentMode && s.imageView.tintAdjustmentMode==UIViewTintAdjustmentModeNormal)
        s.imageView.tintAdjustmentMode=s.tintAdjustmentMode;
    if(s.ownsContentMode && s.imageView.contentMode==s.appliedContentMode)s.imageView.contentMode=s.contentMode;
    if(ownedImage)s.imageView.image=s.source;
    objc_setAssociatedObject(root,&HGAIconKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static UIImageView *HGAFindIcon(UIView *root) {
    if ([root isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionLikeView")]) {
        UIImageView *heart=(id)HGAViewGetter(root,"likeIcon",root);
        if ([heart isKindOfClass:UIImageView.class]) return heart.isAnimating ? nil : heart;
    }
    if ([root isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionCollectView")]) {
        UIImageView *star=(id)HGAViewGetter(root,"starIcon",root);
        if ([star isKindOfClass:UIImageView.class] && !star.isAnimating) return star;
    }
    const char *names[]={"iconImageView","imageView","iconView"};
    for(NSUInteger i=0;i<sizeof(names)/sizeof(names[0]);i++) {
        UIView *view=HGAViewGetter(root,names[i],root);
        if([view isKindOfClass:UIImageView.class] && ![(UIImageView *)view isAnimating])return (id)view;
    }
    // Restrict fallback to one unambiguous icon in this known action owner.
    UIImageView *result=nil;
    for(UIView *view in HGADescendants(root,36)) {
        if(![view isKindOfClass:UIImageView.class] || [(UIImageView *)view isAnimating])continue;
        CGFloat w=view.bounds.size.width,h=view.bounds.size.height;
        if(w<16 || h<16 || w>80 || h>80 || w/h<0.65 || w/h>1.6)continue;
        if(result)return nil;result=(id)view;
    }return result;
}
static const CGFloat HGAActionStandardDiameter=44.0;
static CGFloat HGAActionGlassDiameter(UIView *root) {
    return MIN(HGAActionStandardDiameter,MIN(CGRectGetWidth(root.bounds),CGRectGetHeight(root.bounds)));
}
static BOOL HGAIsRightRailAction(NSString *role) {
    return [role isEqual:@"like"] || [role isEqual:@"collect"] || [role isEqual:@"comment"] || [role isEqual:@"share"];
}

static BOOL (*HGARightNativePointInside)(UIView *,SEL,CGPoint,UIEvent *);
static BOOL HGARightPointInside(UIView *rail,SEL cmd,CGPoint point,UIEvent *event) {
    if (HGARightNativePointInside(rail,cmd,point,event)) return YES;
    // Offsets and larger sizes can draw outside the narrow host rail. Keep
    // UIKit's original control/recognizer hit test in charge.
    if (rail.clipsToBounds || !rail.window) return NO;
    for (UIView *child in rail.subviews) {
        if (!HGAIsRightRailAction(HGARole(child)) || !HGAState(child,NO).geometry) continue;
        if ([child hitTest:[rail convertPoint:point toView:child] withEvent:event]) return YES;
    }
    return NO;
}
static void HGAInstallRightHitArea(void) {
    if (HGARightNativePointInside) return;
    Class rail=objc_lookUpClass("SSShortVideoRightInteractionView");
    if (rail)
        HGARightNativePointInside=(void *)HGInstallVerifiedHook(rail,@selector(pointInside:withEvent:),
            "B40@0:8{CGPoint=dd}16@32",(IMP)HGARightPointInside,@"appearance");
}

// Both states share the exact three outlines; only the ink and fill change.
static UIImage *HGASparkleImage(BOOL filled) {
    static UIImage *images[2];
    static dispatch_once_t once;
    dispatch_once(&once,^{
        UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(32,32)];
        for (int variant=0;variant<2;variant++) {
            images[variant]=[[renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
                [UIColor.whiteColor setFill]; [UIColor.whiteColor setStroke];
                const CGFloat stars[][3]={{18.9,19.7,9.4},{7.2,10.4,4.6},{17.8,4.8,2.7}};
                for (NSUInteger i=0;i<3;i++) {
                    CGFloat x=stars[i][0],y=stars[i][1],s=stars[i][2],k=s*.18;
                    UIBezierPath *p=[UIBezierPath bezierPath];
                    [p moveToPoint:CGPointMake(x,y-s)];
                    [p addQuadCurveToPoint:CGPointMake(x+s,y) controlPoint:CGPointMake(x+k,y-k)];
                    [p addQuadCurveToPoint:CGPointMake(x,y+s) controlPoint:CGPointMake(x+k,y+k)];
                    [p addQuadCurveToPoint:CGPointMake(x-s,y) controlPoint:CGPointMake(x-k,y+k)];
                    [p addQuadCurveToPoint:CGPointMake(x,y-s) controlPoint:CGPointMake(x-k,y-k)];
                    [p closePath]; p.lineWidth=1.4; p.lineJoinStyle=kCGLineJoinRound;
                    if (variant) [p fill];
                    else [p stroke];
                }
            }] imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];
        }
    });
    return images[filled ? 1 : 0];
}

static id HGACollectIdentity(id model) {
    id vid=HGReadObjectGetter(model,"vid");
    return [vid isKindOfClass:NSString.class] && [vid length] ? vid : model;
}

static void HGAApplyIcon(UIView *root,NSString *role,BOOL flat,BOOL sparkles,BOOL animateSparkles) {
    if(!HGAIsRightRailAction(role))return;
    if(!HGAppearanceEnabled() || (!flat && !sparkles) || !root.window) {HGARestoreIcon(root);return;}
    BOOL selected=NO;
    BOOL collect=[role isEqual:@"collect"];
    id model=collect ? HGReadObjectGetter(root,"model") : nil;
    if([role isEqual:@"like"] || collect) {
        // The host's refresh assigns _model directly. Its separate Boolean
        // on the view is not updated by the success callback.
        BOOL known=collect ? (HGABoolGetter(model,@"isCollected",&selected) ||
            HGABoolGetter(root,@"isCollected",&selected)) :
            (HGABoolGetter(root,@"isLiked",&selected) ||
             HGABoolGetter(HGReadObjectGetter(root,"model"),@"isLiked",&selected));
        if(!known) {
            HGARestoreIcon(root);
            HGRecordCapability([@"appearance.icon." stringByAppendingString:role],
                @{@"module":@"appearance",@"state":@"unavailable",@"reason":@"verified host selection getter unavailable; native image retained"});
            return;
        }
    }
    UIImageView *icon=HGAFindIcon(root);
    HGAIconState *state=objc_getAssociatedObject(root,&HGAIconKey);
    if(state.imageView!=icon){HGARestoreIcon(root);state=nil;}
    CGFloat requested=(28 * 0.94)*HGAActionGlassDiameter(root)/HGAActionStandardDiameter;
    BOOL heart=flat && [role isEqual:@"like"];
    if (!icon || (heart && requested<=0)) { HGARestoreIcon(root); return; }
    UIImage *image=sparkles ? HGASparkleImage(selected)
        : HGAFlatActionImage(role,selected,heart ? requested : 32);
    if(!image){HGARestoreIcon(root);return;}
    if(!state){state=[HGAIconState new];state.imageView=icon;state.source=icon.image;state.tint=icon.tintColor;
        objc_setAssociatedObject(root,&HGAIconKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);}
    else if(icon.image!=state.applied && ![icon.image isEqual:state.applied])state.source=icon.image;
    id identity=sparkles ? HGACollectIdentity(model) : nil;
    if (state.sparkleTapIdentity && ![state.sparkleTapIdentity isEqual:identity]) state.sparkleTapIdentity=nil;
    if (state.sparkleAnimationIdentity && (!selected || ![state.sparkleAnimationIdentity isEqual:identity])) {
        [icon.layer removeAnimationForKey:HGASparklePulse];
        [icon.layer removeAnimationForKey:HGASparkleFill];
        state.sparkleAnimationIdentity=nil;
    }
    state.sparkleIdentity=identity;
    state.sparkleSelected=selected;
    UIColor *color=sparkles && selected ? UIColor.systemBlueColor : HGAActionIconColor(role,selected);
    CGFloat side=MAX(icon.bounds.size.width,icon.bounds.size.height);
    if (side>0) {
        CGFloat scale=sparkles ? MIN(1,requested/side) : (flat && !heart ? MIN(1.5,requested/side) : 1);
        HGASetGeometry(icon,0,0,scale);
    }
    if (animateSparkles && identity && selected && !UIAccessibilityIsReduceMotionEnabled()) {
        state.sparkleAnimationIdentity=identity;
        CGFloat scale=hypot(icon.transform.a,icon.transform.b);
        CATransition *fill=[CATransition animation]; fill.type=kCATransitionFade; fill.duration=.16;
        [icon.layer addAnimation:fill forKey:HGASparkleFill];
        CAKeyframeAnimation *pop=[CAKeyframeAnimation animationWithKeyPath:@"transform.scale"];
        pop.values=@[@(scale*.86),@(scale*1.15),@(scale)];
        pop.keyTimes=@[@0,@.45,@1]; pop.duration=.32;
        [icon.layer addAnimation:pop forKey:HGASparklePulse];
    }
    if(!state.appliedTint || ![icon.tintColor isEqual:state.appliedTint])state.tint=icon.tintColor;
    state.appliedTint=color;
    if(!state.ownsTintAdjustmentMode || icon.tintAdjustmentMode!=UIViewTintAdjustmentModeNormal)
        state.tintAdjustmentMode=icon.tintAdjustmentMode;
    state.ownsTintAdjustmentMode=YES;
    if(icon.tintAdjustmentMode!=UIViewTintAdjustmentModeNormal)
        icon.tintAdjustmentMode=UIViewTintAdjustmentModeNormal;
    if(![icon.tintColor isEqual:color])icon.tintColor=color;
    if(!state.ownsContentMode || icon.contentMode!=state.appliedContentMode)state.contentMode=icon.contentMode;
    state.ownsContentMode=YES;
    state.appliedContentMode=heart ? UIViewContentModeCenter : UIViewContentModeScaleAspectFit;
    if(icon.contentMode!=state.appliedContentMode)icon.contentMode=state.appliedContentMode;
    if(icon.image!=image && ![icon.image isEqual:image])icon.image=image;
    state.applied=icon.image;
}

@interface HGATextState : NSObject
@property(nonatomic,strong) UIFont *source;
@property(nonatomic,strong) UIFont *applied;
@property(nonatomic,copy) NSAttributedString *richSource;
@property(nonatomic,copy) NSAttributedString *richApplied;
@property(nonatomic) BOOL harmonized;
@property(nonatomic) BOOL hadIgnoreCommon;
@end
@implementation HGATextState @end
static char HGATextKey, HGAPlayerNavTitleTagKey;
static NSHashTable<UIView *> *HGATexts;
static BOOL HGAIsCommentRow(UIView *view);
static BOOL HGAIsCommentSurface(UIView *view);
static BOOL HGAIsActionPanelSurface(UIView *view);
static BOOL HGAIsYYLabel(UIView *view) {
    Class yy=objc_lookUpClass("YYLabel");
    return yy && [view isKindOfClass:yy];
}
static BOOL HGAMethodHasEncoding(Class cls,SEL sel,const char *expected) {
    Method m=cls ? class_getInstanceMethod(cls,sel) : NULL;
    const char *enc=m ? method_getTypeEncoding(m) : NULL;
    return enc && !strcmp(enc,expected);
}
static BOOL HGAYYGetIgnoreCommonProperties(UIView *view) {
    if(!HGAIsYYLabel(view))return NO;
    BOOL val=NO;
    return HGABoolGetter(view,@"ignoreCommonProperties",&val) && val;
}
static void HGAYYSetIgnoreCommonProperties(UIView *view,BOOL val) {
    if(!HGAIsYYLabel(view))return;
    SEL sel=sel_registerName("setIgnoreCommonProperties:");
    Class cls=object_getClass(view);
    if(HGAMethodHasEncoding(cls,sel,"v20@0:8B16") || HGAMethodHasEncoding(cls,sel,"v20@0:8c16"))
        ((void(*)(id,SEL,BOOL))objc_msgSend)(view,sel,val);
}
static UIFont *HGAFontFromAttributeValue(id val) {
    if(!val)return nil;
    if([val isKindOfClass:UIFont.class])return (UIFont *)val;
    if(CFGetTypeID((__bridge CFTypeRef)val)==CTFontGetTypeID()) {
        CTFontRef ct=(__bridge CTFontRef)val;
        CGFloat sz=CTFontGetSize(ct);
        if(sz<=0)return nil;
        NSString *psName=(__bridge_transfer NSString *)CTFontCopyPostScriptName(ct);
        UIFont *f=psName.length ? [UIFont fontWithName:psName size:sz] : nil;
        return f ?: [UIFont systemFontOfSize:sz];
    }
    return nil;
}
static UIFont *HGAGetFont(UIView *view) {
    if([view isKindOfClass:UILabel.class])return [(UILabel *)view font];
    if([view isKindOfClass:UITextView.class])return [(UITextView *)view font];
    if([view isKindOfClass:UITextField.class])return [(UITextField *)view font];
    if(HGAIsYYLabel(view) && HGAMethodHasEncoding(object_getClass(view),@selector(font),"@16@0:8")) {
        id f=((id(*)(id,SEL))objc_msgSend)(view,@selector(font));
        return [f isKindOfClass:UIFont.class] ? f : nil;
    }
    return nil;
}
static NSAttributedString *HGAGetRichText(UIView *view) {
    if([view isKindOfClass:UILabel.class])return [(UILabel *)view attributedText];
    if([view isKindOfClass:UITextView.class])return [(UITextView *)view attributedText];
    if([view isKindOfClass:UITextField.class])return [(UITextField *)view attributedText];
    if(HGAIsYYLabel(view)) {
        if(HGAYYGetIgnoreCommonProperties(view)) {
            id layout=HGReadObjectGetter(view,"textLayout");
            id lt=layout ? HGReadObjectGetter(layout,"text") : nil;
            if([lt isKindOfClass:NSAttributedString.class] && [(NSAttributedString *)lt length]>0)
                return (NSAttributedString *)lt;
        }
        if(HGAMethodHasEncoding(object_getClass(view),@selector(attributedText),"@16@0:8")) {
            id t=((id(*)(id,SEL))objc_msgSend)(view,@selector(attributedText));
            if([t isKindOfClass:NSAttributedString.class] && [(NSAttributedString *)t length]>0)
                return (NSAttributedString *)t;
        }
        id layout=HGReadObjectGetter(view,"textLayout");
        id lt=layout ? HGReadObjectGetter(layout,"text") : nil;
        if([lt isKindOfClass:NSAttributedString.class])return (NSAttributedString *)lt;
    }
    return nil;
}
static void HGAWriteFont(UIView *view,UIFont *font) {
    if([view isKindOfClass:UILabel.class])[(UILabel *)view setFont:font];
    else if([view isKindOfClass:UITextView.class])[(UITextView *)view setFont:font];
    else if([view isKindOfClass:UITextField.class])[(UITextField *)view setFont:font];
    else if(HGAIsYYLabel(view) && HGAMethodHasEncoding(object_getClass(view),@selector(setFont:),"v24@0:8@16")) {
        if(HGAYYGetIgnoreCommonProperties(view)) {
            HGATextState *s=objc_getAssociatedObject(view,&HGATextKey);
            if(s)s.hadIgnoreCommon=YES;
            HGAYYSetIgnoreCommonProperties(view,NO);
        }
        ((void(*)(id,SEL,id))objc_msgSend)(view,@selector(setFont:),font);
    }
}
static void HGAWriteRichText(UIView *view,NSAttributedString *text) {
    if([view isKindOfClass:UILabel.class])[(UILabel *)view setAttributedText:text];
    else if([view isKindOfClass:UITextView.class])[(UITextView *)view setAttributedText:text];
    else if([view isKindOfClass:UITextField.class])[(UITextField *)view setAttributedText:text];
    else if(HGAIsYYLabel(view) && HGAMethodHasEncoding(object_getClass(view),@selector(setAttributedText:),"v24@0:8@16")) {
        if(HGAYYGetIgnoreCommonProperties(view)) {
            HGATextState *s=objc_getAssociatedObject(view,&HGATextKey);
            if(s)s.hadIgnoreCommon=YES;
            HGAYYSetIgnoreCommonProperties(view,NO);
        }
        ((void(*)(id,SEL,id))objc_msgSend)(view,@selector(setAttributedText:),text);
    }
}
static UIView *HGAIvarView(UIView *owner,const char *ivarName) {
    if(!owner || !ivarName)return nil;
    Ivar ivar=class_getInstanceVariable(object_getClass(owner),ivarName);
    const char *type=ivar ? ivar_getTypeEncoding(ivar) : NULL;
    if(!type || type[0]!='@')return nil;
    id value=object_getIvar(owner,ivar);
    return [value isKindOfClass:UIView.class] ? value : nil;
}
static UIView *HGAHierarchyIvarView(UIView *owner,const char *ivarName) {
    if(!owner || !ivarName)return nil;
    for(Class cls=object_getClass(owner);cls && cls!=UIView.class;cls=class_getSuperclass(cls)) {
        Ivar ivar=class_getInstanceVariable(cls,ivarName);
        const char *type=ivar ? ivar_getTypeEncoding(ivar) : NULL;
        if(!type || type[0]!='@')continue;
        id value=object_getIvar(owner,ivar);
        return [value isKindOfClass:UIView.class] ? value : nil;
    }
    return nil;
}
static NSSet<NSAttributedStringKey> *HGAFontIgnoredKeys(void) {
    static NSSet<NSAttributedStringKey> *keys;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        keys=[NSSet setWithObjects:NSFontAttributeName,@"CTFont",NSParagraphStyleAttributeName,nil];
    });
    return keys;
}
static NSSet<NSAttributedStringKey> *HGAColorIgnoredKeys(void) {
    static NSSet<NSAttributedStringKey> *keys;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        keys=[NSSet setWithObjects:NSForegroundColorAttributeName,@"CTForegroundColor",nil];
    });
    return keys;
}
static BOOL HGARichTextHasExplicitFont(NSAttributedString *text) {
    if(!text.length)return NO;
    __block BOOL found=NO;
    [text enumerateAttributesInRange:NSMakeRange(0,text.length) options:0
        usingBlock:^(NSDictionary<NSAttributedStringKey,id> *attrs,__unused NSRange range,BOOL *stop) {
            if(HGAFontFromAttributeValue(attrs[NSFontAttributeName]) || HGAFontFromAttributeValue(attrs[@"CTFont"])) {
                found=YES;*stop=YES;
            }
        }];
    return found;
}
static BOOL HGARichTextMatchesIgnoringAttributes(NSAttributedString *a,NSAttributedString *b,NSSet<NSAttributedStringKey> *ignored) {
    if(a==b)return YES;
    if(!a || !b || ![a.string isEqualToString:b.string])return NO;
    NSUInteger len=a.length,idx=0;
    while(idx<len) {
        NSRange ra=NSMakeRange(0,0),rb=NSMakeRange(0,0);
        NSDictionary *da=[a attributesAtIndex:idx effectiveRange:&ra];
        NSDictionary *db=[b attributesAtIndex:idx effectiveRange:&rb];
        for(NSAttributedStringKey k in da) {
            if([ignored containsObject:k])continue;
            id va=da[k],vb=db[k];
            if(va!=vb && ![va isEqual:vb])return NO;
        }
        for(NSAttributedStringKey k in db) {
            if([ignored containsObject:k])continue;
            if(!da[k])return NO;
        }
        NSUInteger next=MIN(NSMaxRange(ra),NSMaxRange(rb));
        if(next<=idx)break;
        idx=next;
    }
    return YES;
}
static NSAttributedString *HGARichTextMergeAttributes(NSAttributedString *current,NSAttributedString *source,NSSet<NSAttributedStringKey> *keysFromSource) {
    if(!current || !source || ![current.string isEqualToString:source.string])return source ?: current;
    NSMutableAttributedString *merged=[current mutableCopy];
    NSRange full=NSMakeRange(0,merged.length);
    for(NSAttributedStringKey k in keysFromSource)[merged removeAttribute:k range:full];
    for(NSAttributedStringKey k in keysFromSource) {
        [source enumerateAttribute:k inRange:full options:0
            usingBlock:^(id value,NSRange range,__unused BOOL *stop) {
                if(value)[merged addAttribute:k value:value range:range];
            }];
    }
    return merged.copy;
}
static NSString *HGAViewPlainText(UIView *view) {
    if([view isKindOfClass:UILabel.class]) {
        // Read -text rather than -attributedText so UIKit never inspects -font
        // on ordinary player labels when custom typography is off.
        return [(UILabel *)view text];
    }
    if(HGAIsYYLabel(view)) {
        NSAttributedString *rich=HGAGetRichText(view);
        if(rich.length)return rich.string;
        if(HGAMethodHasEncoding(object_getClass(view),@selector(text),"@16@0:8")) {
            id t=((id(*)(id,SEL))objc_msgSend)(view,@selector(text));
            return [t isKindOfClass:NSString.class] ? t : nil;
        }
    }
    return nil;
}
static CGFloat HGAFirstRichFontSize(NSAttributedString *text) {
    if(!text.length)return 0;
    __block CGFloat size=0;
    [text enumerateAttributesInRange:NSMakeRange(0,text.length) options:0
        usingBlock:^(NSDictionary<NSAttributedStringKey,id> *attrs,__unused NSRange range,BOOL *stop) {
            UIFont *f=HGAFontFromAttributeValue(attrs[NSFontAttributeName]) ?: HGAFontFromAttributeValue(attrs[@"CTFont"]);
            if(f && f.pointSize>0){size=f.pointSize;*stop=YES;}
        }];
    return size;
}
static CGFloat HGAOriginalSourceFontSize(UIView *view) {
    HGATextState *s=objc_getAssociatedObject(view,&HGATextKey);
    NSAttributedString *rich=HGAGetRichText(view);
    if(s) {
        if(s.richApplied && HGARichTextMatchesIgnoringAttributes(rich,s.richApplied,HGAColorIgnoredKeys())) {
            CGFloat sz=HGAFirstRichFontSize(s.richSource);
            if(sz>0)return sz;
            if(s.source)return s.source.pointSize;
        } else if(!s.richApplied && s.applied && [HGAGetFont(view) isEqual:s.applied] && s.source) {
            return s.source.pointSize;
        }
    }
    CGFloat sz=HGAFirstRichFontSize(rich);
    if(sz>0)return sz;
    UIFont *f=HGAGetFont(view);
    return f ? f.pointSize : 0;
}
static BOOL HGAIsCommentTypographyController(UIViewController *vc) {
    static NSSet<NSString *> *names;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        names=[NSSet setWithObjects:@"SSShortVideoCommentPanelViewController",@"FQCShortVideoCommentListViewController",
            @"FQCShortVideoCommentPanelViewController",@"FQVShortVideoCommentPanelViewController",nil];
    });
    for(Class cls=object_getClass(vc);cls && cls!=UIViewController.class;cls=class_getSuperclass(cls))
        if([names containsObject:NSStringFromClass(cls)])return YES;
    return NO;
}
static BOOL HGAIsSpeedPopupController(UIViewController *vc) {
    static NSSet<NSString *> *names;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        names=[NSSet setWithObjects:@"FQVShortVideoNewSpeedSelectController",@"FQVShortVideoSelectViewController",nil];
    });
    for(Class cls=object_getClass(vc);cls && cls!=UIViewController.class;cls=class_getSuperclass(cls))
        if([names containsObject:NSStringFromClass(cls)])return YES;
    return NO;
}
static BOOL HGAIsLongPressTypographyController(UIViewController *vc) {
    for(Class cls=object_getClass(vc);cls && cls!=UIViewController.class;cls=class_getSuperclass(cls))
        if([NSStringFromClass(cls) isEqual:@"FQVShortVideoSettingsViewController"])return YES;
    return NO;
}
static BOOL HGAIsPadTypographyContext(UIView *view) {
    if(UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPad)return YES;
    UIWindow *win=view.window ?: HGAOwner(view).viewIfLoaded.window;
    if(!win)return NO;
    CGSize ws=win.bounds.size;
    return MIN(ws.width,ws.height)>=600.0;
}
static Class HGALookUpLiveClass(Class *slot,const char *name) {
    if(!*slot)*slot=objc_lookUpClass(name);
    return *slot;
}
static BOOL HGAMatchesAnyIvar(UIView *owner,UIView *target,const char *const *names,NSUInteger count) {
    for(NSUInteger i=0;i<count;i++) {
        UIView *slot=HGAHierarchyIvarView(owner,names[i]);
        if(slot && (target==slot || [target isDescendantOfView:slot]))return YES;
    }
    return NO;
}
static CGFloat HGALongPressTargetSize(UIView *view,UIView *settingsCell,BOOL inShare,BOOL inOption,
                                      BOOL inControl,CGFloat sourceSize) {
    if(!HGAIsPadTypographyContext(view))return 0;
    if(inShare)return (sourceSize>12.5) ? 12.0 : 0;
    if(inOption)return (sourceSize>0 && sourceSize<=12.0) ? 0 : 13.5;
    if(settingsCell) {
        static const char *const secondaryIvars[]={
            "_settingsLabel","_settingsControl","_infoLabel","_detailLabel",
            "_rightLabel","_subTitleLabel","_subtitleLabel","_descLabel","_valueLabel","_tipLabel"
        };
        BOOL isSecondary=inControl ||
            HGAMatchesAnyIvar(settingsCell,view,secondaryIvars,sizeof(secondaryIvars)/sizeof(secondaryIvars[0]));
        if(!isSecondary && CGRectGetWidth(settingsCell.bounds)>=200.0 && !CGRectIsEmpty(view.bounds)) {
            CGRect inCell=[view convertRect:view.bounds toView:settingsCell];
            if(CGRectGetMinX(inCell)>=CGRectGetWidth(settingsCell.bounds)*0.45)isSecondary=YES;
        }
        if(isSecondary)return (sourceSize>0 && sourceSize<=12.0) ? 0 : 13.0;
        return (sourceSize>0 && sourceSize<=11.5) ? 0 : 15.0;
    }
    if(inControl)return (sourceSize>0 && sourceSize<=12.0) ? 0 : 13.0;
    if(sourceSize>15.0)return 15.0;
    if(sourceSize>13.5)return 13.5;
    return 0;
}
static CGFloat HGACommentCellTargetSize(UIView *cell,UIView *view,BOOL inButton,CGFloat sourceSize) {
    NSString *clsName=NSStringFromClass(view.class);
    static const char *const bodyIvars[]={"_contentLabel","_commentLabel","_commentContentLabel","_replyContentLabel"};
    static const char *const authorIvars[]={"_nameLabel","_nickNameLabel","_userNameLabel","_authorLabel","_authorNameLabel","_replyNameLabel"};
    static const char *const metaIvars[]={"_timeLabel","_dateLabel","_ipLabel","_timeAndIpLabel","_likeCountLabel","_diggCountLabel","_replyLabel","_replyBtn"};
    if([clsName containsString:@"ContentLabel"] || [clsName containsString:@"CommentLabel"] ||
       HGAMatchesAnyIvar(cell,view,bodyIvars,sizeof(bodyIvars)/sizeof(bodyIvars[0]))) {
        return (sourceSize>0 && sourceSize<=12.5) ? 0 : 14.0;
    }
    BOOL inUserInfo=NO;
    for(UIView *p=view.superview;p && p!=cell;p=p.superview) {
        NSString *pName=NSStringFromClass(p.class);
        if([pName containsString:@"UserInfo"] || [pName containsString:@"Author"]){inUserInfo=YES;break;}
    }
    if(inUserInfo || HGAMatchesAnyIvar(cell,view,authorIvars,sizeof(authorIvars)/sizeof(authorIvars[0]))) {
        return (sourceSize>0 && sourceSize<=11.5) ? 0 : 12.5;
    }
    if(inButton || HGAMatchesAnyIvar(cell,view,metaIvars,sizeof(metaIvars)/sizeof(metaIvars[0]))) {
        return (sourceSize>0 && sourceSize<=11.5) ? 0 : 11.5;
    }
    if(HGAIsYYLabel(view)) {
        return (sourceSize>0 && sourceSize<=12.5) ? 0 : 14.0;
    }
    NSInteger lines=[view isKindOfClass:UILabel.class] ? [(UILabel *)view numberOfLines] : 0;
    if(sourceSize>=15.5 || (lines!=1 && sourceSize>=14.0))return 14.0;
    if(sourceSize>=13.5)return 12.5;
    if(sourceSize>11.5)return 11.5;
    return 0;
}
static CGFloat HGAPlayerHarmonizedTargetSizeWithCommentFlag(UIView *view,BOOL *outInComment) {
    if(outInComment)*outInComment=NO;
    if(!view)return 0;
    if([objc_getAssociatedObject(view,&HGAPlayerNavTitleTagKey) boolValue])return 15.5;
    static Class leftCls,aiCls,epInfoCls,insertCls,landRightCls,distCls,distTextCls,distContentCls;
    static Class tagListCls,rcmdViewCls,rcmdTagCls,danmakuCls,rightRailCls,baseInfoCls,cellViewCls;
    static Class selectCellCls,speedCellCls,defaultRateCls;
    static Class commentCellCls,commentCommonCls,commentReplyCls,commentIntroCls,commentFooterCls;
    static Class commentPanelTitleCls,commentSearchCls,commentTitleCls,commentBottomBarCls,commentEditorCls,readingNavCls;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        leftCls=objc_lookUpClass("FQVShortVideoBaseLeftContainerView");
        aiCls=objc_lookUpClass("SSShortVideoAiUsageView");
        epInfoCls=objc_lookUpClass("FQVShortVideoVPlayerEpisodeInfoView");
        insertCls=objc_lookUpClass("SSShortVideoBottomInsertView");
        landRightCls=objc_lookUpClass("FQVShortVideoLandscapeBottomRightView");
        distCls=objc_lookUpClass("SSShortVideoBottomDistributionView");
        distTextCls=objc_lookUpClass("SSShortVideoBottomDistributionTextView");
        distContentCls=objc_lookUpClass("SSShortVideoDistributionContentView");
        tagListCls=objc_lookUpClass("FQVTagListView");
        rcmdViewCls=objc_lookUpClass("SSShortVideoRcmdReasonView");
        rcmdTagCls=objc_lookUpClass("SSShortVideoRcmdReasonTag");
        danmakuCls=objc_lookUpClass("FQCShortVideoDanmakuContainerView");
        rightRailCls=objc_lookUpClass("SSShortVideoRightInteractionView");
        baseInfoCls=objc_lookUpClass("FQVShortVideoBaseInfoView");
        cellViewCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
        selectCellCls=objc_lookUpClass("FQVShortVideoSelectViewControllerCell");
        speedCellCls=objc_lookUpClass("FQVShortVideoSmartSpeedSelectCell");
        defaultRateCls=objc_lookUpClass("SSShortVideoDefaultPlayRateEntranceView");
        commentCellCls=objc_lookUpClass("FQCShortVideoCommentCell");
        commentCommonCls=objc_lookUpClass("FQCShortVideoCommentCommonCell");
        commentReplyCls=objc_lookUpClass("FQCShortVideoCommentReplyCell");
        commentIntroCls=objc_lookUpClass("FQCShortVideoCommentSeriesIntroCell");
        commentFooterCls=objc_lookUpClass("FQCShortVideoCommentSectionFooterView");
        commentPanelTitleCls=objc_lookUpClass("FQCShortVideoCommentPanelTitleView");
        commentSearchCls=objc_lookUpClass("FQCShortVideoCommentSearchEntranceView");
        commentTitleCls=objc_lookUpClass("FQCShortVideoCommentTitleView");
        commentBottomBarCls=objc_lookUpClass("FQCShortVideoBottomToolBar");
        commentEditorCls=objc_lookUpClass("FQCShortVideoNewEditorView");
        readingNavCls=objc_lookUpClass("FQReadingNavigationBar");
    });
    if((distTextCls && [view isKindOfClass:distTextCls]) ||
       (distContentCls && [view isKindOfClass:distContentCls]) ||
       (distCls && [view isKindOfClass:distCls])) {
        return HGAppearanceNumber(@"fonts.episodeSize");
    }
    __block CGFloat cachedSourceSize=-1.0;
    CGFloat (^getSourceSize)(void) = ^CGFloat {
        if(cachedSourceSize<0.0)cachedSourceSize=HGAOriginalSourceFontSize(view);
        return cachedSourceSize;
    };
    static Class settingsCellCls,settingsFunCellCls,settingsOptViewCls,settingsSwOptViewCls;
    static Class settingsSwOptContCls,moreShareHdrCls,moreShareCellCls;
    Class lpCellCls=HGALookUpLiveClass(&settingsCellCls,"FQVShortVideoSettingsCell");
    Class lpFunCls=HGALookUpLiveClass(&settingsFunCellCls,"FQVShortVideoSettingsFunCell");
    Class lpOptViewCls=HGALookUpLiveClass(&settingsOptViewCls,"FQVShortVideoSettingsOptionView");
    Class lpSwOptViewCls=HGALookUpLiveClass(&settingsSwOptViewCls,"FQVShortVideoSettingsSwitchOptionView");
    Class lpSwOptContCls=HGALookUpLiveClass(&settingsSwOptContCls,"FQVShortVideoSettingsSwitchOptionContainerView");
    Class lpShareHdrCls=HGALookUpLiveClass(&moreShareHdrCls,"SSShortVideoMorePanelShareHeaderView");
    Class lpShareCellCls=HGALookUpLiveClass(&moreShareCellCls,"SSShortVideoMorePanelShareHeaderCell");
    BOOL inButton=NO,inControl=NO,inShare=NO,inOption=NO;
    UIView *genericCell=nil,*settingsCell=nil;
    for(UIView *anc=view.superview;anc;anc=anc.superview) {
        if([anc isKindOfClass:UIButton.class]){inButton=YES;inControl=YES;}
        else if(!settingsCell && [anc isKindOfClass:UIControl.class])inControl=YES;
        if(!genericCell && [anc isKindOfClass:UICollectionViewCell.class])genericCell=anc;
        if((lpShareCellCls && [anc isKindOfClass:lpShareCellCls]) ||
           (lpShareHdrCls && [anc isKindOfClass:lpShareHdrCls]))inShare=YES;
        if((lpOptViewCls && [anc isKindOfClass:lpOptViewCls]) ||
           (lpSwOptViewCls && [anc isKindOfClass:lpSwOptViewCls]) ||
           (lpSwOptContCls && [anc isKindOfClass:lpSwOptContCls]))inOption=YES;
        if(!settingsCell &&
           ((lpCellCls && [anc isKindOfClass:lpCellCls]) ||
            (lpFunCls && [anc isKindOfClass:lpFunCls])))settingsCell=anc;
        if(defaultRateCls && [anc isKindOfClass:defaultRateCls]) {
            CGFloat sourceSize=getSourceSize();
            return (sourceSize>0 && sourceSize<=12.0) ? 0 : 13.0;
        }
        if((selectCellCls && [anc isKindOfClass:selectCellCls]) ||
           (speedCellCls && [anc isKindOfClass:speedCellCls])) {
            CGFloat sourceSize=getSourceSize();
            return (sourceSize>0 && sourceSize<=12.5) ? 0 : 14.0;
        }
        if(commentPanelTitleCls && [anc isKindOfClass:commentPanelTitleCls]) {
            if(outInComment)*outInComment=YES;
            CGFloat sourceSize=getSourceSize();
            if(sourceSize>0 && sourceSize<14.5)return sourceSize>13.0 ? 13.0 : 0;
            return 15.0;
        }
        if((commentSearchCls && [anc isKindOfClass:commentSearchCls]) ||
           (commentTitleCls && [anc isKindOfClass:commentTitleCls])) {
            if(outInComment)*outInComment=YES;
            CGFloat sourceSize=getSourceSize();
            return (sourceSize>0 && sourceSize<=12.5) ? 0 : 13.0;
        }
        if(commentIntroCls && [anc isKindOfClass:commentIntroCls]) {
            if(outInComment)*outInComment=YES;
            CGFloat sourceSize=getSourceSize();
            if(sourceSize==0 || sourceSize>=14.0)return 13.5;
            return sourceSize>12.0 ? 12.0 : 0;
        }
        if(commentFooterCls && [anc isKindOfClass:commentFooterCls]) {
            if(outInComment)*outInComment=YES;
            CGFloat sourceSize=getSourceSize();
            return (sourceSize>0 && sourceSize<=11.5) ? 0 : 12.0;
        }
        if((commentBottomBarCls && [anc isKindOfClass:commentBottomBarCls]) ||
           (commentEditorCls && [anc isKindOfClass:commentEditorCls])) {
            if(outInComment)*outInComment=YES;
            CGFloat sourceSize=getSourceSize();
            return (sourceSize>0 && sourceSize<=12.5) ? 0 : 13.5;
        }
        if((commentCommonCls && [anc isKindOfClass:commentCommonCls]) ||
           (commentCellCls && [anc isKindOfClass:commentCellCls]) ||
           (commentReplyCls && [anc isKindOfClass:commentReplyCls])) {
            if(outInComment)*outInComment=YES;
            return HGACommentCellTargetSize(anc,view,inButton,getSourceSize());
        }
        if(readingNavCls && [anc isKindOfClass:readingNavCls]) {
            if(HGAIsCommentTypographyController(HGAOwner(anc))) {
                if(outInComment)*outInComment=YES;
                CGFloat sourceSize=getSourceSize();
                if(inButton)return (sourceSize>0 && sourceSize<=13.0) ? 0 : 13.5;
                if(sourceSize>0 && sourceSize<14.5)return sourceSize>13.0 ? 13.0 : 0;
                return 15.0;
            }
            return 0;
        }
        if((distCls && [anc isKindOfClass:distCls]) ||
           (distTextCls && [anc isKindOfClass:distTextCls]) ||
           (distContentCls && [anc isKindOfClass:distContentCls]))
            return HGAppearanceNumber(@"fonts.episodeSize");
        if(aiCls && [anc isKindOfClass:aiCls])return 11.5;
        if((tagListCls && [anc isKindOfClass:tagListCls]) ||
           (rcmdViewCls && [anc isKindOfClass:rcmdViewCls]) ||
           (rcmdTagCls && [anc isKindOfClass:rcmdTagCls]) ||
           (danmakuCls && [anc isKindOfClass:danmakuCls]) ||
           (rightRailCls && [anc isKindOfClass:rightRailCls]))return 0;
        if(epInfoCls && [anc isKindOfClass:epInfoCls])return 13.5;
        if(landRightCls && [anc isKindOfClass:landRightCls])return 13.5;
        if(insertCls && [anc isKindOfClass:insertCls]) {
            const char *slots[]={"_resolutionButton","_playRateButton","_cleanScreenView","_recoverPlayerCanvasView","_cleanSwitchView"};
            for(NSUInteger i=0;i<sizeof(slots)/sizeof(slots[0]);i++) {
                UIView *slot=HGAIvarView(anc,slots[i]);
                if(slot && (view==slot || [view isDescendantOfView:slot]))return 13.5;
            }
            return 0;
        }
        if(leftCls && [anc isKindOfClass:leftCls]) {
            if(view==HGAIvarView(anc,"_nameLabel"))return 15.5;
            if([view isKindOfClass:UILabel.class] || HGAIsYYLabel(view))return 13.5;
            return 0;
        }
        NSString *ancName=NSStringFromClass(anc.class);
        if([ancName rangeOfString:@"HotComment" options:NSCaseInsensitiveSearch].location!=NSNotFound ||
           [ancName rangeOfString:@"HotReview" options:NSCaseInsensitiveSearch].location!=NSNotFound) {
            if([view isKindOfClass:UILabel.class] || HGAIsYYLabel(view))return 13.5;
        }
        if((baseInfoCls && [anc isKindOfClass:baseInfoCls]) || (cellViewCls && [anc isKindOfClass:cellViewCls])) {
            if([view isKindOfClass:UILabel.class] || HGAIsYYLabel(view)) {
                NSString *txt=HGAViewPlainText(view);
                if([txt containsString:@"热评"])return 13.5;
                UIView *parent=view.superview;
                if(parent && parent!=anc && CGRectGetHeight(parent.bounds)<=96.0) {
                    for(UIView *sib in parent.subviews) {
                        if(sib==view)continue;
                        if([HGAViewPlainText(sib) containsString:@"热评"])return 13.5;
                    }
                }
            }
            if(cellViewCls && [anc isKindOfClass:cellViewCls])break;
        }
    }
    UIViewController *owner=HGAOwner(view);
    if(HGAIsSpeedPopupController(owner)) {
        CGFloat sourceSize=getSourceSize();
        return (sourceSize>0 && sourceSize<=12.5) ? 0 : 14.0;
    }
    if(HGAIsCommentTypographyController(owner)) {
        if(outInComment)*outInComment=YES;
        CGFloat sourceSize=getSourceSize();
        if(genericCell)return HGACommentCellTargetSize(genericCell,view,inButton,sourceSize);
        if(inButton)return (sourceSize>0 && sourceSize<=12.5) ? 0 : 12.5;
        if(sourceSize>=15.0)return 14.0;
        if(sourceSize>13.0)return 13.0;
    }
    if(HGAIsLongPressTypographyController(owner) || inOption || settingsCell) {
        return HGALongPressTargetSize(view,settingsCell,inShare,inOption,inControl,getSourceSize());
    }
    return 0;
}
static CGFloat HGAPlayerHarmonizedTargetSize(UIView *view) {
    return HGAPlayerHarmonizedTargetSizeWithCommentFlag(view,NULL);
}
static UIFont *HGAConfiguredFont(UIFont *source) {
    if(!source)return nil;
    NSString *name=source.fontName.lowercaseString;
    if([name containsString:@"icon"] || [name containsString:@"symbol"] || [name containsString:@"emoji"] || [name containsString:@"awesome"])return source;
    CGFloat size=MAX(8,MIN(72,source.pointSize*HGAppearanceNumber(@"fonts.scale")));
    NSString *selected=HGAppearanceString(@"fonts.name");
    UIFont *font=selected.length ? [UIFont fontWithName:selected size:size] : nil;
    return font ?: [source fontWithSize:size];
}
static UIFont *HGADerivedTypographyFont(UIFont *source,CGFloat targetSize,BOOL customEnabled) {
    if(!source)return nil;
    NSString *name=source.fontName.lowercaseString;
    if([name containsString:@"icon"] || [name containsString:@"symbol"] || [name containsString:@"emoji"] || [name containsString:@"awesome"])return source;
    UIFont *base=targetSize>0 ? [source fontWithSize:targetSize] : source;
    return customEnabled ? HGAConfiguredFont(base) : base;
}
static void HGARestoreText(UIView *view) {
    HGATextState *s=objc_getAssociatedObject(view,&HGATextKey);if(!s)return;
    BOOL wasApplying=HGAApplying;
    HGAApplying=YES;
    @try {
        if(s.richApplied) {
            NSAttributedString *cur=HGAGetRichText(view);
            BOOL exactRich=[cur isEqual:s.richApplied];
            BOOL sameColors=HGARichTextMatchesIgnoringAttributes(cur,s.richSource,HGAFontIgnoredKeys());
            if(exactRich && sameColors) {
                HGAWriteRichText(view,s.richSource);
                if(s.source && HGAIsYYLabel(view))HGAWriteFont(view,s.source);
            } else if(exactRich || HGARichTextMatchesIgnoringAttributes(cur,s.richApplied,HGAColorIgnoredKeys())) {
                HGAWriteRichText(view,HGARichTextMergeAttributes(cur,s.richSource,HGAFontIgnoredKeys()));
                if(s.source && HGAIsYYLabel(view))HGAWriteFont(view,s.source);
            }
        } else if([HGAGetFont(view) isEqual:s.applied]) {
            HGAWriteFont(view,s.source);
        }
        if(s.hadIgnoreCommon)HGAYYSetIgnoreCommonProperties(view,YES);
    } @finally {
        HGAApplying=wasApplying;
    }
    objc_setAssociatedObject(view,&HGATextKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    [HGATexts removeObject:view];
}
static void HGAApplyTypography(UIView *root) {
    if(!root)return;
    BOOL masterEnabled=HGAppearanceEnabled();
    BOOL mounted=(root.window!=nil);
    BOOL customEnabled=masterEnabled && mounted && HGAppearanceFlag(@"fonts.enabled");
    if(!masterEnabled) {
        if(!HGATexts.count)return;
        for(UIView *view in HGAPanelDescendants(root,960))
            if(objc_getAssociatedObject(view,&HGATextKey))HGARestoreText(view);
        return;
    }
    NSUInteger limit=180;
    if([root isKindOfClass:objc_lookUpClass("FQVShortVideoPlayerCellView")])limit=420;
    else if(HGAIsCommentTypographyController(HGAOwner(root)) || HGAIsCommentRow(root) || HGAIsCommentSurface(root))limit=960;
    else if(HGAIsLongPressTypographyController(HGAOwner(root)) || HGAIsActionPanelSurface(root))limit=640;
    for(UIView *view in HGAPanelDescendants(root,limit)) {
        BOOL inComment=NO;
        CGFloat targetSize=HGAPlayerHarmonizedTargetSizeWithCommentFlag(view,&inComment);
        if(!mounted && !(inComment && targetSize>0))continue;
        BOOL shouldApply=customEnabled || targetSize>0;
        if(!shouldApply) {
            if(mounted && objc_getAssociatedObject(view,&HGATextKey))HGARestoreText(view);
            continue;
        }
        UIFont *font=HGAGetFont(view);
        BOOL isPlainButtonLabel=[view.superview isKindOfClass:UIButton.class] &&
            [(UIButton *)view.superview titleLabel]==view &&
            ![(UIButton *)view.superview attributedTitleForState:UIControlStateNormal];
        NSAttributedString *rich=isPlainButtonLabel ? nil : HGAGetRichText(view);
        BOOL richHasFont=HGARichTextHasExplicitFont(rich);
        if(HGAIsYYLabel(view) && !font && !richHasFont)continue;
        if(!font && HGAIsYYLabel(view) && rich.length) {
            id first=[rich attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL] ?:
                [rich attribute:@"CTFont" atIndex:0 effectiveRange:NULL];
            font=HGAFontFromAttributeValue(first);
        }
        if(!font)continue;
        BOOL multiRunRich=NO;
        if(rich.length) {
            NSRange firstRange=NSMakeRange(0,0);
            [rich attributesAtIndex:0 effectiveRange:&firstRange];
            multiRunRich=(firstRange.length<rich.length);
        }
        if(inComment && !HGAIsYYLabel(view) && rich.length && !richHasFont && multiRunRich && !customEnabled)continue;
        if([view isKindOfClass:UITextField.class] && ([(UITextField *)view isSecureTextEntry] || view.isFirstResponder))continue;
        if([view isKindOfClass:UITextView.class] && ([(UITextView *)view isEditable] || view.isFirstResponder))continue;
        HGATextState *s=objc_getAssociatedObject(view,&HGATextKey);
        BOOL hadIgnoreCommonNow=HGAYYGetIgnoreCommonProperties(view);
        BOOL useRich=rich.length>0 && (richHasFont || HGAIsYYLabel(view) || multiRunRich);
        if(s && !s.richApplied && [font isEqual:s.applied] && !HGAIsYYLabel(view) && !multiRunRich)
            useRich=NO;
        if(useRich) {
            if(s && !HGARichTextMatchesIgnoringAttributes(rich,s.richApplied,HGAColorIgnoredKeys())) {
                s.richSource=rich;
                if(!s.applied || ![font isEqual:s.applied]) {
                    s.source=font;
                } else {
                    id firstRich=[rich attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL] ?:
                        [rich attribute:@"CTFont" atIndex:0 effectiveRange:NULL];
                    UIFont *firstFont=HGAFontFromAttributeValue(firstRich);
                    if(firstFont)s.source=firstFont;
                }
            }
        } else if(s && ![font isEqual:s.applied]) {
            s.source=font;
        }
        if(!s){s=[HGATextState new];s.source=font;s.richSource=useRich ? rich : nil;
            objc_setAssociatedObject(view,&HGATextKey,s,OBJC_ASSOCIATION_RETAIN_NONATOMIC);}
        if(hadIgnoreCommonNow)s.hadIgnoreCommon=YES;
        s.harmonized=(targetSize>0);
        if(!HGATexts)HGATexts=[NSHashTable weakObjectsHashTable];[HGATexts addObject:view];
        if(useRich && s.richSource.length) {
            NSAttributedString *baseRich=[rich isEqual:s.richSource] ? s.richSource :
                HGARichTextMergeAttributes(rich,s.richSource,HGAFontIgnoredKeys());
            NSMutableAttributedString *copy=[baseRich mutableCopy];
            BOOL fillMissing=(targetSize>0) || HGAIsYYLabel(view);
            __block UIFont *primaryDerived=nil;
            [baseRich enumerateAttributesInRange:NSMakeRange(0,baseRich.length) options:0
                usingBlock:^(NSDictionary<NSAttributedStringKey,id> *attrs,NSRange range,__unused BOOL *stop) {
                    UIFont *explicitFont=HGAFontFromAttributeValue(attrs[NSFontAttributeName]) ?:
                        HGAFontFromAttributeValue(attrs[@"CTFont"]);
                    UIFont *runFont=explicitFont ?: (fillMissing ? s.source : nil);
                    if(!runFont)return;
                    UIFont *derived=HGADerivedTypographyFont(runFont,targetSize,customEnabled);
                    if(!primaryDerived)primaryDerived=derived;
                    [copy addAttribute:NSFontAttributeName value:derived range:range];
                    if(attrs[@"CTFont"])[copy removeAttribute:@"CTFont" range:range];
                    NSParagraphStyle *ps=[attrs[NSParagraphStyleAttributeName] isKindOfClass:NSParagraphStyle.class] ?
                        attrs[NSParagraphStyleAttributeName] : nil;
                    if(ps && (ps.minimumLineHeight>0 || ps.maximumLineHeight>0) &&
                       runFont.pointSize>0 && derived.pointSize>0 && fabs(derived.pointSize-runFont.pointSize)>0.5) {
                        CGFloat ratio=derived.pointSize/runFont.pointSize;
                        NSMutableParagraphStyle *mut=[ps mutableCopy];
                        if(mut.minimumLineHeight>0) {
                            CGFloat scaledMin=round(MAX(derived.pointSize*1.25,mut.minimumLineHeight*ratio)*2.0)/2.0;
                            if(inComment && targetSize>0)
                                scaledMin=MIN(scaledMin,round(derived.pointSize*1.35*2.0)/2.0);
                            mut.minimumLineHeight=scaledMin;
                        }
                        if(mut.maximumLineHeight>0) {
                            CGFloat scaledMax=round(MAX(mut.minimumLineHeight>0 ? mut.minimumLineHeight : derived.pointSize*1.25,
                                mut.maximumLineHeight*ratio)*2.0)/2.0;
                            if(inComment && targetSize>0 && mut.minimumLineHeight>0)
                                scaledMax=MIN(scaledMax,MAX(mut.minimumLineHeight,round(derived.pointSize*1.40*2.0)/2.0));
                            mut.maximumLineHeight=scaledMax;
                        }
                        [copy addAttribute:NSParagraphStyleAttributeName value:mut range:range];
                    }
                }];
            if(![rich isEqual:copy] || hadIgnoreCommonNow)HGAWriteRichText(view,copy);
            if(HGAIsYYLabel(view) && primaryDerived && HGAGetFont(view)) {
                s.applied=primaryDerived;
                if(![HGAGetFont(view) isEqual:primaryDerived])HGAWriteFont(view,primaryDerived);
            }
            s.richApplied=[HGAGetRichText(view) copy] ?: copy;
        }else {
            s.richSource=nil;s.richApplied=nil;s.applied=HGADerivedTypographyFont(s.source,targetSize,customEnabled);
            if(![font isEqual:s.applied] || hadIgnoreCommonNow)HGAWriteFont(view,s.applied);
        }
    }
}

static BOOL HGAPadKeepFullscreenOnLandscapeSplit(UIView *canvas, CGFloat *outSplitWidth);
#include "AppearancePlayer.inc"
static NSDictionary<NSString *,NSString *> *HGAPanelControllers(void) {
    static NSDictionary<NSString *,NSString *> *controllers;
    static dispatch_once_t once;
    dispatch_once(&once, ^{controllers=@{@"SSShortVideoCommentPanelViewController":@"comment",
        @"FQCShortVideoCommentListViewController":@"comment",
        @"FQCShortVideoCommentPanelViewController":@"comment",
        @"FQVShortVideoCommentPanelViewController":@"comment",
        @"FQVShortVideoSettingsViewController":@"longpress",
        @"FQVShortVideoNewSpeedSelectController":@"speed",
        @"FQVShortVideoSelectViewController":@"speed",
        @"SSUGKmpSharePanelContainerViewController":@"share",
        @"SSVideoSharePanelViewController":@"share",
        @"SSVideoSharePanelControllerViewController":@"share",
        @"SSShortVideoSharePanelViewController":@"share",
        @"SSSharePanelViewController":@"share",
        @"UGKmpSharePanelContainerViewController":@"share",
        @"SSShortVideoIntroductionTabViewController":@"episodes",
        @"SSShortVideoIntroductionSubViewController":@"episode-page",
        @"SSShortVideoEpisodeSubViewController":@"episode-page"};});
    return controllers;
}
static char HGAEpisodeSheetControllerKey;
static NSString *HGAPanelKind(UIViewController *controller) {
    for(Class cls=object_getClass(controller);cls && cls!=UIViewController.class;cls=class_getSuperclass(cls)) {
        NSString *kind=HGAPanelControllers()[NSStringFromClass(cls)];
        if(kind)return kind;
    }
    return nil;
}
static BOOL HGAIsEpisodesSheetController(UIViewController *controller) {
    if(!controller)return NO;
    return [[HGAPanelKind(controller) copy] isEqual:@"episodes"] ||
        [objc_getAssociatedObject(controller,&HGAEpisodeSheetControllerKey) boolValue];
}
static NSArray<NSString *> *HGACommentSurfaces(void) {
    return @[@"FQCShortVideoCommentPanelTitleView", @"FQCShortVideoCommentTitleView",
        @"FQCShortVideoCommentListCollectionView", @"FQCShortVideoBottomToolBar",
        @"FQCShortVideoNewEditorView", @"FQReadingNavigationBar",
        @"FQCShortVideoCommentSearchEntranceView"];
}
static NSArray<NSString *> *HGACommentRows(void) {
    return @[@"FQCShortVideoCommentCell",@"FQCShortVideoCommentCommonCell",
        @"FQCShortVideoCommentReplyCell",@"FQCShortVideoCommentSectionFooterView",
        @"FQCShortVideoCommentSeriesIntroCell"];
}
static void HGAUpdateFictionNotice(UIView *canvas);
#include "AppearanceShare.inc"
#include "AppearancePlayerControls.inc"
#include "AppearancePageChrome.inc"
#include "AppearanceChromeGeometry.inc"
#include "AppearanceLandscapeChrome.inc"

static NSString *HGAReadNoticeText(UIView *node) {
    if([node isKindOfClass:UILabel.class]) {
        UILabel *label=(UILabel *)node;
        return label.attributedText.string ?: label.text;
    }
    if([node isKindOfClass:UIButton.class]) {
        UIButton *button=(UIButton *)node;
        return button.currentAttributedTitle.string ?: button.currentTitle;
    }
    if(HGAIsYYLabel(node)) {
        NSAttributedString *rich=HGAGetRichText(node);
        if(rich.length)return rich.string;
        id raw=HGReadObjectGetter(node,"text");
        if([raw isKindOfClass:NSString.class])return raw;
        return nil;
    }
    NSString *clsName=NSStringFromClass(node.class);
    if([clsName containsString:@"Label"]) {
        id layout=HGReadObjectGetter(node,"textLayout");
        id lt=layout ? HGReadObjectGetter(layout,"text") : nil;
        if([lt isKindOfClass:NSAttributedString.class] && [(NSAttributedString *)lt length]>0)
            return ((NSAttributedString *)lt).string;
        id attr=HGReadObjectGetter(node,"attributedText");
        if([attr isKindOfClass:NSAttributedString.class] && [(NSAttributedString *)attr length]>0)
            return ((NSAttributedString *)attr).string;
        id raw=HGReadObjectGetter(node,"text");
        if([raw isKindOfClass:NSString.class] && [(NSString *)raw length]>0)return raw;
    }
    return nil;
}

static NSString *HGANormalizeNoticeText(NSString *raw) {
    if(!raw.length || raw.length>96)return nil;
    if(![raw containsString:@"虚"] && ![raw containsString:@"演"] &&
       ![raw containsString:@"声明"] && ![raw containsString:@"AI"] &&
       ![raw containsString:@"ai"] && ![raw containsString:@"Ai"] &&
       ![raw containsString:@"aI"])return nil;
    return [[raw.lowercaseString componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]
        componentsJoinedByString:@""];
}

static BOOL HGAIsVerticalFictionNoticeText(NSString *norm) {
    if(norm.length<4 || norm.length>60)return NO;
    if([norm containsString:@"备字"] || [norm containsString:@"备案"])return NO;
    BOOL fiction=[norm containsString:@"虚构"] || [norm containsString:@"剧情演绎"] ||
        [norm containsString:@"ai生成"] || [norm containsString:@"由ai"];
    return fiction && ([norm containsString:@"剧情"] || [norm containsString:@"ai"] ||
        [norm containsString:@"声明"] || [norm containsString:@"演绎"]);
}

static BOOL HGAIsHorizontalAINoticeText(NSString *norm) {
    if(norm.length<4 || norm.length>60)return NO;
    if([norm containsString:@"备字"] || [norm containsString:@"备案"])return NO;
    if([norm containsString:@"作者声明"]) {
        return [norm containsString:@"ai"] || [norm containsString:@"虚构"] ||
            [norm containsString:@"演绎"] || [norm containsString:@"生成"] ||
            [norm containsString:@"娱乐"];
    }
    if([norm containsString:@"第"] && [norm containsString:@"集"])return NO;
    if([norm containsString:@"内容由ai生成"] || [norm containsString:@"由ai生成"] ||
       [norm containsString:@"ai生成内容"] || [norm containsString:@"包含ai生成"] ||
       [norm containsString:@"疑似ai生成"] || [norm containsString:@"ai辅助生成"] ||
       [norm containsString:@"本剧由ai"] || [norm containsString:@"画面由ai"] ||
       [norm containsString:@"剧情由ai"])return YES;
    if(([norm containsString:@"虚构演绎"] || [norm containsString:@"纯属虚构"] ||
        [norm containsString:@"剧情虚构"]) &&
       ([norm containsString:@"剧情"] || [norm containsString:@"ai"] ||
        [norm containsString:@"声明"] || [norm containsString:@"娱乐"] ||
        [norm containsString:@"内容"] || [norm containsString:@"生成"]))return YES;
    return NO;
}

static BOOL HGAIsLeftInfoContainerDescendant(UIView *node,UIView *canvas) {
    Class leftCls=objc_lookUpClass("FQVShortVideoBaseLeftContainerView");
    Class infoCls=objc_lookUpClass("FQVShortVideoBaseInfoView");
    Class singleCls=objc_lookUpClass("SSShortVideoSingleSeriesInfoLeftContainerView");
    Class outterCls=objc_lookUpClass("SSShortVideoOutterSeriesLeftContainerView");
    for(UIView *cur=node;cur;cur=cur.superview) {
        if((leftCls && [cur isKindOfClass:leftCls]) ||
           (infoCls && [cur isKindOfClass:infoCls]) ||
           (singleCls && [cur isKindOfClass:singleCls]) ||
           (outterCls && [cur isKindOfClass:outterCls]))return YES;
        if(cur==canvas)break;
    }
    return NO;
}

static UIView *HGAFindHorizontalNoticeTarget(UIView *textNode,UIView *canvas) {
    Class leftCls=objc_lookUpClass("FQVShortVideoBaseLeftContainerView");
    Class infoCls=objc_lookUpClass("FQVShortVideoBaseInfoView");
    Class ctrlCls=objc_lookUpClass("FQVShortVideoVPlayerControlView");
    Class cellCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
    UIView *target=textNode;
    NSUInteger depth=0;
    for(UIView *cand=textNode.superview;cand && cand!=canvas && depth<3;cand=cand.superview,depth++) {
        if(CGRectGetHeight(cand.bounds)>44.0 || CGRectGetHeight(cand.bounds)<=0.5)break;
        if([cand isKindOfClass:UIScrollView.class] ||
           [cand isKindOfClass:UICollectionViewCell.class] ||
           [cand isKindOfClass:UITableViewCell.class] ||
           (leftCls && [cand isKindOfClass:leftCls]) ||
           (infoCls && [cand isKindOfClass:infoCls]) ||
           (ctrlCls && [cand isKindOfClass:ctrlCls]) ||
           (cellCls && [cand isKindOfClass:cellCls]))break;
        BOOL hasOtherText=NO;
        for(UIView *desc in HGADescendants(cand,24)) {
            if(desc==cand || desc==textNode || [desc isDescendantOfView:textNode] ||
               [textNode isDescendantOfView:desc])continue;
            if([desc isKindOfClass:UILabel.class] && [desc.superview isKindOfClass:UIButton.class])continue;
            NSString *otherRaw=HGAReadNoticeText(desc);
            if(!otherRaw.length)continue;
            NSString *trimmed=[otherRaw stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
            if(!trimmed.length)continue;
            NSString *otherNorm=HGANormalizeNoticeText(trimmed);
            if(!otherNorm || !HGAIsHorizontalAINoticeText(otherNorm)) {
                hasOtherText=YES;
                break;
            }
        }
        if(hasOtherText)break;
        target=cand;
    }
    return target;
}

// Hide both the vertical left-edge fiction disclosure and the bottom-left
// horizontal AI author declaration (e.g. "ⓘ 作者声明：内容由AI生成") inside a
// playback canvas while preserving titles, synopses and top filing numbers.
static void HGAUpdateFictionNotice(UIView *canvas) {
    if(!canvas)return;
    static char hiddenViewsKey;
    NSHashTable<UIView *> *previous=objc_getAssociatedObject(canvas,&hiddenViewsKey);
    BOOL enabled=canvas.window && HGAppearanceEnabled() && HGAppearanceFlag(@"player.hideAIFictionNotice");
    if(!previous && !enabled)return;
    NSHashTable<UIView *> *matched=nil;
    if(enabled) {
        for(UIView *node in HGADescendants(canvas,1024)) {
            BOOL isLabel=[node isKindOfClass:UILabel.class];
            BOOL isButton=[node isKindOfClass:UIButton.class];
            BOOL isYY=HGAIsYYLabel(node);
            BOOL isCustomLabel=(!isLabel && !isButton && !isYY &&
                [NSStringFromClass(node.class) containsString:@"Label"]);
            if(!isLabel && !isButton && !isYY && !isCustomLabel)continue;
            if(isLabel && [node.superview isKindOfClass:UIButton.class])continue;
            if(CGRectIsEmpty(node.bounds))continue;
            NSString *norm=HGANormalizeNoticeText(HGAReadNoticeText(node));
            if(!norm.length)continue;
            CGRect rect=[node convertRect:node.bounds toView:canvas];
            if(CGRectIsEmpty(rect))continue;
            BOOL matchedVertical=(CGRectGetHeight(rect)>CGRectGetWidth(rect) &&
                CGRectGetMaxX(rect)<=CGRectGetMinX(canvas.bounds)+CGRectGetWidth(canvas.bounds)*0.20 &&
                HGAIsVerticalFictionNoticeText(norm));
            BOOL matchedHorizontal=NO;
            if(!matchedVertical && CGRectGetWidth(rect)>=CGRectGetHeight(rect) &&
               CGRectGetHeight(rect)<=44.0 && HGAIsHorizontalAINoticeText(norm)) {
                BOOL inLeftInfo=HGAIsLeftInfoContainerDescendant(node,canvas);
                BOOL lowerLeft=(CGRectGetMinY(rect)>=CGRectGetMinY(canvas.bounds)+CGRectGetHeight(canvas.bounds)*0.35 &&
                    CGRectGetMinX(rect)<=CGRectGetMinX(canvas.bounds)+CGRectGetWidth(canvas.bounds)*0.35);
                matchedHorizontal=(inLeftInfo || lowerLeft);
            }
            if(!matchedVertical && !matchedHorizontal)continue;
            if(!matched)matched=[NSHashTable weakObjectsHashTable];
            if(matchedVertical) {
                [matched addObject:node];
                HGASetHidden(node,YES);
            } else {
                UIView *target=HGAFindHorizontalNoticeTarget(node,canvas);
                [matched addObject:target];
                HGASetHidden(target,YES);
                if(target==node && node.superview) {
                    CGRect nf=node.frame;
                    for(UIView *sib in node.superview.subviews) {
                        if(sib==node || HGAOwnView(sib) || ![sib isKindOfClass:UIImageView.class])continue;
                        CGRect sf=sib.frame;
                        CGFloat sw=CGRectGetWidth(sf),sh=CGRectGetHeight(sf);
                        CGFloat gap=CGRectGetMinX(nf)-CGRectGetMaxX(sf);
                        if(sw>=6.0 && sw<=26.0 && sh>=6.0 && sh<=26.0 &&
                           gap>=-4.0 && gap<=14.0 && fabs(CGRectGetMidY(sf)-CGRectGetMidY(nf))<=6.0) {
                            [matched addObject:sib];
                            HGASetHidden(sib,YES);
                        }
                    }
                }
            }
        }
    }
    for(UIView *view in previous)
        if(![matched containsObject:view])HGASetHidden(view,NO);
    if(matched || previous)objc_setAssociatedObject(canvas,&hiddenViewsKey,matched,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    for(UIView *row in previous)if(![matched containsObject:row])HGAUpdateBottomLayoutForView(row);
    for(UIView *row in matched)if(![previous containsObject:row])HGAUpdateBottomLayoutForView(row);
}

static void HGAPadInvokeVoidIfPresent(id target,const char *selectorName) {
    if(!target || !selectorName)return;
    SEL sel=sel_registerName(selectorName);
    Method m=class_getInstanceMethod(object_getClass(target),sel);
    if(m && !strcmp(method_getTypeEncoding(m),"v16@0:8"))
        ((void(*)(id,SEL))objc_msgSend)(target,sel);
}

static BOOL HGAPadNativeListRotation(UIViewController *controller) {
    if(![controller isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")])return NO;
    id component=HGReadObjectGetter(HGReadObjectGetter(controller,"listPlayer"),"vcComponent");
    if(objc_getAssociatedObject(component,&HGAPadNativeSettlementKey))return YES;
    BOOL transitioning=NO;
    return HGABoolGetter(component,@"isTransitioning",&transitioning) && transitioning;
}

static BOOL HGAPadOwnerSupportsVideoLayout(UIViewController *owner) {
    if(!owner)return NO;
    return [owner isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")] ||
        [owner isKindOfClass:objc_lookUpClass("SSShortVideoDetailViewController")] ||
        [owner isKindOfClass:objc_lookUpClass("SSShortVideoAlbumDetailViewController")];
}

static BOOL HGAPadOwnerInTabController(UIViewController *owner) {
    Class tabCtrlCls=objc_lookUpClass("SSTabBarController");
    for(UIViewController *anc=owner.parentViewController;anc;anc=anc.parentViewController) {
        if((tabCtrlCls && [anc isKindOfClass:tabCtrlCls]) || [anc isKindOfClass:UITabBarController.class])
            return YES;
    }
    return NO;
}

@interface HGAPadPortraitAvoidanceRecord : NSObject
@property(nonatomic) CGSize windowSize;
@property(nonatomic) CGRect defaultFrame;
@property(nonatomic) CGRect avoidedFrame;
@property(nonatomic,weak) id model;
@property(nonatomic) BOOL hasModel;
@end
@implementation HGAPadPortraitAvoidanceRecord @end
static char HGAPadPortraitAvoidanceKey, HGAPadCellViewportSizeKey, HGAPadPortraitAvoidanceResetKey;

static BOOL HGAPadPreviousRotationWasLandscape(UIViewController *controller) {
    if(![controller isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")])return NO;
    id component=HGReadObjectGetter(HGReadObjectGetter(controller,"listPlayer"),"vcComponent");
    NSValue *prevVal=objc_getAssociatedObject(component,&HGAPadPreRotationWindowSizeKey);
    if(!prevVal)return NO;
    CGSize prev=prevVal.CGSizeValue;
    return MIN(prev.width,prev.height)>=600.0 && prev.width>prev.height+2.0;
}

static UIView *HGAPadFindMountedRendererInCanvas(UIView *canvas) {
    if(!canvas)return nil;
    Class rendererCls=objc_lookUpClass("TTPlayerView");
    Class playerCls=objc_lookUpClass("FQVPlayer");
    if(!rendererCls)return nil;
    UIView *media=HGAViewGetter(canvas,"vPlayer",canvas);
    if(media) {
        for(UIView *sub in media.subviews)
            if([sub isKindOfClass:rendererCls])return sub;
    }
    for(UIView *child in canvas.subviews) {
        if([child isKindOfClass:rendererCls])return child;
        if(playerCls && [child isKindOfClass:playerCls]) {
            for(UIView *sub in child.subviews)
                if([sub isKindOfClass:rendererCls])return sub;
        } else if(child.class==UIView.class) {
            for(UIView *grand in child.subviews) {
                if([grand isKindOfClass:rendererCls])return grand;
                if(playerCls && [grand isKindOfClass:playerCls]) {
                    for(UIView *sub in grand.subviews)
                        if([sub isKindOfClass:rendererCls])return sub;
                }
            }
        }
    }
    return nil;
}

static void HGAPadStorePortraitAvoidance(id target,CGSize winSize,CGRect defaultFrame,CGRect avoidedFrame,id model) {
    if(!target || winSize.height<900.0 || winSize.width>=winSize.height)return;
    if(defaultFrame.size.width<=defaultFrame.size.height+1.0 || defaultFrame.size.height<120.0)return;
    if(avoidedFrame.origin.y<88.0 ||
       fabs(avoidedFrame.size.width-defaultFrame.size.width)>2.0 ||
       fabs(avoidedFrame.size.height-defaultFrame.size.height)>2.0)return;
    if(avoidedFrame.origin.y>defaultFrame.origin.y+2.0 ||
       defaultFrame.origin.y-avoidedFrame.origin.y>64.0)return;
    HGAPadPortraitAvoidanceRecord *rec=[HGAPadPortraitAvoidanceRecord new];
    rec.windowSize=winSize;
    rec.defaultFrame=defaultFrame;
    rec.avoidedFrame=avoidedFrame;
    rec.model=model;
    rec.hasModel=(model!=nil);
    objc_setAssociatedObject(target,&HGAPadPortraitAvoidanceKey,rec,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

static BOOL HGAPadLookupPortraitAvoidance(id target,CGSize winSize,CGRect candidate,id currentModel,
                                          BOOL requireModelMatch,CGRect *outFrame) {
    if(!target || winSize.height<900.0 || winSize.width>=winSize.height)return NO;
    HGAPadPortraitAvoidanceRecord *rec=objc_getAssociatedObject(target,&HGAPadPortraitAvoidanceKey);
    if(!rec)return NO;
    if(fabs(rec.windowSize.width-winSize.width)>2.0 || fabs(rec.windowSize.height-winSize.height)>2.0)return NO;
    if(requireModelMatch && currentModel && rec.hasModel && rec.model!=currentModel)return NO;
    if(fabs(rec.defaultFrame.origin.x-candidate.origin.x)>2.0 ||
       fabs(rec.defaultFrame.origin.y-candidate.origin.y)>2.0 ||
       fabs(rec.defaultFrame.size.width-candidate.size.width)>2.0 ||
       fabs(rec.defaultFrame.size.height-candidate.size.height)>2.0)return NO;
    if(rec.avoidedFrame.origin.y<88.0)return NO;
    CGFloat delta=rec.defaultFrame.origin.y-rec.avoidedFrame.origin.y;
    if(delta<=1.0 || delta>64.0)return NO;
    if(outFrame)*outFrame=rec.avoidedFrame;
    return YES;
}

static void HGAPadObserveSettledPortraitPlayerFrame(UIView *renderer,CGRect frame) {
    if(!renderer || !NSThread.isMainThread || !renderer.window)return;
    CGSize win=renderer.window.bounds.size;
    if(win.height<900.0 || win.width>=win.height)return;
    if(frame.size.width<=frame.size.height+1.0 || frame.size.height<120.0 ||
       fabs(frame.origin.x)>2.0 || frame.origin.y<88.0)return;
    UIView *canvas=HGAPlayerCanvas(renderer);
    if(!canvas || !CGAffineTransformIsIdentity(renderer.transform) ||
       !CGAffineTransformIsIdentity(canvas.transform))return;
    UIViewController *owner=HGAOwner(canvas);
    if(!HGAPadOwnerSupportsVideoLayout(owner) || !HGAPadOwnerInTabController(owner))return;
    CGSize page=canvas.bounds.size;
    if(page.width<600.0 || page.height<500.0 || fabs(page.width-win.width)>2.0 ||
       fabs(frame.size.width-page.width)>2.0)return;
    CGFloat centeredY=(page.height-frame.size.height)*0.5;
    if(centeredY<120.0 || frame.origin.y>centeredY+2.0 || centeredY-frame.origin.y>64.0)return;
    CGRect defaultFrame=CGRectMake(frame.origin.x,centeredY,frame.size.width,frame.size.height);
    id model=HGReadObjectGetter(canvas,"model");
    id playerComp=HGReadObjectGetter(HGReadObjectGetter(owner,"listPlayer"),"playerComponent");
    HGAPadStorePortraitAvoidance(canvas,win,defaultFrame,frame,model);
    if(model)HGAPadStorePortraitAvoidance(model,win,defaultFrame,frame,model);
    if(playerComp)HGAPadStorePortraitAvoidance(playerComp,win,defaultFrame,frame,model);
    HGAPadStorePortraitAvoidance(owner,win,defaultFrame,frame,model);
}

static void HGAPadSnapshotPortraitAvoidanceForController(UIViewController *controller) {
    if(!controller || !HGAPadOwnerInTabController(controller))return;
    UIView *root=controller.viewIfLoaded;
    UIWindow *win=root.window;
    if(!win)return;
    CGSize ws=win.bounds.size;
    if(ws.height<900.0 || ws.width>=ws.height)return;
    Class colCls=objc_lookUpClass("FQVCollectionView");
    Class cellViewCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
    if(!cellViewCls)return;
    for(UIView *node in HGADescendants(root,24)) {
        if(!colCls || ![node isKindOfClass:colCls] || ![node isKindOfClass:UICollectionView.class])continue;
        if(HGAOwner(node)!=controller)continue;
        for(UIView *sub in node.subviews) {
            if(![sub isKindOfClass:UICollectionViewCell.class] || sub.hidden)continue;
            for(UIView *desc in HGADescendants(sub,12)) {
                if(![desc isKindOfClass:cellViewCls] || desc.hidden)continue;
                UIView *renderer=HGAPadFindMountedRendererInCanvas(desc);
                if(renderer && !renderer.hidden && renderer.alpha>0.01)
                    HGAPadObserveSettledPortraitPlayerFrame(renderer,renderer.frame);
                break;
            }
        }
    }
}

static BOOL HGAPadCanvasAlreadyReconciledForPortrait(UIView *canvas,CGSize targetSize,BOOL inTabController) {
    if(!canvas)return NO;
    NSValue *resetVal=objc_getAssociatedObject(canvas,&HGAPadPortraitAvoidanceResetKey);
    if(!resetVal || fabs(resetVal.CGSizeValue.width-targetSize.width)>2.0 ||
       fabs(resetVal.CGSizeValue.height-targetSize.height)>2.0)return NO;
    UIView *renderer=HGAPadFindMountedRendererInCanvas(canvas);
    if(!renderer)return NO;
    CGRect rf=renderer.frame;
    if(rf.size.width>rf.size.height+1.0 && rf.size.height>=120.0) {
        if(rf.origin.y<88.0)return NO;
        if(inTabController) {
            CGFloat centeredY=(CGRectGetHeight(canvas.bounds)-rf.size.height)*0.5;
            if(fabs(rf.origin.y-centeredY)<=1.0)return NO;
        }
    }
    return YES;
}

static char HGAPadSplitAppearingKey, HGAPadSplitDismissedUntilKey, HGAPadSplitClipStateKey, HGAPadSplitSavedFrameKey;
static char HGAPadLastClosedSplitCommentKey, HGAPadPushedDramaTagKey;
static CFTimeInterval HGAPadDramaReturnGuardUntil;
static CGSize (*HGAPadOriginalVideoSize)(id,SEL);

static BOOL HGAPadHasSplitOffset(id ui) {
    SEL offset=sel_registerName("landscapeOffsetX");
    return HGAMethodHasEncoding(object_getClass(ui),offset,"d16@0:8") &&
        ((CGFloat(*)(id,SEL))objc_msgSend)(ui,offset)>0;
}

static void HGAStripLayerGeometryAnimations(CALayer *layer) {
    if(!layer)return;
    NSArray<NSString *> *keys=layer.animationKeys;
    for(NSString *key in keys) {
        BOOL geom=[key hasPrefix:@"bounds"] || [key hasPrefix:@"position"] || [key isEqual:@"frame"];
        if(!geom) {
            CAAnimation *anim=[layer animationForKey:key];
            if([anim isKindOfClass:CAPropertyAnimation.class]) {
                NSString *kp=((CAPropertyAnimation *)anim).keyPath;
                geom=[kp hasPrefix:@"bounds"] || [kp hasPrefix:@"position"] || [kp isEqual:@"frame"];
            }
        }
        if(geom)[layer removeAnimationForKey:key];
    }
    for(CALayer *sub in layer.sublayers) {
        NSArray<NSString *> *subKeys=sub.animationKeys;
        for(NSString *key in subKeys) {
            if([key hasPrefix:@"bounds"] || [key hasPrefix:@"position"] || [key isEqual:@"frame"])
                [sub removeAnimationForKey:key];
        }
    }
}

static void HGAStripViewExpandAnimations(UIView *view) {
    if(!view)return;
    HGAStripLayerGeometryAnimations(view.layer);
    Class playerCls=objc_lookUpClass("FQVPlayer");
    Class rendererCls=objc_lookUpClass("TTPlayerView");
    for(UIView *node in HGADescendants(view,32)) {
        if(node==view)continue;
        if((playerCls && [node isKindOfClass:playerCls]) ||
           (rendererCls && [node isKindOfClass:rendererCls]) ||
           HGAIsKnownMetalSurface(node))
            HGAStripLayerGeometryAnimations(node.layer);
    }
    UIView *cover=HGReadObjectGetter(view,"coverImageView");
    if([cover isKindOfClass:UIView.class])HGAStripLayerGeometryAnimations(cover.layer);
}

static UIViewController *HGAPadSplitScopeForOwner(UIViewController *owner) {
    if(!owner)return nil;
    UIViewController *parent=owner.parentViewController;
    Class detailCls=objc_lookUpClass("SSShortVideoDetailViewController");
    Class albumCls=objc_lookUpClass("SSShortVideoAlbumDetailViewController");
    if((detailCls && [parent isKindOfClass:detailCls]) || (albumCls && [parent isKindOfClass:albumCls]))
        return parent;
    return owner;
}

static UIViewController *HGAPadSplitOwnerForSecondary(UIViewController *secondary) {
    for(UIViewController *anc=secondary.parentViewController;anc;anc=anc.parentViewController) {
        if(HGAPadOwnerSupportsVideoLayout(anc))return anc;
    }
    return nil;
}

static UIViewController *HGAPadSplitSecondaryInController(UIViewController *owner,CGFloat *outSplitWidth) {
    UIViewController *scope=HGAPadSplitScopeForOwner(owner);
    if(!scope)return nil;
    UIWindow *win=scope.viewIfLoaded.window;
    for(UIViewController *p=scope.parentViewController;!win && p;p=p.parentViewController)
        win=p.viewIfLoaded.window;
    CGSize ws=win.bounds.size;
    if(ws.height<600.0 || ws.width<=ws.height)return nil;
    Class splitCls=objc_lookUpClass("FQVSplitSecondaryViewController");
    if(!splitCls)return nil;
    NSMutableArray<UIViewController *> *queue=[scope.childViewControllers mutableCopy];
    NSUInteger visited=0;
    while(queue.count && visited<24) {
        UIViewController *vc=queue.firstObject;
        [queue removeObjectAtIndex:0];
        visited++;
        if([vc isKindOfClass:splitCls]) {
            NSNumber *appearing=objc_getAssociatedObject(vc,&HGAPadSplitAppearingKey);
            if(appearing && !appearing.boolValue)continue;
            UIView *v=vc.viewIfLoaded;
            if(v && v.window==win && !v.hidden && v.alpha>0.01 && !CGRectIsEmpty(v.bounds)) {
                CGRect inWin=[v convertRect:v.bounds toView:win];
                CGFloat panelW=CGRectGetWidth(inWin);
                if(panelW>=180.0 && panelW<=ws.width*0.55) {
                    CGFloat minX=CGRectGetMinX(inWin);
                    if(minX>=ws.width*0.45 && minX<ws.width-60.0) {
                        if(outSplitWidth)*outSplitWidth=minX;
                        return vc;
                    }
                    if(appearing.boolValue) {
                        CGFloat splitW=ws.width-panelW;
                        if(splitW>=ws.width*0.45 && splitW<ws.width-60.0) {
                            if(outSplitWidth)*outSplitWidth=splitW;
                            return vc;
                        }
                    }
                }
            }
            continue;
        }
        if(vc.childViewControllers.count)[queue addObjectsFromArray:vc.childViewControllers];
    }
    return nil;
}

static BOOL HGAPadSplitRecentlyDismissed(UIViewController *owner) {
    UIViewController *scope=HGAPadSplitScopeForOwner(owner);
    NSNumber *until=objc_getAssociatedObject(owner,&HGAPadSplitDismissedUntilKey) ?:
        (scope && scope!=owner ? objc_getAssociatedObject(scope,&HGAPadSplitDismissedUntilKey) : nil);
    return until && CACurrentMediaTime()<until.doubleValue;
}

static BOOL HGAPadKeepFullscreenOnLandscapeSplitForOwner(UIViewController *owner,UIWindow *window,CGFloat *outSplitWidth) {
    if(!owner || !window || !HGAppearanceEnabled() || HGAppearanceFlag(@"player.landscapeSplitMovesVideo"))return NO;
    CGSize ws=window.bounds.size;
    if(ws.height<600.0 || ws.width<=ws.height)return NO;
    if(!HGAPadOwnerSupportsVideoLayout(owner) || HGAPadNativeListRotation(owner) ||
       HGAPadWindowHasNativeRotation(window))return NO;
    // splitUpdateViewOffsetX: resizes the player before the coordinator moves
    // the panel. Its previous minX can differ by an entire drag step.
    id ui=HGReadObjectGetter(HGReadObjectGetter(owner,"listPlayer"),"uiComponent");
    if(HGAPadOriginalVideoSize && [ui isKindOfClass:objc_lookUpClass("FQVShortVideoListVCUIComponent")] &&
       HGAPadHasSplitOffset(ui)) {
        CGSize pane=HGAPadOriginalVideoSize(ui,sel_registerName("videoSize"));
        if(pane.width>=ws.width*0.45 && pane.width<ws.width) {
            if(outSplitWidth)*outSplitWidth=pane.width;
            return YES;
        }
    }
    return HGAPadSplitSecondaryInController(owner,outSplitWidth)!=nil;
}

static BOOL HGAPadKeepFullscreenOnLandscapeSplit(UIView *canvas,CGFloat *outSplitWidth) {
    if(!canvas || !canvas.window)return NO;
    return HGAPadKeepFullscreenOnLandscapeSplitForOwner(HGAOwner(canvas),canvas.window,outSplitWidth);
}

static BOOL HGAPadShouldDisableFrameAnimation(UIView *view,CGRect previous,CGRect target) {
    UIWindow *win=view.window;
    if(!win || !NSThread.isMainThread || CGRectEqualToRect(previous,target))return NO;
    CGSize ws=win.bounds.size;
    if(ws.height<600.0 || ws.width<=ws.height || HGAPadWindowHasNativeRotation(win))return NO;
    UIView *canvas=HGAPlayerCanvas(view);
    UIViewController *owner=HGAOwner(canvas ?: view);
    if(HGAPadNativeListRotation(owner))return NO;
    if(HGAPadKeepFullscreenOnLandscapeSplit(canvas,NULL))return YES;
    if(target.size.width<ws.width*0.50)return NO;
    if(previous.size.width<10.0)return YES;
    if(fabs(previous.size.width-ws.height)<=14.0 && target.size.width>previous.size.width+40.0)return YES;
    if(!HGAPadSplitRecentlyDismissed(owner) &&
       target.size.width>previous.size.width+80.0 && target.size.height>previous.size.height+40.0)return YES;
    return NO;
}

static void HGAStripPadColdExpandIfNeeded(UIView *view) {
    UIWindow *win=view.window;
    if(!win || !NSThread.isMainThread)return;
    CGSize ws=win.bounds.size;
    if(ws.height<600.0 || ws.width<=ws.height || HGAPadWindowHasNativeRotation(win))return;
    UIView *canvas=HGAPlayerCanvas(view);
    UIViewController *owner=HGAOwner(canvas ?: view);
    if(HGAPadNativeListRotation(owner))return;
    BOOL keepSplitFull=HGAPadKeepFullscreenOnLandscapeSplit(canvas,NULL);
    if(!keepSplitFull && (HGAPadSplitRecentlyDismissed(owner) || HGAPadSplitSecondaryInController(owner,NULL)!=nil))return;
    CALayer *layer=view.layer;
    if(layer.animationKeys.count) {
        CALayer *pres=layer.presentationLayer;
        CGFloat modelW=CGRectGetWidth(layer.bounds);
        CGFloat presW=pres ? CGRectGetWidth(pres.bounds) : 0.0;
        if(keepSplitFull || (modelW>=ws.width*0.80 && presW>0.0 && presW<modelW-40.0)) {
            HGAStripViewExpandAnimations(view);
            return;
        }
    }
    if(keepSplitFull) {
        for(UIView *sub in view.subviews) {
            if(sub.layer.animationKeys.count)HGAStripLayerGeometryAnimations(sub.layer);
        }
    }
}

static CGRect HGAPadExpandSplitRect(CGRect rect,CGFloat splitW,CGSize fullPage,CGSize window) {
    if(splitW<window.width*0.45 || splitW>=window.width ||
       fullPage.width<window.width-2.0 || rect.size.width<=0 || rect.size.height<=0)return rect;
    // Full-split container / full-height rect anchored at x=0 with split width.
    if(fabs(rect.origin.x)<=2.0 && fabs(rect.size.width-splitW)<=14.0) {
        if(fabs(rect.origin.y)<=2.0 && fabs(rect.size.height-fullPage.height)<=160.0 &&
           rect.size.height>=fullPage.height-2.0)
            return CGRectMake(0,0,fullPage.width,rect.size.height);
        if(rect.size.width>rect.size.height+1.0) {
            CGFloat scale=MIN(fullPage.width/rect.size.width,fullPage.height/rect.size.height);
            CGSize fitted=CGSizeMake(rect.size.width*scale,rect.size.height*scale);
            return CGRectMake((fullPage.width-fitted.width)*0.5,(fullPage.height-fitted.height)*0.5,
                fitted.width,fitted.height);
        }
    }
    // Portrait / narrow video centered inside the left split pane: keep centered on full screen.
    if(rect.size.width<splitW-12.0 && fabs(CGRectGetMidX(rect)-splitW*0.5)<=14.0) {
        return CGRectMake((fullPage.width-rect.size.width)*0.5,rect.origin.y,rect.size.width,rect.size.height);
    }
    return rect;
}

static void HGAPadSetSplitClipOverride(UIView *view,BOOL desiredClips,BOOL active) {
    if(!view)return;
    NSArray<NSNumber *> *saved=objc_getAssociatedObject(view,&HGAPadSplitClipStateKey);
    if(!active) {
        if(saved.count==2) {
            BOOL orig=saved[0].boolValue, applied=saved[1].boolValue;
            if(view.clipsToBounds==applied)view.clipsToBounds=orig;
            objc_setAssociatedObject(view,&HGAPadSplitClipStateKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        return;
    }
    BOOL orig=saved.count==2 ? saved[0].boolValue : view.clipsToBounds;
    if(view.clipsToBounds!=desiredClips)view.clipsToBounds=desiredClips;
    objc_setAssociatedObject(view,&HGAPadSplitClipStateKey,@[@(orig),@(desiredClips)],OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

static BOOL HGAPadRendererHasOnlyMetalSubviews(UIView *renderer);
static void HGAPadSyncSplitPlayerFrames(UIView *canvas,UICollectionViewCell *cell,BOOL keepSplitFull,CGFloat splitW) {
    if(!canvas || !canvas.window)return;
    CGSize ws=canvas.window.bounds.size;
    Class playerCls=objc_lookUpClass("FQVPlayer");
    if(!playerCls)return;
    CGFloat fullW=ws.width;
    CGFloat fullH=CGRectGetHeight(canvas.bounds);
    BOOL narrowCanvas=CGRectGetWidth(canvas.bounds)<fullW-2.0;
    HGAPadSetSplitClipOverride(canvas,NO,keepSplitFull && narrowCanvas);
    if(cell)HGAPadSetSplitClipOverride(cell,YES,keepSplitFull && narrowCanvas);
    if(cell.contentView)HGAPadSetSplitClipOverride(cell.contentView,NO,keepSplitFull && narrowCanvas);

    for(UIView *child in canvas.subviews) {
        BOOL isPlayer=[child isKindOfClass:playerCls];
        UIView *nestedPlayer=nil;
        if(!isPlayer && child.class==UIView.class) {
            for(UIView *grand in child.subviews) {
                if([grand isKindOfClass:playerCls]){nestedPlayer=grand;break;}
            }
        }
        if(!isPlayer && !nestedPlayer)continue;
        NSArray<UIView *> *targets=nestedPlayer ? @[child,nestedPlayer] : @[child];
        if(keepSplitFull) {
            if(nestedPlayer)HGAPadSetSplitClipOverride(child,NO,YES);
            for(UIView *t in targets) {
                CGRect cur=t.frame;
                if(fabs(cur.origin.x)<=2.0 && fabs(cur.origin.y)<=2.0 &&
                   cur.size.width>=ws.width*0.45 && cur.size.width<fullW-2.0 &&
                   cur.size.height>=fullH-160.0) {
                    if(!objc_getAssociatedObject(t,&HGAPadSplitSavedFrameKey))
                        objc_setAssociatedObject(t,&HGAPadSplitSavedFrameKey,[NSValue valueWithCGRect:cur],OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                    CGRect target=CGRectMake(0,0,fullW,cur.size.height);
                    HGAStripLayerGeometryAnimations(t.layer);
                    t.frame=target;
                    [t setNeedsLayout];
                }
            }
        } else {
            if(nestedPlayer)HGAPadSetSplitClipOverride(child,NO,NO);
            for(UIView *t in targets) {
                NSValue *savedVal=objc_getAssociatedObject(t,&HGAPadSplitSavedFrameKey);
                if(!savedVal)continue;
                objc_setAssociatedObject(t,&HGAPadSplitSavedFrameKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                if(splitW>=ws.width*0.45 && splitW<fullW-40.0 && fabs(CGRectGetWidth(t.frame)-fullW)<=2.0) {
                    CGRect restored=t.frame;
                    restored.size.width=splitW;
                    t.frame=restored;
                    if([t isKindOfClass:playerCls]) {
                        HGAPadInvokeVoidIfPresent(t,"updatePlayerLayout");
                        HGAPadInvokeVoidIfPresent(t,"refreshPlayerViewLayout");
                        Class rendererCls=objc_lookUpClass("TTPlayerView");
                        for(UIView *sub in t.subviews) {
                            if(!rendererCls || ![sub isKindOfClass:rendererCls])continue;
                            CGRect sf=sub.frame;
                            if(sf.size.width>splitW+2.0 && sf.size.height>0) {
                                CGFloat scale=splitW/sf.size.width;
                                CGSize fitted=CGSizeMake(splitW,sf.size.height*scale);
                                sub.frame=CGRectMake(0,(t.bounds.size.height-fitted.height)*0.5,fitted.width,fitted.height);
                                if(HGAPadRendererHasOnlyMetalSubviews(sub)) {
                                    for(UIView *m in sub.subviews)m.frame=sub.bounds;
                                }
                            } else if(sf.size.width<splitW-12.0 && fabs(CGRectGetMidX(sf)-fullW*0.5)<=14.0) {
                                sub.frame=CGRectMake((splitW-sf.size.width)*0.5,sf.origin.y,sf.size.width,sf.size.height);
                            }
                        }
                    }
                    [t setNeedsLayout];
                }
            }
        }
    }
}

static BOOL HGAPadIsPushedDramaController(UIViewController *vc) {
    if(!vc || !HGAPadOwnerSupportsVideoLayout(vc) || HGAPadOwnerInTabController(vc))return NO;
    return vc.navigationController!=nil || vc.presentingViewController!=nil;
}

static UIViewController *HGAPadFindHomeTabController(UIWindow *window) {
    UIViewController *root=window.rootViewController;
    if(!root)return nil;
    Class tabCtrlCls=objc_lookUpClass("SSTabBarController");
    NSMutableArray<UIViewController *> *queue=[NSMutableArray arrayWithObject:root];
    NSUInteger visited=0;
    while(queue.count && visited<16) {
        UIViewController *vc=queue.firstObject;
        [queue removeObjectAtIndex:0];
        visited++;
        if((tabCtrlCls && [vc isKindOfClass:tabCtrlCls]) || [vc isKindOfClass:UITabBarController.class])
            return vc;
        if([vc isKindOfClass:UINavigationController.class]) {
            for(UIViewController *item in ((UINavigationController *)vc).viewControllers)
                if(![queue containsObject:item])[queue addObject:item];
        }
        for(UIViewController *child in vc.childViewControllers)
            if(![queue containsObject:child])[queue addObject:child];
    }
    return nil;
}

static BOOL HGAPadTopControllerIsPushedDrama(UIWindow *window) {
    UIViewController *root=window.rootViewController;
    if(!root)return NO;
    UIViewController *top=root;
    if([root isKindOfClass:UINavigationController.class])
        top=((UINavigationController *)root).topViewController ?: root;
    while(top.presentedViewController && !top.presentedViewController.isBeingDismissed)
        top=top.presentedViewController;
    if(HGAPadIsPushedDramaController(top))return YES;
    for(UIViewController *child in top.childViewControllers) {
        if(HGAPadIsPushedDramaController(child))return YES;
    }
    return NO;
}

static void HGAPadClearDramaReturnGuardOnTouch(UIWindow *window) {
    if(HGAPadDramaReturnGuardUntil>0 && window && !HGAPadTopControllerIsPushedDrama(window))
        HGAPadDramaReturnGuardUntil=0;
}

static UIViewController *HGAPadSplitHostedCommentController(UIViewController *secondary) {
    if(!secondary)return nil;
    NSMutableArray<UIViewController *> *queue=[secondary.childViewControllers mutableCopy];
    NSUInteger visited=0;
    while(queue.count && visited<12) {
        UIViewController *vc=queue.firstObject;
        [queue removeObjectAtIndex:0];
        visited++;
        if([HGAPanelKind(vc) isEqual:@"comment"])return vc;
        if(vc.childViewControllers.count)[queue addObjectsFromArray:vc.childViewControllers];
    }
    return nil;
}

static BOOL HGAPadCloseSplitCommentOnSecondary(UIViewController *secondary,UIWindow *fallbackWindow) {
    if(!secondary || !secondary.isViewLoaded)return NO;
    UIView *secView=secondary.view;
    UIWindow *win=secView.window ?: fallbackWindow;
    if(!win || secView.hidden || secView.alpha<=0.01)return NO;
    CGSize ws=win.bounds.size;
    if(ws.height<600.0 || ws.width<=ws.height)return NO;
    UIViewController *commentVC=HGAPadSplitHostedCommentController(secondary);
    if(!commentVC || !commentVC.isViewLoaded)return NO;
    CFTimeInterval now=CACurrentMediaTime();
    NSNumber *last=objc_getAssociatedObject(secondary,&HGAPadLastClosedSplitCommentKey);
    if(last && now-last.doubleValue<0.15)return NO;
    UIView *root=commentVC.view;
    UIButton *closeBtn=nil;
    CGFloat bestScore=CGFLOAT_MAX;
    for(UIView *node in HGADescendants(root,48)) {
        if(![node isKindOfClass:UIButton.class] || node.hidden || node.alpha<=0.01 || !node.userInteractionEnabled)
            continue;
        CGRect r=[node convertRect:node.bounds toView:root];
        if(CGRectGetMinX(r)<-2.0 || CGRectGetMinX(r)>48.0 ||
           CGRectGetMinY(r)<-2.0 || CGRectGetMinY(r)>48.0 ||
           CGRectGetWidth(r)<20.0 || CGRectGetWidth(r)>64.0 ||
           CGRectGetHeight(r)<20.0 || CGRectGetHeight(r)>64.0)continue;
        UIButton *btn=(UIButton *)node;
        __block BOOL hasHandler=btn.allTargets.count>0;
        if(!hasHandler) {
            [btn enumerateEventHandlers:^(UIAction * _Nullable action,id _Nullable target,SEL _Nullable sel,
                                          UIControlEvents events,BOOL *stop) {
                (void)events;
                if(action || (target && sel)){hasHandler=YES;*stop=YES;}
            }];
        }
        if(!hasHandler)continue;
        CGFloat score=CGRectGetMinX(r)+CGRectGetMinY(r);
        if(score<bestScore){bestScore=score;closeBtn=btn;}
    }
    if(!closeBtn)return NO;
    objc_setAssociatedObject(secondary,&HGAPadLastClosedSplitCommentKey,@(now),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    [UIView performWithoutAnimation:^{
        if(closeBtn.allTargets.count)
            [closeBtn sendActionsForControlEvents:UIControlEventTouchUpInside];
        else
            [closeBtn sendActionsForControlEvents:UIControlEventPrimaryActionTriggered];
    }];
    return YES;
}

static void HGAPadCloseHomeFeedSplitCommentsInWindow(UIWindow *window) {
    if(!window)return;
    CGSize ws=window.bounds.size;
    if(ws.height<600.0 || ws.width<=ws.height)return;
    UIViewController *tabCtrl=HGAPadFindHomeTabController(window);
    if(!tabCtrl)return;
    Class splitCls=objc_lookUpClass("FQVSplitSecondaryViewController");
    if(!splitCls)return;
    NSMutableArray<UIViewController *> *queue=[tabCtrl.childViewControllers mutableCopy];
    NSUInteger visited=0;
    while(queue.count && visited<48) {
        UIViewController *vc=queue.firstObject;
        [queue removeObjectAtIndex:0];
        visited++;
        if([vc isKindOfClass:splitCls]) {
            HGAPadCloseSplitCommentOnSecondary(vc,window);
            continue;
        }
        if(vc.childViewControllers.count)[queue addObjectsFromArray:vc.childViewControllers];
    }
}

static BOOL HGAPadReconcileShortVideoCellSubtree(UIView *cellOrCanvas);
static void HGAPadRepairCellPoster(UIView *canvas);
static void HGAPadRepairMountedMedia(UIView *player,BOOL attachment);

static void HGAPadReconcileOwnerSplitLayout(UIViewController *owner) {
    if(!owner || !owner.isViewLoaded || !owner.view.window)return;
    Class cellViewCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
    Class playerCls=objc_lookUpClass("FQVPlayer");
    if(!cellViewCls)return;
    for(UIView *node in HGADescendants(owner.view,96)) {
        if(![node isKindOfClass:cellViewCls])continue;
        HGAPadReconcileShortVideoCellSubtree(node);
        HGAPadRepairCellPoster(node);
        UIView *media=HGAViewGetter(node,"vPlayer",node);
        if(playerCls && [media isKindOfClass:playerCls])HGAPadRepairMountedMedia(media,YES);
        for(UIView *sub in HGADescendants(node,32)) {
            if([NSStringFromClass(sub.class) isEqual:@"TTPlayerView"] && !HGAppearancePlayerIsTransferring(sub))
                HGAApplyFullScreen(sub);
        }
        HGRefreshVideoBackdropForPlayer(node);
    }
}

static void HGAPadHandleSplitSecondaryLifecycle(UIViewController *secondary,SEL selector) {
    if(!secondary || !NSThread.isMainThread)return;
    UIViewController *owner=HGAPadSplitOwnerForSecondary(secondary);
    if(selector==@selector(viewWillAppear:) || selector==@selector(viewDidAppear:)) {
        objc_setAssociatedObject(secondary,&HGAPadSplitAppearingKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        UIWindow *win=secondary.viewIfLoaded.window ?: owner.viewIfLoaded.window;
        if(win && HGAPadSplitHostedCommentController(secondary)) {
            if(!HGAPadOwnerInTabController(secondary)) {
                HGAPadCloseHomeFeedSplitCommentsInWindow(win);
            } else if(HGAPadTopControllerIsPushedDrama(win) || CACurrentMediaTime()<HGAPadDramaReturnGuardUntil) {
                HGAPadCloseSplitCommentOnSecondary(secondary,win);
            }
        }
    } else if(selector==@selector(viewWillDisappear:) || selector==@selector(viewDidDisappear:)) {
        // An interactive close may reverse, and the final resize still belongs
        // to this split until the secondary actually leaves the screen.
        if(selector==@selector(viewDidDisappear:))
            objc_setAssociatedObject(secondary,&HGAPadSplitAppearingKey,@NO,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        if(selector==@selector(viewWillDisappear:) && owner) {
            NSNumber *until=@(CACurrentMediaTime()+0.80);
            objc_setAssociatedObject(owner,&HGAPadSplitDismissedUntilKey,until,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            UIViewController *scope=HGAPadSplitScopeForOwner(owner);
            if(scope && scope!=owner)
                objc_setAssociatedObject(scope,&HGAPadSplitDismissedUntilKey,until,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
    }
    if(owner)HGAPadReconcileOwnerSplitLayout(owner);
}

static UIWindow *HGAPadActiveWindowForHomeTab(void) {
    for(UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if(![scene isKindOfClass:UIWindowScene.class])continue;
        for(UIWindow *w in ((UIWindowScene *)scene).windows) {
            if(!w.hidden && w.bounds.size.height>=600.0 && w.bounds.size.width>w.bounds.size.height &&
               HGAPadFindHomeTabController(w))
                return w;
        }
    }
    return nil;
}

static void HGAPadHandleDramaControllerLifecycle(UIViewController *vc,SEL selector) {
    if(!vc || !NSThread.isMainThread)return;
    UIWindow *win=vc.viewIfLoaded.window ?: vc.navigationController.viewIfLoaded.window ?:
        vc.presentingViewController.viewIfLoaded.window ?: HGAPadActiveWindowForHomeTab();
    if(!win)return;
    CGSize ws=win.bounds.size;
    if(ws.height<600.0 || ws.width<=ws.height)return;
    BOOL pushedDrama=HGAPadIsPushedDramaController(vc);
    if(pushedDrama)
        objc_setAssociatedObject(vc,&HGAPadPushedDramaTagKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    BOOL wasPushedDrama=pushedDrama || [objc_getAssociatedObject(vc,&HGAPadPushedDramaTagKey) boolValue];
    if(wasPushedDrama && !HGAPadOwnerInTabController(vc)) {
        if(selector==@selector(viewWillAppear:)) {
            HGAPadCloseHomeFeedSplitCommentsInWindow(win);
        } else if(selector==@selector(viewWillDisappear:) || selector==@selector(viewDidDisappear:)) {
            BOOL leaving=vc.isMovingFromParentViewController || vc.isBeingDismissed ||
                (vc.navigationController ? ![vc.navigationController.viewControllers containsObject:vc] :
                 (!vc.presentingViewController && !vc.parentViewController));
            if(leaving) {
                HGAPadDramaReturnGuardUntil=CACurrentMediaTime()+0.65;
                HGAPadCloseHomeFeedSplitCommentsInWindow(win);
                __weak UIWindow *weakWin=win;
                dispatch_async(dispatch_get_main_queue(),^{
                    UIWindow *live=weakWin;
                    if(live && CACurrentMediaTime()<HGAPadDramaReturnGuardUntil && !HGAPadTopControllerIsPushedDrama(live))
                        HGAPadCloseHomeFeedSplitCommentsInWindow(live);
                });
            }
        }
    } else if(([vc isKindOfClass:objc_lookUpClass("SSVideoSeriesFeedViewController")] || HGAPadOwnerInTabController(vc)) &&
              (selector==@selector(viewWillAppear:) || selector==@selector(viewDidAppear:)) &&
              CACurrentMediaTime()<HGAPadDramaReturnGuardUntil) {
        HGAPadCloseHomeFeedSplitCommentsInWindow(win);
    }
}

static BOOL HGAPadLandscapeCenteringActive(void) {
    return HGAppearanceEnabled() && !HGAppearanceFlag(@"player.fullscreen");
}

static CGFloat HGAPadLandscapeCenteredTargetHeight(UIView *canvas,UIViewController *owner,CGSize page,CGSize window) {
    if(window.height<600.0 || window.width<=window.height)return page.height;
    if(fabs(page.height-window.height)<=2.0)return page.height;
    if(canvas && canvas.window) {
        CGRect full=HGALandscapeFeedFullCanvasRect(canvas);
        if(CGRectGetHeight(full)>page.height+0.75)return CGRectGetHeight(full);
        if(HGAPadOwnerInTabController(owner) && window.height-page.height>0.75 && window.height-page.height<=160.0 &&
           (HGIsEnabled(HGGlass) || HGAppearanceDockEnabled() ||
            (HGACleanPages.count && [HGACleanPages objectForKey:canvas.window].page!=nil)))
            return window.height;
    } else if(owner && HGAPadOwnerInTabController(owner) &&
              window.height-page.height>0.75 && window.height-page.height<=160.0 &&
              (HGIsEnabled(HGGlass) || HGAppearanceDockEnabled())) {
        return window.height;
    }
    return page.height;
}

// When landscape fill is OFF on iPad, keep wide horizontal videos vertically
// centered (symmetric top/bottom black bars) instead of pinned high by host
// bottom-bar avoidance.
static CGRect HGAPadCenterLandscapeWideRect(CGRect rect,CGSize page,CGSize window,CGFloat targetHeight) {
    if(!HGAPadLandscapeCenteringActive())return rect;
    if(window.height<600.0 || window.width<=window.height)return rect;
    if(page.width<window.width*0.50 || page.width>window.width+2.0 ||
       page.height<window.height-160.0 || page.height>window.height+2.0)return rect;
    if(rect.size.width<=rect.size.height+1.0)return rect;
    if(fabs(rect.origin.x)>2.0 || fabs(rect.size.width-page.width)>2.0)return rect;
    if(rect.size.height<120.0 || rect.size.height>=MIN(page.height,targetHeight)-4.0)return rect;
    if(rect.origin.y<-2.0 || CGRectGetMaxY(rect)>targetHeight+2.0)return rect;
    CGFloat centeredY=(targetHeight-rect.size.height)*0.5;
    if(fabs(rect.origin.y-centeredY)<=0.5)return rect;
    return CGRectMake(rect.origin.x,centeredY,rect.size.width,rect.size.height);
}

// 7.4.7 can reuse a left-anchored portrait-width video rect after the feed
// has turned. Compare with the settled page; centered video and intentional
// letterboxing already sized for that page keep their native geometry.
static CGRect HGAPadLandscapeVideoRect(CGRect native,CGSize page,CGSize window) {
    if(window.height<600 || window.width<=window.height || fabs(page.width-window.width)>1 ||
       window.height-page.height < -1 || window.height-page.height>120 ||
       fabs(native.origin.x)>1 || fabs(native.size.width-window.height)>1 ||
       native.size.width>=page.width-1 || native.size.height<=0) return native;
    CGFloat portraitPageHeight=window.width-(window.height-page.height);
    BOOL wholeHeight=fabs(native.size.height-page.height)<=1 || fabs(native.size.height-portraitPageHeight)<=1 ||
        fabs(native.size.height-window.width)<=1 || fabs(native.size.height-window.height)<=1;
    if(fabs(native.origin.y)<=1 && wholeHeight)
        return (CGRect){CGPointZero,page};
    CGFloat midY=CGRectGetMidY(native);
    BOOL centered=fabs(midY-page.height*0.5)<=1 || fabs(midY-portraitPageHeight*0.5)<=1 ||
        fabs(midY-window.width*0.5)<=1;
    // 7.4.7's horizontalVideoAvoidanceFrameFromDefaultFrame:model: shifts a
    // 16:9 horizontal video upward from vertical center while inheriting the
    // stale portrait width (window.height) anchored at x=0.
    BOOL topAvoidance=native.origin.y>=-1 && native.size.width>native.size.height &&
        CGRectGetMaxY(native)<=MAX(page.height,portraitPageHeight)+1;
    if(native.origin.y<-1 || (!centered && !topAvoidance))return native;
    CGFloat scale=MIN(page.width/native.size.width,page.height/native.size.height);
    CGSize fitted=CGSizeMake(native.size.width*scale,native.size.height*scale);
    return CGRectMake((page.width-fitted.width)*0.5,(page.height-fitted.height)*0.5,fitted.width,fitted.height);
}

static UIWindow *HGAPadResolveActiveMainWindow(CGSize preferredSize,BOOL requireLandscape,CGFloat matchWidth) {
    if(!NSThread.isMainThread)return nil;
    UIWindow *best=nil;
    NSInteger bestScore=NSIntegerMin;
    BOOL hasPreferred=MIN(preferredSize.width,preferredSize.height)>=600.0 &&
        fabs(preferredSize.width-preferredSize.height)>2.0;
    BOOL preferLandscape=preferredSize.width>preferredSize.height;
    for(UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if(![scene isKindOfClass:UIWindowScene.class])continue;
        UIWindowScene *winScene=(UIWindowScene *)scene;
        NSInteger sceneScore=(winScene.activationState==UISceneActivationStateForegroundActive) ? 100 :
            (winScene.activationState==UISceneActivationStateForegroundInactive ? 50 : 0);
        NSUInteger idx=0;
        for(UIWindow *w in winScene.windows) {
            idx++;
            if(!HGAPadIsMainContentWindow(w))continue;
            CGRect sr=HGAPadEffectiveSceneBounds(w);
            CGSize ws=CGRectIsNull(sr) ? w.bounds.size : sr.size;
            if(MIN(ws.width,ws.height)<600.0)continue;
            if(requireLandscape && ws.width<=ws.height)continue;
            if(matchWidth>0 && fabs(ws.width-matchWidth)>2.0)continue;
            NSInteger score=sceneScore+(NSInteger)idx;
            if(w.isKeyWindow)score+=20;
            if(hasPreferred && ((ws.width>ws.height)==preferLandscape))score+=40;
            if(score>=bestScore) {
                bestScore=score;
                best=w;
            }
        }
    }
    return best;
}

static UIWindow *HGAPadResolveOwnerWindow(UIViewController *owner,BOOL *outDetachedFallback) {
    if(outDetachedFallback)*outDetachedFallback=NO;
    if(!owner)return nil;
    UIWindow *window=owner.viewIfLoaded.window;
    for(UIViewController *parent=owner.parentViewController;!window && parent;parent=parent.parentViewController)
        window=parent.viewIfLoaded.window;
    if(!window)window=owner.navigationController.viewIfLoaded.window;
    if(!window)window=owner.presentingViewController.viewIfLoaded.window;
    if(window)return window;
    CGSize viewSize=owner.viewIfLoaded ? owner.viewIfLoaded.bounds.size : CGSizeZero;
    window=HGAPadResolveActiveMainWindow(viewSize,NO,0);
    if(window && outDetachedFallback)*outDetachedFallback=YES;
    return window;
}

static CGRect HGAPadDetachedLandscapePlayerFrame(UIView *player,CGRect frame) {
    if(!player || !NSThread.isMainThread || !HGAPadLandscapeCenteringActive() || HGAPadViewIsInPiP(player))return frame;
    if(frame.size.width<=frame.size.height+1.0 || fabs(frame.origin.x)>2.0 || frame.size.height<120.0)return frame;
    UIWindow *window=HGAPadResolveActiveMainWindow(CGSizeZero,YES,frame.size.width);
    if(!window || HGAPadWindowHasNativeRotation(window))return frame;
    CGRect sr=HGAPadEffectiveSceneBounds(window);
    CGSize scene=CGRectIsNull(sr) ? window.bounds.size : sr.size;
    if(scene.height<600.0 || scene.width<=scene.height || fabs(frame.size.width-scene.width)>2.0)return frame;
    return HGAPadCenterLandscapeWideRect(frame,scene,scene,scene.height);
}

static UIView *HGAPadEffectivePlayerPage(UIView *view,BOOL *outIsPlaceholder) {
    if(outIsPlaceholder)*outIsPlaceholder=NO;
    if(!view)return nil;
    UIView *canvas=HGAPlayerCanvas(view);
    if(canvas)return canvas;
    Class playerCls=objc_lookUpClass("FQVPlayer");
    UIView *media=(playerCls && [view isKindOfClass:playerCls]) ? view : view.superview;
    UIView *placeholder=HGPlayerPlaceholderPage(media);
    if(placeholder && placeholder.window) {
        CGSize ps=placeholder.bounds.size, ws=placeholder.window.bounds.size;
        if(fabs(ps.width-ws.width)<=2.0 && ws.height-ps.height>=-2.0 && ws.height-ps.height<=160.0) {
            if(outIsPlaceholder)*outIsPlaceholder=YES;
            return placeholder;
        }
    }
    return nil;
}

static CGRect HGAPadFeedPlayerRectWithSplitOption(UIView *view,CGRect native,BOOL allowSplitExpand) {
    if(native.size.width<120 || !NSThread.isMainThread || HGAPadViewIsInPiP(view)) return native;
    CGSize window=view.window.bounds.size;
    if(window.height>=900.0 && window.width<window.height) {
        if(native.size.width>native.size.height+1.0 && native.size.height>=120.0 && fabs(native.origin.x)<=2.0) {
            BOOL isPlaceholder=NO;
            UIView *canvas=HGAPadEffectivePlayerPage(view,&isPlaceholder);
            UIViewController *owner=canvas ? HGAOwner(canvas) : nil;
            BOOL inRotation=(!isPlaceholder && HGAPadNativeListRotation(owner)) ||
                HGAPadWindowHasNativeRotation(view.window);
            if(canvas && !isPlaceholder && inRotation && HGAPadOwnerSupportsVideoLayout(owner) &&
               HGAPadOwnerInTabController(owner) && !HGAppearancePlayerIsTransferring(view) &&
               fabs(native.size.width-CGRectGetWidth(canvas.bounds))<=2.0) {
                id model=HGReadObjectGetter(canvas,"model");
                id playerComp=HGReadObjectGetter(HGReadObjectGetter(owner,"listPlayer"),"playerComponent");
                CGRect cached=CGRectZero;
                if((model && HGAPadLookupPortraitAvoidance(model,window,native,model,YES,&cached)) ||
                   HGAPadLookupPortraitAvoidance(canvas,window,native,model,YES,&cached) ||
                   (playerComp && HGAPadLookupPortraitAvoidance(playerComp,window,native,model,YES,&cached)) ||
                   HGAPadLookupPortraitAvoidance(owner,window,native,model,YES,&cached)) {
                    return cached;
                }
            }
        }
        return native;
    }
    if(window.height<600 || window.width<=window.height) return native;
    BOOL isPlaceholder=NO;
    UIView *canvas=HGAPadEffectivePlayerPage(view,&isPlaceholder);
    if(!canvas)return native;
    UIViewController *owner=HGAOwner(canvas);
    if(!isPlaceholder && !HGAPadOwnerSupportsVideoLayout(owner)) return native;
    BOOL inRotation=!isPlaceholder && HGAPadNativeListRotation(owner);
    BOOL transferring=HGAppearancePlayerIsTransferring(view);
    CGFloat splitW=0;
    BOOL keepSplitFull=allowSplitExpand && !isPlaceholder && !inRotation && !transferring &&
        HGAPadKeepFullscreenOnLandscapeSplit(canvas,&splitW);
    if(!keepSplitFull && (native.size.width<300 || fabs(native.origin.x)>2)) return native;
    CGSize page=canvas.bounds.size;
    CGSize effectivePage=keepSplitFull ? CGSizeMake(window.width,page.height) : page;
    if((inRotation || transferring) &&
       !(HGAPadLandscapeCenteringActive() && native.size.width>native.size.height+1.0 &&
         fabs(native.size.width-effectivePage.width)<=2.0))
        return native;
    UIView *carrier=view;
    if([view isKindOfClass:objc_lookUpClass("TTPlayerView")]) {
        carrier=view.superview;
        if(![carrier isKindOfClass:objc_lookUpClass("FQVPlayer")])return native;
    }
    BOOL carrierWidthOK=(carrier==canvas) || fabs(CGRectGetWidth(carrier.bounds)-page.width)<=2 ||
        (isPlaceholder && CGRectIsEmpty(carrier.bounds)) ||
        (keepSplitFull && (fabs(CGRectGetWidth(carrier.bounds)-window.width)<=2 || fabs(CGRectGetWidth(carrier.bounds)-splitW)<=14));
    if(!carrierWidthOK ||
       !CGAffineTransformIsIdentity(carrier.transform) ||
       !CGAffineTransformIsIdentity(view.transform) || !CGAffineTransformIsIdentity(canvas.transform))return native;
    CGRect corrected=native;
    if(keepSplitFull) {
        corrected=HGAPadExpandSplitRect(corrected,splitW,effectivePage,window);
    }
    if(!inRotation && !transferring && !isPlaceholder &&
       corrected.size.width>=600 && fabs(corrected.size.width-window.height)<=1 &&
       fabs(effectivePage.width-window.width)<=1 && fabs(corrected.origin.x)<=2) {
        corrected=HGAPadLandscapeVideoRect(corrected,effectivePage,window);
    }
    CGFloat targetH=isPlaceholder ? window.height : HGAPadLandscapeCenteredTargetHeight(canvas,owner,effectivePage,window);
    return HGAPadCenterLandscapeWideRect(corrected,effectivePage,window,targetH);
}

static CGRect HGAPadFeedPlayerRect(UIView *view,CGRect native) {
    return HGAPadFeedPlayerRectWithSplitOption(view,native,YES);
}

static CGRect HGAPadCenterMetalInFullRenderer(UIView *renderer,CGRect picture,UIView *canvas,
                                              BOOL isPlaceholder,CGSize window,CGFloat targetWidth) {
    CGSize size=renderer.bounds.size;
    // Only center a shorter wide metal surface inside a top-anchored full-canvas
    // TTPlayerView. When TTPlayerView is already vertically positioned or sized
    // to the video itself, offsetting TTMetalView double-shifts and clips it.
    if(fabs(renderer.frame.origin.y)>2.0 || picture.size.height>=size.height-4.0)return picture;
    UIViewController *owner=HGAOwner(canvas);
    if(!isPlaceholder && !HGAPadOwnerSupportsVideoLayout(owner))return picture;
    CGFloat targetH=isPlaceholder ? window.height :
        HGAPadLandscapeCenteredTargetHeight(canvas,owner,CGSizeMake(targetWidth,canvas.bounds.size.height),window);
    CGRect centered=HGAPadCenterLandscapeWideRect(picture,size,window,targetH);
    if(renderer.clipsToBounds && CGRectGetMaxY(centered)>size.height+1.0)
        centered=HGAPadCenterLandscapeWideRect(picture,size,window,size.height);
    return centered;
}

static CGRect HGAPadMetalPictureRect(UIView *renderer,CGRect picture) {
    CGSize size=renderer.bounds.size;
    if(picture.size.width<120 || picture.size.height<=0 || HGAPadViewIsInPiP(renderer) ||
       ![renderer isKindOfClass:objc_lookUpClass("TTPlayerView")] || renderer.layer.mask)return picture;
    BOOL isPlaceholder=NO;
    UIView *canvas=HGAPadEffectivePlayerPage(renderer,&isPlaceholder);
    if(!canvas || !renderer.window)return picture;
    CGSize window=renderer.window.bounds.size;
    if(window.height<600 || window.width<=window.height)return picture;
    CGFloat splitW=0;
    BOOL keepSplitFull=!isPlaceholder && HGAPadKeepFullscreenOnLandscapeSplit(canvas,&splitW);
    if(!keepSplitFull && (picture.size.width<300 || fabs(picture.origin.x)>2))return picture;
    if(keepSplitFull && fabs(size.width-window.width)<=2.0) {
        CGRect expanded=HGAPadExpandSplitRect(picture,splitW,size,window);
        if(!CGRectEqualToRect(expanded,picture)) {
            if(fabs(size.height-canvas.bounds.size.height)<=2)
                return HGAPadCenterMetalInFullRenderer(renderer,expanded,canvas,NO,window,window.width);
            return expanded;
        }
    }
    if(!isPlaceholder && size.width>picture.size.width+1 && picture.size.width>=600 && fabs(picture.origin.x)<=2) {
        CGRect oldViewport=CGRectMake(0,0,picture.size.width,canvas.bounds.size.height);
        CGRect page=HGAPadFeedPlayerRect(renderer,oldViewport);
        if(fabs(page.size.width-size.width)<=1 && !CGRectEqualToRect(oldViewport,page)) {
            CGFloat previousHeight=window.width-(window.height-canvas.bounds.size.height);
            CGFloat mid=CGRectGetMidY(picture);
            BOOL fitsOldRenderer=fabs(picture.origin.y)<=1 && fabs(picture.size.height-size.height*picture.size.width/size.width)<=1;
            BOOL topAvoidance=picture.origin.y>=-1 && picture.size.width>picture.size.height &&
                CGRectGetMaxY(picture)<=MAX(size.height,previousHeight)+1;
            if(fitsOldRenderer || topAvoidance || fabs(mid-size.height/2)<=1 || fabs(mid-previousHeight/2)<=1 ||
               fabs(mid-window.width/2)<=1 || fabs(mid-window.height/2)<=1) {
                CGFloat scale=size.width/picture.size.width;
                if(picture.origin.y>1)scale=MIN(scale,size.height/picture.size.height);
                CGSize fitted=CGSizeMake(picture.size.width*scale,picture.size.height*scale);
                CGRect scaled=CGRectMake((size.width-fitted.width)/2,(size.height-fitted.height)/2,fitted.width,fitted.height);
                if(fabs(size.height-canvas.bounds.size.height)<=2)
                    return HGAPadCenterMetalInFullRenderer(renderer,scaled,canvas,NO,window,size.width);
                return scaled;
            }
        }
    }
    // Full-canvas TTPlayerView hosting a top-shifted wide TTMetalView subview.
    if(HGAPadLandscapeCenteringActive() && fabs(picture.origin.x)<=2 &&
       fabs(renderer.frame.origin.y)<=2 &&
       picture.size.height<size.height-4.0 &&
       (fabs(size.width-canvas.bounds.size.width)<=2 || (keepSplitFull && fabs(size.width-window.width)<=2)) &&
       (fabs(size.height-canvas.bounds.size.height)<=2 || (isPlaceholder && window.height-size.height>=-2 && window.height-size.height<=100)) &&
       fabs(picture.size.width-size.width)<=2) {
        return HGAPadCenterMetalInFullRenderer(renderer,picture,canvas,isPlaceholder,window,size.width);
    }
    return picture;
}

static BOOL HGAPadRendererHasOnlyMetalSubviews(UIView *renderer) {
    if(!renderer || !renderer.subviews.count)return NO;
    for(UIView *sub in renderer.subviews)
        if(!HGAIsKnownMetalSurface(sub))return NO;
    return YES;
}

// The engine can bind its render view before either it or the first cell has
// a window. By the time the feed is mounted the frame getters can already be
// correct while the actual render view and poster still carry the old rect.
static void HGAPadRepairCellPoster(UIView *canvas) {
    CGSize window=canvas.window.bounds.size;
    if(window.height<600 || window.width<=window.height ||
       canvas.bounds.size.width<window.width*0.50 || canvas.bounds.size.width>window.width+2)return;
    UIImageView *cover=HGReadObjectGetter(canvas,"coverImageView");
    if(![cover isKindOfClass:UIImageView.class] || cover.layer.mask || !CGAffineTransformIsIdentity(cover.transform))return;
    UIView *holder=cover.superview;
    [UIView performWithoutAnimation:^{
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        if(holder!=canvas) {
            if(holder.superview!=canvas || holder.class!=UIView.class || holder.subviews.count!=1 ||
               !CGAffineTransformIsIdentity(holder.transform)) {
                [CATransaction commit];
                return;
            }
            CGRect before=holder.frame, after=HGAPadFeedPlayerRect(canvas,before);
            if(!CGRectEqualToRect(before,after)) {
                BOOL fills=CGRectEqualToRect(cover.frame,holder.bounds);
                HGAStripLayerGeometryAnimations(holder.layer);
                holder.frame=after;
                if(fills) {
                    HGAStripLayerGeometryAnimations(cover.layer);
                    cover.frame=holder.bounds;
                }
            }
        }
        CGRect native=[holder convertRect:cover.frame toView:canvas];
        CGRect target=HGAPadFeedPlayerRect(canvas,native);
        if(!CGRectEqualToRect(target,native)) {
            HGAStripLayerGeometryAnimations(cover.layer);
            cover.frame=[canvas convertRect:target toView:holder];
        }
        [CATransaction commit];
    }];
}

static void HGAPadRepairMountedMedia(UIView *player,BOOL attachment) {
    if(!NSThread.isMainThread || HGAPadViewIsInPiP(player))return;
    CGSize window=player.window.bounds.size;
    if(MIN(window.width,window.height)<600)return;
    HGAPlayerFillState *state=HGAPlayerState(player,NO);
    if(window.width<=window.height) {
        if(state.checkedLandscapePage.width>0)state.checkedLandscapePage=CGSizeZero;
        return;
    }
    BOOL isPlaceholder=NO;
    UIView *canvas=HGAPadEffectivePlayerPage(player,&isPlaceholder);
    if(!canvas)return;
    if(isPlaceholder && CGRectIsEmpty(player.bounds) &&
       CGRectGetWidth(canvas.bounds)>=window.width*0.50 && CGRectGetHeight(canvas.bounds)>=window.height-160.0) {
        [UIView performWithoutAnimation:^{
            [CATransaction begin];
            [CATransaction setDisableActions:YES];
            HGAStripLayerGeometryAnimations(player.layer);
            player.frame=canvas.bounds;
            HGAStripLayerGeometryAnimations(player.layer);
            [CATransaction commit];
        }];
    }
    CGSize size=player.bounds.size;
    if(size.width<window.width*0.50 || size.width>window.width+2)return;
    UIViewController *owner=HGAOwner(canvas);
    BOOL inRotation=!isPlaceholder && HGAPadNativeListRotation(owner);
    BOOL transferring=HGAppearancePlayerIsTransferring(player);
    CGFloat splitW=0;
    BOOL keepSplitFull=!isPlaceholder && !inRotation && !transferring &&
        HGAPadKeepFullscreenOnLandscapeSplit(canvas,&splitW);
    BOOL wantsCenter=HGAPadLandscapeCenteringActive();
    if(!attachment && CGSizeEqualToSize(state.checkedLandscapePage,size)) {
        BOOL hasRepairableChild=NO;
        for(UIView *child in player.subviews) {
            CGRect f=child.frame;
            if(keepSplitFull && ((fabs(f.origin.x)<=2 && fabs(f.size.width-splitW)<=14) ||
               (f.size.width<splitW-12 && fabs(CGRectGetMidX(f)-splitW*0.5)<=14))) {
                hasRepairableChild=YES;break;
            }
            if(fabs(f.origin.x)>2)continue;
            if(!inRotation && !transferring && !isPlaceholder && fabs(f.size.width-window.height)<=1) {hasRepairableChild=YES;break;}
            if(wantsCenter && f.size.width>f.size.height+1.0 && fabs(f.size.width-size.width)<=2.0 &&
               f.size.height>=120.0 && f.size.height<window.height-4.0) {
                hasRepairableChild=YES;break;
            }
        }
        if(!hasRepairableChild)return;
    }
    BOOL sizeMatchesCanvas=CGSizeEqualToSize(canvas.bounds.size,size) ||
        (isPlaceholder && fabs(size.width-window.width)<=2.0 &&
         window.height-size.height>=-2.0 && window.height-size.height<=100.0) ||
        (keepSplitFull && fabs(size.width-window.width)<=2.0 && fabs(size.height-canvas.bounds.size.height)<=2.0);
    if((!isPlaceholder && !HGAPadOwnerSupportsVideoLayout(owner)) || !sizeMatchesCanvas)return;
    if((inRotation || transferring) && !wantsCenter)return;
    if(!inRotation && !transferring)HGAPlayerState(player,YES).checkedLandscapePage=size;
    UIView *cover=HGReadObjectGetter(player,"coverImageView");
    Class rendererClass=objc_lookUpClass("TTPlayerView");
    __block CGRect updatedRendererFrame=CGRectNull;
    void (^applyRepair)(void) = ^{
        for(UIView *child in player.subviews) {
            CGRect current=child.frame;
            BOOL renderer=[child isKindOfClass:rendererClass];
            if(!CGAffineTransformIsIdentity(child.transform))continue;
            BOOL eligibleTarget=renderer || child==cover || [cover isDescendantOfView:child] ||
                child==HGReadObjectGetter(player,"playerViewMaskView") || child==HGReadObjectGetter(player,"playerViewContainerView");
            BOOL stalePortraitWidth=!inRotation && !transferring && !isPlaceholder &&
                fabs(current.size.width-window.height)<=1 && fabs(current.origin.x)<=1;
            BOOL splitCandidate=keepSplitFull && ((fabs(current.size.width-splitW)<=14 && fabs(current.origin.x)<=2) ||
                (current.size.width<splitW-12 && fabs(CGRectGetMidX(current)-splitW*0.5)<=14));
            BOOL wideLandscapeCandidate=wantsCenter && current.size.width>current.size.height+1.0 &&
                fabs(current.origin.x)<=2.0 && fabs(current.size.width-size.width)<=2.0;
            if(eligibleTarget && (stalePortraitWidth || splitCandidate || wideLandscapeCandidate)) {
                CGRect target=HGAPadFeedPlayerRect(renderer ? child : player,current);
                if(!CGRectEqualToRect(current,target)) {
                    BOOL posterFills=cover.superview==child && CGRectEqualToRect(cover.frame,child.bounds);
                    if(!inRotation)HGAStripLayerGeometryAnimations(child.layer);
                    child.frame=target;
                    if(posterFills) {
                        if(!inRotation)HGAStripLayerGeometryAnimations(cover.layer);
                        cover.frame=child.bounds;
                    }
                    [child setNeedsLayout];
                    if(renderer)updatedRendererFrame=target;
                }
            }
            if(renderer && HGAPadRendererHasOnlyMetalSubviews(child)) {
                for(UIView *surface in child.subviews) {
                    if(!surface.layer.mask && CGAffineTransformIsIdentity(surface.transform)) {
                        CGRect old=surface.frame, fitted=HGAPadMetalPictureRect(child,old);
                        if(!CGRectEqualToRect(old,fitted)) {
                            if(!inRotation)HGAStripLayerGeometryAnimations(surface.layer);
                            surface.frame=fitted;
                        }
                    }
                }
            }
        }
    };
    if(inRotation) {
        applyRepair();
    } else {
        [UIView performWithoutAnimation:^{
            [CATransaction begin];
            [CATransaction setDisableActions:YES];
            applyRepair();
            [CATransaction commit];
        }];
    }
    if(!CGRectIsNull(updatedRendererFrame) && !keepSplitFull && !isPlaceholder) {
        UIView *hud=HGAViewGetter(canvas,"vPlayerControlView",canvas);
        SEL setFrameSel=sel_registerName("setPlayerViewFrame:");
        if(hud && HGAMethodHasEncoding(object_getClass(hud),setFrameSel,"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16")) {
            if(inRotation) {
                ((void(*)(id,SEL,CGRect))objc_msgSend)(hud,setFrameSel,updatedRendererFrame);
            } else {
                [UIView performWithoutAnimation:^{
                    ((void(*)(id,SEL,CGRect))objc_msgSend)(hud,setFrameSel,updatedRendererFrame);
                }];
            }
        }
    }
}

static BOOL HGAPadSuperviewHasConstraintsForView(UIView *superview,UIView *child) {
    for(NSLayoutConstraint *c in superview.constraints)
        if(c.firstItem==child || c.secondItem==child)return YES;
    return NO;
}

static void HGAPadSyncPlaceholderController(UIViewController *controller) {
    if(!NSThread.isMainThread || !controller || !controller.isViewLoaded)return;
    UIView *root=controller.view;
    UIView *player=HGReadObjectGetter(controller,"playerView");
    Class playerCls=objc_lookUpClass("FQVPlayer");
    if(!playerCls || ![player isKindOfClass:playerCls] || player.superview!=root || HGAPadViewIsInPiP(player))return;
    // 7.4.7's bindPlayer: leaves translatesAutoresizingMaskIntoConstraints=NO
    // via Masonry while PlaceholderVC relies on autoresizingMask+frame. Restore
    // autoresizing translation when PlaceholderVC owns no constraints on it so
    // AutoLayout cannot transiently collapse FQVPlayer to CGRectZero.
    if(!player.translatesAutoresizingMaskIntoConstraints &&
       !HGAPadSuperviewHasConstraintsForView(root,player)) {
        player.translatesAutoresizingMaskIntoConstraints=YES;
    }
    CGRect targetBounds=root.bounds;
    if(!CGRectIsEmpty(targetBounds) && !CGRectEqualToRect(player.frame,targetBounds)) {
        [UIView performWithoutAnimation:^{
            [CATransaction begin];
            [CATransaction setDisableActions:YES];
            HGAStripLayerGeometryAnimations(player.layer);
            player.frame=targetBounds;
            HGAStripLayerGeometryAnimations(player.layer);
            [CATransaction commit];
        }];
    }
    if(player.window) {
        HGAPadRepairMountedMedia(player,YES);
        if(HGAppearanceFlag(@"player.fullscreen") && HGAPlayerLandscapeSize(player.window.bounds.size)) {
            Class renderCls=objc_lookUpClass("TTPlayerView");
            for(UIView *sub in player.subviews) {
                if(renderCls && [sub isKindOfClass:renderCls] && !HGAppearancePlayerIsTransferring(sub))
                    HGAApplyFullScreen(sub);
            }
        }
        HGRefreshVideoBackdropForPlayer(player);
    } else if(HGAPadLandscapeCenteringActive()) {
        Class renderCls=objc_lookUpClass("TTPlayerView");
        [UIView performWithoutAnimation:^{
            [CATransaction begin];
            [CATransaction setDisableActions:YES];
            for(UIView *sub in player.subviews) {
                if(!renderCls || ![sub isKindOfClass:renderCls] || !CGAffineTransformIsIdentity(sub.transform))continue;
                CGRect current=sub.frame;
                CGRect centered=HGAPadDetachedLandscapePlayerFrame(player,current);
                if(!CGRectEqualToRect(current,centered)) {
                    HGAStripLayerGeometryAnimations(sub.layer);
                    sub.frame=centered;
                    HGAStripLayerGeometryAnimations(sub.layer);
                }
                if(HGAPadRendererHasOnlyMetalSubviews(sub) && fabs(sub.frame.origin.y)<=2.0 &&
                   fabs(sub.bounds.size.width-root.bounds.size.width)<=2.0 &&
                   fabs(sub.bounds.size.height-root.bounds.size.height)<=2.0) {
                    for(UIView *surface in sub.subviews) {
                        if(surface.layer.mask || !CGAffineTransformIsIdentity(surface.transform))continue;
                        CGRect old=surface.frame;
                        if(old.size.height>=sub.bounds.size.height-4.0)continue;
                        CGRect fitted=HGAPadDetachedLandscapePlayerFrame(player,old);
                        if(!CGRectEqualToRect(old,fitted)) {
                            HGAStripLayerGeometryAnimations(surface.layer);
                            surface.frame=fitted;
                            HGAStripLayerGeometryAnimations(surface.layer);
                        }
                    }
                }
            }
            [CATransaction commit];
        }];
    }
}

#include "PadVideoPaging.h"

static BOOL HGAPadReconcileShortVideoCellSubtree(UIView *cellOrCanvas) {
    static BOOL reconcilingCellSubtree=NO;
    if(!cellOrCanvas || reconcilingCellSubtree)return NO;
    UIViewController *owner=HGAOwner(cellOrCanvas);
    BOOL inRotation=HGAPadNativeListRotation(owner);
    Class cellViewCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
    Class playerCls=objc_lookUpClass("FQVPlayer");
    Class baseControlCls=objc_lookUpClass("FQVShortVideoVPlayerControlView");
    if(!cellViewCls)return NO;
    UICollectionViewCell *cell=[cellOrCanvas isKindOfClass:UICollectionViewCell.class] ? (UICollectionViewCell *)cellOrCanvas : nil;
    UIView *canvas=[cellOrCanvas isKindOfClass:cellViewCls] ? cellOrCanvas : nil;
    if(!cell && canvas) {
        for(UIView *p=canvas.superview;p;p=p.superview) {
            if([p isKindOfClass:UICollectionViewCell.class]){cell=(UICollectionViewCell *)p;break;}
        }
    }
    CGRect targetBounds=cell ? cell.bounds : (canvas.superview ? canvas.superview.bounds : CGRectZero);
    CGFloat targetW=CGRectGetWidth(targetBounds),targetH=CGRectGetHeight(targetBounds);
    UIWindow *win=cellOrCanvas.window;
    CGSize ws=win ? win.bounds.size : CGSizeZero;
    if(!HGAPadRootViewportMatchesWindow(targetW,targetH,ws.width,ws.height))return NO;
    static char HGAPadCellBurstKey;
    UIView *burstTarget=canvas ?: (UIView *)cell;
    NSMutableDictionary *burst=objc_getAssociatedObject(burstTarget,&HGAPadCellBurstKey);
    CFTimeInterval now=CACurrentMediaTime();
    NSString *sizeTag=[NSString stringWithFormat:@"%.0fx%.0f",round(targetW),round(targetH)];
    if(burst && [burst[@"size"] isEqual:sizeTag] && now-[burst[@"start"] doubleValue]<0.18 &&
       [burst[@"count"] unsignedIntegerValue]>=6) {
        return NO;
    }
    __block BOOL changed=NO;
    void (^reconcileBlock)(void) = ^{
        if(cell && !CGRectEqualToRect(cell.contentView.frame,cell.bounds)) {
            cell.contentView.frame=cell.bounds;
            changed=YES;
        }
        NSArray<UIView *> *candidates=canvas ? @[canvas] : HGADescendants(cell,12);
        for(UIView *sub in candidates) {
            if(![sub isKindOfClass:cellViewCls])continue;
            if(fabs(sub.frame.origin.x)<1.0 && fabs(sub.frame.origin.y)<1.0 &&
               CGRectGetWidth(sub.frame)>=600.0 && CGRectGetHeight(sub.frame)>=200.0 &&
               (fabs(CGRectGetWidth(sub.frame)-targetW)>2.0 || fabs(CGRectGetHeight(sub.frame)-targetH)>2.0)) {
                sub.frame=CGRectMake(0,0,targetW,targetH);
                changed=YES;
            }
            CGRect cvBounds=sub.bounds;
            if(CGRectGetWidth(cvBounds)<600.0 || CGRectGetHeight(cvBounds)<500.0)continue;
            NSValue *prevCellSizeVal=objc_getAssociatedObject(sub,&HGAPadCellViewportSizeKey);
            CGSize prevCellSize=prevCellSizeVal ? prevCellSizeVal.CGSizeValue : CGSizeZero;
            BOOL portraitBounds=CGRectGetWidth(cvBounds)<CGRectGetHeight(cvBounds)-2.0;
            if(!portraitBounds) {
                objc_setAssociatedObject(sub,&HGAPadPortraitAvoidanceResetKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
            objc_setAssociatedObject(sub,&HGAPadCellViewportSizeKey,[NSValue valueWithCGSize:cvBounds.size],
                                     OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            NSValue *resetSizeVal=objc_getAssociatedObject(sub,&HGAPadPortraitAvoidanceResetKey);
            BOOL alreadyResetForSize=resetSizeVal &&
                fabs(resetSizeVal.CGSizeValue.width-cvBounds.size.width)<=2.0 &&
                fabs(resetSizeVal.CGSizeValue.height-cvBounds.size.height)<=2.0;
            UIViewController *subOwner=HGAOwner(sub);
            BOOL fromLandscape=(prevCellSize.width>prevCellSize.height+2.0) ||
                (inRotation && HGAPadPreviousRotationWasLandscape(subOwner));
            BOOL enteredPortraitFromLandscape=portraitBounds && fromLandscape && !alreadyResetForSize;
            CGFloat splitW=0;
            BOOL keepSplitFull=!inRotation && HGAPadKeepFullscreenOnLandscapeSplit(sub,&splitW);
            BOOL splitVisible=keepSplitFull || (!inRotation && HGAPadSplitSecondaryInController(subOwner,&splitW)!=nil);
            if(!inRotation)HGAPadSyncSplitPlayerFrames(sub,cell,keepSplitFull,splitW);
            BOOL cellChildrenChanged=NO;
            for(UIView *child in sub.subviews) {
                BOOL isControl=HGAIsBottomControl(child) || (baseControlCls && [child isKindOfClass:baseControlCls]);
                BOOL isPlayer=playerCls && [child isKindOfClass:playerCls];
                BOOL isPlainWrapper=(child.class==UIView.class);
                if(!(isControl || isPlayer || isPlainWrapper))continue;
                if(!splitVisible &&
                   fabs(child.frame.origin.x)<1.0 && fabs(child.frame.origin.y)<1.0 &&
                   CGRectGetWidth(child.frame)>=600.0 && CGRectGetHeight(child.frame)>=200.0 &&
                   (fabs(CGRectGetWidth(child.frame)-CGRectGetWidth(cvBounds))>2.0 ||
                    fabs(CGRectGetHeight(child.frame)-CGRectGetHeight(cvBounds))>2.0)) {
                    if(!inRotation)HGAStripLayerGeometryAnimations(child.layer);
                    child.frame=cvBounds;
                    [child setNeedsLayout];
                    if(isControl && !HGALayoutReceiver)[child layoutIfNeeded];
                    cellChildrenChanged=YES;
                } else if(isControl && enteredPortraitFromLandscape && !splitVisible) {
                    [child setNeedsLayout];
                    if(!HGALayoutReceiver)[child layoutIfNeeded];
                }
                if(isPlayer) {
                    if(cellChildrenChanged) {
                        HGAPadInvokeVoidIfPresent(child,"updatePlayerLayout");
                        HGAPadInvokeVoidIfPresent(child,"refreshPlayerViewLayout");
                        [child setNeedsLayout];
                        if(!HGALayoutReceiver)[child layoutIfNeeded];
                    }
                    HGAPadRepairMountedMedia(child,keepSplitFull);
                } else if(isPlainWrapper && playerCls) {
                    for(UIView *grand in child.subviews) {
                        if(![grand isKindOfClass:playerCls])continue;
                        if(!splitVisible &&
                           fabs(grand.frame.origin.x)<1.0 && fabs(grand.frame.origin.y)<1.0 &&
                           CGRectGetWidth(grand.frame)>=600.0 && CGRectGetHeight(grand.frame)>=200.0 &&
                           (fabs(CGRectGetWidth(grand.frame)-CGRectGetWidth(cvBounds))>2.0 ||
                            fabs(CGRectGetHeight(grand.frame)-CGRectGetHeight(cvBounds))>2.0)) {
                            if(!inRotation)HGAStripLayerGeometryAnimations(grand.layer);
                            grand.frame=cvBounds;
                            HGAPadInvokeVoidIfPresent(grand,"updatePlayerLayout");
                            HGAPadInvokeVoidIfPresent(grand,"refreshPlayerViewLayout");
                            [grand setNeedsLayout];
                            if(!HGALayoutReceiver)[grand layoutIfNeeded];
                            cellChildrenChanged=YES;
                        }
                        HGAPadRepairMountedMedia(grand,keepSplitFull);
                    }
                }
            }
            if(enteredPortraitFromLandscape) {
                objc_setAssociatedObject(sub,&HGAPadPortraitAvoidanceResetKey,[NSValue valueWithCGSize:cvBounds.size],
                                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                id playerComp=HGReadObjectGetter(HGReadObjectGetter(subOwner,"listPlayer"),"playerComponent");
                HGAPadInvokeVoidIfPresent(playerComp,"resetHorizontalVideoAvoidance");
                HGAPadInvokeVoidIfPresent(sub,"resetHorizontalVideoAvoidance");
                cellChildrenChanged=YES;
            }
            if(inRotation && portraitBounds && HGAPadOwnerInTabController(subOwner)) {
                UIView *renderer=HGAPadFindMountedRendererInCanvas(sub);
                if(renderer && !HGAppearancePlayerIsTransferring(renderer) &&
                   CGAffineTransformIsIdentity(renderer.transform)) {
                    CGRect cur=renderer.frame;
                    CGRect target=HGAPadFeedPlayerRect(renderer,cur);
                    if(!CGRectEqualToRect(cur,target)) {
                        renderer.frame=target;
                        [renderer setNeedsLayout];
                        UIView *hud=HGAViewGetter(sub,"vPlayerControlView",sub);
                        SEL setFrameSel=sel_registerName("setPlayerViewFrame:");
                        if(hud && HGAMethodHasEncoding(object_getClass(hud),setFrameSel,"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16"))
                            ((void(*)(id,SEL,CGRect))objc_msgSend)(hud,setFrameSel,target);
                        cellChildrenChanged=YES;
                    }
                }
            }
            if(changed || cellChildrenChanged) {
                HGAPadInvokeVoidIfPresent(sub,"updatePlayerSuperViewLayout");
                HGAPadInvokeVoidIfPresent(sub,"layoutVideoView");
                HGAPadInvokeVoidIfPresent(sub,"refreshCellViewLayoutForResizing");
                if(!inRotation)HGAPadRepairCellPoster(sub);
                if(HGAppearanceFlag(@"player.fullscreen") && sub.window && HGAPlayerLandscapeSize(sub.window.bounds.size)) {
                    for(UIView *node in HGADescendants(sub,24))
                        if([NSStringFromClass(node.class) isEqual:@"TTPlayerView"] && !HGAppearancePlayerIsTransferring(node))
                            HGAApplyFullScreen(node);
                }
                if(HGALayoutReceiver!=sub)[sub setNeedsLayout];
                changed=YES;
            }
        }
    };
    reconcilingCellSubtree=YES;
    @try {
        if(inRotation) {
            reconcileBlock();
        } else {
            [UIView performWithoutAnimation:^{
                [CATransaction begin];
                [CATransaction setDisableActions:YES];
                reconcileBlock();
                [CATransaction commit];
            }];
        }
    } @finally {
        reconcilingCellSubtree=NO;
    }
    if(changed && burstTarget) {
        if(!burst || ![burst[@"size"] isEqual:sizeTag] || now-[burst[@"start"] doubleValue]>=0.18) {
            burst=[@{@"size":sizeTag,@"start":@(now),@"count":@1} mutableCopy];
            objc_setAssociatedObject(burstTarget,&HGAPadCellBurstKey,burst,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        } else {
            burst[@"count"]=@([burst[@"count"] unsignedIntegerValue]+1);
        }
    }
    return changed;
}

// The first cell may be detached when the host caches a video frame. The
// owning list already knows its scene and the page height reserved for tabs.
static CGRect HGAPadInitialVideoRect(id component,id model,CGRect native) {
    if(native.size.width<120 || !NSThread.isMainThread)return native;
    UIViewController *owner=HGReadObjectGetter(component,"viewController");
    if(!HGAPadOwnerSupportsVideoLayout(owner))return native;
    BOOL detachedFallback=NO;
    UIWindow *window=HGAPadResolveOwnerWindow(owner,&detachedFallback);
    if(detachedFallback && HGAPadWindowHasNativeRotation(window))return native;
    CGRect sceneRect=HGAPadEffectiveSceneBounds(window);
    CGSize scene=CGRectIsNull(sceneRect) ? window.bounds.size : sceneRect.size;
    if(detachedFallback && owner.viewIfLoaded) {
        CGSize rs=owner.viewIfLoaded.bounds.size;
        if(MIN(rs.width,rs.height)>=600.0 && fabs(rs.width-rs.height)>2.0 &&
           (rs.width>rs.height)!=(scene.width>scene.height))return native;
    }
    if(scene.height>=900.0 && scene.width<scene.height) {
        if(native.size.width>native.size.height+1.0 && native.size.height>=120.0 && fabs(native.origin.x)<=2.0 &&
           HGAPadNativeListRotation(owner) && HGAPadOwnerInTabController(owner)) {
            CGRect cached=CGRectZero;
            if((model && HGAPadLookupPortraitAvoidance(model,scene,native,model,YES,&cached)) ||
               HGAPadLookupPortraitAvoidance(component,scene,native,model,YES,&cached) ||
               HGAPadLookupPortraitAvoidance(owner,scene,native,model,YES,&cached))
                return cached;
        }
        return native;
    }
    if(scene.height<600 || scene.width<=scene.height)return native;
    BOOL inRotation=HGAPadNativeListRotation(owner);
    CGFloat splitW=0;
    BOOL keepSplitFull=!inRotation && HGAPadKeepFullscreenOnLandscapeSplitForOwner(owner,window,&splitW);
    if(!keepSplitFull && (native.size.width<300 || fabs(native.origin.x)>2))return native;
    id params=HGReadObjectGetter(component,"canvasParams");
    SEL sizeGetter=sel_registerName("videoSize");
    Method method=class_getInstanceMethod(object_getClass(params),sizeGetter);
    CGSize measured=CGSizeZero;
    BOOL hasMeasured=method && !strcmp(method_getTypeEncoding(method),"{CGSize=dd}16@0:8");
    if(hasMeasured)measured=((CGSize(*)(id,SEL))objc_msgSend)(params,sizeGetter);
    if(keepSplitFull) {
        CGSize rootSize=owner.viewIfLoaded ? owner.viewIfLoaded.bounds.size : scene;
        CGFloat pageH=scene.height;
        if(hasMeasured && measured.height>=500.0)
            pageH=HGAPadPageHeight(scene.width,scene.height,measured.height);
        else if(rootSize.height>=scene.height-160.0 && rootSize.height<=scene.height+2.0)
            pageH=rootSize.height;
        CGSize fullPage=CGSizeMake(scene.width,pageH);
        CGRect expanded=HGAPadExpandSplitRect(native,splitW,fullPage,scene);
        CGFloat targetH=HGAPadLandscapeCenteredTargetHeight(nil,owner,fullPage,scene);
        return HGAPadCenterLandscapeWideRect(expanded,fullPage,scene,targetH);
    }
    if(!inRotation && native.size.width>=600 && fabs(native.size.width-scene.height)<=1 &&
       hasMeasured && (fabs(measured.width-scene.width)<=1 || fabs(measured.width-scene.height)<=1)) {
        CGSize page=CGSizeMake(scene.width,HGAPadPageHeight(scene.width,scene.height,measured.height));
        CGRect corrected=HGAPadLandscapeVideoRect(native,page,scene);
        CGFloat targetH=HGAPadLandscapeCenteredTargetHeight(nil,owner,page,scene);
        return HGAPadCenterLandscapeWideRect(corrected,page,scene,targetH);
    }
    if(HGAPadLandscapeCenteringActive() && native.size.width>native.size.height+1.0 &&
       (!inRotation || fabs(native.size.width-scene.width)<=2.0)) {
        CGSize rootSize=owner.viewIfLoaded ? owner.viewIfLoaded.bounds.size : CGSizeZero;
        CGFloat pageW=(rootSize.width>=scene.width*0.50 && rootSize.width<=scene.width+2.0) ? rootSize.width : scene.width;
        if(fabs(native.size.width-pageW)>2.0 && native.size.width>=scene.width*0.50 && native.size.width<=scene.width+2.0)
            pageW=native.size.width;
        CGFloat pageH=scene.height;
        if(hasMeasured && measured.height>=500.0)
            pageH=HGAPadPageHeight(scene.width,scene.height,measured.height);
        else if(rootSize.height>=scene.height-160.0 && rootSize.height<=scene.height+2.0)
            pageH=rootSize.height;
        CGSize page=CGSizeMake(pageW,pageH);
        CGFloat targetH=HGAPadLandscapeCenteredTargetHeight(nil,owner,page,scene);
        return HGAPadCenterLandscapeWideRect(native,page,scene,targetH);
    }
    return native;
}

// 7.4.7's horizontalVideoAvoidanceFrameFromDefaultFrame:model: can pin a 16:9
// horizontal video to y=0 (overlapping the status bar and top channel pills)
// after rotating from landscape back to portrait on iPad, and in landscape
// shifts wide videos upward from vertical center when landscape fill is OFF.
static CGRect HGAPadAvoidanceFrame(id component,id model,CGRect defaultFrame,CGRect result) {
    if(!NSThread.isMainThread || CGRectIsEmpty(defaultFrame) || CGRectIsEmpty(result))return result;
    UIViewController *owner=HGReadObjectGetter(component,"viewController");
    if(!HGAPadOwnerSupportsVideoLayout(owner))return result;
    BOOL detachedFallback=NO;
    UIWindow *window=HGAPadResolveOwnerWindow(owner,&detachedFallback);
    if(detachedFallback && HGAPadWindowHasNativeRotation(window))return result;
    CGSize win=window ? window.bounds.size : CGSizeZero;
    if(detachedFallback && owner.viewIfLoaded) {
        CGSize rs=owner.viewIfLoaded.bounds.size;
        if(MIN(rs.width,rs.height)>=600.0 && fabs(rs.width-rs.height)>2.0 &&
           (rs.width>rs.height)!=(win.width>win.height))return result;
    }
    if(win.height>=600.0 && win.width>win.height) {
        BOOL inRotation=HGAPadNativeListRotation(owner);
        CGFloat splitW=0;
        BOOL keepSplitFull=!inRotation && HGAPadKeepFullscreenOnLandscapeSplitForOwner(owner,window,&splitW);
        if(!keepSplitFull && !HGAPadLandscapeCenteringActive())return result;
        if(!keepSplitFull && (result.size.width<=result.size.height+1.0 || fabs(result.origin.x)>2.0))return result;
        if(inRotation && fabs(result.size.width-win.width)>2.0)return result;
        CGSize rootSize=owner.viewIfLoaded ? owner.viewIfLoaded.bounds.size : win;
        CGFloat pageW=keepSplitFull ? win.width :
            ((result.size.width>=win.width*0.50 && result.size.width<=win.width+2.0) ? result.size.width : rootSize.width);
        CGFloat pageH=win.height;
        id params=HGReadObjectGetter(component,"canvasParams");
        SEL sizeGetter=sel_registerName("videoSize");
        Method method=class_getInstanceMethod(object_getClass(params),sizeGetter);
        if(method && !strcmp(method_getTypeEncoding(method),"{CGSize=dd}16@0:8")) {
            CGSize measured=((CGSize(*)(id,SEL))objc_msgSend)(params,sizeGetter);
            if(measured.height>=500.0)pageH=HGAPadPageHeight(win.width,win.height,measured.height);
        } else if(rootSize.height>=win.height-160.0 && rootSize.height<=win.height+2.0) {
            pageH=rootSize.height;
        }
        CGSize page=CGSizeMake(pageW,pageH);
        CGRect adjusted=keepSplitFull ? HGAPadExpandSplitRect(result,splitW,page,win) : result;
        CGFloat targetH=HGAPadLandscapeCenteredTargetHeight(nil,owner,page,win);
        return HGAPadCenterLandscapeWideRect(adjusted,page,win,targetH);
    }
    if(win.height<900.0 || win.width>=win.height)return result;
    BOOL inRotation=HGAPadNativeListRotation(owner) || HGAPadWindowHasNativeRotation(window);
    if(defaultFrame.size.width>defaultFrame.size.height+1.0 && defaultFrame.size.height>=120.0) {
        if(!inRotation && result.origin.y>=88.0) {
            if(model)HGAPadStorePortraitAvoidance(model,win,defaultFrame,result,model);
            HGAPadStorePortraitAvoidance(component,win,defaultFrame,result,model);
            HGAPadStorePortraitAvoidance(owner,win,defaultFrame,result,model);
        }
        if(defaultFrame.origin.y>=120.0 && result.origin.y<88.0) {
            CGRect cached=CGRectZero;
            if((model && HGAPadLookupPortraitAvoidance(model,win,defaultFrame,model,YES,&cached)) ||
               HGAPadLookupPortraitAvoidance(component,win,defaultFrame,model,YES,&cached) ||
               HGAPadLookupPortraitAvoidance(owner,win,defaultFrame,model,NO,&cached))
                return cached;
            return defaultFrame;
        }
        if(inRotation && HGAPadOwnerInTabController(owner) &&
           fabs(result.origin.y-defaultFrame.origin.y)<=0.5) {
            CGRect cached=CGRectZero;
            if((model && HGAPadLookupPortraitAvoidance(model,win,defaultFrame,model,YES,&cached)) ||
               HGAPadLookupPortraitAvoidance(component,win,defaultFrame,model,YES,&cached) ||
               HGAPadLookupPortraitAvoidance(owner,win,defaultFrame,model,YES,&cached))
                return cached;
        }
    }
    return result;
}

// Only the episode entry measures against the unsplit viewport. The host
// still lays out the right-hand controls and progress rail in the left pane.
static __weak id HGAPadEpisodeWidthUI;

static BOOL HGAPadResizingForCommentsOrEpisodes(UIView *view) {
    if(!NSThread.isMainThread)return NO;
    UIWindow *window=view.window;
    CGSize size=window.bounds.size;
    if(size.height<600 || size.width<=size.height || !HGAppearanceEnabled() ||
       HGAPadWindowHasNativeRotation(window))return NO;
    UIViewController *owner=HGAOwner(view);
    if(!HGAPadOwnerSupportsVideoLayout(owner) || HGAPadNativeListRotation(owner))return NO;
    UIViewController *secondary=HGAPadSplitSecondaryInController(owner,NULL);
    if(HGAPadSplitHostedCommentController(secondary))return YES;
    // Scope only the two metadata hooks to the visible episodes sheet. Leave
    // comment dismissal, the video viewport and unrelated navigation stacks alone.
    if(![secondary isKindOfClass:UINavigationController.class])return NO;
    UIViewController *top=((UINavigationController *)secondary).topViewController;
    return [HGAPanelKind(top) isEqual:@"episodes"];
}

static CGSize HGAPadVideoSize(id component, SEL selector) {
    CGSize native=HGAPadOriginalVideoSize(component,selector);
    if(MIN(native.width,native.height)<500 || !NSThread.isMainThread)return native;
    UIViewController *owner=HGReadObjectGetter(component,"viewController");
    // The native rotation can request portrait page size before the window
    // and controller have left their old landscape bounds.
    if(![owner isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")] ||
       HGAPadNativeListRotation(owner))return native;
    UIView *root=owner.viewIfLoaded;
    UIWindow *win=root.window;
    if(!win || HGAPadWindowHasNativeRotation(win))return native;
    CGSize size=root.bounds.size,winSize=win.bounds.size;
    // A dragged pane can pass through exactly the old portrait width.
    if(winSize.width>winSize.height && winSize.height>=600 && native.width<winSize.width &&
       HGAPadHasSplitOffset(component)) {
        if(component==HGAPadEpisodeWidthUI && fabs(size.width-winSize.width)<=2)
            return CGSizeMake(size.width,native.height);
        return native;
    }
    if(!HGAPadRootViewportMatchesWindow(size.width,size.height,winSize.width,winSize.height) ||
       (fabs(native.width-size.width)>2 && fabs(native.width-size.height)>2 &&
        fabs(native.width-winSize.height)>2))return native;
    CGFloat height=HGAPadResolvedPageHeight(size.width,size.height,winSize.width,winSize.height,native.height);
    // The native scroll component also uses videoSize to calculate its
    // proposed offset by episode index. Keep that stride in step with UIKit.
    if(fabs(height-native.height)>2 ||
       (fabs(native.width-size.width)>2 && winSize.height-height>=-2 && winSize.height-height<=120))
        return CGSizeMake(size.width,height);
    return native;
}

static void HGAPadReconcileOuterCategoryPager(UIView *pager) {
    if(!pager || !pager.window || HGAPadWindowHasNativeRotation(pager.window))return;
    UIViewController *pagerOwner=HGAOwner(pager);
    if(pagerOwner.transitionCoordinator!=nil)return;
    CGSize winSize=pager.window.bounds.size;
    if(MIN(winSize.width,winSize.height)<600.0 || fabs(winSize.width-winSize.height)<=2.0)return;
    UIView *pagerSuper=pager.superview;
    if(pagerSuper && fabs(pager.frame.origin.x)<1.0 && fabs(pager.frame.origin.y)<1.0) {
        CGFloat psW=CGRectGetWidth(pagerSuper.bounds),psH=CGRectGetHeight(pagerSuper.bounds);
        CGFloat pgW=CGRectGetWidth(pager.frame),pgH=CGRectGetHeight(pager.frame);
        if(fabs(psW-winSize.width)<=2.0 && psH>=500.0 && winSize.height-psH>=-2.0 && winSize.height-psH<=160.0 &&
           pgW>=600.0 && pgH>=500.0) {
            CGFloat targetPgH=HGAPadResolvedPageHeight(psW,psH,winSize.width,winSize.height,pgH);
            if(fabs(pgW-psW)>2.0 || fabs(pgH-targetPgH)>2.0) {
                [UIView performWithoutAnimation:^{ pager.frame=CGRectMake(0,0,psW,targetPgH); }];
            }
        }
    }
    CGFloat pagerW=CGRectGetWidth(pager.bounds),pagerH=CGRectGetHeight(pager.bounds);
    if(!HGAPadRootViewportMatchesWindow(pagerW,pagerH,winSize.width,winSize.height))return;
    UIScrollView *sv=(id)(HGAViewGetter(pager,"contentScrollView",pager) ?: HGAViewGetter(pager,"scrollView",pager));
    if(![sv isKindOfClass:UIScrollView.class] || !sv.pagingEnabled || sv.dragging || sv.decelerating || sv.tracking)return;
    CGFloat oldSvW=CGRectGetWidth(sv.frame);
    [UIView performWithoutAnimation:^{
        if(sv.superview && sv.superview!=pager &&
           fabs(sv.superview.frame.origin.x)<1.0 && fabs(sv.superview.frame.origin.y)<1.0 &&
           !CGRectEqualToRect(sv.superview.frame,pager.bounds)) {
            sv.superview.frame=pager.bounds;
        }
        if(fabs(sv.frame.origin.x)<1.0 && fabs(sv.frame.origin.y)<1.0 &&
           !CGRectEqualToRect(sv.frame,pager.bounds)) {
            sv.frame=pager.bounds;
        }
    }];
    CGFloat svW=CGRectGetWidth(sv.bounds),svH=CGRectGetHeight(sv.bounds);
    if(svW<600.0 || svH<500.0)return;
    NSInteger currentIdx=-1;
    SEL idxSel=sel_registerName("currentIndex");
    Method im=class_getInstanceMethod(object_getClass(pager),idxSel);
    if(im && !strcmp(method_getTypeEncoding(im),"q16@0:8"))
        currentIdx=((NSInteger(*)(id,SEL))objc_msgSend)(pager,idxSel);
    NSDictionary *validDict=HGReadObjectGetter(pager,"validListDict");
    if(![validDict isKindOfClass:NSDictionary.class])validDict=nil;
    [UIView performWithoutAnimation:^{
        CGFloat contentW=sv.contentSize.width;
        if(oldSvW>=600.0 && fabs(oldSvW-svW)>2.0 && contentW>=oldSvW-1.0 && fabs(remainder(contentW,oldSvW))<=2.0) {
            contentW=fmax(1.0,round(contentW/oldSvW))*svW;
            sv.contentSize=CGSizeMake(contentW,svH);
        }
        for(UIView *slot in sv.subviews) {
            CGFloat slotW=CGRectGetWidth(slot.frame),slotH=CGRectGetHeight(slot.frame);
            if(slotW<600.0 || slotH<500.0 || fabs(slot.frame.origin.y)>=1.0)continue;
            long long authIdx=-1;
            if(validDict) {
                for(id key in validDict) {
                    if(![key respondsToSelector:@selector(longLongValue)])continue;
                    id item=validDict[key];
                    UIView *itemView=HGAViewGetter(item,"listView",nil) ?:
                        ([item isKindOfClass:UIViewController.class] ? ((UIViewController *)item).viewIfLoaded :
                         ([item isKindOfClass:UIView.class] ? (UIView *)item : nil));
                    if(itemView && (itemView==slot || [itemView isDescendantOfView:slot])) {
                        authIdx=[key longLongValue];
                        break;
                    }
                }
            }
            double nextX=HGAPadResolveHorizontalPageOriginX(slot.frame.origin.x,slotW,svW,authIdx);
            if(nextX<0)continue;
            if(fabs(slotW-svW)>2.0 && contentW>=slotW-1.0 && fabs(remainder(contentW,slotW))<=2.0) {
                CGFloat pages=fmax(round(nextX/svW)+1.0,round(contentW/slotW));
                contentW=pages*svW;
                sv.contentSize=CGSizeMake(contentW,svH);
            }
            if(contentW>=nextX+svW-1.0) {
                CGRect targetSlot=CGRectMake(nextX,0,svW,svH);
                if(!CGRectEqualToRect(slot.frame,targetSlot))slot.frame=targetSlot;
                for(UIView *inner in slot.subviews) {
                    if([inner.nextResponder isKindOfClass:UIViewController.class] &&
                       fabs(inner.frame.origin.x)<1.0 && fabs(inner.frame.origin.y)<1.0 &&
                       CGRectGetWidth(inner.frame)>=600.0 && CGRectGetHeight(inner.frame)>=500.0 &&
                       (fabs(CGRectGetWidth(inner.frame)-svW)>2.0 || fabs(CGRectGetHeight(inner.frame)-svH)>2.0)) {
                        inner.frame=slot.bounds;
                    }
                }
            }
        }
        if(currentIdx>=0) {
            CGFloat expectedX=(CGFloat)currentIdx*svW;
            if(sv.contentSize.width>=expectedX+svW-1.0 && fabs(sv.contentOffset.x-expectedX)>2.0) {
                [sv setContentOffset:CGPointMake(expectedX,0) animated:NO];
            }
        }
    }];
}

static void HGAPadReconcileShortVideoListGeometry(UIViewController *controller, UICollectionView *mountedFeed) {
    UIView *listRoot=controller.viewIfLoaded;
    // The host owns the collection geometry and center model until its native
    // orientation animation has restored player and offset updates.
    if(!listRoot || HGAPadNativeListRotation(controller) ||
       (listRoot.window && HGAPadWindowHasNativeRotation(listRoot.window)))return;
    Class pagerCls=objc_lookUpClass("FQRJXCategoryListContainerView");
    if(pagerCls) {
        for(UIView *anc=listRoot.superview;anc;anc=anc.superview) {
            if([anc isKindOfClass:pagerCls]) {
                HGAPadReconcileOuterCategoryPager(anc);
                break;
            }
        }
    }
    CGSize winSize=listRoot.window ? listRoot.window.bounds.size : CGSizeZero;
    UIView *rootParent=listRoot.superview;
    if(rootParent) {
        CGFloat supW=CGRectGetWidth(rootParent.bounds),supH=CGRectGetHeight(rootParent.bounds);
        CGFloat curX=CGRectGetMinX(listRoot.frame),curY=CGRectGetMinY(listRoot.frame);
        CGFloat curW=CGRectGetWidth(listRoot.frame),curH=CGRectGetHeight(listRoot.frame);
        BOOL parentMatchesWindow=HGAPadRootViewportMatchesWindow(supW,supH,winSize.width,winSize.height);
        BOOL staleWidth=fabs(curW-supH)<=122.0 || (winSize.height>=600.0 && fabs(curW-winSize.height)<=2.0);
        BOOL staleHeight=fabs(curH-supW)<=122.0 || (winSize.width>=600.0 && fabs(curH-winSize.width)<=122.0) ||
            (fabs(curW-supW)<=2.0 && fabs(curH-supH)>2.0 && fabs(curH-supH)<=420.0);
        if(parentMatchesWindow && fabs(curY)<1.0 && curW>=600.0 && curH>=500.0 &&
           (staleWidth || staleHeight) && (fabs(curW-supW)>2.0 || fabs(curH-supH)>2.0)) {
            if([rootParent isKindOfClass:UIScrollView.class]) {
                UIScrollView *sv=(UIScrollView *)rootParent;
                if(!sv.dragging && !sv.decelerating && !sv.tracking) {
                    double nextX=HGAPadResolveHorizontalPageOriginX(curX,curW,supW,-1);
                    if(nextX>=0 && sv.contentSize.width>=nextX+supW-1.0) {
                        [UIView performWithoutAnimation:^{
                            listRoot.frame=CGRectMake(nextX,0,supW,supH);
                        }];
                    }
                }
            } else if(fabs(curX)<1.0) {
                [UIView performWithoutAnimation:^{
                    listRoot.frame=CGRectMake(0,0,supW,supH);
                }];
            }
        }
    }
    CGFloat targetW=CGRectGetWidth(listRoot.bounds),targetRootH=CGRectGetHeight(listRoot.bounds);
    if(!HGAPadRootViewportMatchesWindow(targetW,targetRootH,winSize.width,winSize.height))return;
    BOOL useWinHeight=winSize.width>=600.0 && winSize.height>=500.0 &&
        fabs(winSize.width-targetW)<=2.0 &&
        winSize.height-targetRootH>=-2.0 && winSize.height-targetRootH<=120.0;
    CGFloat refH=useWinHeight ? winSize.height : targetRootH;
    Class colCls=objc_lookUpClass("FQVCollectionView");
    Class touchIgnoreCls=objc_lookUpClass("FQVTouchIgoringView");
    Class navBarCls=objc_lookUpClass("FQVNavigationBar");
    Class tabCtrlCls=objc_lookUpClass("SSTabBarController");
    BOOL inTabController=NO;
    for(UIViewController *anc=controller.parentViewController;anc;anc=anc.parentViewController) {
        if((tabCtrlCls && [anc isKindOfClass:tabCtrlCls]) || [anc isKindOfClass:UITabBarController.class]) {
            inTabController=YES;
            break;
        }
    }
    [UIView performWithoutAnimation:^{
        for(UIView *direct in listRoot.subviews) {
            if(touchIgnoreCls && [direct isKindOfClass:touchIgnoreCls] &&
               fabs(direct.frame.origin.x)<1.0 && fabs(direct.frame.origin.y)<1.0 &&
               CGRectGetWidth(direct.frame)>=600.0 && CGRectGetHeight(direct.frame)>=500.0 &&
               (fabs(CGRectGetWidth(direct.frame)-targetW)>2.0 || fabs(CGRectGetHeight(direct.frame)-targetRootH)>2.0) &&
               (fabs(CGRectGetWidth(direct.frame)-targetRootH)<=122.0 ||
                fabs(CGRectGetWidth(direct.frame)-refH)<=2.0 ||
                fabs(CGRectGetHeight(direct.frame)-targetW)<=122.0)) {
                direct.frame=listRoot.bounds;
            } else if(navBarCls && [direct isKindOfClass:navBarCls] &&
                      fabs(direct.frame.origin.x)<1.0 &&
                      fabs(CGRectGetWidth(direct.frame)-targetW)>2.0 &&
                      (fabs(CGRectGetWidth(direct.frame)-targetRootH)<=122.0 ||
                       fabs(CGRectGetWidth(direct.frame)-refH)<=2.0)) {
                CGRect nf=direct.frame;nf.size.width=targetW;direct.frame=nf;
            }
        }
        for(UIView *node in (mountedFeed ? @[mountedFeed] : HGADescendants(listRoot,24))) {
            if(!colCls || ![node isKindOfClass:colCls] || ![node isKindOfClass:UICollectionView.class])continue;
            UICollectionView *col=(UICollectionView *)node;
            if(HGAOwner(col)!=controller)continue;
            CGFloat oldW=CGRectGetWidth(col.frame),oldH=CGRectGetHeight(col.frame);
            if(fabs(col.frame.origin.x)>=1.0 || fabs(col.frame.origin.y)>=1.0 || oldW<600.0 || oldH<500.0)continue;
            CGFloat targetH=HGAPadResolvedPageHeight(targetW,targetRootH,winSize.width,winSize.height,oldH);
            CGFloat oldStride=oldH;
            CGPoint oldOffset=col.contentOffset;
            UICollectionViewLayout *layout=col.collectionViewLayout;
            UICollectionViewFlowLayout *flow=[layout isKindOfClass:UICollectionViewFlowLayout.class] ?
                (UICollectionViewFlowLayout *)layout : nil;
            if(!inTabController && flow && fabs(flow.itemSize.height-targetRootH)<2.0 && targetH<targetRootH-2.0)
                targetH=targetRootH;
            CGSize targetSize=CGSizeMake(targetW,targetH);
            BOOL resize=fabs(oldW-targetW)>2 || fabs(oldH-targetH)>2;
            static char lastPageSizeKey, invalidatedPageSizeKey, pendingPageOffsetKey;
            NSValue *lastSize=objc_getAssociatedObject(col,&lastPageSizeKey);
            BOOL newViewport=!lastSize || !CGSizeEqualToSize(lastSize.CGSizeValue,targetSize);
            // A native layout may return its old item size on repeated callbacks.
            // Invalidate at most once per viewport and let UIKit lay it out.
            if(newViewport) {
                objc_setAssociatedObject(col,&invalidatedPageSizeKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                objc_setAssociatedObject(col,&pendingPageOffsetKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
            BOOL canInvalidate=objc_getAssociatedObject(col,&invalidatedPageSizeKey)==nil;
            BOOL updateFlow=flow && (resize || canInvalidate) && flow.itemSize.width>=600 && flow.itemSize.height>=500 &&
                (fabs(flow.itemSize.width-targetW)>2 || fabs(flow.itemSize.height-targetH)>2);
            if(updateFlow && fabs(oldH-targetH)<=2)oldStride=flow.itemSize.height;
            BOOL mutated=updateFlow || resize;
            if(newViewport && lastSize && fabs(oldStride-targetH)<=2 &&
               fabs(lastSize.CGSizeValue.width-refH)<=2 &&
               fabs(HGAPadResolvedPageHeight(targetW,targetRootH,winSize.width,winSize.height,lastSize.CGSizeValue.height)-targetH)<=2)
                oldStride=lastSize.CGSizeValue.height;
            if(newViewport)objc_setAssociatedObject(col,&lastPageSizeKey,[NSValue valueWithCGSize:targetSize],
                                                    OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            // IGListKit takes the new section size from the collection bounds,
            // but can still return cached attributes at the previous height.
            if(canInvalidate && fabs(oldH-targetH)<=2 && !mutated && (newViewport || !HGFeedScrollInMotion(col)) &&
               col.numberOfSections && [col numberOfItemsInSection:0]) {
                NSIndexPath *first=[NSIndexPath indexPathForItem:0 inSection:0];
                CGSize cached=[layout layoutAttributesForItemAtIndexPath:first].size;
                if(cached.width>=600 && cached.height>=500 && fabs(cached.height-targetH)>2 &&
                   fabs(HGAPadResolvedPageHeight(targetW,targetRootH,winSize.width,winSize.height,cached.height)-targetH)<=2) {
                    oldStride=cached.height;
                    mutated=YES;
                }
            }
            if(resize) {
                for(UIView *sib in col.superview.subviews) {
                    if(sib==col)continue;
                    if(sib.class==UIView.class && fabs(sib.frame.origin.x)<1.0 && fabs(sib.frame.origin.y)<1.0 &&
                       fabs(CGRectGetHeight(sib.frame)-oldH)<2.0) {
                        sib.frame=CGRectMake(0,0,targetW,targetH);
                    } else if([sib isKindOfClass:UIImageView.class] && !sib.userInteractionEnabled &&
                              fabs(CGRectGetWidth(sib.frame)-12.0)<0.5 && fabs(CGRectGetHeight(sib.frame)-12.0)<0.5 &&
                              fabs(CGRectGetMaxY(sib.frame)-oldH)<2.0) {
                        CGRect imgF=sib.frame;
                        imgF.origin.y=targetH-CGRectGetHeight(imgF);
                        if(imgF.origin.x>100.0)imgF.origin.x=targetW-CGRectGetWidth(imgF);
                        sib.frame=imgF;
                    }
                }
            }
            BOOL moving=HGFeedScrollInMotion(col);
            NSNumber *pendingOffset=objc_getAssociatedObject(col,&pendingPageOffsetKey);
            if(pendingOffset && moving) {
                objc_setAssociatedObject(col,&pendingPageOffsetKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                pendingOffset=nil;
            }
            if(!pendingOffset && fabs(oldStride-targetH)>2 && !moving) {
                id player=HGReadObjectGetter(controller,"listPlayer");
                id scroll=HGReadObjectGetter(player,"scrollComponent");
                NSIndexPath *playing=HGReadObjectGetter(scroll,"currentPlayIndexPath");
                NSInteger index=[playing isKindOfClass:NSIndexPath.class] && playing.length==2 ? playing.section : -1;
                pendingOffset=@(HGAPadRestingOffset(oldOffset.y,oldStride,targetH,index));
                objc_setAssociatedObject(col,&pendingPageOffsetKey,pendingOffset,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                [col setNeedsLayout];
            }
            if(mutated) {
                if(canInvalidate)objc_setAssociatedObject(col,&invalidatedPageSizeKey,@YES,
                    OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                if(resize)col.frame=CGRectMake(0,0,targetW,targetH);
                if(updateFlow)flow.itemSize=targetSize;
                if(canInvalidate && !updateFlow)[layout invalidateLayout];
                [col setNeedsLayout];
            }
            if(pendingOffset) {
                CGFloat targetOffset=pendingOffset.doubleValue;
                BOOL ready=!col.dataSource;
                if(mountedFeed && !ready) {
                    NSInteger section=(NSInteger)llround(targetOffset/targetH);
                    if(section<col.numberOfSections && [col numberOfItemsInSection:section]) {
                        NSIndexPath *path=[NSIndexPath indexPathForItem:0 inSection:section];
                        CGRect frame=[layout layoutAttributesForItemAtIndexPath:path].frame;
                        CGFloat maxOffset=col.contentSize.height-targetH+col.adjustedContentInset.bottom;
                        ready=fabs(frame.size.width-targetW)<=2 && fabs(frame.size.height-targetH)<=2 &&
                            fabs(CGRectGetMinY(frame)-targetOffset)<=2 && targetOffset<=MAX(0,maxOffset)+0.5;
                        if(ready)targetOffset=CGRectGetMinY(frame);
                    }
                }
                // UIKit may still be using the old content extent after invalidation.
                // Commit the anchor from the collection's layout callback on the new geometry.
                if(ready) {
                    objc_setAssociatedObject(col,&pendingPageOffsetKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                    if(fabs(col.contentOffset.y-targetOffset)>0.5) {
                        [col setContentOffset:CGPointMake(col.contentOffset.x,targetOffset) animated:NO];
                        mutated=YES;
                    }
                }
            }
            BOOL needsPortraitAvoidanceReset=NO;
            if(newViewport && targetW<targetRootH) {
                Class cellViewCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
                BOOL sawCell=NO;
                for(UIView *sub in col.subviews) {
                    if(![sub isKindOfClass:UICollectionViewCell.class])continue;
                    for(UIView *desc in HGADescendants(sub,8)) {
                        if(cellViewCls && [desc isKindOfClass:cellViewCls]) {
                            sawCell=YES;
                            if(!HGAPadCanvasAlreadyReconciledForPortrait(desc,targetSize,inTabController))
                                needsPortraitAvoidanceReset=YES;
                            break;
                        }
                    }
                    if(needsPortraitAvoidanceReset)break;
                }
                if(!sawCell)needsPortraitAvoidanceReset=YES;
                if(needsPortraitAvoidanceReset) {
                    id playerComp=HGReadObjectGetter(HGReadObjectGetter(controller,"listPlayer"),"playerComponent");
                    HGAPadInvokeVoidIfPresent(playerComp,"resetHorizontalVideoAvoidance");
                }
            }
            for(UIView *sub in col.subviews) {
                if(![sub isKindOfClass:UICollectionViewCell.class])continue;
                UICollectionViewCell *cell=(UICollectionViewCell *)sub;
                if(CGRectGetWidth(cell.frame)>=600.0 && CGRectGetHeight(cell.frame)>=200.0 &&
                   (fabs(CGRectGetWidth(cell.frame)-targetW)>2.0 || fabs(CGRectGetHeight(cell.frame)-targetH)>2.0)) {
                    CGRect cellFrame=cell.frame;
                    NSIndexPath *path=[col indexPathForCell:cell];
                    UICollectionViewLayoutAttributes *attributes=path ? [layout layoutAttributesForItemAtIndexPath:path] : nil;
                    if(attributes && fabs(CGRectGetWidth(attributes.frame)-targetW)<=2 &&
                       fabs(CGRectGetHeight(attributes.frame)-targetH)<=2)cell.frame=attributes.frame;
                    else {
                        if(cellFrame.size.height>1 && fabs(cellFrame.size.height-targetH)>2)
                            cellFrame.origin.y=round(cellFrame.origin.y/cellFrame.size.height)*targetH;
                        cellFrame.origin.x=0;cellFrame.size=CGSizeMake(targetW,targetH);
                        cell.frame=cellFrame;
                    }
                    cell.contentView.frame=cell.bounds;
                    mutated=YES;
                }
                if(newViewport && targetW<targetRootH) {
                    Class cellViewCls=objc_lookUpClass("FQVShortVideoPlayerCellView");
                    for(UIView *desc in HGADescendants(cell,8)) {
                        if(cellViewCls && [desc isKindOfClass:cellViewCls]) {
                            if(!HGAPadCanvasAlreadyReconciledForPortrait(desc,targetSize,inTabController)) {
                                objc_setAssociatedObject(desc,&HGAPadPortraitAvoidanceResetKey,[NSValue valueWithCGSize:targetSize],
                                                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                                HGAPadInvokeVoidIfPresent(desc,"resetHorizontalVideoAvoidance");
                            }
                            break;
                        }
                    }
                }
                if(HGAPadReconcileShortVideoCellSubtree(cell))mutated=YES;
            }
            if(mutated)HGRefreshVideoBackdropForFeed(col);
        }
    }];
}

static void HGASetRightActionGeometry(UIView *action,CGFloat x,CGFloat y,CGFloat scale) {
    UIView *rail=action.superview;
    if([rail isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionView")]) {
        UIView *canvas=HGAPlayerCanvas(rail);
        CGFloat diameter=HGAActionGlassDiameter(action);
        if(canvas && !CGRectIsEmpty(canvas.bounds) && diameter>0) {
            scale*=HGAActionStandardDiameter/diameter;
            HGAViewState *state=HGAState(action,NO);
            CGAffineTransform native=(state.geometry && CGAffineTransformEqualToTransform(action.transform,state.appliedTransform))
                ? state.sourceTransform : action.transform;
            CGSize size=action.bounds.size;
            CGPoint anchor=action.layer.anchorPoint;
            CGRect footprint=CGRectMake(-size.width*anchor.x,-size.height*anchor.y,size.width,size.height);
            footprint=CGRectApplyAffineTransform(footprint,CGAffineTransformScale(native,scale,scale));
            CGRect safe=UIEdgeInsetsInsetRect(canvas.bounds,canvas.safeAreaInsets);
            safe.size.width=MAX(0,CGRectGetWidth(safe)-12.0);
            CGFloat trailing=CGRectGetMaxX([rail convertRect:safe fromView:canvas]);
            x=MIN(x,trailing-action.center.x-CGRectGetMaxX(footprint));
        }
    }
    HGASetGeometry(action,x,y,scale);
}

void HGAppearanceProcessView(UIView *view) {
    HGAProcessView(view,NO);
}

static void HGAProcessView(UIView *view, BOOL fromLayout) {
    if(!NSThread.isMainThread || HGAApplying || ![view isKindOfClass:UIView.class] ||
       HGAOwnView(view) || HGFeedSidebarOwnsLayout(view.window))return;
    HGAApplying=YES;
    @try {
        HGARegisterView(view);
        if([view isKindOfClass:objc_lookUpClass("FQVShortVideoProgressView")]) {
            BOOL enabled=HGAppearanceEnabled() && view.window;
            HGASetHidden(view,enabled && !HGAHasRoleAncestor(view,@"progress") &&
                HGAppearanceFlag(@"layout.progress.hidden"));
            HGAUpdateFeedProgressWidth(view);
            if(HGAState(view,NO).glass)HGARemoveGlass(view);
            return;
        }
        HGAApplyPlayerControls(view);
        HGALandscapeApplyView(view);
        NSString *name=NSStringFromClass(view.class),*role=HGARole(view);
        if([name isEqual:@"SSTabBar"]){HGARefreshDock(view);return;}
        if ([view isKindOfClass:objc_lookUpClass("FQVCollectionView")] && [view isKindOfClass:UIScrollView.class]) {
            UIScrollView *feed = (UIScrollView *)view;
            if (feed.window && MIN(CGRectGetWidth(feed.window.bounds),CGRectGetHeight(feed.window.bounds))>=600.0) {
                UIViewController *listOwner=HGAOwner(feed);
                if([listOwner isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")])
                    HGAPadReconcileShortVideoListGeometry(listOwner,(UICollectionView *)feed);
            }
            HGAObserveFeed(feed);
            if (feed.window) {
                HGARegisterCategoryFeed(feed);
                HGRefreshVideoBackdropForFeedLayout(feed);
            }
            else HGRefreshVideoBackdropForFeed(feed);
            return;
        }
        void (*refreshPlayerBackdrop)(UIView *) = fromLayout ? HGRefreshVideoBackdropForPlayerLayout :
            HGRefreshVideoBackdropForPlayer;
        if(HGAIsKnownMetalSurface(view)){
            HGAStripPadColdExpandIfNeeded(view);
            if([view.superview isKindOfClass:objc_lookUpClass("TTPlayerView")]) {
                HGAApplyFullScreen(view.superview);
                refreshPlayerBackdrop(view.superview);
            }
            return;
        }
        if([name isEqual:@"TTPlayerView"]){
            HGAStripPadColdExpandIfNeeded(view);
            HGAApplyFullScreen(view);
            if(view.window &&
               (HGAPadLandscapeCenteringActive() || HGAPadKeepFullscreenOnLandscapeSplit(HGAPlayerCanvas(view),NULL)) &&
               [view.superview isKindOfClass:objc_lookUpClass("FQVPlayer")])
                HGAPadRepairMountedMedia(view.superview,NO);
            refreshPlayerBackdrop(view);
            return;
        }
        if([name isEqual:@"FQVShortVideoPlayerCellView"]){
            if(view.window && MIN(CGRectGetWidth(view.window.bounds),CGRectGetHeight(view.window.bounds))>=600.0) {
                HGAStripPadColdExpandIfNeeded(view);
                HGAPadReconcileShortVideoCellSubtree(view);
                if(CGRectGetWidth(view.window.bounds)>CGRectGetHeight(view.window.bounds)) {
                    HGAPadRepairCellPoster(view);
                    UIView *media=HGAViewGetter(view,"vPlayer",view);
                    if([media isKindOfClass:objc_lookUpClass("FQVPlayer")])
                        HGAPadRepairMountedMedia(media,NO);
                }
            }
            HGAUpdateFictionNotice(view);
            if((HGAppearanceFlag(@"player.fullscreen") && view.window && HGAPlayerLandscapeSize(view.window.bounds.size)) ||
               HGAPlayerState(view,NO).hasChildFill) {
                for(UIView *child in HGADescendants(view,100))
                    if([NSStringFromClass(child.class) isEqual:@"TTPlayerView"])HGAApplyFullScreen(child);
            }
            HGAApplyTypography(view);
            refreshPlayerBackdrop(view);
            return;
        }
        if([name isEqual:@"FQVShortVideoLoadingView"]) {
            HGAApplyLoadingSpinner(view);return;
        }
        if(HGAIsBottomControl(view) && view.window &&
           MIN(CGRectGetWidth(view.window.bounds),CGRectGetHeight(view.window.bounds))>=600.0 &&
           [view.superview isKindOfClass:objc_lookUpClass("FQVShortVideoPlayerCellView")]) {
            HGAPadReconcileShortVideoCellSubtree(view.superview);
        }
        BOOL episodeTitle=[view isKindOfClass:objc_lookUpClass("SSShortVideoBottomDistributionTextView")];
        if(episodeTitle || [view isKindOfClass:objc_lookUpClass("SSShortVideoDistributionContentBaseView")] ||
           [view isKindOfClass:objc_lookUpClass("SSShortVideoDistributionContentView")]) {
            for(UIView *parent=view.superview;parent;parent=parent.superview) {
                if([HGARole(parent) isEqual:@"episodes"] && !HGAHasRoleAncestor(parent,@"episodes")) {
                    BOOL epStyled=HGAppearanceEnabled() && parent.window && HGAppearanceFlag(@"player.episodeGlass") &&
                        (!parent.hidden || (!CGRectIsEmpty(parent.bounds) && !HGAppearanceFlag(@"layout.episodes.hidden")));
                    if(epStyled && !episodeTitle) {
                        HGASetGeometry(parent,HGAppearanceNumber(@"layout.episodes.x"),
                            HGAppearanceNumber(@"layout.episodes.y"),HGAppearanceNumber(@"layout.episodes.scale"));
                        CGFloat prevW=CGRectGetWidth(parent.bounds);
                        HGAApplyEpisodeInset(parent,YES);
                        if(fabs(CGRectGetWidth(parent.bounds)-prevW)>0.01 ||
                           fabs(CGRectGetWidth(view.frame)-CGRectGetWidth(parent.bounds))>0.5) {
                            CGRect epFrame=HGAEpisodeGlassFrame(parent);
                            CGFloat epRadius=MIN(parent.bounds.size.width,parent.bounds.size.height)/2;
                            HGAApplyEpisodeCorners(parent,YES,epRadius);
                            HGAAppearanceMaterial *g=HGAState(parent,NO).glass;
                            if(g && !CGRectEqualToRect(g.frame,epFrame))g.frame=epFrame;
                        }
                    }
                    CGRect epGlassFrame=HGAEpisodeGlassFrame(parent);
                    if(!epStyled || !HGAEpisodeLabelsFastMatch(parent,epGlassFrame)) {
                        HGAEpisodeRestoreRichTextBeforeTypography(parent);
                        HGAApplyTypography(parent);
                        HGAApplyEpisodeLabels(parent,epGlassFrame,epStyled);
                    }
                    break;
                }
            }
            return;
        }
        if([view isKindOfClass:objc_lookUpClass("FQVShortVideoGradientLayerView")]) {
            if(view.window)HGRefreshVideoBackdropForPlayer(view);
            return;
        }
        if([view isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerSingleSeriesControlView")]) {
            HGAUpdateFictionNotice(HGAPlayerCanvas(view) ?: view);
            HGAApplyTypography(view);
            HGRefreshVideoBackdropForPlayer(view);return;
        }
        if([view isKindOfClass:objc_lookUpClass("FQVShortVideoBaseInfoView")]) {
            HGAUpdateFictionNotice(HGAPlayerCanvas(view) ?: view);
            HGAApplyTypography(view);
        }
        if(HGIsAlbumDetailControl(view)) HGRefreshVideoBackdropForPlayer(view);
        if([view isKindOfClass:objc_lookUpClass("SSShortVideoRecommendPeopleCardView")]) {
            HGASetHidden(view,HGAppearanceEnabled() && HGAppearanceFlag(@"player.hideFollowRecommendUsers"));
            return;
        }
        if(HGAIsCommentRow(view)) {
            HGAUpdateCommentRow(view);
            HGAApplyTypography(view);return;
        }
        if(HGAIsCommentSurface(view)) {
            HGAUpdateCommentSurface(view);
            HGAApplyTypography(view);return;
        }
        if(HGAIsActionPanelSurface(view)) {
            HGAUpdateActionPanelSurface(view);
            HGAApplyTypography(view);return;
        }
        BOOL enabled=HGAppearanceEnabled() && view.window;
        BOOL header=HGAIsHeaderView(view);
        BOOL headerShowsFinder=header && HGAApplyHeaderChrome(view,enabled);
        if([view isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionView")]) {
            // Native layout can move the rail or its items without resizing
            // their bounds. Reconcile clearance and avatar visibility here.
            for(UIView *child in view.subviews) {
                if([child isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionAvatarView")])
                    HGAApplyRailAvatarVisibility(child,enabled);
                NSString *childRole=HGARole(child);
                if(enabled && HGAIsRightRailAction(childRole)) {
                    NSString *prefix=[@"layout." stringByAppendingString:childRole];
                    HGASetRightActionGeometry(child,HGAppearanceNumber([prefix stringByAppendingString:@".x"]),
                        HGAppearanceNumber([prefix stringByAppendingString:@".y"]),
                        HGAppearanceNumber([prefix stringByAppendingString:@".scale"]));
                }
            }
        }
        if(!role){
            if([view isKindOfClass:objc_lookUpClass("FQVShortVideoLandscapeBottomRightView")] ||
               [view isKindOfClass:objc_lookUpClass("FQVShortVideoBaseInsertView")])
                HGAApplyTypography(view);
            HGAApplyNativePageChrome(view,name,enabled);return;
        }
        BOOL outer=!HGAHasRoleAncestor(view,role);
        NSString *prefix=[@"layout." stringByAppendingString:role];
        BOOL avatar=[role isEqual:@"avatar"];
        BOOL hideOwner=[role isEqual:@"info"] ? [NSStringFromClass(view.class) hasSuffix:@"LeftContainerView"] : outer;
        if(!avatar)HGASetHidden(view,enabled && hideOwner && (HGAppearanceFlag([prefix stringByAppendingString:@".hidden"]) ||
            (header && !headerShowsFinder && HGAAllTopControlsHidden(view))));
        if([role isEqual:@"progress"])HGAUpdateFeedProgressWidth(view);
        else {
            BOOL geometryOwner=outer;
            if([role isEqual:@"info"]) {
                // The Home info view also owns the native action rail. Move
                // only its metadata so actions use the same units as full series.
                geometryOwner=(outer && !HGAOuterSeriesMetadata(view)) || HGAOuterSeriesMetadata(view.superview)==view;
            }
            CGFloat roleX=enabled && geometryOwner?HGAppearanceNumber([prefix stringByAppendingString:@".x"]):0;
            CGFloat roleY=enabled && geometryOwner?HGAppearanceNumber([prefix stringByAppendingString:@".y"]):0;
            CGFloat roleScale=enabled && geometryOwner?HGAppearanceNumber([prefix stringByAppendingString:@".scale"]):1;
            if(header && enabled && outer && !headerShowsFinder && view.window) {
                CGSize winSize=view.window.bounds.size;
                BOOL padHeader=UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPad ||
                    MIN(winSize.width,winSize.height)>=600.0;
                if(padHeader && view.window.safeAreaInsets.top<1.0) {
                    HGAViewState *hState=HGAState(view,NO);
                    CGFloat appliedTy=(hState.geometry && CGAffineTransformEqualToTransform(view.transform,hState.appliedTransform)) ?
                        (hState.appliedTransform.ty-hState.sourceTransform.ty) : 0.0;
                    CGFloat hostMinY=CGRectGetMinY(view.frame)-appliedTy;
                    if(hostMinY>=18.0 && hostMinY<32.0)roleY+=(32.0-hostMinY);
                }
            }
            if(enabled && geometryOwner && HGAIsRightRailAction(role))
                HGASetRightActionGeometry(view,roleX,roleY,roleScale);
            else HGASetGeometry(view,roleX,roleY,roleScale);
        }
        if(avatar)HGAApplyRailAvatarVisibility(view,enabled && outer);
        BOOL action=[@[@"avatar",@"collect",@"comment",@"like",@"share",@"more"] containsObject:role];
        if(action && !avatar)HGAApplyFeedActionCaption(view,role,enabled && outer);
        BOOL styleActions=action && HGAppearanceFlag(@"player.rightGlass") &&
            !(avatar && HGAppearanceFlag(@"player.hideFeedAvatarPhoto"));
        BOOL flat=enabled && outer && styleActions && HGFlatPlayerStyle();
        BOOL headerCustom=HGAppearanceFlag(@"player.headerGlass") ||
            HGASelectionColorModeForKey(@"player.headerSelectionColor")!=HGASelectionColorDefault;
        BOOL glass=enabled && outer && ((styleActions && !flat) ||
            ([role isEqual:@"channels"] && !headerShowsFinder && headerCustom) ||
            ([role isEqual:@"episodes"] && HGAppearanceFlag(@"player.episodeGlass")));
        BOOL episode=[role isEqual:@"episodes"];
        // Keep the episode glass and inset alive across transient host hidden toggles
        // (such as channel swipes or cell rebinding) while attached to a live window.
        BOOL episodeStyled=episode && glass && (!view.hidden ||
            (outer && view.window && !CGRectIsEmpty(view.bounds) && !HGAppearanceFlag(@"layout.episodes.hidden")));
        if(episode && outer) {
            HGAApplyEpisodeInset(view,episodeStyled);
            HGAUpdateFeedProgressWidth(view);
        }
        CGRect episodeFrame=episode ? HGAEpisodeGlassFrame(view) : CGRectZero;
        CGFloat episodeRadius=MIN(view.bounds.size.width,view.bounds.size.height)/2;
        if(episode)HGAApplyEpisodeCorners(view,episodeStyled,episodeRadius);
        BOOL sparkles=enabled && outer && [role isEqual:@"collect"] &&
            [HGAppearanceString(@"player.collectGlyph") isEqual:@"sparkles"];
        HGAApplyIcon(view,role,flat,sparkles,NO);
        if(header) {
            if(!view.window && HGAppearanceEnabled() && outer && !headerShowsFinder && !view.hidden &&
               headerCustom && !HGAAllTopControlsHidden(view)) {
                HGASuspendHeaderWindowlessState(view);
            } else {
                HGAApplyHeaderSeparatedGlass(view,glass,enabled && outer && !headerShowsFinder && !view.hidden,
                    HGAppearanceString(@"player.material"));
            }
        } else if(episodeStyled || (!sparkles && (glass || (flat && ![role isEqual:@"avatar"] && ![role isEqual:@"more"])) && !view.hidden)) {
            CGRect glassFrame=episode ? episodeFrame : view.bounds;
            CGFloat radius=episode ? MIN(episodeFrame.size.width,episodeFrame.size.height)/2 : 20;
            if(action) {
                UIImageView *icon=HGAFindIcon(view);
                CGRect rect=icon ? [icon convertRect:icon.bounds toView:view] : CGRectMake(0,0,view.bounds.size.width,MIN(52,view.bounds.size.height));
                CGFloat width=CGRectGetWidth(view.bounds),height=CGRectGetHeight(view.bounds);
                CGFloat side=HGAActionGlassDiameter(view);
                if([role isEqual:@"avatar"])side=MIN(side,MAX(34,MIN(40,MAX(rect.size.width,rect.size.height)+8)));
                else if([role isEqual:@"more"])side=MIN(side,38);
                CGFloat x=MIN(CGRectGetMinX(view.bounds)+width-side,
                    MAX(CGRectGetMinX(view.bounds),CGRectGetMidX(rect)-side/2));
                CGFloat y=MIN(CGRectGetMinY(view.bounds)+height-side,
                    MAX(CGRectGetMinY(view.bounds),CGRectGetMidY(rect)-side/2));
                glassFrame=CGRectMake(x,y,side,side);
                radius=side/2;
            }
            NSString *style=action ? HGALiquidButtonMaterial() : HGAppearanceString(@"player.material");
            if(episode && HGAUsesNativeGlass(style))style=HGALiquidButtonMaterial();
            if(flat)HGAInstallFlatPlaybackButton(view,glassFrame);
            else {
                HGAInstallButtonGlass(view,style,glassFrame,radius);
                if(episode) {
                    HGAAppearanceMaterial *g=HGAState(view,NO).glass;
                    if(g.window && !g.effect && !CGRectIsEmpty(g.bounds))[g layoutIfNeeded];
                    HGALogEpisodeGlassState(view,g,view.hidden ? @"kept-hidden" : @"active");
                }
            }
        }
        else {
            HGARemoveGlass(view);
            if(episode && outer)HGALogEpisodeGlassState(view,nil,!view.window ? @"detached" : (!glass ? @"disabled" : @"hidden"));
        }
        if(episode && outer) {
            if(!episodeStyled || !HGAEpisodeLabelsFastMatch(view,episodeFrame)) {
                HGAEpisodeRestoreRichTextBeforeTypography(view);
                HGAApplyTypography(view);
                HGAApplyEpisodeLabels(view,episodeFrame,episodeStyled);
            }
        } else {
            HGAApplyTypography(view);
        }
    }@finally {
        @try {
            HGAUpdateBottomLayoutForView(view);
            HGAApplyCleanView(view);
        }
        @finally {HGAApplying=NO;}
    }
}
void HGAppearanceProcessController(UIViewController *controller) {
    if(!NSThread.isMainThread || HGAApplying || ![controller isKindOfClass:UIViewController.class] || !controller.isViewLoaded)return;
    NSMutableArray<UIView *> *deferredViews=nil;
    HGAApplying=YES;
    @try {
        if(!HGAControllers)HGAControllers=[NSHashTable weakObjectsHashTable];[HGAControllers addObject:controller];
        if([controller isKindOfClass:objc_lookUpClass("SSTabBarController")]) {
            UIWindow *tabWin=controller.viewIfLoaded.window;
            if(HGFeedSidebarOwnsLayout(tabWin))return;
            UIView *bar=HGAViewGetter(controller,"customTabBar",controller.view);
            if(bar)HGAppearanceLayoutDock(bar,controller);
            if(tabWin) {
                for(UIView *managed in HGAManaged.allObjects) {
                    if(managed.window==tabWin && HGAIsHeaderView(managed) && !managed.hidden) {
                        if(!deferredViews)deferredViews=[NSMutableArray array];
                        [deferredViews addObject:managed];
                    }
                }
            }
            return;
        }
        if([controller isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")]) {
            UIView *listRoot=controller.viewIfLoaded;
            HGAPadReconcileShortVideoListGeometry(controller,nil);
            if(listRoot.window) {
                for(UIView *managed in HGAManaged.allObjects) {
                    if(managed.window==listRoot.window && HGAIsHeaderView(managed) && !managed.hidden) {
                        if(!deferredViews)deferredViews=[NSMutableArray array];
                        [deferredViews addObject:managed];
                    }
                }
            }
            return;
        }
        if([controller isKindOfClass:objc_lookUpClass("SSVideoSeriesFeedViewController")]) {
            UIView *feedView=controller.viewIfLoaded;
            CGFloat feedW=CGRectGetWidth(feedView.bounds);
            BOOL rotating=controller.transitionCoordinator!=nil ||
                (feedView.window && HGAPadWindowHasNativeRotation(feedView.window));
            if(feedW>=600.0 && !rotating) {
                Class pagerCls=objc_lookUpClass("FQRJXCategoryListContainerView");
                for(UIView *node in HGADescendants(feedView,16)) {
                    if(pagerCls && [node isKindOfClass:pagerCls]) {
                        HGAPadReconcileOuterCategoryPager(node);
                    }
                }
            }
            for(UIView *node in HGADescendants(feedView,16)) {
                if(HGAIsHeaderView(node) && !node.hidden) {
                    if(!deferredViews)deferredViews=[NSMutableArray array];
                    [deferredViews addObject:node];
                }
            }
            return;
        }
        if([controller isKindOfClass:objc_lookUpClass("SSKMPRankDetailPageViewController")]) {
            HGAInsetRankTop(HGAViewGetter(controller,"kmpContentView",controller.viewIfLoaded));
            return;
        }
        if(HGAIsFinderController(controller)){HGAApplyFinderChrome(controller);return;}
        if(HGAIsMineKMPController(controller)){HGAApplyMineKMPChrome(controller);return;}
        if([controller isKindOfClass:objc_lookUpClass("SSMineWorksKMPSubViewController")]) {
            HGAApplyMineWorksGlass(controller);return;
        }
        if([controller isKindOfClass:objc_lookUpClass("FQVSplitSecondaryViewController")]) {
            NSMutableArray<UIViewController *> *queue=[controller.childViewControllers mutableCopy];
            NSUInteger visited=0;
            while(queue.count && visited<16) {
                UIViewController *child=queue.firstObject;
                [queue removeObjectAtIndex:0];
                visited++;
                if(!child.isViewLoaded)continue;
                NSString *childKind=HGAPanelKind(child);
                if([childKind isEqual:@"episodes"] || HGAIsEpisodesSheetController(child))HGAApplyEpisodeController(child);
                else if([childKind isEqual:@"episode-page"])HGARefreshEpisodePage(child);
                else if(childKind){HGAApplyActionSheet(child.view,childKind);HGAApplyTypography(child.view);}
                if(child.childViewControllers.count)[queue addObjectsFromArray:child.childViewControllers];
            }
            HGAPadReconcileOwnerSplitLayout(HGAPadSplitOwnerForSecondary(controller));
            return;
        }
        NSString *kind=HGAPanelKind(controller);
        if([kind isEqual:@"episodes"] || HGAIsEpisodesSheetController(controller))HGAApplyEpisodeController(controller);
        else if([kind isEqual:@"episode-page"])HGARefreshEpisodePage(controller);
        else if(kind){HGAApplyActionSheet(controller.view,kind);HGAApplyTypography(controller.view);}
    }@finally {HGAApplying=NO;}
    for(UIView *v in deferredViews)HGAppearanceProcessView(v);
}
// The feed already supplies this episode's count before the separate comment
// request completes. Both native request strategies can display a placeholder
// in the meantime. Use the owner's formatter without changing its request/model.
static BOOL HGAReadCommentCountSelector(id object,const char *selectorName,NSInteger *outCount) {
    if(!object || !selectorName)return NO;
    SEL getter=sel_registerName(selectorName);
    Method method=class_getInstanceMethod(object_getClass(object),getter);
    const char *enc=method ? method_getTypeEncoding(method) : NULL;
    if(!enc)return NO;
    if(!strcmp(enc,"q16@0:8") || !strcmp(enc,"Q16@0:8")) {
        *outCount=((NSInteger(*)(id,SEL))objc_msgSend)(object,getter);
        return YES;
    }
    if(!strcmp(enc,"i16@0:8") || !strcmp(enc,"I16@0:8")) {
        *outCount=(NSInteger)((int(*)(id,SEL))objc_msgSend)(object,getter);
        return YES;
    }
    if(!strcmp(enc,"@16@0:8")) {
        id val=((id(*)(id,SEL))objc_msgSend)(object,getter);
        if([val isKindOfClass:NSNumber.class]) { *outCount=[val integerValue]; return YES; }
        if([val isKindOfClass:NSString.class] && [val length]) {
            NSInteger parsed=[val integerValue];
            if(parsed>0 || [val isEqualToString:@"0"]) { *outCount=parsed; return YES; }
        }
    }
    return NO;
}
static BOOL HGAReadCommentCountValue(id object,NSInteger *outCount) {
    if(!object)return NO;
    const char *selectors[]={"commentCount","episodeCommentCount","totalCommentCount","commentNum"};
    for(NSUInteger i=0;i<sizeof(selectors)/sizeof(selectors[0]);i++) {
        NSInteger val=0;
        if(HGAReadCommentCountSelector(object,selectors[i],&val)) {
            *outCount=val;
            if(val>0)return YES;
        }
    }
    return NO;
}
static NSInteger HGAPrimedCommentCountFromModel(id model) {
    if(!model)return 0;
    const char *paths[]={"videoData","episodeVideoData","seriesVideoData","derivateVideoData",
        "filterableEpisodeVideoData","filterableSeriesVideoData","albumVideoData","pugcVideoData",
        "shortVideoModel","videoInfo","statistics","statInfo","commentInfo"};
    const char *nested[]={"shortVideoModel","videoInfo","statistics","statInfo","commentInfo"};
    for(NSUInteger i=0;i<sizeof(paths)/sizeof(paths[0]);i++) {
        id sub=HGReadObjectGetter(model,paths[i]);
        if(!sub)continue;
        NSInteger count=0;
        if(HGAReadCommentCountValue(sub,&count) && count>0)return count;
        for(NSUInteger j=0;j<sizeof(nested)/sizeof(nested[0]);j++) {
            NSInteger innerCount=0;
            if(HGAReadCommentCountValue(HGReadObjectGetter(sub,nested[j]),&innerCount) && innerCount>0)
                return innerCount;
        }
    }
    NSInteger direct=0;
    if(HGAReadCommentCountValue(model,&direct) && direct>0)return direct;
    return 0;
}
static NSInteger HGAPrimedCommentCount(id manager) {
    if(![manager isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionCommentViewManager")] ||
       HGReadObjectGetter(manager,"countModel"))return 0;
    BOOL supported=NO;
    if(!HGABoolGetter(manager,@"supportComment",&supported) || !supported)return 0;
    id model=HGReadObjectGetter(manager,"model");
    id active=HGReadObjectGetter(model,"videoDataModel");
    NSInteger count=0;
    // The interaction wrapper can still be using its initial episode data.
    // The bound feed model already owns this item's short-video metadata.
    id feedData=HGReadObjectGetter(HGReadObjectGetter(active,"shortVideoModel"),"videoData");
    if(HGAReadCommentCountValue(feedData,&count))return count;
    count=HGAPrimedCommentCountFromModel(model);
    if(count>0)return count;

    id preload=HGReadObjectGetter(HGReadObjectGetter(active,"preloadShortVideoModel"),"videoData");
    id currentID=HGReadObjectGetter(feedData,"vid") ?: HGReadObjectGetter(active,"videoId");
    if(currentID && [currentID isEqual:HGReadObjectGetter(preload,"vid")] &&
       HGAReadCommentCountValue(preload,&count))return count;
    return 0;
}
static void HGAPrimeRightCommentCount(id manager,UIView *mountedView) {
    if(!mountedView) {
        // The native commentView getter creates its view on access. Initial
        // binding can precede that; the mounted view gets its own first pass.
        Ivar ivar=class_getInstanceVariable(object_getClass(manager),"_commentView");
        if(ivar && ivar_getTypeEncoding(ivar)[0]=='@')mountedView=object_getIvar(manager,ivar);
    }
    if(![mountedView isKindOfClass:objc_lookUpClass("SSShortVideoRightInteractionCommentView")])return;
    NSInteger count=HGAPrimedCommentCount(manager);
    if(count<=0)return;
    SEL shown=sel_registerName("commentCount"),paint=sel_registerName("updateCommentLabelWithCount:");
    Class viewClass=object_getClass(mountedView);
    Method countMethod=class_getInstanceMethod(viewClass,shown);
    if(countMethod && !strcmp(method_getTypeEncoding(countMethod),"d16@0:8") &&
       ((double(*)(id,SEL))objc_msgSend)(mountedView,shown)==(double)count)return;
    Method paintMethod=class_getInstanceMethod(viewClass,paint);
    if(paintMethod && !strcmp(method_getTypeEncoding(paintMethod),"v24@0:8q16"))
        ((void(*)(id,SEL,NSInteger))objc_msgSend)(mountedView,paint,count);
}
