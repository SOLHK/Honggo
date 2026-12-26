// Exercise the production installer/replacements on the Objective-C runtime.
// These controlled host fixtures do not establish real Hongguo device behavior.
#import "Honggo.h"
#import "AppearancePreferences.h"
#import <objc/message.h>
#include <stdint.h>
#import <QuartzCore/QuartzCore.h>

static NSUInteger forceRequests, feedRequests, manualEntries;
static NSUInteger gameModelCreations;
static NSUInteger manualGameEntries;
static NSUInteger nativeGameInitializations;

@interface SSDialogView : UIView @end
@implementation SSDialogView @end
@interface SSStartUpInsertScreenView : UIView
@property(nonatomic,copy) void (^clickCloseAction)(void);
@end
@implementation SSStartUpInsertScreenView
- (void)closeDidClciked {self.clickCloseAction();[self.superview removeFromSuperview];}
@end

@interface HGInsertMessageFixture : NSObject
@property(nonatomic) int messageType;
@end
@implementation HGInsertMessageFixture @end
@interface SSInsertScreenRecommendService : NSObject
- (BOOL)checkMessage:(id)message shouldShowInVC:(id)page;
@end
@implementation SSInsertScreenRecommendService
- (BOOL)checkMessage:(id)message shouldShowInVC:(id)page {return page!=nil;}
@end

@interface SSBookMallLynxMarketingPopupContext : NSObject
- (NSString *)validationFailureReason;
@end
@implementation SSBookMallLynxMarketingPopupContext
- (NSString *)validationFailureReason {return nil;}
@end

@interface HGKeywordFixtureAlbum : NSObject
@property(nonatomic,copy) NSString *albumId,*albumName;
@end
@implementation HGKeywordFixtureAlbum @end
@interface HGKeywordFixtureCell : NSObject
@property(nonatomic) BOOL isRecommendPeople;
@property(nonatomic,strong) id filterableSeriesVideoData,filterableEpisodeVideoData,derivateVideoData,albumInfo,bookData,tagInfo;
@property(nonatomic,copy) NSString *title,*rawBookName,*videoDesc,*authorNickname,*bookName,*bookAbstract,*author,*text;
@property(nonatomic,copy) NSArray *cellData,*categoryList,*tags;
@end
@implementation HGKeywordFixtureCell @end
@interface SSShortVideoRecommendOutterCellChangeResult : NSObject
@property(nonatomic) BOOL hasMore;
@property(nonatomic,getter=isSuccess) BOOL success;
@property(nonatomic) NSInteger nextOffset;
@property(nonatomic,strong) HGKeywordFixtureCell *cellViewData;
@end
@implementation SSShortVideoRecommendOutterCellChangeResult @end
@interface SSShortVideoRecommendOutterListDataSource : NSObject
@property(nonatomic) BOOL hasMore;
@property(nonatomic) NSInteger nextOffset;
@property(nonatomic,strong) NSMutableArray *replies,*requestedOffsets;
@property(nonatomic,strong) NSArray *built;
- (void)reqVideoDataIfNeedWithCellViewDataArr:(NSArray *)cells beforeBuild:(void (^)(void))before completion:(void (^)(void))done;
@end
@implementation SSShortVideoRecommendOutterListDataSource
- (NSInteger)nextLoadMoreCellId { return 75; }
- (BOOL)canHandleVideoFeedCellViewData:(id)cell { return [cell isKindOfClass:HGKeywordFixtureCell.class]; }
- (BOOL)isRecommendPeopleCellViewData:(id)cell {
    return [cell isKindOfClass:HGKeywordFixtureCell.class] && ((HGKeywordFixtureCell *)cell).isRecommendPeople;
}
- (void)updatePagingWithCellChangeResult:(SSShortVideoRecommendOutterCellChangeResult *)result {
    self.nextOffset=result.nextOffset;self.hasMore=result.hasMore;
}
- (void)requestLoadMoreDataWithCellId:(NSInteger)cellId completion:(void (^)(id))completion {
    [self.requestedOffsets addObject:@(self.nextOffset)];
    id result=self.replies.firstObject;
    if(result)[self.replies removeObjectAtIndex:0];
    completion(result);
}
- (void)reqVideoDataIfNeedWithCellViewDataArr:(NSArray *)cells beforeBuild:(void (^)(void))before completion:(void (^)(void))done {
    self.built=cells;if(before)before();if(done)done();
}
@end
@interface SSVideoFeedContainerViewController : UIViewController
@property(nonatomic,strong) id currentVideoFeedListDataSource;
@property(nonatomic) BOOL videoFeedRefreshing;
@property(nonatomic) NSUInteger reloads;
@end
@implementation SSVideoFeedContainerViewController
- (void)feedHostDidAppear {}
- (void)feedHostWillDisappearForReason:(NSUInteger)reason {}
- (void)videoListVCContextFinishRefreshingData:(id)context {self.videoFeedRefreshing=NO;}
- (void)commonRefreshPageWithReloadPage:(BOOL)reload clientReqType:(int)type withCallBack:(void (^)(void))callback {
    if(reload && type==1)self.reloads++;
}
@end

@interface BDADShortVideoCommonAdManager : NSObject
@property(nonatomic) NSUInteger cacheLookups;
@property(nonatomic) NSUInteger requests;
- (BOOL)checkHomePageAdBasicReqRulesWithEpisodeIndex:(NSInteger)index;
- (BOOL)shouldRequestShortVideoAd;
- (BOOL)shouldRequestPauseAd;
- (BOOL)shouldRequestPatchAd;
- (NSString *)homepageCard:(NSString *)card cached:(BOOL)cached;
@end
@implementation BDADShortVideoCommonAdManager
- (BOOL)checkHomePageAdBasicReqRulesWithEpisodeIndex:(NSInteger)index {return index>0;}
- (BOOL)shouldRequestShortVideoAd {return YES;}
- (BOOL)shouldRequestPauseAd {return YES;}
- (BOOL)shouldRequestPatchAd {return YES;}
- (NSString *)homepageCard:(NSString *)card cached:(BOOL)cached {
    if (![self checkHomePageAdBasicReqRulesWithEpisodeIndex:3]) return nil;
    self.cacheLookups++;
    if (!cached) self.requests++;
    return card;
}
@end

@interface BDADShortVideoAdStrategyImp : NSObject
- (BOOL)shouldRequestShortVideoAd:(NSInteger)scene adType:(NSInteger)type;
- (BOOL)shouldRequestShortVideoAd:(NSInteger)scene;
- (BOOL)shouldRequestPauseAd:(NSInteger)scene;
- (BOOL)shouldRequestPatchAd:(NSInteger)scene;
@end
@implementation BDADShortVideoAdStrategyImp
- (BOOL)shouldRequestShortVideoAd:(NSInteger)scene adType:(NSInteger)type { return scene==1 && type>=0; }
- (BOOL)shouldRequestShortVideoAd:(NSInteger)scene {return scene>=0;}
- (BOOL)shouldRequestPauseAd:(NSInteger)scene {return scene>=0;}
- (BOOL)shouldRequestPatchAd:(NSInteger)scene {return scene>=0;}
@end

@interface BDADShortVideoNewManager : NSObject
- (BOOL)isDisableRequestAd:(NSInteger)adType reason:(id *)reason;
- (BOOL)isEnableAd:(NSInteger)adType reason:(id *)reason;
@end
@implementation BDADShortVideoNewManager
- (BOOL)isDisableRequestAd:(NSInteger)adType reason:(id *)reason {
    if(reason)*reason=@"nativeAllowed";
    return NO;
}
- (BOOL)isEnableAd:(NSInteger)adType reason:(id *)reason {
    if(reason)*reason=@"nativeAllowed";
    return YES;
}
@end

@interface SSBizVideoAdInsertMaterielData : NSObject
@property(nonatomic) BOOL isInShortVideoHomePage;
@end
@implementation SSBizVideoAdInsertMaterielData @end
@interface HGAdSubMaterielFixture : SSBizVideoAdInsertMaterielData @end
@implementation HGAdSubMaterielFixture @end
@interface HGAdContextFixture : NSObject
@property(nonatomic) NSInteger sceneType;
@end
@implementation HGAdContextFixture @end
@interface HGAdContentFixture : NSObject
@property(nonatomic,strong) HGAdContextFixture *context;
@end
@implementation HGAdContentFixture @end
@interface HGAdMaterialFixture : NSObject
@property(nonatomic,strong) HGAdContentFixture *contentModel;
@end
@implementation HGAdMaterialFixture @end
@interface SSShortVideoInsertModel : NSObject
@property(nonatomic,strong) HGAdMaterialFixture *materielData;
@end
@implementation SSShortVideoInsertModel @end
@interface BDADShortVideoContainerPropAccessor : NSObject
+ (BOOL)shouldSkipCopyPortraitAdsOnEnterLandscapeWithContext:(id)context;
@end
@implementation BDADShortVideoContainerPropAccessor
+ (BOOL)shouldSkipCopyPortraitAdsOnEnterLandscapeWithContext:(id)context {return NO;}
@end
@interface SSShortVideoUUIDInsertItem : NSObject
@property(nonatomic,strong) id insertModel;
@end
@implementation SSShortVideoUUIDInsertItem @end
@interface SSEcomForceAdData : NSObject @end
@implementation SSEcomForceAdData @end
@interface HGHomepageInsertFixture : NSObject
@property(nonatomic,copy) NSArray *batch;
- (NSInteger)insertModelArr:(NSArray *)items;
- (NSInteger)insertItemArr:(NSArray *)items;
@property(nonatomic) NSUInteger accepted;
- (NSInteger)insertModel:(id)model videoIndex:(NSInteger)index isAfter:(BOOL)after;
- (NSInteger)insertModel:(id)model videoDataModelUUID:(NSInteger)uuid;
@end
@implementation HGHomepageInsertFixture
- (NSInteger)insertModelArr:(NSArray *)items { self.batch=items; return 7; }
- (NSInteger)insertItemArr:(NSArray *)items { self.batch=items; return 8; }
- (NSInteger)insertModel:(id)model videoIndex:(NSInteger)index isAfter:(BOOL)after {
    self.accepted++;return index;
}
- (NSInteger)insertModel:(id)model videoDataModelUUID:(NSInteger)uuid {
    self.accepted++;return uuid;
}
@end
@interface FQVShortVideoListVCInsertComponent : HGHomepageInsertFixture @end
@implementation FQVShortVideoListVCInsertComponent @end
@interface FQVShortVideoListVCLandSpaceInsertComponent : HGHomepageInsertFixture @end
@implementation FQVShortVideoListVCLandSpaceInsertComponent @end
@interface SSVideoSeriesFeedSideBarViewController : UIViewController
@property(nonatomic, strong) id gameEntranceData;
@property(nonatomic, copy) NSArray *cellList;
@property(nonatomic, copy) NSArray *functionModelList;
@end
@implementation SSVideoSeriesFeedSideBarViewController
@end

@interface SSVideoSeriesFeedSideBarV725ViewController : UIViewController
@property(nonatomic, copy) NSArray *cellList;
- (BOOL)showsGameSection;
@end
@implementation SSVideoSeriesFeedSideBarV725ViewController
- (BOOL)showsGameSection { return YES; }
@end

@interface SSMyUser621SideBarViewController : UIViewController
@property(nonatomic, copy) NSArray *componentsLayout;
@property(nonatomic, copy) NSArray *models;
@property(nonatomic, copy) NSArray *functionEntryTitles;
@property(nonatomic, copy) NSArray *functionEntryIcons;
@property(nonatomic, copy) NSArray *functionEntryDarkIcons;
@end
@implementation SSMyUser621SideBarViewController
@end

@interface SSVideoSeriesFeedSideBarFunctionItemModel : NSObject
@property(nonatomic,copy) NSString *titleString;
@end
@implementation SSVideoSeriesFeedSideBarFunctionItemModel @end

@interface SSBubbleConfigFixture : NSObject
@property(nonatomic,copy) NSString *text;
@end
@implementation SSBubbleConfigFixture @end

@interface SSBubbleView : UIView
@property(nonatomic,strong) UILabel *contentLabel;
@property(nonatomic,strong) id config;
@property(nonatomic) NSUInteger queueShows;
@property(nonatomic) NSUInteger contextShows;
- (BOOL)shouldDisplay:(id)ctx;
- (void)showInGuideQueue:(id)queue;
- (void)showWithContext:(id)ctx;
- (void)setupWithConfig:(id)config;
@end
@implementation SSBubbleView
- (BOOL)shouldDisplay:(id)ctx { (void)ctx; return YES; }
- (void)showInGuideQueue:(id)queue { (void)queue; self.queueShows++; }
- (void)showWithContext:(id)ctx { (void)ctx; self.contextShows++; }
- (void)setupWithConfig:(id)config {
    self.config = config;
    if (!self.contentLabel) {
        self.contentLabel = [[UILabel alloc] initWithFrame:self.bounds];
        [self addSubview:self.contentLabel];
    }
    if ([config isKindOfClass:SSBubbleConfigFixture.class])
        self.contentLabel.text = [(SSBubbleConfigFixture *)config text];
}
@end

@interface SSShortVideoQuestionnaireCardModel : NSObject
@property(nonatomic,copy) NSString *title;
@property(nonatomic,strong) NSDictionary *questionnaireData;
@end
@implementation SSShortVideoQuestionnaireCardModel @end

@interface SSBizVideoScanShoppingService : NSObject
@property(nonatomic) BOOL shareEnabled;
@property(nonatomic) NSUInteger systemScreenshotCallbacks;
@property(nonatomic) NSUInteger searchCards;
@property(nonatomic) NSUInteger shareActions;
@property(nonatomic) NSUInteger manualSearches;
- (BOOL)enableVideoSearch;
- (BOOL)enableVideoScreenshotShare;
- (void)startScanSearchBySceneSnapShot;
- (BOOL)openPicSearch;
@end
@implementation SSBizVideoScanShoppingService
- (instancetype)init {
    if ((self = [super init]))
        [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(startScanSearchBySceneSnapShot)
            name:UIApplicationUserDidTakeScreenshotNotification object:nil];
    return self;
}
- (BOOL)enableVideoSearch { return YES; }
- (BOOL)enableVideoScreenshotShare { return self.shareEnabled; }
- (void)startScanSearchBySceneSnapShot {
    self.systemScreenshotCallbacks++;
    if ([self enableVideoSearch]) self.searchCards++;
    if ([self enableVideoScreenshotShare]) self.shareActions++;
}
- (BOOL)openPicSearch { self.manualSearches++; return YES; }
@end

@interface SSUGCleanScreenshotHelper : NSObject
- (BOOL)canSearchWithService:(SSBizVideoScanShoppingService *)service;
@end
@implementation SSUGCleanScreenshotHelper
- (BOOL)canSearchWithService:(SSBizVideoScanShoppingService *)service { return [service enableVideoSearch]; }
@end

// Configure host classification outcomes without duplicating its JSON parser.
@interface SSNaturalAdData : NSObject
@property(nonatomic) NSInteger forceWatchTime;
@property(nonatomic) BOOL gameAfterParsing;
@property(nonatomic, getter=isGameContent) BOOL gameContent;
@property(nonatomic) NSUInteger parseCalls;
- (void)parseGameDict;
@end
@implementation SSNaturalAdData
- (id)createInsertView { return nil; }
- (void)parseGameDict {
    self.parseCalls++;
    self.gameContent = self.gameAfterParsing;
}
@end

@interface HGUnexpectedNaturalAdData : SSNaturalAdData
@end
@implementation HGUnexpectedNaturalAdData
- (void)parseGameDict {
    self.parseCalls++;
    self.gameContent = YES;
}
@end

@interface SSNaturalAdManager : NSObject
@property(nonatomic) NSUInteger originalCalls;
@property(nonatomic) BOOL originalResult;
@property(nonatomic, strong) id lastArgument;
- (BOOL)tryInsertDataToSaaS:(id)data;
@end
@implementation SSNaturalAdManager
- (BOOL)tryInsertDataToSaaS:(id)data {
    self.originalCalls++;
    self.lastArgument = data;
    return self.originalResult;
}
@end

@interface SSGameService : NSObject
- (void)enterGame:(id)game;
@end
@implementation SSGameService
- (void)enterGame:(id)game { if (game) manualGameEntries++; }
@end

@interface SSShortVideoFeedDirectGameFeedPageHost : NSObject
@property(nonatomic, getter=isCurrentDisplaying) BOOL currentDisplaying;
@property(nonatomic, weak) id contentModel;
@end
@implementation SSShortVideoFeedDirectGameFeedPageHost
@end

@interface SSShortVideoFeedDirectGameSeriesEndInsertHost : SSShortVideoFeedDirectGameFeedPageHost
@end
@implementation SSShortVideoFeedDirectGameSeriesEndInsertHost
@end

@interface HGUnknownGameHost : SSShortVideoFeedDirectGameFeedPageHost
@end
@implementation HGUnknownGameHost
@end

@interface SSShortVideoFeedDirectGameContentView : UIView
@property(nonatomic) NSUInteger bindCalls;
@property(nonatomic) BOOL hiddenAtNativeBind;
@property(nonatomic) BOOL detachedAtNativeBind;
@property(nonatomic) BOOL hiddenAfterInitialization;
@property(nonatomic, strong) id boundModel;
@property(nonatomic, strong) UIView *defaultCTA;
- (void)bindContentModel:(id)model;
- (void)resetContent;
@end
@implementation SSShortVideoFeedDirectGameContentView
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        nativeGameInitializations++;
        // Native construction creates default content before any model bind.
        self.defaultCTA = [[UIView alloc] initWithFrame:self.bounds];
        self.defaultCTA.backgroundColor = UIColor.redColor;
        [self addSubview:self.defaultCTA];
    }
    return self;
}
- (void)resetContent {
    self.boundModel = nil;
    self.backgroundColor = UIColor.clearColor;
}
- (void)bindContentModel:(id)model {
    // The original bind must inherit the constructor's visibility, including
    // when a reused view resets its content before accepting another model.
    self.hiddenAtNativeBind = self.hidden;
    self.detachedAtNativeBind = self.superview == nil;
    self.bindCalls++;
    [self resetContent];
    self.boundModel = model;
    self.backgroundColor = UIColor.redColor;
}
@end

@interface SSShortVideoFeedDirectGameContentModel : NSObject
@property(nonatomic, strong) SSShortVideoFeedDirectGameFeedPageHost *host;
@property(nonatomic) BOOL displaying;
@property(nonatomic, getter=isInvalidated) BOOL invalidated;
@property(nonatomic) NSUInteger displayCalls;
@property(nonatomic) NSUInteger removalCalls;
- (void)modelDidDisplay;
- (void)handleTerminalFailureWithReason:(NSString *)reason;
- (UIView *)createInsertView;
@end
@implementation SSShortVideoFeedDirectGameContentModel
- (void)modelDidDisplay {
    self.displayCalls++;
    if (!self.invalidated) self.displaying = YES;
}
- (void)handleTerminalFailureWithReason:(NSString *)reason {
    self.removalCalls++;
    self.invalidated = YES;
}
- (UIView *)createInsertView {
    SSShortVideoFeedDirectGameContentView *view = [[SSShortVideoFeedDirectGameContentView alloc]
        initWithFrame:CGRectMake(0, 0, 32, 32)];
    view.hiddenAfterInitialization = view.hidden;
    [view bindContentModel:self];
    return view;
}
@end

// Controlled callers replay the two native wrapper orders. The mixed feed's
// content wrapper forwards setDataModel: to the common bind represented here.
@interface FQVShortVideoFeedPageCellView : UIView
@property(nonatomic, strong) SSShortVideoFeedDirectGameContentModel *model;
@property(nonatomic, strong) SSShortVideoFeedDirectGameContentView *gameView;
- (void)refreshUI;
@end
@implementation FQVShortVideoFeedPageCellView
- (void)refreshUI {
    self.gameView = [[SSShortVideoFeedDirectGameContentView alloc] initWithFrame:self.bounds];
    self.gameView.hiddenAfterInitialization = self.gameView.hidden;
    if (self.model.isInvalidated) [self.gameView resetContent];
    else [self.gameView bindContentModel:self.model];
    [self addSubview:self.gameView];
}
@end

@interface FQVShortVideoPageListCellView : UIView
@property(nonatomic, strong) SSShortVideoFeedDirectGameContentModel *model;
@property(nonatomic, strong) SSShortVideoFeedDirectGameContentView *gameView;
- (void)refreshUI;
@end
@implementation FQVShortVideoPageListCellView
- (void)refreshUI {
    self.gameView = (SSShortVideoFeedDirectGameContentView *)[self.model createInsertView];
    [self addSubview:self.gameView];
}
@end

static BOOL HGGameWrapperHasRedPixel(UIView *wrapper) {
    unsigned char pixel[4] = {0};
    CGColorSpaceRef colors = CGColorSpaceCreateDeviceRGB();
    CGContextRef context = CGBitmapContextCreate(pixel, 1, 1, 8, 4, colors,
        kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
    CGContextTranslateCTM(context, -16, -16);
    [wrapper.layer renderInContext:context];
    BOOL red = pixel[0] > 200 && pixel[1] < 30 && pixel[2] < 30;
    CGContextRelease(context);
    CGColorSpaceRelease(colors);
    return red;
}

static SSShortVideoFeedDirectGameContentModel *HGDisplayingGame(Class hostType) {
    SSShortVideoFeedDirectGameContentModel *model = [SSShortVideoFeedDirectGameContentModel new];
    model.host = [hostType new];
    model.host.currentDisplaying = YES;
    model.host.contentModel = model;
    [model modelDidDisplay];
    return model;
}

@interface SSVideoMiniGameService : NSObject
- (id)createFeedPageDataModelWithCellViewData:(id)cell listVCContext:(id)context;
- (id)createDirectGameContentModelWithCellViewData:(id)cell source:(NSInteger)source host:(id)host;
@end
@implementation SSVideoMiniGameService
- (id)createFeedPageDataModelWithCellViewData:(id)cell listVCContext:(id)context {
    gameModelCreations++; return cell;
}
- (id)createDirectGameContentModelWithCellViewData:(id)cell source:(NSInteger)source host:(id)host {
    return cell;
}
@end

@interface SSBizVideoABTestHelper : NSObject
+ (BOOL)enableSeriesEndDirectGame;
@end
@implementation SSBizVideoABTestHelper
+ (BOOL)enableSeriesEndDirectGame { return YES; }
@end

// Replay the observed f599be0 -> f599bfc nil guard before append, keeping
// neighboring drama entries. This is a controlled caller, not the host binary.
static NSArray *HGGameFeedFixture(SSVideoMiniGameService *service) {
    NSMutableArray *models = [NSMutableArray array];
    for (NSString *cell in @[@"drama-1", @"game-legacy", @"game-native", @"drama-2"]) {
        id model = [cell hasPrefix:@"game-"] ?
            [service createFeedPageDataModelWithCellViewData:cell listVCContext:@"context"] : cell;
        if (model) [models addObject:model];
    }
    return models;
}

@interface SSBizVideoAdABTestHelper : NSObject
+ (BOOL)enableEcomForceCard;
@end
@implementation SSBizVideoAdABTestHelper
+ (BOOL)enableEcomForceCard { forceRequests++; return YES; }
@end

@interface SSShortVideoLiveService : NSObject
- (id)createFeedLiveInsertModelWithRoomModel:(id)room;
- (id)createDirectLiveRoomInnerListWithParamsMaker:(id)params;
@end
@implementation SSShortVideoLiveService
- (id)createFeedLiveInsertModelWithRoomModel:(id)room { return room; }
- (id)createDirectLiveRoomInnerListWithParamsMaker:(id)params { return params; }
@end

@interface SSShortVideoRecommendOutterListDataSource (HGLiveCardFixture)
- (id)liveFeedDataModelWithCellViewData:(id)cell;
- (id)videoDataModelWithCellViewData:(id)cell;
@end
@implementation SSShortVideoRecommendOutterListDataSource (HGLiveCardFixture)
- (id)liveFeedDataModelWithCellViewData:(id)cell { return cell; }
- (id)videoDataModelWithCellViewData:(id)cell { return cell; }
@end

@interface IESLiveUGBenefitCouponFragment : NSObject
- (BOOL)shouldShowBalanceCouponPopup;
- (BOOL)shouldShowExpansionCouponPopup;
@end
@implementation IESLiveUGBenefitCouponFragment
- (BOOL)shouldShowBalanceCouponPopup { return YES; }
- (BOOL)shouldShowExpansionCouponPopup { return YES; }
@end

@interface SSCouponPopupFrequencyHelper : NSObject
+ (BOOL)canShowPopup:(id)popup;
@end
@implementation SSCouponPopupFrequencyHelper
+ (BOOL)canShowPopup:(id)popup { return popup != nil; }
@end

@interface BDADBackPatchAdService : NSObject
- (BOOL)shouldShowAdWithContext:(id)context;
- (BOOL)shouldRequestAdWithPlaybackTime:(double)time duration:(double)duration context:(id)context;
@end
@implementation BDADBackPatchAdService
- (BOOL)shouldShowAdWithContext:(id)context { return context != nil; }
- (BOOL)shouldRequestAdWithPlaybackTime:(double)time duration:(double)duration context:(id)context {
    return time < duration && context != nil;
}
@end

@interface BDADPlotTouchAdService : NSObject
- (BOOL)canShowPlotAdWithContext:(id)context;
- (BOOL)canRequestAdWithPlaybackTime:(double)time context:(id)context;
@end
@implementation BDADPlotTouchAdService
- (BOOL)canShowPlotAdWithContext:(id)context { return context != nil; }
- (BOOL)canRequestAdWithPlaybackTime:(double)time context:(id)context { return time > 0 && context != nil; }
@end

@interface BDADShortVideoSideBarPatchSwitchComponent : NSObject
- (BOOL)isAvailableWithCtx:(id)context;
- (BOOL)shouldShowWithCtx:(id)context;
@end
@implementation BDADShortVideoSideBarPatchSwitchComponent
- (BOOL)isAvailableWithCtx:(id)context { return context != nil; }
- (BOOL)shouldShowWithCtx:(id)context { return [self isAvailableWithCtx:context]; }
@end

@interface SSShortVideoAdService : NSObject
- (BOOL)shouldDisableCurrentShortVideoFeedAdByBizRulesWithContext:(id)context;
- (void)enterLiveRoom;
@end
@implementation SSShortVideoAdService
- (BOOL)shouldDisableCurrentShortVideoFeedAdByBizRulesWithContext:(id)context {
    feedRequests++; return NO;
}
- (void)enterLiveRoom { manualEntries++; }
@end

@interface SSWelfareShortVideoPendantManager : NSObject
@property(nonatomic) NSUInteger showCalls;
@property(nonatomic) NSUInteger resumeCalls;
@property(nonatomic) NSUInteger hoverCalls;
@property(nonatomic) NSUInteger kmpTriggerCalls;
- (void)tryShowPendant;
- (void)showAfterHidingTemp;
- (void)addHoverView;
- (BOOL)shouldUseKmpShortVideoPendant;
- (void)triggerKmpPendantIfNeededWithAttachView:(id)view;
- (BOOL)isCommonCouldShowBubbleWithType:(NSUInteger)type;
- (BOOL)tryDisplayContinueShortVideoTaskEdgeBubble;
- (BOOL)tryDisplayRedPacketSplitEdgeBubble;
@end
@implementation SSWelfareShortVideoPendantManager
- (void)tryShowPendant { self.showCalls++; }
- (void)showAfterHidingTemp { self.resumeCalls++; }
- (void)addHoverView { self.hoverCalls++; }
- (BOOL)shouldUseKmpShortVideoPendant { return YES; }
- (void)triggerKmpPendantIfNeededWithAttachView:(id)view { if (view) self.kmpTriggerCalls++; }
- (BOOL)isCommonCouldShowBubbleWithType:(NSUInteger)type { return type < 100; }
- (BOOL)tryDisplayContinueShortVideoTaskEdgeBubble { return YES; }
- (BOOL)tryDisplayRedPacketSplitEdgeBubble { return YES; }
@end

@interface SSWelfareGlobalPendantManager : NSObject
@property(nonatomic) NSUInteger showCalls;
@property(nonatomic) NSUInteger resumeCalls;
@property(nonatomic) NSUInteger hoverCalls;
@property(nonatomic) NSUInteger kmpTriggerCalls;
- (void)tryShowPendant;
- (void)showAfterHidingTemp;
- (void)addHoverView;
- (BOOL)shouldUseKmpGlobalPendant;
- (void)triggerKmpPendantIfNeededWithAttachView:(id)view;
- (BOOL)isCommonCouldShowBubble;
- (BOOL)tryShowRedpackSplitLoginPendantGuideBubble;
- (BOOL)tryShowFirstSmallTakeCashPendantGuideBubble;
- (BOOL)tryShowTreasureBoxPendantBubbleWithConfig:(id)config;
@end
@implementation SSWelfareGlobalPendantManager
- (void)tryShowPendant { self.showCalls++; }
- (void)showAfterHidingTemp { self.resumeCalls++; }
- (void)addHoverView { self.hoverCalls++; }
- (BOOL)shouldUseKmpGlobalPendant { return YES; }
- (void)triggerKmpPendantIfNeededWithAttachView:(id)view { if (view) self.kmpTriggerCalls++; }
- (BOOL)isCommonCouldShowBubble { return YES; }
- (BOOL)tryShowRedpackSplitLoginPendantGuideBubble { return YES; }
- (BOOL)tryShowFirstSmallTakeCashPendantGuideBubble { return YES; }
- (BOOL)tryShowTreasureBoxPendantBubbleWithConfig:(id)config { return config != nil; }
@end

@interface SSWelfareListenPendantManager : NSObject
@property(nonatomic) NSUInteger hoverCalls;
@property(nonatomic) NSUInteger kmpTriggerCalls;
- (BOOL)canShowPendantInVC:(Class)vcClass;
- (void)addHoverView;
- (BOOL)shouldUseKmpListenPendant;
- (void)triggerKmpPendantIfNeededWithAttachView:(id)view;
@end
@implementation SSWelfareListenPendantManager
- (BOOL)canShowPendantInVC:(Class)vcClass { return vcClass != Nil; }
- (void)addHoverView { self.hoverCalls++; }
- (BOOL)shouldUseKmpListenPendant { return YES; }
- (void)triggerKmpPendantIfNeededWithAttachView:(id)view { if (view) self.kmpTriggerCalls++; }
@end

@interface SSWelfareGoldCoinPendantManager : NSObject
@property(nonatomic) NSUInteger ecomShowCalls;
- (BOOL)enableExecuteWithEnterFrom:(id)enterFrom;
- (void)tryShowEcomDetailPendant:(id)view;
@end
@implementation SSWelfareGoldCoinPendantManager
- (BOOL)enableExecuteWithEnterFrom:(id)enterFrom { return enterFrom != nil; }
- (void)tryShowEcomDetailPendant:(id)view { if (view) self.ecomShowCalls++; }
@end

@interface SSWelfareKmpPendantAdapter : NSObject
- (BOOL)shouldRequestAnyKmpPendant;
- (BOOL)shouldUseKmpPendant:(id)event;
@end
@implementation SSWelfareKmpPendantAdapter
- (BOOL)shouldRequestAnyKmpPendant { return YES; }
- (BOOL)shouldUseKmpPendant:(id)event { return event != nil; }
@end

@interface SSWelfarePendant : NSObject
@property(nonatomic, strong) UIView *pendantView;
@property(nonatomic) NSUInteger attachCalls;
@property(nonatomic) NSUInteger appearCalls;
@property(nonatomic) NSUInteger subviewShowCalls;
@property(nonatomic) NSUInteger bubbleCalls;
@property(nonatomic) NSUInteger tipCalls;
- (void)attachTo:(UIView *)container;
- (void)appearWithAnimation;
- (void)showPendantSubViewsIfNeed;
- (void)showEdgeBubbleWithConfig:(id)config;
- (void)showTipsWithConfig:(id)config;
@end
@implementation SSWelfarePendant
- (void)attachTo:(UIView *)container {
    self.attachCalls++;
    if (self.pendantView && container) [container addSubview:self.pendantView];
}
- (void)appearWithAnimation { self.appearCalls++; }
- (void)showPendantSubViewsIfNeed { self.subviewShowCalls++; }
- (void)showEdgeBubbleWithConfig:(id)config { if (config) self.bubbleCalls++; }
- (void)showTipsWithConfig:(id)config { if (config) self.tipCalls++; }
@end

@interface SSCyberStudioPendant : SSWelfarePendant
@end
@implementation SSCyberStudioPendant
@end

@interface SSCyberStudioPendantAssembleView : UIView
@property(nonatomic, strong) id components;
@property(nonatomic) NSUInteger updateCalls;
- (instancetype)initWithComponets:(id)components;
- (instancetype)initWithFrame:(CGRect)frame andComponets:(id)components;
- (void)updateWithState:(id)state;
@end
@implementation SSCyberStudioPendantAssembleView
- (instancetype)initWithComponets:(id)components {
    return [self initWithFrame:CGRectMake(0, 0, 32, 32) andComponets:components];
}
- (instancetype)initWithFrame:(CGRect)frame andComponets:(id)components {
    self = [super initWithFrame:frame];
    if (self) {
        _components = components;
        self.backgroundColor = UIColor.redColor;
    }
    return self;
}
- (void)updateWithState:(id)state {
    if (state) self.updateCalls++;
}
- (UIView *)hitTest:(CGPoint)point withEvent:(UIEvent *)event {
    return [self pointInside:point withEvent:event] ? self : nil;
}
- (BOOL)pointInside:(CGPoint)point withEvent:(UIEvent *)event {
    (void)event;
    return CGRectContainsPoint(self.bounds, point);
}
@end

@interface SSPendantAssembleView : UIView
@property(nonatomic, strong) id components;
@property(nonatomic) NSUInteger updateCalls;
- (instancetype)initWithComponets:(id)components;
- (instancetype)initWithFrame:(CGRect)frame andComponets:(id)components;
- (void)updateWithState:(id)state;
@end
@implementation SSPendantAssembleView
- (instancetype)initWithComponets:(id)components {
    return [self initWithFrame:CGRectMake(0, 0, 32, 32) andComponets:components];
}
- (instancetype)initWithFrame:(CGRect)frame andComponets:(id)components {
    self = [super initWithFrame:frame];
    if (self) {
        _components = components;
        self.backgroundColor = UIColor.redColor;
    }
    return self;
}
- (void)updateWithState:(id)state {
    if (state) self.updateCalls++;
}
- (UIView *)hitTest:(CGPoint)point withEvent:(UIEvent *)event {
    return [self pointInside:point withEvent:event] ? self : nil;
}
- (BOOL)pointInside:(CGPoint)point withEvent:(UIEvent *)event {
    (void)event;
    return CGRectContainsPoint(self.bounds, point);
}
@end

@interface SSWelfareRedPacketPopupAdapter : NSObject
- (BOOL)couldShowRedPacket;
- (BOOL)shouldForceShow:(id)params;
@end
@implementation SSWelfareRedPacketPopupAdapter
- (BOOL)couldShowRedPacket { return YES; }
- (BOOL)shouldForceShow:(id)params { return params != nil; }
@end

@interface SSWelfareForcePopupBigRedPacketKmpBridgeImp : NSObject
- (BOOL)popupBigRedPacketForceTaskKey:(id)taskKey;
@end
@implementation SSWelfareForcePopupBigRedPacketKmpBridgeImp
- (BOOL)popupBigRedPacketForceTaskKey:(id)taskKey { return taskKey != nil; }
@end

@interface SSWelfarePopupReachAdapter : NSObject
@property(nonatomic) NSUInteger topVCEventCalls;
@property(nonatomic) NSUInteger scenePopupCalls;
- (BOOL)couldShowPopup;
- (void)fireTopVCPopupEvent:(id)event;
- (void)triggerScenePopup:(id)scene;
@end
@implementation SSWelfarePopupReachAdapter
- (BOOL)couldShowPopup { return YES; }
- (void)fireTopVCPopupEvent:(id)event { if (event) self.topVCEventCalls++; }
- (void)triggerScenePopup:(id)scene { if (scene) self.scenePopupCalls++; }
@end

@interface SSWelfareDailySignInPopupManager : NSObject
- (BOOL)couldDailySignInPopupShow;
@end
@implementation SSWelfareDailySignInPopupManager
- (BOOL)couldDailySignInPopupShow { return YES; }
@end

@interface SSWelfareKMPIcePopupService : NSObject
- (BOOL)shouldShowIcePopupWithKey:(id)key position:(id)position;
@end
@implementation SSWelfareKMPIcePopupService
- (BOOL)shouldShowIcePopupWithKey:(id)key position:(id)position { return key != nil && position != nil; }
@end

@interface SSWelfareLoginOptHalfScreenPopupManager : NSObject
- (BOOL)tryShowLoginOptHalfScreenPopup;
@end
@implementation SSWelfareLoginOptHalfScreenPopupManager
- (BOOL)tryShowLoginOptHalfScreenPopup { return YES; }
@end

@interface SSWelfareShortVideoCollectTaskPopupHandler : NSObject
- (BOOL)tryShowCollectTaskRemindPopup;
@end
@implementation SSWelfareShortVideoCollectTaskPopupHandler
- (BOOL)tryShowCollectTaskRemindPopup { return YES; }
@end

@interface SSWelfareExitWPageLocatePopupResourceHandler : NSObject
- (BOOL)canDisplayExitWalfarePageLocatePopup;
- (BOOL)canDisplayExitWalfarePageLocatePopup:(NSInteger)scene;
- (BOOL)canShowExitWPageLocatePopup:(NSInteger)scene;
@end
@implementation SSWelfareExitWPageLocatePopupResourceHandler
- (BOOL)canDisplayExitWalfarePageLocatePopup { return YES; }
- (BOOL)canDisplayExitWalfarePageLocatePopup:(NSInteger)scene { return scene >= 0; }
- (BOOL)canShowExitWPageLocatePopup:(NSInteger)scene { return scene >= 0; }
@end

// Deliberately incompatible ABI: the installer must preserve this implementation.
@interface SSBizVideoAdCommonAdClient : NSObject
- (NSInteger)shouldRequestShortVideoAd:(id)context;
@end
@implementation SSBizVideoAdCommonAdClient
- (NSInteger)shouldRequestShortVideoAd:(id)context { return 42; }
@end

// These paths intentionally exercise different callback contracts. They are
// controlled fixtures, not a reconstruction of the host's playback state machine.
typedef NS_ENUM(NSUInteger, HGPatchFixturePath) {
    HGPatchFixtureSynchronous,
    HGPatchFixtureEarlyDecline,
    HGPatchFixtureDeferred,
};

@interface SSBizVideoPatchAdService : NSObject
@property(nonatomic) HGPatchFixturePath fixturePath;
@property(nonatomic) NSUInteger originalCalls;
@property(nonatomic, strong) NSMutableArray<NSString *> *lifecycle;
@property(nonatomic, strong) id receivedContext;
@property(nonatomic, strong) id receivedSeries;
@property(nonatomic, strong) id receivedVideo;
@property(nonatomic) double receivedTime;
@property(nonatomic) SEL receivedSelector;
@property(nonatomic) uintptr_t receivedReady;
@property(nonatomic) uintptr_t receivedRemove;
@property(nonatomic, strong) NSThread *receivedThread;
- (BOOL)shouldSkipPatchAdWithContext:(id)context;
- (void)showPatchAdViewWithContext:(id)context seriesId:(id)series vId:(id)video
    currentTime:(double)time patchAdViewReadyBlock:(void (^)(id))ready removeBlock:(void (^)(void))remove;
@end
@implementation SSBizVideoPatchAdService
- (instancetype)init {
    if ((self = [super init])) _lifecycle = [NSMutableArray array];
    return self;
}
- (BOOL)shouldSkipPatchAdWithContext:(id)context { return NO; }
- (void)showPatchAdViewWithContext:(id)context seriesId:(id)series vId:(id)video
    currentTime:(double)time patchAdViewReadyBlock:(void (^)(id))ready removeBlock:(void (^)(void))remove {
    self.originalCalls++;
    self.receivedContext = context;
    self.receivedSeries = series;
    self.receivedVideo = video;
    self.receivedTime = time;
    self.receivedSelector = _cmd;
    self.receivedReady = (uintptr_t)(__bridge void *)ready;
    self.receivedRemove = (uintptr_t)(__bridge void *)remove;
    self.receivedThread = NSThread.currentThread;
    [self.lifecycle addObject:@"entry"];
    if (self.fixturePath == HGPatchFixtureEarlyDecline) {
        [self.lifecycle addObject:@"decline"];
        [self.lifecycle addObject:@"return"];
        return;
    }
    if (self.fixturePath == HGPatchFixtureDeferred) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self.lifecycle addObject:@"ready"];
            if (ready) ready(@"host-ad");
            [self.lifecycle addObject:@"remove"];
            if (remove) remove();
        });
    } else {
        [self.lifecycle addObject:@"ready"];
        if (ready) ready(@"host-ad");
    }
    [self.lifecycle addObject:@"return"];
}
@end

typedef UIView *(*HGFixtureGameInitializer)(UIView * __attribute__((ns_consumed)), SEL, CGRect)
    __attribute__((ns_returns_retained));
static HGFixtureGameInitializer HGNextGameInitializer;
static BOOL (*HGNextNaturalInsertion)(id, SEL, id);
static void (*HGNextPatchPresentation)(id, SEL, id, id, id, double,
    void (^)(id), void (^)(void));
static NSUInteger foreignGameInitializations, foreignNaturalInsertions, foreignPatchPresentations;

__attribute__((ns_returns_retained))
static UIView *HGForeignGameInitializer(UIView * __attribute__((ns_consumed)) self, SEL cmd, CGRect frame) {
    foreignGameInitializations++;
    return HGNextGameInitializer(self, cmd, frame);
}

static BOOL HGForeignNaturalInsertion(id self, SEL cmd, id data) {
    foreignNaturalInsertions++;
    return HGNextNaturalInsertion(self, cmd, data);
}

static void HGForeignPatchPresentation(id self, SEL cmd, id context, id series, id video,
        double time, void (^ready)(id), void (^remove)(void)) {
    foreignPatchPresentations++;
    HGNextPatchPresentation(self, cmd, context, series, video, time, ready, remove);
}

@interface HGAdsTests : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow *window;
@property(nonatomic, strong) NSMutableArray<NSDictionary *> *checks;
@end
@implementation HGAdsTests
- (void)checkVideoKeywords {
    NSArray *saved=HGVideoBlockedKeywords();
    HGAppearanceSet(@"video.blockedKeywords",@[],nil);
    SSShortVideoRecommendOutterListDataSource *source=[SSShortVideoRecommendOutterListDataSource new];
    SSVideoFeedContainerViewController *page=[SSVideoFeedContainerViewController new];
    page.currentVideoFeedListDataSource=source;[self.window addSubview:page.view];[page feedHostDidAppear];
    NSUInteger baseline=page.reloads;
    [self check:baseline==0 name:@"opening a fresh recommendation page relies on the host's own initial request"];
    HGKeywordFixtureCell *keep=[HGKeywordFixtureCell new], *title=[HGKeywordFixtureCell new], *desc=[HGKeywordFixtureCell new];
    HGKeywordFixtureCell *author=[HGKeywordFixtureCell new], *tags=[HGKeywordFixtureCell new], *series=[HGKeywordFixtureCell new];
    for(HGKeywordFixtureCell *cell in @[keep,title,desc,author,tags,series])
        cell.filterableSeriesVideoData=[HGKeywordFixtureCell new];
    [title.filterableSeriesVideoData setTitle:@"pre ＡＢＣ post"];
    desc.filterableEpisodeVideoData=[HGKeywordFixtureCell new];[desc.filterableEpisodeVideoData setVideoDesc:@"part abc"];
    [author.filterableSeriesVideoData setAuthorNickname:@"A.b"];
    [tags.filterableSeriesVideoData setCategoryList:@[@"日常",@"仙侠"]];
    HGKeywordFixtureCell *book=[HGKeywordFixtureCell new];book.bookName=@"系列 ABC";[series.filterableSeriesVideoData setBookData:book];
    [keep.filterableSeriesVideoData setTitle:@"AxB"];
    NSArray *all=@[keep,title,desc,author,tags,series];
    [source reqVideoDataIfNeedWithCellViewDataArr:all beforeBuild:nil completion:nil];
    [self check:source.built==all name:@"empty keywords preserve the original host page object"];
    [page feedHostWillDisappearForReason:1];
    HGAppearanceSet(@"video.blockedKeywords",@[@"abc",@"a.b",@"仙侠"],nil);
    [self check:page.reloads==baseline name:@"saving keywords leaves a hidden feed alone"];
    [page feedHostDidAppear];[page feedHostDidAppear];
    [self check:page.reloads==baseline+1 name:@"returning to the buffered recommendation refreshes once for the new keywords"];
    [source reqVideoDataIfNeedWithCellViewDataArr:all beforeBuild:nil completion:nil];
    [self check:[source.built isEqual:@[keep]] name:@"with feed ads disabled, title, episode description, author, category and series name match literal case/width-insensitive keywords"];
    NSArray *noHit=@[keep];[source reqVideoDataIfNeedWithCellViewDataArr:noHit beforeBuild:nil completion:nil];
    [self check:source.built==noHit name:@"an unmatched keyword list keeps the host array identity"];
    HGKeywordFixtureCell *albumCard=[HGKeywordFixtureCell new];
    HGKeywordFixtureCell *derivate=[HGKeywordFixtureCell new];
    derivate.title=@"扶不扶";derivate.authorNickname=@"彬彬解剧";
    HGKeywordFixtureAlbum *album=[HGKeywordFixtureAlbum new];
    album.albumId=@"7399001";album.albumName=@"盘点搞笑小品系列";
    derivate.albumInfo=album;albumCard.derivateVideoData=derivate;
    HGAppearanceSet(@"video.blockedKeywords",@[@"合集"],nil);
    [source reqVideoDataIfNeedWithCellViewDataArr:@[keep,albumCard] beforeBuild:nil completion:nil];
    [self check:[source.built isEqual:@[keep]] name:@"blocking 合集 removes creator album compilation cards even when neither title nor albumName contains 合集"];
    HGAppearanceSet(@"video.blockedKeywords",@[@"搞笑小品"],nil);
    [source reqVideoDataIfNeedWithCellViewDataArr:@[keep,albumCard] beforeBuild:nil completion:nil];
    [self check:[source.built isEqual:@[keep]] name:@"blocking an album title substring removes compilation cards stored on derivative/album fields"];
    HGAppearanceSet(@"video.blockedKeywords",@[@"abc",@"a.b",@"仙侠"],nil);
    source.hasMore=YES;source.requestedOffsets=[NSMutableArray array];source.replies=[NSMutableArray array];
    for (NSInteger offset=1;offset<=3;offset++) {
        SSShortVideoRecommendOutterCellChangeResult *result=[SSShortVideoRecommendOutterCellChangeResult new];
        result.success=YES;result.nextOffset=offset;result.hasMore=offset<3;
        result.cellViewData=[HGKeywordFixtureCell new];result.cellViewData.cellData=offset==3 ? @[keep,desc] : @[desc,title];
        [source.replies addObject:result];
    }
    __block NSUInteger before=0,done=0;
    [source reqVideoDataIfNeedWithCellViewDataArr:@[title,tags] beforeBuild:^{before++;} completion:^{done++;}];
    [self check:before==1 && done==1 && !source.built.count && source.nextOffset==1 &&
        [source.requestedOffsets isEqual:@[@0]] name:@"one host build can refill a fully hidden page only once"];
    for(NSUInteger i=0;i<2;i++)
        [source reqVideoDataIfNeedWithCellViewDataArr:@[title] beforeBuild:^{before++;} completion:^{done++;}];
    [self check:before==3 && done==3 && [source.built isEqual:@[keep]] && source.nextOffset==3 &&
        [source.requestedOffsets isEqual:@[@0,@1,@2]] name:@"later native demand continues from the updated cursor"];
    source.hasMore=YES;
    for(NSUInteger i=0;i<2;i++)
        [source reqVideoDataIfNeedWithCellViewDataArr:@[title] beforeBuild:nil completion:^{done++;}];
    [self check:done==5 && [source.requestedOffsets isEqual:@[@0,@1,@2,@3]]
        name:@"a failed refill completes both builds and never retries the same cursor"];

    // Rapid empty-page refill burst cap (streak >= 4 within 5.0s stops automatic load-more):
    SSShortVideoRecommendOutterListDataSource *burstSource=[SSShortVideoRecommendOutterListDataSource new];
    burstSource.hasMore=YES;burstSource.nextOffset=10;
    burstSource.requestedOffsets=[NSMutableArray array];burstSource.replies=[NSMutableArray array];
    for(NSInteger c=11;c<=18;c++) {
        SSShortVideoRecommendOutterCellChangeResult *r=[SSShortVideoRecommendOutterCellChangeResult new];
        r.success=YES;r.nextOffset=c;r.hasMore=YES;
        r.cellViewData=[HGKeywordFixtureCell new];r.cellViewData.cellData=@[title];
        [burstSource.replies addObject:r];
    }
    for(NSUInteger attempt=0;attempt<7;attempt++)
        [burstSource reqVideoDataIfNeedWithCellViewDataArr:@[title] beforeBuild:nil completion:nil];
    [self check:burstSource.requestedOffsets.count==4 &&
        [burstSource.requestedOffsets isEqual:@[@10,@11,@12,@13]]
        name:@"rapid consecutive empty pages cap automatic load-more refills at four to avoid rate-limit bursts"];
    [burstSource reqVideoDataIfNeedWithCellViewDataArr:@[keep] beforeBuild:nil completion:nil];
    [burstSource reqVideoDataIfNeedWithCellViewDataArr:@[title] beforeBuild:nil completion:nil];
    [self check:burstSource.requestedOffsets.count==5
        name:@"a non-empty page resets the empty-page streak and allows normal refill again"];
    HGAppearanceSet(@"video.blockedKeywords",@[],nil);
    HGKeywordFixtureCell *recPeople=[HGKeywordFixtureCell new];
    recPeople.isRecommendPeople=YES;
    source.hasMore=NO;
    [source reqVideoDataIfNeedWithCellViewDataArr:@[keep,recPeople] beforeBuild:nil completion:nil];
    BOOL keptWhenFollowSwitchOff=[source.built isEqual:@[keep,recPeople]];
    BOOL prevMaster=HGAppearanceEnabled();
    NSUInteger reloadsBeforeFollow=page.reloads;
    HGAppearanceApply(@{@"enabled":@YES,@"player.hideFollowRecommendUsers":@YES},nil);
    [source reqVideoDataIfNeedWithCellViewDataArr:@[keep,recPeople] beforeBuild:nil completion:nil];
    BOOL droppedWhenFollowSwitchOn=[source.built isEqual:@[keep]];
    [source reqVideoDataIfNeedWithCellViewDataArr:@[recPeople] beforeBuild:nil completion:nil];
    BOOL emptyEndOfFollowFeed=(source.built.count==0);
    [self check:keptWhenFollowSwitchOff && droppedWhenFollowSwitchOn && emptyEndOfFollowFeed &&
        page.reloads==reloadsBeforeFollow+1
        name:@"follow-tab recommended users card is preserved by default and filtered cleanly when player.hideFollowRecommendUsers is enabled"];
    HGAppearanceApply(@{@"enabled":@(prevMaster),@"player.hideFollowRecommendUsers":@NO},nil);
    [page feedHostWillDisappearForReason:1];[page.view removeFromSuperview];HGAppearanceSet(@"video.blockedKeywords",saved,nil);
}
- (void)check:(BOOL)passed name:(NSString *)name {
    [self.checks addObject:@{@"name": name, @"passed": @(passed)}];
    NSLog(@"[HonggoAdsTests] %@: %@", passed ? @"PASS" : @"FAIL", name);
}
- (void)checkSidebarGameCenterWithGames:(SSVideoMiniGameService *)games {
    SSVideoSeriesFeedSideBarViewController *legacy = [SSVideoSeriesFeedSideBarViewController new];
    SSVideoSeriesFeedSideBarV725ViewController *modern = [SSVideoSeriesFeedSideBarV725ViewController new];
    SSMyUser621SideBarViewController *profile = [SSMyUser621SideBarViewController new];
    NSString *game = @"SSMyUser621SideBarGameContainerCell";
    NSArray *layout = @[@"messages", @"history", game, @"functions"];
    NSArray *feedLayout=@[@"history",@"kSSVideoSeriesFeedSideBarGameCenterCell",@"functions"];
    NSArray *modernLayout=@[@"kSSVideoSeriesFeedSideBarGameCenterV725Cell",@"distribution"];
    SSVideoSeriesFeedSideBarFunctionItemModel *shortcut=[SSVideoSeriesFeedSideBarFunctionItemModel new];
    shortcut.titleString=@"游戏中心";
    SSVideoSeriesFeedSideBarFunctionItemModel *other=[SSVideoSeriesFeedSideBarFunctionItemModel new];
    other.titleString=@"我的预约";
    legacy.cellList=feedLayout;modern.cellList=modernLayout;legacy.functionModelList=@[shortcut,other];
    legacy.gameEntranceData = game;
    profile.componentsLayout = layout;
    [self check:legacy.gameEntranceData == game && [modern showsGameSection] &&
        [profile.componentsLayout isEqualToArray:layout]
        name:@"a disabled sidebar preference preserves all host Game Center sections"];

    HGSetEnabled(HGSidebarGameCenter, YES);
    [self check:[legacy.cellList isEqual:@[@"history",@"functions"]] &&
        [modern.cellList isEqual:@[@"distribution"]] && [legacy.functionModelList isEqual:@[other]]
        name:@"a live toggle filters previously cached game cards and the named shortcut without reinstalling"];
    [self check:[profile.componentsLayout isEqualToArray:@[@"messages", @"history", @"functions"]] &&
        [layout containsObject:game]
        name:@"the profile drawer removes the exact game component without reordering other sections or changing the source"];
    [self check:[[games createFeedPageDataModelWithCellViewData:@"game-legacy" listVCContext:nil] isEqual:@"game-legacy"]
        name:@"the sidebar preference does not change feed game models"];
    HGSetEnabled(HGSidebarGameCenter, NO);
    [self check:[legacy.cellList isEqual:feedLayout] && [modern.cellList isEqual:modernLayout] &&
        [profile.componentsLayout isEqual:layout] && [legacy.functionModelList isEqual:@[shortcut,other]]
        name:@"turning the switch off restores the original sidebar ordering in all three drawers"];
}
- (void)checkProfileShortcutColumns {
    SSMyUser621SideBarViewController *profile=[SSMyUser621SideBarViewController new];
    SSVideoSeriesFeedSideBarFunctionItemModel *game=[SSVideoSeriesFeedSideBarFunctionItemModel new];
    SSVideoSeriesFeedSideBarFunctionItemModel *order=[SSVideoSeriesFeedSideBarFunctionItemModel new];
    game.titleString=@"游戏中心";
    order.titleString=@"订单";
    NSArray *models=@[order,game,order,game], *titles=@[@"游戏中心",@"我的预约",@"买过的剧"];
    profile.models=models;
    profile.functionEntryTitles=titles;
    profile.functionEntryIcons=@[@"a",@"b",@"c",@"d"];
    profile.functionEntryDarkIcons=@[@"A",@"B"];
    HGSetEnabled(HGSidebarGameCenter,YES);
    [self check:[profile.models isEqual:@[game,order]] &&
        [profile.functionEntryTitles isEqual:@[@"我的预约",@"买过的剧"]] &&
        [profile.functionEntryIcons isEqual:@[@"b",@"c"]] && [profile.functionEntryDarkIcons isEqual:@[@"B"]]
        name:@"621 measures and binds the same two shortcuts using the displayed server title or model fallback"];
    profile.models=@[game]; profile.functionEntryTitles=@[@""];
    [self check:profile.models.count==0 && profile.functionEntryTitles.count==0
        name:@"621 omits the last shortcut when its empty title falls back to Game Center"];
    HGSetEnabled(HGSidebarGameCenter,NO);
    [self check:[profile.models isEqual:@[game]] && [profile.functionEntryTitles isEqual:@[@""]] &&
        [profile.functionEntryIcons isEqual:@[@"a",@"b",@"c",@"d"]] &&
        [profile.functionEntryDarkIcons isEqual:@[@"A",@"B"]]
        name:@"621 restores original columns after data is replaced while the switch is on"];
}
- (void)checkScreenshotShopping {
    SSBizVideoScanShoppingService *shopping = [SSBizVideoScanShoppingService new];
    SSUGCleanScreenshotHelper *clean = [SSUGCleanScreenshotHelper new];
    void (^takeScreenshot)(void) = ^{
        [NSNotificationCenter.defaultCenter postNotificationName:UIApplicationUserDidTakeScreenshotNotification object:nil];
    };
    takeScreenshot();
    [self check:!HGIsEnabled(HGScreenshotShopping) && shopping.systemScreenshotCallbacks == 1 &&
        shopping.searchCards == 1 && [clean canSearchWithService:shopping]
        name:@"a disabled screenshot preference preserves automatic shopping in the two host flows"];

    Method gate = class_getInstanceMethod(SSBizVideoScanShoppingService.class, @selector(enableVideoSearch));
    IMP native = method_getImplementation(gate);
    HGSetEnabled(HGScreenshotShopping, YES);
    HGInstallAds();
    takeScreenshot();
    [self check:shopping.systemScreenshotCallbacks == 2 && shopping.searchCards == 1 &&
        shopping.shareActions == 0 && ![clean canSearchWithService:shopping]
        name:@"enabled setting declines automatic screenshot shopping through the native gate"];
    shopping.shareEnabled = YES;
    takeScreenshot();
    [self check:shopping.systemScreenshotCallbacks == 3 && shopping.searchCards == 1 && shopping.shareActions == 1 &&
        [shopping openPicSearch] && shopping.manualSearches == 1
        name:@"the gate preserves screenshot notifications, separately enabled sharing and manual image search"];

    // Simulate a fresh process after turning off this launch-time feature.
    method_setImplementation(gate, native);
    HGSetEnabled(HGScreenshotShopping, NO);
    HGInstallAds();
    takeScreenshot();
    [self check:shopping.searchCards == 2 && shopping.shareActions == 2 && [clean canSearchWithService:shopping]
        name:@"turning off screenshot shopping suppression restores the original gate on next launch"];
}
- (void)checkPatchLifecycleWithCompletion:(void (^)(void))completion {
    SEL selector = @selector(showPatchAdViewWithContext:seriesId:vId:currentTime:patchAdViewReadyBlock:removeBlock:);
    IMP installed = class_getMethodImplementation(SSBizVideoPatchAdService.class, selector);
    HGInstallAds();
    HGInstallAds();
    [self check:class_getMethodImplementation(SSBizVideoPatchAdService.class, selector) == installed
        name:@"repeated installation keeps one patch presentation implementation"];

    SSBizVideoPatchAdService *patch = [SSBizVideoPatchAdService new];
    id context = [NSObject new], series = [NSObject new], video = [NSObject new];
    __block NSUInteger readyCalls = 0, removeCalls = 0;
    __block id readyValue = nil;
    __block BOOL insideCall = NO, readyWasSynchronous = NO;
    NSMutableArray<NSString *> *events = patch.lifecycle;
    void (^ready)(id) = ^(id value) {
        readyCalls++;
        readyValue = value;
        readyWasSynchronous = insideCall;
        [events addObject:@"caller-ready"];
    };
    void (^remove)(void) = ^{
        removeCalls++;
        [events addObject:@"caller-remove"];
    };
    [self check:[patch shouldSkipPatchAdWithContext:context]
        name:@"patch presentation forwarding retains the separate advertisement skip gate"];
    insideCall = YES;
    [patch showPatchAdViewWithContext:context seriesId:series vId:video currentTime:19.75
        patchAdViewReadyBlock:ready removeBlock:remove];
    insideCall = NO;
    [self check:patch.originalCalls == 1
        name:@"enabled patch presentation reaches the original exactly once after reinstall"];
    [self check:patch.receivedContext == context && patch.receivedSeries == series && patch.receivedVideo == video &&
        patch.receivedTime == 19.75 && patch.receivedSelector == selector && patch.receivedThread == NSThread.currentThread
        name:@"patch forwarding preserves receiver parameters, selector and calling thread"];
    [self check:patch.receivedReady == (uintptr_t)(__bridge void *)ready &&
        patch.receivedRemove == (uintptr_t)(__bridge void *)remove
        name:@"patch forwarding passes the original callback objects without wrapping them"];
    [self check:readyCalls == 1 && [readyValue isEqual:@"host-ad"] && readyWasSynchronous && removeCalls == 0
        name:@"the original synchronous callback keeps its value, timing and invocation count"];
    [self check:[events isEqual:@[@"entry", @"ready", @"caller-ready", @"return"]]
        name:@"a synchronous ready path does not gain a synthetic removal or completion"];

    [events removeAllObjects];
    patch.fixturePath = HGPatchFixtureEarlyDecline;
    readyCalls = removeCalls = 0;
    [patch showPatchAdViewWithContext:context seriesId:series vId:video currentTime:29.5
        patchAdViewReadyBlock:ready removeBlock:remove];
    [self check:patch.originalCalls == 2 && readyCalls == 0 && removeCalls == 0 &&
        [events isEqual:@[@"entry", @"decline", @"return"]]
        name:@"a host early return stays callback-free instead of synthesizing ready(nil)"];

    [events removeAllObjects];
    patch.fixturePath = HGPatchFixtureSynchronous;
    [patch showPatchAdViewWithContext:nil seriesId:nil vId:nil currentTime:0
        patchAdViewReadyBlock:nil removeBlock:nil];
    [self check:patch.originalCalls == 3 && patch.receivedContext == nil && patch.receivedSeries == nil &&
        patch.receivedVideo == nil && patch.receivedTime == 0 && patch.receivedReady == 0 && patch.receivedRemove == 0 &&
        [events isEqual:@[@"entry", @"ready", @"return"]]
        name:@"nil arguments and absent callbacks still reach the original unchanged"];

    SSBizVideoPatchAdService *nested = [SSBizVideoPatchAdService new];
    NSMutableArray<NSString *> *nestedEvents = nested.lifecycle;
    __block NSUInteger outerCalls = 0, innerCalls = 0, nestedRemoveCalls = 0;
    [nested showPatchAdViewWithContext:context seriesId:series vId:video currentTime:59.75
        patchAdViewReadyBlock:^(id outerValue) {
            outerCalls++;
            [nestedEvents addObject:@"outer-callback-enter"];
            [nested showPatchAdViewWithContext:video seriesId:series vId:context currentTime:0.25
                patchAdViewReadyBlock:^(id innerValue) {
                    innerCalls++;
                    [nestedEvents addObject:@"inner-callback"];
                } removeBlock:^{ nestedRemoveCalls++; }];
            [nestedEvents addObject:@"outer-callback-exit"];
        } removeBlock:^{ nestedRemoveCalls++; }];
    [self check:nested.originalCalls == 2 && outerCalls == 1 && innerCalls == 1 && nestedRemoveCalls == 0
        name:@"a callback-triggered presentation reaches each original call once without recursion"];
    [self check:[nestedEvents isEqual:@[@"entry", @"ready", @"outer-callback-enter", @"entry", @"ready",
        @"inner-callback", @"return", @"outer-callback-exit", @"return"]] &&
        nested.receivedContext == video && nested.receivedVideo == context && nested.receivedTime == 0.25
        name:@"nested presentation preserves caller ordering and the inner call's arguments"];

    SSBizVideoPatchAdService *deferred = [SSBizVideoPatchAdService new];
    deferred.fixturePath = HGPatchFixtureDeferred;
    NSMutableArray<NSString *> *deferredEvents = deferred.lifecycle;
    __block NSUInteger deferredReadyCalls = 0, deferredRemoveCalls = 0;
    __block BOOL returned = NO, readyAfterReturn = NO, removeAfterReady = NO;
    __block id deferredValue = nil;
    void (^deferredReady)(id) = ^(id value) {
        deferredReadyCalls++;
        deferredValue = value;
        readyAfterReturn = returned && NSThread.isMainThread;
        [deferredEvents addObject:@"caller-ready"];
    };
    void (^deferredRemove)(void) = ^{
        deferredRemoveCalls++;
        removeAfterReady = returned && deferredReadyCalls == 1 && NSThread.isMainThread;
        [deferredEvents addObject:@"caller-remove"];
    };
    [deferred showPatchAdViewWithContext:context seriesId:series vId:video currentTime:89.125
        patchAdViewReadyBlock:deferredReady removeBlock:deferredRemove];
    returned = YES;
    [self check:deferred.originalCalls == 1 && deferredReadyCalls == 0 && deferredRemoveCalls == 0 &&
        [deferredEvents isEqual:@[@"entry", @"return"]]
        name:@"the original deferred path returns before either callback is invoked"];
    [self check:deferred.receivedContext == context && deferred.receivedSeries == series &&
        deferred.receivedVideo == video && deferred.receivedTime == 89.125 &&
        deferred.receivedReady == (uintptr_t)(__bridge void *)deferredReady &&
        deferred.receivedRemove == (uintptr_t)(__bridge void *)deferredRemove
        name:@"deferred presentation preserves every argument and both callback identities"];
    dispatch_async(dispatch_get_main_queue(), ^{
        [self check:deferredReadyCalls == 1 && deferredRemoveCalls == 1 &&
            [deferredValue isEqual:@"host-ad"] && readyAfterReturn && removeAfterReady
            name:@"deferred ready and removal are invoked once by the original on its chosen queue"];
        [self check:[deferredEvents isEqual:@[@"entry", @"return", @"ready", @"caller-ready", @"remove", @"caller-remove"]]
            name:@"deferred ready and removal retain their full lifecycle order"];
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            SSBizVideoPatchAdService *background = [SSBizVideoPatchAdService new];
            NSThread *caller = NSThread.currentThread;
            __block BOOL callbackOnCaller = NO;
            [background showPatchAdViewWithContext:nil seriesId:nil vId:nil currentTime:0
                patchAdViewReadyBlock:^(id value) {
                    callbackOnCaller = NSThread.currentThread == caller && !NSThread.isMainThread;
                } removeBlock:nil];
            BOOL preserved = background.originalCalls == 1 && background.receivedThread == caller && callbackOnCaller;
            dispatch_async(dispatch_get_main_queue(), ^{
                [self check:preserved name:@"a background caller and its synchronous callback are not dispatched elsewhere"];
                completion();
            });
        });
    });
}
- (void)checkNaturalAdInsertionEnabled:(BOOL)enabled original:(IMP)original {
    SSNaturalAdManager *manager = [SSNaturalAdManager new];
    manager.originalResult = YES;
    SSNaturalAdData *native = [SSNaturalAdData new];
    native.gameAfterParsing = YES;
    SSNaturalAdData *video = [SSNaturalAdData new];
    video.gameAfterParsing = YES;
    video.forceWatchTime = -1;
    NSArray<SSNaturalAdData *> *games = @[native, video];
    NSArray<NSString *> *channels = @[@"native game", @"video game"];
    [self check:!native.isGameContent && !video.isGameContent && native.parseCalls == 0 && video.parseCalls == 0
        name:[NSString stringWithFormat:@"%@ natural insertion starts with unclassified native and video payloads", enabled ? @"enabled" : @"disabled"]];
    Method method = class_getInstanceMethod(SSNaturalAdManager.class, @selector(tryInsertDataToSaaS:));
    IMP installed = method_getImplementation(method);
    [self check:enabled ? installed != original : installed == original
        name:[NSString stringWithFormat:@"%@ natural insertion has the expected original or replacement IMP", enabled ? @"enabled" : @"disabled"]];
    for (NSUInteger index = 0; index < games.count; index++) {
        SSNaturalAdData *data = games[index];
        BOOL result = [manager tryInsertDataToSaaS:data];
        BOOL correct = enabled ?
            (!result && data.parseCalls == 0 && manager.originalCalls == 0 && manager.lastArgument == nil) :
            (result && data.parseCalls == 0 && !data.isGameContent && manager.originalCalls == index + 1 && manager.lastArgument == data);
        [self check:correct name:[NSString stringWithFormat:@"%@ %@ insertion %@", enabled ? @"enabled" : @"disabled", channels[index],
            enabled ? @"declines sponsored content before parsing or insertion" : @"preserves the exact original argument without classification"]];
    }
    if (!enabled) return;

    SSNaturalAdData *mandatory = [SSNaturalAdData new];
    mandatory.gameAfterParsing = YES;
    for(NSNumber *seconds in @[@1,@5,@30,@120,@(NSIntegerMax)]) {
        mandatory.forceWatchTime = seconds.integerValue;
        [self check:![manager tryInsertDataToSaaS:mandatory] && !manager.originalCalls &&
            !manager.lastArgument && mandatory.parseCalls == 0 && mandatory.forceWatchTime == seconds.integerValue
            name:[NSString stringWithFormat:@"declines %@s sponsored cards without changing watch state",seconds]];
    }
    SSNaturalAdData *commercial = [SSNaturalAdData new];
    [self check:![manager tryInsertDataToSaaS:commercial] && !manager.originalCalls &&
        !manager.lastArgument && commercial.parseCalls == 0
        name:@"a skippable non-game commercial is declined before its feed page is allocated"];
    NSObject *unknown = [NSObject new];
    [self check:[manager tryInsertDataToSaaS:unknown] && manager.originalCalls == 1 && manager.lastArgument == unknown
        name:@"an unknown payload without classification methods reaches the original unchanged"];
    HGUnexpectedNaturalAdData *subclass = [HGUnexpectedNaturalAdData new];
    [self check:[manager tryInsertDataToSaaS:subclass] && manager.originalCalls == 2 &&
        manager.lastArgument == subclass && subclass.parseCalls == 0 && !subclass.isGameContent
        name:@"an unexpected subclass bypasses its parser and retains the original path"];
    NSObject *refused = [NSObject new];
    manager.originalResult = NO;
    [self check:![manager tryInsertDataToSaaS:refused] && manager.originalCalls == 3 &&
        manager.lastArgument == refused
        name:@"the original insertion refusal is preserved for ordinary content"];

    HGInstallAds();
    HGInstallAds();
    [self check:method_getImplementation(method) == installed && installed != original
        name:@"repeated installation retains the same natural insertion hook"];
    SSNaturalAdData *repeatGame = [SSNaturalAdData new];
    repeatGame.gameAfterParsing = YES;
    [self check:![manager tryInsertDataToSaaS:repeatGame] && repeatGame.parseCalls == 0 &&
        manager.originalCalls == 3 && manager.lastArgument == refused
        name:@"optional-game classification still declines after repeated installation"];
    manager.originalResult = YES;
    NSObject *repeatOrdinary = [NSObject new];
    [self check:[manager tryInsertDataToSaaS:repeatOrdinary] && manager.originalCalls == 4 &&
        manager.lastArgument == repeatOrdinary
        name:@"ordinary insertion reaches its original exactly once after reinstallation without recursion"];
}
- (void)checkGameBindingHidden:(BOOL)hidden {
    NSArray<UIView *> *wrappers = @[
        [[FQVShortVideoFeedPageCellView alloc] initWithFrame:CGRectMake(0, 0, 32, 32)],
        [[FQVShortVideoPageListCellView alloc] initWithFrame:CGRectMake(0, 0, 32, 32)]
    ];
    NSArray<NSString *> *names = @[@"mixed feed", @"series-end insert"];
    for (NSUInteger index = 0; index < wrappers.count; index++) {
        UIView *wrapper = wrappers[index];
        wrapper.backgroundColor = UIColor.blackColor;
        [self.window.rootViewController.view addSubview:wrapper];
        SSShortVideoFeedDirectGameContentModel *model = [SSShortVideoFeedDirectGameContentModel new];
        [(id)wrapper setModel:model];
        [(id)wrapper refreshUI];
        SSShortVideoFeedDirectGameContentView *view = [(id)wrapper gameView];
        NSString *state = hidden ? @"enabled" : @"disabled";
        [self check:view.defaultCTA.superview == view && view.hiddenAfterInitialization == hidden &&
            view.bindCalls == 1 && view.detachedAtNativeBind && view.hiddenAtNativeBind == hidden
            name:[NSString stringWithFormat:@"%@ %@ filtering preserves expected visibility from initialization through original binding", names[index], state]];
        [self check:view.superview == wrapper && view.window == self.window &&
            view.hidden == hidden && view.boundModel == model && model.removalCalls == 0
            name:[NSString stringWithFormat:@"%@ %@ filtering preserves native binding and attachment before cleanup", names[index], state]];
        [self check:HGGameWrapperHasRedPixel(wrapper) == !hidden
            name:[NSString stringWithFormat:@"%@ %@ filtering has the expected first synchronous rendered pixel", names[index], state]];
        if (hidden) {
            UIView *sentinel = [[UIView alloc] initWithFrame:view.bounds];
            sentinel.backgroundColor = UIColor.redColor;
            [view addSubview:sentinel];
            [self check:sentinel.superview == view && !sentinel.hidden && view.hidden &&
                !HGGameWrapperHasRedPixel(wrapper) && model.displayCalls == 0 && model.removalCalls == 0
                name:[NSString stringWithFormat:@"%@ children mounted after attachment remain invisible before display or cleanup", names[index]]];
            SSShortVideoFeedDirectGameContentModel *next = [SSShortVideoFeedDirectGameContentModel new];
            [view bindContentModel:next];
            [self check:view.bindCalls == 2 && view.hiddenAtNativeBind && view.hidden &&
                view.boundModel == next && !HGGameWrapperHasRedPixel(wrapper)
                name:[NSString stringWithFormat:@"%@ reuse preserves invisibility while binding the next model", names[index]]];
            [view bindContentModel:nil];
            [self check:view.bindCalls == 3 && view.hiddenAtNativeBind && view.hidden &&
                view.boundModel == nil && !HGGameWrapperHasRedPixel(wrapper)
                name:[NSString stringWithFormat:@"%@ clearing the model binding does not expose the mounted subtree", names[index]]];
        }
        [wrapper removeFromSuperview];
    }
    FQVShortVideoFeedPageCellView *invalidWrapper = [[FQVShortVideoFeedPageCellView alloc]
        initWithFrame:CGRectMake(0, 0, 32, 32)];
    invalidWrapper.backgroundColor = UIColor.blackColor;
    invalidWrapper.model = [SSShortVideoFeedDirectGameContentModel new];
    invalidWrapper.model.invalidated = YES;
    [self.window.rootViewController.view addSubview:invalidWrapper];
    [invalidWrapper refreshUI];
    SSShortVideoFeedDirectGameContentView *unbound = invalidWrapper.gameView;
    NSString *state = hidden ? @"enabled" : @"disabled";
    [self check:unbound.defaultCTA.superview == unbound && !unbound.defaultCTA.hidden &&
        unbound.bindCalls == 0 && unbound.boundModel == nil && unbound.hiddenAfterInitialization == hidden &&
        unbound.hidden == hidden && unbound.superview == invalidWrapper && unbound.window == self.window &&
        invalidWrapper.model.displayCalls == 0 && invalidWrapper.model.removalCalls == 0
        name:[NSString stringWithFormat:@"invalidated mixed card with %@ filtering attaches default content without ever binding a model", state]];
    [self check:HGGameWrapperHasRedPixel(invalidWrapper) == !hidden
        name:[NSString stringWithFormat:@"invalidated mixed card with %@ filtering has the expected default-CTA pixel before any cleanup", state]];
    [invalidWrapper removeFromSuperview];
    if (hidden) {
        UIView *ordinary = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 32, 32)];
        ordinary.backgroundColor = UIColor.redColor;
        [self.window.rootViewController.view addSubview:ordinary];
        [self check:!ordinary.hidden && HGGameWrapperHasRedPixel(ordinary)
            name:@"unrelated ordinary content remains visible with feed filtering enabled"];
        [ordinary removeFromSuperview];
    }
}
- (void)checkForwardingInterposers {
    Method naturalMethod = class_getInstanceMethod(SSNaturalAdManager.class, @selector(tryInsertDataToSaaS:));
    Method initializerMethod = class_getInstanceMethod(SSShortVideoFeedDirectGameContentView.class, @selector(initWithFrame:));
    Method patchMethod = class_getInstanceMethod(SSBizVideoPatchAdService.class,
        @selector(showPatchAdViewWithContext:seriesId:vId:currentTime:patchAdViewReadyBlock:removeBlock:));
    IMP natural = method_getImplementation(naturalMethod);
    IMP initializer = method_getImplementation(initializerMethod);
    IMP patch = method_getImplementation(patchMethod);
    HGInstallAds();
    HGInstallAds();
    [self check:method_getImplementation(naturalMethod) == natural &&
        method_getImplementation(initializerMethod) == initializer && method_getImplementation(patchMethod) == patch
        name:@"repeated installation preserves all three forwarding wrappers"];

    HGNextNaturalInsertion = (BOOL (*)(id, SEL, id))natural;
    HGNextGameInitializer = (HGFixtureGameInitializer)initializer;
    HGNextPatchPresentation = (void (*)(id, SEL, id, id, id, double, void (^)(id), void (^)(void)))patch;
    foreignGameInitializations = foreignNaturalInsertions = foreignPatchPresentations = 0;
    method_setImplementation(naturalMethod, (IMP)HGForeignNaturalInsertion);
    method_setImplementation(initializerMethod, (IMP)HGForeignGameInitializer);
    method_setImplementation(patchMethod, (IMP)HGForeignPatchPresentation);
    HGInstallAds();
    HGInstallAds();
    [self check:method_getImplementation(naturalMethod) == (IMP)HGForeignNaturalInsertion
        name:@"natural insertion reinstallation leaves a later interposer in place"];
    [self check:method_getImplementation(initializerMethod) == (IMP)HGForeignGameInitializer
        name:@"game initializer reinstallation leaves a later interposer in place"];
    [self check:method_getImplementation(patchMethod) == (IMP)HGForeignPatchPresentation
        name:@"patch presentation reinstallation leaves a later interposer in place"];

    SSNaturalAdManager *manager = [SSNaturalAdManager new];
    manager.originalResult = YES;
    SSNaturalAdData *ordinary = [HGUnexpectedNaturalAdData new];
    [self check:[manager tryInsertDataToSaaS:ordinary] && manager.originalCalls == 1 &&
        manager.lastArgument == ordinary && ordinary.parseCalls == 0 && foreignNaturalInsertions == 1
        name:@"a later natural interposer reaches the wrapper and host once without recursion"];
    SSNaturalAdData *game = [SSNaturalAdData new];
    game.gameAfterParsing = YES;
    [self check:![manager tryInsertDataToSaaS:game] && game.parseCalls == 0 &&
        manager.originalCalls == 1 && manager.lastArgument == ordinary && foreignNaturalInsertions == 2
        name:@"natural promotion rejection survives a later forwarding interposer"];

    CGRect frame = CGRectMake(3, 7, 32, 48);
    NSUInteger originalInitializations = nativeGameInitializations;
    SSShortVideoFeedDirectGameContentView *view = [[SSShortVideoFeedDirectGameContentView alloc] initWithFrame:frame];
    [self check:view.hidden && CGRectEqualToRect(view.frame, frame) && view.defaultCTA.superview == view &&
        nativeGameInitializations == originalInitializations + 1 && foreignGameInitializations == 1
        name:@"a later initializer interposer preserves construction, CGRect and pre-attachment hiding"];

    SSBizVideoPatchAdService *service = [SSBizVideoPatchAdService new];
    __block NSUInteger readyCalls = 0, removeCalls = 0;
    __block id readyValue = nil;
    [service showPatchAdViewWithContext:ordinary seriesId:@"series" vId:@"video" currentTime:3.25
        patchAdViewReadyBlock:^(id value) { readyCalls++; readyValue = value; }
        removeBlock:^{ removeCalls++; }];
    [self check:service.originalCalls == 1 && foreignPatchPresentations == 1 && readyCalls == 1 &&
        [readyValue isEqual:@"host-ad"] && removeCalls == 0 && service.receivedContext == ordinary &&
        service.receivedTime == 3.25
        name:@"a later patch interposer retains the original lifecycle without recursion"];

    method_setImplementation(naturalMethod, natural);
    method_setImplementation(initializerMethod, initializer);
    method_setImplementation(patchMethod, patch);
    HGInstallAds();
    HGInstallAds();
    [self check:method_getImplementation(naturalMethod) == natural &&
        method_getImplementation(initializerMethod) == initializer && method_getImplementation(patchMethod) == patch
        name:@"removing the later interposers retains the original forwarding wrappers"];
    SSNaturalAdData *restored = [HGUnexpectedNaturalAdData new];
    [self check:[manager tryInsertDataToSaaS:restored] && manager.originalCalls == 2 &&
        manager.lastArgument == restored && restored.parseCalls == 0 && foreignNaturalInsertions == 2
        name:@"natural forwarding still reaches the host once after interposer removal"];
}
- (void)checkDisplayedGamesWithDisabledModel:(SSShortVideoFeedDirectGameContentModel *)disabled {
    SSShortVideoFeedDirectGameContentModel *feed = HGDisplayingGame(SSShortVideoFeedDirectGameFeedPageHost.class);
    [feed modelDidDisplay];
    SSShortVideoFeedDirectGameContentModel *series = HGDisplayingGame(SSShortVideoFeedDirectGameSeriesEndInsertHost.class);
    SSShortVideoFeedDirectGameContentModel *scrolled = HGDisplayingGame(SSShortVideoFeedDirectGameFeedPageHost.class);
    scrolled.host.currentDisplaying = NO;
    SSShortVideoFeedDirectGameContentModel *ended = HGDisplayingGame(SSShortVideoFeedDirectGameSeriesEndInsertHost.class);
    ended.displaying = NO;
    SSShortVideoFeedDirectGameContentModel *rebound = HGDisplayingGame(SSShortVideoFeedDirectGameFeedPageHost.class);
    rebound.host.contentModel = series;
    SSShortVideoFeedDirectGameContentModel *invalidated = HGDisplayingGame(SSShortVideoFeedDirectGameFeedPageHost.class);
    invalidated.invalidated = YES;
    SSShortVideoFeedDirectGameContentModel *unknown = HGDisplayingGame(HGUnknownGameHost.class);
    [self check:feed.displayCalls == 2 && series.displayCalls == 1 && feed.removalCalls == 0 && series.removalCalls == 0
        name:@"game display runs the original and defers list removal"];
    dispatch_async(dispatch_get_main_queue(), ^{
        [self check:feed.removalCalls == 1 && series.removalCalls == 1
            name:@"each supported current card uses the host removal path once"];
        [self check:scrolled.removalCalls == 0 && ended.removalCalls == 0 && rebound.removalCalls == 0 && invalidated.removalCalls == 0
            name:@"scheduled removal skips a transitioned, rebound, or invalidated card"];
        [self check:unknown.removalCalls == 0 && disabled.removalCalls == 0
            name:@"unknown hosts and a display before hook installation keep host behavior"];
        [self finish];
    });
}
- (void)checkWelfareRedPacketPendantsAndPopups {
    SSWelfareShortVideoPendantManager *svMgr = [SSWelfareShortVideoPendantManager new];
    SSWelfareGlobalPendantManager *globalMgr = [SSWelfareGlobalPendantManager new];
    SSWelfareListenPendantManager *listenMgr = [SSWelfareListenPendantManager new];
    SSWelfareGoldCoinPendantManager *coinMgr = [SSWelfareGoldCoinPendantManager new];
    SSWelfareKmpPendantAdapter *kmp = [SSWelfareKmpPendantAdapter new];
    SSWelfareRedPacketPopupAdapter *redPacketAdapter = [SSWelfareRedPacketPopupAdapter new];
    SSWelfareForcePopupBigRedPacketKmpBridgeImp *forceBridge = [SSWelfareForcePopupBigRedPacketKmpBridgeImp new];
    SSWelfarePopupReachAdapter *reachAdapter = [SSWelfarePopupReachAdapter new];
    SSWelfareDailySignInPopupManager *signInMgr = [SSWelfareDailySignInPopupManager new];
    SSWelfareKMPIcePopupService *iceService = [SSWelfareKMPIcePopupService new];
    SSWelfareLoginOptHalfScreenPopupManager *loginHalfMgr = [SSWelfareLoginOptHalfScreenPopupManager new];
    SSWelfareShortVideoCollectTaskPopupHandler *collectHandler = [SSWelfareShortVideoCollectTaskPopupHandler new];
    SSWelfareExitWPageLocatePopupResourceHandler *exitLocate = [SSWelfareExitWPageLocatePopupResourceHandler new];
    UIView *container = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 32, 32)];
    container.backgroundColor = UIColor.blackColor;
    [self.window.rootViewController.view addSubview:container];

    // Disabled HGRedPacket must preserve all welfare pendant managers, controllers, popups, and assemble views.
    [svMgr tryShowPendant];
    [svMgr showAfterHidingTemp];
    [svMgr addHoverView];
    [svMgr triggerKmpPendantIfNeededWithAttachView:container];
    [globalMgr tryShowPendant];
    [globalMgr showAfterHidingTemp];
    [globalMgr addHoverView];
    [globalMgr triggerKmpPendantIfNeededWithAttachView:container];
    [listenMgr addHoverView];
    [listenMgr triggerKmpPendantIfNeededWithAttachView:container];
    [coinMgr tryShowEcomDetailPendant:container];
    [reachAdapter fireTopVCPopupEvent:@"home"];
    [reachAdapter triggerScenePopup:@"short_video"];
    SSCyberStudioPendant *disabledPendant = [SSCyberStudioPendant new];
    SSCyberStudioPendantAssembleView *disabledCyber = [[SSCyberStudioPendantAssembleView alloc]
        initWithFrame:CGRectMake(0, 0, 32, 32) andComponets:@[@"coin"]];
    disabledPendant.pendantView = disabledCyber;
    [disabledPendant attachTo:container];
    [disabledPendant appearWithAnimation];
    [disabledPendant showPendantSubViewsIfNeed];
    [disabledPendant showEdgeBubbleWithConfig:@"bubble"];
    [disabledPendant showTipsWithConfig:@"tip"];
    [self check:!HGIsEnabled(HGRedPacket) && svMgr.showCalls == 1 && svMgr.resumeCalls == 1 &&
        svMgr.hoverCalls == 1 && svMgr.kmpTriggerCalls == 1 && [svMgr shouldUseKmpShortVideoPendant] &&
        [svMgr isCommonCouldShowBubbleWithType:1] && [svMgr tryDisplayContinueShortVideoTaskEdgeBubble] &&
        [svMgr tryDisplayRedPacketSplitEdgeBubble] &&
        globalMgr.showCalls == 1 && globalMgr.resumeCalls == 1 && globalMgr.hoverCalls == 1 &&
        globalMgr.kmpTriggerCalls == 1 && [globalMgr shouldUseKmpGlobalPendant] &&
        [globalMgr isCommonCouldShowBubble] && [globalMgr tryShowRedpackSplitLoginPendantGuideBubble] &&
        [globalMgr tryShowFirstSmallTakeCashPendantGuideBubble] &&
        [globalMgr tryShowTreasureBoxPendantBubbleWithConfig:@"box"] &&
        [listenMgr canShowPendantInVC:UIViewController.class] && listenMgr.hoverCalls == 1 &&
        listenMgr.kmpTriggerCalls == 1 && [listenMgr shouldUseKmpListenPendant] &&
        [coinMgr enableExecuteWithEnterFrom:@"mall"] && coinMgr.ecomShowCalls == 1 &&
        [kmp shouldRequestAnyKmpPendant] && [kmp shouldUseKmpPendant:@"short_video"] &&
        [redPacketAdapter couldShowRedPacket] && [redPacketAdapter shouldForceShow:@"force"] &&
        [forceBridge popupBigRedPacketForceTaskKey:@"task"] &&
        [reachAdapter couldShowPopup] && reachAdapter.topVCEventCalls == 1 && reachAdapter.scenePopupCalls == 1 &&
        [signInMgr couldDailySignInPopupShow] &&
        [iceService shouldShowIcePopupWithKey:@"k" position:@"p"] &&
        [loginHalfMgr tryShowLoginOptHalfScreenPopup] &&
        [collectHandler tryShowCollectTaskRemindPopup] &&
        [exitLocate canDisplayExitWalfarePageLocatePopup] &&
        [exitLocate canDisplayExitWalfarePageLocatePopup:1] &&
        [exitLocate canShowExitWPageLocatePopup:1]
        name:@"disabled red-packet preference preserves welfare pendant managers, popups and KMP adapter"];
    [self check:disabledPendant.attachCalls == 1 && disabledPendant.appearCalls == 1 &&
        disabledPendant.subviewShowCalls == 1 && disabledPendant.bubbleCalls == 1 &&
        disabledPendant.tipCalls == 1 && disabledCyber.superview == container &&
        !disabledCyber.hidden && disabledCyber.alpha == 1.0 &&
        [disabledCyber hitTest:CGPointMake(16, 16) withEvent:nil] == disabledCyber &&
        [disabledCyber pointInside:CGPointMake(16, 16) withEvent:nil] &&
        HGGameWrapperHasRedPixel(container)
        name:@"disabled red-packet preference attaches, renders and hit-tests the CyberStudio pendant"];
    [disabledCyber removeFromSuperview];

    // Enable HGRedPacket and install hooks (plus idempotency check).
    HGSetEnabled(HGRedPacket, YES);
    HGInstallAds();
    HGInstallAds();

    [svMgr tryShowPendant];
    [svMgr showAfterHidingTemp];
    [svMgr addHoverView];
    [svMgr triggerKmpPendantIfNeededWithAttachView:container];
    [globalMgr tryShowPendant];
    [globalMgr showAfterHidingTemp];
    [globalMgr addHoverView];
    [globalMgr triggerKmpPendantIfNeededWithAttachView:container];
    [listenMgr addHoverView];
    [listenMgr triggerKmpPendantIfNeededWithAttachView:container];
    [coinMgr tryShowEcomDetailPendant:container];
    [reachAdapter fireTopVCPopupEvent:@"home"];
    [reachAdapter triggerScenePopup:@"short_video"];
    [self check:svMgr.showCalls == 1 && svMgr.resumeCalls == 1 && svMgr.hoverCalls == 1 &&
        svMgr.kmpTriggerCalls == 1 && ![svMgr shouldUseKmpShortVideoPendant] &&
        ![svMgr isCommonCouldShowBubbleWithType:1] && ![svMgr tryDisplayContinueShortVideoTaskEdgeBubble] &&
        ![svMgr tryDisplayRedPacketSplitEdgeBubble] &&
        globalMgr.showCalls == 1 && globalMgr.resumeCalls == 1 && globalMgr.hoverCalls == 1 &&
        globalMgr.kmpTriggerCalls == 1 && ![globalMgr shouldUseKmpGlobalPendant] &&
        ![globalMgr isCommonCouldShowBubble] && ![globalMgr tryShowRedpackSplitLoginPendantGuideBubble] &&
        ![globalMgr tryShowFirstSmallTakeCashPendantGuideBubble] &&
        ![globalMgr tryShowTreasureBoxPendantBubbleWithConfig:@"box"] &&
        ![listenMgr canShowPendantInVC:UIViewController.class] && listenMgr.hoverCalls == 1 &&
        listenMgr.kmpTriggerCalls == 1 && ![listenMgr shouldUseKmpListenPendant] &&
        ![coinMgr enableExecuteWithEnterFrom:@"mall"] && coinMgr.ecomShowCalls == 1 &&
        ![kmp shouldRequestAnyKmpPendant] && ![kmp shouldUseKmpPendant:@"short_video"] &&
        ![redPacketAdapter couldShowRedPacket] && ![redPacketAdapter shouldForceShow:@"force"] &&
        ![forceBridge popupBigRedPacketForceTaskKey:@"task"] &&
        ![reachAdapter couldShowPopup] && reachAdapter.topVCEventCalls == 1 && reachAdapter.scenePopupCalls == 1 &&
        ![signInMgr couldDailySignInPopupShow] &&
        ![iceService shouldShowIcePopupWithKey:@"k" position:@"p"] &&
        ![loginHalfMgr tryShowLoginOptHalfScreenPopup] &&
        ![collectHandler tryShowCollectTaskRemindPopup] &&
        ![exitLocate canDisplayExitWalfarePageLocatePopup] &&
        ![exitLocate canDisplayExitWalfarePageLocatePopup:1] &&
        ![exitLocate canShowExitWPageLocatePopup:1]
        name:@"enabled red-packet preference declines welfare popups, force-show paths, reach triggers, and pendant entries"];

    SSCyberStudioPendant *blockedPendant = [SSCyberStudioPendant new];
    UIView *markerView = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 32, 32)];
    blockedPendant.pendantView = markerView;
    [blockedPendant attachTo:container];
    [blockedPendant appearWithAnimation];
    [blockedPendant showPendantSubViewsIfNeed];
    [blockedPendant showEdgeBubbleWithConfig:@"bubble"];
    [blockedPendant showTipsWithConfig:@"tip"];
    [self check:blockedPendant.attachCalls == 0 && blockedPendant.appearCalls == 0 &&
        blockedPendant.subviewShowCalls == 0 && blockedPendant.bubbleCalls == 0 &&
        blockedPendant.tipCalls == 0 && markerView.superview == nil
        name:@"enabled red-packet preference prevents SSWelfarePendant and SSCyberStudioPendant attachment and bubbles"];

    // Direct instantiation of SSCyberStudioPendantAssembleView and SSPendantAssembleView stays hidden and touch-transparent.
    UIView *feedControl = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 32, 32)];
    [container addSubview:feedControl];
    CGRect cyberRect = CGRectMake(4, 8, 32, 32);
    SSCyberStudioPendantAssembleView *cyberFrame = [[SSCyberStudioPendantAssembleView alloc]
        initWithFrame:cyberRect andComponets:@[@"coin"]];
    SSCyberStudioPendantAssembleView *cyberShort = [[SSCyberStudioPendantAssembleView alloc]
        initWithComponets:@[@"coin"]];
    SSPendantAssembleView *legacyView = [[SSPendantAssembleView alloc]
        initWithComponets:@[@"legacy"]];
    for (UIView *pendant in @[cyberFrame, cyberShort, legacyView]) {
        [container addSubview:pendant];
        pendant.hidden = NO;
        pendant.alpha = 1.0;
        [(id)pendant updateWithState:@"counting"];
    }
    [self check:CGRectEqualToRect(cyberFrame.frame, cyberRect) &&
        [cyberFrame.components isEqual:@[@"coin"]] &&
        [cyberShort.components isEqual:@[@"coin"]] &&
        [legacyView.components isEqual:@[@"legacy"]] &&
        cyberFrame.hidden && cyberFrame.alpha == 0.0 && !cyberFrame.userInteractionEnabled &&
        cyberFrame.updateCalls == 1 &&
        cyberShort.hidden && cyberShort.alpha == 0.0 && !cyberShort.userInteractionEnabled &&
        cyberShort.updateCalls == 1 &&
        legacyView.hidden && legacyView.alpha == 0.0 && !legacyView.userInteractionEnabled &&
        legacyView.updateCalls == 1 &&
        [cyberFrame hitTest:CGPointMake(16, 16) withEvent:nil] == nil &&
        ![cyberFrame pointInside:CGPointMake(16, 16) withEvent:nil] &&
        [legacyView hitTest:CGPointMake(16, 16) withEvent:nil] == nil &&
        ![legacyView pointInside:CGPointMake(16, 16) withEvent:nil] &&
        [container hitTest:CGPointMake(16, 16) withEvent:nil] == feedControl &&
        !HGGameWrapperHasRedPixel(container)
        name:@"direct CyberStudio and legacy assemble views preserve initializer ABI, stay hidden/zero-alpha and pass touches through to feed controls"];

    // Verify UIView itself was NOT mutated by local overrides on pendant assemble views.
    UIView *ordinary = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 32, 32)];
    ordinary.backgroundColor = UIColor.redColor;
    [container addSubview:ordinary];
    ordinary.hidden = NO;
    ordinary.alpha = 1.0;
    [self check:!ordinary.hidden && ordinary.alpha == 1.0 &&
        [container hitTest:CGPointMake(16, 16) withEvent:nil] == ordinary &&
        HGGameWrapperHasRedPixel(container)
        name:@"pendant view guards are scoped to pendant subclasses and leave ordinary UIView visibility untouched"];

    [container removeFromSuperview];
    HGSetEnabled(HGRedPacket, NO);
}
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session
        options:(UISceneConnectionOptions *)options {
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = [UIViewController new];
    [self.window makeKeyAndVisible];
    self.checks = [NSMutableArray array];
    NSUserDefaults *defaults = NSUserDefaults.standardUserDefaults;
    [defaults removePersistentDomainForName:NSBundle.mainBundle.bundleIdentifier];
    // Start this opt-out/opt-in series with explicit off choices before installing any hooks.
    for (HGFeature f=0;f<HGFeatureCount;f++) HGSetEnabled(f,NO);
    SSShortVideoAdService *feed = [SSShortVideoAdService new];
    SSBizVideoAdCommonAdClient *mismatch = [SSBizVideoAdCommonAdClient new];
    SSBizVideoPatchAdService *patch = [SSBizVideoPatchAdService new];
    SSShortVideoLiveService *live = [SSShortVideoLiveService new];
    SSShortVideoRecommendOutterListDataSource *mixed = [SSShortVideoRecommendOutterListDataSource new];
    IESLiveUGBenefitCouponFragment *coupon = [IESLiveUGBenefitCouponFragment new];
    BDADBackPatchAdService *back = [BDADBackPatchAdService new];
    BDADPlotTouchAdService *plot = [BDADPlotTouchAdService new];
    BDADShortVideoSideBarPatchSwitchComponent *sidebar = [BDADShortVideoSideBarPatchSwitchComponent new];
    SSVideoMiniGameService *games = [SSVideoMiniGameService new];
    Method gameFactory = class_getInstanceMethod(SSVideoMiniGameService.class,
        @selector(createFeedPageDataModelWithCellViewData:listVCContext:));
    IMP originalGameFactory = method_getImplementation(gameFactory);
    Method seriesGame = class_getClassMethod(SSBizVideoABTestHelper.class, @selector(enableSeriesEndDirectGame));
    IMP originalSeriesGame = method_getImplementation(seriesGame);
    Method force = class_getClassMethod(SSBizVideoAdABTestHelper.class, @selector(enableEcomForceCard));
    IMP originalForce = method_getImplementation(force);
    Method wrongABI = class_getInstanceMethod(SSBizVideoAdCommonAdClient.class, @selector(shouldRequestShortVideoAd:));
    IMP originalWrongABI = method_getImplementation(wrongABI);
    Method naturalInsert = class_getInstanceMethod(SSNaturalAdManager.class, @selector(tryInsertDataToSaaS:));
    IMP originalNaturalInsert = method_getImplementation(naturalInsert);
    HGInstallAds();
    SSBookMallLynxMarketingPopupContext *marketing=[SSBookMallLynxMarketingPopupContext new];
    BOOL ordinaryPresentation=marketing.validationFailureReason==nil;
    SSInsertScreenRecommendService *inserts=[SSInsertScreenRecommendService new];
    HGInsertMessageFixture *message=[HGInsertMessageFixture new];
    HGAppearanceSet(@"chrome.showTheaterPromotion",@NO,nil);
    BOOL insertsOK=YES;
    for(NSNumber *kind in @[@2,@7,@6,@8]) {
        message.messageType=kind.intValue;
        insertsOK &= [inserts checkMessage:message shouldShowInVC:self]==(kind.intValue==6 || kind.intValue==8);
    }
    HGAppearanceSet(@"chrome.showTheaterPromotion",@YES,nil);
    message.messageType=2;
    [self check:insertsOK && [inserts checkMessage:message shouldShowInVC:self] &&
        ![inserts checkMessage:message shouldShowInVC:nil]
        name:@"insert promotions can be disabled without blocking recommendations or youth-mode dialogs"];
    HGAppearanceSet(@"chrome.showTheaterPromotion",@NO,nil);
    SSDialogView *dialog=[[SSDialogView alloc] initWithFrame:self.window.bounds];
    SSStartUpInsertScreenView *poster=[[SSStartUpInsertScreenView alloc] initWithFrame:CGRectMake(85,272,270,412)];
    __block NSUInteger closes=0;
    poster.clickCloseAction=^{closes++;};
    [dialog addSubview:poster];
    [self.window.rootViewController.view addSubview:dialog];
    dispatch_async(dispatch_get_main_queue(), ^{
        [self check:closes==1 && !dialog.superview && !poster.window
            name:@"a directly mounted insert uses the native close action once and releases the entire scrim"];
    });
    [self checkVideoKeywords];
    BDADShortVideoCommonAdManager *homepageAds=[BDADShortVideoCommonAdManager new];
    BDADShortVideoAdStrategyImp *strategy=[BDADShortVideoAdStrategyImp new];
    BDADShortVideoNewManager *newMgr=[BDADShortVideoNewManager new];
    id disableReason=nil;
    [self check:[[homepageAds homepageCard:@"quote" cached:YES] isEqual:@"quote"] &&
        [[homepageAds homepageCard:@"external-game" cached:NO] isEqual:@"external-game"] &&
        [homepageAds shouldRequestShortVideoAd] && [homepageAds shouldRequestPauseAd] && [homepageAds shouldRequestPatchAd] &&
        [strategy shouldRequestShortVideoAd:0] && [strategy shouldRequestPauseAd:1] && [strategy shouldRequestPatchAd:2] &&
        ![newMgr isDisableRequestAd:0 reason:&disableReason] && [disableReason isEqual:@"nativeAllowed"] &&
        [newMgr isEnableAd:0 reason:&disableReason] && [disableReason isEqual:@"nativeAllowed"] &&
        homepageAds.cacheLookups==2 && homepageAds.requests==1
        name:@"an explicit feed opt-out keeps the original homepage cache and 7.4.7 request paths"];
    SSShortVideoInsertModel *sdk=[SSShortVideoInsertModel new];
    sdk.materielData=[HGAdMaterialFixture new];
    sdk.materielData.contentModel=[HGAdContentFixture new];
    HGAdContextFixture *context=[HGAdContextFixture new];
    context.sceneType=2;sdk.materielData.contentModel.context=context;
    HGHomepageInsertFixture *stockQueue=[FQVShortVideoListVCInsertComponent new];
    [self check:[stockQueue insertModel:sdk videoIndex:7 isAfter:YES]==7 &&
        [stockQueue insertModel:sdk videoDataModelUUID:8]==8 && stockQueue.accepted==2
        name:@"the disabled feed filter forwards both SDK homepage insertion paths"];
    [self checkSidebarGameCenterWithGames:games];
    [self checkProfileShortcutColumns];
    [self checkScreenshotShopping];
    [self checkNaturalAdInsertionEnabled:NO original:originalNaturalInsert];
    [self checkGameBindingHidden:NO];
    SSShortVideoFeedDirectGameContentModel *disabledGame = HGDisplayingGame(SSShortVideoFeedDirectGameFeedPageHost.class);
    [self check:[[games createDirectGameContentModelWithCellViewData:@"game" source:1 host:nil] isEqual:@"game"] &&
        [[games createDirectGameContentModelWithCellViewData:@"game" source:2 host:nil] isEqual:@"game"]
        name:@"disabled feed filtering preserves direct-game feed and series models"];
    [self check:[HGGameFeedFixture(games) isEqual:@[@"drama-1", @"game-legacy", @"game-native", @"drama-2"]]
        name:@"disabled feed filtering preserves legacy and native game cards in order"];
    [self check:[SSBizVideoABTestHelper enableSeriesEndDirectGame]
        name:@"disabled filtering preserves the series-end game decision"];
    [defaults setBool:YES forKey:@"HongguoGlass.miniGamePendant"];
    HGInstallAds();
    [self check:[[games createFeedPageDataModelWithCellViewData:@"game-legacy" listVCContext:nil] isEqual:@"game-legacy"]
        name:@"the bookstore pendant preference does not implicitly filter feed games"];
    NSUInteger gameCreationsBeforeFiltering = gameModelCreations;
    [self check:[[live createFeedLiveInsertModelWithRoomModel:@"room"] isEqual:@"room"]
        name:@"disabled filtering preserves client inserted live models"];
    [self check:[[mixed liveFeedDataModelWithCellViewData:@"live-cell"] isEqual:@"live-cell"]
        name:@"disabled filtering preserves server mixed live models"];
    [self check:[coupon shouldShowBalanceCouponPopup] && [coupon shouldShowExpansionCouponPopup]
        name:@"disabled marketing filtering preserves automatic coupon decisions"];
    [self check:[SSCouponPopupFrequencyHelper canShowPopup:@"popup"]
        name:@"disabled startup commerce keeps its coupon queue eligibility"];
    [self check:[back shouldShowAdWithContext:@"context"] && [plot canShowPlotAdWithContext:@"context"] &&
        [plot canRequestAdWithPlaybackTime:19.75 context:@"context"] &&
        [sidebar isAvailableWithCtx:@"context"] && [sidebar shouldShowWithCtx:@"context"]
        name:@"disabled patch filtering preserves return, plot and sidebar branches"];
    [self check:[SSBizVideoAdABTestHelper enableEcomForceCard] && forceRequests == 1
        name:@"disabled feed filtering preserves the host commerce decision"];
    [self check:![feed shouldDisableCurrentShortVideoFeedAdByBizRulesWithContext:nil] && feedRequests == 1
        name:@"disabled filtering preserves the host feed path"];
    __block id readyValue = nil;
    [patch showPatchAdViewWithContext:nil seriesId:nil vId:nil currentTime:12.5
        patchAdViewReadyBlock:^(id value) { readyValue = value; } removeBlock:nil];
    [self check:[readyValue isEqual:@"host-ad"] && patch.originalCalls == 1
        name:@"disabled patch filtering preserves the original ready callback"];

    [defaults setBool:YES forKey:@"HongguoGlass.feed"];
    [defaults setBool:YES forKey:@"HongguoGlass.pause"];
    [defaults setBool:YES forKey:@"HongguoGlass.patch"];
    HGInstallAds();
    id feedReason=nil,pauseReason=nil,patchReason=nil,otherReason=nil;
    [self check:![strategy shouldRequestShortVideoAd:1 adType:0] &&
        ![strategy shouldRequestShortVideoAd:1 adType:1] && ![strategy shouldRequestShortVideoAd:1 adType:2] &&
        [strategy shouldRequestShortVideoAd:1 adType:99] && ![strategy shouldRequestShortVideoAd:0 adType:99] &&
        [BDADShortVideoContainerPropAccessor shouldSkipCopyPortraitAdsOnEnterLandscapeWithContext:nil]
        name:@"typed requests preserve other business decisions and decline portrait ad copies into landscape"];
    [self check:![homepageAds homepageCard:@"quote" cached:YES] &&
        ![homepageAds homepageCard:@"external-game" cached:NO] &&
        ![homepageAds shouldRequestShortVideoAd] && ![homepageAds shouldRequestPauseAd] && ![homepageAds shouldRequestPatchAd] &&
        ![strategy shouldRequestShortVideoAd:0] && ![strategy shouldRequestPauseAd:1] && ![strategy shouldRequestPatchAd:2] &&
        [newMgr isDisableRequestAd:0 reason:&feedReason] && [feedReason isEqual:@"forbidPlayletAd"] &&
        [newMgr isDisableRequestAd:1 reason:&pauseReason] && [pauseReason isEqual:@"forbidPlayletAd"] &&
        [newMgr isDisableRequestAd:2 reason:&patchReason] && [patchReason isEqual:@"forbidPlayletAd"] &&
        ![newMgr isDisableRequestAd:99 reason:&otherReason] && [otherReason isEqual:@"nativeAllowed"] &&
        ![newMgr isEnableAd:0 reason:&feedReason] && [feedReason isEqual:@"forbidPlayletAd"] &&
        ![newMgr isEnableAd:1 reason:&pauseReason] && [pauseReason isEqual:@"forbidPlayletAd"] &&
        ![newMgr isEnableAd:2 reason:&patchReason] && [patchReason isEqual:@"forbidPlayletAd"] &&
        [newMgr isEnableAd:99 reason:&otherReason] && [otherReason isEqual:@"nativeAllowed"] &&
        homepageAds.cacheLookups==2 && homepageAds.requests==1
        name:@"the recommendation gate and 7.4.7 strategy/new-manager gates decline feed, pause and patch ad requests before network traffic"];
    SSBizVideoAdInsertMaterielData *prepared=[SSBizVideoAdInsertMaterielData new];
    SSShortVideoInsertModel *nonAdInsert=[SSShortVideoInsertModel new];
    BOOL preserved=YES;
    for (HGHomepageInsertFixture *queue in @[[FQVShortVideoListVCInsertComponent new],[FQVShortVideoListVCLandSpaceInsertComponent new]]) {
        SSNaturalAdData *countdown=[SSNaturalAdData new];countdown.forceWatchTime=1;
        SSShortVideoUUIDInsertItem *adItem=[SSShortVideoUUIDInsertItem new];adItem.insertModel=countdown;
        SSShortVideoUUIDInsertItem *episode=[SSShortVideoUUIDInsertItem new];episode.insertModel=nonAdInsert;
        NSArray *items=@[adItem,episode];
        preserved &= [queue insertModelArr:@[countdown,[SSEcomForceAdData new],nonAdInsert,prepared,@"drama"]]==7 &&
            [queue.batch isEqual:@[nonAdInsert,@"drama"]] && [queue insertItemArr:items]==8 &&
            [queue.batch isEqual:@[episode]] && items.count==2 && [queue insertModelArr:@[countdown]]==2 &&
            [queue insertItemArr:@[adItem]]==([queue isKindOfClass:FQVShortVideoListVCLandSpaceInsertComponent.class] ? 4 : 2) &&
            [queue.batch isEqual:@[episode]];
        prepared.isInShortVideoHomePage=YES;
        preserved &= [queue insertModel:prepared videoIndex:7 isAfter:YES]==2 &&
            [queue insertModel:prepared videoDataModelUUID:8]==2 && !queue.accepted;
        SSNaturalAdData *commercial=[SSNaturalAdData new];
        preserved &= [queue insertModel:commercial videoIndex:7 isAfter:YES]==2 &&
            [queue insertModel:commercial videoDataModelUUID:8]==2 && !queue.accepted;
        prepared.isInShortVideoHomePage=NO;
        HGAdSubMaterielFixture *subPrepared=[HGAdSubMaterielFixture new];
        preserved &= [queue insertModel:prepared videoIndex:7 isAfter:YES]==2 &&
            [queue insertModel:prepared videoDataModelUUID:8]==2 &&
            [queue insertModel:subPrepared videoIndex:7 isAfter:YES]==2 &&
            [queue insertModel:subPrepared videoDataModelUUID:8]==2 &&
            [queue insertModel:@"ordinary drama" videoDataModelUUID:8]==8 && queue.accepted==1;
        sdk.materielData.contentModel.context=context;
        for (NSNumber *scene in @[@0,@1,@2,@3,@4]) {
            context.sceneType=scene.integerValue;
            preserved &= [queue insertModel:sdk videoIndex:7 isAfter:YES]==2 &&
                [queue insertModel:sdk videoDataModelUUID:8]==2 && queue.accepted==1;
        }
        sdk.materielData.contentModel.context=nil;
        preserved &= [queue insertModel:sdk videoDataModelUUID:8]==2 &&
            [queue insertModel:nonAdInsert videoIndex:7 isAfter:NO]==7 &&
            [queue insertModel:nonAdInsert videoDataModelUUID:8]==8 && queue.accepted==3;
    }
    [self check:preserved name:@"both portrait and landscape queues reject homepage and inner-series ad models while preserving non-ad insertions"];
    [self checkNaturalAdInsertionEnabled:YES original:originalNaturalInsert];
    [self checkGameBindingHidden:YES];
    [self checkForwardingInterposers];
    [self check:[games createFeedPageDataModelWithCellViewData:@"game-legacy" listVCContext:nil] == nil &&
        [games createFeedPageDataModelWithCellViewData:@"game-native" listVCContext:@"context"] == nil &&
        gameModelCreations == gameCreationsBeforeFiltering
        name:@"both game feed variants are declined before host model construction"];
    [self check:[HGGameFeedFixture(games) isEqual:@[@"drama-1", @"drama-2"]]
        name:@"the caller nil guard omits game cards without empty entries or reordering drama"];
    [self check:![SSBizVideoABTestHelper enableSeriesEndDirectGame]
        name:@"series-end game insertion takes its disabled preparation branch"];
    [self check:[games createDirectGameContentModelWithCellViewData:@"game" source:1 host:nil] == nil &&
        [games createDirectGameContentModelWithCellViewData:@"game" source:2 host:nil] == nil
        name:@"both direct-game callers receive the existing nil outcome"];
    [[SSGameService new] enterGame:@"selected-game"];
    [self check:manualGameEntries == 1 name:@"an independently selected game still reaches the launch service"];
    [self check:[live createFeedLiveInsertModelWithRoomModel:@"room"] == nil
        name:@"client inserted live models are declined before queueing"];
    [self check:[mixed liveFeedDataModelWithCellViewData:@"live-cell"] == nil
        name:@"server mixed live conversion uses the caller nil-skip path"];
    [self check:[[mixed videoDataModelWithCellViewData:@"drama-cell"] isEqual:@"drama-cell"]
        name:@"ordinary drama conversion is not hooked"];
    [self check:[[live createDirectLiveRoomInnerListWithParamsMaker:@"manual-room"] isEqual:@"manual-room"]
        name:@"explicit live room creation stays available"];
    [self check:[coupon shouldShowBalanceCouponPopup] && [coupon shouldShowExpansionCouponPopup]
        name:@"feed filtering does not activate the separate coupon preference"];
    [self check:![back shouldShowAdWithContext:@"context"] && ![plot canShowPlotAdWithContext:@"context"]
        name:@"patch filtering declines return and plot display at their business gates"];
    [self check:![back shouldRequestAdWithPlaybackTime:19.75 duration:60.5 context:@"context"]
        name:@"the two doubles plus object ABI declines return-ad preloading"];
    [self check:![plot canRequestAdWithPlaybackTime:19.75 context:@"context"]
        name:@"the double plus object ABI safely declines plot requests"];
    [self check:![sidebar isAvailableWithCtx:@"context"] && ![sidebar shouldShowWithCtx:@"context"]
        name:@"sidebar filtering covers availability and the bypass-capable display gate"];
    [self check:[SSCouponPopupFrequencyHelper canShowPopup:@"popup"]
        name:@"patch filtering keeps the separate startup commerce preference"];
    [defaults setBool:YES forKey:@"HongguoGlass.commerce"];
    [defaults setBool:YES forKey:@"HongguoGlass.marketing"];
    HGInstallAds();
    [self check:ordinaryPresentation && marketing.validationFailureReason.length>0
        name:@"theater marketing presentation uses its native decline path when filtering is enabled"];
    [self check:![coupon shouldShowBalanceCouponPopup] && ![coupon shouldShowExpansionCouponPopup]
        name:@"marketing filtering declines both automatic coupon requests"];
    [self check:![SSCouponPopupFrequencyHelper canShowPopup:@"popup"]
        name:@"startup commerce filtering uses the coupon queue reject branch"];
    [self check:![SSBizVideoAdABTestHelper enableEcomForceCard] && forceRequests == 1
        name:@"feed filtering disables forced commerce before its request path"];
    [self check:![SSBizVideoAdABTestHelper enableEcomForceCard] && ![back shouldShowAdWithContext:@"context"] &&
        forceRequests == 1
        name:@"cached selector and class gate lookup preserves repeated class and instance decisions"];
    [self checkWelfareRedPacketPendantsAndPopups];
    [self check:[feed shouldDisableCurrentShortVideoFeedAdByBizRulesWithContext:@"context"] && feedRequests == 1
        name:@"existing feed suppression still returns the host skip decision"];
    [self check:[mismatch shouldRequestShortVideoAd:nil] == 42 &&
        method_getImplementation(wrongABI) == originalWrongABI
        name:@"an incompatible host ABI remains untouched"];
    [feed enterLiveRoom];
    [self check:manualEntries == 1 name:@"manual live entry is not hooked"];
    // Restore the fixture's host IMP to model a fresh process after turning off.
    method_setImplementation(force, originalForce);
    method_setImplementation(gameFactory, originalGameFactory);
    method_setImplementation(seriesGame, originalSeriesGame);
    [defaults setBool:NO forKey:@"HongguoGlass.feed"];
    HGInstallAds();
    [self check:[SSBizVideoAdABTestHelper enableEcomForceCard] && forceRequests == 2
        name:@"a fresh host implementation stays enabled after turning the option off"];
    [self check:[SSBizVideoABTestHelper enableSeriesEndDirectGame] &&
        [HGGameFeedFixture(games) isEqual:@[@"drama-1", @"game-legacy", @"game-native", @"drama-2"]]
        name:@"fresh host game implementations remain original after disabling feed filtering"];
    [self checkCouponBubbleAndFeedQuestionnaire];
    [self checkPatchLifecycleWithCompletion:^{
        [self checkDisplayedGamesWithDisabledModel:disabledGame];
    }];
}
- (void)checkCouponBubbleAndFeedQuestionnaire {
    BOOL savedCoupon = HGIsEnabled(HGCouponBubble);
    BOOL savedSurvey = HGIsEnabled(HGSurvey);
    BOOL savedFeed = HGIsEnabled(HGFeed);

    HGSetEnabled(HGCouponBubble, YES);
    SSBubbleConfigFixture *couponCfg = [SSBubbleConfigFixture new];
    couponCfg.text = @"1275元消费券待领取";
    SSBubbleView *couponBubble = [[SSBubbleView alloc] initWithFrame:CGRectMake(20, 40, 180, 32)];
    [couponBubble setupWithConfig:couponCfg];
    BOOL blockedDisplay = ![couponBubble shouldDisplay:couponCfg];
    [couponBubble showInGuideQueue:@"queue"];
    [couponBubble showWithContext:couponCfg];
    [self.window addSubview:couponBubble];
    BOOL couponHidden = blockedDisplay && couponBubble.hidden && couponBubble.alpha < 0.01 &&
        couponBubble.queueShows == 0 && couponBubble.contextShows == 0;
    [couponBubble removeFromSuperview];

    SSBubbleConfigFixture *guideCfg = [SSBubbleConfigFixture new];
    guideCfg.text = @"长按可开启倍速播放";
    SSBubbleView *guideBubble = [[SSBubbleView alloc] initWithFrame:CGRectMake(20, 80, 180, 32)];
    [guideBubble setupWithConfig:guideCfg];
    BOOL guideAllowed = [guideBubble shouldDisplay:guideCfg];
    [guideBubble showInGuideQueue:@"queue"];
    [self.window addSubview:guideBubble];
    BOOL guidePreserved = guideAllowed && !guideBubble.hidden && guideBubble.alpha > 0.9 && guideBubble.queueShows == 1;
    [guideBubble removeFromSuperview];

    HGSetEnabled(HGCouponBubble, NO);
    SSBubbleView *restoredCoupon = [[SSBubbleView alloc] initWithFrame:CGRectMake(20, 120, 180, 32)];
    [restoredCoupon setupWithConfig:couponCfg];
    BOOL allowedWhenOff = [restoredCoupon shouldDisplay:couponCfg];
    [restoredCoupon showWithContext:couponCfg];
    [self.window addSubview:restoredCoupon];
    BOOL couponRestored = allowedWhenOff && !restoredCoupon.hidden && restoredCoupon.contextShows == 1;
    [restoredCoupon removeFromSuperview];
    [self check:couponHidden && guidePreserved && couponRestored
        name:@"coupon bubble toggle blocks 消费券提示气泡 while preserving generic tooltips and restores when disabled"];

    HGSetEnabled(HGFeed, NO);
    HGSetEnabled(HGSurvey, YES);
    HGInstallAds();
    SSShortVideoQuestionnaireCardModel *surveyCard = [SSShortVideoQuestionnaireCardModel new];
    surveyCard.questionnaireData = @{@"id": @"q-1"};
    HGKeywordFixtureCell *dramaNamedSurvey = [HGKeywordFixtureCell new];
    dramaNamedSurvey.filterableSeriesVideoData = [HGKeywordFixtureCell new];
    [dramaNamedSurvey.filterableSeriesVideoData setTitle:@"调研问卷风云"];
    SSShortVideoRecommendOutterListDataSource *feedSource = [SSShortVideoRecommendOutterListDataSource new];
    [feedSource reqVideoDataIfNeedWithCellViewDataArr:@[dramaNamedSurvey, surveyCard] beforeBuild:nil completion:nil];
    BOOL filteredFeedPage = [feedSource.built isEqual:@[dramaNamedSurvey]];
    FQVShortVideoListVCInsertComponent *inserter = [FQVShortVideoListVCInsertComponent new];
    NSInteger surveyInsert = [inserter insertModel:surveyCard videoIndex:5 isAfter:YES];
    NSInteger dramaInsert = [inserter insertModel:dramaNamedSurvey videoIndex:5 isAfter:YES];
    BOOL blockedInsert = (surveyInsert == 2 && dramaInsert == 5);
    HGSetEnabled(HGSurvey, NO);
    [feedSource reqVideoDataIfNeedWithCellViewDataArr:@[dramaNamedSurvey, surveyCard] beforeBuild:nil completion:nil];
    BOOL keptWhenSurveyOff = [feedSource.built isEqual:@[dramaNamedSurvey, surveyCard]] &&
        [inserter insertModel:surveyCard videoIndex:7 isAfter:YES] == 7;
    [self check:filteredFeedPage && blockedInsert && keptWhenSurveyOff
        name:@"HGSurvey blocks full-screen questionnaire feed cards across pagination and insert components independently of HGFeed while preserving ordinary dramas"];

    HGSetEnabled(HGCouponBubble, savedCoupon);
    HGSetEnabled(HGSurvey, savedSurvey);
    HGSetEnabled(HGFeed, savedFeed);
}
- (void)finish {
    NSUInteger failed = 0;
    for (NSDictionary *check in self.checks) failed += ![check[@"passed"] boolValue];
    NSDictionary *report = @{@"plugin": HG_PLUGIN_NAME, @"version": HG_PLUGIN_VERSION,
        @"scope": @"production hooks with controlled Objective-C host fixtures; not device acceptance",
        @"status": failed ? @"failed" : @"passed", @"failed": @(failed),
        @"total": @(self.checks.count), @"checks": self.checks};
    NSURL *directory = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory
        inDomains:NSUserDomainMask].firstObject;
    NSData *data = [NSJSONSerialization dataWithJSONObject:report options:NSJSONWritingPrettyPrinted error:nil];
    [data writeToURL:[directory URLByAppendingPathComponent:@"ads-results.json"] atomically:YES];
}
@end

@interface HGAdsAppDelegate : UIResponder <UIApplicationDelegate>
@end
@implementation HGAdsAppDelegate
- (UISceneConfiguration *)application:(UIApplication *)application
        configurationForConnectingSceneSession:(UISceneSession *)session
        options:(UISceneConnectionOptions *)options {
    UISceneConfiguration *configuration = [[UISceneConfiguration alloc]
        initWithName:@"HonggoAdsTest" sessionRole:session.role];
    configuration.delegateClass = HGAdsTests.class;
    return configuration;
}
@end

int main(int argc, char *argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(HGAdsAppDelegate.class));
    }
}
