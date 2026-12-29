#import "Appearance.h"
#import "Honggo.h"
#import <CoreText/CoreText.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <QuartzCore/QuartzCore.h>
#import <CommonCrypto/CommonDigest.h>
#import <objc/message.h>
#import <dispatch/dispatch.h>
#include <mach-o/dyld.h>
#include <math.h>
#include <string.h>

#include "AppearanceFeedFrameDiagnostics.inc"

// Original Honggo implementation. Adapter names are interoperability facts;
// no reference-project implementation, graphics or fonts are incorporated.
static BOOL HGAApplying;
static BOOL HGAUsesPhoneLayout(UIView *view) {
    CGSize size=view.window.bounds.size;
    return UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPhone && MIN(size.width,size.height)<600;
}
static __unsafe_unretained UIView *HGALayoutReceiver;
static NSHashTable<UIView *> *HGAManaged;
static void HGAUpdateScopedStatusBar(UIWindow *window);
static NSHashTable<UIViewController *> *HGAControllers;
static NSHashTable<UIView *> *HGABars;
static void HGARefreshAssets(void);
static void HGAProcessView(UIView *view, BOOL fromLayout);
static void HGAApplyTypography(UIView *root);
static void HGAObserveFeed(UIScrollView *feed);
static void HGAEnsureFeedObserved(UIScrollView *feed, BOOL forwardActiveGesture);
static void HGAUpdateFeedProgressWidth(UIView *view);
static void HGARegisterCategoryFeed(UIScrollView *feed);
static void HGARefreshDock(UIView *bar);
static NSArray<NSString *> *HGABottomControlClasses(void);
static void HGAUpdateBottomLayoutForView(UIView *view);
static void HGARestoreBottomLayoutForView(UIView *view);
static void HGARelinquishBottomLayout(UIView *view);
static BOOL HGAIsBottomControl(UIView *view);

static void HGAResumeSettledHUDs(UIScrollView *feed);
static void HGAResumeEnteringHUDs(UIScrollView *feed);
static void HGAReconcileCategoryEpisodes(UIView *pager);
static void HGACategoryPagerDidScroll(UIView *pager, UIScrollView *scroll);
static void HGACapturePendingNavEpisodeTitle(UIView *sourceView, id model, id params);
static void HGACapturePendingNavEpisodeTitleFromContext(id context, id params);
static void HGAInstallNavEpisodePrimingHooks(void);
static BOOL HGAHasActivePlayerNavPrime(void);

// The native collection can be assembling cells or transferring a renderer
// inside these callbacks. Read its settled hierarchy once after they unwind.
static char HGAFeedLayoutRequestKey;
BOOL HGMarkPendingFeedLayoutCovered(UIScrollView *feed) {
    if(![objc_getAssociatedObject(feed,&HGAFeedLayoutRequestKey) boolValue] || !HGFeedScrollInMotion(feed))return NO;
    objc_setAssociatedObject(feed,&HGAFeedLayoutRequestKey,@NO,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    return YES;
}

void HGScheduleFeedLayoutRefresh(UIScrollView *feed) {
    if (!NSThread.isMainThread || !feed.window || !HGAppearanceEnabled() || HGFeedSidebarOwnsLayout(feed.window)) return;
    NSNumber *pending=objc_getAssociatedObject(feed,&HGAFeedLayoutRequestKey);
    if(pending.boolValue)return;
    objc_setAssociatedObject(feed,&HGAFeedLayoutRequestKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if(pending)return; // A newer layout re-arms the already queued block.
    __weak UIScrollView *weakFeed = feed;
    CFRunLoopPerformBlock(CFRunLoopGetMain(), kCFRunLoopCommonModes, ^{
        UIScrollView *current = weakFeed;
        if (!current) return;
        @try {
            if (!current.window || !HGAppearanceEnabled() || HGFeedSidebarOwnsLayout(current.window)) return;
            BOOL moving=HGFeedScrollInMotion(current);
            if(moving && ![objc_getAssociatedObject(current,&HGAFeedLayoutRequestKey) boolValue])return;
            CFTimeInterval began = HGAFeedFramesBeginWork(current);
            if (!moving) HGAResumeSettledHUDs(current);
            HGRefreshVideoBackdropForFeed(current);
            HGAFeedFramesEndWork(current, began);
        } @finally {
            objc_setAssociatedObject(current,&HGAFeedLayoutRequestKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
    });
    CFRunLoopWakeUp(CFRunLoopGetMain());
}

static BOOL HGAIsNativeVideoFeed(id scroll) {
    return [scroll isKindOfClass:objc_lookUpClass("FQVCollectionView")] &&
        [scroll isKindOfClass:UIScrollView.class];
}
static void HGARefreshBackdropAfterScroll(id scroll) {
    if (HGAIsNativeVideoFeed(scroll)) {
        HGRefreshVideoBackdropForFeed(scroll);
        HGScheduleFeedLayoutRefresh(scroll);
    }
}
static CGRect HGADockRectInView(UIView *coordinateView);
static CGRect HGAExpandedCapsuleInWindow(UIWindow *window);

UIVisualEffect *HGAppearanceMaterial(NSString *style) {
    if (UIAccessibilityIsReduceTransparencyEnabled() || [style isEqual:@"solid"]) return nil;
    // The blur option uses the traditional iOS 18-era Light/Dark blur pair.
    // It must not be upgraded to Liquid Glass or stack a second material.
    if([style isEqual:@"blur"])return [UIBlurEffect effectWithStyle:UIBlurEffectStyleRegular];
    if (@available(iOS 26.0, *)) {
        if (![style isEqual:@"blur"] && HGNativeGlassConfigured()) {
            UIGlassEffect *glass = [UIGlassEffect effectWithStyle:
                [style isEqual:@"clear"] ? UIGlassEffectStyleClear : UIGlassEffectStyleRegular];
            glass.interactive = NO;
            return glass;
        }
    }
    return [UIBlurEffect effectWithStyle:UIBlurEffectStyleSystemMaterial];
}
static BOOL HGAOwnView(UIView *view) {
    return [view.accessibilityIdentifier hasPrefix:@"honggo.appearance."];
}
static NSArray<UIView *> *HGADescendants(UIView *root, NSUInteger budget) {
    if (!root || !budget) return @[];
    NSMutableArray *queue = [NSMutableArray arrayWithObject:root];
    for (NSUInteger i=0; i<queue.count && queue.count<budget; i++) {
        UIView *node = queue[i];
        if (HGAOwnView(node)) continue;
        for (UIView *child in node.subviews) {
            if (queue.count >= budget) break;
            if (!HGAOwnView(child)) [queue addObject:child];
        }
    }
    return queue;
}
// Skips hidden pooled UICollectionReusableView/UITableViewCell subtrees and prioritizes
// mounted visible cells so 10+ pooled off-screen cells never starve visible panel rows.
static NSArray<UIView *> *HGAPanelDescendants(UIView *root, NSUInteger budget) {
    if (!root || !budget) return @[];
    NSMutableArray *queue = [NSMutableArray arrayWithObject:root];
    for (NSUInteger i=0; i<queue.count && queue.count<budget; i++) {
        UIView *node = queue[i];
        if (HGAOwnView(node)) continue;
        if (node != root && node.hidden &&
            ([node isKindOfClass:UICollectionReusableView.class] || [node isKindOfClass:UITableViewCell.class]))
            continue;
        BOOL isList = [node isKindOfClass:UICollectionView.class] || [node isKindOfClass:UITableView.class];
        if (isList) {
            for (UIView *child in node.subviews) {
                if (queue.count >= budget) break;
                if (HGAOwnView(child) || child.hidden) continue;
                if ([child isKindOfClass:UICollectionReusableView.class] || [child isKindOfClass:UITableViewCell.class])
                    [queue addObject:child];
            }
            for (UIView *child in node.subviews) {
                if (queue.count >= budget) break;
                if (HGAOwnView(child) || child.hidden) continue;
                if (!([child isKindOfClass:UICollectionReusableView.class] || [child isKindOfClass:UITableViewCell.class]))
                    [queue addObject:child];
            }
        } else {
            for (UIView *child in node.subviews) {
                if (queue.count >= budget) break;
                if (HGAOwnView(child)) continue;
                if (child.hidden && ([child isKindOfClass:UICollectionReusableView.class] ||
                                     [child isKindOfClass:UITableViewCell.class]))
                    continue;
                [queue addObject:child];
            }
        }
    }
    return queue;
}
static BOOL HGAVisible(UIView *view) {
    if (!view.window || CGRectIsEmpty(view.bounds)) return NO;
    for (UIView *node=view; node; node=node.superview)
        if (node.hidden || node.alpha<0.01) return NO;
    return YES;
}
static BOOL HGABoolGetter(id object, NSString *name, BOOL *value) {
    if (!object) return NO;
    SEL selector=NSSelectorFromString(name);
    Method method=class_getInstanceMethod(object_getClass(object),selector);
    const char *encoding=method ? method_getTypeEncoding(method) : NULL;
    if (!encoding || (strcmp(encoding,"B16@0:8") && strcmp(encoding,"c16@0:8"))) return NO;
    *value=((BOOL (*)(id,SEL))objc_msgSend)(object,selector);
    return YES;
}
static UIView *HGAViewGetter(id object, const char *name, UIView *ancestor) {
    id value=HGReadObjectGetter(object,name);
    return [value isKindOfClass:UIView.class] && (value==ancestor || [value isDescendantOfView:ancestor]) ? value : nil;
}
static void HGARegisterView(UIView *view) {
    if (!HGAManaged) HGAManaged=[NSHashTable weakObjectsHashTable];
    [HGAManaged addObject:view];
}
static UIViewController *HGAOwner(UIView *view) {
    UIResponder *node=view;
    for (NSUInteger i=0; node && i<32; i++,node=node.nextResponder)
        if ([node isKindOfClass:UIViewController.class]) return (id)node;
    return nil;
}
static NSError *HGAAssetError(NSString *message) {
    return [NSError errorWithDomain:@"Honggo.AppearanceAssets" code:1
        userInfo:@{NSLocalizedDescriptionKey:message}];
}
#include "AppearanceAssets.inc"
#include "AppearanceSelectionPill.inc"
static char HGAPadNativeSettlementKey, HGAPadPreRotationWindowSizeKey;
static CGRect HGAPadEffectiveSceneBounds(UIWindow *window);
static BOOL HGAPadIsMainContentWindow(UIWindow *window);
static BOOL HGAPadWindowHasNativeRotation(UIWindow *window);
static BOOL HGAPadNativeListRotation(UIViewController *controller);
#include "AppearanceViews.inc"
#include "AppearanceBottomLayout.inc"
#include "AppearanceDockIcons.inc"
#include "AppearanceDock.inc"
#include "AppearanceSettings.inc"
#include "AppearanceCommentMovement.inc"
#include "AppearancePlaybackQuality.inc"
#include "AppearanceNowPlaying.inc"

// Exact adapters only. UIKit base classes and arbitrary third-party classes
// never receive a global appearance hook. Missing adapters remain untouched.
static NSMutableDictionary<NSString *,NSValue *> *HGAHooks;
static BOOL HGAInsideFeedShareTap;
static id HGAInitializingCommentRequest;
static NSUInteger HGAPlayerTransferInvocation;
static void HGATracePlayerTransfer(id object,SEL selector,id destination,NSUInteger invocation,NSString *phase) {
    if(!invocation)return;
    if(![phase isEqual:@"exception"] && (!HGAppearanceFlag(@"player.fullscreen") || invocation>12))return;
    HGLog(@"appearance.player-transfer",@{@"class":NSStringFromClass([object class]),
        @"method":NSStringFromSelector(selector),@"attached":@(destination!=nil),
        @"fullscreen":@(HGAppearanceFlag(@"player.fullscreen")),@"phase":phase,
        @"invocation":@(invocation),@"mode":@"render-sublayers"});
}
// Only native channel completion callbacks reach this trace; no per-frame
// scroll logging. Pair the markers to distinguish native and deferred work.
static void HGATraceCategoryCallback(SEL selector, NSString *phase) {
    if (HGEnhancedDiagnostics())
        HGLog(@"appearance.channel", @{@"selector": NSStringFromSelector(selector), @"phase": phase});
}
static BOOL HGAStatusBarCoversCenter(UIView *view,UIWindow *window) {
    if(view.window!=window || !HGAVisible(view))return NO;
    CGPoint center=CGPointMake(CGRectGetMidX(window.bounds),CGRectGetMidY(window.bounds));
    return CGRectContainsPoint([view convertRect:view.bounds toView:window],center);
}

static BOOL HGAStatusBarListClean(id context) {
    BOOL clean=NO;
    return HGABoolGetter(HGReadObjectGetter(context,"stateComponent"),@"isCleanMode",&clean) && clean;
}

// The host sets clean mode on the list before a replacement cell owns the HUD.
// During auto-advance even the centre cell can be absent for a layout pass.
static BOOL HGAStatusBarCleanListOnPage(UIViewController *page,UIWindow *window) {
    if([page isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")] &&
       HGAStatusBarListClean(HGReadObjectGetter(page,"listPlayer")))return YES;
    for(UIViewController *child in page.childViewControllers)
        if(HGAStatusBarCoversCenter(child.viewIfLoaded,window) && HGAStatusBarCleanListOnPage(child,window))return YES;
    return NO;
}

// The caller owns the system bar while the master switch is active.
BOOL HGStatusBarHiddenForController(UIViewController *owner) {
    BOOL cleanOnly=HGAppearanceFlag(@"chrome.statusBarCleanOnly");
    BOOL showPaused=HGAppearanceFlag(@"chrome.statusBarShowPaused");
    BOOL showElsewhere=HGAppearanceFlag(@"chrome.statusBarShowElsewhere");
    if(!cleanOnly && !showPaused && !showElsewhere)return YES;

    UIWindow *window=owner.viewIfLoaded.window;
    UIViewController *page=window.rootViewController;
    for(;;) {
        UIViewController *next=page.presentedViewController;
        if(!next && [page isKindOfClass:UITabBarController.class])next=((UITabBarController *)page).selectedViewController;
        if(!next && [page isKindOfClass:UINavigationController.class])next=((UINavigationController *)page).topViewController;
        if(!next)break;
        page=next;
    }
    if(window && !HGFeedSidebarOwnsLayout(window) && !HGAWindowHasActionSheet(window)) {
        UIView *cleanPage=cleanOnly ? [HGACleanPages objectForKey:window].page : nil;
        if(cleanPage && !showPaused && [cleanPage isDescendantOfView:page.viewIfLoaded] &&
           HGAStatusBarCoversCenter(cleanPage,window) && !HGAWindowHasModalTransitionOverlay(window,cleanPage))return YES;
        Class canvas=objc_lookUpClass("FQVShortVideoPlayerCellView");
        for(UIView *cell in HGAManaged) {
            if(![cell isKindOfClass:canvas] || !HGAStatusBarCoversCenter(cell,window) ||
               ![cell isDescendantOfView:page.viewIfLoaded])continue;
            id context=HGReadObjectGetter(cell,"listVCContext");
            BOOL listClean=cleanOnly && HGAStatusBarListClean(context);
            id current=HGReadObjectGetter(context,"currentModel");
            if(current && current!=HGReadObjectGetter(cell,"model") && !(listClean && !showPaused))continue;
            if(HGAWindowHasModalTransitionOverlay(window,cell))break;
            if(showPaused) {
                BOOL playing=NO;
                if([objc_getAssociatedObject(cell,&HGACellUserPausedKey) boolValue] ||
                   (!HGABoolGetter(cell,@"isPlaying",&playing) && !HGABoolGetter(cell,@"isUserPlaying",&playing)) || !playing)return NO;
            }
            if(!cleanOnly || listClean)return YES;
            BOOL nativeClean=NO;
            HGABoolGetter(HGAViewGetter(cell,"vPlayerControlView",cell),@"isCleanMode",&nativeClean);
            return nativeClean || (cleanPage && [cell isDescendantOfView:cleanPage]);
        }
        if(cleanOnly && !showPaused && HGAStatusBarCoversCenter(page.viewIfLoaded,window) &&
           !HGAWindowHasModalTransitionOverlay(window,page.viewIfLoaded))
            return HGAStatusBarCleanListOnPage(page,window);
    }
    return !cleanOnly && !showElsewhere;
}
static void HGAUpdateScopedStatusBar(UIWindow *window) {
    if(!window || !NSThread.isMainThread || !HGAppearanceFlag(@"chrome.hideStatusBar") ||
       !(HGAppearanceFlag(@"chrome.statusBarCleanOnly") || HGAppearanceFlag(@"chrome.statusBarShowPaused") ||
         HGAppearanceFlag(@"chrome.statusBarShowElsewhere")))return;
    for(UIViewController *vc=window.rootViewController;vc;vc=vc.presentedViewController)
        [vc setNeedsStatusBarAppearanceUpdate];
}

static void HGAHook(Class cls, SEL selector, const char *encoding, BOOL controller) {
    NSString *key=[NSString stringWithFormat:@"%@/%@",NSStringFromClass(cls),NSStringFromSelector(selector)];
    if (HGAHooks[key]) return;
    Method method=class_getInstanceMethod(cls,selector);
    const char *actual=method?method_getTypeEncoding(method):NULL;
    // Publish a checked original before installing the replacement; UIKit can
    // reach a lifecycle observer as soon as class_replaceMethod returns.
    __block IMP original=actual && !strcmp(actual,encoding)?method_getImplementation(method):NULL;
    NSString *className=NSStringFromClass(cls);
    BOOL playerCanvas=[className isEqual:@"FQVShortVideoPlayerCellView"];
    BOOL automaticCleanStart=playerCanvas && (selector==sel_registerName("playWithType:") ||
        selector==sel_registerName("resumeWithType:"));
    BOOL automaticCleanTap=[className isEqual:@"FQVShortVideoListVCControlViewComponent"] &&
        selector==sel_registerName("controlView:singleTapPlay:model:");
    BOOL playbackStateChanged=selector==sel_registerName("playerPlaybackStateDidChanged:");
    BOOL pauseNext=playerCanvas && selector==sel_registerName("pauseWhenPlayNext");
    BOOL backdropChange=playerCanvas && (selector==sel_registerName("refreshBgColor") ||
        selector==sel_registerName("refreshCoverImageView") ||
        selector==sel_registerName("handleSeriesCoverLoading") ||
        selector==sel_registerName("layoutVideoView") ||
        selector==sel_registerName("refreshCellViewLayoutForResizing") ||
        selector==sel_registerName("updatePlayerSuperViewLayout") ||
        selector==sel_registerName("resumeWhenViewWillAppear") ||
        selector==sel_registerName("modelWillDisplay") ||
        selector==sel_registerName("modelDidDisplay"));
    BOOL backdropPrefersPlayer=playerCanvas && (selector==sel_registerName("layoutVideoView") ||
        selector==sel_registerName("refreshCellViewLayoutForResizing") ||
        selector==sel_registerName("updatePlayerSuperViewLayout") ||
        selector==sel_registerName("resumeWhenViewWillAppear") ||
        selector==sel_registerName("modelDidDisplay"));
    BOOL playerBinding=playerCanvas && (selector==sel_registerName("bindPlayer:") ||
        selector==sel_registerName("unbindPlayer:"));
    BOOL firstPicture=playerCanvas && selector==sel_registerName("vPlayerReadyToDisPlay:");
    BOOL player=[className isEqual:@"TTPlayerView"] || [className isEqual:@"FQVShortVideoPlayerCellView"];
    BOOL mediaPlayer=[className isEqual:@"FQVPlayer"];
    BOOL metalLayout=([className isEqual:@"TTMetalView"] || [className isEqual:@"TTMetalViewNew"] ||
        [className isEqual:@"TTMetalViewVP"]) && selector==@selector(layoutSubviews);
    BOOL scrollComponent=[className isEqual:@"FQVShortVideoListVCScrollComponent"];
    BOOL categoryPager=[className isEqual:@"FQRJXCategoryListContainerView"];
    BOOL feedShareTap=[className isEqual:@"SSShortVideoRightInteractionShareViewManager"] &&
        selector==sel_registerName("shareViewDidClick:");
    BOOL sharePresentation=[className isEqual:@"SSShortVideoSharePanelPresenter"] &&
        selector==sel_registerName("presentationMode");
    BOOL playerNavigation=[className isEqual:@"FQVShortVideoListVCNavBarComponent"];
    BOOL playComponent=[className isEqual:@"FQVShortVideoListVCPlayComponent"];
    BOOL scrubClipping=[className isEqual:@"FQVShortVideoVPlayerControlView"] &&
        selector==sel_registerName("handleOutterFeedClipBounds:");
    BOOL resetBottomGradient=[className isEqual:@"FQVShortVideoVPlayerControlView"] &&
        selector==sel_registerName("resetBottomGradientViewHiddenStatus");
    BOOL gradientView=[className isEqual:@"FQVShortVideoGradientLayerView"];
    BOOL controlModelChange=[className isEqual:@"FQVShortVideoVPlayerOutterMultiSeriesControlView"] &&
        selector==sel_registerName("setVideoDataModel:");
    BOOL progressStyle=[className isEqual:@"FQVShortVideoProgressView"] &&
        selector==sel_registerName("updateProgressViewWithActivatedState:");
    BOOL episode=[HGAViewRoles()[className] isEqual:@"episodes"];
    BOOL episodeWrapper=[className isEqual:@"FQVShortVideoBaseInsertView"];
    BOOL bottomParticipant=episodeWrapper || [HGABottomControlClasses() containsObject:className] ||
        [className isEqual:@"FQVShortVideoProgressView"] ||
        [className isEqual:@"SSShortVideoDerivateInfoView"] || [className isEqual:@"SSShortVideoOutterSeriesInfoView"];
    IMP replacement=NULL;
    if ((([className isEqual:@"SSUGShareScreenshotProcessor"] && selector==sel_registerName("canShareWithGlobalState")) ||
         ([className isEqual:@"SSUGCleanScreenshotHelper"] && selector==sel_registerName("isCleanScreenshotShareEnabled")) ||
         ([className isEqual:@"SSBizVideoScanShoppingService"] && selector==sel_registerName("enableVideoScreenshotShare"))) &&
        !strcmp(encoding,"B16@0:8")) {
        // Cover the global Hybrid/native route, clean player capture and
        // its fallback share action. Keep image search and manual sharing.
        replacement=imp_implementationWithBlock(^BOOL(id processor) {
            if(HGAppearanceFlag(@"chrome.hideScreenshotShare"))return NO;
            return ((BOOL(*)(id,SEL))original)(processor,selector);
        });
    } else if ([className isEqual:@"FQCShortVideoCommentTopSectionPlugin"] && selector==sel_registerName("shouldShowRankActivity") && !strcmp(encoding,"B16@0:8")) {
        replacement=imp_implementationWithBlock(^BOOL(id plugin) {
            if(HGAppearanceEnabled() && HGAppearanceFlag(@"panels.commentHideActivity"))return NO;
            return ((BOOL(*)(id,SEL))original)(plugin,selector);
        });
    } else if ([className isEqual:@"FQCShortVideoCommentListViewModel"] &&
               selector==sel_registerName("titleModels") && !strcmp(encoding,"@16@0:8")) {
        // Both hideNoticeView and the rotating title read this list. Let the
        // host collapse its own 32pt inset when the last activity disappears.
        replacement=imp_implementationWithBlock(^id(id model) {
            NSArray *titles=((id(*)(id,SEL))original)(model,selector);
            if(!HGAppearanceEnabled() || !HGAppearanceFlag(@"panels.commentHideActivity") ||
               ![titles isKindOfClass:NSArray.class] || !titles.count)return titles;
            NSIndexSet *activities=[titles indexesOfObjectsPassingTest:^BOOL(id item,NSUInteger idx,BOOL *stop) {
                id header=HGReadObjectGetter(item,"header");
                if([header isKindOfClass:NSAttributedString.class])header=[header string];
                return [header isKindOfClass:NSString.class] &&
                    [[header stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet] isEqual:@"活动"];
            }];
            if(!activities.count)return titles;
            NSMutableArray *visible=[titles mutableCopy];
            [visible removeObjectsAtIndexes:activities];
            return visible;
        });
    } else if ([className isEqual:@"SSShortVideoBottomInsertView"] && selector==sel_registerName("bottomContainerViewWidth") &&
               !strcmp(encoding,"d16@0:8")) {
        replacement=imp_implementationWithBlock(^CGFloat(UIView *tray) {
            if(!HGAPadResizingForCommentsOrEpisodes(tray))return ((CGFloat(*)(id,SEL))original)(tray,selector);
            id previous=HGAPadEpisodeWidthUI;
            HGAPadEpisodeWidthUI=HGReadObjectGetter(HGReadObjectGetter(tray,"vcContext"),"uiContext");
            @try { return ((CGFloat(*)(id,SEL))original)(tray,selector); }
            @finally { HGAPadEpisodeWidthUI=previous; }
        });
    } else if ([className isEqual:@"SSShortVideoBaseLeftContainerView"] &&
               selector==sel_registerName("refreshLeftContainerViewLayoutForResizing") && !strcmp(encoding,"v16@0:8")) {
        replacement=imp_implementationWithBlock(^(UIView *left) {
            BOOL hot=NO,expanded=NO;
            if(!HGAPadResizingForCommentsOrEpisodes(left) || !HGABoolGetter(left,@"hasVisibleHotComment",&hot) || !hot ||
               !HGABoolGetter(left,@"titleHasExpanded",&expanded) || expanded) {
                ((void(*)(id,SEL))original)(left,selector);
                return;
            }
            // The title and the hot comment own separate expand labels. Commit
            // the native title refresh and its subsequent fade-out together.
            [UIView performWithoutAnimation:^{
                ((void(*)(id,SEL))original)(left,selector);
                UIView *label=HGALazyControlSubview(left,"_expandedLabel","expandedLabel");
                if(label.alpha==0)[label.layer removeAnimationForKey:@"opacity"];
            }];
        });
    } else if (controller && selector==@selector(prefersStatusBarHidden) && !strcmp(encoding,"B16@0:8")) {
        replacement=imp_implementationWithBlock(^BOOL(UIViewController *owner) {
            return HGAppearanceFlag(@"chrome.hideStatusBar") ? HGStatusBarHiddenForController(owner) : ((BOOL(*)(id,SEL))original)(owner,selector);
        });
    } else if (controller && selector==@selector(childViewControllerForStatusBarHidden) && !strcmp(encoding,"@16@0:8")) {
        replacement=imp_implementationWithBlock(^UIViewController *(UIViewController *owner) {
            return HGAppearanceFlag(@"chrome.hideStatusBar") ? nil : ((UIViewController *(*)(id,SEL))original)(owner,selector);
        });
    } else if (mediaPlayer && selector==@selector(willMoveToSuperview:) && !strcmp(encoding,"v24@0:8@16")) {
        replacement=imp_implementationWithBlock(^(UIView *media,UIView *destination) {
            if(NSThread.isMainThread && destination!=media.superview &&
               [media.superview.nextResponder isKindOfClass:objc_lookUpClass("FQVShortVideoPlayerPlaceholderViewController")]) {
                HGVideoBackdropPrepareRendererTransfer(media);
                for(UIView *child in media.subviews)
                    if([child isKindOfClass:objc_lookUpClass("TTPlayerView")])HGARestorePlayerFill(child);
            }
            ((void(*)(id,SEL,id))original)(media,selector,destination);
        });
    } else if (sharePresentation && !strcmp(encoding,"q16@0:8")) {
        replacement=imp_implementationWithBlock(^NSInteger(id presenter) {
            NSInteger mode=((NSInteger(*)(id,SEL))original)(presenter,selector);
            return mode==2 && NSThread.isMainThread && HGAInsideFeedShareTap ? 1 : mode;
        });
    } else if (selector==sel_registerName("resolutionItemWithModel:") && !strcmp(encoding,"@24@0:8@16")) {
        replacement=imp_implementationWithBlock(^id(id component,id model) {
            id item=((id(*)(id,SEL,id))original)(component,selector,model);
            HGATagFeedResolutionItem(item,component);
            return item;
        });
    } else if (selector==sel_registerName("finalResolutionTypeWithSupportResolutions:videoModel:") &&
               !strcmp(encoding,"Q32@0:8@16@24")) {
        replacement=imp_implementationWithBlock(^NSUInteger(id item,NSArray *supported,id model) {
            NSUInteger native=((NSUInteger(*)(id,SEL,id,id))original)(item,selector,supported,model);
            return HGAInitialFeedResolution(item,supported,model,native);
        });
    } else if([className isEqual:@"FQVShortVideoListVCPlayerComponent"] && selector==sel_registerName("videoPlayerViewFrameWithModel:") &&
              !strcmp(encoding,"{CGRect={CGPoint=dd}{CGSize=dd}}24@0:8@16")) {
        replacement=imp_implementationWithBlock(^CGRect(id component,id model) {
            CGRect native=((CGRect(*)(id,SEL,id))original)(component,selector,model);
            return HGAPadInitialVideoRect(component,model,native);
        });
    } else if([className isEqual:@"FQVShortVideoListVCPlayerComponent"] &&
              selector==sel_registerName("videoPlayerViewFrameWithModel:sourcePlayer:inheritedOriginY:") &&
              !strcmp(encoding,"{CGRect={CGPoint=dd}{CGSize=dd}}40@0:8@16@24@32")) {
        replacement=imp_implementationWithBlock(^CGRect(id component,id model,id sourcePlayer,id inheritedOriginY) {
            CGRect native=((CGRect(*)(id,SEL,id,id,id))original)(component,selector,model,sourcePlayer,inheritedOriginY);
            return HGAPadInitialVideoRect(component,model,native);
        });
    } else if([className isEqual:@"FQVShortVideoListVCPlayerComponent"] &&
              selector==sel_registerName("horizontalVideoAvoidanceFrameFromDefaultFrame:model:") &&
              !strcmp(encoding,"{CGRect={CGPoint=dd}{CGSize=dd}}56@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16@48")) {
        replacement=imp_implementationWithBlock(^CGRect(id component,CGRect defaultFrame,id model) {
            CGRect native=((CGRect(*)(id,SEL,CGRect,id))original)(component,selector,defaultFrame,model);
            return HGAPadAvoidanceFrame(component,model,defaultFrame,native);
        });
    } else if (((mediaPlayer && (selector==sel_registerName("playerViewFrame") || selector==sel_registerName("containerViewFrame"))) ||
                (playerCanvas && selector==sel_registerName("getPlayerViewFrame"))) &&
               !strcmp(encoding,"{CGRect={CGPoint=dd}{CGSize=dd}}16@0:8")) {
        replacement=imp_implementationWithBlock(^CGRect(UIView *view) {
            CGRect native=((CGRect(*)(id,SEL))original)(view,selector);
            return view.window ? HGAPadFeedPlayerRect(view,native) :
                (mediaPlayer ? HGAPadDetachedLandscapePlayerFrame(view,native) : native);
        });
    } else if (!strcmp(encoding,"{CGRect={CGPoint=dd}{CGSize=dd}}24@0:8@16") &&
               (selector==sel_registerName("convertSeriesNameFrameToView:") ||
                selector==sel_registerName("convertTitleClickableFrameToView:"))) {
        BOOL isSeriesName=selector==sel_registerName("convertSeriesNameFrameToView:");
        NSString *flag=isSeriesName ? @"player.hideFeedAuthor" : @"player.hideFeedDescription";
        replacement=imp_implementationWithBlock(^CGRect(UIView *owner,UIView *target) {
            // singleTapGesture: tests layout rectangles directly even when the
            // corresponding label is hidden. Never suppress visible text or the
            // single-series detail title (which is a drama title, not a feed author).
            if(owner.window && HGAppearanceEnabled() && HGAppearanceFlag(flag)) {
                if(isSeriesName) {
                    Class singleCls=objc_lookUpClass("SSShortVideoSingleSeriesInfoLeftContainerView");
                    if(singleCls && [owner isKindOfClass:singleCls])
                        return ((CGRect(*)(id,SEL,id))original)(owner,selector,target);
                    UIView *label=HGALazyControlSubview(owner,"_nameLabel","nameLabel");
                    if(!label || !HGAVisible(label))return CGRectZero;
                } else {
                    UIView *baseInfo=HGAViewGetter(owner,"baseInfoView",owner);
                    UIView *left=HGAViewGetter(baseInfo,"leftContainer",baseInfo);
                    UIView *label=HGALazyControlSubview(left ?: owner,"_titleLabel","titleLabel");
                    if(!label || !HGAVisible(label))return CGRectZero;
                }
            }
            return ((CGRect(*)(id,SEL,id))original)(owner,selector,target);
        });
    } else if (automaticCleanTap && !strcmp(encoding,"v36@0:8@16B24@28")) {
        replacement=imp_implementationWithBlock(^(id component,UIView *hud,BOOL play,id model) {
            HGARecordUserTapPlay(hud,play);
            ((void(*)(id,SEL,UIView *,BOOL,id))original)(component,selector,hud,play,model);
            HGAApplyAutomaticCleanTap(component,hud,play,model);
            HGAUpdateScopedStatusBar(hud.window);
            if([hud isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerControlView")] && !HGAApplying)
                HGAApplyPlaybackButton(hud);
        });
    } else if (automaticCleanStart && !strcmp(encoding,"v24@0:8q16")) {
        replacement=imp_implementationWithBlock(^(UIView *cell,NSInteger reason) {
            HGARecordCellPlaybackStart(cell);
            ((void(*)(id,SEL,NSInteger))original)(cell,selector,reason);
            if(NSThread.isMainThread && cell.window && !HGAApplying) {
                // Both playWithType: and resumeWithType: can resume a cached or
                // pooled frame without sending another ready callback.
                UIView *player=HGAViewGetter(cell,"vPlayer",cell);
                HGRefreshVideoBackdropForPlayer([player isKindOfClass:objc_lookUpClass("FQVPlayer")] ? player : cell);
            }
            HGAStartAutomaticCleanForCell(cell,NO);
            HGAUpdateScopedStatusBar(cell.window);
        });
    } else if (selector==sel_registerName("setIsDragingProgress:") && !strcmp(encoding,"v20@0:8B16")) {
        replacement=imp_implementationWithBlock(^(UIView *hud,BOOL dragging) {
            ((void(*)(id,SEL,BOOL))original)(hud,selector,dragging);
            if (!NSThread.isMainThread || !HGACleanPages.count || !hud.window) return;
            UIView *page=[HGACleanPages objectForKey:hud.window].page;
            if (!page || ![hud isDescendantOfView:page]) return;
            UIView *rail=HGALazyControlSubview(hud,"_progressContainer","progressContainer");
            if (rail) {
                for (UIView *parent=rail.superview; parent && parent!=hud; parent=parent.superview) {
                    if ([parent isKindOfClass:objc_lookUpClass("FQVShortVideoPlayerBottomView")] ||
                        [parent isKindOfClass:objc_lookUpClass("SSShortVideoBottomInsertView")])
                        HGAApplyCleanView(parent);
                }
                HGAApplyCleanView(rail);
                if (dragging) HGARestoreFeedRailDrawing(rail);
            }
        });
    } else if (progressStyle && !strcmp(encoding,"v24@0:8Q16")) {
        replacement=imp_implementationWithBlock(^(UIView *progress,NSUInteger state) {
            ((void(*)(id,SEL,NSUInteger))original)(progress,selector,state);
            if(!HGAApplying && NSThread.isMainThread && progress.window && !HGFeedSidebarOwnsLayout(progress.window)) {
                HGAApplying=YES;
                @try {
                    if(HGAProgressInCleanScrub(progress)) {
                        HGARestoreFeedRailDrawing(progress);
                    } else {
                        HGAUpdateFeedProgressWidth(progress);
                        HGAUpdateBottomLayoutForView(progress);
                    }
                }
                @finally {HGAApplying=NO;}
            }
        });
    } else if (playbackStateChanged && !strcmp(encoding,"v24@0:8q16")) {
        replacement=imp_implementationWithBlock(^(UIView *hud,NSInteger state) {
            ((void(*)(id,SEL,NSInteger))original)(hud,selector,state);
            HGAUpdateScopedStatusBar(hud.window);
            if(hud.window && !HGAApplying)HGAApplyPlaybackButton(hud);
        });
    } else if (feedShareTap && !strcmp(encoding,"v24@0:8@16")) {
        replacement=imp_implementationWithBlock(^(id manager,id shareView) {
            if (!NSThread.isMainThread || !HGAPanelWantsGlass(@"share")) {
                ((void(*)(id,SEL,id))original)(manager,selector,shareView);
                return;
            }
            BOOL wasInside=HGAInsideFeedShareTap;
            HGAInsideFeedShareTap=YES;
            @try {((void(*)(id,SEL,id))original)(manager,selector,shareView);}
            @finally {HGAInsideFeedShareTap=wasInside;}
        });
    } else if ([className isEqual:@"SSShortVideoRightInteractionCommentView"] &&
               selector==sel_registerName("updateCommentLabelWithCount:") && !strcmp(encoding,"v24@0:8q16")) {
        replacement=imp_implementationWithBlock(^(UIView *view,NSInteger count) {
            // Both host request strategies paint their pending placeholder
            // straight through the view, without the manager's formatter.
            if(count<=0 && NSThread.isMainThread && HGAInitializingCommentRequest &&
               HGReadObjectGetter(view,"delegate")==HGAInitializingCommentRequest) {
                NSInteger primed=HGAPrimedCommentCount(HGAInitializingCommentRequest);
                if(primed>0)count=primed;
            }
            ((void(*)(id,SEL,NSInteger))original)(view,selector,count);
        });
    } else if ([className isEqual:@"SSShortVideoRightInteractionCommentViewManager"]) {
        if(selector==sel_registerName("updateModelWithVideoDataModel:")) {
            replacement=imp_implementationWithBlock(^(id manager,id model) {
                ((void(*)(id,SEL,id))original)(manager,selector,model);
                if(NSThread.isMainThread)HGAPrimeRightCommentCount(manager,nil);
            });
        } else {
            replacement=imp_implementationWithBlock(^(id manager) {
                if(!NSThread.isMainThread) {
                    ((void(*)(id,SEL))original)(manager,selector);
                    return;
                }
                // A later notification may legitimately paint zero with no
                // countModel. Only substitute these synchronous fallbacks.
                id previous=HGAInitializingCommentRequest;
                HGAInitializingCommentRequest=manager;
                @try { ((void(*)(id,SEL))original)(manager,selector); }
                @finally { HGAInitializingCommentRequest=previous; }
            });
        }
    } else if ([className isEqual:@"FQCShortVideoCommentPanelViewController"] && selector==sel_registerName("setupTabItems")) {
        replacement=imp_implementationWithBlock(^(id panel) {
            ((void(*)(id,SEL))original)(panel,selector);
            HGAPrimeEpisodeCommentCount(panel);
        });
    } else if ((selector==sel_registerName("setPlayerViewFrame:") ||
                (playerCanvas && selector==sel_registerName("refreshUIWithPlayViewFrame:"))) &&
               !strcmp(encoding,"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16")) {
        replacement=imp_implementationWithBlock(^(UIView *hud,CGRect frame) {
            // Keep HUD bounds on the host's left split pane so controls stay
            // clear of the right overlay panel while video remains fullscreen.
            CGRect adjusted=HGAPadFeedPlayerRectWithSplitOption(hud,frame,NO);
            BOOL inRotation=(hud.window && HGAPadWindowHasNativeRotation(hud.window)) ||
                HGAPadNativeListRotation(HGAOwner(HGAPlayerCanvas(hud) ?: hud));
            if(!inRotation && !CGRectEqualToRect(adjusted,frame)) {
                [UIView performWithoutAnimation:^{
                    [CATransaction begin];[CATransaction setDisableActions:YES];
                    ((void(*)(id,SEL,CGRect))original)(hud,selector,adjusted);
                    [CATransaction commit];
                }];
            } else {
                ((void(*)(id,SEL,CGRect))original)(hud,selector,adjusted);
            }
            if(hud.window && !HGAApplying)HGRefreshVideoBackdropForPlayer(hud);
        });
    } else if ([className isEqual:@"SSShortVideoRightInteractionCollectView"] && selector==sel_registerName("starBtnClicked") && !strcmp(encoding,"v16@0:8")) {
        replacement=imp_implementationWithBlock(^(UIView *button) {
            HGAIconState *s=objc_getAssociatedObject(button,&HGAIconKey);
            if(s.sparkleIdentity) s.sparkleTapIdentity=s.sparkleSelected ? nil : s.sparkleIdentity;
            ((void(*)(id,SEL))original)(button,selector);
        });
    } else if (scrollComponent && selector==@selector(scrollViewDidScroll:) && !strcmp(encoding,"v24@0:8@16")) {
        replacement=imp_implementationWithBlock(^(id object,UIScrollView *feed) {
            if (!NSThread.isMainThread || !HGAIsNativeVideoFeed(feed)) {
                ((void(*)(id,SEL,id))original)(object,selector,feed);
                return;
            }
            HGAFeedFramesObserve(feed);
            CFTimeInterval started = HGAFeedFramesBeginWork(feed);
            ((void(*)(id,SEL,id))original)(object,selector,feed);
            CFTimeInterval nativeFinished = started ? CACurrentMediaTime() : 0;
            HGAEnsureFeedObserved(feed,YES);
            HGAResumeEnteringHUDs(feed);
            HGRefreshVideoBackdropForFeed(feed);
            HGAFeedFramesEndScrollWork(feed,started,nativeFinished);
        });
    } else if (!strcmp(encoding,"v16@0:8")) {
        BOOL viewLayout=!controller && selector==@selector(layoutSubviews);
        BOOL editorPosition=[className isEqual:@"FQCShortVideoNewEditorView"] &&
            (viewLayout || selector==sel_registerName("setupLayout") || selector==sel_registerName("resetContentViewPosition"));
        BOOL refreshFeedParts=(selector==sel_registerName("updateStyleVisibility") &&
            [className isEqual:@"FQCShortVideoDanmakuEntranceView"]) ||
            ((selector==sel_registerName("refreshSubviews") || selector==sel_registerName("resetFollowUI")) &&
             [className hasPrefix:@"SSShortVideoRightInteraction"]);
        replacement=imp_implementationWithBlock(^(id object) {
            BOOL onMain=NSThread.isMainThread;
            BOOL trackLayout=viewLayout && onMain;
            UIView *previousLayout=trackLayout ? HGALayoutReceiver : nil;
            // Host subclasses frequently call a layout method we also wrap on
            // their superclass. Apply once, after all of that view's native layout.
            if(trackLayout && previousLayout==object) {
                ((void(*)(id,SEL))original)(object,selector);
                return;
            }
            if(trackLayout)HGALayoutReceiver=object;
            // setupLayout writes frames inside inputContainerView, which is
            // nested in contentView. UIKit compensates for any live transform
            // when assigning frame, consuming the lift on every keystroke.
            HGACommentComposerState *editorState=editorPosition && onMain && !HGAApplying &&
                !HGAUpdatingCommentEditors && HGAUsesPhoneLayout(object) ?
                objc_getAssociatedObject(object,&HGACommentComposerKey) : nil;
            BOOL positioning=editorState.activeInputCard &&
                (selector==sel_registerName("setupLayout") || editorState.activeInputCard==HGReadObjectGetter(object,"contentView"));
            BOOL recycling=playerCanvas && selector==sel_registerName("resetToRecycle") && onMain;
            BOOL wasApplying=HGAApplying;
            if(recycling || positioning)HGAApplying=YES;
            @try {
                if(positioning) {
                    for(UIView *shifted in editorState.shiftedViews.allObjects)HGARestoreGeometry(shifted);
                }
                if(recycling) {
                    HGVideoBackdropPrepareRendererTransfer(object);
                    HGAResetPlayerFillState(object);
                }
                ((void(*)(id,SEL))original)(object,selector);
            } @finally {
                if(recycling || positioning)HGAApplying=wasApplying;
                if(trackLayout)HGALayoutReceiver=previousLayout;
            }
            if(refreshFeedParts && !objc_getAssociatedObject(object,&HGAFeedPartsKey))return;
            if(selector==@selector(didMoveToWindow) && [className isEqual:@"SSShortVideoRightInteractionCommentView"] &&
               [(UIView *)object window]) {
                HGAPrimeRightCommentCount(HGReadObjectGetter(object,"delegate"),object);
            }
            if(mediaPlayer) {
                if([(UIView *)object window] && !HGAApplying) {
                    HGAStripPadColdExpandIfNeeded(object);
                    BOOL mediaLayoutOrAttach=viewLayout ||
                        selector==@selector(didMoveToSuperview) ||
                        selector==@selector(didMoveToWindow) ||
                        selector==sel_registerName("rebindVideoEnginePlayerView") ||
                        selector==sel_registerName("updatePlayerLayout") ||
                        selector==sel_registerName("refreshPlayerViewLayout");
                    if(mediaLayoutOrAttach)
                        HGAPadRepairMountedMedia(object,!viewLayout);
                    if(mediaLayoutOrAttach && HGAppearanceFlag(@"player.fullscreen") &&
                       HGAPlayerLandscapeSize([(UIView *)object window].bounds.size)) {
                        for(UIView *sub in [(UIView *)object subviews])
                            if([NSStringFromClass(sub.class) isEqual:@"TTPlayerView"] && !HGAppearancePlayerIsTransferring(sub))
                                HGAApplyFullScreen(sub);
                    }
                    if (viewLayout) HGRefreshVideoBackdropForPlayerLayout(object);
                    else HGRefreshVideoBackdropForPlayer(object);
                }
                return;
            }
            if(metalLayout) {
                UIView *renderer=[(UIView *)object superview];
                if(renderer.window && HGAppearanceEnabled() && !HGAApplying && [renderer isKindOfClass:objc_lookUpClass("TTPlayerView")]) {
                    if(HGAppearanceFlag(@"player.fullscreen") && HGAPlayerLandscapeSize(renderer.window.bounds.size) &&
                       !HGAppearancePlayerIsTransferring(renderer))
                        HGAApplyFullScreen(renderer);
                    HGRefreshVideoBackdropForPlayerLayout(renderer);
                }
                return;
            }
            if(pauseNext) {
                if([(UIView *)object window] && !HGAApplying) {
                    UIView *hud=HGAViewGetter(object,"vPlayerControlView",object);
                    if([hud isKindOfClass:objc_lookUpClass("FQVShortVideoVPlayerControlView")])HGAApplyPlaybackButton(hud);
                }
                return;
            }
            if(resetBottomGradient) {
                if([(UIView *)object window] && !HGAApplying)HGRefreshVideoBackdropForPlayer(object);
                return;
            }
            if(backdropChange) {
                if(onMain && selector==sel_registerName("modelDidDisplay"))
                    HGAUpdateScopedStatusBar([(UIView *)object window]);
                if(!HGAApplying) {
                    UIView *target=object;
                    if(onMain && playerCanvas && [(UIView *)object window] &&
                       (selector==sel_registerName("layoutVideoView") ||
                        selector==sel_registerName("updatePlayerSuperViewLayout") ||
                        selector==sel_registerName("refreshCellViewLayoutForResizing"))) {
                        UIWindow *win=[(UIView *)object window];
                        if(MIN(CGRectGetWidth(win.bounds),CGRectGetHeight(win.bounds))>=600.0) {
                            HGAStripPadColdExpandIfNeeded(object);
                            HGAPadReconcileShortVideoCellSubtree(object);
                        }
                    }
                    if(onMain && playerCanvas && (selector==sel_registerName("refreshCoverImageView") ||
                        selector==sel_registerName("modelDidDisplay")))HGAPadRepairCellPoster(object);
                    if(onMain && playerCanvas && [(UIView *)object window] &&
                       (selector==sel_registerName("modelWillDisplay") || selector==sel_registerName("modelDidDisplay"))) {
                        if(HGACleanPages.count) {
                            UIView *hud=HGAViewGetter(object,"vPlayerControlView",object);
                            if(hud) {
                                HGAApplyCleanView(hud);
                                UIView *baseInfo=HGAViewGetter(hud,"baseInfoView",hud);
                                if(baseInfo)HGAApplyCleanView(baseInfo);
                            }
                        }
                        HGAApplying=YES;
                        @try { HGAApplyTypography(object); }
                        @finally { HGAApplying=NO; }
                    }
                    if(backdropPrefersPlayer) {
                        UIView *media=HGAViewGetter(object,"vPlayer",object);
                        if([media isKindOfClass:objc_lookUpClass("FQVPlayer")])target=media;
                    }
                    HGRefreshVideoBackdropForPlayer(target);
                    if((selector==sel_registerName("modelWillDisplay") || selector==sel_registerName("modelDidDisplay")) &&
                       HGAHasActivePlayerNavPrime()) {
                        for(id component in HGAPlayerNavigations.allObjects)HGAApplyPlayerNavigation(component);
                    }
                }
                return;
            }
            if(player && !controller && (selector==@selector(didMoveToWindow) || selector==@selector(didMoveToSuperview))) {
                BOOL wasTransferring=(HGAPlayerState(object,NO).transferFlags & (selector==@selector(didMoveToSuperview)?1u:2u))!=0;
                HGAFinishPlayerTransfer(object,selector);
                if ([(UIView *)object window]) {
                    if(playerCanvas)HGAPadRepairCellPoster(object);
                    UIView *media=playerCanvas ? HGReadObjectGetter(object,"vPlayer") : [(UIView *)object superview];
                    if([media isKindOfClass:objc_lookUpClass("FQVPlayer")])HGAPadRepairMountedMedia(media,YES);
                    if([className isEqual:@"TTPlayerView"] && HGAppearanceFlag(@"player.fullscreen") &&
                       HGAPlayerLandscapeSize([(UIView *)object window].bounds.size) &&
                       !HGAppearancePlayerIsTransferring(object))
                        HGAApplyFullScreen(object);
                    if(playerCanvas && selector==@selector(didMoveToWindow)) {
                        HGARegisterView(object);
                        HGARecordCellPlaybackStart(object);
                        HGAUpdateScopedStatusBar([(UIView *)object window]);
                    }
                    HGRefreshVideoBackdropForPlayer(object);
                    if(wasTransferring)
                        HGScheduleFeedLayoutRefresh((UIScrollView *)HGAAncestorNamed(object,@"FQVCollectionView"));
                }
            }
            if(episodeWrapper)HGAEpisodeReconcileWrapper(object);
            if(playerNavigation){HGAApplyPlayerNavigation(object);return;}
            if (controller) {
                HGAppearanceProcessController(object);
                if([@[@"FQVShortVideoListViewController",@"SSShortVideoDetailViewController",
                      @"SSShortVideoAlbumDetailViewController"] containsObject:className])
                    for(id component in HGAPlayerNavigations.allObjects)HGAApplyPlayerNavigation(component);
            }
            else if ((selector==@selector(didMoveToWindow) || selector==@selector(didMoveToSuperview)) && [(UIView *)object window]) {
                HGAApplyCleanView(object);
                if(episode || HGAIsHeaderView(object) || HGAIsCommentRow(object) || HGAIsCommentSurface(object) ||
                   [className isEqual:@"SSHGBookStoreCategoryTitleView"])
                    HGAppearanceProcessView(object);
                else [(UIView *)object setNeedsLayout];
            }
            else HGAProcessView(object,viewLayout);
        });
    } else if (firstPicture && !strcmp(encoding,"v24@0:8@16")) {
        replacement=imp_implementationWithBlock(^(UIView *cell,UIView *player) {
            ((void(*)(id,SEL,id))original)(cell,selector,player);
            // Native code hides the cover and notifies its HUD. Fit the surface
            // left visible by that handoff in the same display transaction.
            if(NSThread.isMainThread && cell.window && !HGAApplying) {
                Class mediaClass=objc_lookUpClass("FQVPlayer");
                UIView *media=[player isKindOfClass:mediaClass] ? player : HGReadObjectGetter(cell,"vPlayer");
                UIView *target=[media isKindOfClass:mediaClass] && [media isDescendantOfView:cell] ? media : cell;
                if(HGAppearanceFlag(@"player.fullscreen") && HGAPlayerLandscapeSize(cell.window.bounds.size)) {
                    for(UIView *sub in HGADescendants(target,16))
                        if([NSStringFromClass(sub.class) isEqual:@"TTPlayerView"] && !HGAppearancePlayerIsTransferring(sub))
                            HGAApplyFullScreen(sub);
                }
                HGAApplying=YES;
                @try { HGAApplyTypography(cell); }
                @finally { HGAApplying=NO; }
                HGRefreshVideoBackdropForPlayer(target);
            }
        });
    } else if (!strcmp(encoding,"v24@0:8@16")) {
        replacement=imp_implementationWithBlock(^(id object,id argument) {
            BOOL sameSuperview=selector==@selector(willMoveToSuperview:) && argument==[(UIView *)object superview];
            BOOL sameWindow=selector==@selector(willMoveToWindow:) && argument==[(UIView *)object window];
            BOOL transfer=player && ((selector==@selector(willMoveToSuperview:) && !sameSuperview) ||
                (selector==@selector(willMoveToWindow:) && !sameWindow));
            BOOL episodeMove=episode && selector==@selector(willMoveToSuperview:) && !sameSuperview;
            BOOL episodeRender=episode && selector==sel_registerName("renderWithModel:");
            BOOL episodeAdd=episode && selector==@selector(didAddSubview:);
            BOOL bottomMove=bottomParticipant && selector==@selector(willMoveToSuperview:) && !sameSuperview;
            BOOL modelChange=playerCanvas && selector==sel_registerName("setModel:");
            BOOL pagerScroll=categoryPager && selector==@selector(scrollViewDidScroll:);
            BOOL liveCategoryPager=categoryPager && !pagerScroll && [(UIView *)object window] && ![(UIView *)object isHidden];
            BOOL guarded=(transfer || episodeMove || episodeRender || bottomMove || modelChange) && NSThread.isMainThread;
            BOOL wasApplying=HGAApplying,completed=NO;
            NSUInteger invocation=guarded && transfer && HGEnhancedDiagnostics()?++HGAPlayerTransferInvocation:0;
            HGATracePlayerTransfer(object,selector,argument,invocation,@"enter");
            if(guarded)HGAApplying=YES;
            if(liveCategoryPager) HGATraceCategoryCallback(selector, @"enter");
            @try {
                if(guarded && transfer) {
                    HGAPreparePlayerTransfer(object,selector);
                    HGVideoBackdropPrepareRendererTransfer(object);
                    HGATracePlayerTransfer(object,selector,argument,invocation,@"prepared");
                }
                if(guarded && (episodeMove || (episodeRender && !wasApplying))) {
                    HGAEpisodeResetLayoutBurst(object);
                    HGAApplyEpisodeCorners(object,NO,0);
                    HGARestoreEpisodeLabels(object);
                }
                if(guarded && episodeWrapper && bottomMove)HGAEpisodeWrapperWillMove(object);
                if(guarded && bottomMove && [className isEqual:@"FQVShortVideoProgressView"])HGARestoreFeedRailDrawing(object);
                if(guarded && (episodeMove || bottomMove))HGARestoreBottomLayoutForView(object);
                if(guarded && modelChange) {
                    HGARecordCellPlaybackStart(object);
                    HGAPlayerModelWillChange(object,argument);
                }
                if(guarded && playerCanvas && selector==@selector(willMoveToWindow:) &&
                   [argument isKindOfClass:UIWindow.class]) {
                    UIWindow *destWin=(UIWindow *)argument;
                    if(MIN(CGRectGetWidth(destWin.bounds),CGRectGetHeight(destWin.bounds))>=600.0 &&
                       CGRectGetWidth(destWin.bounds)>CGRectGetHeight(destWin.bounds)) {
                        HGAPadReconcileShortVideoCellSubtree(object);
                    }
                }
                ((void(*)(id,SEL,id))original)(object,selector,argument);
                completed=YES;
            } @finally {
                if(guarded)HGAApplying=wasApplying;
                HGATracePlayerTransfer(object,selector,argument,invocation,completed?@"return":@"exception");
            }
            if(selector==sel_registerName("setLeftContainer:") || selector==sel_registerName("setRightInteractionView:")) {
                HGAApplyCleanView(object);
                if(selector==sel_registerName("setLeftContainer:") && NSThread.isMainThread && [(UIView *)object window] && !HGAApplying) {
                    HGAApplying=YES;
                    @try { HGAApplyTypography(object); }
                    @finally { HGAApplying=NO; }
                }
                return;
            }
            if(modelChange && NSThread.isMainThread && HGACleanPages.count && [(UIView *)object window]) {
                UIView *hud=HGAViewGetter(object,"vPlayerControlView",object);
                if(hud) {
                    HGAApplyCleanView(hud);
                    UIView *baseInfo=HGAViewGetter(hud,"baseInfoView",hud);
                    if(baseInfo)HGAApplyCleanView(baseInfo);
                }
            }
            if(controlModelChange) {
                if(NSThread.isMainThread && [(UIView *)object window] && !HGAApplying) {
                    HGAApplying=YES;
                    @try { HGAApplyTypography(object); }
                    @finally { HGAApplying=NO; }
                    HGRefreshVideoBackdropForPlayer(object);
                }
                return;
            }
            if(mediaPlayer) {
                if(NSThread.isMainThread && [(UIView *)object window] && !HGAApplying) {
                    if(selector==sel_registerName("videoEngineReadyToDisPlay:"))HGAPadRepairMountedMedia(object,YES);
                    if(HGAppearanceFlag(@"player.fullscreen") && HGAPlayerLandscapeSize([(UIView *)object window].bounds.size)) {
                        for(UIView *sub in [(UIView *)object subviews])
                            if([NSStringFromClass(sub.class) isEqual:@"TTPlayerView"] && !HGAppearancePlayerIsTransferring(sub))
                                HGAApplyFullScreen(sub);
                    }
                    HGRefreshVideoBackdropForPlayer(object);
                }
                return;
            }
            if(playerBinding) {
                if(NSThread.isMainThread && [(UIView *)object window] && !HGAApplying) {
                    Class mediaClass=objc_lookUpClass("FQVPlayer");
                    UIView *media=[argument isKindOfClass:mediaClass] ? argument : HGAViewGetter(object,"vPlayer",object);
                    UIView *target=[media isKindOfClass:mediaClass] && [media isDescendantOfView:object] ? media : object;
                    UIWindow *bindWin=[(UIView *)object window];
                    if(target==media && !HGAPadViewIsInPiP(media) &&
                       MIN(bindWin.bounds.size.width,bindWin.bounds.size.height)>=600.0 &&
                       bindWin.bounds.size.width>bindWin.bounds.size.height) {
                        HGAPadRepairMountedMedia(media,YES);
                    }
                    if(HGAppearanceFlag(@"player.fullscreen") && HGAPlayerLandscapeSize(bindWin.bounds.size)) {
                        for(UIView *sub in HGADescendants(target,16))
                            if([NSStringFromClass(sub.class) isEqual:@"TTPlayerView"] && !HGAppearancePlayerIsTransferring(sub))
                                HGAApplyFullScreen(sub);
                    }
                    HGRefreshVideoBackdropForPlayer(target);
                }
                return;
            }
            if(player && selector==@selector(didAddSubview:)) {
                if(HGAIsKnownMetalSurface(argument)) {
                    if([(UIView *)object window] && !HGAppearancePlayerIsTransferring(object) && !HGAApplying)
                        HGAApplyFullScreen(object);
                    HGRefreshVideoBackdropForPlayer(object);
                }
                return;
            }
            if(episodeAdd) {
                if(HGAOwnView(argument))return;
                HGAppearanceProcessView(object);
                return;
            }
            if(episodeRender && wasApplying) {
                [(UIView *)object setNeedsLayout];
                return;
            }
            if(episodeWrapper && selector==@selector(didAddSubview:))HGAEpisodeReconcileWrapper(object);
            if(playerNavigation)HGAApplyPlayerNavigation(object);
            else if(pagerScroll)HGACategoryPagerDidScroll(object,argument);
            else if(categoryPager) {
                if([(UIView *)object window] && ![(UIView *)object isHidden]) {
                    HGATraceCategoryCallback(selector, @"return");
                    HGAResumeCategoryFeeds(object);
                    HGAHomeChannelPagerDidSettle(object);
                }
            }
            else if(scrollComponent) {
                if (selector==@selector(scrollViewWillBeginDragging:)) {
                    HGAEnsureFeedObserved(argument,YES);
                    if (NSThread.isMainThread && HGAIsNativeVideoFeed(argument)) {
                        UIScrollView *feed = argument;
                        HGAFeedFramesObserve(feed);
                        if (feed.window && HGAppearanceEnabled() && !HGFeedSidebarOwnsLayout(feed.window)) {
                            CFTimeInterval began = HGAFeedFramesBeginWork(feed);
                            HGAResumeSettledHUDs(feed);
                            HGAFeedFramesEndWork(feed,began);
                        }
                    }
                } else HGARefreshBackdropAfterScroll(argument);
            }
            else if(controller)HGAppearanceProcessController(object);
            else if(!transfer && !episodeMove && !bottomMove && !sameSuperview && !sameWindow)HGAppearanceProcessView(object);
        });
    } else if (!strcmp(encoding,"v28@0:8@16B24")) {
        BOOL collectRefresh=[className isEqual:@"SSShortVideoRightInteractionCollectView"] &&
            selector==sel_registerName("refreshUIWithModel:animated:");
        replacement=imp_implementationWithBlock(^(id object,id argument,BOOL animated) {
            BOOL liveCategoryPager=categoryPager && [(UIView *)object window] && ![(UIView *)object isHidden];
            if(liveCategoryPager) HGATraceCategoryCallback(selector, @"enter");
            // The host animation draws a five-point star over the image. Use
            // its static redraw when the user has chosen the alternate glyph.
            BOOL sparkles=collectRefresh && NSThread.isMainThread && HGAppearanceEnabled() &&
                [HGAppearanceString(@"player.collectGlyph") isEqual:@"sparkles"];
            BOOL animateSparkles=NO;
            if(sparkles) {
                HGAIconState *state=objc_getAssociatedObject(object,&HGAIconKey);
                id identity=HGACollectIdentity(argument);
                BOOL selected=NO,fromTap=NO;
                HGABoolGetter(argument,@"isClickCollectBtn",&fromTap);
                if(HGABoolGetter(argument,@"isCollected",&selected) && selected &&
                    [state.sparkleIdentity isEqual:identity] && !state.sparkleSelected) {
                    animateSparkles=animated || fromTap || [state.sparkleTapIdentity isEqual:identity];
                }
                // A failed or successful native result ends this request.
                if(animateSparkles || (animated || fromTap)) state.sparkleTapIdentity=nil;
            }
            ((void(*)(id,SEL,id,BOOL))original)(object,selector,argument,animated && !sparkles);
            if(categoryPager) {
                if([(UIView *)object window] && ![(UIView *)object isHidden]) {
                    HGATraceCategoryCallback(selector, @"return");
                    if(!animated) {
                        HGAResumeCategoryFeeds(object);
                        HGAHomeChannelPagerDidSettle(object);
                    }
                }
            } else if(scrollComponent) {
                if(!animated)HGARefreshBackdropAfterScroll(argument);
            } else {
                if(animateSparkles && [object window] && ![object isHidden])
                    HGAApplyIcon(object,@"collect",NO,YES,YES);
                HGAppearanceProcessView(object);
            }
        });
    } else if (categoryPager && !strcmp(encoding,"v24@0:8q16")) {
        replacement=imp_implementationWithBlock(^(id object, NSInteger index) {
            BOOL live=[(UIView *)object window] && ![(UIView *)object isHidden];
            if(live)HGATraceCategoryCallback(selector, @"enter");
            ((void(*)(id,SEL,NSInteger))original)(object,selector,index);
            if(!live)return;
            HGATraceCategoryCallback(selector, @"return");
            HGAResumeCategoryFeeds(object);
            if(!HGAAncestorNamed(object,@"SSMyUser637TabsView")) {
                HGAHomeChannelPagerDidSettle(object);
                HGAFinderCategoryDidAppear(object);
            }
        });
    } else if (!strcmp(encoding,"v32@0:8@16@24")) {
        replacement=imp_implementationWithBlock(^(id object,id first,id second) {
            ((void(*)(id,SEL,id,id))original)(object,selector,first,second);
            if(playComponent)HGAStartAutomaticCleanForCell(first,YES);
            else HGAppearanceProcessView(object);
        });
    } else if (selector==@selector(collectionView:willDisplayCell:forItemAtIndexPath:) &&
        !strcmp(encoding,"v40@0:8@16@24@32")) {
        replacement=imp_implementationWithBlock(^(id object,UICollectionView *collection,UICollectionViewCell *cell,NSIndexPath *path) {
            ((void(*)(id,SEL,id,id,id))original)(object,selector,collection,cell,path);
            HGAppearanceProcessView(cell);
        });
    } else if (!strcmp(encoding,"v36@0:8B16d20B28B32")) {
        replacement=imp_implementationWithBlock(^(id object,BOOL interactive,double ratio,BOOL visible,BOOL animated) {
            BOOL owned=HGABeginNativeHeaderToolTransition(object,animated);
            ((void(*)(id,SEL,BOOL,double,BOOL,BOOL))original)(object,selector,interactive,ratio,visible,animated);
            HGAppearanceProcessView(object);
            if(owned)HGAFinishNativeHeaderToolTransition(object);
        });
    } else if (!strcmp(encoding,"v28@0:8B16d20")) {
        replacement=imp_implementationWithBlock(^(id object,BOOL visible,double top) {
            ((void(*)(id,SEL,BOOL,double))original)(object,selector,visible,top);
            HGAppearanceProcessView(object);
        });
    } else if (!strcmp(encoding,"v28@0:8B16@20")) {
        replacement=imp_implementationWithBlock(^(id object,BOOL value,id title) {
            ((void(*)(id,SEL,BOOL,id))original)(object,selector,value,title);
            HGAppearanceProcessView(object);
        });
    } else if (!strcmp(encoding,"v20@0:8B16")) {
        replacement=imp_implementationWithBlock(^(id object,BOOL value) {
            if(selector==sel_registerName("finishSearchIconVisibilityTransition:")) {
                HGAHeaderInsetState *state=objc_getAssociatedObject(object,&HGAHeaderInsetKey);
                BOOL owned=state.ownsSideToolTransition && HGAHeaderToolTransitionAnimating(object);
                if(owned)state.channelSelectionDepth++;
                @try {
                    ((void(*)(id,SEL,BOOL))original)(object,selector,value);
                    HGAppearanceProcessView(object);
                    if(owned)HGARefreshHeaderChannelLine(state.categories,YES);
                } @finally {
                    if(owned)state.channelSelectionDepth--;
                    HGAFinishNativeHeaderToolTransition(object);
                }
                return;
            }
            ((void(*)(id,SEL,BOOL))original)(object,selector,value);
            if(!controller && selector==sel_registerName("setIsCleanMode:")) {
                HGAUpdateScopedStatusBar([(UIView *)object window]);
                return;
            }
            if(controller && (selector==@selector(viewDidAppear:) || selector==@selector(viewDidDisappear:)))
                HGAUpdateScopedStatusBar([(UIViewController *)object viewIfLoaded].window);
            if(controller && (selector==@selector(viewWillDisappear:) || selector==@selector(viewDidDisappear:))) {
                if(selector==@selector(viewDidDisappear:)) {
                    for(UIWindow *window in HGACleanPages.keyEnumerator.allObjects)
                        if([HGACleanPages objectForKey:window].page==[object viewIfLoaded])HGAEndCleanPlayback(window);
                    if([className isEqual:@"SSMine737KMPViewController"])HGAMineSetControllerDisappeared(object,YES);
                }
                if([className isEqual:@"FQVSplitSecondaryViewController"])
                    HGAPadHandleSplitSecondaryLifecycle(object,selector);
                else if([className isEqual:@"FQVShortVideoListViewController"] ||
                        [className isEqual:@"SSShortVideoDetailViewController"] ||
                        [className isEqual:@"SSShortVideoAlbumDetailViewController"]) {
                    HGAPadHandleDramaControllerLifecycle(object,selector);
                    if(selector==@selector(viewDidDisappear:) && HGAHasActivePlayerNavPrime())
                        for(id component in HGAPlayerNavigations.allObjects)HGAApplyPlayerNavigation(component);
                }
            } else if (scrubClipping) {
                // Ending a seek reclips the control's feed ancestors. Reapply
                // the active dock extension after the original clipping pass.
                if(value)HGRefreshVideoBackdropForPlayer(object);
            } else if (gradientView && selector==@selector(setHidden:)) {
                if(!value && NSThread.isMainThread && [(UIView *)object window] && !HGAApplying)
                    HGRefreshVideoBackdropForPlayer(object);
            } else if (controller && (selector==@selector(viewWillAppear:) || selector==@selector(viewDidAppear:)) &&
                       [className isEqual:@"FQVShortVideoListViewController"]) {
                HGAPadHandleDramaControllerLifecycle(object,selector);
                HGAppearanceProcessController(object);
                for(id component in HGAPlayerNavigations.allObjects)HGAApplyPlayerNavigation(component);
                // The incoming feed is known here even when the old tab or pushed
                // detail is still in the transition tree. Scan nested wrappers too.
                for (UIView *child in HGADescendants(((UIViewController *)object).viewIfLoaded,96))
                    HGARefreshBackdropAfterScroll(child);
            } else if(episodeWrapper && selector==@selector(setHidden:)) {
                if(!HGAApplying) {
                    HGAEpisodeReconcileWrapper(object);
                    HGAUpdateBottomLayoutForView(object);
                }
            } else if(controller) {
                if([className isEqual:@"SSMine737KMPViewController"] &&
                   (selector==@selector(viewWillAppear:) || selector==@selector(viewDidAppear:)))
                    HGAMineSetControllerDisappeared(object,NO);
                if([className isEqual:@"FQVSplitSecondaryViewController"] &&
                   (selector==@selector(viewWillAppear:) || selector==@selector(viewDidAppear:)))
                    HGAPadHandleSplitSecondaryLifecycle(object,selector);
                else if(([className isEqual:@"SSVideoSeriesFeedViewController"] ||
                         [className isEqual:@"SSShortVideoDetailViewController"] ||
                         [className isEqual:@"SSShortVideoAlbumDetailViewController"]) &&
                        (selector==@selector(viewWillAppear:) || selector==@selector(viewDidAppear:)))
                    HGAPadHandleDramaControllerLifecycle(object,selector);
                HGAppearanceProcessController(object);
                if(([className isEqual:@"SSShortVideoDetailViewController"] ||
                    [className isEqual:@"SSShortVideoAlbumDetailViewController"]) &&
                   (selector==@selector(viewWillAppear:) || selector==@selector(viewDidAppear:)))
                    for(id component in HGAPlayerNavigations.allObjects)HGAApplyPlayerNavigation(component);
            }
            else HGAppearanceProcessView(object);
        });
    } else if (gradientView && selector==@selector(setAlpha:) && !strcmp(encoding,"v24@0:8d16")) {
        replacement=imp_implementationWithBlock(^(UIView *grad,CGFloat alpha) {
            ((void(*)(id,SEL,CGFloat))original)(grad,selector,alpha);
            if(alpha>0.01 && NSThread.isMainThread && grad.window && !HGAApplying)
                HGRefreshVideoBackdropForPlayer(grad);
        });
    } else if (!controller && !strcmp(encoding,"v24@0:8d16")) {
        replacement=imp_implementationWithBlock(^(UIView *view,double value) {
            ((void(*)(id,SEL,double))original)(view,selector,value);
            if(NSThread.isMainThread && view.window && !HGAApplying)HGAppearanceProcessView(view);
        });
    } else if (!controller && !strcmp(encoding,"v24@0:8Q16")) {
        replacement=imp_implementationWithBlock(^(UIView *view,NSUInteger value) {
            ((void(*)(id,SEL,NSUInteger))original)(view,selector,value);
            if(NSThread.isMainThread && view.window && !HGAApplying)HGAppearanceProcessView(view);
        });
    }
    if (!replacement) return;
    original=HGInstallVerifiedHook(cls,selector,encoding,replacement,@"appearance");
    if (original) HGAHooks[key]=[NSValue valueWithPointer:replacement];
    else imp_removeBlock(replacement);
}
static void HGAInstallNativeShareRoute(void) {
    // 7.4.5.33's feed action passes the same params to its mode-1 UIKit
    // presenter and to the UIKit fallback for mode 2. Scope the mode change
    // to the feed action, so other share presenters keep their own route.
    if (![[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"] isEqual:@"7.4.5.33"]) return;
    Class presenter=objc_lookUpClass("SSShortVideoSharePanelPresenter");
    Class manager=objc_lookUpClass("SSShortVideoRightInteractionShareViewManager");
    Method native=class_getClassMethod(presenter,sel_registerName("presentNativeSharePanelWithParams:"));
    if (!native || strcmp(method_getTypeEncoding(native),"v24@0:8@16") || !manager) return;
    HGAHook(object_getClass(presenter),sel_registerName("presentationMode"),"q16@0:8",NO);
    HGAHook(manager,sel_registerName("shareViewDidClick:"),"v24@0:8@16",NO);
}
@protocol HGAPadSceneWindowBoundsOverride <NSObject>
@optional
- (CGRect)hga_effectiveSceneBounds;
@end

static CGRect HGAPadEffectiveSceneBounds(UIWindow *window) {
    if (!window) return CGRectNull;
    if ([window respondsToSelector:@selector(hga_effectiveSceneBounds)]) {
        return [(id<HGAPadSceneWindowBoundsOverride>)window hga_effectiveSceneBounds];
    }
    if (UIDevice.currentDevice.userInterfaceIdiom != UIUserInterfaceIdiomPad || !window.windowScene) {
        return CGRectNull;
    }
    return window.windowScene.coordinateSpace.bounds;
}

static BOOL HGAPadIsMainContentWindow(UIWindow *window) {
    if (!window || window.hidden || window.windowLevel != UIWindowLevelNormal ||
        !CGAffineTransformIsIdentity(window.transform)) return NO;
    NSString *clsName = NSStringFromClass(window.class);
    if (!clsName.length || [clsName hasPrefix:@"_UI"] || [clsName containsString:@"TextEffects"] ||
        [clsName containsString:@"Keyboard"] || [clsName containsString:@"DarkModeObserve"]) return NO;
    UIViewController *rootVC = window.rootViewController;
    if (!rootVC) return NO;
    Class ssRoot = objc_lookUpClass("SSRootViewController");
    Class ssTab = objc_lookUpClass("SSTabBarController");
    return (ssRoot && [rootVC isKindOfClass:ssRoot]) || (ssTab && [rootVC isKindOfClass:ssTab]);
}

static char HGAPadWindowRotationComponentsKey, HGAPadWindowAwaitingSceneSizeKey;

static BOOL HGAPadControllerHasTransitionCoordinator(UIViewController *vc,NSUInteger depth) {
    if(!vc || depth>6)return NO;
    if(vc.transitionCoordinator!=nil)return YES;
    if(vc.presentedViewController && HGAPadControllerHasTransitionCoordinator(vc.presentedViewController,depth+1))return YES;
    if([vc isKindOfClass:UINavigationController.class]) {
        UIViewController *top=((UINavigationController *)vc).topViewController;
        if(top && HGAPadControllerHasTransitionCoordinator(top,depth+1))return YES;
    }
    if([vc isKindOfClass:UITabBarController.class]) {
        UIViewController *sel=((UITabBarController *)vc).selectedViewController;
        if(sel && HGAPadControllerHasTransitionCoordinator(sel,depth+1))return YES;
    }
    UIViewController *customSelected=HGReadObjectGetter(vc,"selectedViewController");
    if([customSelected isKindOfClass:UIViewController.class] && customSelected!=vc &&
       HGAPadControllerHasTransitionCoordinator(customSelected,depth+1))return YES;
    return NO;
}

static BOOL HGAPadWindowHasNativeRotation(UIWindow *window) {
    if(!window)return NO;
    NSHashTable *components=objc_getAssociatedObject(window,&HGAPadWindowRotationComponentsKey);
    for(id component in components) {
        UIViewController *controller=HGReadObjectGetter(component,"viewController");
        if(controller.viewIfLoaded.window!=window)continue;
        if(HGAPadNativeListRotation(controller))return YES;
    }
    if(HGAPadControllerHasTransitionCoordinator(window.rootViewController,0))return YES;
    NSValue *awaited=objc_getAssociatedObject(window,&HGAPadWindowAwaitingSceneSizeKey);
    if(awaited) {
        CGSize target=awaited.CGSizeValue, scene=HGAPadEffectiveSceneBounds(window).size;
        CGSize previous=CGSizeMake(target.height,target.width);
        if(CGSizeEqualToSize(window.bounds.size,target) && CGSizeEqualToSize(scene,previous))return YES;
        objc_setAssociatedObject(window,&HGAPadWindowAwaitingSceneSizeKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    return NO;
}

static void (*HGAPadOriginalSetTransitioning)(id,SEL,BOOL);
static void HGAPadSetTransitioning(id component,SEL selector,BOOL transitioning) {
    if(!NSThread.isMainThread) {
        HGAPadOriginalSetTransitioning(component,selector,transitioning);
        return;
    }
    BOOL wasTransitioning=NO;
    if(!transitioning)HGABoolGetter(component,@"isTransitioning",&wasTransitioning);
    UIViewController *controller=(transitioning || wasTransitioning) ? HGReadObjectGetter(component,"viewController") : nil;
    if(![controller isKindOfClass:objc_lookUpClass("FQVShortVideoListViewController")])controller=nil;
    UIView *view=controller.viewIfLoaded;
    UIWindow *window=view.window;
    BOOL mountedPad=window && MIN(view.bounds.size.width,view.bounds.size.height)>=600;
    if(transitioning && mountedPad) {
        if(window.bounds.size.width<window.bounds.size.height)
            HGAPadSnapshotPortraitAvoidanceForController(controller);
        objc_setAssociatedObject(component,&HGAPadNativeSettlementKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        objc_setAssociatedObject(component,&HGAPadPreRotationWindowSizeKey,[NSValue valueWithCGSize:window.bounds.size],
                                 OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        objc_setAssociatedObject(window,&HGAPadWindowAwaitingSceneSizeKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        NSHashTable *components=objc_getAssociatedObject(window,&HGAPadWindowRotationComponentsKey);
        if(!components) {
            components=[NSHashTable weakObjectsHashTable];
            objc_setAssociatedObject(window,&HGAPadWindowRotationComponentsKey,components,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        }
        [components addObject:component];
    }
    NSObject *settlement=(!transitioning && mountedPad) ? [NSObject new] : nil;
    NSValue *previousSize=settlement ? objc_getAssociatedObject(component,&HGAPadPreRotationWindowSizeKey) : nil;
    if(settlement)objc_setAssociatedObject(component,&HGAPadNativeSettlementKey,settlement,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    HGAPadOriginalSetTransitioning(component,selector,transitioning);
    if(!settlement)return;

    // The native completion clears this flag before resuming offset observation
    // and player layout. Reconcile after the whole completion has returned.
    __weak UIViewController *weakController=controller;
    __weak id weakComponent=component;
    __weak UIWindow *weakWindow=window;
    dispatch_async(dispatch_get_main_queue(),^{
        UIViewController *live=weakController;
        id current=weakComponent;
        if(!current || objc_getAssociatedObject(current,&HGAPadNativeSettlementKey)!=settlement)return;
        objc_setAssociatedObject(current,&HGAPadNativeSettlementKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        objc_setAssociatedObject(current,&HGAPadPreRotationWindowSizeKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        UIWindow *finishedWindow=weakWindow;
        NSHashTable *components=objc_getAssociatedObject(finishedWindow,&HGAPadWindowRotationComponentsKey);
        [components removeObject:current];
        if(!live.viewIfLoaded.window ||
           HGReadObjectGetter(HGReadObjectGetter(live,"listPlayer"),"vcComponent")!=current)return;
        BOOL moving=NO;
        if(!HGABoolGetter(current,@"isTransitioning",&moving) || moving)return;
        UIWindow *liveWindow=live.viewIfLoaded.window;
        CGRect sceneBounds=HGAPadEffectiveSceneBounds(liveWindow);
        // If the native window has already turned while the scene still reports
        // the former size, let UIKit publish the scene before correcting either.
        CGSize previous=previousSize.CGSizeValue;
        CGSize rotated=CGSizeMake(previous.height,previous.width);
        if(finishedWindow==liveWindow && fabs(previous.width-previous.height)>2 &&
           CGSizeEqualToSize(sceneBounds.size,previous) && CGSizeEqualToSize(liveWindow.bounds.size,rotated)) {
            objc_setAssociatedObject(liveWindow,&HGAPadWindowAwaitingSceneSizeKey,[NSValue valueWithCGSize:rotated],
                                     OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            return;
        }
        if(CGRectIsNull(sceneBounds) || CGSizeEqualToSize(liveWindow.bounds.size,sceneBounds.size)) {
            Class feedCls=objc_lookUpClass("SSVideoSeriesFeedViewController");
            if(feedCls) {
                for(UIViewController *anc=live.parentViewController;anc;anc=anc.parentViewController) {
                    if([anc isKindOfClass:feedCls]) {
                        HGAppearanceProcessController(anc);
                        break;
                    }
                }
            }
            HGAppearanceProcessController(live);
        }
    });
}

static BOOL HGAPadWindowSceneAllowsReconcile(UIWindow *window) {
    if (!HGAPadIsMainContentWindow(window) || HGAPadWindowHasNativeRotation(window)) return NO;
    UIWindowScene *scene = window.windowScene;
    if (scene && scene.activationState == UISceneActivationStateBackground) return NO;
    return YES;
}

static BOOL HGAPadRectNeedsSceneReconcile(CGRect candidate, CGRect curBounds, CGRect sceneBounds) {
    if (CGRectIsNull(sceneBounds)) return NO;
    CGFloat sceneW = sceneBounds.size.width, sceneH = sceneBounds.size.height;
    if (MIN(sceneW, sceneH) < 600.0 || fabs(sceneW - sceneH) <= 2.0) return NO;
    BOOL transposedFrame = fabs(candidate.size.width - sceneH) < 2.0 && fabs(candidate.size.height - sceneW) < 2.0;
    BOOL transposedBounds = fabs(curBounds.size.width - sceneH) < 2.0 && fabs(curBounds.size.height - sceneW) < 2.0;
    BOOL displacedSameSize = fabs(candidate.size.width - sceneW) < 2.0 && fabs(candidate.size.height - sceneH) < 2.0 &&
        (fabs(candidate.origin.x - sceneBounds.origin.x) > 1.0 || fabs(candidate.origin.y - sceneBounds.origin.y) > 1.0);
    return transposedFrame || transposedBounds || displacedSameSize;
}

static void HGAPadInstallWindowSceneReconciler(void) {
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        static BOOL reconciling = NO;
        static char lastSceneSizeKey;
        static char scheduledRefreshKey;
        static char reconcileBurstKey;
        __block IMP origSetFrame = NULL;
        __block IMP origSetBounds = NULL;
        __block IMP origSetCenter = NULL;
        __block IMP origLayout = NULL;

        void (^notifySyncedScene)(UIWindow *, CGRect) = ^(UIWindow *win, CGRect sceneBounds) {
            NSValue *prevVal = objc_getAssociatedObject(win, &lastSceneSizeKey);
            CGSize prevSize = prevVal ? prevVal.CGSizeValue : CGSizeZero;
            NSValue *targetSizeVal = [NSValue valueWithCGSize:sceneBounds.size];
            objc_setAssociatedObject(win, &lastSceneSizeKey, targetSizeVal, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            UIView *rootView = win.rootViewController.viewIfLoaded;
            [UIView performWithoutAnimation:^{
                [CATransaction begin];
                [CATransaction setDisableActions:YES];
                if (rootView && !CGRectEqualToRect(rootView.frame, win.bounds)) rootView.frame = win.bounds;
                [rootView setNeedsLayout];
                [CATransaction commit];
            }];
            if (!CGSizeEqualToSize(prevSize, sceneBounds.size) && !objc_getAssociatedObject(win, &scheduledRefreshKey)) {
                objc_setAssociatedObject(win, &scheduledRefreshKey, targetSizeVal, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                __weak UIWindow *weakWin = win;
                CFRunLoopPerformBlock(CFRunLoopGetMain(), kCFRunLoopCommonModes, ^{
                    UIWindow *w = weakWin;
                    if (!w) return;
                    NSValue *scheduledVal = objc_getAssociatedObject(w, &scheduledRefreshKey);
                    objc_setAssociatedObject(w, &scheduledRefreshKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                    CGRect liveScene = HGAPadEffectiveSceneBounds(w);
                    if (!w.hidden && scheduledVal && HGAPadWindowSceneAllowsReconcile(w) &&
                        !objc_getAssociatedObject(w, &HGAPadWindowAwaitingSceneSizeKey) &&
                        CGSizeEqualToSize(w.bounds.size, scheduledVal.CGSizeValue) &&
                        (CGRectIsNull(liveScene) || CGSizeEqualToSize(liveScene.size, scheduledVal.CGSizeValue))) {
                        [UIView performWithoutAnimation:^{
                            [CATransaction begin];
                            [CATransaction setDisableActions:YES];
                            [w.rootViewController.viewIfLoaded setNeedsLayout];
                            [w.rootViewController.viewIfLoaded layoutIfNeeded];
                            HGAppearanceRefresh();
                            [CATransaction commit];
                        }];
                    }
                });
                CFRunLoopWakeUp(CFRunLoopGetMain());
            }
        };

        BOOL (^reconcileWindowNow)(UIWindow *, CGRect) = ^BOOL(UIWindow *win, CGRect sceneBounds) {
            if (reconciling || !origSetFrame || !origSetBounds || !origSetCenter) return NO;
            CFTimeInterval now = CACurrentMediaTime();
            NSString *sig = [NSString stringWithFormat:@"%.0fx%.0f@%.0f,%.0f",
                round(sceneBounds.size.width), round(sceneBounds.size.height),
                round(sceneBounds.origin.x), round(sceneBounds.origin.y)];
            NSMutableDictionary *burst = objc_getAssociatedObject(win, &reconcileBurstKey);
            if (burst && [burst[@"sig"] isEqual:sig] && now - [burst[@"start"] doubleValue] < 0.15 &&
                [burst[@"count"] unsignedIntegerValue] >= 8) {
                return NO;
            }
            if (!burst || ![burst[@"sig"] isEqual:sig] || now - [burst[@"start"] doubleValue] >= 0.15) {
                burst = [@{@"sig": sig, @"start": @(now), @"count": @1} mutableCopy];
                objc_setAssociatedObject(win, &reconcileBurstKey, burst, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            } else {
                burst[@"count"] = @([burst[@"count"] unsignedIntegerValue] + 1);
            }
            CGRect targetBounds = CGRectMake(0, 0, sceneBounds.size.width, sceneBounds.size.height);
            CGPoint targetCenter = CGPointMake(CGRectGetMidX(sceneBounds), CGRectGetMidY(sceneBounds));
            reconciling = YES;
            @try {
                [UIView performWithoutAnimation:^{
                    [CATransaction begin];
                    [CATransaction setDisableActions:YES];
                    if (!CGRectEqualToRect(win.bounds, targetBounds))
                        ((void (*)(id, SEL, CGRect))origSetBounds)(win, @selector(setBounds:), targetBounds);
                    if (!CGPointEqualToPoint(win.center, targetCenter))
                        ((void (*)(id, SEL, CGPoint))origSetCenter)(win, @selector(setCenter:), targetCenter);
                    if (!CGRectEqualToRect(win.frame, sceneBounds))
                        ((void (*)(id, SEL, CGRect))origSetFrame)(win, @selector(setFrame:), sceneBounds);
                    [CATransaction commit];
                }];
            } @finally {
                reconciling = NO;
            }
            notifySyncedScene(win, sceneBounds);
            return YES;
        };

        IMP frameHook = imp_implementationWithBlock(^(UIWindow *win, CGRect frame) {
            BOOL canReconcile = NSThread.isMainThread && !reconciling && HGAPadWindowSceneAllowsReconcile(win);
            CGRect sceneBounds = canReconcile ? HGAPadEffectiveSceneBounds(win) : CGRectNull;
            if (canReconcile && !CGRectIsNull(sceneBounds) && !CGRectEqualToRect(frame, sceneBounds) &&
                HGAPadRectNeedsSceneReconcile(frame, win.bounds, sceneBounds)) {
                if (reconcileWindowNow(win, sceneBounds)) return;
            }
            CGSize beforeSize = win.bounds.size;
            if (origSetFrame) ((void (*)(id, SEL, CGRect))origSetFrame)(win, @selector(setFrame:), frame);
            if (NSThread.isMainThread && !reconciling && !CGSizeEqualToSize(beforeSize, win.bounds.size)) {
                objc_setAssociatedObject(win, &reconcileBurstKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
            if (canReconcile && !CGRectIsNull(sceneBounds) &&
                HGAPadRectNeedsSceneReconcile(win.frame, win.bounds, sceneBounds)) {
                reconcileWindowNow(win, sceneBounds);
            }
        });
        origSetFrame = HGInstallVerifiedHook(UIWindow.class, @selector(setFrame:),
            "v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16", frameHook, @"appearance");
        if (!origSetFrame) imp_removeBlock(frameHook);

        IMP boundsHook = imp_implementationWithBlock(^(UIWindow *win, CGRect bounds) {
            if (NSThread.isMainThread && !reconciling && HGAPadWindowSceneAllowsReconcile(win)) {
                CGRect sceneBounds = HGAPadEffectiveSceneBounds(win);
                if (HGAPadRectNeedsSceneReconcile(win.frame, bounds, sceneBounds)) {
                    if (reconcileWindowNow(win, sceneBounds)) return;
                }
            }
            CGSize beforeSize = win.bounds.size;
            if (origSetBounds) ((void (*)(id, SEL, CGRect))origSetBounds)(win, @selector(setBounds:), bounds);
            if (NSThread.isMainThread && !reconciling && !CGSizeEqualToSize(beforeSize, win.bounds.size)) {
                objc_setAssociatedObject(win, &reconcileBurstKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
        });
        origSetBounds = HGInstallVerifiedHook(UIWindow.class, @selector(setBounds:),
            "v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16", boundsHook, @"appearance");
        if (!origSetBounds) imp_removeBlock(boundsHook);

        IMP centerHook = imp_implementationWithBlock(^(UIWindow *win, CGPoint center) {
            if (origSetCenter) ((void (*)(id, SEL, CGPoint))origSetCenter)(win, @selector(setCenter:), center);
            if (NSThread.isMainThread && !reconciling && HGAPadWindowSceneAllowsReconcile(win)) {
                CGRect sceneBounds = HGAPadEffectiveSceneBounds(win);
                if (HGAPadRectNeedsSceneReconcile(win.frame, win.bounds, sceneBounds)) {
                    reconcileWindowNow(win, sceneBounds);
                }
            }
        });
        origSetCenter = HGInstallVerifiedHook(UIWindow.class, @selector(setCenter:),
            "v32@0:8{CGPoint=dd}16", centerHook, @"appearance");
        if (!origSetCenter) imp_removeBlock(centerHook);

        IMP layoutHook = imp_implementationWithBlock(^(UIWindow *win) {
            if (NSThread.isMainThread && !reconciling && HGAPadWindowSceneAllowsReconcile(win)) {
                CGRect sceneBounds = HGAPadEffectiveSceneBounds(win);
                if (HGAPadRectNeedsSceneReconcile(win.frame, win.bounds, sceneBounds)) {
                    reconcileWindowNow(win, sceneBounds);
                } else if(MIN(sceneBounds.size.width,sceneBounds.size.height)>=600 &&
                          CGSizeEqualToSize(sceneBounds.size,win.bounds.size)) {
                    // Track both portrait and landscape scene transitions so rotating
                    // landscape -> portrait -> landscape always reconciles children.
                    NSValue *last=objc_getAssociatedObject(win,&lastSceneSizeKey);
                    if(!CGSizeEqualToSize(last.CGSizeValue,sceneBounds.size))notifySyncedScene(win,sceneBounds);
                }
            }
            if (origLayout) ((void (*)(id, SEL))origLayout)(win, @selector(layoutSubviews));
        });
        origLayout = HGInstallVerifiedHook(UIWindow.class, @selector(layoutSubviews),
            "v16@0:8", layoutHook, @"appearance");
        if (!origLayout) imp_removeBlock(layoutHook);
    });
}
static void HGAScanMountedViewsOnce(void) {
    static NSUInteger scanAttempts;
    static BOOL foundMountedRole;
    if(foundMountedRole || scanAttempts>=6)return;
    NSMutableArray<UIWindow *> *windows=[NSMutableArray array];
    for(UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if(![scene isKindOfClass:UIWindowScene.class])continue;
        for(UIWindow *w in ((UIWindowScene *)scene).windows)if(!w.hidden)[windows addObject:w];
    }
    if(!windows.count)return;
    scanAttempts++;
    for(UIWindow *window in windows) {
        for(UIView *view in HGADescendants(window,384)) {
            NSString *clsName=NSStringFromClass(view.class);
            if(HGAViewRoles()[clsName] || [clsName isEqual:@"FQVShortVideoPlayerCellView"] ||
               [clsName isEqual:@"FQVCollectionView"] || [clsName isEqual:@"SSTabBar"]) {
                foundMountedRole=YES;
                HGAppearanceProcessView(view);
            }
        }
    }
}
void HGAppearanceRefresh(void) {
    if (!NSThread.isMainThread) { dispatch_async(dispatch_get_main_queue(), ^{HGAppearanceRefresh();}); return; }
    static NSUInteger lastStatusBarHidden;
    NSUInteger hideStatusBar=HGAppearanceFlag(@"chrome.hideStatusBar") ?
        (1u | (HGAppearanceFlag(@"chrome.statusBarCleanOnly")<<1) | (HGAppearanceFlag(@"chrome.statusBarShowPaused")<<2) |
         (HGAppearanceFlag(@"chrome.statusBarShowElsewhere")<<3)) : 0u;
    if (lastStatusBarHidden!=hideStatusBar) {
        lastStatusBarHidden=hideStatusBar;
        for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
            if (![scene isKindOfClass:UIWindowScene.class]) continue;
            for (UIWindow *window in ((UIWindowScene *)scene).windows) {
                if (!HGAPadIsMainContentWindow(window)) continue;
                for (UIViewController *owner=window.rootViewController; owner; owner=owner.presentedViewController)
                    [owner setNeedsStatusBarAppearanceUpdate];
            }
        }
    }
    HGAScanMountedViewsOnce();
    HGAUpdateEpisodeMedia(UIApplication.sharedApplication.applicationState!=UIApplicationStateBackground);
    HGARefreshCleanPlayback();
    HGARefreshAssets();
    HGARefreshMinePublishVisibility();
    HGARefreshMessageDots();
    for(id depend in HGAMineDrawerOwners.allObjects)HGAApplyMineDrawerPreferences(depend);
    // A zero-height shortcut owner may no longer have a visible cell to
    // invalidate itself when a switch is turned back on.
    HGARefreshFinderRowLayout();
    for(id component in HGAPlayerNavigations.allObjects)HGAApplyPlayerNavigation(component);
    HGRecordCapability(@"module.appearance",@{@"module":@"appearance",
        @"state":HGAppearanceEnabled() ? (HGAHooks.count ? @"partial":@"unavailable") : @"disabled",
        @"installedHooks":@(HGAHooks.count),@"fullscreen":@(HGAppearanceFlag(@"player.fullscreen")),
        @"playerFillMode":@"render-sublayers",
        @"fillButton":@NO,@"landscapeOnly":@YES,
        @"episodeSpacing":@([HGAppearanceString(@"player.separateProgress") isEqual:@"show"]),
        @"episodeGlass":@(HGAppearanceFlag(@"player.episodeGlass")),@"rightGlass":@(HGAppearanceFlag(@"player.rightGlass")),
        @"dock":@(HGAppearanceDockEnabled()),@"reason":@"scoped visual adapters; device behavior not verified"});
    if (!HGAppearanceEnabled()) {
        for (UIView *text in HGATexts.allObjects) HGARestoreText(text);
    } else if (!HGAppearanceFlag(@"fonts.enabled")) {
        for (UIView *text in HGATexts.allObjects) {
            if (HGAPlayerHarmonizedTargetSize(text) <= 0) HGARestoreText(text);
        }
    }
    for (UIView *view in HGAManaged.allObjects) HGAppearanceProcessView(view);
    for (UIViewController *controller in HGAControllers.allObjects) HGAppearanceProcessController(controller);
    for (UIView *bar in HGABars.allObjects) { HGARefreshDock(bar); [bar setNeedsLayout]; }
}
void HGInstallAppearance(void) {
    @synchronized(NSClassFromString(@"HGSettingsController")) {
        if (!HGAHooks) HGAHooks=[NSMutableDictionary dictionary];
        HGAInstallEpisodeMedia();
        HGAInstallSeriesNavigation();
        HGAInstallNavEpisodePrimingHooks();
        HGAInstallExitCollectGuard();
        HGAInstallHeaderLayoutAdapters();
        Class leftInfo=objc_lookUpClass("FQVShortVideoBaseLeftContainerView");
        Class portraitHUD=objc_lookUpClass("FQVShortVideoVPlayerControlView");
        if(leftInfo)HGAHook(leftInfo,sel_registerName("convertSeriesNameFrameToView:"),"{CGRect={CGPoint=dd}{CGSize=dd}}24@0:8@16",NO);
        if(portraitHUD)HGAHook(portraitHUD,sel_registerName("convertTitleClickableFrameToView:"),"{CGRect={CGPoint=dd}{CGSize=dd}}24@0:8@16",NO);
        Class infoView=objc_lookUpClass("FQVShortVideoBaseInfoView");
        if(infoView) {
            HGAHook(infoView,sel_registerName("setLeftContainer:"),"v24@0:8@16",NO);
            if(class_getInstanceMethod(infoView,sel_registerName("setRightInteractionView:")))
                HGAHook(infoView,sel_registerName("setRightInteractionView:"),"v24@0:8@16",NO);
        }
        static IMP originalYYSetAttributedText, originalYYSetTextLayout, originalYYSetText, originalYYDidMoveToWindow;
        Class yyLabelCls=objc_lookUpClass("YYLabel");
        if([yyLabelCls isSubclassOfClass:UIView.class]) {
            void (^syncYYLabel)(UIView *) = ^(UIView *yy) {
                if(!NSThread.isMainThread || HGAApplying || !HGAppearanceEnabled())return;
                BOOL inComment=NO;
                CGFloat targetSize=HGAPlayerHarmonizedTargetSizeWithCommentFlag(yy,&inComment);
                if(!yy.window && !(inComment && targetSize>0))return;
                BOOL wantsTypography=(yy.window && HGAppearanceFlag(@"fonts.enabled")) || targetSize>0;
                HGAActionSheetState *sheetState=nil;
                if(yy.window) {
                    for(UIView *anc=yy.superview;anc;anc=anc.superview) {
                        HGAActionSheetState *st=objc_getAssociatedObject(anc,&HGAActionSheetKey);
                        if(st && [yy isDescendantOfView:st.surface] && HGASheetUsesConvertedInk(st)) {
                            sheetState=st;break;
                        }
                    }
                }
                UIView *noticeCanvas=(yy.window && HGAppearanceFlag(@"player.hideAIFictionNotice") &&
                    (yy.hidden || HGANormalizeNoticeText(HGAReadNoticeText(yy))!=nil)) ? HGAPlayerCanvas(yy) : nil;
                if(!wantsTypography && !sheetState && !noticeCanvas)return;
                HGAApplying=YES;
                @try {
                    if(noticeCanvas)HGAUpdateFictionNotice(noticeCanvas);
                    if(sheetState && HGAVisible(yy))HGAApplySheetLabel(sheetState,(UILabel *)yy);
                    if(wantsTypography)HGAApplyTypography(yy);
                } @finally { HGAApplying=NO; }
            };
            if(!originalYYSetAttributedText) {
                IMP setRichHook=imp_implementationWithBlock(^(UIView *yy,NSAttributedString *attr) {
                    ((void(*)(id,SEL,id))originalYYSetAttributedText)(yy,@selector(setAttributedText:),attr);
                    syncYYLabel(yy);
                });
                originalYYSetAttributedText=HGInstallVerifiedHook(yyLabelCls,@selector(setAttributedText:),"v24@0:8@16",setRichHook,@"appearance");
                if(!originalYYSetAttributedText)imp_removeBlock(setRichHook);
            }
            SEL setTextLayoutSel=sel_registerName("setTextLayout:");
            if(!originalYYSetTextLayout && class_getInstanceMethod(yyLabelCls,setTextLayoutSel)) {
                IMP setLayoutHook=imp_implementationWithBlock(^(UIView *yy,id layout) {
                    ((void(*)(id,SEL,id))originalYYSetTextLayout)(yy,setTextLayoutSel,layout);
                    syncYYLabel(yy);
                });
                originalYYSetTextLayout=HGInstallVerifiedHook(yyLabelCls,setTextLayoutSel,"v24@0:8@16",setLayoutHook,@"appearance");
                if(!originalYYSetTextLayout)imp_removeBlock(setLayoutHook);
            }
            if(!originalYYSetText && class_getInstanceMethod(yyLabelCls,@selector(setText:))) {
                IMP setTextHook=imp_implementationWithBlock(^(UIView *yy,NSString *txt) {
                    ((void(*)(id,SEL,id))originalYYSetText)(yy,@selector(setText:),txt);
                    syncYYLabel(yy);
                });
                originalYYSetText=HGInstallVerifiedHook(yyLabelCls,@selector(setText:),"v24@0:8@16",setTextHook,@"appearance");
                if(!originalYYSetText)imp_removeBlock(setTextHook);
            }
            if(!originalYYDidMoveToWindow) {
                IMP moveHook=imp_implementationWithBlock(^(UIView *yy) {
                    ((void(*)(id,SEL))originalYYDidMoveToWindow)(yy,@selector(didMoveToWindow));
                    syncYYLabel(yy);
                });
                originalYYDidMoveToWindow=HGInstallVerifiedHook(yyLabelCls,@selector(didMoveToWindow),"v16@0:8",moveHook,@"appearance");
                if(!originalYYDidMoveToWindow)imp_removeBlock(moveHook);
            }
        }
        Class playComponent=objc_lookUpClass("FQVShortVideoListVCPlayComponent");
        if(playComponent)HGAHook(playComponent,sel_registerName("cellView:vPlayerReadyToDisplay:"),"v32@0:8@16@24",NO);
        Class playerComponent=objc_lookUpClass("FQVShortVideoListVCPlayerComponent");
        if(playerComponent) {
            HGAHook(playerComponent,sel_registerName("videoPlayerViewFrameWithModel:"),
                "{CGRect={CGPoint=dd}{CGSize=dd}}24@0:8@16",NO);
            if(class_getInstanceMethod(playerComponent,sel_registerName("videoPlayerViewFrameWithModel:sourcePlayer:inheritedOriginY:")))
                HGAHook(playerComponent,sel_registerName("videoPlayerViewFrameWithModel:sourcePlayer:inheritedOriginY:"),
                    "{CGRect={CGPoint=dd}{CGSize=dd}}40@0:8@16@24@32",NO);
            if(class_getInstanceMethod(playerComponent,sel_registerName("horizontalVideoAvoidanceFrameFromDefaultFrame:model:")))
                HGAHook(playerComponent,sel_registerName("horizontalVideoAvoidanceFrameFromDefaultFrame:model:"),
                    "{CGRect={CGPoint=dd}{CGSize=dd}}56@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16@48",NO);
        }
        static IMP originalTransitionLayout, originalTransitionLayoutSubviews;
        Class transitionViewCls=objc_lookUpClass("FQVTransitionView");
        if([transitionViewCls isSubclassOfClass:UIView.class] && !originalTransitionLayout) {
            SEL layoutSel=sel_registerName("layout");
            IMP layoutHook=imp_implementationWithBlock(^(UIView *transition) {
                ((void (*)(id,SEL))originalTransitionLayout)(transition,layoutSel);
                if(NSThread.isMainThread)HGAMaintainTransitionBubbleArrow(transition);
            });
            originalTransitionLayout=HGInstallVerifiedHook(transitionViewCls,layoutSel,"v16@0:8",layoutHook,@"appearance");
            if(!originalTransitionLayout)imp_removeBlock(layoutHook);
        }
        if([transitionViewCls isSubclassOfClass:UIView.class] && !originalTransitionLayoutSubviews &&
           class_getInstanceMethod(transitionViewCls,@selector(layoutSubviews))) {
            IMP subLayoutHook=imp_implementationWithBlock(^(UIView *transition) {
                ((void (*)(id,SEL))originalTransitionLayoutSubviews)(transition,@selector(layoutSubviews));
                if(NSThread.isMainThread)HGAMaintainTransitionBubbleArrow(transition);
            });
            originalTransitionLayoutSubviews=HGInstallVerifiedHook(transitionViewCls,@selector(layoutSubviews),"v16@0:8",subLayoutHook,@"appearance");
            if(!originalTransitionLayoutSubviews)imp_removeBlock(subLayoutHook);
        }
        Class resolutionItem=objc_lookUpClass("FQVPlayerEngineDataResolutionItem");
        if(playerComponent && resolutionItem) {
            HGAHook(resolutionItem,sel_registerName("finalResolutionTypeWithSupportResolutions:videoModel:"),"Q32@0:8@16@24",NO);
            HGAHook(playerComponent,sel_registerName("resolutionItemWithModel:"),"@24@0:8@16",NO);
        }
        Class controlComponent=objc_lookUpClass("FQVShortVideoListVCControlViewComponent");
        if(controlComponent) {
            SEL tap=sel_registerName("controlView:singleTapPlay:model:");
            HGAHook(controlComponent,tap,"v36@0:8@16B24@28",NO);
            HGACleanTapInstalled=HGAHooks[@"FQVShortVideoListVCControlViewComponent/controlView:singleTapPlay:model:"]!=nil;
        }
        static IMP originalShouldShowProgressPreview;
        Class listUIConfig=objc_lookUpClass("FQVShortVideoListUIConfig");
        if(listUIConfig && !originalShouldShowProgressPreview) {
            SEL previewSel=sel_registerName("shouldShowProgressPreviewImage");
            IMP previewHook=imp_implementationWithBlock(^BOOL(id cfg) {
                BOOL native=((BOOL (*)(id,SEL))originalShouldShowProgressPreview)(cfg,previewSel);
                return native || HGAppearanceEnabled();
            });
            originalShouldShowProgressPreview=HGInstallVerifiedHook(listUIConfig,previewSel,"B16@0:8",previewHook,@"appearance");
            if(!originalShouldShowProgressPreview)imp_removeBlock(previewHook);
        }
        HGAInstallMessageDotHooks();
        HGAInstallMineShortcutHooks();
        HGAInstallMineOffscreenQuiescence();
        HGAInstallFinderShortcutHook();
        HGAInstallHomeEpisodeSwipeGate();
        HGAInstallLandscapeEpisodeRoute();
        HGAInstallNativeShareRoute();
        Class screenshot=objc_lookUpClass("SSUGShareScreenshotProcessor");
        if(screenshot)HGAHook(screenshot,sel_registerName("canShareWithGlobalState"),"B16@0:8",NO);
        Class capture=objc_lookUpClass("SSUGCleanScreenshotHelper");
        if(capture)HGAHook(capture,sel_registerName("isCleanScreenshotShareEnabled"),"B16@0:8",NO);
        Class shopping=objc_lookUpClass("SSBizVideoScanShoppingService");
        if(shopping)HGAHook(shopping,sel_registerName("enableVideoScreenshotShare"),"B16@0:8",NO);
        HGAInstallRightHitArea();
        Class commentTop=objc_lookUpClass("FQCShortVideoCommentTopSectionPlugin");
        if(commentTop)HGAHook(commentTop,sel_registerName("shouldShowRankActivity"),"B16@0:8",NO);
        Class commentList=objc_lookUpClass("FQCShortVideoCommentListViewModel");
        if(commentList)HGAHook(commentList,sel_registerName("titleModels"),"@16@0:8",NO);
        Class commentRail=objc_lookUpClass("SSShortVideoRightInteractionCommentViewManager");
        if(commentRail) {
            HGAHook(commentRail,sel_registerName("updateModelWithVideoDataModel:"),"v24@0:8@16",NO);
            HGAHook(commentRail,sel_registerName("updateCommentData"),"v16@0:8",NO);
            HGAHook(commentRail,sel_registerName("updateCommentDataByCommonRequest"),"v16@0:8",NO);
        }
        Class commentButton=objc_lookUpClass("SSShortVideoRightInteractionCommentView");
        if(commentButton)
            HGAHook(commentButton,sel_registerName("updateCommentLabelWithCount:"),"v24@0:8q16",NO);
        Class commentPanel=objc_lookUpClass("FQCShortVideoCommentPanelViewController");
        if (class_getInstanceMethod(commentPanel,sel_registerName("setupTabItems")))
            HGAHook(commentPanel,sel_registerName("setupTabItems"),"v16@0:8",YES);
        HGAInstallCommentMovement();
        static NSMutableDictionary<NSString *,NSValue *> *originalMetalFrames;
        if (!originalMetalFrames) originalMetalFrames=[NSMutableDictionary dictionary];
        for (NSString *metalName in @[@"TTMetalView",@"TTMetalViewNew",@"TTMetalViewVP"]) {
            Class metal=objc_lookUpClass(metalName.UTF8String);
            if (![metal isSubclassOfClass:UIView.class]) continue;
            HGAHook(metal,@selector(layoutSubviews),"v16@0:8",NO);
            // The player can attach first, then set its aspect-fill frame without
            // another feed layout. Re-evaluate only the feed owning that surface.
            if (originalMetalFrames[metalName]) continue;
            Method frameM=class_getInstanceMethod(metal,@selector(setFrame:));
            __block IMP originalMetalFrame=frameM ? method_getImplementation(frameM) : NULL;
            IMP update=imp_implementationWithBlock(^(UIView *surface,CGRect frame) {
                CGRect previous=surface.frame;
                CGRect target=frame;
                if(!HGAPadViewIsInPiP(surface)) {
                    BOOL keepSplitFull=HGAPadKeepFullscreenOnLandscapeSplit(HGAPlayerCanvas(surface.superview),NULL);
                    if((frame.size.width>=300 || (keepSplitFull && frame.size.width>=120)) &&
                       !surface.layer.mask && CGAffineTransformIsIdentity(surface.transform) &&
                       HGAPadRendererHasOnlyMetalSubviews(surface.superview) &&
                       (keepSplitFull || surface.superview.bounds.size.width>frame.size.width+1 || HGAPadLandscapeCenteringActive()))
                        target=HGAPadMetalPictureRect(surface.superview,frame);
                }
                BOOL isPlaceholder=NO;
                UIView *mPage=HGAPadEffectivePlayerPage(surface.superview,&isPlaceholder);
                UIWindow *mWin=surface.window;
                BOOL inRotation=(mWin && HGAPadWindowHasNativeRotation(mWin)) ||
                    (!isPlaceholder && HGAPadNativeListRotation(HGAOwner(mPage)));
                BOOL disableAnim=!inRotation && (!CGRectEqualToRect(target,frame) ||
                    HGAPadShouldDisableFrameAnimation(surface,previous,target));
                if(disableAnim) {
                    [UIView performWithoutAnimation:^{
                        [CATransaction begin];[CATransaction setDisableActions:YES];
                        HGAStripLayerGeometryAnimations(surface.layer);
                        ((void (*)(id,SEL,CGRect))originalMetalFrame)(surface,@selector(setFrame:),target);
                        HGAStripLayerGeometryAnimations(surface.layer);
                        [CATransaction commit];
                    }];
                } else {
                    ((void (*)(id,SEL,CGRect))originalMetalFrame)(surface,@selector(setFrame:),target);
                }
                if (surface.window && !CGRectEqualToRect(previous,surface.frame) &&
                    [surface.superview isKindOfClass:objc_lookUpClass("TTPlayerView")]) {
                    if (!HGAppearancePlayerIsTransferring(surface.superview) && !HGAApplying)
                        HGAApplyFullScreen(surface.superview);
                    HGRefreshVideoBackdropForPlayer(surface.superview);
                }
            });
            IMP installed=HGInstallVerifiedHook(metal,@selector(setFrame:),"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16",update,@"appearance");
            if (installed) {
                originalMetalFrame=installed;
                originalMetalFrames[metalName]=[NSValue valueWithPointer:installed];
            } else {
                imp_removeBlock(update);
            }
        }
        NSUInteger found=0;
        NSMutableOrderedSet *classes=[NSMutableOrderedSet orderedSetWithArray:HGAViewRoles().allKeys];
        [classes addObjectsFromArray:HGACommentSurfaces()];
        [classes addObjectsFromArray:HGACommentRows()];
        [classes addObjectsFromArray:HGAPageChromeViews()];
        [classes addObjectsFromArray:HGAActionPanelSurfaces()];
        [classes addObjectsFromArray:HGABottomControlClasses()];
        [classes addObjectsFromArray:HGAPlayerControlClasses()];
        [classes addObjectsFromArray:HGACleanControlClasses()];
        [classes addObjectsFromArray:HGAAutomaticCleanControlClasses()];
        [classes addObjectsFromArray:HGALandscapeChromeClasses()];
        [classes addObject:@"FQVTransitionPlayerTopContentView"];
        [classes addObject:@"FQVShortVideoVPlayerSingleSeriesControlView"];
        [classes addObject:@"FQVShortVideoBaseInfoView"];
        [classes addObjectsFromArray:@[@"SSShortVideoSingleSeriesInfoLeftContainerView",@"SSShortVideoOutterSeriesLeftContainerView"]];
        [classes addObjectsFromArray:@[@"SSShortVideoDistributionContentView",@"SSShortVideoDistributionContentBaseView",@"SSShortVideoBottomDistributionTextView",@"SSShortVideoRecommendPeopleCardView"]];
        [classes addObjectsFromArray:@[@"FQVShortVideoPlayerCellView",@"FQVPlayer",@"TTPlayerView",@"FQVCollectionView",@"SSTabBar",@"FQVShortVideoBaseInsertView",@"FQVShortVideoGradientLayerView"]];
        for (NSString *name in classes) {
            Class cls=NSClassFromString(name);
            if (![cls isSubclassOfClass:UIView.class]) {
                HGRecordCapability([@"appearance.adapter." stringByAppendingString:name],
                    @{ @"module":@"appearance",@"state":@"missing-class",@"class":name });
                continue;
            }
            found++;
            HGAHook(cls,@selector(layoutSubviews),"v16@0:8",NO);
            HGAHook(cls,@selector(didMoveToWindow),"v16@0:8",NO);
            if([name isEqual:@"SSShortVideoRcmdReasonView"] || [name isEqual:@"SSShortVideoRcmdReasonTag"]) {
                BOOL tag=[name isEqual:@"SSShortVideoRcmdReasonTag"];
                HGAHook(cls,sel_registerName(tag?"updateAppearance":"modelDidUpdate"),"v16@0:8",NO);
                HGAHook(cls,@selector(traitCollectionDidChange:),"v24@0:8@16",NO);
                if(tag)HGAHook(cls,sel_registerName("onDarkModeChange:"),"v20@0:8B16",NO);
            }
            if([name isEqual:@"FQCShortVideoBottomToolBar"]) {
                if(class_getInstanceMethod(cls,sel_registerName("configThemeWithDarkMode:")))
                    HGAHook(cls,sel_registerName("configThemeWithDarkMode:"),"v20@0:8B16",NO);
                if(class_getInstanceMethod(cls,sel_registerName("setup:")))
                    HGAHook(cls,sel_registerName("setup:"),"v24@0:8@16",NO);
            }
            if([name isEqual:@"FQCShortVideoNewEditorView"]) {
                for(NSString *selName in @[@"setIsShowEmoticonBoard:",@"setIsShowKeyboard:",@"setIsCurrentShowSelectImageView:"]) {
                    SEL sel=NSSelectorFromString(selName);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v20@0:8B16",NO);
                }
                for(NSString *voidSel in @[@"show",@"showKeyboard",@"setupLayout",@"updateLayout",@"resetInputView",@"resetContentViewPosition",
                                           @"updateSubViews",@"updateSubviews",@"updateUI",@"refreshUI",
                                           @"refreshLayout",@"updateInputViewLayout",@"updateInputHeight",
                                           @"adjustInputViewHeight"]) {
                    SEL sel=NSSelectorFromString(voidSel);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v16@0:8",NO);
                }
                for(NSString *noteSel in @[@"keyboardWillShow:",@"keyboardDidShow:",
                                           @"keyboardWillChangeFrame:",@"keyboardDidChangeFrame:",
                                           @"keyboardWillHide:",@"keyboardDidHide:",
                                           @"textViewDidBeginEditing:",@"textViewDidChange:",
                                           @"textViewDidEndEditing:",@"textViewDidChangeSelection:"]) {
                    SEL sel=NSSelectorFromString(noteSel);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v24@0:8@16",NO);
                }
                HGACommentEditorNativeHit=(void *)HGInstallVerifiedHook(cls,@selector(hitTest:withEvent:),
                    "@40@0:8{CGPoint=dd}16@32",(IMP)HGACommentEditorHit,@"appearance");
            }
            if([name isEqual:@"FQCShortVideoCommentSectionFooterView"]) {
                HGAHook(cls,sel_registerName("setupTheme"),"v16@0:8",NO);
                HGAHook(cls,sel_registerName("setModel:animation:"),"v28@0:8@16B24",NO);
            }
            if([name isEqual:@"FQCShortVideoCommentCommonCell"] || [name isEqual:@"FQCShortVideoCommentCell"] ||
               [name isEqual:@"FQCShortVideoCommentReplyCell"] || [name isEqual:@"FQCShortVideoCommentSeriesIntroCell"]) {
                if(class_getInstanceMethod(cls,sel_registerName("configTheme:")))
                    HGAHook(cls,sel_registerName("configTheme:"),"v20@0:8B16",NO);
                if(class_getInstanceMethod(cls,sel_registerName("setModel:")))
                    HGAHook(cls,sel_registerName("setModel:"),"v24@0:8@16",NO);
                if([name isEqual:@"FQCShortVideoCommentSeriesIntroCell"] &&
                   class_getInstanceMethod(cls,sel_registerName("refreshContentLabel")))
                    HGAHook(cls,sel_registerName("refreshContentLabel"),"v16@0:8",NO);
            }
            if([name isEqual:@"FQCShortVideoCommentTitleView"]) {
                if(class_getInstanceMethod(cls,sel_registerName("updateWithModels:")))
                    HGAHook(cls,sel_registerName("updateWithModels:"),"v24@0:8@16",NO);
            }
            if([name isEqual:@"SSShortVideoDistributionContentView"] || [name isEqual:@"SSShortVideoDistributionContentBaseView"]) {
                if(class_getInstanceMethod(cls,sel_registerName("renderWithModel:")))
                    HGAHook(cls,sel_registerName("renderWithModel:"),"v24@0:8@16",NO);
            }
            if([name isEqual:@"SSShortVideoDistributionContentView"])
                HGAHook(cls,sel_registerName("adjustCenterStackView"),"v16@0:8",NO);
            if([name isEqual:@"SSShortVideoBottomDistributionTextView"])
                HGAHook(cls,sel_registerName("updateTitleWithTextArray:"),"v24@0:8@16",NO);
            if([name isEqual:@"FQCShortVideoCommentReplyCell"])
                HGAHook(cls,sel_registerName("setModel:"),"v24@0:8@16",NO);
            if([name isEqual:@"FQVShortVideoEpisodesNumberView"])
                HGAHook(cls,sel_registerName("refreshGradientLayerColor"),"v16@0:8",NO);
            if([name isEqual:@"FQVShortVideoEpisodesNumberCell"])
                HGAHook(cls,@selector(setSelected:),"v20@0:8B16",NO);
            if([name isEqual:@"FQVShortVideoSettingsSwitchOptionCell"] || [name isEqual:@"FQVShortVideoSettingsOptionCell"]) {
                if(class_getInstanceMethod(cls,sel_registerName("updateHighlightForIndexPath:")))
                    HGAHook(cls,sel_registerName("updateHighlightForIndexPath:"),"v24@0:8@16",NO);
                if(class_getInstanceMethod(cls,sel_registerName("updateHighlightForCurrentDragPosition")))
                    HGAHook(cls,sel_registerName("updateHighlightForCurrentDragPosition"),"v16@0:8",NO);
                if(class_getInstanceMethod(cls,sel_registerName("layoutOptionSlider")))
                    HGAHook(cls,sel_registerName("layoutOptionSlider"),"v16@0:8",NO);
                if(class_getInstanceMethod(cls,sel_registerName("updateSettingsControlAppearance")))
                    HGAHook(cls,sel_registerName("updateSettingsControlAppearance"),"v16@0:8",NO);
            }
            if([name isEqual:@"FQVShortVideoLandscapeNavBar"])
                HGAHook(cls,sel_registerName("refreshLayout"),"v16@0:8",NO);
            if([name isEqual:@"FQVShortVideoPlayerLandscapeBaseInfoView"])
                HGAHook(cls,sel_registerName("setVideoDataModel:"),"v24@0:8@16",NO);
            if([name isEqual:@"FQVShortVideoPlayerLandscapeBaseControlView"]) {
                HGALandscapeNativeHit=(void *)HGInstallVerifiedHook(cls,@selector(hitTest:withEvent:),
                    "@40@0:8{CGPoint=dd}16@32",(IMP)HGALandscapeHit,@"appearance");
                HGAHook(cls,sel_registerName("updateScreenLockButtonStyle"),"v16@0:8",NO);
                HGAHook(cls,sel_registerName("showControlWithoutScreenLock"),"v16@0:8",NO);
                HGAHook(cls,sel_registerName("showControlWithoutAnimation"),"v16@0:8",NO);
            }
            if([name isEqual:@"FQVShortVideoVPlayerControlView"]) {
                if(class_getInstanceMethod(cls,sel_registerName("setIsCleanMode:")))
                    HGAHook(cls,sel_registerName("setIsCleanMode:"),"v20@0:8B16",NO);
                HGAHook(cls,sel_registerName("setPlayerViewFrame:"),"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16",NO);
                HGAHook(cls,sel_registerName("handleOutterFeedClipBounds:"),"v20@0:8B16",NO);
                HGAHook(cls,sel_registerName("setIsDragingProgress:"),"v20@0:8B16",NO);
                for(NSString *phase in @[@"beginFastPlay",@"endFastPlay",@"cancelFastPlay"]) {
                    SEL phaseSelector=NSSelectorFromString(phase);
                    if(class_getInstanceMethod(cls,phaseSelector))HGAHook(cls,phaseSelector,"v16@0:8",NO);
                }
                if(class_getInstanceMethod(cls,sel_registerName("playerPlaybackStateDidChanged:")))
                    HGAHook(cls,sel_registerName("playerPlaybackStateDidChanged:"),"v24@0:8q16",NO);
                if(class_getInstanceMethod(cls,sel_registerName("resetBottomGradientViewHiddenStatus")))
                    HGAHook(cls,sel_registerName("resetBottomGradientViewHiddenStatus"),"v16@0:8",NO);
            }
            if([name isEqual:@"FQVShortVideoProgressView"] && class_getInstanceMethod(cls,sel_registerName("updateProgressViewWithActivatedState:")))
                HGAHook(cls,sel_registerName("updateProgressViewWithActivatedState:"),"v24@0:8Q16",NO);
            if([name isEqual:@"FQVShortVideoVPlayerOutterMultiSeriesControlView"] ||
                [name isEqual:@"FQVShortVideoDerivativeVideoControlView"] ||
                [name isEqual:@"FQVShortVideoVPlayerSingleSeriesControlView"]) {
                if(class_getInstanceMethod(cls,sel_registerName("playerPlaybackStateDidChanged:")))
                    HGAHook(cls,sel_registerName("playerPlaybackStateDidChanged:"),"v24@0:8q16",NO);
            }
            if([name isEqual:@"FQVShortVideoVPlayerOutterMultiSeriesControlView"] ||
                [name isEqual:@"FQVShortVideoVPlayerSingleSeriesControlView"]) {
                if(class_getInstanceMethod(cls,sel_registerName("setVideoDataModel:")))
                    HGAHook(cls,sel_registerName("setVideoDataModel:"),"v24@0:8@16",NO);
            }
            if([name isEqual:@"FQVShortVideoBaseLeftContainerView"] ||
               [name isEqual:@"SSShortVideoSingleSeriesInfoLeftContainerView"] ||
               [name isEqual:@"SSShortVideoOutterSeriesLeftContainerView"] ||
               [name isEqual:@"FQVShortVideoBaseInfoView"]) {
                HGAHook(cls,@selector(didAddSubview:),"v24@0:8@16",NO);
                for(NSString *objSel in @[@"setVideoDataModel:",@"setModel:",@"refreshUIWithModel:"]) {
                    SEL sel=NSSelectorFromString(objSel);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v24@0:8@16",NO);
                }
                for(NSString *voidSel in @[@"refreshSubviews",@"refreshUI",@"updateUI"]) {
                    SEL sel=NSSelectorFromString(voidSel);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v16@0:8",NO);
                }
            }
            if([name isEqual:@"FQVShortVideoGradientLayerView"]) {
                HGAHook(cls,@selector(setHidden:),"v20@0:8B16",NO);
                HGAHook(cls,@selector(setAlpha:),"v24@0:8d16",NO);
            }
            if([name isEqual:@"SSShortVideoTagListBottomInsertView"])
                HGAHook(cls,sel_registerName("relayout"),"v16@0:8",NO);
            if([name isEqual:@"SSShortVideoTagListBottomInsertView"] || [name isEqual:@"SSShortVideoSingleBottomInsertView"] ||
                [name isEqual:@"SSShortVideoBottomInsertView"] || [name isEqual:@"FQVShortVideoPlayerBottomView"]) {
                if(class_getInstanceMethod(cls,sel_registerName("setVideoDataModel:")))
                    HGAHook(cls,sel_registerName("setVideoDataModel:"),"v24@0:8@16",NO);
            }
            if([name isEqual:@"SSShortVideoBottomInsertView"]) {
                HGAHook(cls,sel_registerName("bottomContainerViewWidth"),"d16@0:8",NO);
                if(class_getInstanceMethod(cls,sel_registerName("updatePlayRate:")))
                    HGAHook(cls,sel_registerName("updatePlayRate:"),"v24@0:8d16",NO);
                if(class_getInstanceMethod(cls,sel_registerName("updateResolution:")))
                    HGAHook(cls,sel_registerName("updateResolution:"),"v24@0:8Q16",NO);
                for(NSString *boolSel in @[@"updateCleanMode:",@"updatePlayerZoomInModeIfNeed:"]) {
                    SEL sel=NSSelectorFromString(boolSel);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v20@0:8B16",NO);
                }
                for(NSString *voidSel in @[@"refreshPlayRateButtonIfNeed",@"updateCleanScreenViewLayout",
                                           @"updateAdaptiveSubViews",@"refreshLayoutForResizing"]) {
                    SEL sel=NSSelectorFromString(voidSel);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v16@0:8",NO);
                }
            }
            if([name isEqual:@"FQVShortVideoControlCleanSwitchView"])
                HGAHook(cls,sel_registerName("refreshLayout"),"v16@0:8",NO);
            if([name isEqual:@"FQVShortVideoVPlayerEpisodeInfoView"])
                HGAHook(cls,sel_registerName("refreshSubviews"),"v16@0:8",NO);
            if([name isEqual:@"SSShortVideoBottomDistributionView"])
                HGAHook(cls,sel_registerName("renderWithModel:"),"v24@0:8@16",NO);
            if([name isEqual:@"SSBookStoreEntranceView"] || [name isEqual:@"SSBookStoreKingKongBannerView"] ||
                [name isEqual:@"SSVideoDistributionGoldenPositionCell"])
                HGAHook(cls,sel_registerName("setModel:"),"v24@0:8@16",NO);
            if([name isEqual:@"SSVideoDistributionGoldenPositionCell"])
                HGAHook(cls,@selector(collectionView:willDisplayCell:forItemAtIndexPath:),"v40@0:8@16@24@32",NO);
            if([name isEqual:@"SSVideoDistributionGoldenPositionSubCell"]) {
                HGAHook(cls,sel_registerName("setData:styleConfig:"),"v32@0:8@16@24",NO);
                HGAHook(cls,sel_registerName("onDarkModeChange:"),"v20@0:8B16",NO);
            }
            if([name isEqual:@"SSShortVideoLandscapeBizInteractionView"])
                HGAHook(cls,sel_registerName("refreshUI"),"v16@0:8",NO);
            if([name isEqual:@"FQVShortVideoLandscapeBottomRightView"]) {
                HGAHook(cls,sel_registerName("updatePlayRateBtnTextWithString:"),"v24@0:8@16",NO);
                HGAHook(cls,sel_registerName("updateResolutionBtnTextWithString:"),"v24@0:8@16",NO);
            }
            if([name isEqual:@"SSHGBookStoreCategoryTitleCell"] ||
                ([name isEqual:@"FQRJXCategoryTitleCell"] && class_getInstanceMethod(cls,sel_registerName("reloadData:"))))
                HGAHook(cls,sel_registerName("reloadData:"),"v24@0:8@16",NO);
            if([name isEqual:@"SSHGBookStoreCategoryTitleView"]) {
                HGAHook(cls,sel_registerName("refreshState"),"v16@0:8",NO);
                HGAHook(cls,sel_registerName("refreshSelectedCellModel:unselectedCellModel:"),"v32@0:8@16@24",NO);
            }
            if([name isEqual:@"SSVideoSeriesFeedHeaderView"]) {
                HGAHook(cls,sel_registerName("setupSideBarViewIfNeeded"),"v16@0:8",NO);
                HGAHook(cls,sel_registerName("relayoutHeaderWithSearchBar"),"v16@0:8",NO);
                HGAHook(cls,sel_registerName("tryShowSearchIconWithInteract:ratio:toShowSearchIcon:animated:"),"v36@0:8B16d20B28B32",NO);
                HGAHook(cls,sel_registerName("applySearchIconVisible:tabContainerTop:"),"v28@0:8B16d20",NO);
                HGAHook(cls,sel_registerName("finishSearchIconVisibilityTransition:"),"v20@0:8B16",NO);
            }
            if([name isEqual:@"SSShortVideoEpisodesViewItemCell"] || [name isEqual:@"FQVShortVideoSettingsOptionView"])
                HGAHook(cls,sel_registerName("setIsSelected:"),"v20@0:8B16",NO);
            if([name isEqual:@"FQVShortVideoSettingsSwitchOptionView"])
                HGAHook(cls,sel_registerName("setOptionSelected:"),"v20@0:8B16",NO);
            if([name isEqual:@"FQVShortVideoSettingsCell"]) {
                HGAHook(cls,sel_registerName("refreshUIWhenApplayNewStyle"),"v16@0:8",NO);
                if(class_getInstanceMethod(cls,sel_registerName("setItem:")))
                    HGAHook(cls,sel_registerName("setItem:"),"v24@0:8@16",NO);
            }
            if([name isEqual:@"SSShortVideoDefaultPlayRateEntranceView"] &&
               class_getInstanceMethod(cls,sel_registerName("configureAppearanceWithLandscapeStyleEnabled:")))
                HGAHook(cls,sel_registerName("configureAppearanceWithLandscapeStyleEnabled:"),"v20@0:8B16",NO);
            if([name isEqual:@"FQVShortVideoSelectViewControllerCell"]) {
                if(class_getInstanceMethod(cls,sel_registerName("setSelect:")))
                    HGAHook(cls,sel_registerName("setSelect:"),"v20@0:8B16",NO);
                if(class_getInstanceMethod(cls,sel_registerName("adaptiveSubViews")))
                    HGAHook(cls,sel_registerName("adaptiveSubViews"),"v16@0:8",NO);
            }
            if([name isEqual:@"SSShortVideoEpisodePanelCollectView"])
                HGAHook(cls,sel_registerName("updateCollectStatus:collectText:"),"v28@0:8B16@20",NO);
            if([name isEqual:@"TTPlayerView"]) {
                HGAHook(cls,@selector(didAddSubview:),"v24@0:8@16",NO);
                static IMP originalRendererFrame;
                if (!originalRendererFrame) {
                    IMP update=imp_implementationWithBlock(^(UIView *renderer,CGRect frame) {
                        CGRect previous=renderer.frame;
                        CGRect target=HGAPadViewIsInPiP(renderer) ? frame :
                            (renderer.window ? HGAPadFeedPlayerRect(renderer,frame) :
                                ([renderer.superview isKindOfClass:objc_lookUpClass("FQVPlayer")] ?
                                    HGAPadDetachedLandscapePlayerFrame(renderer.superview,frame) : frame));
                        BOOL isPlaceholder=NO;
                        UIView *rPage=HGAPadEffectivePlayerPage(renderer,&isPlaceholder);
                        UIWindow *rWin=renderer.window;
                        BOOL inRotation=(rWin && HGAPadWindowHasNativeRotation(rWin)) ||
                            (!isPlaceholder && HGAPadNativeListRotation(HGAOwner(rPage)));
                        BOOL disableAnim=!inRotation && (!CGRectEqualToRect(target,frame) ||
                            HGAPadShouldDisableFrameAnimation(renderer,previous,target));
                        if(disableAnim) {
                            [UIView performWithoutAnimation:^{
                                [CATransaction begin];[CATransaction setDisableActions:YES];
                                HGAStripLayerGeometryAnimations(renderer.layer);
                                ((void (*)(id,SEL,CGRect))originalRendererFrame)(renderer,@selector(setFrame:),target);
                                HGAStripLayerGeometryAnimations(renderer.layer);
                                [CATransaction commit];
                            }];
                        } else {
                            ((void (*)(id,SEL,CGRect))originalRendererFrame)(renderer,@selector(setFrame:),target);
                        }
                        if (renderer.window && !inRotation && !HGAppearancePlayerIsTransferring(renderer) &&
                            renderer.window.bounds.size.width < renderer.window.bounds.size.height) {
                            HGAPadObserveSettledPortraitPlayerFrame(renderer, renderer.frame);
                        }
                        if (renderer.window && !CGRectEqualToRect(previous,renderer.frame) &&
                            !HGAppearancePlayerIsTransferring(renderer) && !HGAApplying)
                            HGRefreshVideoBackdropForPlayer(renderer);
                    });
                    originalRendererFrame=HGInstallVerifiedHook(cls,@selector(setFrame:),"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16",update,@"appearance");
                    if (!originalRendererFrame) imp_removeBlock(update);
                }
            }
            if([name isEqual:@"FQVPlayer"]) {
                HGAHook(cls,@selector(willMoveToSuperview:),"v24@0:8@16",NO);
                HGAHook(cls,@selector(didMoveToSuperview),"v16@0:8",NO);
                static IMP originalMediaFrame;
                if (!originalMediaFrame) {
                    IMP update=imp_implementationWithBlock(^(UIView *media,CGRect frame) {
                        CGRect previous=media.frame;
                        CGRect target=frame;
                        if(HGAPadViewIsInPiP(media)) {
                            ((void (*)(id,SEL,CGRect))originalMediaFrame)(media,@selector(setFrame:),frame);
                            return;
                        }
                        UIView *canvas=HGAPlayerCanvas(media);
                        UIViewController *canvasOwner=HGAOwner(canvas);
                        CGFloat splitW=0;
                        if(canvas && media.window && HGAPadKeepFullscreenOnLandscapeSplit(canvas,&splitW)) {
                            CGFloat winW=media.window.bounds.size.width;
                            if(fabs(frame.origin.x)<=2.0 && fabs(frame.origin.y)<=2.0 &&
                               frame.size.width>=winW*0.45 && frame.size.width<winW-2.0 &&
                               frame.size.height>=CGRectGetHeight(canvas.bounds)-160.0) {
                                if(!objc_getAssociatedObject(media,&HGAPadSplitSavedFrameKey))
                                    objc_setAssociatedObject(media,&HGAPadSplitSavedFrameKey,[NSValue valueWithCGRect:frame],
                                        OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                                target=CGRectMake(0,0,winW,frame.size.height);
                            }
                        } else if(canvas && media.window && HGAPadOwnerInTabController(canvasOwner) &&
                                  !HGAPadSplitSecondaryInController(canvasOwner,NULL)) {
                            CGSize ws=media.window.bounds.size;
                            CGRect cvBounds=canvas.bounds;
                            CGFloat cvW=CGRectGetWidth(cvBounds),cvH=CGRectGetHeight(cvBounds);
                            if(MIN(ws.width,ws.height)>=600.0 && fabs(ws.width-ws.height)>2.0 &&
                               cvW>=600.0 && cvH>=500.0 && (cvW>cvH)==(ws.width>ws.height) &&
                               fabs(cvW-ws.width)<=2.0 && ws.height-cvH>2.0 && ws.height-cvH<=160.0 &&
                               fabs(frame.origin.x)<=1.0 && fabs(frame.origin.y)<=1.0 &&
                               fabs(frame.size.width-ws.width)<=2.0 && fabs(frame.size.height-ws.height)<=2.0) {
                                target=CGRectMake(0,0,cvW,cvH);
                            }
                        } else if(!canvas && CGRectIsEmpty(frame) && !media.translatesAutoresizingMaskIntoConstraints) {
                            UIView *placeholder=HGPlayerPlaceholderPage(media);
                            if(placeholder && CGRectGetWidth(placeholder.bounds)>=500.0 &&
                               CGRectGetHeight(placeholder.bounds)>=500.0 &&
                               !HGAPadSuperviewHasConstraintsForView(placeholder,media)) {
                                target=placeholder.bounds;
                            }
                        }
                        BOOL inRotation=(media.window && HGAPadWindowHasNativeRotation(media.window)) ||
                            HGAPadNativeListRotation(canvasOwner);
                        BOOL disableAnim=!inRotation && (!CGRectEqualToRect(target,frame) ||
                            HGAPadShouldDisableFrameAnimation(media,previous,target));
                        if(disableAnim) {
                            [UIView performWithoutAnimation:^{
                                [CATransaction begin];[CATransaction setDisableActions:YES];
                                HGAStripLayerGeometryAnimations(media.layer);
                                ((void (*)(id,SEL,CGRect))originalMediaFrame)(media,@selector(setFrame:),target);
                                HGAStripLayerGeometryAnimations(media.layer);
                                [CATransaction commit];
                            }];
                        } else {
                            ((void (*)(id,SEL,CGRect))originalMediaFrame)(media,@selector(setFrame:),target);
                        }
                    });
                    originalMediaFrame=HGInstallVerifiedHook(cls,@selector(setFrame:),"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16",update,@"appearance");
                    if (!originalMediaFrame) imp_removeBlock(update);
                }
                for(NSString *selName in @[@"rebindVideoEnginePlayerView",@"updatePlayerLayout",@"refreshPlayerViewLayout"]) {
                    SEL sel=NSSelectorFromString(selName);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v16@0:8",NO);
                }
                if(class_getInstanceMethod(cls,sel_registerName("videoEngineReadyToDisPlay:")))
                    HGAHook(cls,sel_registerName("videoEngineReadyToDisPlay:"),"v24@0:8@16",NO);
            }
            if([name isEqual:@"TTPlayerView"] || [name isEqual:@"FQVShortVideoPlayerCellView"]) {
                HGAHook(cls,@selector(willMoveToSuperview:),"v24@0:8@16",NO);
                HGAHook(cls,@selector(willMoveToWindow:),"v24@0:8@16",NO);
                HGAHook(cls,@selector(didMoveToSuperview),"v16@0:8",NO);
            }
            if([name isEqual:@"FQVPlayer"]) {
                for(NSString *key in @[@"playerViewFrame",@"containerViewFrame"])
                    HGAHook(cls,NSSelectorFromString(key),"{CGRect={CGPoint=dd}{CGSize=dd}}16@0:8",NO);
                static NSMutableDictionary<NSString *,NSValue *> *originalPlayerFrameSetters;
                if(!originalPlayerFrameSetters)originalPlayerFrameSetters=[NSMutableDictionary dictionary];
                for(NSString *setterName in @[@"setPlayerViewFrame:",@"setContainerViewFrame:"]) {
                    SEL setterSel=NSSelectorFromString(setterName);
                    Method setterM=class_getInstanceMethod(cls,setterSel);
                    if(originalPlayerFrameSetters[setterName] || !setterM)continue;
                    __block IMP originalSetter=method_getImplementation(setterM);
                    IMP update=imp_implementationWithBlock(^(UIView *media,CGRect frame) {
                        CGRect target=HGAPadViewIsInPiP(media) ? frame :
                            (media.window ? HGAPadFeedPlayerRect(media,frame) :
                                HGAPadDetachedLandscapePlayerFrame(media,frame));
                        BOOL isPlaceholder=NO;
                        UIView *page=HGAPadEffectivePlayerPage(media,&isPlaceholder);
                        UIWindow *win=media.window;
                        BOOL inRotation=(win && HGAPadWindowHasNativeRotation(win)) ||
                            (!isPlaceholder && HGAPadNativeListRotation(HGAOwner(page)));
                        if(!inRotation && !CGRectEqualToRect(target,frame)) {
                            [UIView performWithoutAnimation:^{
                                [CATransaction begin];[CATransaction setDisableActions:YES];
                                ((void(*)(id,SEL,CGRect))originalSetter)(media,setterSel,target);
                                [CATransaction commit];
                            }];
                        } else {
                            ((void(*)(id,SEL,CGRect))originalSetter)(media,setterSel,target);
                        }
                    });
                    IMP installed=HGInstallVerifiedHook(cls,setterSel,"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16",update,@"appearance");
                    if(installed) {
                        originalSetter=installed;
                        originalPlayerFrameSetters[setterName]=[NSValue valueWithPointer:installed];
                    } else {
                        imp_removeBlock(update);
                    }
                }
            }
            if([name isEqual:@"FQVShortVideoPlayerCellView"]) {
                HGAHook(cls,sel_registerName("getPlayerViewFrame"),"{CGRect={CGPoint=dd}{CGSize=dd}}16@0:8",NO);
                HGAHook(cls,sel_registerName("refreshBgColor"),"v16@0:8",NO);
                HGAHook(cls,sel_registerName("refreshCoverImageView"),"v16@0:8",NO);
                if(class_getInstanceMethod(cls,sel_registerName("layoutVideoView")))
                    HGAHook(cls,sel_registerName("layoutVideoView"),"v16@0:8",NO);
                if(class_getInstanceMethod(cls,sel_registerName("refreshUIWithPlayViewFrame:")))
                    HGAHook(cls,sel_registerName("refreshUIWithPlayViewFrame:"),"v48@0:8{CGRect={CGPoint=dd}{CGSize=dd}}16",NO);
                for(NSString *selName in @[@"updatePlayerSuperViewLayout",@"refreshCellViewLayoutForResizing",@"resumeWhenViewWillAppear",@"modelWillDisplay",@"modelDidDisplay",@"handleSeriesCoverLoading"]) {
                    SEL sel=NSSelectorFromString(selName);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v16@0:8",NO);
                }
                for(NSString *selName in @[@"bindPlayer:",@"unbindPlayer:"]) {
                    SEL sel=NSSelectorFromString(selName);
                    if(class_getInstanceMethod(cls,sel))HGAHook(cls,sel,"v24@0:8@16",NO);
                }
                HGAHook(cls,sel_registerName("vPlayerReadyToDisPlay:"),"v24@0:8@16",NO);
                HGAHook(cls,sel_registerName("playWithType:"),"v24@0:8q16",NO);
                HGAHook(cls,sel_registerName("resumeWithType:"),"v24@0:8q16",NO);
                if(class_getInstanceMethod(cls,sel_registerName("pauseWhenPlayNext")))
                    HGAHook(cls,sel_registerName("pauseWhenPlayNext"),"v16@0:8",NO);
            }
            if([name isEqual:@"FQVShortVideoLoadingView"])
                HGAHook(cls,@selector(setHidden:),"v20@0:8B16",NO);
            if([name isEqual:@"FQCShortVideoDanmakuEntranceView"]) {
                HGAHook(cls,sel_registerName("refreshIcon"),"v16@0:8",NO);
                if(class_getInstanceMethod(cls,sel_registerName("updateStyleVisibility")))
                    HGAHook(cls,sel_registerName("updateStyleVisibility"),"v16@0:8",NO);
            }
            if([@[@"avatar",@"collect",@"comment",@"like",@"share"] containsObject:HGAViewRoles()[name] ?: @""]) {
                if(class_getInstanceMethod(cls,sel_registerName("refreshSubviews")))
                    HGAHook(cls,sel_registerName("refreshSubviews"),"v16@0:8",NO);
                if([name isEqual:@"SSShortVideoRightInteractionAvatarView"] && class_getInstanceMethod(cls,sel_registerName("resetFollowUI")))
                    HGAHook(cls,sel_registerName("resetFollowUI"),"v16@0:8",NO);
            }
            if([name isEqual:@"FQVShortVideoPlayerCellView"]) {
                for(NSString *selectorName in @[@"setModel:",@"resetToRecycle"]) {
                    SEL selector=NSSelectorFromString(selectorName);
                    if(class_getInstanceMethod(cls,selector))
                        HGAHook(cls,selector,[selectorName isEqual:@"setModel:"]?"v24@0:8@16":"v16@0:8",NO);
                }
            }
            if([HGAViewRoles()[name] isEqual:@"episodes"]) {
                HGAHook(cls,@selector(willMoveToSuperview:),"v24@0:8@16",NO);
                HGAHook(cls,@selector(didMoveToSuperview),"v16@0:8",NO);
                HGAHook(cls,@selector(didAddSubview:),"v24@0:8@16",NO);
                HGAHook(cls,@selector(setHidden:),"v20@0:8B16",NO);
            }
            if([name isEqual:@"FQVShortVideoBaseInsertView"]) {
                HGAHook(cls,@selector(didAddSubview:),"v24@0:8@16",NO);
                HGAHook(cls,@selector(setHidden:),"v20@0:8B16",NO);
            }
            if([name isEqual:@"FQVShortVideoBaseInsertView"] || [HGABottomControlClasses() containsObject:name] ||
                [name isEqual:@"FQVShortVideoProgressView"] ||
                [name isEqual:@"SSShortVideoDerivateInfoView"] || [name isEqual:@"SSShortVideoOutterSeriesInfoView"]) {
                HGAHook(cls,@selector(willMoveToSuperview:),"v24@0:8@16",NO);
                HGAHook(cls,@selector(didMoveToSuperview),"v16@0:8",NO);
            }
            if ([name hasPrefix:@"SSShortVideoRightInteraction"]) {
                if([name isEqual:@"SSShortVideoRightInteractionCollectView"] && class_getInstanceMethod(cls,sel_registerName("starBtnClicked")))
                    HGAHook(cls,sel_registerName("starBtnClicked"),"v16@0:8",NO);
                NSArray *names=@[@"setModel:",@"refreshUIWithModel:",@"refreshUIWithModel:animated:",@"setIsCollected:"];
                const char *types[]={"v24@0:8@16","v24@0:8@16","v28@0:8@16B24","v20@0:8B16"};
                for(NSUInteger i=0;i<names.count;i++) {
                    SEL sel=NSSelectorFromString(names[i]);
                    if (class_getInstanceMethod(cls,sel)) HGAHook(cls,sel,types[i],NO);
                }
            }
        }
        // These overrides update their trailing glyph or labels after the base cell's
        // refresh. Reapply only after the last native paint write.
        for(NSString *name in @[@"FQVShortVideoSettingsArrowCell",@"FQVShortVideoSettingsArrowWithInfoCell",
                                @"FQVShortVideoSettingsSwitchCell",@"FQVShortVideoSettingsSwitchOptionCell"]) {
            Class cls=NSClassFromString(name);
            if(!cls)continue;
            Class superCls=class_getSuperclass(cls);
            SEL refreshSel=sel_registerName("refreshUIWhenApplayNewStyle");
            Method refreshM=class_getInstanceMethod(cls,refreshSel);
            if(refreshM && (!superCls || refreshM!=class_getInstanceMethod(superCls,refreshSel)))
                HGAHook(cls,refreshSel,"v16@0:8",NO);
            SEL itemSel=sel_registerName("setItem:");
            Method itemM=class_getInstanceMethod(cls,itemSel);
            if(itemM && (!superCls || itemM!=class_getInstanceMethod(superCls,itemSel)))
                HGAHook(cls,itemSel,"v24@0:8@16",NO);
            SEL infoSel=sel_registerName("setInfoLabelText:");
            Method infoM=class_getInstanceMethod(cls,infoSel);
            if(infoM && (!superCls || infoM!=class_getInstanceMethod(superCls,infoSel)))
                HGAHook(cls,infoSel,"v24@0:8@16",NO);
        }
        Class scrollComponent=NSClassFromString(@"FQVShortVideoListVCScrollComponent");
        Class uiComponent=objc_lookUpClass("FQVShortVideoListVCUIComponent");
        Class leftContainer=objc_lookUpClass("SSShortVideoBaseLeftContainerView");
        if([leftContainer isSubclassOfClass:UIView.class])
            HGAHook(leftContainer,sel_registerName("refreshLeftContainerViewLayoutForResizing"),"v16@0:8",NO);
        if(uiComponent && !HGAPadOriginalVideoSize)
            HGAPadOriginalVideoSize=(void *)HGInstallVerifiedHook(uiComponent,sel_registerName("videoSize"),
                "{CGSize=dd}16@0:8",(IMP)HGAPadVideoSize,@"appearance");
        Class vcComponent=objc_lookUpClass("FQVShortVideoListVCViewControllerComponent");
        if(vcComponent && !HGAPadOriginalSetTransitioning)
            HGAPadOriginalSetTransitioning=(void *)HGInstallVerifiedHook(vcComponent,sel_registerName("setIsTransitioning:"),
                "v20@0:8B16",(IMP)HGAPadSetTransitioning,@"appearance");
        Class playerNavigation=NSClassFromString(@"FQVShortVideoListVCNavBarComponent");
        if(playerNavigation) {
            for(NSString *name in @[@"setupLayout:",@"updateNavgationBarRightViewWithRightItems:"])
                HGAHook(playerNavigation,NSSelectorFromString(name),"v24@0:8@16",NO);
            for(NSString *name in @[@"updateNavgationBarLeftView",@"updateNavgationBarRightView",@"uiAdaptModeDidChanged"])
                HGAHook(playerNavigation,NSSelectorFromString(name),"v16@0:8",NO);
        }
        Class categoryPager = objc_lookUpClass("FQRJXCategoryListContainerView");
        if ([categoryPager isSubclassOfClass:UIView.class]) {
            if (class_getInstanceMethod(categoryPager, @selector(scrollViewDidScroll:)))
                HGAHook(categoryPager,@selector(scrollViewDidScroll:),"v24@0:8@16",NO);
            HGAHook(categoryPager,@selector(scrollViewDidEndDecelerating:),"v24@0:8@16",NO);
            HGAHook(categoryPager,@selector(scrollViewDidEndDragging:willDecelerate:),"v28@0:8@16B24",NO);
            HGAHook(categoryPager,sel_registerName("listDidAppear:"),"v24@0:8q16",NO);
        }
        if(scrollComponent) {
            if(class_getInstanceMethod(scrollComponent,@selector(scrollViewWillBeginDragging:)))
                HGAHook(scrollComponent,@selector(scrollViewWillBeginDragging:),"v24@0:8@16",NO);
            HGAHook(scrollComponent,@selector(scrollViewDidScroll:),"v24@0:8@16",NO);
            HGAHook(scrollComponent,@selector(scrollViewDidEndDecelerating:),"v24@0:8@16",NO);
            HGAHook(scrollComponent,@selector(scrollViewDidEndScrollingAnimation:),"v24@0:8@16",NO);
            HGAHook(scrollComponent,@selector(scrollViewDidEndDragging:willDecelerate:),"v28@0:8@16B24",NO);
        }
        NSArray *controllers=[HGAPanelControllers().allKeys arrayByAddingObjectsFromArray:HGAFinderControllers()];
        controllers=[controllers arrayByAddingObjectsFromArray:@[@"SSMine737KMPViewController",@"SSMineWorksKMPSubViewController",@"SSKMPRankDetailPageViewController"]];
        for (NSString *name in controllers) {
            Class cls=NSClassFromString(name);
            if (![cls isSubclassOfClass:UIViewController.class]) continue;
            HGAHook(cls,@selector(viewDidLayoutSubviews),"v16@0:8",YES);
            NSString *panelKind=HGAPanelControllers()[name];
            if(panelKind) {
                HGAHook(cls,@selector(viewWillAppear:),"v20@0:8B16",YES);
                HGAHook(cls,@selector(viewDidAppear:),"v20@0:8B16",YES);
            }
            if([panelKind isEqual:@"episode-page"]) {
                HGAHook(cls,sel_registerName("onDarkModeChange:"),"v20@0:8B16",YES);
            }
            if([name isEqual:@"FQVShortVideoSelectViewController"]) {
                if(class_getInstanceMethod(cls,sel_registerName("updateDarkModeIfNeed")))
                    HGAHook(cls,sel_registerName("updateDarkModeIfNeed"),"v16@0:8",YES);
                if(class_getInstanceMethod(cls,sel_registerName("layoutAdaptiveSubViews")))
                    HGAHook(cls,sel_registerName("layoutAdaptiveSubViews"),"v16@0:8",YES);
            }
            if([HGAFinderControllers() containsObject:name]) {
                HGAHook(cls,@selector(viewWillAppear:),"v20@0:8B16",YES);
                HGAHook(cls,@selector(viewDidAppear:),"v20@0:8B16",YES);
                SEL traitChanged=sel_registerName("traitCollectionDidChange:");
                if(class_getInstanceMethod(cls,traitChanged))HGAHook(cls,traitChanged,"v24@0:8@16",YES);
                NSArray<NSString *> *updates=[name isEqual:@"FQTheaterViewController"] ?
                    @[@"relayoutHeader",@"setupNewSearchBarNew",@"refreshAISearchEntrance"] :
                    @[@"relayoutHeaderWithSearchBar",@"bookStoreSearchBarComponentNeedsRelayout"];
                for(NSString *update in updates) {
                    SEL selector=NSSelectorFromString(update);
                    if(class_getInstanceMethod(cls,selector))HGAHook(cls,selector,"v16@0:8",YES);
                }
            }
            if([name isEqual:@"SSMineWorksKMPSubViewController"]) {
                HGAHook(cls,@selector(viewDidAppear:),"v20@0:8B16",YES);
                for(NSString *callback in @[@"listWillAppear",@"handleFirstFrameRendered"]) {
                    SEL selector=NSSelectorFromString(callback);
                    if(class_getInstanceMethod(cls,selector))HGAHook(cls,selector,"v16@0:8",YES);
                }
            }
            if([name isEqual:@"SSKMPRankDetailPageViewController"])
                HGAHook(cls,@selector(viewDidAppear:),"v20@0:8B16",YES);
            if([name isEqual:@"SSMine737KMPViewController"]) {
                HGAHook(cls,@selector(viewWillAppear:),"v20@0:8B16",YES);
                HGAHook(cls,@selector(viewDidAppear:),"v20@0:8B16",YES);
                HGAHook(cls,@selector(viewDidDisappear:),"v20@0:8B16",YES);
            }
        }
        // The original navigation is still owned by the host controller.
        Class dockController=NSClassFromString(@"SSTabBarController");
        // Home normally delegates through the root navigation/tab controllers.
        // Full-screen presentation can instead select the playback controller.
        for (NSString *name in @[@"SSRootViewController",@"SSTabBarController",@"SSVideoSeriesFeedViewController",
                                 @"SSShortVideoDetailViewController",@"FQVShortVideoListViewController",
                                 @"FQVRotateFullScreenViewController"]) {
            Class owner=NSClassFromString(name);
            if (![owner isSubclassOfClass:UIViewController.class]) continue;
            HGAHook(owner,@selector(prefersStatusBarHidden),"B16@0:8",YES);
            HGAHook(owner,@selector(childViewControllerForStatusBarHidden),"@16@0:8",YES);
        }
        Class feedController=NSClassFromString(@"SSVideoSeriesFeedViewController");
        if([feedController isSubclassOfClass:UIViewController.class]) {
            HGAHook(feedController,@selector(viewWillAppear:),"v20@0:8B16",YES);
            HGAHook(feedController,@selector(viewDidAppear:),"v20@0:8B16",YES);
            HGAHook(feedController,@selector(viewDidLayoutSubviews),"v16@0:8",YES);
        }
        Class playbackController=NSClassFromString(@"FQVShortVideoListViewController");
        if([playbackController isSubclassOfClass:UIViewController.class]) {
            HGAHook(playbackController,@selector(viewWillAppear:),"v20@0:8B16",YES);
            HGAHook(playbackController,@selector(viewDidAppear:),"v20@0:8B16",YES);
            HGAHook(playbackController,@selector(viewWillDisappear:),"v20@0:8B16",YES);
            HGAHook(playbackController,@selector(viewDidDisappear:),"v20@0:8B16",YES);
            HGAHook(playbackController,@selector(viewDidLayoutSubviews),"v16@0:8",YES);
        }
        for (NSString *detailName in @[@"SSShortVideoDetailViewController",@"SSShortVideoAlbumDetailViewController"]) {
            Class detailController=NSClassFromString(detailName);
            if([detailController isSubclassOfClass:UIViewController.class]) {
                HGAHook(detailController,@selector(viewWillAppear:),"v20@0:8B16",YES);
                HGAHook(detailController,@selector(viewDidAppear:),"v20@0:8B16",YES);
                HGAHook(detailController,@selector(viewWillDisappear:),"v20@0:8B16",YES);
                HGAHook(detailController,@selector(viewDidDisappear:),"v20@0:8B16",YES);
                HGAHook(detailController,@selector(viewDidLayoutSubviews),"v16@0:8",YES);
            }
        }
        if ([dockController isSubclassOfClass:UIViewController.class]) {
            HGAHook(dockController,@selector(viewWillAppear:),"v20@0:8B16",YES);
            HGAHook(dockController,@selector(viewDidAppear:),"v20@0:8B16",YES);
            HGAHook(dockController,@selector(viewDidLayoutSubviews),"v16@0:8",YES);
        }
        Class splitSecondary=NSClassFromString(@"FQVSplitSecondaryViewController");
        if([splitSecondary isSubclassOfClass:UIViewController.class]) {
            HGAHook(splitSecondary,@selector(viewWillAppear:),"v20@0:8B16",YES);
            HGAHook(splitSecondary,@selector(viewDidAppear:),"v20@0:8B16",YES);
            HGAHook(splitSecondary,@selector(viewWillDisappear:),"v20@0:8B16",YES);
            HGAHook(splitSecondary,@selector(viewDidDisappear:),"v20@0:8B16",YES);
            HGAHook(splitSecondary,@selector(viewDidLayoutSubviews),"v16@0:8",YES);
        }
        Class placeholderVC=NSClassFromString(@"FQVShortVideoPlayerPlaceholderViewController");
        if([placeholderVC isSubclassOfClass:UIViewController.class]) {
            static BOOL placeholderHooksInstalled;
            if(!placeholderHooksInstalled) {
                Method didLoadM=class_getInstanceMethod(placeholderVC,@selector(viewDidLoad));
                if(didLoadM) {
                    __block IMP origDidLoad=method_getImplementation(didLoadM);
                    IMP imp=imp_implementationWithBlock(^(UIViewController *vc) {
                        ((void(*)(id,SEL))origDidLoad)(vc,@selector(viewDidLoad));
                        HGAPadSyncPlaceholderController(vc);
                    });
                    IMP installed=HGInstallVerifiedHook(placeholderVC,@selector(viewDidLoad),"v16@0:8",imp,@"appearance");
                    if(installed)origDidLoad=installed; else imp_removeBlock(imp);
                }
                Method willAppearM=class_getInstanceMethod(placeholderVC,@selector(viewWillAppear:));
                if(willAppearM) {
                    __block IMP origWillAppear=method_getImplementation(willAppearM);
                    IMP imp=imp_implementationWithBlock(^(UIViewController *vc,BOOL animated) {
                        ((void(*)(id,SEL,BOOL))origWillAppear)(vc,@selector(viewWillAppear:),animated);
                        HGAPadSyncPlaceholderController(vc);
                    });
                    IMP installed=HGInstallVerifiedHook(placeholderVC,@selector(viewWillAppear:),"v20@0:8B16",imp,@"appearance");
                    if(installed)origWillAppear=installed; else imp_removeBlock(imp);
                }
                Method didLayoutM=class_getInstanceMethod(placeholderVC,@selector(viewDidLayoutSubviews));
                if(didLayoutM) {
                    __block IMP origDidLayout=method_getImplementation(didLayoutM);
                    IMP imp=imp_implementationWithBlock(^(UIViewController *vc) {
                        ((void(*)(id,SEL))origDidLayout)(vc,@selector(viewDidLayoutSubviews));
                        HGAPadSyncPlaceholderController(vc);
                    });
                    IMP installed=HGInstallVerifiedHook(placeholderVC,@selector(viewDidLayoutSubviews),"v16@0:8",imp,@"appearance");
                    if(installed)origDidLayout=installed; else imp_removeBlock(imp);
                }
                placeholderHooksInstalled=YES;
            }
        }
        HGAPadInstallWindowSceneReconciler();
        HGAInstallLandscapeHomeIndicatorGuard();
        if (HGAppearanceDockEnabled()) HGADockInstallBarColorHook();
        static dispatch_once_t scrollDockHooksOnce;
        dispatch_once(&scrollDockHooksOnce, ^{
            __block IMP origSendEvent = NULL;
            IMP sendEventHook = imp_implementationWithBlock(^(UIWindow *win, UIEvent *event) {
                BOOL mainTouches = NSThread.isMainThread && event.type == UIEventTypeTouches;
                if (mainTouches) {
                    HGAGateSharedFlexGlassTouches(win, event, NO);
                    int dockMotionState = -1;
                    for (UITouch *touch in [event touchesForWindow:win]) {
                        if (touch.phase == UITouchPhaseBegan) {
                            HGAPadClearDramaReturnGuardOnTouch(win);
                            if (dockMotionState < 0)
                                dockMotionState = (HGAppearanceDockEnabled() &&
                                    HGADockUsesFeedMotionMode(HGACurrentDockCollapseMode())) ? 1 : 0;
                            if (dockMotionState == 1) [HGADockScrollObserver.shared prepareForTouchOnView:touch.view];
                        }
                    }
                }
                if (origSendEvent) ((void (*)(id, SEL, id))origSendEvent)(win, @selector(sendEvent:), event);
                if (mainTouches) HGAGateSharedFlexGlassTouches(win, event, YES);
            });
            origSendEvent = HGInstallVerifiedHook(UIWindow.class, @selector(sendEvent:), "v24@0:8@16",
                                                  sendEventHook, @"appearance");
            if (!origSendEvent) imp_removeBlock(sendEventHook);

            for (Class scrollCls in @[UIScrollView.class, UICollectionView.class, UITableView.class]) {
                __block IMP origDidMove = NULL;
                IMP didMoveHook = imp_implementationWithBlock(^(UIScrollView *scroll) {
                    if (origDidMove) ((void (*)(id, SEL))origDidMove)(scroll, @selector(didMoveToWindow));
                    if (NSThread.isMainThread && [scroll isKindOfClass:UIScrollView.class] &&
                        ![scroll isKindOfClass:UITextView.class]) {
                        if (!scroll.window || (HGAppearanceDockEnabled() &&
                            HGADockUsesFeedMotionMode(HGACurrentDockCollapseMode()))) {
                            HGAObserveFeed(scroll);
                        }
                    }
                });
                origDidMove = HGInstallVerifiedHook(scrollCls, @selector(didMoveToWindow), "v16@0:8",
                                                    didMoveHook, @"appearance");
                if (!origDidMove) imp_removeBlock(didMoveHook);
            }
        });
        HGAInstallLandscapeLoadFailureDiagnostic();
        HGAEnsureCommentEditorKeyboardObserver(nil);
        static dispatch_once_t once;
        dispatch_once(&once, ^{
            HGAInstallAppSwitchHUDs();
            if(NSThread.isMainThread)HGAScanMountedViewsOnce();
            dispatch_async(dispatch_get_main_queue(), ^{
                HGAppearanceRefresh();
                [HGADockScrollObserver.shared scanWindowsForMountedScrollViews];
            });
            [NSNotificationCenter.defaultCenter addObserverForName:@"Honggo.FeaturePreferencesDidChange"
                object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) {
                    HGFeature feature=[note.object unsignedIntegerValue];
                    if(note.object && (feature==HGMarketing || feature==HGFeed || feature==HGEcommerce))
                        for(UIViewController *page in HGAControllers.allObjects)
                            if(HGAIsMineKMPController(page))HGAppearanceProcessController(page);
                }];
            NSArray *notifications=@[HGAppearanceDidChangeNotification,
                UIAccessibilityReduceTransparencyStatusDidChangeNotification,
                UIAccessibilityReduceMotionStatusDidChangeNotification,
                UIAccessibilityVoiceOverStatusDidChangeNotification];
            for (NSString *name in notifications)
                [NSNotificationCenter.defaultCenter addObserverForName:name object:nil
                    queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) { HGAppearanceRefresh(); }];
        });
        HGRecordCapability(@"module.appearance",@{@"module":@"appearance",
            @"state":HGAppearanceEnabled() ? (found ? @"partial":@"unavailable") : @"disabled",
            @"available":@(found),@"fullscreen":@(HGAppearanceFlag(@"player.fullscreen")),
            @"playerFillMode":@"render-sublayers",@"landscapeOnly":@YES,
            @"episodeGlass":@(HGAppearanceFlag(@"player.episodeGlass")),@"rightGlass":@(HGAppearanceFlag(@"player.rightGlass")),
            @"dock":@(HGAppearanceDockEnabled()),@"reason":@"scoped visual adapters; device behavior not verified"});
    }
}
