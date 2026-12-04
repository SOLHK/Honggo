#pragma once
#import <UIKit/UIKit.h>
#import <dispatch/dispatch.h>

@interface HGSettingsNavigationController : UINavigationController
@end

static inline void HGConfigureResponsiveTable(UITableView *tableView) {
    if (!tableView) return;
    tableView.delaysContentTouches = NO;
    for (UIView *subview in tableView.subviews) {
        if ([subview isKindOfClass:UIScrollView.class])
            ((UIScrollView *)subview).delaysContentTouches = NO;
    }
}

static inline void HGPresentModalWhenReady(UIViewController *host, UIViewController *modal, NSUInteger retries) {
    if (!host || !modal) return;
    UINavigationController *nav = host.navigationController;
    if (host.isBeingDismissed || nav.isBeingDismissed) return;
    if (nav && nav.topViewController != host && !nav.transitionCoordinator.isAnimated) return;
    BOOL busy = !host.viewIfLoaded.window || host.isBeingPresented ||
        host.transitionCoordinator.isAnimated || nav.transitionCoordinator.isAnimated ||
        host.presentedViewController != nil;
    if (!busy) {
        [host presentViewController:modal animated:YES completion:nil];
        return;
    }
    if (retries == 0) return;
    __weak UIViewController *weakHost = host;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 35 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        HGPresentModalWhenReady(weakHost, modal, retries - 1);
    });
}

static inline void HGPerformWhenModalClear(UIViewController *host, dispatch_block_t action, NSUInteger retries) {
    if (!host || !action) return;
    UINavigationController *nav = host.navigationController;
    if (host.isBeingDismissed || nav.isBeingDismissed) return;
    if (nav && nav.topViewController != host && !nav.transitionCoordinator.isAnimated) return;
    BOOL hasModal = !host.viewIfLoaded.window || host.presentedViewController != nil;
    if (!hasModal) {
        action();
        return;
    }
    if (retries == 0) return;
    __weak UIViewController *weakHost = host;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 35 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        HGPerformWhenModalClear(weakHost, action, retries - 1);
    });
}

// Do not start a new presentation from inside UIKit's presentation callbacks.
// Use the public transition completion and a subsequent main-queue turn.
static inline void HGAfterViewTransition(UIViewController *controller, dispatch_block_t action) {
    if (!controller || !action) return;
    dispatch_async(dispatch_get_main_queue(), ^{
        __block BOOL scheduled = NO;
        dispatch_block_t enqueue = ^{
            if (scheduled) return;
            scheduled = YES;
            dispatch_async(dispatch_get_main_queue(), action);
        };
        id<UIViewControllerTransitionCoordinator> coordinator = controller.transitionCoordinator;
        BOOL accepted = coordinator && coordinator.isAnimated &&
            [coordinator animateAlongsideTransition:nil completion:^(id<UIViewControllerTransitionCoordinatorContext> context) {
                enqueue();
            }];
        if (!accepted) enqueue();
    });
}
