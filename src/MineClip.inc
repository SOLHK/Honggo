static char HGMineLeafVisibleExtraKey;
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
- (void)restore:(UIView *)view;
- (void)apply:(UIView *)view height:(CGFloat)height movingViewport:(BOOL)movingViewport;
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
- (void)refreshLazyEdges:(UIView *)view {
    if (!self.top || !self.bottom) {
        SEL isHiddenSel = sel_registerName("isHidden");
        if (!self.top) {
            id topEdge = HGObject(view, "topEdgeEffect");
            if ([topEdge respondsToSelector:@selector(setHidden:)] && [topEdge respondsToSelector:isHiddenSel]) {
                self.top = topEdge;
                self.topHidden = ((BOOL (*)(id, SEL))objc_msgSend)(topEdge, isHiddenSel);
            }
        }
        if (!self.bottom) {
            id botEdge = HGObject(view, "bottomEdgeEffect");
            if ([botEdge respondsToSelector:@selector(setHidden:)] && [botEdge respondsToSelector:isHiddenSel]) {
                self.bottom = botEdge;
                self.bottomHidden = ((BOOL (*)(id, SEL))objc_msgSend)(botEdge, isHiddenSel);
            }
        }
    }
}
- (void)restore:(UIView *)view {
    if (objc_getAssociatedObject(view, &HGMineLeafVisibleExtraKey)) {
        objc_setAssociatedObject(view, &HGMineLeafVisibleExtraKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        [view setNeedsLayout];
    }
    if (view.layer.mask == self.mask) view.layer.mask = nil;
    if (view.clipsToBounds != self.clips) view.clipsToBounds = self.clips;
    if (self.top) ((void (*)(id, SEL, BOOL))objc_msgSend)(self.top, @selector(setHidden:), self.topHidden);
    if (self.bottom) ((void (*)(id, SEL, BOOL))objc_msgSend)(self.bottom, @selector(setHidden:), self.bottomHidden);
}
- (void)apply:(UIView *)view height:(CGFloat)height movingViewport:(BOOL)movingViewport {
    [self captureIfNeeded:view];
    [self refreshLazyEdges:view];
    if (movingViewport) {
        // History/Collection taps animate a horizontal pager's bounds without
        // calling the outer Mine scroll delegate. A mask in those moving
        // coordinates stays on the old page and clips the incoming page to
        // nothing (or half its width). The window and stationary tabs wrapper
        // provide the screen boundary. Release the moving viewport's clipping;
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
static char HGMineBottomExtensionMaskKey;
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
        if (ext && !ext.hidden) ext.hidden = YES;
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
        if (ext && !ext.hidden) ext.hidden = YES;
        return;
    }
    if (!ext) {
        ext = [UIView new];
        ext.accessibilityIdentifier = @"honggo.mine.bottomExtension";
        ext.userInteractionEnabled = NO;
        ext.accessibilityElementsHidden = YES;
        objc_setAssociatedObject(scroll, &HGMineBottomExtensionKey, ext, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    CGRect frame = CGRectMake(0, 0, rootW, rootMaxY);
    if (!CGRectEqualToRect(ext.frame, frame)) ext.frame = frame;
    CAShapeLayer *extMask = objc_getAssociatedObject(ext, &HGMineBottomExtensionMaskKey);
    if (!extMask) {
        extMask = [CAShapeLayer layer];
        extMask.fillColor = UIColor.blackColor.CGColor;
        objc_setAssociatedObject(ext, &HGMineBottomExtensionMaskKey, extMask, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    CGRect maskRect = CGRectMake(0, extTop, rootW, extH);
    if (!CGRectEqualToRect(extMask.frame, maskRect)) {
        BOOL resize = !CGSizeEqualToSize(extMask.bounds.size, maskRect.size) || !extMask.path;
        extMask.frame = maskRect;
        if (resize) {
            CGPathRef path = CGPathCreateWithRect((CGRect){CGPointZero, maskRect.size}, NULL);
            extMask.path = path; CGPathRelease(path);
        }
    }
    if (ext.layer.mask != extMask) ext.layer.mask = extMask;
    if (ext.hidden) ext.hidden = NO;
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
    static Class outerCls;
    if (!outerCls) outerCls = objc_lookUpClass("SSMyUser637NestedContainerScrollView");
    if (!outerCls) return nil;
    for (UIView *node = view.superview; node; node = node.superview) {
        if ([node isKindOfClass:outerCls]) return (UIScrollView *)node;
    }
    return nil;
}
static void HGApplyMineClip(UIScrollView *scroll) {
    if (!scroll) return;
    static _Thread_local const void *activeScroll;
    const void *scrollPtr = (__bridge const void *)scroll;
    if (activeScroll == scrollPtr) return;
    activeScroll = scrollPtr;
    @try {
    NSMapTable<UIView *, HGMineClipRecord *> *records = objc_getAssociatedObject(scroll, &HGMineClipKey);
    UIView *root = scroll.superview;
    static Class rootClass;
    if (!rootClass) rootClass = objc_lookUpClass("SSMine737KMPRootView");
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
        // updateBottomView forces a nested layout while the list is changing.
        // Keep the last masks until HGMineLayout's existing deferred refresh.
        if (UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPhone &&
            HGTabBarBoolGetter(mineOwner, "updatingMinePageKMPLayout")) return;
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
    [CATransaction begin]; [CATransaction setDisableActions:YES];
    NSHashTable *active = [NSHashTable weakObjectsHashTable];
    for (UIView *view in path) {
        HGMineClipRecord *record = [records objectForKey:view];
        // On iPhone the outer scroll also changes bounds.y when switching
        // from a deep History list to an empty/short tab. Its old content-
        // space mask can otherwise hide the incoming page until the next drag.
        BOOL moving = view == scroll ? UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPhone :
            HGMineMovingViewport(view);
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
            height < 20 || height > view.bounds.size.height + 160 ||
            CGRectGetWidth(rect) < CGRectGetWidth(root.bounds) * 0.8 ||
            (!siblingInHorizontal &&
             (CGRectGetMinX(rect) < -2 || CGRectGetMaxX(rect) > CGRectGetMaxX(root.bounds) + 2))) continue;
        if (isRecycledLeaf) {
            // Never mutate UICollectionView/UITableView frame or contentInset:
            // resizing the inner list triggers nested scroll/KVO feedback in
            // SSMine737KMPViewController and locks/oscillates header pull-down.
            // Instead, place the stationary screen-bottom mask on its non-scroll
            // subVC.view wrapper (bounds.origin = {0,0}), unclip the list, and
            // extend -[UICollectionView _visibleBounds] so UIKit mounts and keeps
            // cells visible across the 69-84pt bottom Dock region during up/down
            // scrolling without exposing a white cutoff band.
            UIView *wrapper = view.superview;
            if (wrapper && wrapper != scroll && [seen containsObject:wrapper] &&
                ![wrapper isKindOfClass:UIScrollView.class] &&
                CGAffineTransformIsIdentity(wrapper.transform)) {
                HGMineClipRecord *wrapperRecord = [records objectForKey:wrapper];
                CGRect wrapperRect = [wrapper convertRect:wrapper.bounds toView:root];
                CGFloat wrapperHeight = rootMaxY - CGRectGetMinY(wrapperRect);
                BOOL wrapperAligned = fabs(CGRectGetMinY(wrapperRect) - CGRectGetMinY(rect)) <= 1.5 &&
                    wrapperHeight >= 20 && wrapperHeight <= wrapper.bounds.size.height + 160 &&
                    CGRectGetWidth(wrapperRect) >= CGRectGetWidth(root.bounds) * 0.8 &&
                    (!wrapper.layer.mask || wrapper.layer.mask == wrapperRecord.mask);
                if (wrapperAligned) {
                    if (!wrapperRecord) {
                        wrapperRecord = [HGMineClipRecord new];
                        [records setObject:wrapperRecord forKey:wrapper];
                    }
                    [active addObject:wrapper];
                    [wrapperRecord apply:wrapper height:wrapperHeight movingViewport:NO];
                    moving = YES;
                }
            }
            CGFloat outerBottomDeficit = MAX(0.0, rootMaxY - CGRectGetMaxY(scroll.frame));
            CGFloat liveBottomDeficit = MAX(0.0, height - CGRectGetHeight(view.bounds));
            CGFloat wantedExtra = MIN(160.0, MAX(outerBottomDeficit + 16.0, liveBottomDeficit));
            NSNumber *prevExtra = objc_getAssociatedObject(view, &HGMineLeafVisibleExtraKey);
            BOOL needsInitialVisibilityPass = NO;
            if (wantedExtra > 0.5) {
                if (!prevExtra || fabs(prevExtra.doubleValue - wantedExtra) > 2.0) {
                    needsInitialVisibilityPass = (prevExtra == nil);
                    objc_setAssociatedObject(view, &HGMineLeafVisibleExtraKey, @(wantedExtra),
                        OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                    [view setNeedsLayout];
                }
            } else if (prevExtra) {
                objc_setAssociatedObject(view, &HGMineLeafVisibleExtraKey, nil,
                    OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                [view setNeedsLayout];
            }
            if (!record) {
                record = [HGMineClipRecord new];
                [records setObject:record forKey:view];
            }
            [active addObject:view];
            [record apply:view height:height movingViewport:moving];
            if (needsInitialVisibilityPass && !scroll.dragging && !scroll.decelerating) {
                [view layoutIfNeeded];
            }
            continue;
        }
        if (!record) {
            // Non-clipping plain wrappers need no mutation, whereas every UIScrollView
            // must still be tracked to suppress bottomEdgeEffect.
            if (!view.clipsToBounds && ![view isKindOfClass:UIScrollView.class]) continue;
            record = [HGMineClipRecord new]; [records setObject:record forKey:view];
        }
        [active addObject:view];
        [record apply:view height:height movingViewport:moving];
    }
    for (UIView *view in records.keyEnumerator.allObjects) {
        if (![active containsObject:view]) { [[records objectForKey:view] restore:view]; [records removeObjectForKey:view]; }
    }
    HGUpdateMineBottomExtension(scroll, root, mineTabs, mineLeaf, eligible);
    if (mineOwner && !scroll.dragging && !scroll.decelerating) {
        UIView *bar = HGView(HGContainingTabController(mineOwner), "customTabBar");
        if ([bar isKindOfClass:HGTabBarClass] && bar.window && !bar.hidden && (bar.layer.mask || bar.clipsToBounds))
            HGRefreshBar(bar);
    }
    [CATransaction commit];
    } @finally {
        activeScroll = nil;
    }
}
static void HGInstallMineLeafVisibleBoundsHook(void) {
    SEL vbSel = sel_registerName("_visibleBounds");
    NSMutableSet<Class> *hookedOwners = [NSMutableSet set];
    for (Class listCls in @[UICollectionView.class, UITableView.class]) {
        Method m = class_getInstanceMethod(listCls, vbSel);
        if (!m) continue;
        const char *enc = method_getTypeEncoding(m);
        if (!enc || strncmp(enc, "{CGRect=", 8) != 0) continue;
        Class definingCls = listCls;
        Class sup = class_getSuperclass(listCls);
        while (sup && class_getInstanceMethod(sup, vbSel) == m) {
            definingCls = sup;
            sup = class_getSuperclass(sup);
        }
        if ([hookedOwners containsObject:definingCls]) continue;
        [hookedOwners addObject:definingCls];
        CGRect (*origVisibleBounds)(id, SEL) = (CGRect (*)(id, SEL))method_getImplementation(m);
        HGReplaceMethod(definingCls, vbSel, enc, imp_implementationWithBlock(^CGRect(UIScrollView *list) {
            CGRect r = origVisibleBounds(list, vbSel);
            NSNumber *extraObj = objc_getAssociatedObject(list, &HGMineLeafVisibleExtraKey);
            if (extraObj && !list.clipsToBounds && list.window) {
                CGFloat extra = extraObj.doubleValue;
                if (extra > 0.5 && isfinite(extra)) r.size.height += extra;
            }
            return r;
        }));
    }
}
static void HGInstallMineClip(void) {
    HGInstallMineLeafVisibleBoundsHook();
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
        SEL subScrollSel = @selector(scrollViewDidScroll:);
        Method sm = class_getInstanceMethod(subCls, subScrollSel);
        if (sm && !strcmp(method_getTypeEncoding(sm), "v24@0:8@16")) {
            void (*origSubScroll)(id, SEL, id) = (void *)method_getImplementation(sm);
            HGReplaceMethod(subCls, subScrollSel, "v24@0:8@16", imp_implementationWithBlock(^(UIViewController *vc, id sender) {
                origSubScroll(vc, subScrollSel, sender);
                UIScrollView *outer = HGMineOuterScrollForView(vc.viewIfLoaded);
                if (outer) HGApplyMineClip(outer);
            }));
        }
    }
}
