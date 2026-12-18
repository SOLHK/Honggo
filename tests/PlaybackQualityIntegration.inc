@interface FQVShortVideoListVCPlayComponent : NSObject
@property(nonatomic,strong) id listVCContext;
@property(nonatomic) NSUInteger nativePlays;
@property(nonatomic) NSUInteger nativeDisplays;
- (void)dataModelDidPlay:(id)model;
- (void)cellView:(id)cell vPlayerReadyToDisplay:(id)event;
- (NSInteger)finishActionTypeAtCurrentTimeWithVideoDataModel:(NSNumber *)model;
@end
@implementation FQVShortVideoListVCPlayComponent
- (void)dataModelDidPlay:(id)model {self.nativePlays++;}
- (void)cellView:(id)cell vPlayerReadyToDisplay:(id)event {self.nativeDisplays++;}
- (NSInteger)finishActionTypeAtCurrentTimeWithVideoDataModel:(NSNumber *)model {return model.integerValue;}
@end
@interface SSShortVideoLandscapeSessionDataSource : NSObject
- (BOOL)isAutoInflowBlockedForVideoDataModel:(NSNumber *)model;
@end
@implementation SSShortVideoLandscapeSessionDataSource
- (BOOL)isAutoInflowBlockedForVideoDataModel:(NSNumber *)model {return model.boolValue;}
@end

@interface HGPreviewSegmentFixture : NSObject
@property(nonatomic) NSInteger vid;
@end
@implementation HGPreviewSegmentFixture @end

@interface SSShortVideoExtraInfoModel : NSObject
@property(nonatomic,strong) id insertHighlightModel;
@end
@implementation SSShortVideoExtraInfoModel @end
@interface FQVShortVideoListStartModel : NSObject
@property(nonatomic,copy) NSString *vid;
@property(nonatomic) NSTimeInterval startTime;
@end
@implementation FQVShortVideoListStartModel @end
@interface FQVPlayerModel : NSObject
@property(nonatomic,copy) NSString *videoId;
@property(nonatomic) NSTimeInterval currentPlaybackTime;
@property(nonatomic) NSTimeInterval duration;
@end
@implementation FQVPlayerModel
- (id)videoInfo {return self;}
- (id)model {return self;}
@end
@interface HGPreviewRouteFixture : NSObject
@property(nonatomic,weak) id currentPlayModel;
@property(nonatomic,weak) id model;
@property(nonatomic,strong) HGPreviewSegmentFixture *segment;
@property(nonatomic,strong) FQVPlayerModel *vPlayer;
@property(nonatomic,strong) SSShortVideoExtraInfoModel *extraInfoModel;
@property(nonatomic,copy) NSArray *videoList;
@property(nonatomic,copy) NSString *seriesId;
@property(nonatomic,copy) NSString *vid;
@property(nonatomic) BOOL isEpisodeModel;
@property(nonatomic) BOOL isAlbumVideoType;
@end
@implementation HGPreviewRouteFixture
- (id)cellViewContext {return self;}
- (id)shortVideoModel {return self;}
- (id)seriesShortVideoModel {return self;}
- (id)videoData {return self;}
@end
@interface FQVShortVideoAreaModel : NSObject
@property(nonatomic) NSUInteger area;
@end
@implementation FQVShortVideoAreaModel @end
@interface FQVShortVideoOpenParams : NSObject
@property(nonatomic,strong) FQVShortVideoAreaModel *fromAreaModel;
@property(nonatomic) NSInteger quaPlayFrom;
@property(nonatomic,copy) NSString *vid;
@property(nonatomic,copy) NSString *seriesId;
@property(nonatomic,strong) id episodeInfo;
@property(nonatomic,strong) NSNumber *episodeIndexNumber;
@property(nonatomic,strong) FQVShortVideoListStartModel *startModel;
@property(nonatomic,copy) NSString *playFromStartVideoId;
@property(nonatomic,copy) NSString *playFromStartGuideText;
@property(nonatomic) BOOL forceInitModelUseProgress;
@property(nonatomic,strong) id playerPlaceholderContext;
@end
@implementation FQVShortVideoOpenParams @end
@interface SSShortVideoPlayerPlaceholderComponent : NSObject
- (BOOL)shouldReuseCurrentSeriesPlayerAsPlaceholderWithParams:(FQVShortVideoOpenParams *)params currentVideoDataModel:(id)currentVideoDataModel;
@end
@implementation SSShortVideoPlayerPlaceholderComponent
- (BOOL)shouldReuseCurrentSeriesPlayerAsPlaceholderWithParams:(FQVShortVideoOpenParams *)params currentVideoDataModel:(HGPreviewRouteFixture *)currentVideoDataModel {
    if (![params.seriesId isEqual:currentVideoDataModel.seriesId]) return NO;
    if (params.episodeIndexNumber) return NO;
    if (params.startModel.vid.length) return [params.startModel.vid isEqual:currentVideoDataModel.vid];
    NSString *epVid=[params.episodeInfo isKindOfClass:HGPreviewRouteFixture.class] ?
        [(HGPreviewRouteFixture *)params.episodeInfo vid] : nil;
    if (epVid.length) return [epVid isEqual:currentVideoDataModel.vid];
    return YES;
}
@end
@interface SSShortVideoRcmdHighlightVideoHandler : NSObject @end
@implementation SSShortVideoRcmdHighlightVideoHandler
+ (id)identifyClipVideoHighlightWithVideoDataModel:(HGPreviewRouteFixture *)model identifyTimeType:(NSUInteger)mode {
    return mode==1 ? model.segment : nil;
}
@end
@interface SSShortVideoManager : NSObject
@property(nonatomic) NSUInteger calls;
@end
@implementation SSShortVideoManager
- (void)shortVideoListVCContext:(id)context willShowSingleShortVideoListVCWithParams:(FQVShortVideoOpenParams *)params feedType:(NSInteger)type {
    self.calls++;
    if (!params.episodeIndexNumber) params.episodeIndexNumber=@1;
    if (!params.vid) params.vid=@"101";
}
@end

static void RunPreviewEpisodeChecks(void) {
    NSDictionary *saved=HGAppearanceValues();
    HGAppearanceApply(@{@"enabled":@NO,@"player.homePreviewRepair":@YES},nil);
    HGPreviewRouteFixture *card=[HGPreviewRouteFixture new];
    card.currentPlayModel=card;card.model=card;card.seriesId=@"series";card.vid=@"editor-cut";
    card.segment=[HGPreviewSegmentFixture new];card.segment.vid=107;
    card.extraInfoModel=[SSShortVideoExtraInfoModel new];card.extraInfoModel.insertHighlightModel=@1;
    card.vPlayer=[FQVPlayerModel new];card.vPlayer.videoId=card.vid;
    card.vPlayer.currentPlaybackTime=7.25;card.vPlayer.duration=40;
    FQVShortVideoListStartModel *history=[FQVShortVideoListStartModel new];history.vid=@"101";history.startTime=20;
    FQVShortVideoOpenParams *(^make)(void)=^{
        FQVShortVideoOpenParams *params=[FQVShortVideoOpenParams new];
        params.fromAreaModel=[FQVShortVideoAreaModel new];params.fromAreaModel.area=11;
        params.seriesId=@"series";params.startModel=history;params.forceInitModelUseProgress=YES;
        params.playFromStartVideoId=@"101";params.playFromStartGuideText=@"restart";
        return params;
    };
    SSShortVideoManager *manager=[SSShortVideoManager new];
    void (^open)(FQVShortVideoOpenParams *)=^(FQVShortVideoOpenParams *params) {
        [manager shortVideoListVCContext:card willShowSingleShortVideoListVCWithParams:params feedType:0];
    };
    SSShortVideoPlayerPlaceholderComponent *placeholder=[SSShortVideoPlayerPlaceholderComponent new];
    FQVShortVideoOpenParams *mapped=make();
    mapped.playerPlaceholderContext=@"preview-placeholder";
    open(mapped);
    Check([mapped.vid isEqual:@"107"] && !mapped.episodeIndexNumber && !mapped.startModel &&
        !mapped.playFromStartVideoId && !mapped.playFromStartGuideText && !mapped.forceInitModelUseProgress &&
        !mapped.playerPlaceholderContext &&
        ![placeholder shouldReuseCurrentSeriesPlayerAsPlaceholderWithParams:mapped currentVideoDataModel:card] &&
        !card.extraInfoModel.insertHighlightModel && manager.calls==1,
        @"a manual series capsule resolves its active author's segment before the episode list loads and blocks mismatched preview placeholder reuse, with the appearance master off");
    FQVShortVideoOpenParams *sameVidPlaceholder=[FQVShortVideoOpenParams new];
    sameVidPlaceholder.seriesId=@"series";sameVidPlaceholder.vid=@"editor-cut";
    Check([placeholder shouldReuseCurrentSeriesPlayerAsPlaceholderWithParams:sameVidPlaceholder currentVideoDataModel:card],
        @"series placeholder reuse remains enabled when opening the identical preview VID");
    sameVidPlaceholder.vid=@"native-series-target";
    Check([placeholder shouldReuseCurrentSeriesPlayerAsPlaceholderWithParams:sameVidPlaceholder currentVideoDataModel:card],
        @"a native series push can retain its player placeholder even when the clip and episode IDs differ");
    HGPreviewRouteFixture *episode=[HGPreviewRouteFixture new];episode.vid=@"107";episode.seriesId=card.seriesId;
    card.videoList=@[episode];
    FQVShortVideoOpenParams *loaded=make();open(loaded);
    Check(loaded.episodeInfo==episode && [loaded.vid isEqual:@"107"] && !loaded.startModel,
        @"a loaded matching episode supplies its own metadata without inheriting a different clip's playback clock");

    FQVShortVideoOpenParams *selected=make();selected.episodeIndexNumber=@5;open(selected);
    FQVShortVideoOpenParams *next=make();next.quaPlayFrom=901;open(next);
    FQVShortVideoOpenParams *otherArea=make();otherArea.fromAreaModel.area=9;open(otherArea);
    FQVShortVideoOpenParams *foreign=make();foreign.seriesId=@"another";open(foreign);
    card.model=episode;FQVShortVideoOpenParams *stale=make();open(stale);card.model=card;
    card.segment=nil;FQVShortVideoOpenParams *unmapped=make();open(unmapped);
    HGAppearanceSet(@"player.homePreviewRepair",@NO,nil);HGAppearanceSet(@"enabled",@YES,nil);
    card.segment=[HGPreviewSegmentFixture new];card.segment.vid=107;
    FQVShortVideoOpenParams *disabled=make();open(disabled);
    BOOL preserved=[selected.episodeIndexNumber isEqual:@5];
    for (FQVShortVideoOpenParams *params in @[selected,next,otherArea,foreign,stale,unmapped,disabled])
        preserved &= [params.vid isEqual:@"101"] && params.startModel==history && params.forceInitModelUseProgress;
    Check(preserved && manager.calls==9,@"unmapped or stale edits, foreign series, explicit selections, next and disabled routes preserve the native launch");
    HGAppearanceSet(@"player.homePreviewRepair",@YES,nil);
    card.isAlbumVideoType=YES;card.vid=@"101";card.vPlayer.videoId=card.vid;
    FQVShortVideoOpenParams *album=make();open(album);
    Check([album.vid isEqual:@"101"] && [album.episodeIndexNumber isEqual:@1] &&
        album.startModel!=history && [album.startModel.vid isEqual:@"101"] && album.startModel.startTime==7.25 &&
        history.startTime==20 && !album.forceInitModelUseProgress && !album.playFromStartVideoId,
        @"opening the identical album item resumes the live position using a separate VID-bound start model");
    card.vPlayer.currentPlaybackTime=card.vPlayer.duration;
    FQVShortVideoOpenParams *ended=make();open(ended);
    card.vPlayer.currentPlaybackTime=7;card.vPlayer.videoId=@"other-clock";
    FQVShortVideoOpenParams *foreignClock=make();open(foreignClock);
    Check(ended.startModel==history && foreignClock.startModel==history && ended.forceInitModelUseProgress,
        @"a finished album clip or a borrowed player's mismatched VID keeps native progress");
    HGAppearanceApply(saved,nil);
}

static void RunAutoEnterSeriesChecks(void) {
    RunPreviewEpisodeChecks();
    NSString *key=@"player.disableAutoEnterSeries";
    BOOL saved=HGAppearanceFlag(key);
    FQVShortVideoListVCPlayComponent *portrait=[FQVShortVideoListVCPlayComponent new];
    SSShortVideoLandscapeSessionDataSource *landscape=[SSShortVideoLandscapeSessionDataSource new];
    for(NSNumber *enabled in @[@YES,@NO]) {
        HGAppearanceSet(key,enabled,nil);
        BOOL correct=YES;
        for (NSInteger action=0;action<=7;action++) {
            NSInteger expected=enabled.boolValue && (action==4 || action==6) ? 2 : action;
            correct &= [portrait finishActionTypeAtCurrentTimeWithVideoDataModel:@(action)]==expected;
        }
        Check(correct && [landscape isAutoInflowBlockedForVideoDataModel:@NO]==enabled.boolValue &&
            [landscape isAutoInflowBlockedForVideoDataModel:@YES],
            enabled.boolValue ? @"automatic series routes stay on the current video in portrait and landscape" :
            @"disabling the setting restores each native completion decision");
    }
    HGAppearanceSet(key,saved ? @YES : @NO,nil);
}

@interface HGAVideoInfoFixture : NSObject
@property(nonatomic,copy) NSString *mainURLStr;
@property(nonatomic,copy) NSString *backupURL1;
@end
@implementation HGAVideoInfoFixture @end

@interface TTVideoEngineModel : NSObject
@property(nonatomic,copy) NSArray *supportedResolutionTypes;
@property(nonatomic,copy) NSString *videoID;
@property(nonatomic,copy) NSDictionary<NSNumber *, HGAVideoInfoFixture *> *videoInfoMap;
- (id)videoInfoForType:(NSUInteger)resolution;
@end
@implementation TTVideoEngineModel
- (id)videoInfoForType:(NSUInteger)resolution {
    if (!self.videoInfoMap) {
        HGAVideoInfoFixture *fallback=[HGAVideoInfoFixture new];
        fallback.mainURLStr=@"https://cdn.example.invalid/default.mp4";
        return fallback;
    }
    return self.videoInfoMap[@(resolution)];
}
@end

@interface HGAEngineBackoffFixture : NSObject
@property(nonatomic,strong) TTVideoEngineModel *videoModel;
@property(nonatomic) NSUInteger currentResolution;
@end
@implementation HGAEngineBackoffFixture @end

@interface FQVPlayerEngineDataResolutionItem : NSObject
@property(nonatomic,strong) TTVideoEngineModel *videoModel;
@property(nonatomic,strong) NSNumber *forceResolutionTypeNumber;
@property(nonatomic,strong) NSNumber *resolutionTypeNumberWithCache;
- (NSUInteger)finalResolutionTypeWithSupportResolutions:(NSArray *)supported videoModel:(id)model;
@end
@implementation FQVPlayerEngineDataResolutionItem
- (NSUInteger)finalResolutionTypeWithSupportResolutions:(NSArray *)supported videoModel:(id)model {
    return (self.forceResolutionTypeNumber ?: self.resolutionTypeNumberWithCache ?: @1).unsignedIntegerValue;
}
@end

static NSUInteger HGAQualityMenuExperiment;
@interface FQVShortVideoABTestHelper : NSObject @end
@implementation FQVShortVideoABTestHelper
+ (NSUInteger)shortVideoResolutionControl { return HGAQualityMenuExperiment; }
@end

@interface FQVShortVideoListVCPlayerComponent : NSObject
@property(nonatomic,weak) UIViewController *viewController;
@property(nonatomic) CGRect startupFrame;
@property(nonatomic) CGSize videoSize;
- (CGRect)videoPlayerViewFrameWithModel:(id)model;
- (CGRect)videoPlayerViewFrameWithModel:(id)model sourcePlayer:(id)sourcePlayer inheritedOriginY:(id)originY;
@property(nonatomic) CGRect avoidanceResult;
@property(nonatomic) NSUInteger avoidanceResets;
- (CGRect)horizontalVideoAvoidanceFrameFromDefaultFrame:(CGRect)frame model:(id)model;
- (void)resetHorizontalVideoAvoidance;
@property(nonatomic) BOOL enableResolutionEntrance;
@property(nonatomic,copy) NSDictionary *videoAllowResolutionDict;
@property(nonatomic,strong) TTVideoEngineModel *currentVideoDataModel;
@property(nonatomic) NSUInteger engineSwitches;
- (FQVPlayerEngineDataResolutionItem *)resolutionItemWithModel:(TTVideoEngineModel *)model;
@end
@implementation FQVShortVideoListVCPlayerComponent
- (id)canvasParams { return self; }
- (CGRect)videoPlayerViewFrameWithModel:(id)model { return self.startupFrame; }
- (CGRect)videoPlayerViewFrameWithModel:(id)model sourcePlayer:(id)sourcePlayer inheritedOriginY:(id)originY { return self.startupFrame; }
- (CGRect)horizontalVideoAvoidanceFrameFromDefaultFrame:(CGRect)frame model:(__unused id)model { return CGRectIsEmpty(self.avoidanceResult) ? frame : self.avoidanceResult; }
- (void)resetHorizontalVideoAvoidance { self.avoidanceResets++; }
- (id)listVCContext { return self; }
- (id)config { return self; }
- (FQVPlayerEngineDataResolutionItem *)resolutionItemWithModel:(TTVideoEngineModel *)model {
    FQVPlayerEngineDataResolutionItem *item=[FQVPlayerEngineDataResolutionItem new];
    item.videoModel=model;
    return item;
}
// The old play/display path would find a valid menu, player and switchable
// engine here. Counting the operation detects asynchronous writes after swiping.
- (id)currentPlayer { return self; }
- (id)shareComponent { return self; }
- (id)playerComponent { return self; }
- (id)videoEngine { return self; }
- (id)resolutionItem { return self; }
- (NSArray *)options { return self.videoAllowResolutionDict.allValues; }
- (NSArray *)supportedResolutionTypes { return self.currentVideoDataModel.supportedResolutionTypes; }
- (NSUInteger)currentResolution { return 1; }
- (float)playRate { return 1.0f; }
- (void)updateDropFrameStrategyWithPlayRate:(float)rate resolutionType:(NSUInteger)type {}
- (void)configResolution:(NSUInteger)type completion:(void(^)(BOOL,NSUInteger))completion {
    self.engineSwitches++;
    completion(YES,type);
}
@end

@interface HGAQualityCellFixture : NSObject
@property(nonatomic,strong) id model;
@end
@implementation HGAQualityCellFixture @end

static void RunPlaybackQualityChecks(void) {
    BOOL saved=HGAppearanceFlag(@"player.highestQuality");
    HGAppearanceSet(@"player.highestQuality",@YES,nil);
    HGAQualityMenuExperiment=1;
    FQVShortVideoListVCPlayerComponent *builder=[FQVShortVideoListVCPlayerComponent new];
    builder.enableResolutionEntrance=YES;
    builder.videoAllowResolutionDict=@{@0:@"360P",@1:@"480P",@8:@"540P",@2:@"720P",@3:@"1080P",@9:@"2160P"};
    TTVideoEngineModel *model=[TTVideoEngineModel new];
    model.supportedResolutionTypes=@[@8,@2,@9];
    FQVPlayerEngineDataResolutionItem *preload=[builder resolutionItemWithModel:model];
    NSUInteger selected=[preload finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:model];
    Check(selected==2 && !preload.forceResolutionTypeNumber,
        @"preload chooses the highest supported host menu entry, without creating a live-switch target");
    FQVPlayerEngineDataResolutionItem *start=[builder resolutionItemWithModel:model];
    start.forceResolutionTypeNumber=@(selected);
    model.supportedResolutionTypes=@[@1,@2,@3];
    Check([start finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:model]==selected,
        @"starting the preloaded episode retains its stream even when a higher quality becomes available");
    FQVPlayerEngineDataResolutionItem *fresh=[builder resolutionItemWithModel:model];
    Check([fresh finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:model]==3 &&
          [fresh finalResolutionTypeWithSupportResolutions:@[@9] videoModel:model]==1 &&
          [fresh finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:[TTVideoEngineModel new]]==1,
        @"fresh playback uses available 1080P and leaves unknown options or mismatched model decisions native");
    fresh.resolutionTypeNumberWithCache=@2;
    BOOL cached=[fresh finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:model]==2;
    fresh.forceResolutionTypeNumber=@1;
    Check(cached && [fresh finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:model]==1,
        @"a cached previous episode and an explicit manual/download resolution retain the native choice");
    for(NSUInteger gate=0;gate<2;gate++) {
        HGAQualityMenuExperiment=gate;
        builder.enableResolutionEntrance=!gate;
        FQVPlayerEngineDataResolutionItem *denied=[builder resolutionItemWithModel:model];
        Check([denied finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:model]==1,
            @"both native menu eligibility gates must allow quality selection");
    }
    builder.enableResolutionEntrance=YES;
    FQVPlayerEngineDataResolutionItem *unrelated=[FQVPlayerEngineDataResolutionItem new];
    unrelated.videoModel=model;
    Check([unrelated finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:model]==1,
        @"resolution requests from other host components keep their native choice");

    FQVShortVideoListVCPlayComponent *playing=[FQVShortVideoListVCPlayComponent new];
    playing.listVCContext=builder;
    HGAQualityCellFixture *cell=[HGAQualityCellFixture new];
    for(NSUInteger i=0;i<3;i++) {
        TTVideoEngineModel *episode=[TTVideoEngineModel new];
        episode.supportedResolutionTypes=model.supportedResolutionTypes;
        cell.model=builder.currentVideoDataModel=episode;
        [playing dataModelDidPlay:episode];
        [playing cellView:cell vPlayerReadyToDisplay:nil];
    }
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,0.8,false);
    Check(playing.nativePlays==3 && playing.nativeDisplays==3 && builder.engineSwitches==0,
        @"consecutive episode starts and ready-to-display callbacks never switch the active engine, including after the old delay");

    FQVPlayerEngineDataResolutionItem *pending=[builder resolutionItemWithModel:model];
    HGAppearanceSet(@"player.highestQuality",@NO,nil);
    Check([pending finalResolutionTypeWithSupportResolutions:model.supportedResolutionTypes videoModel:model]==1,
        @"turning off highest quality before a pending preload chooses its stream restores the native decision");

    // Unplayable URL validation & playback failure backoff:
    HGAppearanceSet(@"player.highestQuality",@YES,nil);
    TTVideoEngineModel *urlModel=[TTVideoEngineModel new];
    urlModel.videoID=@"vid-url-check-1";
    urlModel.supportedResolutionTypes=@[@1,@2,@3];
    HGAVideoInfoFixture *broken1080=[HGAVideoInfoFixture new];
    broken1080.mainURLStr=@"";
    HGAVideoInfoFixture *valid720=[HGAVideoInfoFixture new];
    valid720.mainURLStr=@"https://cdn.example.invalid/720p.mp4";
    HGAVideoInfoFixture *valid480=[HGAVideoInfoFixture new];
    valid480.backupURL1=@"https://cdn.example.invalid/480p.mp4";
    urlModel.videoInfoMap=@{@3:broken1080,@2:valid720,@1:valid480};
    FQVPlayerEngineDataResolutionItem *urlItem=[builder resolutionItemWithModel:urlModel];
    NSUInteger urlChoice=[urlItem finalResolutionTypeWithSupportResolutions:urlModel.supportedResolutionTypes videoModel:urlModel];
    Check(urlChoice==2,
        @"highestQuality skips resolutions whose TTVideoEngine videoInfoForType lacks any playable URL");

    TTVideoEngineModel *backoffModel=[TTVideoEngineModel new];
    backoffModel.videoID=@"vid-backoff-1";
    backoffModel.supportedResolutionTypes=@[@1,@2,@3];
    FQVPlayerEngineDataResolutionItem *attempt1=[builder resolutionItemWithModel:backoffModel];
    NSUInteger firstPick=[attempt1 finalResolutionTypeWithSupportResolutions:backoffModel.supportedResolutionTypes videoModel:backoffModel];
    HGAEngineBackoffFixture *engine=[HGAEngineBackoffFixture new];
    engine.videoModel=backoffModel;
    engine.currentResolution=3;
    HGARecordPlaybackResolutionFailure(nil,engine,[NSError errorWithDomain:@"TTVideoEngine" code:-1009 userInfo:nil]);
    FQVPlayerEngineDataResolutionItem *attempt2=[builder resolutionItemWithModel:backoffModel];
    attempt2.forceResolutionTypeNumber=@(firstPick);
    NSUInteger retryPick=[attempt2 finalResolutionTypeWithSupportResolutions:backoffModel.supportedResolutionTypes videoModel:backoffModel];
    engine.currentResolution=2;
    HGARecordPlaybackResolutionFailure(nil,engine,[NSError errorWithDomain:@"TTVideoEngine" code:-1001 userInfo:nil]);
    FQVPlayerEngineDataResolutionItem *attempt3=[builder resolutionItemWithModel:backoffModel];
    attempt3.forceResolutionTypeNumber=@(retryPick);
    NSUInteger thirdPick=[attempt3 finalResolutionTypeWithSupportResolutions:backoffModel.supportedResolutionTypes videoModel:backoffModel];
    Check(firstPick==3 && retryPick==2 && thirdPick==1,
        @"playback errors back off previously forced resolutions step-by-step on retry even when host carries forceResolutionTypeNumber");

    HGAppearanceSet(@"player.highestQuality",@(saved),nil);
}

static void RunDetailNavTitlePrimingChecks(UIViewController *host) {
    NSDictionary *saved=HGAppearanceValues();
    HGAppearanceApply(@{@"enabled":@YES,@"player.controlsGlass":@YES,@"player.material":@"clear",@"fonts.enabled":@NO},nil);

    HGAGesturePlayerFixture *outer=[[HGAGesturePlayerFixture alloc] initWithFrame:CGRectMake(0,0,360,240)];
    [host.view addSubview:outer];
    FQVShortVideoBaseInfoView *baseInfo=[[FQVShortVideoBaseInfoView alloc] initWithFrame:outer.bounds];
    [outer addSubview:baseInfo];
    FQVShortVideoBaseLeftContainerView *left=[[FQVShortVideoBaseLeftContainerView alloc] initWithFrame:CGRectMake(12,120,260,100)];
    left.nameLabel=[[UILabel alloc] initWithFrame:CGRectMake(0,0,200,20)];
    left.nameLabel.text=@"第9集不是集数标题";
    [left addSubview:left.nameLabel];
    UILabel *seasonTag=[[UILabel alloc] initWithFrame:CGRectMake(0,24,60,20)];
    seasonTag.text=@"第2季";
    [left addSubview:seasonTag];
    UILabel *desc=[[UILabel alloc] initWithFrame:CGRectMake(0,48,250,24)];
    desc.text=[NSString stringWithFormat:@"%C第2集 | 剧情简介内容",(unichar)0xFFFC];
    left.titleLabel=desc;
    [left addSubview:desc];
    baseInfo.leftContainer=left;
    [baseInfo addSubview:left];
    SSShortVideoBottomDistributionView *distView=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(12,204,240,32)];
    [outer addSubview:distView];
    SSShortVideoAboveProgressViewManager *distMgr=[SSShortVideoAboveProgressViewManager new];
    distMgr.videoDataModel=outer;
    distMgr.currentPlayModel=outer;
    distMgr.distributionView=distView;
    distMgr.isSeriesEntryVisible=YES;
    [distMgr distributionViewDidClick];

    SSShortVideoDetailViewController *detail=[SSShortVideoDetailViewController_hmd_subfix new];
    [host addChildViewController:detail];
    detail.view.frame=CGRectMake(0,72,360,140);
    [host.view addSubview:detail.view];
    [detail didMoveToParentViewController:host];
    UIViewController *playback=[UIViewController new];
    [detail addChildViewController:playback];
    playback.view.frame=detail.view.bounds;
    [detail.view addSubview:playback.view];
    [playback didMoveToParentViewController:detail];
    FQVShortVideoListVCNavBarComponent *nav=[FQVShortVideoListVCNavBarComponent new];
    nav.navBar=[[UIView alloc] initWithFrame:CGRectMake(0,0,360,44)];
    [playback.view addSubview:nav.navBar];
    nav.backBtn=[UIButton buttonWithType:UIButtonTypeCustom];
    nav.backBtn.frame=CGRectMake(18,10,24,24);
    [nav.backBtn setImage:[UIImage systemImageNamed:@"chevron.left"] forState:UIControlStateNormal];
    [nav.navBar addSubview:nav.backBtn];
    nav.moreBtn=[UIButton buttonWithType:UIButtonTypeCustom];
    nav.moreBtn.frame=CGRectMake(316,12,24,24);
    [nav.moreBtn setImage:[UIImage systemImageNamed:@"ellipsis"] forState:UIControlStateNormal];
    [nav.navBar addSubview:nav.moreBtn];
    UIView *detailNav=[[UIView alloc] initWithFrame:nav.navBar.frame];
    detailNav.userInteractionEnabled=NO;
    [detail.view addSubview:detailNav];
    detail.navLeftLabel=[[UILabel alloc] initWithFrame:CGRectMake(44,10,100,24)];
    detail.navLeftLabel.font=[UIFont systemFontOfSize:17 weight:UIFontWeightMedium];
    detail.navLeftLabel.textColor=UIColor.whiteColor;
    detail.navLeftLabel.text=nil;
    [detailNav addSubview:detail.navLeftLabel];

    [nav updateNavgationBarLeftView];
    UILabel *primed=(UILabel *)Find(nav.navBar,@"honggo.appearance.primedNavTitle");
    UIView *backGlass=Find(nav.navBar,@"honggo.appearance.material");
    UIView *moreGlass=Find(nav.moreBtn,@"honggo.appearance.material");
    CGRect primedInk=primed ? [primed convertRect:[primed textRectForBounds:primed.bounds limitedToNumberOfLines:1] toView:nav.navBar] : CGRectZero;
    BOOL aboveGlass=primed && backGlass &&
        [nav.navBar.subviews indexOfObjectIdenticalTo:primed]>[nav.navBar.subviews indexOfObjectIdenticalTo:backGlass];
    Check(primed && [primed.text isEqual:@"第2集"] && !primed.hidden && primed.alpha>0.99 &&
          !primed.userInteractionEnabled && fabs(CGRectGetMinX(primed.frame)-44.0)<1.0 &&
          backGlass && moreGlass && aboveGlass && CGRectContainsRect(backGlass.frame,primedInk) &&
          CGRectGetWidth(backGlass.frame)>CGRectGetWidth(moreGlass.frame)+16.0,
          @"entering detail immediately primes the episode title and full-width glass pill before host model updates arrive");

    detail.navLeftLabel.text=@"第2集";
    [detail viewDidLayoutSubviews];
    CGRect nativeInk=[detail.navLeftLabel convertRect:[detail.navLeftLabel textRectForBounds:detail.navLeftLabel.bounds limitedToNumberOfLines:1] toView:nav.navBar];
    UIView *handoffGlass=Find(nav.navBar,@"honggo.appearance.material");
    Check(!Find(nav.navBar,@"honggo.appearance.primedNavTitle") && handoffGlass &&
          CGRectContainsRect(handoffGlass.frame,nativeInk),
          @"primed episode title yields immediately with zero overlap once native navLeftLabel populates");

    detail.navLeftLabel.text=@"";
    [nav updateNavgationBarLeftView];
    Check(!Find(nav.navBar,@"honggo.appearance.primedNavTitle"),
          @"clearing native navLeftLabel after handoff never resurrects the initial primed title");

    [detail willMoveToParentViewController:nil];
    [detail.view removeFromSuperview];
    [detail removeFromParentViewController];

    // Params episodeIndexNumber primes even with controlsGlass disabled, and clears cleanly when appearance is turned off.
    FQVShortVideoOpenParams *params=[FQVShortVideoOpenParams new];
    params.seriesId=@"s6";
    params.episodeIndexNumber=@6;
    [[SSShortVideoManager new] shortVideoListVCContext:nil willShowSingleShortVideoListVCWithParams:params feedType:0];
    HGAppearanceSet(@"player.controlsGlass",@NO,nil);
    SSShortVideoDetailViewController *detail2=[SSShortVideoDetailViewController_hmd_subfix new];
    [host addChildViewController:detail2];
    detail2.view.frame=CGRectMake(0,72,360,140);
    [host.view addSubview:detail2.view];
    [detail2 didMoveToParentViewController:host];
    FQVShortVideoListVCNavBarComponent *nav2=[FQVShortVideoListVCNavBarComponent new];
    nav2.navBar=[[UIView alloc] initWithFrame:CGRectMake(0,0,360,44)];
    [detail2.view addSubview:nav2.navBar];
    nav2.backBtn=[UIButton buttonWithType:UIButtonTypeCustom];
    nav2.backBtn.frame=CGRectMake(18,10,24,24);
    [nav2.backBtn setImage:[UIImage systemImageNamed:@"chevron.left"] forState:UIControlStateNormal];
    [nav2.navBar addSubview:nav2.backBtn];
    [nav2 updateNavgationBarLeftView];
    UILabel *primed2=(UILabel *)Find(nav2.navBar,@"honggo.appearance.primedNavTitle");
    BOOL primedWithoutGlass=primed2 && [primed2.text isEqual:@"第6集"] && !Find(nav2.navBar,@"honggo.appearance.material");
    HGAppearanceSet(@"enabled",@NO,nil);
    BOOL clearedWhenDisabled=!Find(nav2.navBar,@"honggo.appearance.primedNavTitle");
    Check(primedWithoutGlass && clearedWhenDisabled,
          @"open-params episodeIndexNumber primes immediately without controlsGlass and clears when appearance is disabled");
    [detail2 willMoveToParentViewController:nil];
    [detail2.view removeFromSuperview];
    [detail2 removeFromParentViewController];

    // Hidden native navLeftLabel with episode text primes directly and hands off on unhide.
    HGAppearanceApply(@{@"enabled":@YES,@"player.controlsGlass":@YES},nil);
    SSShortVideoDetailViewController *detail3=[SSShortVideoDetailViewController_hmd_subfix new];
    [host addChildViewController:detail3];
    detail3.view.frame=CGRectMake(0,72,360,140);
    [host.view addSubview:detail3.view];
    [detail3 didMoveToParentViewController:host];
    FQVShortVideoListVCNavBarComponent *nav3=[FQVShortVideoListVCNavBarComponent new];
    nav3.navBar=[[UIView alloc] initWithFrame:CGRectMake(0,0,360,44)];
    [detail3.view addSubview:nav3.navBar];
    nav3.backBtn=[UIButton buttonWithType:UIButtonTypeCustom];
    nav3.backBtn.frame=CGRectMake(18,10,24,24);
    [nav3.backBtn setImage:[UIImage systemImageNamed:@"chevron.left"] forState:UIControlStateNormal];
    [nav3.navBar addSubview:nav3.backBtn];
    detail3.navLeftLabel=[[UILabel alloc] initWithFrame:CGRectMake(44,10,100,24)];
    detail3.navLeftLabel.text=@"第3集";
    detail3.navLeftLabel.hidden=YES;
    [detail3.view addSubview:detail3.navLeftLabel];
    [nav3 updateNavgationBarLeftView];
    UILabel *primed3=(UILabel *)Find(nav3.navBar,@"honggo.appearance.primedNavTitle");
    BOOL primedFromHidden=primed3 && [primed3.text isEqual:@"第3集"];
    detail3.navLeftLabel.hidden=NO;
    [detail3 viewDidLayoutSubviews];
    Check(primedFromHidden && !Find(nav3.navBar,@"honggo.appearance.primedNavTitle"),
          @"a hidden native navLeftLabel primes directly and hands off seamlessly once unhidden");
    [detail3 willMoveToParentViewController:nil];
    [detail3.view removeFromSuperview];
    [detail3 removeFromParentViewController];

    [outer removeFromSuperview];
    HGAppearanceApply(saved,nil);
}
