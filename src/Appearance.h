#pragma once
#import "AppearancePreferences.h"
#import "RuntimeSupport.h"
#import <UIKit/UIKit.h>
void HGInstallAppearance(void);
void HGAppearanceRefresh(void);
BOOL HGStatusBarHiddenForController(UIViewController *owner);
void HGAppearanceProcessView(UIView *view);
void HGAppearanceProcessController(UIViewController *controller);
BOOL HGAppearanceDockEnabled(void);
void HGAppearanceLayoutDock(UIView *bar, UIViewController *controller);
void HGAppearanceRestoreDock(UIView *bar);
BOOL HGAppearanceSuspendDockForSidebar(UIView *bar);
void HGAppearanceUpdateSidebarLayout(UIWindow *window, BOOL suspended);
static inline BOOL HGFeedScrollInMotion(UIScrollView *feed) {
    return feed.dragging || feed.decelerating;
}
void HGScheduleFeedLayoutRefresh(UIScrollView *feed);
BOOL HGMarkPendingFeedLayoutCovered(UIScrollView *feed);
void HGRefreshVideoBackdropForFeed(UIScrollView *feed);
void HGRefreshVideoBackdropForFeedLayout(UIScrollView *feed);
void HGRefreshVideoBackdropForCategoryPager(UIView *pager);
void HGRefreshVideoBackdropForPlayer(UIView *view);
void HGRefreshVideoBackdropForPlayerLayout(UIView *view);
static inline UIView *HGPlayerPlaceholderPage(UIView *media) {
    UIView *root=media.superview;
    UIResponder *owner=root.nextResponder;
    if (![owner isKindOfClass:NSClassFromString(@"FQVShortVideoPlayerPlaceholderViewController")] ||
        ![media isKindOfClass:NSClassFromString(@"FQVPlayer")] ||
        ((UIViewController *)owner).viewIfLoaded!=root || HGReadObjectGetter(owner,"playerView")!=media) return nil;
    return root;
}
static inline BOOL HGVideoBackdropIsNavigationTransition(id<UIViewControllerTransitionCoordinator> tc,
                                                         UIViewController *owner) {
    UINavigationController *nav=owner.navigationController;
    if (!tc || !nav || nav.transitionCoordinator!=tc) return NO;
    for (UIViewController *node=owner; node; node=node.parentViewController) {
        if (node.isBeingPresented || node.isBeingDismissed) return NO;
        if (node==nav) break;
    }
    UIViewController *from=[tc viewControllerForKey:UITransitionContextFromViewControllerKey];
    UIViewController *to=[tc viewControllerForKey:UITransitionContextToViewControllerKey];
    for (UIViewController *node=owner; node; node=node.parentViewController)
        if (node==from || node==to) return YES;
    return !from && !to && tc.presentationStyle==UIModalPresentationNone;
}
static inline BOOL HGIsAlbumDetailControl(UIView *view) {
    // The multi-series base is also subclassed by the outer derivative feed
    // and profile controls; only the inner list and its album variant qualify.
    return [view isMemberOfClass:NSClassFromString(@"FQVShortVideoVPlayerMultiSeriesControlView")] ||
        [view isKindOfClass:NSClassFromString(@"FQVShortVideoVPlayerVideoListControlView")];
}
void HGVideoBackdropPrepareRendererTransfer(UIView *view);
void HGAppearanceReclaimDockChrome(UIView *bar);
void HGAppearanceNotifyTabBarGlassChanged(UIWindow *window);
NSDictionary *HGAppearanceDockDiagnosticState(UIWindow *window);
BOOL HGAppearancePlayerIsTransferring(UIView *view);
BOOL HGAppearancePlayerEnsureLandscapeFill(UIView *renderer);
void HGOpenAppearance(UIViewController *presenter, NSString *group);
UIVisualEffect *HGAppearanceMaterial(NSString *style);
