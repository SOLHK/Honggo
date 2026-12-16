#import "Honggo.h"
#import "AppearancePreferences.h"
#import "RuntimeSupport.h"
#import <QuartzCore/QuartzCore.h>
#import <objc/message.h>
#include <math.h>
#include <string.h>

static char HGControlKey, HGControlBusyKey;
static NSHashTable<UIView *> *HGKnownControls;

@interface HGControlGlass : UIVisualEffectView
@property(nonatomic, weak) UIView *host;
@property(nonatomic, strong) UIColor *originalColor;
@property(nonatomic) BOOL originalOpaque;
@property(nonatomic, strong) NSArray *backgroundImages;
@property(nonatomic) BOOL attached;
@property(nonatomic) BOOL unclippedHost;
@property(nonatomic, weak) UIView *unclippedSuperview;
@property(nonatomic) NSTimeInterval lastTouch;
- (void)restore;
@end

@implementation HGControlGlass
- (void)restore {
    UIView *host = self.host;
    if (self.attached) {
        if (!host.backgroundColor || CGColorGetAlpha(host.backgroundColor.CGColor) < 0.001)
            host.backgroundColor = self.originalColor;
        if (!host.opaque) host.opaque = self.originalOpaque;
        if (self.unclippedHost) {
            host.clipsToBounds = YES;
            self.unclippedHost = NO;
        }
        if (self.unclippedSuperview) {
            self.unclippedSuperview.clipsToBounds = YES;
            self.unclippedSuperview = nil;
        }
        if ([host isKindOfClass:UIButton.class]) {
            UIButton *button = (UIButton *)host;
            for (NSUInteger state = 0; state < self.backgroundImages.count; state++) {
                id old = self.backgroundImages[state];
                if (![button backgroundImageForState:state] && old != NSNull.null)
                    [button setBackgroundImage:old forState:state];
            }
        }
    }
    self.attached = NO;
    self.effect = nil;
    [self removeFromSuperview];
}
- (void)didMoveToWindow {
    [super didMoveToWindow];
    if (!self.window) self.effect = nil;
    else [self setNeedsLayout];
}
- (void)layoutSubviews {
    [super layoutSubviews];
    if (!self.window || self.effect || !HGNativeGlassConfigured()) return;
    // Material creation waits for final geometry and attachment.
    if (self.bounds.size.width < 20 || self.bounds.size.height < 20) return;
    Class type = NSClassFromString(@"UIGlassEffect");
    UIVisualEffect *effect = ((id (*)(id, SEL, NSInteger))objc_msgSend)(type, sel_registerName("effectWithStyle:"), 0);
    if ([effect respondsToSelector:sel_registerName("setInteractive:")])
        ((void (*)(id, SEL, BOOL))objc_msgSend)(effect, sel_registerName("setInteractive:"), YES);
    self.effect = effect;
}
- (void)touched:(UIControl *)sender {
    if (!self.attached || !HGEnhancedDiagnostics()) return;
    NSTimeInterval now = NSProcessInfo.processInfo.systemUptime;
    if (now - self.lastTouch < 0.1) return;
    self.lastTouch = now;
    HGLog(@"control.touch", @{@"class": NSStringFromClass(sender.class),
        @"owner": NSStringFromClass(sender.superview.class), @"enabled": @(sender.enabled),
        @"selected": @(sender.selected)});
}
@end

UIUserInterfaceStyle HGGlassForegroundStyle(UIView *content, UITraitCollection *traits) {
    NSMutableArray<UIView *> *queue = [NSMutableArray arrayWithObject:content];
    NSUInteger white = 0, black = 0;
    for (NSUInteger index = 0; index < queue.count && index < 96; index++) {
        UIView *view = queue[index];
        if (view.hidden || view.alpha < 0.05) continue;
        UIColor *foreground = nil;
        BOOL button = [view isKindOfClass:UIButton.class];
        if (button) {
            UIButton *item = (UIButton *)view;
            if (item.currentTitle.length || item.currentAttributedTitle.length) foreground = item.currentTitleColor;
            else if (item.currentImage.renderingMode == UIImageRenderingModeAlwaysTemplate) foreground = item.tintColor;
        } else if ([view isKindOfClass:UILabel.class]) {
            UILabel *label = (UILabel *)view;
            if (label.text.length || label.attributedText.length) foreground = HGOriginalTabTitleColor(label);
        }
        if (foreground) {
                UIColor *color = [foreground resolvedColorWithTraitCollection:traits];
                CGFloat r = 0, g = 0, b = 0, a = 0;
                if ([color getRed:&r green:&g blue:&b alpha:&a] && a > 0.2) {
                    CGFloat luminance = r * 0.2126 + g * 0.7152 + b * 0.0722;
                    if (luminance > 0.82) white++;
                    if (luminance < 0.25) black++;
                }
        }
        // UIButton's current state updates before its titleLabel is laid out.
        // Do not count that stale internal label a second time.
        if (!button) [queue addObjectsFromArray:view.subviews];
    }
    if (white > black) return UIUserInterfaceStyleDark;
    if (black > white) return UIUserInterfaceStyleLight;
    return traits.userInterfaceStyle;
}

static BOOL HGControlHasAppearanceMaterial(UIView *control) {
    for (UIView *sub in control.subviews) {
        if ([sub.accessibilityIdentifier isEqualToString:@"honggo.appearance.material"]) return YES;
    }
    return NO;
}

static BOOL HGIsHistoryActionControlsOwner(UIView *owner) {
    if (!owner) return NO;
    Class historyActions = objc_lookUpClass("SSMineHistoryActionControlsView");
    Class historyRight = objc_lookUpClass("SS703MineHistoryRightView");
    return (historyActions && [owner isKindOfClass:historyActions]) ||
           (historyRight && [owner isKindOfClass:historyRight]);
}

static char HGControlHiddenDividersKey;
static void HGSyncControlOwnerDividers(UIView *owner, BOOL hide) {
    if (!HGIsHistoryActionControlsOwner(owner)) return;
    NSMapTable<UIView *, NSNumber *> *saved = objc_getAssociatedObject(owner, &HGControlHiddenDividersKey);
    if (!hide) {
        for (UIView *div in saved.keyEnumerator.allObjects)
            div.hidden = [[saved objectForKey:div] boolValue];
        if (saved) objc_setAssociatedObject(owner, &HGControlHiddenDividersKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        return;
    }
    for (UIView *sub in owner.subviews) {
        if ([sub isKindOfClass:UIControl.class] || [sub isKindOfClass:UIVisualEffectView.class] || sub.subviews.count > 0) continue;
        CGRect r = sub.bounds;
        if (CGRectGetWidth(r) > 0.0 && CGRectGetWidth(r) <= 2.0 &&
            CGRectGetHeight(r) >= 8.0 && CGRectGetHeight(r) <= 28.0) {
            if (!saved) {
                saved = [NSMapTable weakToStrongObjectsMapTable];
                objc_setAssociatedObject(owner, &HGControlHiddenDividersKey, saved, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
            if (![saved objectForKey:sub]) [saved setObject:@(sub.hidden) forKey:sub];
            if (!sub.hidden) sub.hidden = YES;
        }
    }
}

static CGRect HGControlGlassPlatterFrame(UIView *control, BOOL *outOverflow) {
    if (outOverflow) *outOverflow = NO;
    CGRect bounds = control.bounds;
    CGFloat w = CGRectGetWidth(bounds), h = CGRectGetHeight(bounds);
    if (w <= 0.0 || h <= 0.0 || ![control isKindOfClass:UIButton.class]) return bounds;
    UIButton *button = (UIButton *)control;
    NSString *title = button.currentTitle.length ? button.currentTitle : button.currentAttributedTitle.string;
    BOOL hasTitle = title.length > 0;
    UIImageView *iconView = nil;
    UILabel *labelView = nil;
    for (UIView *sub in button.subviews) {
        if (!iconView && [sub isKindOfClass:UIImageView.class]) iconView = (UIImageView *)sub;
        else if (!labelView && [sub isKindOfClass:UILabel.class]) labelView = (UILabel *)sub;
    }
    BOOL hasImage = (button.currentImage != nil) ||
        (iconView && !iconView.hidden && (iconView.image != nil || CGRectGetWidth(iconView.bounds) >= 12.0));
    BOOL historyBar = HGIsHistoryActionControlsOwner(control.superview);

    // Icon-only buttons must always render as a 1:1 iOS 26 circular Liquid Glass button,
    // never a taller-than-wide vertical pill (e.g. 28x40 sortButton beside "管理").
    if (hasImage && !hasTitle) {
        if (!historyBar && fabs(w - h) <= 1.0) return bounds;
        CGFloat side = historyBar ? 30.0 : MIN(MAX(MIN(w, h), 32.0), 36.0);
        CGPoint center = (iconView && !iconView.hidden && CGRectGetWidth(iconView.bounds) > 1.0 && CGRectGetHeight(iconView.bounds) > 1.0)
            ? CGPointMake(CGRectGetMidX(iconView.frame), CGRectGetMidY(iconView.frame))
            : CGPointMake(CGRectGetMidX(bounds), CGRectGetMidY(bounds));
        CGRect circle = CGRectMake(round((center.x - side * 0.5) * 2.0) * 0.5,
                                   round((center.y - side * 0.5) * 2.0) * 0.5,
                                   side, side);
        if (outOverflow) *outOverflow = !CGRectContainsRect(bounds, circle);
        return circle;
    }

    // Text buttons with taller-than-wide or cramped hit-boxes (e.g. 36x40 "管理" button)
    // must render as a balanced horizontal iOS 26 Liquid Glass capsule (width > height).
    if (hasTitle) {
        CGFloat textW = (labelView && !labelView.hidden && CGRectGetWidth(labelView.bounds) > 1.0)
            ? CGRectGetWidth(labelView.bounds) : 0.0;
        if (textW <= 1.0) {
            UIFont *font = labelView.font ?: [UIFont systemFontOfSize:14.0];
            textW = ceil([title sizeWithAttributes:@{NSFontAttributeName: font}].width);
        }
        BOOL deformedOrCramped = (w < h + 8.0) || (w < textW + 18.0) || (historyBar && h > 36.0);
        if (!deformedOrCramped) return bounds;
        CGFloat targetH = historyBar ? 30.0 : MIN(32.0, h);
        CGFloat minPad = historyBar ? 22.0 : 24.0;
        CGFloat targetW = MAX(historyBar ? 50.0 : (targetH + 16.0), ceil(textW + minPad));
        CGPoint center = (labelView && !labelView.hidden && CGRectGetWidth(labelView.bounds) > 1.0)
            ? CGPointMake(CGRectGetMidX(labelView.frame), CGRectGetMidY(labelView.frame))
            : CGPointMake(CGRectGetMidX(bounds), CGRectGetMidY(bounds));
        CGRect capsule = CGRectMake(round((center.x - targetW * 0.5) * 2.0) * 0.5,
                                    round((center.y - targetH * 0.5) * 2.0) * 0.5,
                                    targetW, targetH);
        if (outOverflow) *outOverflow = !CGRectContainsRect(bounds, capsule);
        return capsule;
    }
    return bounds;
}

void HGStyleControl(UIView *control) {
    if (!control) return;
    HGControlGlass *glass = objc_getAssociatedObject(control, &HGControlKey);
    if (objc_getAssociatedObject(control, &HGControlBusyKey)) return;
    objc_setAssociatedObject(control, &HGControlBusyKey, @YES, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    @try {
        if (control.window) {
            if (!HGKnownControls) HGKnownControls = [NSHashTable weakObjectsHashTable];
            [HGKnownControls addObject:control];
        } else [HGKnownControls removeObject:control];
        BOOL eligible = HGIsEnabled(HGGlassControls) && HGNativeGlassConfigured() && control.window &&
            !control.hidden && control.alpha >= 0.999 &&
            control.bounds.size.width >= 20 && control.bounds.size.height >= 20 &&
            control.bounds.size.height <= 100 && control.bounds.size.width <= 500 &&
            !control.layer.mask && CGAffineTransformIsIdentity(control.transform) &&
            !HGControlHasAppearanceMaterial(control) &&
            !([control isKindOfClass:UIButton.class] && ((UIButton *)control).configuration);
        if (!eligible) {
            HGSyncControlOwnerDividers(control.superview, HGIsEnabled(HGGlassControls) && HGNativeGlassConfigured() && control.superview.window != nil);
            [glass restore];
            return;
        }
        HGSyncControlOwnerDividers(control.superview, YES);
        if (!glass) {
            glass = [[HGControlGlass alloc] initWithEffect:nil];
            glass.host = control;
            glass.userInteractionEnabled = NO;
            glass.accessibilityElementsHidden = YES;
            glass.accessibilityIdentifier = @"honggo.control.glass";
            glass.backgroundColor = UIColor.clearColor;
            glass.contentView.backgroundColor = UIColor.clearColor;
            glass.opaque = NO;
            Class corners = NSClassFromString(@"UICornerConfiguration");
            SEL factory = sel_registerName("capsuleConfiguration");
            SEL setter = sel_registerName("setCornerConfiguration:");
            if ([corners respondsToSelector:factory] && [glass respondsToSelector:setter])
                ((void (*)(id, SEL, id))objc_msgSend)(glass, setter, ((id (*)(id, SEL))objc_msgSend)(corners, factory));
            objc_setAssociatedObject(control, &HGControlKey, glass, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            if ([control isKindOfClass:UIControl.class])
                [(UIControl *)control addTarget:glass action:@selector(touched:) forControlEvents:UIControlEventTouchDown];
            HGLog(@"control.glass", @{@"class": NSStringFromClass(control.class),
                @"owner": NSStringFromClass(control.superview.class)});
        }
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        if (!glass.attached || (control.backgroundColor && CGColorGetAlpha(control.backgroundColor.CGColor) > 0.001))
            glass.originalColor = control.backgroundColor;
        if (!glass.attached || control.opaque) glass.originalOpaque = control.opaque;
        control.backgroundColor = UIColor.clearColor;
        control.opaque = NO;
        if ([control isKindOfClass:UIButton.class]) {
            UIButton *button = (UIButton *)control;
            // Configured buttons own their background through UIKit; do not override that system.
            if (button.configuration) { [glass restore]; [CATransaction commit]; return; }
            NSMutableArray *images = glass.backgroundImages ? glass.backgroundImages.mutableCopy : [NSMutableArray array];
            for (NSUInteger state = 0; state < 8; state++) {
                UIImage *image = [button backgroundImageForState:state];
                if (images.count <= state) [images addObject:image ?: (id)NSNull.null];
                else if (image) images[state] = image;
                if (image) [button setBackgroundImage:nil forState:state];
            }
            glass.backgroundImages = images;
        }
        BOOL overflow = NO;
        CGRect platterFrame = HGControlGlassPlatterFrame(control, &overflow);
        if (overflow) {
            if (control.clipsToBounds) {
                control.clipsToBounds = NO;
                glass.unclippedHost = YES;
            }
            UIView *ownerView = control.superview;
            if (ownerView && ownerView.clipsToBounds && ![ownerView isKindOfClass:UIScrollView.class]) {
                ownerView.clipsToBounds = NO;
                glass.unclippedSuperview = ownerView;
            }
        } else if (glass.unclippedHost) {
            control.clipsToBounds = YES;
            glass.unclippedHost = NO;
        }
        glass.attached = YES;
        glass.frame = platterFrame;
        glass.overrideUserInterfaceStyle = HGGlassForegroundStyle(control, control.traitCollection);
        glass.autoresizingMask = CGRectEqualToRect(platterFrame, control.bounds)
            ? (UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight)
            : UIViewAutoresizingNone;
        if (glass.superview != control) [control insertSubview:glass atIndex:0];
        else [control sendSubviewToBack:glass];
        [glass setNeedsLayout];
        [glass layoutIfNeeded];
        [CATransaction commit];
    } @finally {
        objc_setAssociatedObject(control, &HGControlBusyKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
}

// Verified getter names in Eggplant 7.4.3.33. Empty string means the view itself
// is a single gesture-backed action, not an arbitrary content container.
static const struct { const char *className; const char *getters; } HGControlTargets[] = {
    {"SS703MineHistoryRightView", "searchButton moreButton"},
    {"SSMineHistoryActionControlsView", "sortButton managementButton"},
    {"SSModalDefaultNavigationBar", "leftButton rightButton"},
    {"SSCharacterProfileNavBarView", "backButton shareButton publishButton followButton"},
    {"SSCategoryContainerNavigationBar", "backView"},
    {"SSSearchCategoryNavigationBar", "backView"},
    {"SS511ProfileEditButtonView", ""},
    {"HGToolBarView", "moreButton closeButton gameCenterButton"},
    {"SSMyUserCustomHeaderBar", "leftBtn followButton moreBtn shareBtn voteEntranceBtn"},
    {"SSShortVideoRightInteractionMoreView", "moreButton"},
    {"FQVGVideoGameTopBar", "backButton expandButton replayButton"},
    {"SSShortVideoDetailSeriesViewController", "backButton moreButton shareButton"},
    {"SSMyUser621SideBarViewController", "settingButton"},
    {"SSMyUserFollowUpdateTabViewController", "editButton"},
    {"SSMyUser637VideoSubViewController", "editButton"},
    {"SSMyUserSubscribeSubViewController", "editButton"},
    {"SSVideoTabViewController", "editButton"},
    {"SSVideoSeries649RecentViewController", "editButton"},
    {"SSVideoCollectHeaderCell", "editButton"},
    {"SSVideoSeriesFeedRecentHeader", "editButton"},
};

static void HGRefreshControls(id owner, NSArray<NSString *> *getters) {
    UIView *root = [owner isKindOfClass:UIViewController.class] ? [(UIViewController *)owner viewIfLoaded] : owner;
    if (!root) return;
    if (getters.count == 0) { HGStyleControl(owner); return; }
    for (NSString *name in getters) {
        SEL selector = NSSelectorFromString(name);
        Method method = class_getInstanceMethod([owner class], selector);
        if (!method || strcmp(method_getTypeEncoding(method), "@16@0:8")) continue;
        id value = ((id (*)(id, SEL))objc_msgSend)(owner, selector);
        if (![value isKindOfClass:UIView.class] || ![value isDescendantOfView:root]) continue;
        HGStyleControl(value);
    }
}
void HGInstallControls(void) {
    static dispatch_once_t observe;
    dispatch_once(&observe, ^{
        __block BOOL previous=HGAppearanceGlassEnabled();
        [NSNotificationCenter.defaultCenter addObserverForName:HGAppearanceDidChangeNotification object:nil
            queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) {
                HGPrepareNativeGlass();
                BOOL enabled=HGAppearanceGlassEnabled();
                if (previous==enabled) return;
                previous=enabled;
                for (UIView *control in HGKnownControls.allObjects) HGStyleControl(control);
            }];
    });
    static NSMutableDictionary<NSString *, NSValue *> *replacements;
    if (!replacements) replacements = [NSMutableDictionary dictionary];
    NSUInteger installed = 0, available = 0;
    for (NSUInteger i = 0; i < sizeof(HGControlTargets) / sizeof(HGControlTargets[0]); i++) {
        Class cls = objc_lookUpClass(HGControlTargets[i].className);
        BOOL controller = [cls isSubclassOfClass:UIViewController.class];
        NSString *className = @(HGControlTargets[i].className);
        if (!controller && ![cls isSubclassOfClass:UIView.class]) {
            HGRecordCapability([@"control." stringByAppendingString:className],
                @{@"module": @"controls", @"class": className,
                  @"state": cls ? @"unavailable" : @"missing-class",
                  @"reason": @"known control owner is not available with its expected base class"});
            continue;
        }
        available++;
        NSString *names = @(HGControlTargets[i].getters);
        NSArray *getters = names.length ? [names componentsSeparatedByString:@" "] : @[];
        NSArray *lifecycle = controller ? @[@"viewDidLayoutSubviews"] : @[@"layoutSubviews", @"didMoveToWindow"];
        NSUInteger targetInstalled = 0;
        for (NSString *name in lifecycle) {
            SEL selector = NSSelectorFromString(name);
            NSString *key = [NSString stringWithFormat:@"hook.controls.instance.%@.%@", className, name];
            IMP hook = (IMP)[replacements[key] pointerValue];
            if (hook) {
                if (HGInstallVerifiedHook(cls, selector, "v16@0:8", hook, @"controls") != NULL) targetInstalled++;
                continue;
            }
            Method method = class_getInstanceMethod(cls, selector);
            const char *encoding = method ? method_getTypeEncoding(method) : NULL;
            if (!encoding || strcmp(encoding, "v16@0:8")) {
                HGRecordCapability(key, @{@"module": @"controls", @"class": className,
                    @"selector": name, @"expected": @"v16@0:8", @"actual": encoding ? @(encoding) : @"missing",
                    @"state": method ? @"abi-mismatch" : @"missing-method"});
                continue;
            }
            __block IMP original = method_getImplementation(method);
            hook = imp_implementationWithBlock(^(id view) {
                ((void (*)(id, SEL))original)(view, selector);
                HGRefreshControls(view, getters);
            });
            IMP verifiedOriginal = HGInstallVerifiedHook(cls, selector, "v16@0:8", hook, @"controls");
            if (!verifiedOriginal) { imp_removeBlock(hook); continue; }
            original = verifiedOriginal;
            replacements[key] = [NSValue valueWithPointer:(const void *)hook];
            targetInstalled++;
        }
        if (targetInstalled) installed++;
        HGRecordCapability([@"control." stringByAppendingString:className],
            @{@"module": @"controls", @"class": className,
              @"state": targetInstalled == lifecycle.count ? @"installed" : targetInstalled ? @"partial" : @"unavailable",
              @"installed": @(targetInstalled), @"required": @(lifecycle.count)});
    }
    HGRecordCapability(@"module.controls", @{@"module": @"controls",
        @"state": !HGIsEnabled(HGGlassControls) ? @"disabled" : installed == sizeof(HGControlTargets) / sizeof(HGControlTargets[0]) ? @"installed" : installed ? @"partial" : @"unavailable",
        @"available": @(available), @"installed": @(installed),
        @"reason": @"known control owners only; missing targets can retry on the next startup pass"});
}

NSDictionary *HGInterfaceSnapshot(void) {
    // Main-thread, bounded structural snapshot. No titles, images or accessibility text.
    NSMutableArray *nodes = [NSMutableArray array];
    NSMutableArray<UIView *> *queue = [NSMutableArray array];
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:UIWindowScene.class] || scene.activationState != UISceneActivationStateForegroundActive) continue;
        for (UIWindow *window in ((UIWindowScene *)scene).windows) if (!window.hidden) [queue addObject:window];
    }
    for (NSUInteger i = 0; i < queue.count && i < 200; i++) {
        UIView *view = queue[i];
        NSMutableDictionary *node = [@{@"class": NSStringFromClass(view.class),
            @"frame": NSStringFromCGRect(view.frame), @"bounds": NSStringFromCGRect(view.bounds),
            @"hidden": @(view.hidden), @"alpha": @(view.alpha), @"clips": @(view.clipsToBounds),
            @"mask": @(view.layer.mask != nil), @"opaque": @(view.opaque)} mutableCopy];
        if ([view isKindOfClass:UIVisualEffectView.class])
            node[@"effect"] = NSStringFromClass(((UIVisualEffectView *)view).effect.class) ?: @"none";
        if ([view isKindOfClass:UIScrollView.class]) {
            UIScrollView *scroll = (UIScrollView *)view;
            node[@"offset"] = NSStringFromCGPoint(scroll.contentOffset);
            node[@"contentSize"] = NSStringFromCGSize(scroll.contentSize);
            node[@"inset"] = NSStringFromUIEdgeInsets(scroll.contentInset);
            node[@"adjustedInset"] = NSStringFromUIEdgeInsets(scroll.adjustedContentInset);
        }
        [nodes addObject:node];
        // Avoid reading content cells and system material internals.
        if (![view isKindOfClass:UITableViewCell.class] && ![view isKindOfClass:UICollectionViewCell.class] &&
            ![view isKindOfClass:UIVisualEffectView.class] && queue.count < 200) {
            for (UIView *child in view.subviews) { if (queue.count >= 200) break; [queue addObject:child]; }
        }
    }
    NSMutableArray *surfaces = [NSMutableArray array];
    for (UIView *view in HGKnownControls.allObjects) {
        if (surfaces.count >= 100) break;
        HGControlGlass *glass = objc_getAssociatedObject(view, &HGControlKey);
        if (!glass) continue;
        [surfaces addObject:@{@"class": NSStringFromClass(view.class), @"attached": @(glass.attached),
            @"inWindow": @((BOOL)(view.window != nil)), @"opaque": @(view.opaque),
            @"backgroundAlpha": @(view.backgroundColor ? CGColorGetAlpha(view.backgroundColor.CGColor) : 0),
            @"effect": NSStringFromClass(glass.effect.class) ?: @"none"}];
    }
    return @{@"nativeGlassConfigured": @(HGNativeGlassConfigured()), @"runtime": HGRuntimeSnapshot(),
        @"startupGlassOverride": @(HGNativeGlassStartupOverride()),
        @"compatibility": [NSBundle.mainBundle objectForInfoDictionaryKey:@"UIDesignRequiresCompatibility"] ?: NSNull.null,
        @"reduceTransparency": @(UIAccessibilityIsReduceTransparencyEnabled()),
        @"increaseContrast": @(UIAccessibilityDarkerSystemColorsEnabled()),
        @"nodes": nodes, @"truncated": @(queue.count >= 200), @"controls": surfaces};
}
