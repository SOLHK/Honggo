#import "Honggo.h"

@interface SSMineHistoryActionControlsView : UIView
@property(nonatomic, strong) UIButton *sortButton;
@property(nonatomic, strong) UIButton *managementButton;
@property(nonatomic) NSUInteger taps;
@end
@implementation SSMineHistoryActionControlsView
- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        _sortButton = [UIButton buttonWithType:UIButtonTypeCustom];
        [_sortButton setTitle:@"筛选" forState:UIControlStateNormal];
        _sortButton.backgroundColor = UIColor.redColor;
        [_sortButton addTarget:self action:@selector(tap:) forControlEvents:UIControlEventTouchUpInside];
        [self addSubview:_sortButton];
        _managementButton = [UIButton buttonWithType:UIButtonTypeSystem];
        _managementButton.configuration = UIButtonConfiguration.filledButtonConfiguration;
        [self addSubview:_managementButton];
    }
    return self;
}
- (void)tap:(id)sender { self.taps++; }
- (void)layoutSubviews {
    [super layoutSubviews];
    if (CGRectGetWidth(self.bounds) >= 150.0) {
        self.sortButton.frame = CGRectMake(0, 0, 70, 36);
        self.managementButton.frame = CGRectMake(80, 0, 70, 36);
    }
}
@end

NSArray<NSDictionary *> *HGRunControlTests(UIView *root) {
    NSMutableArray *results = [NSMutableArray array];
    void (^check)(BOOL, NSString *) = ^(BOOL pass, NSString *name) {
        [results addObject:@{@"passed": @(pass), @"name": name}];
    };
    BOOL saved=HGIsEnabled(HGGlassControls);
    HGSetEnabled(HGGlassControls, YES);
    IMP before = class_getMethodImplementation(UIButton.class, @selector(layoutSubviews));
    HGInstallControls();
    check(before == class_getMethodImplementation(UIButton.class, @selector(layoutSubviews)), @"control styling does not hook UIKit button globally");
    SSMineHistoryActionControlsView *owner = [[SSMineHistoryActionControlsView alloc] initWithFrame:CGRectMake(20, 180, 180, 40)];
    [root addSubview:owner];
    [owner layoutSubviews];
    UIButton *button = owner.sortButton;
    NSArray *targets = button.allTargets.allObjects;
    UIVisualEffectView *glass = (UIVisualEffectView *)button.subviews.firstObject;
    check([glass isKindOfClass:UIVisualEffectView.class] &&
        [NSStringFromClass(glass.effect.class) isEqual:@"UIGlassEffect"], @"known history button receives native UIGlassEffect after attachment");
    [button setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
    [owner layoutSubviews];
    check(glass.overrideUserInterfaceStyle == UIUserInterfaceStyleDark, @"white host title retains contrast with dark glass");
    [button setTitleColor:UIColor.blackColor forState:UIControlStateNormal];
    [owner layoutSubviews];
    check(glass.overrideUserInterfaceStyle == UIUserInterfaceStyleLight, @"black host title retains contrast with light glass");
    check(!glass.userInteractionEnabled && CGRectEqualToRect(glass.frame, button.bounds) &&
        CGRectEqualToRect(button.frame, CGRectMake(0, 0, 70, 36)), @"glass preserves button geometry and cannot intercept taps");
    [button sendActionsForControlEvents:UIControlEventTouchUpInside];
    check(owner.taps == 1 && [button.currentTitle isEqual:@"筛选"], @"host button title and target action survive glass styling");
    for (NSUInteger i = 0; i < 20; i++) [owner layoutSubviews];
    check(button.allTargets.count == targets.count && button.subviews.firstObject == glass,
        @"repeated layouts retain one material and one diagnostic target");
    check(owner.managementButton.configuration != nil &&
        ![owner.managementButton.subviews.firstObject.accessibilityIdentifier isEqual:@"honggo.control.glass"],
        @"UIKit configured button retains its existing appearance contract");
    UIControl *menu = [[NSClassFromString(@"HGSettingsMenuControl") alloc]
        initWithFrame:CGRectMake(20, 240, 320, 72)];
    [root addSubview:menu];
    [menu layoutSubviews];
    UIVisualEffectView *menuGlass = (UIVisualEffectView *)menu.subviews.firstObject;
    check([menuGlass isKindOfClass:UIVisualEffectView.class] && menuGlass.effect != nil,
        @"settings menu fixture starts with attached native glass");
    for (NSNumber *highlighted in @[@YES, @NO, @YES, @NO]) {
        menu.highlighted = highlighted.boolValue;
        // No layout/capture between the touch state setter and this assertion.
        check(CGColorGetAlpha(menu.backgroundColor.CGColor) < 0.001 && !menu.opaque &&
            menu.subviews.firstObject == menuGlass,
            @"settings menu touch-state writes cannot leave an opaque rectangle behind the capsule");
    }
    [menu removeFromSuperview];
    check([menu.backgroundColor isEqual:UIColor.secondarySystemGroupedBackgroundColor],
        @"detaching settings menu restores its normal host fill");
    [root addSubview:menu];
    check(CGColorGetAlpha(menu.backgroundColor.CGColor) < 0.001,
        @"returning settings menu clears restored host fill before another layout");
    HGSetEnabled(HGGlassControls, NO);
    check(glass.superview == nil, @"the master immediately removes glass from a mounted control before another layout");
    menu.highlighted = YES;
    check([menu.backgroundColor isEqual:UIColor.tertiarySystemFillColor],
        @"disabled glass preserves the menu highlight fill");
    menu.highlighted = NO;
    check([menu.backgroundColor isEqual:UIColor.secondarySystemGroupedBackgroundColor],
        @"disabled glass preserves the menu normal fill");
    [menu removeFromSuperview];
    [owner layoutSubviews];
    check(glass.superview == nil && [button.backgroundColor isEqual:UIColor.redColor], @"disabling custom glass restores host button fill");
    HGSetEnabled(HGGlassControls, YES);
    check(glass.superview == button, @"enabling the master immediately restores glass on the same mounted button");

    // 7.4.9.32 device geometry: SSMineHistoryActionControlsView (84x40) mounts a 28x40
    // icon-only sortButton, a 1x12 divider, and a 36x40 "管理" managementButton.
    SSMineHistoryActionControlsView *compactHistory = [[SSMineHistoryActionControlsView alloc] initWithFrame:CGRectMake(340, 2, 84, 40)];
    compactHistory.clipsToBounds = YES;
    [root addSubview:compactHistory];
    UIButton *iconSort = [UIButton buttonWithType:UIButtonTypeCustom];
    iconSort.frame = CGRectMake(0, 0, 28, 40);
    iconSort.clipsToBounds = YES;
    [iconSort setImage:[UIImage systemImageNamed:@"arrow.up.arrow.down"] forState:UIControlStateNormal];
    [iconSort layoutIfNeeded];
    iconSort.imageView.frame = CGRectMake(2, 8, 24, 24);
    UIView *divider = [[UIView alloc] initWithFrame:CGRectMake(39, 14, 1, 12)];
    divider.backgroundColor = [UIColor colorWithWhite:0 alpha:0.08];
    UIButton *manageBtn = [UIButton buttonWithType:UIButtonTypeCustom];
    manageBtn.frame = CGRectMake(48, 0, 36, 40);
    manageBtn.clipsToBounds = YES;
    [manageBtn setTitle:@"管理" forState:UIControlStateNormal];
    [manageBtn setTitleColor:UIColor.blackColor forState:UIControlStateNormal];
    [manageBtn layoutIfNeeded];
    manageBtn.titleLabel.frame = CGRectMake(4, 10, 28, 20);
    [compactHistory.sortButton removeFromSuperview];
    [compactHistory.managementButton removeFromSuperview];
    compactHistory.sortButton = iconSort;
    compactHistory.managementButton = manageBtn;
    [compactHistory addSubview:iconSort];
    [compactHistory addSubview:divider];
    [compactHistory addSubview:manageBtn];
    [compactHistory layoutSubviews];
    UIVisualEffectView *sortPlatter = (UIVisualEffectView *)iconSort.subviews.firstObject;
    UIVisualEffectView *managePlatter = (UIVisualEffectView *)manageBtn.subviews.firstObject;
    CGRect sortInOwner = [sortPlatter convertRect:sortPlatter.bounds toView:compactHistory];
    CGRect manageInOwner = [managePlatter convertRect:managePlatter.bounds toView:compactHistory];
    check(fabs(CGRectGetWidth(sortPlatter.frame) - 30.0) < 0.01 &&
        fabs(CGRectGetHeight(sortPlatter.frame) - 30.0) < 0.01 &&
        CGRectGetWidth(managePlatter.frame) >= 50.0 &&
        fabs(CGRectGetHeight(managePlatter.frame) - 30.0) < 0.01 &&
        CGRectGetWidth(managePlatter.frame) > CGRectGetHeight(managePlatter.frame) + 18.0 &&
        CGRectGetMinX(manageInOwner) >= CGRectGetMaxX(sortInOwner) + 8.0 &&
        divider.hidden && !iconSort.clipsToBounds && !manageBtn.clipsToBounds && !compactHistory.clipsToBounds,
        @"28x40 sort icon and 36x40 manage text reshape into a 30x30 circle and horizontal 30pt capsule with hidden divider");
    HGSetEnabled(HGGlassControls, NO);
    check(!divider.hidden && iconSort.clipsToBounds && manageBtn.clipsToBounds && compactHistory.clipsToBounds,
        @"disabling control glass restores narrow history button clipping and divider visibility");
    [compactHistory removeFromSuperview];

    HGSetEnabled(HGGlassControls, saved);
    [owner removeFromSuperview];
    return results;
}
