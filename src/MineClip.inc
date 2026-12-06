// Follow only the current list's ancestor chain, never scan cells or resize
// host content. Both expanded and pinned headers must reveal the glass area.
@interface HGMineClipRecord : NSObject
@property(nonatomic) BOOL clips;
@property(nonatomic) BOOL captured;
@property(nonatomic, strong) CAShapeLayer *mask;
@property(nonatomic, strong) id top;
@property(nonatomic, strong) id bottom;
@property(nonatomic) BOOL topHidden;
@property(nonatomic) BOOL bottomHidden;
@property(nonatomic) BOOL resizedLeaf;
@property(nonatomic) CGRect originalFrame;
@property(nonatomic) CGRect appliedFrame;
@property(nonatomic) UIEdgeInsets originalInset;
@property(nonatomic) UIEdgeInsets appliedInset;
@property(nonatomic) UIEdgeInsets originalIndicator;
@property(nonatomic) UIEdgeInsets appliedIndicator;
@property(nonatomic) BOOL insetOwned;
- (void)restore:(UIView *)view;
- (void)apply:(UIView *)view height:(CGFloat)height movingViewport:(BOOL)movingViewport;
- (void)applyLeafViewport:(UIScrollView *)scroll extra:(CGFloat)extra;
@end
@implementation HGMineClipRecord
- (void)captureIfNeeded:(UIView *)view {
    if (self.captured) return;
    self.captured = YES;
    self.clips = view.clipsToBounds;
    for (NSString *name in @[@"topEdgeEffect", @"bottomEdgeEffect"]) {
        id edge = HGObject(view, name.UTF8String);
        if (![edge respondsToSelector:@selector(setHidden:)] || ![edge respondsToSelector:sel_registerName("isHidden")]) continue;
        BOOL hidden = ((BOOL (*)(id, SEL))objc_msgSend)(edge, sel_registerName("isHidden"));
        if ([name isEqual:@"topEdgeEffect"]) { self.top = edge; self.topHidden = hidden; }
        else { self.bottom = edge; self.bottomHidden = hidden; }
    }
}
- (void)restore:(UIView *)view {
    if (view.layer.mask == self.mask) view.layer.mask = nil;
    if (self.resizedLeaf) {
        if (HGNear(view.frame.size.height, self.appliedFrame.size.height)) {
            CGRect restored = view.frame;
            restored.size.height = self.originalFrame.size.height;
            view.frame = restored;
        }
        if (self.insetOwned && [view isKindOfClass:UIScrollView.class]) {
            UIScrollView *scroll = (UIScrollView *)view;
            if (HGNear(scroll.contentInset.bottom, self.appliedInset.bottom)) {
                UIEdgeInsets inset = scroll.contentInset;
                inset.bottom = self.originalInset.bottom;
                scroll.contentInset = inset;
            }
            if (HGNear(scroll.verticalScrollIndicatorInsets.bottom, self.appliedIndicator.bottom)) {
                UIEdgeInsets ind = scroll.verticalScrollIndicatorInsets;
                ind.bottom = self.originalIndicator.bottom;
                scroll.verticalScrollIndicatorInsets = ind;
            }
        }
        self.resizedLeaf = NO;
        self.insetOwned = NO;
    }
    if (view.clipsToBounds != self.clips) view.clipsToBounds = self.clips;
    if (self.top) ((void (*)(id, SEL, BOOL))objc_msgSend)(self.top, @selector(setHidden:), self.topHidden);
    if (self.bottom) ((void (*)(id, SEL, BOOL))objc_msgSend)(self.bottom, @selector(setHidden:), self.bottomHidden);
}
- (void)applyLeafViewport:(UIScrollView *)scroll extra:(CGFloat)extra {
    [self captureIfNeeded:scroll];
    if (scroll.layer.mask == self.mask) scroll.layer.mask = nil;
    CGRect cur = scroll.frame;
    CGRect baseline = cur;
    if (self.resizedLeaf && HGNear(cur.size.height, self.appliedFrame.size.height))
        baseline.size.height = self.originalFrame.size.height;
    self.originalFrame = baseline;
    if (!self.insetOwned || !HGNear(scroll.contentInset.bottom, self.appliedInset.bottom))
        self.originalInset = scroll.contentInset;
    if (!self.insetOwned || !HGNear(scroll.verticalScrollIndicatorInsets.bottom, self.appliedIndicator.bottom))
        self.originalIndicator = scroll.verticalScrollIndicatorInsets;
    CGRect target = baseline;
    target.size.height += extra;
    self.appliedFrame = target;
    self.resizedLeaf = YES;
    // Grow bottom inset by the exact viewport delta so maxOffsetY stays
    // invariant for the host's nested scroll coordinator while UICollectionView
    // mounts cells all the way to the screen bottom without white pop-in bands.
    UIEdgeInsets inset = scroll.contentInset;
    inset.bottom = self.originalInset.bottom + extra;
    UIEdgeInsets ind = scroll.verticalScrollIndicatorInsets;
    ind.bottom = self.originalIndicator.bottom + extra;
    self.appliedInset = inset;
    self.appliedIndicator = ind;
    self.insetOwned = YES;
    if (!UIEdgeInsetsEqualToEdgeInsets(scroll.contentInset, inset)) scroll.contentInset = inset;
    if (!UIEdgeInsetsEqualToEdgeInsets(scroll.verticalScrollIndicatorInsets, ind))
        scroll.verticalScrollIndicatorInsets = ind;
    if (!HGRectNear(scroll.frame, target)) scroll.frame = target;
    if (!scroll.clipsToBounds) scroll.clipsToBounds = YES;
    if (self.top) ((void (*)(id, SEL, BOOL))objc_msgSend)(self.top, @selector(setHidden:), YES);
    if (self.bottom) ((void (*)(id, SEL, BOOL))objc_msgSend)(self.bottom, @selector(setHidden:), YES);
}
- (void)apply:(UIView *)view height:(CGFloat)height movingViewport:(BOOL)movingViewport {
    [self captureIfNeeded:view];
    if (self.resizedLeaf) {
        if (HGNear(view.frame.size.height, self.appliedFrame.size.height)) {
            CGRect restored = view.frame;
            restored.size.height = self.originalFrame.size.height;
            view.frame = restored;
        }
        if (self.insetOwned && [view isKindOfClass:UIScrollView.class]) {
            UIScrollView *scroll = (UIScrollView *)view;
            if (HGNear(scroll.contentInset.bottom, self.appliedInset.bottom)) {
                UIEdgeInsets inset = scroll.contentInset;
                inset.bottom = self.originalInset.bottom;
                scroll.contentInset = inset;
            }
            if (HGNear(scroll.verticalScrollIndicatorInsets.bottom, self.appliedIndicator.bottom)) {
                UIEdgeInsets ind = scroll.verticalScrollIndicatorInsets;
                ind.bottom = self.originalIndicator.bottom;
                scroll.verticalScrollIndicatorInsets = ind;
            }
        }
        self.resizedLeaf = NO;
        self.insetOwned = NO;
    }
    if (movingViewport) {
        // History/Collection taps animate a horizontal pager's bounds without
        // calling the outer Mine scroll delegate. A mask in those moving
        // coordinates stays on the old page and clips the incoming page to
        // nothing (or half its width). The stationary outer/tabs masks already
        // provide the screen boundary. Release only this pager's clipping;
        // never chase its contentOffset or interfere with its animation.
        if (view.layer.mask == self.mask) view.layer.mask = nil;
    } else {
        if (!self.mask) {
            self.mask = [CAShapeLayer layer]; self.mask.fillColor = UIColor.blackColor.CGColor;
        }
        CGRect clip = view.bounds; clip.size.height = height;
        if (!CGRectEqualToRect(self.mask.frame, clip)) {
            BOOL resize = !CGSizeEqualToSize(self.mask.bounds.size, clip.size) || !self.mask.path;
            self.mask.frame = clip;
            if (resize) {
                CGPathRef path = CGPathCreateWithRect((CGRect){CGPointZero, clip.size}, NULL);
                self.mask.path = path; CGPathRelease(path);
            }
        }
        view.layer.mask = self.mask;
    }
    view.clipsToBounds = NO;
    // Preserve the inner list's own top boundary; only the outer coordinator
    // had a redundant top edge effect behind the custom header.
    if (self.top && [view isKindOfClass:objc_lookUpClass("SSMyUser637NestedContainerScrollView")])
        ((void (*)(id, SEL, BOOL))objc_msgSend)(self.top, @selector(setHidden:), YES);
    if (self.bottom) ((void (*)(id, SEL, BOOL))objc_msgSend)(self.bottom, @selector(setHidden:), YES);
}
@end
static char HGMineClipKey;
static char HGMineBottomExtensionKey;
static UIColor *HGMineOpaqueSurfaceColor(UIView *view) {
    if (!view || view.hidden || view.alpha < 0.9) return nil;
    UIColor *color = view.backgroundColor;
    if (!color && view.layer.backgroundColor) color = [UIColor colorWithCGColor:view.layer.backgroundColor];
    if (!color) return nil;
    CGFloat r = 0, g = 0, b = 0, a = 0;
    if (![[color resolvedColorWithTraitCollection:view.traitCollection] getRed:&r green:&g blue:&b alpha:&a])
        return nil;
    return a > 0.9 ? color : nil;
}
static UIColor *HGMineTabSurfaceColor(UIView *tabs, UIView *leaf) {
    UIColor *color = HGMineOpaqueSurfaceColor(leaf);
    if (!color) color = HGMineOpaqueSurfaceColor(HGView(tabs, "bottomBgView"));
    if (!color) color = HGMineOpaqueSurfaceColor(HGView(tabs, "bgView"));
    if (!color) color = HGMineOpaqueSurfaceColor(tabs);
    if (!color && tabs) {
        CGFloat tw = CGRectGetWidth(tabs.bounds), th = CGRectGetHeight(tabs.bounds);
        for (UIView *sub in tabs.subviews) {
            if (CGRectGetWidth(sub.bounds) >= tw - 2.0 && CGRectGetHeight(sub.bounds) >= th - 2.0) {
                color = HGMineOpaqueSurfaceColor(sub);
                if (color) break;
            }
        }
    }
    if (!color) {
        BOOL dark = tabs.traitCollection.userInterfaceStyle == UIUserInterfaceStyleDark;
        color = dark ? [UIColor colorWithWhite:0.08 alpha:1.0] : UIColor.whiteColor;
    }
    return color;
}
static void HGUpdateMineBottomExtension(UIScrollView *scroll, UIView *root, UIView *tabs, UIView *leaf, BOOL eligible) {
    UIView *ext = objc_getAssociatedObject(scroll, &HGMineBottomExtensionKey);
    if (!eligible || !root || !tabs || ![tabs isDescendantOfView:scroll]) {
        if (ext) {
            [ext removeFromSuperview];
            objc_setAssociatedObject(scroll, &HGMineBottomExtensionKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        return;
    }
    CGRect tabsInRoot = [tabs convertRect:tabs.bounds toView:root];
    CGFloat rootMaxY = CGRectGetMaxY(root.bounds);
    CGFloat rootW = CGRectGetWidth(root.bounds);
    if (CGRectGetMinY(tabsInRoot) >= rootMaxY - 2.0 || rootW < 100.0) {
        if (ext) ext.hidden = YES;
        return;
    }
    // Paint a non-interactive surface extension on root right below scroll
    // (above the host's 766pt dark backdrop and white root) so empty tabs,
    // short lists and horizontal tab swipes never reveal a 6pt dark stripe or
    // 54pt white bar behind the floating Dock, while overflowing cards still
    // render above this extension.
    CGFloat extTop = MAX(CGRectGetMinY(tabsInRoot),
        MIN(CGRectGetMaxY(tabsInRoot), CGRectGetMaxY(scroll.frame)) - 2.0);
    CGFloat extH = rootMaxY - extTop;
    if (extH <= 1.0) {
        if (ext) ext.hidden = YES;
        return;
    }
    if (!ext) {
        ext = [UIView new];
        ext.accessibilityIdentifier = @"honggo.mine.bottomExtension";
        ext.userInteractionEnabled = NO;
        ext.accessibilityElementsHidden = YES;
        objc_setAssociatedObject(scroll, &HGMineBottomExtensionKey, ext, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    ext.hidden = NO;
    CGRect frame = CGRectMake(0, extTop, rootW, extH);
    if (!CGRectEqualToRect(ext.frame, frame)) ext.frame = frame;
    UIColor *surfaceColor = HGMineTabSurfaceColor(tabs, leaf);
    if (![ext.backgroundColor isEqual:surfaceColor]) ext.backgroundColor = surfaceColor;
    if (ext.superview != root) [root insertSubview:ext belowSubview:scroll];
}
static BOOL HGMineMovingViewport(UIView *view) {
    if (![view isKindOfClass:UIScrollView.class]) return NO;
    UIScrollView *scroll = (UIScrollView *)view;
    // pagingEnabled also covers lazy/empty pagers before contentSize is known.
    // Keep a known vertical pager's top crop; only its horizontal counterpart
    // has the stale bounds.x problem. Non-paging section scrollers qualify too.
    BOOL horizontal = scroll.contentSize.width > scroll.bounds.size.width + 2;
    BOOL vertical = scroll.contentSize.height > scroll.bounds.size.height + 2;
    return horizontal || (scroll.pagingEnabled && !vertical);
}
static void HGMineCollectHorizontalChildren(UIView *root, NSMutableArray<UIView *> *path,
                                            NSHashTable<UIView *> *seen, NSHashTable<UIView *> *inHorizontal,
                                            BOOL underHorizontal, NSUInteger depth) {
    if (!root || depth > 7 || path.count >= 96) return;
    for (UIView *child in root.subviews) {
        if (!child || child.hidden) continue;
        if ([child isKindOfClass:UICollectionViewCell.class] || [child isKindOfClass:UITableViewCell.class]) continue;
        NSString *clsName = NSStringFromClass(child.class);
        if ([clsName hasPrefix:@"_UIScrollViewScrollIndicator"]) continue;
        BOOL moving = HGMineMovingViewport(child);
        BOOL isScroll = [child isKindOfClass:UIScrollView.class];
        BOOL childHorizontal = underHorizontal || moving;
        if (![seen containsObject:child]) {
            [seen addObject:child];
            [path addObject:child];
        }
        if (underHorizontal) [inHorizontal addObject:child];
        // Stop descending once we hit a vertical content list (never scan cells).
        if (isScroll && !moving) continue;
        HGMineCollectHorizontalChildren(child, path, seen, inHorizontal, childHorizontal, depth + 1);
    }
}
static UIScrollView *HGMineOuterScrollForView(UIView *view) {
    Class outerCls = objc_lookUpClass("SSMyUser637NestedContainerScrollView");
    if (!outerCls) return nil;
    for (UIView *node = view.superview; node; node = node.superview) {
        if ([node isKindOfClass:outerCls]) return (UIScrollView *)node;
    }
    return nil;
}
static void HGApplyMineClip(UIScrollView *scroll) {
    if (!scroll) return;
    NSMapTable<UIView *, HGMineClipRecord *> *records = objc_getAssociatedObject(scroll, &HGMineClipKey);
    UIView *root = scroll.superview;
    Class rootClass = objc_lookUpClass("SSMine737KMPRootView");
    BOOL eligible = (HGTabBarGlassActive() || HGAppearanceDockEnabled()) &&
        scroll.window && rootClass && [root isKindOfClass:rootClass] &&
        CGAffineTransformIsIdentity(scroll.transform) && HGNear(scroll.frame.origin.x, 0) &&
        HGNear(scroll.frame.origin.y, 0) && HGNear(scroll.bounds.size.width, root.bounds.size.width) &&
        root.bounds.size.height >= scroll.bounds.size.height &&
        root.bounds.size.height - scroll.bounds.size.height <= 160;
    NSMutableArray<UIView *> *path = [NSMutableArray array];
    NSHashTable<UIView *> *seen = [NSHashTable weakObjectsHashTable];
    NSHashTable<UIView *> *inHorizontal = [NSHashTable weakObjectsHashTable];
    UIViewController *mineOwner = nil;
    UIView *mineTabs = nil, *mineLeaf = nil;
    if (eligible) {
        [path addObject:scroll];
        [seen addObject:scroll];
        UIResponder *owner = root.nextResponder;
        while (owner && ![owner isKindOfClass:UIViewController.class]) owner = owner.nextResponder;
        mineOwner = (UIViewController *)owner;
        UIView *tabs = HGView(owner, "bottomView");
        UIView *leaf = HGView(tabs, "currentVCScrollView");
        mineTabs = tabs;
        mineLeaf = leaf;
        if (leaf && [leaf isDescendantOfView:scroll]) {
            UIView *topPager = nil;
            for (UIView *v = leaf; v && v != scroll && path.count < 24; v = v.superview) {
                if (![seen containsObject:v]) {
                    [seen addObject:v];
                    [path addObject:v];
                }
                if (HGMineMovingViewport(v)) topPager = v;
            }
            // Also include mounted sibling tab pages and nested sub-pagers/lists
            // under the horizontal pager so swiping horizontally between Mine tabs
            // never exposes an unextended clipsToBounds bottom strip behind the Dock.
            if (topPager) {
                HGMineCollectHorizontalChildren(topPager, path, seen, inHorizontal, YES, 0);
            }
        }
    }
    if (!records && path.count) {
        records = [NSMapTable weakToStrongObjectsMapTable];
        objc_setAssociatedObject(scroll, &HGMineClipKey, records, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    CGFloat rootMaxY = CGRectGetMaxY(root.bounds);
    CGFloat outerDeficit = MAX(0.0, rootMaxY - CGRectGetMaxY(scroll.frame));
    CGFloat pinnedDeficit = outerDeficit;
    if (eligible && mineOwner && mineTabs) {
        id handle = HGObject(mineOwner, "minePageKMPHandle");
        UIView *titleBar = HGView(handle, "titleBarView");
        CGFloat titleBarH = titleBar ? CGRectGetHeight(titleBar.bounds) : 0;
        CGFloat tabsH = CGRectGetHeight(mineTabs.bounds);
        if (tabsH > 200.0 && titleBarH >= 40.0 && titleBarH <= 120.0) {
            pinnedDeficit = MAX(outerDeficit, MAX(0.0, rootMaxY - (titleBarH + tabsH)));
        }
    }
    [CATransaction begin]; [CATransaction setDisableActions:YES];
    NSHashTable *active = [NSHashTable weakObjectsHashTable];
    for (UIView *view in path) {
        HGMineClipRecord *record = [records objectForKey:view];
        BOOL moving = (view != scroll && HGMineMovingViewport(view));
        BOOL horizontalFlow = [view isKindOfClass:UICollectionView.class] &&
            [((UICollectionView *)view).collectionViewLayout isKindOfClass:UICollectionViewFlowLayout.class] &&
            ((UICollectionViewFlowLayout *)((UICollectionView *)view).collectionViewLayout).scrollDirection ==
                UICollectionViewScrollDirectionHorizontal;
        BOOL isRecycledLeaf = !moving && !horizontalFlow &&
            ([view isKindOfClass:UICollectionView.class] || [view isKindOfClass:UITableView.class]);
        CGRect rect = [view convertRect:view.bounds toView:root];
        CGFloat height = rootMaxY - CGRectGetMinY(rect);
        BOOL siblingInHorizontal = [inHorizontal containsObject:view];
        if (!CGAffineTransformIsIdentity(view.transform) ||
            (view.layer.mask && view.layer.mask != record.mask) ||
            height < 20 || (!isRecycledLeaf && height > view.bounds.size.height + 160) ||
            CGRectGetWidth(rect) < CGRectGetWidth(root.bounds) * 0.8 ||
            (!siblingInHorizontal &&
             (CGRectGetMinX(rect) < -2 || CGRectGetMaxX(rect) > CGRectGetMaxX(root.bounds) + 2))) continue;
        if (isRecycledLeaf) {
            CGFloat baseH = (record && record.resizedLeaf && HGNear(view.frame.size.height, record.appliedFrame.size.height)) ?
                record.originalFrame.size.height : view.bounds.size.height;
            CGRect baseBounds = view.bounds;
            baseBounds.size.height = baseH;
            CGRect baseInRoot = [view convertRect:baseBounds toView:root];
            CGFloat curDeficit = MAX(0.0, rootMaxY - CGRectGetMaxY(baseInRoot));
            CGFloat extra = MIN(160.0, MAX(pinnedDeficit, curDeficit));
            if (extra > 1.0 && baseH >= 120.0) {
                if (!record) {
                    record = [HGMineClipRecord new]; [records setObject:record forKey:view];
                }
                [active addObject:view];
                [record applyLeafViewport:(UIScrollView *)view extra:extra];
                continue;
            }
        }
        if (!record) {
            // A non-clipping wrapper needs no material or geometry mutation.
            if (!view.clipsToBounds) continue;
            record = [HGMineClipRecord new]; [records setObject:record forKey:view];
        }
        [active addObject:view];
        [record apply:view height:height movingViewport:moving];
    }
    for (UIView *view in records.keyEnumerator.allObjects) {
        if (![active containsObject:view]) { [[records objectForKey:view] restore:view]; [records removeObjectForKey:view]; }
    }
    HGUpdateMineBottomExtension(scroll, root, mineTabs, mineLeaf, eligible);
    if (mineOwner) {
        UIView *bar = HGView(HGContainingTabController(mineOwner), "customTabBar");
        if ([bar isKindOfClass:HGTabBarClass] && bar.window && !bar.hidden && (bar.layer.mask || bar.clipsToBounds))
            HGRefreshBar(bar);
    }
    [CATransaction commit];
}
static void HGInstallMineClip(void) {
    Class cls = objc_lookUpClass("SSMyUser637NestedContainerScrollView");
    for (NSString *name in @[@"layoutSubviews", @"didMoveToWindow"]) {
        SEL sel = NSSelectorFromString(name); Method m = class_getInstanceMethod(cls, sel);
        if (!m || strcmp(method_getTypeEncoding(m), "v16@0:8")) continue;
        void (*original)(id, SEL) = (void *)method_getImplementation(m);
        HGReplaceMethod(cls, sel, "v16@0:8", imp_implementationWithBlock(^(UIScrollView *scroll) {
            original(scroll, sel); HGApplyMineClip(scroll);
        }));
    }
    // Host coordination moves the pinned header and inner list bounds on each
    // scroll frame without always laying out the outer container. Update masks
    // synchronously inside the same transaction so pull-down never lags a frame
    // or leaves a host mask on SSTabBar.
    Class mine = objc_lookUpClass("SSMine737KMPViewController");
    SEL sel = sel_registerName("scrollViewDidScroll:");
    Method m = class_getInstanceMethod(mine, sel);
    if (m && !strcmp(method_getTypeEncoding(m), "v24@0:8@16")) {
        void (*original)(id, SEL, id) = (void *)method_getImplementation(m);
        HGReplaceMethod(mine, sel, "v24@0:8@16", imp_implementationWithBlock(^(UIViewController *page, id sender) {
            original(page, sel, sender);
            HGApplyMineClip((UIScrollView *)HGView(page, "scrollView"));
        }));
    }
    // Re-sync Mine horizontal pager & newly initialized tab pages as the user
    // swipes horizontally or taps tab headers, without affecting non-Mine pagers.
    Class tabsCls = objc_lookUpClass("SSMyUser637TabsView");
    if (tabsCls) {
        SEL layoutSel = @selector(layoutSubviews);
        Method lm = class_getInstanceMethod(tabsCls, layoutSel);
        if (lm && !strcmp(method_getTypeEncoding(lm), "v16@0:8")) {
            void (*origLayout)(id, SEL) = (void *)method_getImplementation(lm);
            HGReplaceMethod(tabsCls, layoutSel, "v16@0:8", imp_implementationWithBlock(^(UIView *tabsView) {
                origLayout(tabsView, layoutSel);
                UIScrollView *outer = HGMineOuterScrollForView(tabsView);
                if (outer) HGApplyMineClip(outer);
            }));
        }
        SEL setTabSel = sel_registerName("setCurrentTabVC:");
        Method tm = class_getInstanceMethod(tabsCls, setTabSel);
        if (tm && !strcmp(method_getTypeEncoding(tm), "v24@0:8@16")) {
            void (*origSetTab)(id, SEL, id) = (void *)method_getImplementation(tm);
            HGReplaceMethod(tabsCls, setTabSel, "v24@0:8@16", imp_implementationWithBlock(^(UIView *tabsView, id vc) {
                origSetTab(tabsView, setTabSel, vc);
                UIScrollView *outer = HGMineOuterScrollForView(tabsView);
                if (outer) HGApplyMineClip(outer);
            }));
        }
    }
    Class listContainerCls = objc_lookUpClass("FQRJXCategoryListContainerView");
    if (listContainerCls) {
        SEL layoutSel = @selector(layoutSubviews);
        Method lm = class_getInstanceMethod(listContainerCls, layoutSel);
        if (lm && !strcmp(method_getTypeEncoding(lm), "v16@0:8")) {
            void (*origLayout)(id, SEL) = (void *)method_getImplementation(lm);
            HGReplaceMethod(listContainerCls, layoutSel, "v16@0:8", imp_implementationWithBlock(^(UIView *container) {
                origLayout(container, layoutSel);
                UIScrollView *outer = HGMineOuterScrollForView(container);
                if (outer) HGApplyMineClip(outer);
            }));
        }
        SEL scrollSel = @selector(scrollViewDidScroll:);
        Method sm = class_getInstanceMethod(listContainerCls, scrollSel);
        if (sm && !strcmp(method_getTypeEncoding(sm), "v24@0:8@16")) {
            void (*origScroll)(id, SEL, id) = (void *)method_getImplementation(sm);
            HGReplaceMethod(listContainerCls, scrollSel, "v24@0:8@16", imp_implementationWithBlock(^(UIView *container, id sender) {
                origScroll(container, scrollSel, sender);
                UIScrollView *outer = HGMineOuterScrollForView(container);
                if (outer) HGApplyMineClip(outer);
            }));
        }
        for (NSString *indexSelName in @[@"didClickSelectedItemAtIndex:", @"initListIfNeededAtIndex:"]) {
            SEL indexSel = NSSelectorFromString(indexSelName);
            Method im = class_getInstanceMethod(listContainerCls, indexSel);
            if (im && !strcmp(method_getTypeEncoding(im), "v24@0:8q16")) {
                void (*origIdx)(id, SEL, NSInteger) = (void *)method_getImplementation(im);
                HGReplaceMethod(listContainerCls, indexSel, "v24@0:8q16", imp_implementationWithBlock(^(UIView *container, NSInteger index) {
                    origIdx(container, indexSel, index);
                    UIScrollView *outer = HGMineOuterScrollForView(container);
                    if (outer) HGApplyMineClip(outer);
                }));
            }
        }
    }
    for (NSString *subVCName in @[@"SSMyUser637VideoSubViewController", @"SSVideoSeries649RecentViewController",
                                   @"SSMyUserSubscribeSubViewController", @"SSMyUserFollowUpdateTabViewController"]) {
        Class subCls = objc_lookUpClass(subVCName.UTF8String);
        if (![subCls isSubclassOfClass:UIViewController.class]) continue;
        SEL layoutSel = @selector(viewDidLayoutSubviews);
        Method lm = class_getInstanceMethod(subCls, layoutSel);
        if (lm && !strcmp(method_getTypeEncoding(lm), "v16@0:8")) {
            void (*origLayout)(id, SEL) = (void *)method_getImplementation(lm);
            HGReplaceMethod(subCls, layoutSel, "v16@0:8", imp_implementationWithBlock(^(UIViewController *vc) {
                origLayout(vc, layoutSel);
                UIScrollView *outer = HGMineOuterScrollForView(vc.viewIfLoaded);
                if (outer) HGApplyMineClip(outer);
            }));
        }
    }
}
