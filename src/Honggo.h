#pragma once

#import "HonggoVersion.h"
#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>
#import <objc/runtime.h>
#import "Diagnostics.h"
#import "Preferences.h"
#import "RuntimeSupport.h"
BOOL HGNativeGlassConfigured(void);
void HGPrepareNativeGlass(void);
BOOL HGNativeGlassStartupOverride(void);
IMP HGReplaceMethod(Class target, SEL selector, const char *encoding, IMP replacement);
void HGInstallAds(void);
void HGInstallPlaybackDiagnostics(void);
void HGRecordPlaybackEngineFailure(id player, id engine, id error);
BOOL HGPlaybackModelHadEngineFailure(id model);
BOOL HGInstallTabBar(void);
BOOL HGTabBarKeepsFallbackFill(UIView *bar, UIColor *color);
CGRect HGTabBarGlassRectInWindow(UIWindow *window);
CGRect HGTabBarMountedGlassRectInWindow(UIWindow *window);
BOOL HGFeedSidebarOwnsLayout(UIWindow *window);
BOOL HGInstallSettings(void);
void HGAttachSettings(UIView *tabBar);
void HGInstallControls(void);
NSDictionary *HGInterfaceSnapshot(void);
void HGStyleControl(UIView *control);
UIUserInterfaceStyle HGGlassForegroundStyle(UIView *content, UITraitCollection *traits);
UIColor *HGOriginalTabTitleColor(UILabel *label);

FOUNDATION_EXPORT const NSUInteger HGConfigurationBackupMaximumBytes;
NSData *HGConfigurationBackupExport(NSError **error);
NSDictionary *HGConfigurationBackupParse(NSData *data, NSError **error);
NSUInteger HGConfigurationBackupChangeCount(NSDictionary *backup);
BOOL HGConfigurationBackupApply(NSDictionary *backup, NSError **error);

@interface HGSettingsController : UITableViewController
+ (void)openFromController:(UIViewController *)presenter;
+ (void)openFromTabBar:(UILongPressGestureRecognizer *)gesture;
@end
