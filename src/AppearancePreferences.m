#import "AppearancePreferences.h"
#include "DockSelectionGeometry.h"
#import <CoreFoundation/CoreFoundation.h>
#import <dispatch/dispatch.h>
#include <math.h>

NSString *const HGAppearanceDidChangeNotification = @"Honggo.Appearance.changed";
NSString *const HGVideoBlockedKeywordsDidChangeNotification = @"Honggo.VideoKeywords.changed";
static NSString *const HGAStore = @"Honggo.Appearance.v1";
static NSString *const HGAR15GeometryMigration = @"Honggo.Appearance.r15GeometryMigrated";
static NSString *const HGADockWidthMigration = @"Honggo.Appearance.dockWidthMigrated";
static NSString *const HGAR20GeometryMigration = @"Honggo.Appearance.r20GeometryMigrated";
static NSString *const HGABalancedDockMigration = @"Honggo.Appearance.balancedDockMigrated";
static NSString *const HGAHeaderLiquidSelectionMigration = @"Honggo.Appearance.headerLiquidSelectionMigrated";
static NSString *const HGADockCollapseModeMigration = @"Honggo.Appearance.dockCollapseModeMigrated";
const double HGADockDefaultWidth = 0.90;
static const double HGADockDefaultHeight = 58;
static const double HGADockDefaultIconSize = 24;
static const double HGADockDefaultExtraSize = 54;
static NSDictionary *HGACachedValues;
static NSObject *HGALock(void) { static NSObject *lock; static dispatch_once_t once;
    dispatch_once(&once, ^{ lock = [NSObject new];
        [NSNotificationCenter.defaultCenter addObserverForName:NSUserDefaultsDidChangeNotification
            object:NSUserDefaults.standardUserDefaults queue:nil usingBlock:^(NSNotification *note) {
                @synchronized(lock) { HGACachedValues=nil; }
            }];
    }); return lock; }
NSArray *HGAppearanceGroups(void) { return @[@"general",@"dock",@"chrome",@"mine",@"player",@"gestures",@"panels",@"fonts",@"drama"]; }
NSArray *HGAppearanceGroupTitles(void) { return @[@"外观",@"悬浮底栏 Dock",@"顶部导航与找剧",@"我的页面",@"播放布局与控件",@"播放手势",@"弹出面板",@"字体与字号",@"短剧"]; }
NSArray *HGAppearanceRoles(void) { return @[@"avatar", @"collect", @"comment", @"like", @"share", @"more", @"channels", @"info", @"tags", @"progress", @"danmaku", @"episodes", @"notice"]; }
NSArray *HGAppearanceRoleTitles(void) { return @[@"作者头像", @"收藏", @"评论", @"点赞", @"分享", @"更多", @"顶部频道", @"作者与剧集信息", @"分类标签", @"进度条", @"弹幕入口", @"观看全集入口", @"内容声明"]; }
NSArray<NSDictionary *> *HGMineDrawerEntries(void) {
    // 7.4.5.33 MyTabCellType wire values used by the Mine Compose sidebar.
    static NSArray *entries;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        entries=@[
            @{@"key":@"mine.drawer.friend",@"title":@"添加好友",@"types":@[@140]},
            @{@"key":@"mine.drawer.share",@"title":@"分享主页",@"types":@[@146]},
            @{@"key":@"mine.drawer.settings",@"title":@"设置",@"types":@[@128]},
            @{@"key":@"mine.drawer.scan",@"title":@"扫一扫",@"types":@[@129]},
            @{@"key":@"mine.drawer.creator",@"title":@"创作者中心",@"types":@[@117,@126]},
            @{@"key":@"mine.drawer.preferences",@"title":@"看剧偏好",@"types":@[@130]},
            @{@"key":@"mine.drawer.downloads",@"title":@"我的下载",@"types":@[@109]},
            @{@"key":@"mine.drawer.comments",@"title":@"我的评论",@"types":@[@135]},
            @{@"key":@"mine.drawer.wallet",@"title":@"我的钱包",@"types":@[@124]},
            @{@"key":@"mine.drawer.member",@"title":@"会员中心",@"types":@[@114]},
            @{@"key":@"mine.drawer.time",@"title":@"时间管理",@"types":@[@145]},
            @{@"key":@"mine.drawer.feedback",@"title":@"用户反馈",@"types":@[@113]}
        ];
    });
    return entries;
}
NSArray<NSDictionary *> *HGHostSettingsEntries(void) {
    // SSSettingViewController 7.4.5.33 indexes its cell builder by these numeric types.
    // The privacy policy link belongs to tableFooterView and has no row type.
    static NSArray *entries;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        entries = @[
            @{@"type":@0,  @"key":@"mine.settings.show.cache",        @"title":@"清理缓存"},
            @{@"type":@2,  @"key":@"mine.settings.show.account",      @"title":@"账号与安全"},
            @{@"type":@3,  @"key":@"mine.settings.show.privacy",      @"title":@"隐私设置"},
            @{@"type":@24, @"key":@"mine.settings.show.follow",       @"title":@"关注的人通知"},
            @{@"type":@5,  @"key":@"mine.settings.show.font",         @"title":@"字体大小"},
            @{@"type":@25, @"key":@"mine.settings.show.mute",         @"title":@"开启应用时视频均默认静音"},
            @{@"type":@18, @"key":@"mine.settings.show.push",         @"title":@"推送通知"},
            @{@"type":@11, @"key":@"mine.settings.show.night",        @"title":@"夜间模式跟随系统设置"},
            @{@"type":@17, @"key":@"mine.settings.show.pip",          @"title":@"退出应用后开启小窗播放"},
            @{@"type":@10, @"key":@"mine.settings.show.mobileData",   @"title":@"WiFi较差时使用移动网络优化体验"},
            @{@"type":@23, @"key":@"mine.settings.show.columns",      @"title":@"找剧频道切换至三列结构"},
            @{@"type":@38, @"key":@"mine.settings.show.screenshot",   @"title":@"截屏时出分享面板"},
            @{@"type":@21, @"key":@"mine.settings.show.similar",      @"title":@"视频暂停时出搜同款标签"},
            @{@"type":@13, @"key":@"mine.settings.show.personalInfo", @"title":@"个人信息收集清单"},
            @{@"type":@14, @"key":@"mine.settings.show.thirdParty",   @"title":@"第三方信息共享清单"},
            @{@"type":@9,  @"key":@"mine.settings.show.teen",         @"title":@"未成年模式"},
            @{@"type":@20, @"key":@"mine.settings.show.help",         @"title":@"反馈与帮助"},
            @{@"type":@7,  @"key":@"mine.settings.show.about",        @"title":@"关于红果"},
            @{@"type":@8,  @"key":@"mine.settings.show.logout",       @"title":@"退出登录"},
            @{             @"key":@"mine.settings.show.privacyPolicy",@"title":@"《隐私政策及简明版》"}
        ];
    });
    return entries;
}

static NSDictionary *HGADef(NSString *key, NSString *group, NSString *title, NSString *kind, id value, NSDictionary *extra) {
    NSMutableDictionary *d = [@{@"key":key, @"group":group, @"title":title, @"kind":kind, @"default":value} mutableCopy];
    if (extra) [d addEntriesFromDictionary:extra]; return d.copy;
}
static NSArray<NSString *> *HGACommonGlassKeys(void) {
    static NSArray<NSString *> *keys;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        keys=@[@"player.headerGlass",@"player.rightGlass",@"player.finderGlass",
            @"player.mineGlass",@"player.episodeGlass",@"player.controlsGlass"];
    });
    return keys;
}
NSArray<NSDictionary *> *HGAppearanceCatalog(void) {
    static NSArray *catalog; static dispatch_once_t once;
    dispatch_once(&once, ^{
        NSMutableArray *a = [NSMutableArray array];
        void (^flag)(NSString *,NSString *,NSString *) = ^(NSString *key, NSString *group, NSString *title) {
            [a addObject:HGADef(key,group,title,@"bool",@NO,nil)]; };
        void (^visibility)(NSString *,NSString *,NSString *) = ^(NSString *key, NSString *group, NSString *title) {
            [a addObject:HGADef(key,group,title,@"bool",@NO,@{@"inverted":@YES})]; };
        void (^number)(NSString *,NSString *,NSString *,double,double,double) = ^(NSString *key, NSString *group, NSString *title, double value, double low, double high) {
            [a addObject:HGADef(key,group,title,@"number",@(value),@{@"min":@(low),@"max":@(high)})]; };
        void (^choice)(NSString *,NSString *,NSString *,NSArray *,NSArray *) = ^(NSString *key, NSString *group, NSString *title, NSArray *values, NSArray *titles) {
            [a addObject:HGADef(key,group,title,@"choice",values.firstObject,@{@"choices":values,@"labels":titles})]; };
        void (^buttonStyle)(NSString *,NSString *,NSString *,NSString *) = ^(NSString *key, NSString *group, NSString *title, NSString *initial) {
            [a addObject:HGADef(key,group,title,@"choice",initial,
                @{@"choices":@[@"flat",@"glass"], @"labels":@[@"平面",@"液态玻璃"]})];
        };
        flag(@"enabled",@"general",@"启用外观定制");
        [a addObject:HGADef(@"glass.enabled",@"general",@"液态玻璃总开关",@"bool",@YES,
            @{@"keywords":@"系统玻璃与兼容 液态玻璃底栏 原生液态玻璃按钮 原生控件 glass controls tab bar"})];
        [a addObject:HGADef(@"dock.enabled",@"dock",@"使用可定制悬浮底栏",@"bool",@YES,nil)];
        buttonStyle(@"dock.style",@"dock",@"底栏按钮风格",@"glass");
        choice(@"dock.selectionStyle",@"dock",@"底栏选中效果",@[@"glass",@"plain"],@[@"液态玻璃选中",@"普通选中"]);
        [a addObject:HGADef(@"dock.selectionColor",@"dock",@"底栏选中色",@"choice",@"default",@{
            @"choices":@[@"default",@"softRoseMist",@"roseMistGlass"],
            @"labels":@[@"默认",@"柔性粉雾",@"粉雾玻璃"],
            @"keywords":@"底栏选中色 Dock 选中色 选中 胶囊 柔性粉雾 粉雾玻璃 粉雾 粉色 樱粉 液态玻璃 渐变 视频同款"
        })];
        choice(@"dock.material",@"dock",@"底栏材质",@[@"regular",@"clear",@"blur",@"solid"],@[@"普通液态玻璃",@"清透液态玻璃",@"经典磨砂（iOS 18）",@"纯色"]);
        choice(@"dock.content",@"dock",@"底栏显示",@[@"both",@"text",@"icon"],@[@"图标和文字",@"仅文字",@"仅图标"]);
        number(@"dock.width",@"dock",@"底栏宽度比例",HGADockDefaultWidth,HGADockMinimumWidthRatio,1);
        number(@"dock.height",@"dock",@"底栏高度",HGADockDefaultHeight,44,80);
        number(@"dock.lift",@"dock",@"底栏上移距离",0,0,24);
        number(@"dock.radius",@"dock",@"底栏圆角",HGADockDefaultHeight/2,8,40);
        number(@"dock.iconSize",@"dock",@"底栏图标大小",HGADockDefaultIconSize,16,30);
        flag(@"dock.haptics",@"dock",@"导航触感反馈");
        [a addObject:HGADef(@"dock.collapseMode",@"dock",@"动态收缩底栏",@"choice",@"off",@{
            @"choices":@[@"off",@"legacy",@"tiktok",@"siriai"],
            @"labels":@[@"关闭",@"原有收缩模式",@"TikTok 交互",@"Siri AI 交互"],
            @"keywords":@"动态收缩底栏 收缩 tiktok TikTok siri Siri AI 短线 上滑 下滑"
        })];
        [a addObject:HGADef(@"dock.siriaiHideLine",@"dock",@"Siri AI 收缩后隐藏短线",@"bool",@NO,@{
            @"keywords":@"Siri AI 隐藏短线 白条 短线 自动淡出"
        })];
        flag(@"dock.collapse",@"dock",@"开启上滑收缩／下滑展开");
        flag(@"dock.autoCollapse",@"dock",@"跟随播放器滑动收缩");
        choice(@"dock.anchor",@"dock",@"收缩位置",@[@"right",@"left",@"center"],@[@"右侧",@"左侧",@"中间"]);
        flag(@"dock.extra",@"dock",@"显示独立圆形按钮");
        number(@"dock.extraSize",@"dock",@"独立按钮直径",HGADockDefaultExtraSize,44,80);
        choice(@"dock.action",@"dock",@"独立按钮操作",@[@"settings",@"search",@"home",@"theater",@"store",@"mine"],@[@"Honggo 设置",@"搜索",@"首页",@"剧场",@"商城",@"我的"]);
        NSArray *tabIDs = @[@"home",@"theater",@"store",@"mine"];
        NSArray *tabNames = @[@"首页",@"剧场",@"商城",@"我的"];
        for (NSUInteger i=0; i<tabIDs.count; i++) visibility([@"dock.hide." stringByAppendingString:tabIDs[i]],@"dock",[@"显示" stringByAppendingString:tabNames[i]]);
        NSArray *dockIconChoices = @[@"default",@"igHouse",@"portraitPlay",@"landscapePlay",@"tiktokHouse",
            @"duoSilhouette",@"tiktokFriends",@"paperPlane",@"tiktokInbox",@"circleAvatar",@"tiktokProfile"];
        NSArray *dockIconLabels = @[@"默认",@"IG 房屋",@"竖屏播放",@"横屏播放",@"TikTok 房屋",
            @"双人剪影",@"TikTok 双人",@"纸飞机",@"TikTok 气泡",@"圆框人像",@"TikTok 人像"];
        NSString *dockIconKeywords = @"底栏 按钮 图标 icon IG TikTok 抖音 B站 房屋 竖屏 横屏 播放 双人 剪影 纸飞机 气泡 圆框 人像";
        for (NSUInteger i=0; i<tabIDs.count; i++) {
            [a addObject:HGADef([@"dock.icon." stringByAppendingString:tabIDs[i]],@"dock",
                [tabNames[i] stringByAppendingString:@"图标"],@"choice",@"default",
                @{@"choices":dockIconChoices,@"labels":dockIconLabels,@"keywords":dockIconKeywords})];
        }
        [a addObject:HGADef(@"dock.icon.extra",@"dock",@"独立圆形按钮图标",@"choice",@"default",
            @{@"choices":dockIconChoices,@"labels":dockIconLabels,@"keywords":dockIconKeywords})];
        flag(@"player.rightGlass",@"player",@"自定义播放动作按钮");
        visibility(@"player.hideFeedAvatarPhoto",@"player",@"显示作者头像图片");
        visibility(@"player.hideFeedFollow",@"player",@"显示头像上的关注按钮");
        visibility(@"player.hideFeedDanmakuToggle",@"player",@"显示弹幕开关按钮");
        visibility(@"player.hideFeedDanmakuPublish",@"player",@"显示发弹幕入口");
        visibility(@"player.hideFeedCollectCount",@"player",@"显示收藏数");
        visibility(@"player.hideFeedCommentCount",@"player",@"显示评论数");
        visibility(@"player.hideFeedLikeCount",@"player",@"显示点赞数");
        visibility(@"player.hideFeedShareCaption",@"player",@"显示分享按钮下方文字");
        buttonStyle(@"player.actionStyle",@"player",@"播放动作按钮风格",@"glass");
        choice(@"player.collectGlyph",@"player",@"收藏按钮图标",@[@"star",@"sparkles"],@[@"五角星",@"闪光星"]);
        [a addObject:HGADef(@"chrome.hideStatusBar",@"chrome",@"隐藏系统顶部状态栏",@"bool",@NO,
            @{@"keywords":@"状态栏 时间 信号 Wi-Fi 无线网络 电量 电池 全屏"})];
        [a addObject:HGADef(@"chrome.statusBarCleanOnly",@"chrome",@"仅在清屏播放时隐藏",@"bool",@NO,nil)];
        [a addObject:HGADef(@"chrome.statusBarShowPaused",@"chrome",@"暂停播放时显示状态栏",@"bool",@NO,nil)];
        [a addObject:HGADef(@"chrome.statusBarShowElsewhere",@"chrome",@"其他界面显示状态栏",@"bool",@NO,nil)];
        [a addObject:HGADef(@"chrome.hideMessageRedDot",@"chrome",@"去除消息红点提示",@"bool",@NO,
            @{@"keywords":@"消息 未读 红点 通知 评论 角标 我的"})];
        visibility(@"chrome.hideFeedSidebar",@"chrome",@"显示首页左侧栏");
        visibility(@"chrome.hideScreenshotShare",@"chrome",@"截图后显示「截图分享至」");
        [a addObject:HGADef(@"chrome.showTheaterPromotion",@"chrome",@"显示找剧活动弹窗",@"bool",@NO,
            @{@"keywords":@"广告 插屏 推广 周末追剧社"})];
        flag(@"player.headerGlass",@"chrome",@"自定义顶部按钮");
        buttonStyle(@"player.headerStyle",@"chrome",@"顶部按钮风格",@"flat");
        choice(@"player.headerSelectionStyle",@"chrome",@"顶部频道选中效果",@[@"plain",@"glass"],@[@"普通选中",@"液态玻璃选中"]);
        [a addObject:HGADef(@"player.headerSelectionColor",@"chrome",@"顶部频道选中色",@"choice",@"default",@{
            @"choices":@[@"default",@"softRoseMist",@"roseMistGlass"],
            @"labels":@[@"默认",@"柔性粉雾",@"粉雾玻璃"],
            @"keywords":@"顶部频道选中色 顶部按钮选中色 顶部 频道 选中色 选中 胶囊 柔性粉雾 粉雾玻璃 粉雾 粉色 樱粉 液态玻璃 渐变 视频同款"
        })];
        NSArray *channelIDs=@[@"sidebar",@"annual",@"follow",@"comic",@"live",@"recommend",@"search"];
        NSArray *channelNames=@[@"菜单",@"年度大赏",@"关注",@"漫剧",@"真人剧",@"推荐",@"搜索"];
        for(NSUInteger i=0;i<channelIDs.count;i++)
            visibility([@"layout.channels.hide." stringByAppendingString:channelIDs[i]],@"chrome",
                [@"显示顶部" stringByAppendingString:channelNames[i]]);
        [a addObject:HGADef(@"player.hideFollowRecommendUsers",@"chrome",@"显示关注页推荐用户卡片",@"bool",@NO,
            @{@"inverted":@YES, @"keywords":@"关注 推荐其他精选用户 关注内容已刷完 精选用户 换一个"})];
        [a addObject:HGADef(@"player.finderGlass",@"chrome",@"找剧搜索与快捷入口玻璃",@"bool",@YES,nil)];
        [a addObject:HGADef(@"player.finderSearch",@"chrome",@"显示找剧搜索框",@"bool",@YES,nil)];
        [a addObject:HGADef(@"player.finderRecognition",@"chrome",@"显示识剧按钮",@"bool",@YES,nil)];
        [a addObject:HGADef(@"player.finderAI",@"chrome",@"显示找剧 AI 星形按钮",@"bool",@YES,nil)];
        [a addObject:HGADef(@"player.mineGlass",@"mine",@"我的页面控件玻璃",@"bool",@YES,nil)];
        visibility(@"finder.hide.category.row",@"chrome",@"显示整个找剧频道栏");
        NSArray *finderTabs=@[@"dramas",@"live",@"community",@"comics",@"films",@"audio",@"novels",@"manga",@"long"];
        NSArray *finderNames=@[@"找剧",@"真人剧",@"社区",@"漫剧",@"电影",@"听书",@"小说",@"漫画",@"长视频"];
        for(NSUInteger i=0;i<finderTabs.count;i++)
            visibility([@"finder.hide.category." stringByAppendingString:finderTabs[i]],@"chrome",
                [@"显示" stringByAppendingString:finderNames[i]]);
        NSArray *finderShortcuts=@[@"filter",@"ranking",@"new",@"reserve"];
        NSArray *finderShortcutNames=@[@"筛选",@"排行榜",@"新剧",@"预约"];
        for(NSUInteger i=0;i<finderShortcuts.count;i++)
            visibility([@"finder.hide.shortcut." stringByAppendingString:finderShortcuts[i]],@"chrome",
                [@"显示" stringByAppendingString:finderShortcutNames[i]]);
        visibility(@"mine.hide.shortcut.row",@"mine",@"显示整行快捷入口");
        for (NSDictionary *entry in HGHostSettingsEntries()) {
            [a addObject:HGADef(entry[@"key"], @"mine", entry[@"title"], @"bool", @YES,
                @{@"keywords":@"红果设置项 显示 隐藏"})];
        }
        for(NSDictionary *entry in HGMineDrawerEntries())
            [a addObject:HGADef(entry[@"key"],@"mine",[@"显示" stringByAppendingString:entry[@"title"]],
                @"bool",@NO,@{@"inverted":@YES, @"keywords":@"我的页面 右侧菜单 侧边栏 抽屉"})];
        [a addObject:HGADef(@"mine.show.publish",@"mine",@"显示悬浮发布按钮",@"bool",@YES,
            @{@"keywords":@"我的 作品 写剧评 加号 ＋ 发布"})];
        [a addObject:HGADef(@"mine.show.theme",@"mine",@"显示日夜模式按钮",@"bool",@YES,
            @{@"keywords":@"我的 月亮 太阳 深色模式 夜间模式 主题"})];
        NSArray *mineShortcuts=@[@"store",@"messages",@"games",@"updates",@"more"];
        NSArray *mineShortcutNames=@[@"订单／商城",@"消息",@"游戏",@"追更",@"更多功能"];
        for(NSUInteger i=0;i<mineShortcuts.count;i++)
            visibility([@"mine.hide.shortcut." stringByAppendingString:mineShortcuts[i]],@"mine",
                [@"显示" stringByAppendingString:mineShortcutNames[i]]);
        [a addObject:HGADef(@"gestures.pinchClean",@"gestures",@"双指展开清屏、收缩恢复",@"bool",@NO,
            @{@"keywords":@"双指清屏 捏合恢复 双指放大 双指缩小"})];
        [a addObject:HGADef(@"gestures.pinchCleanKeepDanmaku",@"gestures",@"双指全屏显示弹幕",@"bool",@NO,
            @{@"keywords":@"双指 全屏 弹幕 展开 收缩 显示弹幕 保留弹幕"})];
        [a addObject:HGADef(@"gestures.cleanWhilePlaying",@"gestures",@"播放时自动清屏",@"bool",@NO,
            @{@"keywords":@"默认清屏 沉浸观看 暂停显示控件"})];
        [a addObject:HGADef(@"gestures.doubleTapComments",@"gestures",@"双击短剧画面打开评论区",@"bool",@NO,
            @{@"keywords":@"双击评论 双击打开评论"})];
        [a addObject:HGADef(@"player.episodeGlass",@"player",@"全集入口玻璃",@"bool",@YES,nil)];
        [a addObject:HGADef(@"player.episodeDockWidth",@"player",@"全集入口与 Dock 等宽",@"bool",@NO,
            @{@"keywords":@"观看完整短剧 观看完整剧集 合集 液态玻璃 底栏 长度 宽度"})];
        [a addObject:HGADef(@"player.controlsGlass",@"player",@"返回、倍速、弹幕和全屏按钮玻璃",@"bool",@YES,nil)];
        visibility(@"player.hide.followRank",@"player",@"显示追更榜按钮");
        visibility(@"player.hide.seriesBadge",@"player",@"显示系列剧按钮");
        visibility(@"player.hideAIFictionNotice",@"player",@"显示 AI 剧情虚构提示");
        [a addObject:HGADef(@"video.blockedKeywords",@"drama",@"屏蔽视频关键词",@"keywordList",@[],
            @{@"keywords":@"视频过滤 屏蔽词 关键词屏蔽"})];
        [a addObject:HGADef(@"player.commentMovesVideo",@"panels",@"打开评论区时上移视频",@"bool",@YES,
            @{@"keywords":@"评论 画面 上移 评论区上移 视频上移"})];
        [a addObject:HGADef(@"player.landscapeSplitMovesVideo",@"panels",@"横屏打开评论／选集／详情时左移视频",@"bool",@YES,
            @{@"keywords":@"横屏 评论 选集 剧名 详情 左移 全屏 不左移 分屏 iPad 视频左移"})];
        [a addObject:HGADef(@"panels.episodes",@"panels",@"选集面板玻璃",@"bool",@YES,nil)];
        visibility(@"player.hideFeedAuthor",@"player",@"显示视频作者名称");
        visibility(@"player.hideFeedDescription",@"player",@"显示视频描述／剧集标题");
        choice(@"player.fullscreenEntry",@"player",@"全屏观看入口",@[@"show",@"invisible",@"hide"],
            @[@"正常显示",@"隐藏外观，原位置可点",@"完全隐藏"]);
        flag(@"player.fullscreen",@"player",@"横屏铺满");
        flag(@"player.highestQuality",@"player",@"默认使用最高可用清晰度");
        visibility(@"player.hideNowPlayingIsland",@"player",@"前台播放时显示红果灵动岛播放信息");
        visibility(@"player.disableEpisodeSwipe",@"player",@"左滑进入全集");
        [a addObject:HGADef(@"gestures.landscapeRightEpisode",@"player",@"横屏左滑进入全集",@"bool",@YES,
            @{@"keywords":@"手势 首页 推荐 完整剧集 合集 向左滑动 左滑 横屏"})];
        visibility(@"player.disableAutoEnterSeries",@"drama",@"观看中自动进入全集");
        [a addObject:HGADef(@"player.hideExitCollectPopup",@"drama",@"隐藏短剧退出收藏弹窗",@"bool",@NO,
            @{@"keywords":@"退出 收藏 弹窗 挽留 追剧 退出收藏 exit retention collect popup"})];
        [a addObject:HGADef(@"player.homePreviewRepair",@"drama",@"首页预览按当前片段选集",@"bool",@YES,
            @{@"keywords":@"首页预览 推荐 错集 串集 剧集不一致 进入正片 进入全集"})];
        choice(@"player.separateProgress",@"player",@"合集与进度条分开布局",@[@"show",@"hide"],@[@"自动留出间距",@"原始布局"]);
        choice(@"player.material",@"player",@"播放控件材质",@[@"regular",@"clear",@"blur"],@[@"普通液态玻璃",@"清透液态玻璃",@"经典磨砂（iOS 18）"]);
        NSArray *roles = HGAppearanceRoles(), *titles = HGAppearanceRoleTitles();
        for (NSUInteger i=0; i<roles.count; i++) {
            NSString *prefix = [@"layout." stringByAppendingString:roles[i]];
            visibility([prefix stringByAppendingString:@".hidden"],@"player",[@"显示" stringByAppendingString:titles[i]]);
            number([prefix stringByAppendingString:@".x"],@"player",[titles[i] stringByAppendingString:@" · 水平偏移"],0,-160,160);
            number([prefix stringByAppendingString:@".y"],@"player",[titles[i] stringByAppendingString:@" · 垂直偏移"],0,-240,240);
            number([prefix stringByAppendingString:@".scale"],@"player",[titles[i] stringByAppendingString:@" · 大小比例"],1,0.65,1.5);
        }
        for (NSString *kind in @[@"comment",@"share",@"longpress",@"speed"]) {
            NSString *title = [@{@"comment":@"评论面板玻璃",@"share":@"分享面板玻璃",@"longpress":@"长按／更多面板玻璃",@"speed":@"倍速与清晰度面板玻璃"} objectForKey:kind];
            if ([kind isEqual:@"speed"]) {
                [a addObject:HGADef(@"panels.speed",@"panels",title,@"bool",@NO,
                    @{@"keywords":@"倍速 清晰度 画质 1080P 720P 面板 玻璃"})];
            } else {
                flag([@"panels." stringByAppendingString:kind],@"panels",title);
            }
        }
        choice(@"panels.commentMaterial",@"panels",@"评论区材质",@[@"inherit",@"clear",@"frosted",@"gaussian"],
            @[@"跟随面板材质",@"清透液态玻璃",@"模糊玻璃",@"高斯模糊"]);
        NSArray *actionMaterials=@[@"inherit",@"regular",@"clear",@"blur"];
        NSArray *actionMaterialNames=@[@"跟随面板材质",@"原生液态玻璃",@"清透液态玻璃",@"模糊玻璃"];
        [a addObject:HGADef(@"panels.episodesMaterial",@"panels",@"选集面板材质",@"choice",@"inherit",@{
            @"choices":actionMaterials,
            @"labels":actionMaterialNames,
            @"keywords":@"选集 面板 材质 液态玻璃 模糊玻璃 剧集 选集玻璃"
        })];
        choice(@"panels.longpressMaterial",@"panels",@"长按／更多面板材质",actionMaterials,actionMaterialNames);
        choice(@"panels.shareMaterial",@"panels",@"分享面板材质",actionMaterials,actionMaterialNames);
        [a addObject:HGADef(@"panels.commentFloatingBar",@"panels",@"评论区底部悬浮输入框",@"bool",@YES,
            @{@"keywords":@"评论 底部 发评论 悬浮 胶囊 液态玻璃 模糊玻璃"})];
        [a addObject:HGADef(@"panels.commentDetachedInput",@"panels",@"发评论弹出框分离悬浮",@"bool",@YES,
            @{@"keywords":@"评论 弹出 输入框 分离 悬浮 键盘 液态玻璃 模糊玻璃"})];
        choice(@"panels.commentInputMaterial",@"panels",@"评论输入框玻璃样式",@[@"liquid",@"blur"],
            @[@"悬浮液态玻璃",@"悬浮模糊玻璃"]);
        [a addObject:HGADef(@"panels.commentHideCloseButton",@"panels",@"显示评论区左上角收起按钮",@"bool",@NO,
            @{@"inverted":@YES,@"keywords":@"评论区 评论 左上角 返回 关闭 收起 箭头 按钮"})];
        [a addObject:HGADef(@"panels.commentHideHotSearch",@"panels",@"显示评论区「大家都在搜」",@"bool",@NO,
            @{@"inverted":@YES,@"keywords":@"评论区 评论 大家都在搜 热门 搜索 词条"})];
        [a addObject:HGADef(@"panels.commentHideActivity",@"panels",@"显示评论区活动横幅",@"bool",@NO,
            @{@"inverted":@YES,@"keywords":@"评论区 活动 横幅 奖励 排行榜"})];
        [a addObject:HGADef(@"panels.commentHideInputPlaceholder",@"panels",@"显示评论框提示文字",@"bool",@NO,
            @{@"inverted":@YES,@"keywords":@"评论区 评论 发评框 输入框 提示文字 占位 文字 有趣评论千千万"})];
        choice(@"panels.material",@"panels",@"面板材质",@[@"regular",@"clear",@"blur"],@[@"普通液态玻璃",@"清透液态玻璃",@"经典磨砂（iOS 18）"]);
        number(@"panels.opacity",@"panels",@"面板底色不透明度",0.28,0.08,0.85);
        flag(@"fonts.enabled",@"fonts",@"启用原生文字字体与缩放");
        number(@"fonts.scale",@"fonts",@"原生文字字号比例",1,0.5,1.3);
        [a addObject:HGADef(@"fonts.episodeSize",@"fonts",@"观看完整剧集字号",@"number",@16,
            @{@"min":@10,@"max":@22,@"keywords":@"观看完整剧集 观看完整短剧 全集入口 选集 字体 字号 大小"})];
        [a addObject:HGADef(@"fonts.name",@"fonts",@"选择已安装字体",@"font",@"",nil)];
        [a addObject:HGADef(@"fonts.asset",@"fonts",@"导入 TTF／OTF／TTC 字体",@"fontfile",@"",nil)];
        catalog = a.copy;
    });
    return catalog;
}
static NSDictionary *HGADefinition(NSString *key);
NSArray<NSDictionary *> *HGAppearanceSearch(NSString *query) {
    NSMutableArray<NSString *> *words=[NSMutableArray array];
    for(NSString *word in [query componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet])
        if(word.length)[words addObject:word.lowercaseString];
    // Keep the retired controls search aliases directed to the one switch.
    if([words isEqualToArray:@[@"glass",@"controls"]] || [words isEqualToArray:@[@"glasscontrols"]])
        return @[HGADefinition(@"glass.enabled")];
    NSArray *groups=HGAppearanceGroups(), *titles=HGAppearanceGroupTitles();
    NSArray *commonGlassKeys=HGACommonGlassKeys();
    NSMutableArray *matches=[NSMutableArray array];
    for(NSDictionary *entry in HGAppearanceCatalog()) {
        NSString *key=entry[@"key"];
        NSUInteger index=[groups indexOfObject:entry[@"group"]];
        NSString *description=[NSString stringWithFormat:@"%@ %@ %@ %@ %@",entry[@"title"],key,
            index==NSNotFound ? @"" : titles[index],[entry[@"labels"] componentsJoinedByString:@" "] ?: @"",entry[@"keywords"] ?: @""];
        BOOL matched=YES;
        for(NSString *word in words) {
            if([description rangeOfString:word options:NSCaseInsensitiveSearch|NSDiacriticInsensitiveSearch|NSWidthInsensitiveSearch].location==NSNotFound) {
                matched=NO;
                break;
            }
        }
        if(matched) {
            NSDictionary *result=[commonGlassKeys containsObject:key] ? HGADefinition(@"glass.enabled") : entry;
            if(![matches containsObject:result])[matches addObject:result];
        }
    }
    return matches;
}
static NSDictionary *HGADefinition(NSString *key) {
    static NSDictionary *map; static dispatch_once_t once;
    dispatch_once(&once, ^{ NSMutableDictionary *d=[NSMutableDictionary dictionary];
        for(NSDictionary *item in HGAppearanceCatalog()) d[item[@"key"]]=item; map=d.copy; });
    return [key isKindOfClass:NSString.class] ? map[key] : nil;
}
static BOOL HGAValid(NSDictionary *def,id value) {
    NSString *kind=def[@"kind"]; if(!def || !value) return NO;
    if([kind isEqual:@"bool"]) return [value isKindOfClass:NSNumber.class] && CFGetTypeID((__bridge CFTypeRef)value)==CFBooleanGetTypeID();
    if([kind isEqual:@"number"]) return [value isKindOfClass:NSNumber.class] && CFGetTypeID((__bridge CFTypeRef)value)!=CFBooleanGetTypeID() && isfinite([value doubleValue]) && [value doubleValue]>=[def[@"min"] doubleValue] && [value doubleValue]<=[def[@"max"] doubleValue];
    if(![value isKindOfClass:NSString.class] || [value length]>128) return NO;
    if([kind isEqual:@"choice"]) return [def[@"choices"] containsObject:value];
    if(![value length]) return YES;
    NSString *pattern=[kind isEqual:@"fontfile"] ? @"^[a-f0-9]{64}\\.(ttf|otf|ttc)$" : @"^[^\\x00-\\x1F/\\\\]{1,128}$";
    return [value rangeOfString:pattern options:NSRegularExpressionSearch].location!=NSNotFound;
}
static id HGAValidatedValue(NSDictionary *definition,id value) {
    if (![definition[@"kind"] isEqual:@"keywordList"])
        return HGAValid(definition,value) ? value : nil;
    if (![value isKindOfClass:NSArray.class]) return nil;
    NSMutableArray *words=[NSMutableArray array];
    NSMutableSet *seen=[NSMutableSet set];
    NSCharacterSet *whitespace=NSCharacterSet.whitespaceAndNewlineCharacterSet;
    for (id entry in value) {
        if (![entry isKindOfClass:NSString.class]) return nil;
        NSString *word=[entry stringByTrimmingCharactersInSet:whitespace];
        if (!word.length) continue;
        if ([word rangeOfCharacterFromSet:NSCharacterSet.newlineCharacterSet].location!=NSNotFound) return nil;
        NSString *folded=[word stringByFoldingWithOptions:NSCaseInsensitiveSearch|NSWidthInsensitiveSearch locale:nil];
        if ([seen containsObject:folded]) continue;
        [seen addObject:folded];
        [words addObject:[word copy]];
    }
    return words.copy;
}
static void HGAUnifyLiquidMaterials(NSMutableDictionary *values,NSString *source) {
    NSString *dock=values[@"dock.material"], *player=values[@"player.material"];
    if (([dock isEqual:@"regular"] || [dock isEqual:@"clear"]) &&
        ([player isEqual:@"regular"] || [player isEqual:@"clear"])) {
        if ([source isEqual:@"player.material"]) values[@"dock.material"]=player;
        else values[@"player.material"]=dock;
    }
}
NSDictionary *HGAppearanceValues(void) {
    @synchronized(HGALock()) {
        if (HGACachedValues) return HGACachedValues;
        NSDictionary *stored=[NSUserDefaults.standardUserDefaults dictionaryForKey:HGAStore];
        // Read old switches before UIKit requests its startup preference. Consume them
        // after persisting the merged value so a later explicit off stays off.
        NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
        if ([defaults objectForKey:@"HongguoGlass.glass"] || [defaults objectForKey:@"HongguoGlass.glassControls"]) {
            if ([defaults boolForKey:@"HongguoGlass.glass"] || [defaults boolForKey:@"HongguoGlass.glassControls"]) {
                NSMutableDictionary *updated=stored.mutableCopy ?: [NSMutableDictionary dictionary];
                updated[@"enabled"]=@YES;
                updated[@"glass.enabled"]=@YES;
                if ([defaults boolForKey:@"HongguoGlass.glass"]) updated[@"dock.enabled"]=@YES;
                [defaults setObject:updated forKey:HGAStore];
                stored=updated;
            }
            [defaults removeObjectForKey:@"HongguoGlass.glass"];
            [defaults removeObjectForKey:@"HongguoGlass.glassControls"];
        }
        // Earlier presets persisted every default. Migrate their stock geometry
        // once so installing R15 actually changes the existing thin dock. Values
        // customized away from the old defaults remain the user's settings.
        if(![NSUserDefaults.standardUserDefaults boolForKey:HGAR15GeometryMigration]) {
            NSMutableDictionary *updated=[stored mutableCopy];
            NSDictionary *stock=@{@"dock.height":@[@52,@62],@"dock.radius":@[@26,@31],
                @"dock.iconSize":@[@21,@26],@"dock.extraSize":@[@48,@62]};
            BOOL stockHeight=[stored[@"dock.height"] isEqual:@52];
            for(NSString *key in stock) {
                if([key isEqual:@"dock.radius"] && !stockHeight)continue;
                if([stored[key] isEqual:stock[key][0]])updated[key]=stock[key][1];
            }
            if(updated && ![updated isEqual:stored]) {
                [NSUserDefaults.standardUserDefaults setObject:updated forKey:HGAStore];
                stored=updated;
            }
            [NSUserDefaults.standardUserDefaults setBool:YES forKey:HGAR15GeometryMigration];
        }
        if(![NSUserDefaults.standardUserDefaults boolForKey:HGAR20GeometryMigration]) {
            // A previous preset stored the whole geometry, including defaults.
            // Only update that complete combination; mixed values are user choices.
            BOOL stockWidth=[stored[@"dock.width"] isEqual:@0.905] ||
                (![NSUserDefaults.standardUserDefaults boolForKey:HGADockWidthMigration] &&
                 [stored[@"dock.width"] isEqual:@0.94]);
            if(stockWidth && [stored[@"dock.height"] isEqual:@62] && [stored[@"dock.radius"] isEqual:@31] &&
                [stored[@"dock.iconSize"] isEqual:@26] && [stored[@"dock.extraSize"] isEqual:@62] &&
                (!stored[@"dock.lift"] || [stored[@"dock.lift"] isEqual:@0])) {
                NSMutableDictionary *updated=[stored mutableCopy];
                [updated addEntriesFromDictionary:@{@"dock.width":@(HGADockDefaultWidth),
                    @"dock.height":@(HGADockDefaultHeight), @"dock.radius":@(HGADockDefaultHeight/2),
                    @"dock.iconSize":@(HGADockDefaultIconSize), @"dock.extraSize":@(HGADockDefaultExtraSize)}];
                [NSUserDefaults.standardUserDefaults setObject:updated forKey:HGAStore];
                stored=updated;
            }
            [NSUserDefaults.standardUserDefaults setBool:YES forKey:HGAR20GeometryMigration];
        }
        if(![NSUserDefaults.standardUserDefaults boolForKey:HGABalancedDockMigration]) {
            NSDictionary *oldDefaults=@{@"dock.width":@0.94,@"dock.height":@70,@"dock.radius":@35,
                @"dock.iconSize":@30,@"dock.extraSize":@70,@"dock.lift":@0};
            BOOL stock=stored!=nil;
            for(NSString *key in oldDefaults)
                if(stored[key] && ![stored[key] isEqual:oldDefaults[key]]){stock=NO;break;}
            if(stock) {
                NSMutableDictionary *updated=[stored mutableCopy];
                // Missing values now follow the new catalog defaults.
                [updated removeObjectsForKeys:oldDefaults.allKeys];
                [NSUserDefaults.standardUserDefaults setObject:updated forKey:HGAStore];
                stored=updated;
            }
            [NSUserDefaults.standardUserDefaults setBool:YES forKey:HGABalancedDockMigration];
        }
        if(![NSUserDefaults.standardUserDefaults boolForKey:HGAHeaderLiquidSelectionMigration]) {
            if([stored[@"player.headerStyle"] isEqual:@"glass"] &&
                (!stored[@"player.headerSelectionStyle"] || [stored[@"player.headerSelectionStyle"] isEqual:@"plain"])) {
                NSMutableDictionary *updated=[stored mutableCopy];
                updated[@"player.headerSelectionStyle"]=@"glass";
                [NSUserDefaults.standardUserDefaults setObject:updated forKey:HGAStore];
                stored=updated;
            }
            [NSUserDefaults.standardUserDefaults setBool:YES forKey:HGAHeaderLiquidSelectionMigration];
        }
        if(![NSUserDefaults.standardUserDefaults boolForKey:HGADockCollapseModeMigration]) {
            if(!stored[@"dock.collapseMode"] && [stored[@"dock.collapse"] isEqual:@YES]) {
                NSMutableDictionary *updated=[stored mutableCopy];
                updated[@"dock.collapseMode"]=@"legacy";
                [NSUserDefaults.standardUserDefaults setObject:updated forKey:HGAStore];
                stored=updated;
            }
            [NSUserDefaults.standardUserDefaults setBool:YES forKey:HGADockCollapseModeMigration];
        }
        NSMutableDictionary *values=[NSMutableDictionary dictionary];
        for(NSDictionary *def in HGAppearanceCatalog()) { id value=stored[def[@"key"]];
            values[def[@"key"]]=HGAValidatedValue(def,value) ?: def[@"default"]; }
        if(stored[@"dock.collapseMode"]) {
            values[@"dock.collapse"]=@([values[@"dock.collapseMode"] isEqual:@"legacy"]);
        } else if([values[@"dock.collapse"] boolValue]) {
            values[@"dock.collapseMode"]=@"legacy";
        }
        HGAUnifyLiquidMaterials(values,stored[@"dock.material"] ? @"dock.material" : @"player.material");
        HGACachedValues=values.copy; return HGACachedValues;
    }
}
id HGAppearanceValue(NSString *key) {
    NSDictionary *def=HGADefinition(key); if(!def) return nil;
    return HGAppearanceValues()[key];
}
BOOL HGAppearanceFlag(NSString *key) {
    if (!key) return NO;
    NSDictionary *values=HGAppearanceValues();
    BOOL enabled=[values[key] boolValue];
    if (!enabled || [values[@"glass.enabled"] boolValue] || ![key hasSuffix:@"Glass"] ||
        ![HGACommonGlassKeys() containsObject:key]) return enabled;
    // These two older flags also own their explicitly selected flat styles.
    return ([key isEqual:@"player.headerGlass"] && [values[@"player.headerStyle"] isEqual:@"flat"]) ||
        ([key isEqual:@"player.rightGlass"] && [values[@"player.actionStyle"] isEqual:@"flat"]);
}
double HGAppearanceNumber(NSString *key){ return [HGAppearanceValue(key) doubleValue]; }
NSString *HGAppearanceString(NSString *key){ id v=HGAppearanceValue(key); return [v isKindOfClass:NSString.class]?v:@""; }
// Liquid buttons share the Dock's chosen optical material. A non-glass Dock
// leaves the playback material in control of buttons that still use glass.
NSString *HGALiquidButtonMaterial(void) {
    NSString *dock=HGAppearanceString(@"dock.material");
    if ([dock isEqual:@"regular"] || [dock isEqual:@"clear"]) return dock;
    return [HGAppearanceString(@"player.material") isEqual:@"regular"] ? @"regular" : @"clear";
}

NSArray<NSString *> *HGVideoBlockedKeywords(void) { return HGAppearanceValue(@"video.blockedKeywords"); }
BOOL HGFlatDockStyle(void) {
    if ([HGAppearanceString(@"dock.style") isEqual:@"flat"]) return YES;
    if (HGAppearanceFlag(@"glass.enabled")) return NO;
    NSString *material=HGAppearanceString(@"dock.material");
    return [material isEqual:@"regular"] || [material isEqual:@"clear"];
}
BOOL HGFlatTopStyle(void) { return [HGAppearanceString(@"player.headerStyle") isEqual:@"flat"]; }
BOOL HGFlatPlayerStyle(void) { return [HGAppearanceString(@"player.actionStyle") isEqual:@"flat"]; }
static BOOL HGAError(NSError **error,NSString *message) { if(error)*error=[NSError errorWithDomain:@"Honggo.Appearance" code:1 userInfo:@{NSLocalizedDescriptionKey:message}]; return NO; }
static NSData *HGAConfigurationData(NSDictionary *values,NSError **error) {
    return [NSJSONSerialization dataWithJSONObject:@{@"format":@"Honggo.appearance",@"schema":@1,@"values":values}
        options:NSJSONWritingPrettyPrinted|NSJSONWritingSortedKeys error:error];
}
BOOL HGAppearanceApply(NSDictionary *values,NSError **error) {
    if(![values isKindOfClass:NSDictionary.class] || values.count==0 || values.count>HGAppearanceCatalog().count) return HGAError(error,@"外观配置内容无效。");
    NSMutableDictionary *snapshot=values.mutableCopy;
    for(id key in values) {
        id value=HGAValidatedValue(HGADefinition(key),values[key]);
        if(!value)return HGAError(error,@"存在未知设置、错误类型或超出范围的数值。");
        snapshot[key]=value;
    }
    BOOL feedFilterChanged=NO;
    @synchronized(HGALock()) {
        NSDictionary *current=HGAppearanceValues();
        BOOL keywordsDiff=snapshot[@"video.blockedKeywords"] &&
            ![current[@"video.blockedKeywords"] isEqual:snapshot[@"video.blockedKeywords"]];
        NSMutableDictionary *merged=[current mutableCopy]; [merged addEntriesFromDictionary:snapshot];
        if(snapshot[@"dock.collapseMode"]) {
            merged[@"dock.collapse"]=@([snapshot[@"dock.collapseMode"] isEqual:@"legacy"]);
        } else if(snapshot[@"dock.collapse"]) {
            if([snapshot[@"dock.collapse"] boolValue])merged[@"dock.collapseMode"]=@"legacy";
            else if([merged[@"dock.collapseMode"] isEqual:@"legacy"])merged[@"dock.collapseMode"]=@"off";
        }
        HGAUnifyLiquidMaterials(merged,snapshot[@"player.material"] && !snapshot[@"dock.material"] ? @"player.material" : @"dock.material");
        if ([merged[@"video.blockedKeywords"] count] && HGAConfigurationData(merged,nil).length>128*1024)
            return HGAError(error,@"关键词列表使配置超出 128 KiB 备份上限。请减少关键词后再保存。");
        if([merged[@"dock.hide.home"] boolValue] && [merged[@"dock.hide.theater"] boolValue] && [merged[@"dock.hide.store"] boolValue] && [merged[@"dock.hide.mine"] boolValue]) return HGAError(error,@"至少保留一个底栏导航项目。");
        BOOL prevHideFollowRec=[current[@"enabled"] boolValue] && [current[@"player.hideFollowRecommendUsers"] boolValue];
        BOOL nextHideFollowRec=[merged[@"enabled"] boolValue] && [merged[@"player.hideFollowRecommendUsers"] boolValue];
        feedFilterChanged=keywordsDiff || (prevHideFollowRec!=nextHideFollowRec);
        // One persisted dictionary, after complete validation: no partial imports.
        [NSUserDefaults.standardUserDefaults setObject:merged.copy forKey:HGAStore];
        HGACachedValues=merged.copy;
    }
    void (^notify)(void)=^{
        [NSNotificationCenter.defaultCenter postNotificationName:HGAppearanceDidChangeNotification object:nil];
        if(feedFilterChanged)
            [NSNotificationCenter.defaultCenter postNotificationName:HGVideoBlockedKeywordsDidChangeNotification object:nil];
    };
    if(NSThread.isMainThread) notify(); else dispatch_async(dispatch_get_main_queue(),notify);
    return YES;
}
BOOL HGAppearanceSet(NSString *key,id value,NSError **error) {
    if(!key || !value)return HGAError(error,@"设置不能为空。");
    if ([key isEqual:@"glass.enabled"] && HGAValid(HGADefinition(key),value) && [value boolValue]) {
        // A deliberate switch-on enables every shared surface. Imports use Apply
        // to restore the exact stored choices, including legacy per-surface settings.
        NSMutableDictionary *change=[@{@"enabled":@YES,key:value} mutableCopy];
        for(NSString *surface in HGACommonGlassKeys())change[surface]=@YES;
        if (![HGAppearanceValue(@"player.headerGlass") boolValue]) {
            change[@"player.headerStyle"]=@"glass";
            change[@"player.headerSelectionStyle"]=@"glass";
        }
        return HGAppearanceApply(change,error);
    }
    return HGAppearanceApply(@{key:value},error);
}
void HGAppearanceReset(void) { NSMutableDictionary *d=[NSMutableDictionary dictionary]; for(NSDictionary *def in HGAppearanceCatalog()) d[def[@"key"]]=def[@"default"]; HGAppearanceApply(d,nil); }
BOOL HGAppearanceEnabled(void){return HGAppearanceFlag(@"enabled");}
BOOL HGAppearanceGlassEnabled(void) {
    NSDictionary *values=HGAppearanceValues();
    return [values[@"enabled"] boolValue] && [values[@"glass.enabled"] boolValue];
}
NSDictionary *HGAppearancePreset(NSString *name) {
    NSMutableDictionary *d=[NSMutableDictionary dictionary]; for(NSDictionary *def in HGAppearanceCatalog()) d[def[@"key"]]=def[@"default"];
    d[@"video.blockedKeywords"]=HGVideoBlockedKeywords();
    d[@"player.homePreviewRepair"]=HGAppearanceValue(@"player.homePreviewRepair");
    for(NSString *key in @[@"chrome.hideStatusBar",@"chrome.statusBarCleanOnly",@"chrome.statusBarShowPaused",@"chrome.statusBarShowElsewhere"])
        d[key]=HGAppearanceValue(key);
    d[@"chrome.hideMessageRedDot"]=HGAppearanceValue(@"chrome.hideMessageRedDot");
    d[@"chrome.hideFeedSidebar"]=HGAppearanceValue(@"chrome.hideFeedSidebar");
    d[@"chrome.hideScreenshotShare"]=HGAppearanceValue(@"chrome.hideScreenshotShare");
    d[@"chrome.showTheaterPromotion"]=HGAppearanceValue(@"chrome.showTheaterPromotion");
    if([name isEqual:@"glass"] || [name isEqual:@"focus"]) {
        d[@"dock.haptics"]=@(HGAppearanceFlag(@"dock.haptics"));
        for(NSString *key in @[@"enabled",@"dock.enabled",@"dock.extra",@"player.rightGlass",@"player.headerGlass",@"player.episodeGlass",@"player.controlsGlass",@"panels.episodes",@"panels.comment",@"panels.commentFloatingBar",@"panels.commentDetachedInput",@"panels.share",@"panels.longpress",@"panels.speed"])d[key]=@YES;
        if([name isEqual:@"focus"]) {d[@"dock.collapseMode"]=@"legacy"; d[@"dock.collapse"]=@YES; d[@"dock.autoCollapse"]=@YES; for(NSString *role in @[@"avatar",@"tags",@"notice"])d[[NSString stringWithFormat:@"layout.%@.hidden",role]]=@YES; }
    }
    return d.copy;
}
NSData *HGAppearanceExport(NSError **error) { return HGAConfigurationData(HGAppearanceValues(),error); }
NSDictionary *HGAppearanceParse(NSData *data,NSError **error) {
    if(![data isKindOfClass:NSData.class] || !data.length || data.length>128*1024){HGAError(error,@"请选择不超过 128 KiB 的外观 JSON。");return nil;}
    id root=[NSJSONSerialization JSONObjectWithData:data options:0 error:error];
    if(![root isKindOfClass:NSDictionary.class] || [root count]!=3 || ![root[@"format"] isEqual:@"Honggo.appearance"] || ![root[@"schema"] isKindOfClass:NSNumber.class] || CFGetTypeID((__bridge CFTypeRef)root[@"schema"])==CFBooleanGetTypeID() || [root[@"schema"] doubleValue]!=1 || ![root[@"values"] isKindOfClass:NSDictionary.class] || ![root[@"values"] count]){HGAError(error,@"不是受支持的 Honggo 外观配置。");return nil;}
    NSMutableDictionary *d=[root[@"values"] mutableCopy];
    // R13 backups contain the retired on-screen button preference. Accept only
    // its former valid values, then discard it; it must not recreate a control.
    id oldFillButton=d[@"player.fillButton"];
    if(oldFillButton) {
        if(![oldFillButton isKindOfClass:NSString.class] ||
            ![@[@"show",@"hide"] containsObject:oldFillButton]) {
            HGAError(error,@"文件包含未知或无效的外观参数。");return nil;
        }
        [d removeObjectForKey:@"player.fillButton"];
    }
    // Ignore only retired keys from earlier appearance backups.
    [d removeObjectsForKeys:@[@"dock.tint",@"dock.selected",@"dock.normal",@"icons.enabled",@"icons.preset",@"icons.size"]];
    for(NSString *role in @[@"like",@"collect",@"comment",@"share"])
        for(NSString *state in @[@"normal",@"selected"])
            for(NSString *field in @[@"asset",@"symbol"])
                [d removeObjectForKey:[NSString stringWithFormat:@"icons.%@.%@.%@",role,state,field]];
    if(!d.count){HGAError(error,@"文件未包含可用的外观参数。");return nil;}
    for(id key in d.allKeys) {
        id value=HGAValidatedValue(HGADefinition(key),d[key]);
        if(!value){HGAError(error,@"文件包含未知或无效的外观参数。");return nil;}
        d[key]=value;
    }
    if (!d[@"glass.enabled"] && [d[@"enabled"] boolValue])d[@"glass.enabled"]=@YES;
    return d.copy;
}
