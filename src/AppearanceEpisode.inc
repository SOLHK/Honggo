#import "DockSelectionGeometry.h"

static NSInteger (*HGAOriginalPortraitFinishAction)(id,SEL,id);
static BOOL (*HGAOriginalLandscapeInflowBlocked)(id,SEL,id);
static void (*HGAOriginalPrepareSeries)(id,SEL,id,id,NSInteger);
static BOOL (*HGAOriginalShouldReuseSeriesPlaceholder)(id,SEL,id,id);
static char HGAPreviewDifferentTargetKey;

@protocol HGAPreviewArea <NSObject>
- (NSUInteger)area;
@end
@protocol HGAPreviewOpenParams <NSObject>
- (id<HGAPreviewArea>)fromAreaModel;
- (NSInteger)quaPlayFrom;
- (id)episodeIndexNumber;
- (void)setEpisodeIndexNumber:(NSNumber *)index;
- (void)setVid:(NSString *)vid;
- (void)setEpisodeInfo:(id)info;
- (void)setSeriesId:(NSString *)seriesId;
- (void)setForceInitModelUseProgress:(BOOL)useProgress;
- (void)setStartModel:(id)model;
- (void)setPlayFromStartVideoId:(NSString *)vid;
- (void)setPlayFromStartGuideText:(NSString *)text;
@end

@protocol HGAPreviewStart <NSObject>
- (void)setVid:(NSString *)vid;
- (void)setStartTime:(NSTimeInterval)time;
@end
@protocol HGAPreviewClock <NSObject>
- (NSTimeInterval)currentPlaybackTime;
- (NSTimeInterval)duration;
@end

static BOOL HGAResumeSamePreview(UIView *cell,id<HGAPreviewOpenParams> params,NSString *target) {
    id<HGAPreviewClock> clock=HGReadObjectGetter(HGReadObjectGetter(cell,"vPlayer"),"model");
    if (![clock isKindOfClass:objc_lookUpClass("FQVPlayerModel")] ||
        ![target isEqual:HGReadObjectGetter(HGReadObjectGetter(clock,"videoInfo"),"videoId")]) return NO;
    NSTimeInterval time=clock.currentPlaybackTime, duration=clock.duration;
    if (!isfinite(time) || !isfinite(duration) || time<=0 || time>=duration) return NO;
    // A fresh start object leaves the feed's shared playback model and previous
    // session intact. The native resolver consumes seconds for this exact VID.
    id<HGAPreviewStart> live=[objc_lookUpClass("FQVShortVideoListStartModel") new];
    [live setVid:target];
    [live setStartTime:time];
    [params setStartModel:live];
    [params setForceInitModelUseProgress:NO];
    [params setPlayFromStartVideoId:nil];
    [params setPlayFromStartGuideText:nil];
    return YES;
}

// SSShortVideoManager reads currentPlayModel here before it builds its final
// player launch parameters. In portrait this resolves currentVideoDataModel;
// the list's separate currentModel slot can describe another mixed-feed item.
static NSString *HGARepairPreviewTarget(id model,id context,id<HGAPreviewOpenParams> params) {
    if (!HGAppearanceFlag(@"player.homePreviewRepair")) return @"disabled";
    id cell=HGReadObjectGetter(model,"cellViewContext");
    if (!model || HGReadObjectGetter(context,"currentPlayModel")!=model || HGReadObjectGetter(cell,"model")!=model)
        return @"inactive";
    id series=HGReadObjectGetter(model,"seriesShortVideoModel");
    NSString *destination=HGReadObjectGetter(params,"seriesId");
    NSString *sourceSeries=HGReadObjectGetter(series,"seriesId");
    id clip=HGReadObjectGetter(model,"shortVideoModel");
    id info=HGReadObjectGetter(clip,"videoData");
    NSString *sourceVid=HGReadObjectGetter(info,"vid");
    NSString *requestedVid=HGReadObjectGetter(params,"vid");
    if (!requestedVid.length) requestedVid=HGReadObjectGetter(HGReadObjectGetter(params,"episodeInfo"),"vid");
    BOOL episode=NO, album=NO;
    HGABoolGetter(model,@"isEpisodeModel",&episode);
    HGABoolGetter(model,@"isAlbumVideoType",&album);
    NSString *target=nil;
    if (album && sourceVid.length && [sourceVid isEqual:requestedVid])
        return HGAResumeSamePreview(cell,params,sourceVid) ? @"resumed" : @"same-item";
    if (destination.length && sourceSeries.length && ![destination isEqual:sourceSeries]) return @"other-series";
    if (episode &&
        [HGReadObjectGetter(info,"seriesId") isEqual:destination ?: sourceSeries]) {
        // A regular episode already carries its canonical VID and episode info.
        target=sourceVid;
    }
    BOOL isSegment=!target.length;
    if (!target.length) {
        // Mode 1 reads this cell's playback clock. The native matcher verifies
        // membership when the episode list is available and can use an author's
        // segment mapping before the list has loaded.
        Class handler=objc_lookUpClass("SSShortVideoRcmdHighlightVideoHandler");
        SEL identify=sel_registerName("identifyClipVideoHighlightWithVideoDataModel:identifyTimeType:");
        id match=((id(*)(id,SEL,id,NSUInteger))objc_msgSend)(handler,identify,model,1);
        SEL vid=sel_registerName("vid");
        Method getter=class_getInstanceMethod(object_getClass(match),vid);
        if (!getter || strcmp(method_getTypeEncoding(getter),"q16@0:8")) return @"unmapped";
        NSInteger identifier=((NSInteger(*)(id,SEL))objc_msgSend)(match,vid);
        if (identifier<=0) return @"unmapped";
        target=@(identifier).stringValue;
        info=nil;
        for (id entry in HGReadObjectGetter(series,"videoList")) {
            id candidate=HGReadObjectGetter(entry,"videoData");
            if ([target isEqual:HGReadObjectGetter(candidate,"vid")]) { info=candidate; break; }
        }
    }
    [params setVid:target];
    [params setEpisodeIndexNumber:nil];
    [params setEpisodeInfo:info];
    if (!destination.length && sourceSeries.length) [params setSeriesId:sourceSeries];
    BOOL resume=[target isEqual:sourceVid] && HGAResumeSamePreview(cell,params,target);
    id start=HGReadObjectGetter(params,"startModel");
    if (start && ![target isEqual:HGReadObjectGetter(start,"vid")]) [params setStartModel:nil];
    NSString *fromStart=HGReadObjectGetter(params,"playFromStartVideoId");
    if (fromStart && ![target isEqual:fromStart]) {
        [params setPlayFromStartVideoId:nil];
        [params setPlayFromStartGuideText:nil];
    }
    [params setForceInitModelUseProgress:NO];
    BOOL switchedTarget=(sourceVid.length && target.length && ![target isEqual:sourceVid]);
    objc_setAssociatedObject(params,&HGAPreviewDifferentTargetKey,switchedTarget ? @YES : nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if (switchedTarget && HGReadObjectGetter(params,"playerPlaceholderContext")) {
        SEL setPlaceholder=sel_registerName("setPlayerPlaceholderContext:");
        Method m=class_getInstanceMethod(object_getClass(params),setPlaceholder);
        if (m && !strcmp(method_getTypeEncoding(m),"v24@0:8@16"))
            ((void(*)(id,SEL,id))objc_msgSend)(params,setPlaceholder,nil);
    }
    id extra=HGReadObjectGetter(clip,"extraInfoModel");
    if ([extra isKindOfClass:objc_lookUpClass("SSShortVideoExtraInfoModel")] && HGReadObjectGetter(extra,"insertHighlightModel"))
        ((void(*)(id,SEL,id))objc_msgSend)(extra,sel_registerName("setInsertHighlightModel:"),nil);
    return resume ? @"resumed" : (isSegment ? @"segment" : @"episode");
}

static BOOL HGAShouldReuseSeriesPlaceholder(id component,SEL cmd,id params,id currentVideoDataModel) {
    // Only the plugin's own target replacement invalidates the host's transfer.
    // An unmodified series launch may use different IDs for a clip and its episode.
    if (params && [objc_getAssociatedObject(params,&HGAPreviewDifferentTargetKey) boolValue]) return NO;
    return HGAOriginalShouldReuseSeriesPlaceholder ? HGAOriginalShouldReuseSeriesPlaceholder(component,cmd,params,currentVideoDataModel) : NO;
}

static void HGAPrepareSeries(id manager,SEL cmd,id context,id<HGAPreviewOpenParams> params,NSInteger feedType) {
    BOOL relevant=[params isKindOfClass:objc_lookUpClass("FQVShortVideoOpenParams")] &&
        [[params fromAreaModel] isKindOfClass:objc_lookUpClass("FQVShortVideoAreaModel")] &&
        [params fromAreaModel].area==11 && ![params episodeIndexNumber] && [params quaPlayFrom]!=901;
    id model=relevant ? HGReadObjectGetter(context,"currentPlayModel") : nil;
    if (relevant) objc_setAssociatedObject(params,&HGAPreviewDifferentTargetKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    HGAOriginalPrepareSeries(manager,cmd,context,params,feedType);
    if (relevant) {
        NSString *result=HGARepairPreviewTarget(model,context,params);
        HGLog(@"playback.preview-entry",@{@"reason":result});
    }
    HGACapturePendingNavEpisodeTitleFromContext(context,params);
}

static BOOL HGAPreviewMethod(Class cls,NSString *name,const char *encoding) {
    Method method=class_getInstanceMethod(cls,NSSelectorFromString(name));
    return method && !strcmp(method_getTypeEncoding(method),encoding);
}

static NSInteger HGAPortraitFinishAction(id component,SEL cmd,id model) {
    NSInteger action=HGAOriginalPortraitFinishAction(component,cmd,model);
    // Eggplant 7.4.5.33 and 7.4.7.32, cellView:playFinishWithError:model: jump table.
    // 4 opens the series, 6 opens it at the next episode, 2 replays in place.
    if ((action==4 || action==6) && HGAppearanceFlag(@"player.disableAutoEnterSeries")) return 2;
    return action;
}

static BOOL HGALandscapeInflowBlocked(id source,SEL cmd,id model) {
    return HGAppearanceFlag(@"player.disableAutoEnterSeries") || HGAOriginalLandscapeInflowBlocked(source,cmd,model);
}

typedef struct {
    BOOL flag0;
    BOOL flag1;
    BOOL flag2;
    NSInteger value;
} HGSubscribePopupConfig;

static HGSubscribePopupConfig (*HGAOriginalSubscribePopupConfig)(id,SEL);
static BOOL (*HGAOriginalSubscribePopupOpt)(id,SEL);
static BOOL (*HGAOriginalSubscribePopupSeriesOpt)(id,SEL);
static NSInteger (*HGAOriginalCollectExitBlockedScenes)(id,SEL);
static BOOL (*HGAOriginalCollectTaskRemind)(id,SEL);
static void (*HGAOriginalExitRetentionDidMove)(id,SEL);
static BOOL (*HGAOriginalShouldBlockCollectExitDialog)(id,SEL);
static BOOL (*HGAOriginalShouldShowCollectExitRetentionOpt)(id,SEL,id,id);
static BOOL (*HGAOriginalTryShowExitRetentionDialog)(id,SEL,id,id,NSUInteger);
static BOOL (*HGAOriginalNeedShowExitRetentionDialog)(id,SEL,id,id);
static BOOL (*HGAOriginalExitSingleFeedCollectAlertV713)(id,SEL);
static BOOL (*HGAOriginalEnableCollectExitRetentionOpt)(id,SEL);
static BOOL (*HGAOriginalEnableDialogExitRetainLanding)(id,SEL);

static HGSubscribePopupConfig HGASubscribePopupConfigHook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) {
        HGSubscribePopupConfig empty = {NO, NO, NO, 0};
        return empty;
    }
    return HGAOriginalSubscribePopupConfig ? HGAOriginalSubscribePopupConfig(self,cmd) : (HGSubscribePopupConfig){NO,NO,NO,0};
}
static BOOL HGASubscribePopupOptHook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalSubscribePopupOpt ? HGAOriginalSubscribePopupOpt(self,cmd) : NO;
}
static BOOL HGASubscribePopupSeriesOptHook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalSubscribePopupSeriesOpt ? HGAOriginalSubscribePopupSeriesOpt(self,cmd) : NO;
}
static BOOL HGACollectTaskRemindHook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalCollectTaskRemind ? HGAOriginalCollectTaskRemind(self,cmd) : NO;
}
static NSInteger HGACollectExitBlockedScenesHook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return -1;
    return HGAOriginalCollectExitBlockedScenes ? HGAOriginalCollectExitBlockedScenes(self,cmd) : 0;
}
static BOOL HGAShouldBlockCollectExitDialogHook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return YES;
    return HGAOriginalShouldBlockCollectExitDialog ? HGAOriginalShouldBlockCollectExitDialog(self,cmd) : NO;
}
static BOOL HGAShouldShowCollectExitRetentionOptHook(id self,SEL cmd,id context,id seriesId) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalShouldShowCollectExitRetentionOpt ? HGAOriginalShouldShowCollectExitRetentionOpt(self,cmd,context,seriesId) : NO;
}
static BOOL HGATryShowExitRetentionDialogHook(id self,SEL cmd,id model,id context,NSUInteger scene) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalTryShowExitRetentionDialog ? HGAOriginalTryShowExitRetentionDialog(self,cmd,model,context,scene) : NO;
}
static BOOL HGANeedShowExitRetentionDialogHook(id self,SEL cmd,id model,id context) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalNeedShowExitRetentionDialog ? HGAOriginalNeedShowExitRetentionDialog(self,cmd,model,context) : NO;
}
static BOOL HGAExitSingleFeedCollectAlertV713Hook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalExitSingleFeedCollectAlertV713 ? HGAOriginalExitSingleFeedCollectAlertV713(self,cmd) : NO;
}
static BOOL HGAEnableCollectExitRetentionOptHook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalEnableCollectExitRetentionOpt ? HGAOriginalEnableCollectExitRetentionOpt(self,cmd) : NO;
}
static BOOL HGAEnableDialogExitRetainLandingHook(id self,SEL cmd) {
    if (HGAppearanceFlag(@"player.hideExitCollectPopup")) return NO;
    return HGAOriginalEnableDialogExitRetainLanding ? HGAOriginalEnableDialogExitRetainLanding(self,cmd) : NO;
}
static BOOL HGAExitButtonMatchesLeave(UIButton *btn) {
    if (![btn isKindOfClass:UIButton.class]) return NO;
    NSString *title = btn.currentTitle ?: btn.titleLabel.text ?: @"";
    if (!title.length) return NO;
    if ([title containsString:@"收藏"] || [title containsString:@"追剧"] || [title containsString:@"继续"] || [title containsString:@"书架"])
        return NO;
    return [title containsString:@"退出"] || [title containsString:@"离开"] || [title containsString:@"直接"] ||
        [title containsString:@"放弃"] || [title containsString:@"暂不"] || [title containsString:@"取消"] ||
        [title containsString:@"下次"] || [title containsString:@"残忍"];
}
static void HGAExitRetentionDidMoveHook(UIView *view,SEL cmd) {
    if (HGAOriginalExitRetentionDidMove) HGAOriginalExitRetentionDidMove(view,cmd);
    if (!NSThread.isMainThread || !view.window || !HGAppearanceFlag(@"player.hideExitCollectPopup")) return;
    static char dismissedKey;
    if (objc_getAssociatedObject(view,&dismissedKey)) return;
    objc_setAssociatedObject(view,&dismissedKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    view.alpha = 0;
    __weak UIView *weakView = view;
    dispatch_async(dispatch_get_main_queue(),^{
        UIView *v = weakView;
        if (!v || !v.window || !HGAppearanceFlag(@"player.hideExitCollectPopup")) return;
        UIButton *left = (id)HGReadObjectGetter(v,"leftBtn");
        UIButton *right = (id)HGReadObjectGetter(v,"rightBtn");
        UIButton *exitBtn = HGAExitButtonMatchesLeave(left) ? left : (HGAExitButtonMatchesLeave(right) ? right : nil);
        if (exitBtn) {
            [exitBtn sendActionsForControlEvents:UIControlEventTouchUpInside];
            return;
        }
        SEL dismissSel = sel_registerName("dismissWithNeedPlay:");
        Method m = class_getInstanceMethod(object_getClass(v),dismissSel);
        if (m && !strcmp(method_getTypeEncoding(m),"v20@0:8B16")) {
            ((void (*)(id,SEL,BOOL))objc_msgSend)(v,dismissSel,NO);
        }
    });
}
static void HGAInstallExitCollectGuard(void) {
    Class abHelper = objc_lookUpClass("SSBizVideoABTestHelper");
    Class abMeta = abHelper ? object_getClass(abHelper) : Nil;
    if (abMeta) {
        if (!HGAOriginalSubscribePopupConfig)
            HGAOriginalSubscribePopupConfig = (void *)HGInstallVerifiedHook(abMeta,
                sel_registerName("subscribePopupConfigV645"),"{SSShortVideoSubscribePopupConfig=BBBq}16@0:8",
                (IMP)HGASubscribePopupConfigHook,@"appearance");
        if (!HGAOriginalSubscribePopupOpt)
            HGAOriginalSubscribePopupOpt = (void *)HGInstallVerifiedHook(abMeta,
                sel_registerName("enableSubscribePopupOptV741"),"B16@0:8",
                (IMP)HGASubscribePopupOptHook,@"appearance");
        if (!HGAOriginalSubscribePopupSeriesOpt)
            HGAOriginalSubscribePopupSeriesOpt = (void *)HGInstallVerifiedHook(abMeta,
                sel_registerName("enableSubscribePopupOptForSeriesTabV741"),"B16@0:8",
                (IMP)HGASubscribePopupSeriesOptHook,@"appearance");
        if (!HGAOriginalCollectExitBlockedScenes)
            HGAOriginalCollectExitBlockedScenes = (void *)HGInstallVerifiedHook(abMeta,
                sel_registerName("collectExitDialogBlockedScenes"),"q16@0:8",
                (IMP)HGACollectExitBlockedScenesHook,@"appearance");
    }
    Class shortAbHelper = objc_lookUpClass("SSShortVideoABTestHelper");
    Class shortAbMeta = shortAbHelper ? object_getClass(shortAbHelper) : Nil;
    if (shortAbMeta) {
        if (!HGAOriginalExitSingleFeedCollectAlertV713)
            HGAOriginalExitSingleFeedCollectAlertV713 = (void *)HGInstallVerifiedHook(shortAbMeta,
                sel_registerName("enableExitSingleFeedShowCollectAlertOptV713"),"B16@0:8",
                (IMP)HGAExitSingleFeedCollectAlertV713Hook,@"appearance");
        if (!HGAOriginalEnableCollectExitRetentionOpt)
            HGAOriginalEnableCollectExitRetentionOpt = (void *)HGInstallVerifiedHook(shortAbMeta,
                sel_registerName("enableCollectExitRetentionDialogOpt"),"B16@0:8",
                (IMP)HGAEnableCollectExitRetentionOptHook,@"appearance");
        if (!HGAOriginalEnableDialogExitRetainLanding)
            HGAOriginalEnableDialogExitRetainLanding = (void *)HGInstallVerifiedHook(shortAbMeta,
                sel_registerName("enableDialogExitRetainLanding"),"B16@0:8",
                (IMP)HGAEnableDialogExitRetainLandingHook,@"appearance");
    }
    Class exitInterrupt = objc_lookUpClass("SSShortVideoPlayerExitInterruptDelegate");
    if (exitInterrupt) {
        if (!HGAOriginalShouldBlockCollectExitDialog)
            HGAOriginalShouldBlockCollectExitDialog = (void *)HGInstallVerifiedHook(exitInterrupt,
                sel_registerName("shouldBlockCollectExitDialog"),"B16@0:8",
                (IMP)HGAShouldBlockCollectExitDialogHook,@"appearance");
        if (!HGAOriginalShouldShowCollectExitRetentionOpt)
            HGAOriginalShouldShowCollectExitRetentionOpt = (void *)HGInstallVerifiedHook(exitInterrupt,
                sel_registerName("shouldShowCollectExitRetentioDialogOptWithContext:seriesId:"),"B32@0:8@16@24",
                (IMP)HGAShouldShowCollectExitRetentionOptHook,@"appearance");
    }
    Class exitManager = objc_lookUpClass("SSShortVideoExitPlayerManager");
    if (exitManager) {
        if (!HGAOriginalTryShowExitRetentionDialog)
            HGAOriginalTryShowExitRetentionDialog = (void *)HGInstallVerifiedHook(exitManager,
                sel_registerName("tryShowExitRetentionDialog:context:exitScene:"),"B40@0:8@16@24Q32",
                (IMP)HGATryShowExitRetentionDialogHook,@"appearance");
        if (!HGAOriginalNeedShowExitRetentionDialog)
            HGAOriginalNeedShowExitRetentionDialog = (void *)HGInstallVerifiedHook(exitManager,
                sel_registerName("needShowExitRetentionDialog:context:"),"B32@0:8@16@24",
                (IMP)HGANeedShowExitRetentionDialogHook,@"appearance");
    }
    Class collectHandler = objc_lookUpClass("SSWelfareShortVideoCollectTaskPopupHandler");
    if (collectHandler && !HGAOriginalCollectTaskRemind)
        HGAOriginalCollectTaskRemind = (void *)HGInstallVerifiedHook(collectHandler,
            sel_registerName("tryShowCollectTaskRemindPopup"),"B16@0:8",
            (IMP)HGACollectTaskRemindHook,@"appearance");
    Class retentionView = objc_lookUpClass("SSShortVideoExitRetentionPopupView");
    if (retentionView && !HGAOriginalExitRetentionDidMove)
        HGAOriginalExitRetentionDidMove = (void *)HGInstallVerifiedHook(retentionView,
            @selector(didMoveToWindow),"v16@0:8",
            (IMP)HGAExitRetentionDidMoveHook,@"appearance");
}

static void HGAInstallSeriesNavigation(void) {
    id hostBuild=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
    if (![hostBuild isEqual:@"7.4.5.33"] && ![hostBuild isEqual:@"7.4.7.32"]) return;
    Class handler=objc_lookUpClass("SSShortVideoRcmdHighlightVideoHandler");
    Class params=objc_lookUpClass("FQVShortVideoOpenParams");
    BOOL canResolve=HGAPreviewMethod(object_getClass(handler),@"identifyClipVideoHighlightWithVideoDataModel:identifyTimeType:","@32@0:8@16Q24") &&
        HGAPreviewMethod(objc_lookUpClass("FQVShortVideoAreaModel"),@"area","Q16@0:8") &&
        HGAPreviewMethod(params,@"quaPlayFrom","q16@0:8") &&
        HGAPreviewMethod(params,@"setForceInitModelUseProgress:","v20@0:8B16") &&
        HGAPreviewMethod(objc_lookUpClass("FQVShortVideoListStartModel"),@"setStartTime:","v24@0:8d16") &&
        HGAPreviewMethod(objc_lookUpClass("FQVShortVideoListStartModel"),@"setVid:","v24@0:8@16") &&
        HGAPreviewMethod(objc_lookUpClass("FQVPlayerModel"),@"currentPlaybackTime","d16@0:8") &&
        HGAPreviewMethod(objc_lookUpClass("FQVPlayerModel"),@"duration","d16@0:8") &&
        HGAPreviewMethod(objc_lookUpClass("SSShortVideoExtraInfoModel"),@"setInsertHighlightModel:","v24@0:8@16");
    for (NSString *name in @[@"setVid:",@"setEpisodeIndexNumber:",@"setEpisodeInfo:",@"setSeriesId:",@"setStartModel:",
                              @"setPlayFromStartVideoId:",@"setPlayFromStartGuideText:"])
        canResolve=canResolve && HGAPreviewMethod(params,name,"v24@0:8@16");
    for (NSString *name in @[@"fromAreaModel",@"episodeIndexNumber"])
        canResolve=canResolve && HGAPreviewMethod(params,name,"@16@0:8");
    if (!HGAOriginalPrepareSeries && canResolve)
        HGAOriginalPrepareSeries=(void *)HGInstallVerifiedHook(objc_lookUpClass("SSShortVideoManager"),
            sel_registerName("shortVideoListVCContext:willShowSingleShortVideoListVCWithParams:feedType:"),"v40@0:8@16@24q32",
            (IMP)HGAPrepareSeries,@"appearance");
    Class placeholder=objc_lookUpClass("SSShortVideoPlayerPlaceholderComponent");
    if (placeholder && !HGAOriginalShouldReuseSeriesPlaceholder)
        HGAOriginalShouldReuseSeriesPlaceholder=(void *)HGInstallVerifiedHook(placeholder,
            sel_registerName("shouldReuseCurrentSeriesPlayerAsPlaceholderWithParams:currentVideoDataModel:"),"B32@0:8@16@24",
            (IMP)HGAShouldReuseSeriesPlaceholder,@"appearance");
    Class portrait=objc_lookUpClass("FQVShortVideoListVCPlayComponent");
    if (portrait && !HGAOriginalPortraitFinishAction)
        HGAOriginalPortraitFinishAction=(void *)HGInstallVerifiedHook(portrait,
            sel_registerName("finishActionTypeAtCurrentTimeWithVideoDataModel:"),"q24@0:8@16",
            (IMP)HGAPortraitFinishAction,@"appearance");
    // Landscape uses a separate native policy for automatic outer-to-inner playback.
    Class landscape=objc_lookUpClass("SSShortVideoLandscapeSessionDataSource");
    if (landscape && !HGAOriginalLandscapeInflowBlocked)
        HGAOriginalLandscapeInflowBlocked=(void *)HGInstallVerifiedHook(landscape,
            sel_registerName("isAutoInflowBlockedForVideoDataModel:"),"B24@0:8@16",
            (IMP)HGALandscapeInflowBlocked,@"appearance");
}

// The episode entry has a native content view inside an insert wrapper. A
// rounded material alone leaves their rectangular fills visible at its corners.
// Decorate only this observed component; preserve native control proportions.
@interface HGAEpisodeInsetState : NSObject
@property(nonatomic) CGRect sourceFrame;
@property(nonatomic) CGRect appliedFrame;
@property(nonatomic) CGRect sourceBounds;
@property(nonatomic) CGRect appliedBounds;
@property(nonatomic) CGFloat sourceCenterX;
@property(nonatomic) CGFloat appliedCenterX;
@property(nonatomic,weak) UIView *parent;
@end
@implementation HGAEpisodeInsetState @end
@interface HGAEpisodeLayoutBurstState : NSObject
@property(nonatomic) CFTimeInterval windowStart;
@property(nonatomic) CGFloat lastTargetWidth;
@property(nonatomic) CGSize windowSize;
@property(nonatomic) NSUInteger mutationCount;
@property(nonatomic) NSUInteger totalWindowCount;
@end
@implementation HGAEpisodeLayoutBurstState @end
static char HGAEpisodeLayoutBurstKey;
static void HGAEpisodeResetLayoutBurst(UIView *entry) {
    if(!entry)return;
    objc_setAssociatedObject(entry,&HGAEpisodeLayoutBurstKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static BOOL HGAEpisodeAllowLayoutMutation(UIView *target,CGFloat targetWidth) {
    if(!target)return NO;
    HGAEpisodeLayoutBurstState *burst=objc_getAssociatedObject(target,&HGAEpisodeLayoutBurstKey);
    CFTimeInterval now=CACurrentMediaTime();
    CGSize winSize=target.window ? target.window.bounds.size : CGSizeZero;
    if(!burst) {
        burst=[HGAEpisodeLayoutBurstState new];
        burst.windowStart=now;
        burst.lastTargetWidth=targetWidth;
        burst.windowSize=winSize;
        objc_setAssociatedObject(target,&HGAEpisodeLayoutBurstKey,burst,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    BOOL windowChanged=!CGSizeEqualToSize(burst.windowSize,winSize);
    if(now-burst.windowStart>0.15 || windowChanged) {
        burst.windowStart=now;
        burst.lastTargetWidth=targetWidth;
        burst.windowSize=winSize;
        burst.mutationCount=0;
        burst.totalWindowCount=0;
    } else if(fabs(burst.lastTargetWidth-targetWidth)>0.5) {
        burst.lastTargetWidth=targetWidth;
        burst.mutationCount=0;
    }
    if(burst.mutationCount>=16 || burst.totalWindowCount>=12)return NO;
    burst.mutationCount++;
    burst.totalWindowCount++;
    return YES;
}
static char HGAEpisodeInsetKey;
static void HGARestoreEpisodeInset(UIView *entry) {
    HGAEpisodeResetLayoutBurst(entry);
    HGAEpisodeInsetState *state=objc_getAssociatedObject(entry,&HGAEpisodeInsetKey);
    if(!state)return;
    BOOL changed=NO;
    if(fabs(CGRectGetWidth(entry.bounds)-CGRectGetWidth(state.appliedBounds))<0.01 &&
       fabs(CGRectGetHeight(entry.bounds)-CGRectGetHeight(state.appliedBounds))<0.01){entry.bounds=state.sourceBounds;changed=YES;}
    if(state.sourceCenterX!=state.appliedCenterX && fabs(entry.center.x-state.appliedCenterX)<0.5) {
        entry.center=CGPointMake(state.sourceCenterX,entry.center.y);changed=YES;
    } else if(fabs(CGRectGetMinX(entry.frame)-CGRectGetMinX(state.appliedFrame))<0.5 &&
        fabs(CGRectGetMinX(state.appliedFrame)-CGRectGetMinX(state.sourceFrame))>=0.5) {
        // A reused distribution entry can resize its width while keeping the
        // shifted left edge from our previous inset pass.
        CGRect frame=entry.frame;
        frame.origin.x=state.sourceFrame.origin.x;
        entry.frame=frame;changed=YES;
    }
    objc_setAssociatedObject(entry,&HGAEpisodeInsetKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if(changed && HGALayoutReceiver!=entry)[entry setNeedsLayout];
}
static void HGAApplyEpisodeInset(UIView *entry,BOOL enabled) {
    HGAEpisodeInsetState *state=objc_getAssociatedObject(entry,&HGAEpisodeInsetKey);
    if(state && state.parent!=entry.superview){HGARestoreEpisodeInset(entry);state=nil;}
    HGAViewState *viewState=HGAState(entry,NO);
    BOOL ownsTransform=viewState.geometry && CGAffineTransformEqualToTransform(entry.transform,viewState.appliedTransform);
    CGAffineTransform hostTransform=ownsTransform ? viewState.sourceTransform : entry.transform;
    CGFloat scaleX=hypot(entry.transform.a,entry.transform.b);
    CGFloat scaleY=hypot(entry.transform.c,entry.transform.d);
    BOOL keepsAppliedWidth=state &&
        fabs(CGRectGetWidth(entry.bounds)-CGRectGetWidth(state.appliedBounds))<0.01 &&
        fabs(CGRectGetHeight(entry.bounds)-CGRectGetHeight(state.appliedBounds))<0.01;
    BOOL keepsAppliedLeft=state && fabs(CGRectGetMinX(entry.frame)-CGRectGetMinX(state.appliedFrame))<0.5 &&
        fabs(CGRectGetMinX(state.appliedFrame)-CGRectGetMinX(state.sourceFrame))>=0.5;
    CGRect source=keepsAppliedWidth ? state.sourceBounds : entry.bounds;
    CGRect sourceFrame=keepsAppliedWidth ? state.sourceFrame : entry.frame;
    if(!keepsAppliedWidth && keepsAppliedLeft)sourceFrame.origin.x=state.sourceFrame.origin.x;
    UIWindow *window=entry.window;
    if(!keepsAppliedWidth && ownsTransform && window && scaleX>0.05 && scaleY>0.05 &&
       (fabs(scaleX-1.0)>0.001 || fabs(scaleY-1.0)>0.001) &&
       (source.size.width>window.bounds.size.width+1.0 || source.size.height>80.0)) {
        CGFloat unscaledW=source.size.width*scaleX,unscaledH=source.size.height*scaleY;
        if(unscaledW<=window.bounds.size.width+1.0 && unscaledH<=80.0) {
            source=CGRectMake(source.origin.x,source.origin.y,unscaledW,unscaledH);
        }
    }
    CGFloat center=(state && fabs(entry.center.x-state.appliedCenterX)<0.5) ? state.sourceCenterX : CGRectGetMidX(sourceFrame);
    CGFloat width=source.size.width;
    BOOL isTabletWidth=window && CGRectGetWidth(window.bounds)>=600;
    BOOL isPhoneLandscape=window && window.bounds.size.width>=window.bounds.size.height &&
        MIN(window.bounds.size.width,window.bounds.size.height)<600;
    BOOL explicitDockMatch=HGAppearanceFlag(@"player.episodeDockWidth");
    CGRect dock=CGRectNull;
    if(enabled && window) {
        if(explicitDockMatch) {
            dock=HGAExpandedCapsuleInWindow(window);
        } else if(isTabletWidth) {
            dock=HGAppearanceDockEnabled() ? HGAExpandedCapsuleInWindow(window) : HGTabBarGlassRectInWindow(window);
        }
        if(!CGRectIsNull(dock) && CGRectGetWidth(dock)>window.bounds.size.width-8.0) {
            dock=CGRectNull;
            if(isTabletWidth && !explicitDockMatch && !HGAppearanceDockEnabled()) {
                CGFloat fallbackW=MIN(880.0,MAX(320.0,window.bounds.size.width-300.0));
                dock=CGRectMake((window.bounds.size.width-fallbackW)*0.5,window.bounds.size.height-54.0,fallbackW,53.5);
            }
        }
    }
    BOOL match=!CGRectIsNull(dock) && !CGRectIsEmpty(dock);
    CGFloat matchedDockWidth=0;
    if(match && window) {
        if(explicitDockMatch) {
            matchedDockWidth=MIN(window.bounds.size.width*1.5,CGRectGetWidth([entry convertRect:dock fromView:window]));
        } else {
            matchedDockWidth=entry.superview ? CGRectGetWidth([entry.superview convertRect:dock fromView:window]) : CGRectGetWidth(dock);
        }
    }
    CGFloat targetWidth=window ? (match ? matchedDockWidth :
        HGADockRowWidth(window.bounds.size.width,HGADockDefaultWidth,0,4,4,true)) : 0;
    BOOL fullWidthParent=window && entry.superview && CGRectGetWidth(entry.superview.bounds)>=window.bounds.size.width*0.88;
    BOOL needsInset=window && (width>=window.bounds.size.width*0.88 || (match && fullWidthParent && width>targetWidth+0.5));
    // Only the edge-to-edge distribution entry (or a collection entry wider
    // than the matched Dock inside a full-width player row) needs inset sizing.
    // Change its layout width, not its transform, so native text/icons keep
    // their proportions while preserving plugin-owned layout.episodes transforms.
    if(!enabled || !window || !CGAffineTransformIsIdentity(hostTransform) ||
        isPhoneLandscape ||
        !needsInset || width>window.bounds.size.width+1 || source.size.height>80) {
        HGARestoreEpisodeInset(entry);return;
    }
    if(!state){state=[HGAEpisodeInsetState new];objc_setAssociatedObject(entry,&HGAEpisodeInsetKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);}
    state.sourceFrame=sourceFrame;state.sourceBounds=source;state.parent=entry.superview;
    // The fixed reference is the stock four-tab Dock with no accessory.
    // It remains centered even when the live Dock is narrower or collapsed.
    CGRect bounds=source;
    bounds.size.width=targetWidth;
    CGFloat baseCenter=fullWidthParent ? CGRectGetMidX(entry.superview.bounds) : center;
    CGFloat targetCenter=baseCenter;
    if(match) {
        // Width is measured in the entry's coordinates so a user scale still
        // produces the requested visible length. Carry the capsule offset
        // relative to the window center so an incoming cell stays on its page.
        CGPoint screenCenter=CGPointMake(CGRectGetMidX(window.bounds),CGRectGetMidY(dock));
        CGPoint dockCenter=CGPointMake(CGRectGetMidX(dock),screenCenter.y);
        targetCenter+=[entry.superview convertPoint:dockCenter fromView:window].x-
            [entry.superview convertPoint:screenCenter fromView:window].x;
    }
    state.appliedBounds=bounds;state.sourceCenterX=center;state.appliedCenterX=targetCenter;
    BOOL sizeChanged=fabs(CGRectGetWidth(entry.bounds)-CGRectGetWidth(bounds))>0.01 ||
        fabs(CGRectGetHeight(entry.bounds)-CGRectGetHeight(bounds))>0.01;
    if(sizeChanged) {
        if(!HGAEpisodeAllowLayoutMutation(entry,CGRectGetWidth(bounds)))return;
        entry.bounds=bounds;
        BOOL rotating=window && (HGAPadWindowHasNativeRotation(window) || HGAPadNativeListRotation(HGAOwner(entry)));
        if(!rotating && HGALayoutReceiver!=entry)[entry setNeedsLayout];
    }
    if(fabs(entry.center.x-targetCenter)>0.001)entry.center=CGPointMake(targetCenter,entry.center.y);
    state.appliedFrame=entry.frame;
}
static CGRect HGAEpisodeGlassFrame(UIView *entry) {
    CGRect frame=entry.bounds;
    if(objc_getAssociatedObject(entry,&HGAEpisodeInsetKey) && frame.size.height>36)
        frame=CGRectInset(frame,0,(frame.size.height-36)/2);
    return frame;
}
@interface HGAEpisodeSurfaceState : NSObject
@property(nonatomic,weak) UIView *view;
@property(nonatomic,weak) UIView *owner;
@property(nonatomic,strong) UIColor *background;
@property(nonatomic) BOOL clearsBackground;
@property(nonatomic,strong) UIColor *layerBackground;
@property(nonatomic) BOOL clearsLayerBackground;
@property(nonatomic) CGFloat radius;
@property(nonatomic) CGFloat appliedRadius;
@property(nonatomic,copy) NSString *curve;
@property(nonatomic) CACornerMask corners;
@property(nonatomic) BOOL clips;
@property(nonatomic) BOOL rounded;
@property(nonatomic) BOOL resizedContent;
@property(nonatomic) CGFloat sourceWidth;
@property(nonatomic) CGFloat appliedWidth;
@end
@implementation HGAEpisodeSurfaceState @end
static char HGAEpisodeSurfacesKey;
static char HGAEpisodeWrapperKey;
static char HGAEpisodeLabelsKey;
static char HGAEpisodeLabelsCacheKey;
static const CACornerMask HGAEpisodeAllCorners = kCALayerMinXMinYCorner |
    kCALayerMaxXMinYCorner | kCALayerMinXMaxYCorner | kCALayerMaxXMaxYCorner;

static UIFont *HGAFontFromAttributeValue(id val);

@interface HGAEpisodeForegroundState : NSObject
@property(nonatomic,weak) UIView *view;
@property(nonatomic) CGRect sourceFrame;
@property(nonatomic) CGRect appliedFrame;
@property(nonatomic) BOOL ownsFrame;
@property(nonatomic) NSLineBreakMode sourceBreakMode;
@property(nonatomic) NSLineBreakMode appliedBreakMode;
@property(nonatomic) BOOL ownsBreakMode;
@property(nonatomic,copy) NSString *sourceText;
@property(nonatomic,copy) NSString *appliedText;
@property(nonatomic) BOOL ownsText;
@property(nonatomic,copy) NSAttributedString *sourceRichText;
@property(nonatomic,copy) NSAttributedString *appliedRichText;
@property(nonatomic) BOOL ownsRichText;
@property(nonatomic) BOOL sourceHidden;
@property(nonatomic) BOOL ownsHidden;
@property(nonatomic) BOOL sourceClips;
@property(nonatomic) BOOL ownsClips;
@property(nonatomic) BOOL ownsShift;
@property(nonatomic) CGFloat appliedShiftX;
@property(nonatomic,strong) CAShapeLayer *clipMask;
@property(nonatomic,strong) CALayer *sourceMask;
@property(nonatomic) BOOL ownsMask;
@property(nonatomic,weak) NSLayoutConstraint *widthConstraint;
@property(nonatomic) CGFloat sourceWidthConstant;
@property(nonatomic) CGFloat appliedWidthConstant;
@property(nonatomic) BOOL ownsWidthConstraint;
@property(nonatomic,strong) NSLayoutConstraint *minWidthConstraint;
@end
@implementation HGAEpisodeForegroundState @end

static BOOL HGAEpisodeCanResizeFrame(UIView *view) {
    if(!view || !view.translatesAutoresizingMaskIntoConstraints)return NO;
    if([view.superview isKindOfClass:UIStackView.class] &&
       [((UIStackView *)view.superview).arrangedSubviews containsObject:view])return NO;
    return YES;
}
static void HGAEpisodeRestoreWidthConstraints(HGAEpisodeForegroundState *state) {
    if(!state)return;
    if(state.view)HGAEpisodeResetLayoutBurst(state.view);
    if(state.ownsWidthConstraint && state.widthConstraint) {
        if(fabs(state.widthConstraint.constant-state.appliedWidthConstant)<0.5)
            state.widthConstraint.constant=state.sourceWidthConstant;
    }
    state.ownsWidthConstraint=NO;state.widthConstraint=nil;
    state.sourceWidthConstant=0;state.appliedWidthConstant=0;
    if(state.minWidthConstraint) {
        state.minWidthConstraint.active=NO;
        state.minWidthConstraint=nil;
    }
}
static NSLayoutConstraint *HGAEpisodeFindExplicitWidthConstraint(UIView *view,NSLayoutConstraint *ignoreConstraint) {
    NSLayoutConstraint *best=nil;
    for(NSLayoutConstraint *c in view.constraints) {
        if(!c.active || c==ignoreConstraint)continue;
        if(c.firstItem!=view || c.firstAttribute!=NSLayoutAttributeWidth || c.secondItem!=nil)continue;
        if(c.relation!=NSLayoutRelationEqual && c.relation!=NSLayoutRelationLessThanOrEqual)continue;
        NSString *clsName=NSStringFromClass(c.class);
        if([clsName containsString:@"ContentSize"] || [clsName hasPrefix:@"_UI"] || [clsName hasPrefix:@"NSIB"])continue;
        if(!best || c.constant<best.constant)best=c;
    }
    return best;
}
static BOOL HGAEpisodeEnsureAutoLayoutWidth(UIView *entry,UIView *view,CGFloat reqW,HGAEpisodeForegroundState *state) {
    if(!view || !state || reqW<=1.0)return NO;
    UIWindow *win=entry.window ?: view.window;
    BOOL rotating=win && (HGAPadWindowHasNativeRotation(win) || HGAPadNativeListRotation(HGAOwner(entry ?: view)));
    NSLayoutConstraint *c=(state.ownsWidthConstraint && state.widthConstraint.active) ?
        state.widthConstraint : HGAEpisodeFindExplicitWidthConstraint(view,state.minWidthConstraint);
    if(c) {
        if(state.minWidthConstraint) {
            state.minWidthConstraint.active=NO;
            state.minWidthConstraint=nil;
        }
        CGFloat baseConst=(state.ownsWidthConstraint && state.widthConstraint==c &&
            fabs(c.constant-state.appliedWidthConstant)<0.5) ? state.sourceWidthConstant : c.constant;
        if(reqW>baseConst+0.25) {
            state.widthConstraint=c;
            state.sourceWidthConstant=baseConst;
            state.appliedWidthConstant=reqW;
            state.ownsWidthConstraint=YES;
            if(fabs(c.constant-reqW)>0.25 && HGAEpisodeAllowLayoutMutation(view,reqW)) {
                c.constant=reqW;
                if(!rotating) {
                    [view setNeedsLayout];
                    [view.superview setNeedsLayout];
                }
            }
            return YES;
        }
        if(state.ownsWidthConstraint && state.widthConstraint==c) {
            if(fabs(c.constant-state.appliedWidthConstant)<0.5 &&
               HGAEpisodeAllowLayoutMutation(view,state.sourceWidthConstant)) {
                c.constant=state.sourceWidthConstant;
                if(!rotating) {
                    [view setNeedsLayout];
                    [view.superview setNeedsLayout];
                }
            }
            state.ownsWidthConstraint=NO;state.widthConstraint=nil;
            state.sourceWidthConstant=0;state.appliedWidthConstant=0;
        }
        return NO;
    }
    if(state.ownsWidthConstraint) {
        state.ownsWidthConstraint=NO;state.widthConstraint=nil;
        state.sourceWidthConstant=0;state.appliedWidthConstant=0;
    }
    BOOL usesConstraints=!view.translatesAutoresizingMaskIntoConstraints ||
        ([view.superview isKindOfClass:UIStackView.class] &&
         [((UIStackView *)view.superview).arrangedSubviews containsObject:view]);
    if(!usesConstraints)return NO;
    if(state.minWidthConstraint) {
        if(fabs(state.minWidthConstraint.constant-reqW)>0.5 && HGAEpisodeAllowLayoutMutation(view,reqW)) {
            state.minWidthConstraint.constant=reqW;
            if(!rotating && CGRectGetWidth(view.bounds)<reqW-0.5) {
                [view setNeedsLayout];
                [view.superview setNeedsLayout];
            }
        }
        if(!state.minWidthConstraint.active)state.minWidthConstraint.active=YES;
        return YES;
    }
    if(CGRectGetWidth(view.bounds)<reqW-0.5 && HGAEpisodeAllowLayoutMutation(view,reqW)) {
        NSLayoutConstraint *mc=[view.widthAnchor constraintGreaterThanOrEqualToConstant:reqW];
        mc.priority=900.0f;
        mc.active=YES;
        state.minWidthConstraint=mc;
        if(!rotating) {
            [view setNeedsLayout];
            [view.superview setNeedsLayout];
        }
        return YES;
    }
    return NO;
}

static BOOL HGAEpisodeIsTextNode(UIView *view) {
    if([view isKindOfClass:UILabel.class])return YES;
    Class yy=objc_lookUpClass("YYLabel");
    return yy && [view isKindOfClass:yy];
}
static NSString *HGAEpisodeNodeText(UIView *view) {
    if([view isKindOfClass:UILabel.class])return ((UILabel *)view).text;
    id value=HGReadObjectGetter(view,"text");
    return [value isKindOfClass:NSString.class] ? value : nil;
}
static NSAttributedString *HGAEpisodeNodeRichText(UIView *view) {
    if([view isKindOfClass:UILabel.class])return ((UILabel *)view).attributedText;
    id value=HGReadObjectGetter(view,"attributedText");
    return [value isKindOfClass:NSAttributedString.class] ? value : nil;
}
static UIFont *HGAEpisodeNodeFont(UIView *view) {
    if([view isKindOfClass:UILabel.class])return ((UILabel *)view).font;
    id value=HGReadObjectGetter(view,"font");
    return [value isKindOfClass:UIFont.class] ? value : nil;
}
static void HGAEpisodeSetNodeText(UIView *view,NSString *text) {
    if([view isKindOfClass:UILabel.class]){((UILabel *)view).text=text;return;}
    SEL sel=@selector(setText:);
    Method m=class_getInstanceMethod(object_getClass(view),sel);
    if(m && !strcmp(method_getTypeEncoding(m),"v24@0:8@16"))
        ((void(*)(id,SEL,id))objc_msgSend)(view,sel,text);
}
static void HGAEpisodeSetNodeRichText(UIView *view,NSAttributedString *rich) {
    if([view isKindOfClass:UILabel.class]){((UILabel *)view).attributedText=rich;return;}
    SEL sel=@selector(setAttributedText:);
    Method m=class_getInstanceMethod(object_getClass(view),sel);
    if(m && !strcmp(method_getTypeEncoding(m),"v24@0:8@16"))
        ((void(*)(id,SEL,id))objc_msgSend)(view,sel,rich);
}
static BOOL HGAEpisodeGetBreakMode(UIView *view,NSLineBreakMode *outMode) {
    if([view isKindOfClass:UILabel.class]){*outMode=((UILabel *)view).lineBreakMode;return YES;}
    SEL sel=@selector(lineBreakMode);
    Method m=class_getInstanceMethod(object_getClass(view),sel);
    if(m && !strcmp(method_getTypeEncoding(m),"q16@0:8")) {
        *outMode=((NSLineBreakMode(*)(id,SEL))objc_msgSend)(view,sel);
        return YES;
    }
    return NO;
}
static void HGAEpisodeSetBreakMode(UIView *view,NSLineBreakMode mode) {
    if([view isKindOfClass:UILabel.class]){((UILabel *)view).lineBreakMode=mode;return;}
    SEL sel=@selector(setLineBreakMode:);
    Method m=class_getInstanceMethod(object_getClass(view),sel);
    if(m && !strcmp(method_getTypeEncoding(m),"v24@0:8q16"))
        ((void(*)(id,SEL,NSLineBreakMode))objc_msgSend)(view,sel,mode);
}

static void HGARestoreEpisodeForegroundItem(HGAEpisodeForegroundState *state) {
    UIView *view=state.view;
    if(!view) {
        HGAEpisodeRestoreWidthConstraints(state);
        return;
    }
    BOOL restoreFrame=state.ownsFrame && CGRectEqualToRect(view.frame,state.appliedFrame);
    HGAEpisodeRestoreWidthConstraints(state);
    if(state.ownsShift)HGARestoreGeometry(view);
    if(state.ownsMask && view.layer.mask==state.clipMask)view.layer.mask=state.sourceMask;
    state.ownsMask=NO;state.sourceMask=nil;
    if(state.ownsClips && view.clipsToBounds)view.clipsToBounds=state.sourceClips;
    if(state.ownsHidden && view.hidden)view.hidden=state.sourceHidden;
    if(HGAEpisodeIsTextNode(view)) {
        NSAttributedString *curRich=HGAEpisodeNodeRichText(view);
        NSString *curText=HGAEpisodeNodeText(view);
        if(state.ownsRichText && [curRich isEqual:state.appliedRichText])
            HGAEpisodeSetNodeRichText(view,state.sourceRichText);
        else if(state.ownsText && [curText isEqualToString:state.appliedText ?: @""])
            HGAEpisodeSetNodeText(view,state.sourceText);
        NSLineBreakMode curBreak=NSLineBreakByTruncatingTail;
        if(state.ownsBreakMode && HGAEpisodeGetBreakMode(view,&curBreak) && curBreak==state.appliedBreakMode)
            HGAEpisodeSetBreakMode(view,state.sourceBreakMode);
    }
    if(restoreFrame)view.frame=state.sourceFrame;
    state.ownsHidden=NO;state.ownsRichText=NO;state.ownsText=NO;state.ownsBreakMode=NO;
    state.ownsFrame=NO;state.ownsClips=NO;state.ownsShift=NO;state.appliedShiftX=0;
}

static void HGARestoreEpisodeLabels(UIView *entry) {
    NSArray<HGAEpisodeForegroundState *> *states=objc_getAssociatedObject(entry,&HGAEpisodeLabelsKey);
    objc_setAssociatedObject(entry,&HGAEpisodeLabelsCacheKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if(!states)return;
    for(HGAEpisodeForegroundState *state in states)HGARestoreEpisodeForegroundItem(state);
    objc_setAssociatedObject(entry,&HGAEpisodeLabelsKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}

static NSAttributedString *HGAClippedEpisodeRichText(NSAttributedString *source,NSUInteger prefixLength) {
    if(!source.length)return nil;
    NSAttributedString *slice=prefixLength<source.length ?
        [source attributedSubstringFromRange:NSMakeRange(0,prefixLength)] : source;
    if(!slice.length)return slice;
    NSMutableAttributedString *updated=[slice mutableCopy];
    [slice enumerateAttribute:NSParagraphStyleAttributeName inRange:NSMakeRange(0,slice.length) options:0
        usingBlock:^(id value,NSRange range,__unused BOOL *stop) {
            NSMutableParagraphStyle *copy=[value isKindOfClass:NSParagraphStyle.class] ?
                [(NSParagraphStyle *)value mutableCopy] : [NSMutableParagraphStyle new];
            copy.lineBreakMode=NSLineBreakByClipping;
            [updated addAttribute:NSParagraphStyleAttributeName value:copy range:range];
        }];
    return updated;
}

static CGFloat HGAEpisodeSingleLineWidth(UIView *label,NSAttributedString *rich,NSString *plain) {
    if(rich.length) {
        NSMutableAttributedString *measure=[rich mutableCopy];
        UIFont *fallbackFont=HGAEpisodeNodeFont(label) ?: [UIFont systemFontOfSize:14];
        [rich enumerateAttribute:NSFontAttributeName inRange:NSMakeRange(0,rich.length) options:0
            usingBlock:^(id value,NSRange range,__unused BOOL *stop) {
                if(!value) {
                    UIFont *ctFont=HGAFontFromAttributeValue([rich attribute:@"CTFont" atIndex:range.location effectiveRange:NULL]);
                    [measure addAttribute:NSFontAttributeName value:(ctFont ?: fallbackFont) range:range];
                }
            }];
        CGRect bounds=[measure boundingRectWithSize:CGSizeMake(4096,MAX(24,CGRectGetHeight(label.bounds)))
            options:NSStringDrawingUsesLineFragmentOrigin|NSStringDrawingUsesFontLeading context:nil];
        return ceil(CGRectGetWidth(bounds));
    }
    if(plain.length) {
        UIFont *font=HGAEpisodeNodeFont(label) ?: [UIFont systemFontOfSize:14];
        CGRect bounds=[plain boundingRectWithSize:CGSizeMake(4096,MAX(24,CGRectGetHeight(label.bounds)))
            options:NSStringDrawingUsesLineFragmentOrigin|NSStringDrawingUsesFontLeading
            attributes:@{NSFontAttributeName:font} context:nil];
        return ceil(CGRectGetWidth(bounds));
    }
    return 0;
}

static CGFloat HGAEpisodeRenderedSingleLineWidth(UIView *label,NSAttributedString *rich,NSString *plain) {
    CGFloat width=HGAEpisodeSingleLineWidth(label,rich,plain);
    if([label isKindOfClass:UILabel.class]) {
        UILabel *u=(UILabel *)label;
        CGFloat h=MAX(24.0,CGRectGetHeight(u.bounds));
        CGFloat fit=ceil([u sizeThatFits:CGSizeMake(4096.0,h)].width);
        if(isfinite(fit) && fit>width)width=fit;
    }
    return width;
}

static NSUInteger HGAEpisodeStepBackPrefix(NSString *full,NSUInteger cursor) {
    if(!full.length || cursor==0)return 0;
    if(cursor>full.length)cursor=full.length;
    NSRange seq=[full rangeOfComposedCharacterSequenceAtIndex:cursor-1];
    cursor=seq.location;
    while(cursor>0) {
        unichar tail=[full characterAtIndex:cursor-1];
        if(tail==' ' || tail==0x00A0 || tail==0x3000 || tail==0x00B7 || tail==0x2022 ||
           tail==0x3001 || tail==':' || tail==0xFF1A || tail=='-' || tail=='|' ||
           tail==0x300A || tail==0x300C || tail==0x3010 || tail=='(' || tail==0xFF08)cursor--;
        else break;
    }
    return cursor;
}

static NSUInteger HGAEpisodeFittingPrefixLength(UIView *label,NSAttributedString *rich,NSString *plain,CGFloat maxWidth) {
    NSString *full=rich.length ? rich.string : plain;
    if(!full.length || maxWidth<=1.0)return 0;
    if(HGAEpisodeSingleLineWidth(label,rich,plain)<=maxWidth-0.25)return full.length;
    NSUInteger cursor=full.length;
    while(cursor>0) {
        cursor=HGAEpisodeStepBackPrefix(full,cursor);
        if(!cursor)break;
        NSAttributedString *subRich=rich.length ? [rich attributedSubstringFromRange:NSMakeRange(0,cursor)] : nil;
        NSString *subPlain=rich.length ? nil : [full substringToIndex:cursor];
        if(HGAEpisodeSingleLineWidth(label,subRich,subPlain)<=maxWidth-0.5)return cursor;
    }
    return 0;
}

static UIView *HGAAncestorNamed(UIView *view,NSString *name);

static UIStackView *HGAEpisodeTopStackContainer(UIView *view,UIView *entry) {
    UIStackView *topStack=nil;
    for(UIView *p=view.superview;p && p!=entry;p=p.superview) {
        if([p isKindOfClass:UIStackView.class])topStack=(UIStackView *)p;
    }
    return topStack;
}

static NSTextAlignment HGAEpisodeTextAlignment(UIView *v) {
    SEL selector=@selector(textAlignment);
    if([v isKindOfClass:UILabel.class])return ((UILabel *)v).textAlignment;
    Method method=class_getInstanceMethod(object_getClass(v),selector);
    if(method && !strcmp(method_getTypeEncoding(method),"q16@0:8"))
        return ((NSTextAlignment(*)(id,SEL))objc_msgSend)(v,selector);
    return NSTextAlignmentNatural;
}
static CGRect HGAEpisodeItemInkRect(UIView *v,CGRect baseFrame,UIView *entry,CGRect glassFrame) {
    CGRect localRect=baseFrame;
    if([v isKindOfClass:UILabel.class]) {
        UILabel *lbl=(UILabel *)v;
        CGRect bounds=(CGRect){CGPointZero,baseFrame.size};
        CGRect tr=[lbl textRectForBounds:bounds limitedToNumberOfLines:1];
        if(CGRectIsEmpty(tr))tr=bounds;
        CGFloat inkW=MIN(CGRectGetWidth(tr),HGAEpisodeRenderedSingleLineWidth(lbl,lbl.attributedText,lbl.text));
        CGFloat inkX=tr.origin.x;
        if(inkW>0 && inkW<CGRectGetWidth(tr)-0.5) {
            if(lbl.textAlignment==NSTextAlignmentRight)inkX=CGRectGetMaxX(tr)-inkW;
            else if(lbl.textAlignment==NSTextAlignmentCenter)inkX=CGRectGetMidX(tr)-inkW*0.5;
        }
        localRect=CGRectMake(baseFrame.origin.x+inkX,baseFrame.origin.y+tr.origin.y,
            inkW>0?inkW:tr.size.width,tr.size.height);
    } else if(HGAEpisodeIsTextNode(v)) {
        CGFloat inkW=HGAEpisodeSingleLineWidth(v,HGAEpisodeNodeRichText(v),HGAEpisodeNodeText(v));
        if(inkW>0 && inkW<baseFrame.size.width) {
            NSTextAlignment alignment=HGAEpisodeTextAlignment(v);
            if(alignment==NSTextAlignmentRight)localRect.origin.x+=baseFrame.size.width-inkW;
            else if(alignment==NSTextAlignmentCenter)localRect.origin.x+=(baseFrame.size.width-inkW)*0.5;
            localRect.size.width=inkW;
        }
    }
    CGRect inEntry=v.superview ? [v.superview convertRect:localRect toView:entry] : localRect;
    return CGRectOffset(inEntry,-glassFrame.origin.x,-glassFrame.origin.y);
}

static BOOL HGAEpisodeStackContainsText(UIView *stack) {
    for(UIView *desc in HGADescendants(stack,24)) {
        if(desc==stack)continue;
        if(HGAEpisodeIsTextNode(desc))return YES;
    }
    return NO;
}

static BOOL HGAEpisodeViewHasBadgeDecoration(UIView *view) {
    if(!view || HGAOwnView(view) || [view isKindOfClass:UIStackView.class] || HGAEpisodeIsTextNode(view))return NO;
    CGRect bounds=view.bounds;
    if(CGRectGetWidth(bounds)<14.0 || CGRectGetWidth(bounds)>120.0 ||
       CGRectGetHeight(bounds)<12.0 || CGRectGetHeight(bounds)>32.0)return NO;
    if(view.backgroundColor && CGColorGetAlpha(view.backgroundColor.CGColor)>0.02)return YES;
    if(view.layer.backgroundColor && CGColorGetAlpha(view.layer.backgroundColor)>0.02)return YES;
    if(view.layer.cornerRadius>=2.0 || view.layer.borderWidth>0.0)return YES;
    for(CALayer *layer in view.layer.sublayers)
        if([layer isKindOfClass:CAGradientLayer.class])return YES;
    if([view isKindOfClass:UIImageView.class] && ((UIImageView *)view).image)return YES;
    for(UIView *sub in view.subviews) {
        if(HGAOwnView(sub) || HGAEpisodeIsTextNode(sub))continue;
        if(fabs(CGRectGetWidth(sub.bounds)-CGRectGetWidth(bounds))<=4.0 &&
           fabs(CGRectGetHeight(sub.bounds)-CGRectGetHeight(bounds))<=4.0) {
            if(([sub isKindOfClass:UIImageView.class] && ((UIImageView *)sub).image) ||
               (sub.backgroundColor && CGColorGetAlpha(sub.backgroundColor.CGColor)>0.02) ||
               (sub.layer.backgroundColor && CGColorGetAlpha(sub.layer.backgroundColor)>0.02) ||
               sub.layer.cornerRadius>=2.0)return YES;
        }
    }
    return NO;
}

static BOOL HGAEpisodeContainerHasOtherVisibleText(UIView *container,UIView *targetLabel) {
    for(UIView *node in HGADescendants(container,16)) {
        if(node==container || node==targetLabel || HGAOwnView(node))continue;
        if(HGAEpisodeIsTextNode(node) && !node.hidden && node.alpha>0.01) {
            NSString *txt=HGAEpisodeNodeRichText(node).string ?: HGAEpisodeNodeText(node);
            if(txt.length)return YES;
        }
    }
    return NO;
}

static UIView *HGAEpisodeBadgeWrapperForLabel(UIView *lbl,UIView *entry) {
    Class titleClass=objc_lookUpClass("SSShortVideoBottomDistributionTextView");
    Class contentClass=objc_lookUpClass("SSShortVideoDistributionContentView");
    for(UIView *node=lbl.superview;node && node!=entry;node=node.superview) {
        if([node isKindOfClass:UIStackView.class] ||
           (titleClass && [node isKindOfClass:titleClass]) ||
           (contentClass && [node isKindOfClass:contentClass]))break;
        if(HGAEpisodeViewHasBadgeDecoration(node) && !HGAEpisodeContainerHasOtherVisibleText(node,lbl))
            return node;
    }
    return nil;
}

static UIView *HGAEpisodeBadgeSiblingForLabel(UIView *lbl,CGRect lblSourceFrame,UIView *entry,
    NSMapTable<UIView *,HGAEpisodeForegroundState *> *byView) {
    UIView *parent=lbl.superview;
    if(!parent || parent==entry || [parent isKindOfClass:UIStackView.class])return nil;
    CGFloat lblArea=CGRectGetWidth(lblSourceFrame)*CGRectGetHeight(lblSourceFrame);
    if(lblArea<=1.0)return nil;
    for(UIView *sib in parent.subviews) {
        if(sib==lbl || HGAOwnView(sib) || !HGAEpisodeViewHasBadgeDecoration(sib))continue;
        if(HGAEpisodeContainerHasOtherVisibleText(sib,nil))continue;
        HGAEpisodeForegroundState *ss=[byView objectForKey:sib];
        CGRect sibBase=(ss && ss.ownsFrame && CGRectEqualToRect(sib.frame,ss.appliedFrame)) ? ss.sourceFrame : sib.frame;
        if(CGRectGetWidth(sibBase)<CGRectGetWidth(lblSourceFrame)-2.0 ||
           CGRectGetWidth(sibBase)>CGRectGetWidth(lblSourceFrame)+24.0 ||
           CGRectGetHeight(sibBase)<CGRectGetHeight(lblSourceFrame)-2.0 ||
           CGRectGetHeight(sibBase)>CGRectGetHeight(lblSourceFrame)+14.0)continue;
        CGRect overlap=CGRectIntersection(sibBase,lblSourceFrame);
        if(!CGRectIsNull(overlap) && CGRectGetWidth(overlap)*CGRectGetHeight(overlap)>=lblArea*0.75)
            return sib;
    }
    return nil;
}

// Local geometry and foreground identity catch native relayout and cell reuse.
// Avoid text measurement and coordinate conversions on an unchanged layout.
static NSNumber *HGAEpisodeLabelFastKey(CGRect glassFrame,NSArray<UIView *> *nodes,NSArray<HGAEpisodeForegroundState *> *previous) {
    uint64_t hash=14695981039346656037ull;
    CGFloat glass[]={glassFrame.origin.x,glassFrame.origin.y,glassFrame.size.width,glassFrame.size.height};
    for(NSUInteger i=0;i<4;i++)hash=(hash^(uint64_t)llround(glass[i]*64))*1099511628211ull;
    hash=(hash^(uint64_t)(HGAppearanceFlag(@"fonts.enabled") ? 1 : 0))*1099511628211ull;
    hash=(hash^(uint64_t)llround(HGAppearanceNumber(@"fonts.scale")*1000))*1099511628211ull;
    hash=(hash^(uint64_t)llround(HGAppearanceNumber(@"fonts.episodeSize")*64))*1099511628211ull;
    hash=(hash^(uint64_t)HGAppearanceString(@"fonts.name").hash)*1099511628211ull;
    hash=(hash^(uint64_t)HGAppearanceString(@"fonts.asset").hash)*1099511628211ull;
    for(UIView *v in nodes) {
        BOOL text=HGAEpisodeIsTextNode(v);
        if(!text && !v.subviews.count && ![v isKindOfClass:UIImageView.class] && !HGAEpisodeViewHasBadgeDecoration(v))continue;
        CGPoint center=v.center;CGRect bounds=v.bounds;CGAffineTransform tx=v.transform;
        uintptr_t values[]={(uintptr_t)(__bridge void *)v,(uintptr_t)(__bridge void *)v.superview,
            (uintptr_t)llround(center.x*64),(uintptr_t)llround(center.y*64),
            (uintptr_t)llround(bounds.origin.x*64),(uintptr_t)llround(bounds.origin.y*64),
            (uintptr_t)llround(bounds.size.width*64),(uintptr_t)llround(bounds.size.height*64),
            (uintptr_t)llround(tx.tx*64),(uintptr_t)llround(tx.ty*64),(uintptr_t)(v.hidden || v.alpha<0.01)};
        for(NSUInteger i=0;i<sizeof(values)/sizeof(values[0]);i++)hash=(hash^values[i])*1099511628211ull;
        if(text) {
            NSAttributedString *rich=HGAEpisodeNodeRichText(v);
            hash=(hash^(rich.string ?: HGAEpisodeNodeText(v)).hash)*1099511628211ull;
            UIFont *nodeFont=nil;
            if(rich.length) {
                id attrFont=[rich attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL] ?:
                    [rich attribute:@"CTFont" atIndex:0 effectiveRange:NULL];
                nodeFont=HGAFontFromAttributeValue(attrFont);
            }
            if(!nodeFont)nodeFont=HGAEpisodeNodeFont(v);
            hash=(hash^(uintptr_t)(__bridge void *)nodeFont)*1099511628211ull;
            if(nodeFont)hash=(hash^(uint64_t)llround(nodeFont.pointSize*64))*1099511628211ull;
            hash=(hash^(uintptr_t)HGAEpisodeTextAlignment(v))*1099511628211ull;
        }
    }
    for(HGAEpisodeForegroundState *state in previous) {
        UIView *v=state.view;
        if(!v || (state.ownsMask && v.layer.mask!=state.clipMask) ||
           (state.ownsRichText && ![HGAEpisodeNodeRichText(v) isEqual:state.appliedRichText]) ||
           (state.ownsWidthConstraint && (!state.widthConstraint || !state.widthConstraint.active ||
               fabs(state.widthConstraint.constant-state.appliedWidthConstant)>0.25)) ||
           (state.minWidthConstraint && !state.minWidthConstraint.active))return nil;
    }
    return @(hash);
}

static BOOL HGAEpisodeLabelsFastMatch(UIView *entry,CGRect glassFrame) {
    if(!entry || !entry.window || CGRectIsEmpty(glassFrame) ||
       CGRectGetWidth(glassFrame)<80.0 || CGRectGetHeight(glassFrame)<12.0)return NO;
    NSArray<HGAEpisodeForegroundState *> *previous=objc_getAssociatedObject(entry,&HGAEpisodeLabelsKey);
    if(!previous.count)return NO;
    NSNumber *cached=objc_getAssociatedObject(entry,&HGAEpisodeLabelsCacheKey);
    if(!cached)return NO;
    NSNumber *fast=HGAEpisodeLabelFastKey(glassFrame,HGADescendants(entry,96),previous);
    return fast && [cached isEqualToNumber:fast];
}

static void HGAEpisodeRestoreRichTextBeforeTypography(UIView *entry) {
    NSArray<HGAEpisodeForegroundState *> *previous=objc_getAssociatedObject(entry,&HGAEpisodeLabelsKey);
    for(HGAEpisodeForegroundState *s in previous) {
        UIView *v=s.view;
        if(!v)continue;
        if(s.ownsRichText && [HGAEpisodeNodeRichText(v) isEqual:s.appliedRichText]) {
            HGAEpisodeSetNodeRichText(v,s.sourceRichText);
            s.ownsRichText=NO;s.appliedRichText=nil;
        }
        if(s.ownsText && [HGAEpisodeNodeText(v) isEqualToString:s.appliedText ?: @""]) {
            HGAEpisodeSetNodeText(v,s.sourceText);
            s.ownsText=NO;s.appliedText=nil;
        }
    }
}

static void HGAEpisodeHideOverflowLabel(UIView *lbl,HGAEpisodeForegroundState *s,
    NSMapTable<UIView *,HGAEpisodeForegroundState *> *byView,
    NSMutableArray<HGAEpisodeForegroundState *> *active,
    NSMutableArray<HGAEpisodeForegroundState *> *visibleStates) {
    NSAttributedString *curRich=HGAEpisodeNodeRichText(lbl);
    NSString *curText=HGAEpisodeNodeText(lbl);
    NSLineBreakMode curBreak=NSLineBreakByTruncatingTail;
    BOOL hasBreak=HGAEpisodeGetBreakMode(lbl,&curBreak);
    HGAEpisodeRestoreWidthConstraints(s);
    if(s.ownsRichText && [curRich isEqual:s.appliedRichText])HGAEpisodeSetNodeRichText(lbl,s.sourceRichText);
    if(s.ownsText && [curText isEqualToString:s.appliedText ?: @""])HGAEpisodeSetNodeText(lbl,s.sourceText);
    if(s.ownsBreakMode && hasBreak && curBreak==s.appliedBreakMode)HGAEpisodeSetBreakMode(lbl,s.sourceBreakMode);
    if(s.ownsFrame && CGRectEqualToRect(lbl.frame,s.appliedFrame))lbl.frame=s.sourceFrame;
    s.ownsRichText=NO;s.appliedRichText=nil;
    s.ownsText=NO;s.appliedText=nil;
    s.ownsBreakMode=NO;s.ownsFrame=NO;
    s.ownsHidden=YES;
    if(!lbl.hidden)lbl.hidden=YES;
    // Also hide any standalone separator label ("·" / "|") or tiny dot view right before this hidden tag.
    HGAEpisodeForegroundState *prevVis=visibleStates.lastObject;
    if(prevVis && HGAEpisodeIsTextNode(prevVis.view)) {
        NSString *pt=[(HGAEpisodeNodeRichText(prevVis.view).string ?: HGAEpisodeNodeText(prevVis.view))
            stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
        if([pt isEqualToString:@"·"] || [pt isEqualToString:@"•"] || [pt isEqualToString:@"|"] || [pt isEqualToString:@"/"]) {
            prevVis.ownsHidden=YES;
            if(!prevVis.view.hidden)prevVis.view.hidden=YES;
            [visibleStates removeLastObject];
        }
    }
    if(lbl.superview) {
        NSArray<UIView *> *sibs=lbl.superview.subviews;
        NSUInteger li=[sibs indexOfObjectIdenticalTo:lbl];
        if(li!=NSNotFound && li>0) {
            UIView *dot=sibs[li-1];
            if(!HGAEpisodeIsTextNode(dot) && ![dot isKindOfClass:UIImageView.class] &&
               CGRectGetWidth(dot.bounds)>0 && CGRectGetWidth(dot.bounds)<=8 && CGRectGetHeight(dot.bounds)<=8) {
                HGAEpisodeForegroundState *ds=[byView objectForKey:dot] ?: [HGAEpisodeForegroundState new];
                ds.view=dot;
                if(!ds.ownsHidden || !dot.hidden)ds.sourceHidden=dot.hidden;
                ds.ownsHidden=YES;
                if(!dot.hidden)dot.hidden=YES;
                [byView setObject:ds forKey:dot];
                if(![active containsObject:ds])[active addObject:ds];
            }
        }
    }
    [byView setObject:s forKey:lbl];
    if(![active containsObject:s])[active addObject:s];
}

static void HGAApplyEpisodeLabels(UIView *entry,CGRect glassFrame,BOOL enabled) {
    if(!enabled || !entry.window || CGRectIsEmpty(glassFrame)) {
        HGARestoreEpisodeLabels(entry);
        return;
    }
    // Guard against transient pre-layout / collapsing widths that would hide primary text.
    if(CGRectGetWidth(glassFrame)<80.0 || CGRectGetHeight(glassFrame)<12.0) { HGARestoreEpisodeLabels(entry);return; }
    NSArray<UIView *> *nodes=HGADescendants(entry,96);
    NSArray<HGAEpisodeForegroundState *> *previous=objc_getAssociatedObject(entry,&HGAEpisodeLabelsKey);
    if(previous.count) {
        NSNumber *cached=objc_getAssociatedObject(entry,&HGAEpisodeLabelsCacheKey);
        NSNumber *fast=HGAEpisodeLabelFastKey(glassFrame,nodes,previous);
        if(cached && fast && [cached isEqualToNumber:fast])return;
    }
    NSMapTable<UIView *,HGAEpisodeForegroundState *> *byView=[NSMapTable weakToStrongObjectsMapTable];
    for(HGAEpisodeForegroundState *s in previous) {
        if(!s.view)continue;
        // Temporarily clear prior centering shift, mask and frame-based container resize so measurements use native positions.
        // Never call synchronous layoutIfNeeded here: doing so inside layoutSubviews can spin AutoLayout at 100% CPU.
        BOOL restoreGroupFrame=!HGAEpisodeIsTextNode(s.view) && ![s.view isKindOfClass:UIImageView.class] &&
            s.ownsFrame && CGRectEqualToRect(s.view.frame,s.appliedFrame);
        if(s.ownsShift){HGARestoreGeometry(s.view);s.ownsShift=NO;s.appliedShiftX=0;}
        if(s.ownsMask && s.view.layer.mask==s.clipMask){s.view.layer.mask=s.sourceMask;s.ownsMask=NO;}
        if(restoreGroupFrame) {
            s.view.frame=s.sourceFrame;s.ownsFrame=NO;
        }
        [byView setObject:s forKey:s.view];
    }

    NSMutableArray<UIView *> *inlineItems=[NSMutableArray array];
    NSMutableArray<UIImageView *> *candidateIcons=[NSMutableArray array];
    NSMutableArray<UIStackView *> *stacks=[NSMutableArray array];
    CGFloat glassW=CGRectGetWidth(glassFrame);
    CGFloat maxLabelMaxX=0;
    for(UIView *node in nodes) {
        if(node==entry || !CGAffineTransformIsIdentity(node.transform))continue;
        HGAEpisodeForegroundState *old=[byView objectForKey:node];
        BOOL visible=YES;
        for(UIView *ancestor=node;ancestor && ancestor!=entry;ancestor=ancestor.superview) {
            HGAEpisodeForegroundState *state=[byView objectForKey:ancestor];
            if((ancestor.hidden && (!state.ownsHidden || state.sourceHidden)) || ancestor.alpha<0.01) {
                visible=NO;break;
            }
        }
        if(!visible)continue;
        CGRect baseFrame=(old && old.ownsFrame && CGRectEqualToRect(node.frame,old.appliedFrame)) ? old.sourceFrame : node.frame;
        CGRect inEntry=[node.superview convertRect:baseFrame toView:entry];
        CGRect inGlass=CGRectOffset(inEntry,-glassFrame.origin.x,-glassFrame.origin.y);
        if([node isKindOfClass:UIStackView.class] && ![node.superview isKindOfClass:UIStackView.class]) {
            [stacks addObject:(UIStackView *)node];
        }
        if(HGAEpisodeIsTextNode(node)) {
            NSAttributedString *curRich=HGAEpisodeNodeRichText(node);
            NSString *curText=HGAEpisodeNodeText(node);
            NSString *str=(old && old.ownsRichText && [curRich isEqual:old.appliedRichText]) ?
                old.sourceRichText.string : ((old && old.ownsText && [curText isEqualToString:old.appliedText ?: @""]) ?
                old.sourceText : (curRich.string ?: curText));
            if(str.length && CGRectGetHeight(inGlass)>0) {
                [inlineItems addObject:node];
                maxLabelMaxX=MAX(maxLabelMaxX,CGRectGetMaxX(inGlass));
            }
        } else if([node isKindOfClass:UIImageView.class] && ![(UIImageView *)node isAnimating] &&
                  CGRectGetWidth(inGlass)>0 && CGRectGetWidth(inGlass)<=36 &&
                  CGRectGetHeight(inGlass)>0 && CGRectGetHeight(inGlass)<=36) {
            [candidateIcons addObject:(UIImageView *)node];
        }
    }
    UIView *content=HGAViewGetter(entry,"contentView",entry) ?: HGAViewGetter(entry,"defaultContentView",entry);
    UIView *nativeGlyph=HGAViewGetter(content,"imageView",content);
    UIView *nativeArrow=HGAViewGetter(content,"arrowImageView",content);
    BOOL waitingForTitle=!inlineItems.count;
    if(waitingForTitle && (!nativeGlyph || ![candidateIcons containsObject:(UIImageView *)nativeGlyph])) {
        HGARestoreEpisodeLabels(entry);
        return;
    }
    NSMutableSet<UIView *> *badgeOwnedViews=[NSMutableSet set];
    for(UIView *textNode in inlineItems) {
        UIView *wrapper=HGAEpisodeBadgeWrapperForLabel(textNode,entry);
        if(wrapper) {
            [badgeOwnedViews addObject:wrapper];
            for(UIView *desc in HGADescendants(wrapper,16)) [badgeOwnedViews addObject:desc];
        } else {
            HGAEpisodeForegroundState *old=[byView objectForKey:textNode];
            CGRect baseFrame=(old && old.ownsFrame && CGRectEqualToRect(textNode.frame,old.appliedFrame)) ? old.sourceFrame : textNode.frame;
            UIView *sib=HGAEpisodeBadgeSiblingForLabel(textNode,baseFrame,entry,byView);
            if(sib) {
                [badgeOwnedViews addObject:sib];
                for(UIView *desc in HGADescendants(sib,16)) [badgeOwnedViews addObject:desc];
            }
        }
    }
    UIImageView *trailingIcon=nil;
    for(UIImageView *icon in candidateIcons) {
        if([badgeOwnedViews containsObject:icon])continue;
        if(waitingForTitle && icon!=nativeGlyph)continue;
        HGAEpisodeForegroundState *old=[byView objectForKey:icon];
        CGRect baseFrame=(old && old.ownsFrame && CGRectEqualToRect(icon.frame,old.appliedFrame)) ? old.sourceFrame : icon.frame;
        CGRect inGlass=CGRectOffset([icon.superview convertRect:baseFrame toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
        if(icon==nativeGlyph) {
            [inlineItems addObject:icon];
        } else if(CGRectGetWidth(inGlass)<=18 && CGRectGetMaxX(inGlass)<=glassW-6 &&
           (icon==nativeArrow || (CGRectGetMinX(inGlass)>glassW*0.78 && CGRectGetMinX(inGlass)>=maxLabelMaxX-2.0))) {
            trailingIcon=icon;
        } else if(icon!=nativeArrow && CGRectGetMinX(inGlass)<glassW-12.0) {
            [inlineItems addObject:icon];
        }
    }

    [inlineItems sortUsingComparator:^NSComparisonResult(UIView *a,UIView *b) {
        HGAEpisodeForegroundState *sa=[byView objectForKey:a],*sb=[byView objectForKey:b];
        CGRect fa=(sa && sa.ownsFrame && CGRectEqualToRect(a.frame,sa.appliedFrame)) ? sa.sourceFrame : a.frame;
        CGRect fb=(sb && sb.ownsFrame && CGRectEqualToRect(b.frame,sb.appliedFrame)) ? sb.sourceFrame : b.frame;
        CGFloat xa=CGRectGetMinX([a.superview convertRect:fa toView:entry]);
        CGFloat xb=CGRectGetMinX([b.superview convertRect:fb toView:entry]);
        return xa<xb ? NSOrderedAscending : (xa>xb ? NSOrderedDescending : NSOrderedSame);
    }];

    // Keep the playback/collection glyph in front even when the host centers
    // it between two title runs. Leave embedded title separators in their order.
    UIView *leadGlyph=nativeGlyph && [inlineItems containsObject:nativeGlyph] ? nativeGlyph : nil;
    for(UIView *item in inlineItems) {
        if(leadGlyph)break;
        if(![item isKindOfClass:UIImageView.class] || CGRectGetWidth(item.bounds)<=8 ||
           HGAAncestorNamed(item,@"SSShortVideoBottomDistributionTextView"))continue;
        leadGlyph=item;
        break;
    }
    if(leadGlyph && inlineItems.firstObject!=leadGlyph) {
        [inlineItems removeObjectIdenticalTo:leadGlyph];
        [inlineItems insertObject:leadGlyph atIndex:0];
    }
    const CGFloat padLeft=16.0;
    CGFloat rightLimit=glassW-padLeft;
    if(trailingIcon) {
        HGAEpisodeForegroundState *old=[byView objectForKey:trailingIcon];
        CGRect base=(old && old.ownsFrame && CGRectEqualToRect(trailingIcon.frame,old.appliedFrame)) ? old.sourceFrame : trailingIcon.frame;
        CGRect tr=CGRectOffset([trailingIcon.superview convertRect:base toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
        rightLimit=MIN(rightLimit,CGRectGetMinX(tr)-6.0);
    }

    NSMutableArray<HGAEpisodeForegroundState *> *active=[NSMutableArray array];
    NSMutableArray<HGAEpisodeForegroundState *> *visibleStates=[NSMutableArray array];
    NSMapTable<UIView *,NSNumber *> *neededWidthByView=[NSMapTable weakToStrongObjectsMapTable];
    NSMapTable<UIView *,NSNumber *> *actualWidthByView=[NSMapTable weakToStrongObjectsMapTable];
    NSMapTable<UIView *,UIView *> *badgeByLabel=[NSMapTable weakToStrongObjectsMapTable];
    NSMapTable<UIView *,UIView *> *badgeSiblingByLabel=[NSMapTable weakToStrongObjectsMapTable];
    CGFloat cursorX=padLeft;
    BOOL anyOverflowed=NO;

    // Hide off-capsule trailing stacks (e.g. an uncollapsed right chevron outside glassW)
    // and mark overflowing text stacks for CA clip-mask protection. Never mutate
    // stack.frame on an AutoLayout-managed UIStackView (fighting constraints inside
    // layoutSubviews causes a 100%-CPU feedback loop), and never cap a split-gap
    // text stack before shifting it left (which would collapse its width to 0).
    for(UIStackView *stack in stacks) {
        HGAEpisodeForegroundState *s=[byView objectForKey:stack] ?: [HGAEpisodeForegroundState new];
        s.view=stack;
        if(!s.ownsFrame || !CGRectEqualToRect(stack.frame,s.appliedFrame))s.sourceFrame=stack.frame;
        if(!s.ownsHidden || !stack.hidden)s.sourceHidden=stack.hidden;
        if(!s.ownsClips || !stack.clipsToBounds)s.sourceClips=stack.clipsToBounds;
        CGRect inGlass=CGRectOffset([stack.superview convertRect:s.sourceFrame toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
        if(CGRectGetMinX(inGlass)>=glassW-4.0 && CGRectGetWidth(inGlass)<=36.0 &&
           ![leadGlyph isDescendantOfView:stack] && !HGAEpisodeStackContainsText(stack)) {
            s.ownsHidden=YES;
            if(!stack.hidden)stack.hidden=YES;
            [byView setObject:s forKey:stack];
            [active addObject:s];
        } else {
            if(s.ownsHidden && stack.hidden)stack.hidden=s.sourceHidden;
            s.ownsHidden=NO;
            if(CGRectGetMaxX(inGlass)>rightLimit+0.5) {
                s.ownsClips=YES;
                if(!stack.clipsToBounds)stack.clipsToBounds=YES;
                [byView setObject:s forKey:stack];
                [active addObject:s];
            }
        }
    }

    BOOL hasVisibleText=NO;
    for(NSUInteger idx=0;idx<inlineItems.count;idx++) {
        UIView *item=inlineItems[idx];
        BOOL inStack=HGAEpisodeTopStackContainer(item,entry)!=nil ||
            HGAAncestorNamed(item,@"SSShortVideoBottomDistributionTextView")!=nil;
        BOOL nextIsIcon=(idx+1<inlineItems.count) && [inlineItems[idx+1] isKindOfClass:UIImageView.class];
        if([item isKindOfClass:UIImageView.class]) {
            UIImageView *icon=(UIImageView *)item;
            HGAEpisodeForegroundState *s=[byView objectForKey:icon] ?: [HGAEpisodeForegroundState new];
            if(!s.ownsFrame || !CGRectEqualToRect(icon.frame,s.appliedFrame))s.sourceFrame=icon.frame;
            if(!s.ownsHidden || !icon.hidden)s.sourceHidden=icon.hidden;
            s.view=icon;
            CGRect inGlass=CGRectOffset([icon.superview convertRect:s.sourceFrame toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
            inGlass.origin.x=cursorX;
            if(CGRectGetMaxX(inGlass)>rightLimit+0.5) {
                if(s.ownsFrame && CGRectEqualToRect(icon.frame,s.appliedFrame))icon.frame=s.sourceFrame;
                s.ownsFrame=NO;s.ownsHidden=YES;
                if(!icon.hidden)icon.hidden=YES;
                anyOverflowed=YES;
                [active addObject:s];
                continue;
            }
            if(s.ownsHidden && icon.hidden)icon.hidden=s.sourceHidden;
            s.ownsHidden=NO;
            if(!inStack) {
                CGRect targetInEntry=CGRectOffset(inGlass,glassFrame.origin.x,glassFrame.origin.y);
                CGRect targetFrame=[icon.superview convertRect:targetInEntry fromView:entry];
                s.appliedFrame=targetFrame;s.ownsFrame=YES;
                if(!CGRectEqualToRect(icon.frame,targetFrame))icon.frame=targetFrame;
            }
            cursorX=MAX(cursorX,CGRectGetMaxX(inGlass)+6.0);
            [byView setObject:s forKey:icon];
            [active addObject:s];
            [visibleStates addObject:s];
            continue;
        }

        UIView *lbl=item;
        HGAEpisodeForegroundState *s=[byView objectForKey:lbl] ?: [HGAEpisodeForegroundState new];
        s.view=lbl;
        if(!s.ownsFrame || !CGRectEqualToRect(lbl.frame,s.appliedFrame))s.sourceFrame=lbl.frame;
        if(!s.ownsHidden || !lbl.hidden)s.sourceHidden=lbl.hidden;
        UIView *badge=HGAEpisodeBadgeWrapperForLabel(lbl,entry);
        UIView *badgeSibling=badge ? nil : HGAEpisodeBadgeSiblingForLabel(lbl,s.sourceFrame,entry,byView);
        HGAEpisodeForegroundState *badgeState=nil;
        CGRect badgeInGlass=CGRectZero;
        CGFloat badgePadX=0.0;
        if(badge) {
            [badgeByLabel setObject:badge forKey:lbl];
            badgeState=[byView objectForKey:badge] ?: [HGAEpisodeForegroundState new];
            badgeState.view=badge;
            if(!badgeState.ownsFrame || !CGRectEqualToRect(badge.frame,badgeState.appliedFrame))badgeState.sourceFrame=badge.frame;
            if(!badgeState.ownsHidden || !badge.hidden)badgeState.sourceHidden=badge.hidden;
            badgeInGlass=CGRectOffset([badge.superview convertRect:badgeState.sourceFrame toView:entry],
                -glassFrame.origin.x,-glassFrame.origin.y);
            badgePadX=MAX(6.0,CGRectGetWidth(badgeState.sourceFrame)-CGRectGetWidth(s.sourceFrame));
        } else if(badgeSibling) {
            [badgeSiblingByLabel setObject:badgeSibling forKey:lbl];
            badgeState=[byView objectForKey:badgeSibling] ?: [HGAEpisodeForegroundState new];
            badgeState.view=badgeSibling;
            if(!badgeState.ownsFrame || !CGRectEqualToRect(badgeSibling.frame,badgeState.appliedFrame))badgeState.sourceFrame=badgeSibling.frame;
            if(!badgeState.ownsHidden || !badgeSibling.hidden)badgeState.sourceHidden=badgeSibling.hidden;
            badgeInGlass=CGRectOffset([badgeSibling.superview convertRect:badgeState.sourceFrame toView:entry],
                -glassFrame.origin.x,-glassFrame.origin.y);
            badgePadX=MAX(6.0,CGRectGetWidth(badgeState.sourceFrame)-CGRectGetWidth(s.sourceFrame));
        }
        BOOL isDecoratedBadge=(badge!=nil || badgeSibling!=nil);
        if(isDecoratedBadge && hasVisibleText && cursorX>padLeft+0.5)cursorX+=4.0;
        NSLineBreakMode curBreak=NSLineBreakByTruncatingTail;
        if(HGAEpisodeGetBreakMode(lbl,&curBreak) && (!s.ownsBreakMode || curBreak!=s.appliedBreakMode))
            s.sourceBreakMode=curBreak;
        NSAttributedString *curRich=HGAEpisodeNodeRichText(lbl);
        NSString *curText=HGAEpisodeNodeText(lbl);
        BOOL matchesRich=s.ownsRichText && [curRich isEqual:s.appliedRichText];
        BOOL matchesPlain=s.ownsText && [curText isEqualToString:s.appliedText ?: @""];
        if(!matchesRich && !matchesPlain) {
            s.sourceRichText=[curRich copy];
            s.sourceText=[curText copy];
        }
        NSAttributedString *baseRich=s.sourceRichText;
        NSString *baseText=s.sourceText;
        NSString *full=baseRich.length ? baseRich.string : baseText;

        CGRect inEntry=[lbl.superview convertRect:s.sourceFrame toView:entry];
        CGRect inGlass=CGRectOffset(inEntry,-glassFrame.origin.x,-glassFrame.origin.y);
        inGlass.origin.x=cursorX;
        CGFloat availW=rightLimit-cursorX;
        CGFloat textAvailW=isDecoratedBadge ? MAX(0.0,availW-badgePadX) : availW;
        NSUInteger fitLen=HGAEpisodeFittingPrefixLength(lbl,baseRich,baseText,textAvailW);
        // Never leave a multi-character trailing tag chopped to a single dangling
        // character at the right border (e.g. "· 全80集" -> "· 全"), never chop a
        // decorated pill badge ("爆剧") mid-word, and never hide the primary text.
        if(hasVisibleText && ((full.length>=3 && fitLen==1) || (isDecoratedBadge && fitLen<full.length)))fitLen=0;
        if((fitLen==0 || availW<12.0) && hasVisibleText) {
            anyOverflowed=YES;
            if(badgeState) {
                UIView *pill=badgeState.view;
                if(badgeState.ownsFrame && CGRectEqualToRect(pill.frame,badgeState.appliedFrame))pill.frame=badgeState.sourceFrame;
                badgeState.ownsFrame=NO;
                badgeState.ownsHidden=YES;
                if(!pill.hidden)pill.hidden=YES;
                [byView setObject:badgeState forKey:pill];
                if(![active containsObject:badgeState])[active addObject:badgeState];
            }
            HGAEpisodeHideOverflowLabel(lbl,s,byView,active,visibleStates);
            continue;
        }
        if(!hasVisibleText && (fitLen==0 || availW<12.0)) {
            // Primary text cannot fit in current transient geometry; keep native text visible.
            for(HGAEpisodeForegroundState *applied in active)HGARestoreEpisodeForegroundItem(applied);
            HGARestoreEpisodeLabels(entry);
            return;
        }
        if(s.ownsHidden && lbl.hidden)lbl.hidden=s.sourceHidden;
        s.ownsHidden=NO;
        if(badgeState) {
            UIView *pill=badgeState.view;
            if(badgeState.ownsHidden && pill.hidden)pill.hidden=badgeState.sourceHidden;
            badgeState.ownsHidden=NO;
        }

        BOOL trimmed=(fitLen<full.length);
        if(baseRich.length) {
            if(trimmed) {
                NSAttributedString *clipped=HGAClippedEpisodeRichText(baseRich,fitLen);
                if(clipped) {
                    s.appliedRichText=clipped;s.ownsRichText=YES;s.ownsText=NO;
                    if(![curRich isEqual:clipped])HGAEpisodeSetNodeRichText(lbl,clipped);
                }
            } else if(s.ownsRichText) {
                if([curRich isEqual:s.appliedRichText])HGAEpisodeSetNodeRichText(lbl,baseRich);
                s.ownsRichText=NO;s.appliedRichText=nil;
            }
        } else {
            NSString *clippedText=trimmed ? [full substringToIndex:fitLen] : full;
            if(trimmed) {
                s.appliedText=clippedText;s.ownsText=YES;s.ownsRichText=NO;
                if(![curText isEqualToString:clippedText])HGAEpisodeSetNodeText(lbl,clippedText);
            } else if(s.ownsText) {
                if([curText isEqualToString:s.appliedText ?: @""])HGAEpisodeSetNodeText(lbl,baseText);
                s.ownsText=NO;s.appliedText=nil;
            }
        }
        if(trimmed) {
            s.ownsBreakMode=YES;
            s.appliedBreakMode=NSLineBreakByClipping;
            if(curBreak!=NSLineBreakByClipping)HGAEpisodeSetBreakMode(lbl,NSLineBreakByClipping);
        } else if(s.ownsBreakMode) {
            if(curBreak==s.appliedBreakMode)HGAEpisodeSetBreakMode(lbl,s.sourceBreakMode);
            s.ownsBreakMode=NO;
        }

        // Verify actual UILabel/CoreText rendered width against availW so glyph advance
        // differences never shave half a character at the capsule's right margin.
        CGFloat actualW=HGAEpisodeRenderedSingleLineWidth(lbl,
            s.ownsRichText ? s.appliedRichText : baseRich,
            s.ownsText ? s.appliedText : baseText);
        if(isDecoratedBadge && hasVisibleText && actualW+badgePadX>availW+0.01) {
            anyOverflowed=YES;
            if(badgeState) {
                UIView *pill=badgeState.view;
                if(badgeState.ownsFrame && CGRectEqualToRect(pill.frame,badgeState.appliedFrame))pill.frame=badgeState.sourceFrame;
                badgeState.ownsFrame=NO;
                badgeState.ownsHidden=YES;
                if(!pill.hidden)pill.hidden=YES;
                [byView setObject:badgeState forKey:pill];
                if(![active containsObject:badgeState])[active addObject:badgeState];
            }
            HGAEpisodeHideOverflowLabel(lbl,s,byView,active,visibleStates);
            continue;
        }
        while(!isDecoratedBadge && actualW>availW+0.01 && fitLen>1) {
            NSUInteger nextLen=HGAEpisodeStepBackPrefix(full,fitLen);
            if(hasVisibleText && full.length>=3 && nextLen==1)nextLen=0;
            if(nextLen==0) {
                if(hasVisibleText)fitLen=0;
                break;
            }
            fitLen=nextLen;
            trimmed=(fitLen<full.length);
            if(baseRich.length) {
                NSAttributedString *clipped=HGAClippedEpisodeRichText(baseRich,fitLen);
                if(clipped) {
                    s.appliedRichText=clipped;s.ownsRichText=YES;s.ownsText=NO;
                    HGAEpisodeSetNodeRichText(lbl,clipped);
                }
            } else {
                NSString *clippedText=[full substringToIndex:fitLen];
                s.appliedText=clippedText;s.ownsText=YES;s.ownsRichText=NO;
                HGAEpisodeSetNodeText(lbl,clippedText);
            }
            s.ownsBreakMode=YES;
            s.appliedBreakMode=NSLineBreakByClipping;
            HGAEpisodeSetBreakMode(lbl,NSLineBreakByClipping);
            actualW=HGAEpisodeRenderedSingleLineWidth(lbl,
                s.ownsRichText ? s.appliedRichText : baseRich,
                s.ownsText ? s.appliedText : baseText);
        }
        if(fitLen==0 && hasVisibleText) {
            anyOverflowed=YES;
            HGAEpisodeHideOverflowLabel(lbl,s,byView,active,visibleStates);
            continue;
        }

        hasVisibleText=YES;
        if(trimmed)anyOverflowed=YES;
        CGFloat neededW=isDecoratedBadge ?
            MIN(availW,MAX(CGRectGetWidth(badgeInGlass),ceil(actualW+badgePadX))) :
            MIN(availW,MAX(1.0,actualW+2.0));
        inGlass.size.width=neededW;
        [neededWidthByView setObject:@(neededW) forKey:lbl];
        [actualWidthByView setObject:@(isDecoratedBadge ? neededW : MIN(availW,actualW)) forKey:lbl];

        if(badge) {
            // Keep the badge label anchored inside its decorated pill container
            // instead of detaching it into entry coordinates.
            if(s.ownsFrame && CGRectEqualToRect(lbl.frame,s.appliedFrame))lbl.frame=s.sourceFrame;
            s.ownsFrame=NO;
            if(badgeState) {
                if(HGAEpisodeCanResizeFrame(badge) && neededW>CGRectGetWidth(badgeState.sourceFrame)+0.25) {
                    CGRect targetBadge=badgeState.sourceFrame;
                    targetBadge.size.width=neededW;
                    badgeState.appliedFrame=targetBadge;badgeState.ownsFrame=YES;
                    if(!CGRectEqualToRect(badge.frame,targetBadge))badge.frame=targetBadge;
                    if(HGAEpisodeCanResizeFrame(lbl)) {
                        CGRect centeredLbl=s.sourceFrame;
                        centeredLbl.size.width=MIN(neededW-2.0,MAX(CGRectGetWidth(centeredLbl),ceil(actualW+2.0)));
                        centeredLbl.origin.x=round((neededW-CGRectGetWidth(centeredLbl))*0.5);
                        s.appliedFrame=centeredLbl;s.ownsFrame=YES;
                        if(!CGRectEqualToRect(lbl.frame,centeredLbl))lbl.frame=centeredLbl;
                    }
                } else if(badgeState.ownsFrame && CGRectEqualToRect(badge.frame,badgeState.appliedFrame)) {
                    badge.frame=badgeState.sourceFrame;
                    badgeState.ownsFrame=NO;
                }
                [byView setObject:badgeState forKey:badge];
                if(![active containsObject:badgeState])[active addObject:badgeState];
            }
        } else if(!inStack) {
            HGAEpisodeRestoreWidthConstraints(s);
            CGRect targetInEntry=CGRectOffset(inGlass,glassFrame.origin.x,glassFrame.origin.y);
            if(badgeSibling && badgeState) {
                // Keep the decorated sibling pill and label aligned as one unit.
                CGRect sibTargetInEntry=targetInEntry;
                sibTargetInEntry.size.width=neededW;
                sibTargetInEntry.origin.y=CGRectGetMinY([badgeSibling.superview convertRect:badgeState.sourceFrame toView:entry]);
                sibTargetInEntry.size.height=CGRectGetHeight(badgeState.sourceFrame);
                CGRect sibFrame=[badgeSibling.superview convertRect:sibTargetInEntry fromView:entry];
                badgeState.appliedFrame=sibFrame;badgeState.ownsFrame=YES;
                if(!CGRectEqualToRect(badgeSibling.frame,sibFrame))badgeSibling.frame=sibFrame;
                [byView setObject:badgeState forKey:badgeSibling];
                if(![active containsObject:badgeState])[active addObject:badgeState];

                CGRect lblFrame=s.sourceFrame;
                lblFrame.size.width=MIN(neededW-2.0,MAX(1.0,actualW+2.0));
                lblFrame.origin.x=CGRectGetMinX(sibFrame)+round((CGRectGetWidth(sibFrame)-CGRectGetWidth(lblFrame))*0.5);
                s.appliedFrame=lblFrame;s.ownsFrame=YES;
                if(!CGRectEqualToRect(lbl.frame,lblFrame))lbl.frame=lblFrame;
            } else {
                CGRect targetFrame=[lbl.superview convertRect:targetInEntry fromView:entry];
                s.appliedFrame=targetFrame;s.ownsFrame=YES;
                if(!CGRectEqualToRect(lbl.frame,targetFrame))lbl.frame=targetFrame;
            }
        } else if(HGAEpisodeCanResizeFrame(lbl)) {
            HGAEpisodeRestoreWidthConstraints(s);
            CGRect baseF=s.sourceFrame;
            if(neededW>CGRectGetWidth(baseF)+0.25) {
                CGRect targetFrame=baseF;
                targetFrame.size.width=neededW;
                s.appliedFrame=targetFrame;s.ownsFrame=YES;
                if(!CGRectEqualToRect(lbl.frame,targetFrame))lbl.frame=targetFrame;
            } else if(s.ownsFrame && CGRectEqualToRect(lbl.frame,s.appliedFrame)) {
                lbl.frame=s.sourceFrame;
                s.ownsFrame=NO;
            }
        } else {
            HGAEpisodeEnsureAutoLayoutWidth(entry,lbl,neededW,s);
        }
        cursorX=CGRectGetMaxX(inGlass)+((nextIsIcon || isDecoratedBadge) ? 6.0 : 2.0);
        [byView setObject:s forKey:lbl];
        [active addObject:s];
        [visibleStates addObject:s];
    }

    if((!hasVisibleText && !waitingForTitle) || !visibleStates.count) {
        HGARestoreEpisodeLabels(entry);
        return;
    }

    // Move an arranged group using its displayed ink. Keep native constraints
    // and native tap targets; this is also valid when the title is right-aligned.
    NSMutableSet<UIView *> *placedAncestors=[NSMutableSet set];
    NSMutableArray<UIView *> *placedTargets=[NSMutableArray array];
    Class titleClass=objc_lookUpClass("SSShortVideoBottomDistributionTextView");
    CGFloat destX=padLeft;
    CGFloat groupMinX=CGFLOAT_MAX,groupMaxX=0;
    for(NSUInteger i=0;i<visibleStates.count;i++) {
        HGAEpisodeForegroundState *state=visibleStates[i];
        UIView *v=state.view;
        UIView *badge=[badgeByLabel objectForKey:v];
        UIView *badgeSib=[badgeSiblingByLabel objectForKey:v];
        UIView *measuredView=badge ?: (badgeSib ?: v);
        // The host can swap the title and glyph between its regular and
        // adaptive stacks. Measure each run after placing the previous one.
        CGRect ink=(badge || badgeSib) ?
            CGRectOffset([measuredView.superview convertRect:measuredView.frame toView:entry],
                -glassFrame.origin.x,-glassFrame.origin.y) :
            HGAEpisodeItemInkRect(v,v.frame,entry,glassFrame);
        CGFloat delta=destX-CGRectGetMinX(ink);
        UIView *target=badge ?: v;
        for(UIView *node=target;node && node!=entry;node=node.superview) {
            if(([node isKindOfClass:UIStackView.class] || [node isKindOfClass:titleClass]) &&
               ![placedAncestors containsObject:node])target=node;
        }
        // A shared stack may have already moved with the glyph. Move the
        // title's own wrapper (or decorated badge container) by the remaining
        // distance so its clipping ancestors and pill background move intact.
        for(UIView *node=v;node && node!=entry;node=node.superview)[placedAncestors addObject:node];
        if(![placedTargets containsObject:target])[placedTargets addObject:target];
        if(badgeSib && ![badgeSib isDescendantOfView:target] && ![placedTargets containsObject:badgeSib])
            [placedTargets addObject:badgeSib];
        if(fabs(delta)>0.25) {
            NSArray<UIView *> *moveSet=(badgeSib && ![badgeSib isDescendantOfView:target]) ?
                @[target,badgeSib] : @[target];
            for(UIView *mover in moveSet) {
                CGFloat localDelta=[mover.superview convertPoint:CGPointMake(delta,0) fromView:entry].x-
                    [mover.superview convertPoint:CGPointZero fromView:entry].x;
                HGAEpisodeForegroundState *shift=[byView objectForKey:mover] ?: [HGAEpisodeForegroundState new];
                shift.view=mover;
                if(HGAEpisodeCanResizeFrame(mover)) {
                    // A native frame write on reuse remains observable in the same
                    // coordinates. Constraint-managed groups use a visual translation.
                    if(!shift.ownsFrame || !CGRectEqualToRect(mover.frame,shift.appliedFrame))shift.sourceFrame=mover.frame;
                    CGRect f=mover.frame;f.origin.x+=localDelta;mover.frame=f;
                    shift.ownsFrame=YES;shift.appliedFrame=mover.frame;
                } else {
                    HGASetGeometry(mover,localDelta,0,1);
                    shift.ownsShift=YES;shift.appliedShiftX=localDelta;
                }
                [byView setObject:shift forKey:mover];
                if(![active containsObject:shift])[active addObject:shift];
            }
            ink=(badge || badgeSib) ?
                CGRectOffset([measuredView.superview convertRect:measuredView.frame toView:entry],
                    -glassFrame.origin.x,-glassFrame.origin.y) :
                HGAEpisodeItemInkRect(v,v.frame,entry,glassFrame);
        }
        NSNumber *actualNum=[actualWidthByView objectForKey:v];
        CGFloat itemMaxX=actualNum ? MAX(CGRectGetMaxX(ink),CGRectGetMinX(ink)+actualNum.doubleValue) : CGRectGetMaxX(ink);
        groupMinX=MIN(groupMinX,CGRectGetMinX(ink));
        groupMaxX=MAX(groupMaxX,itemMaxX);
        UIView *nextView=(i+1<visibleStates.count) ? visibleStates[i+1].view : nil;
        BOOL besideIconOrBadge=[v isKindOfClass:UIImageView.class] || badge!=nil || badgeSib!=nil ||
            (nextView && ([nextView isKindOfClass:UIImageView.class] ||
                          [badgeByLabel objectForKey:nextView]!=nil ||
                          [badgeSiblingByLabel objectForKey:nextView]!=nil));
        destX=MAX(destX,itemMaxX)+(besideIconOrBadge ? 6.0 : 2.0);
    }

    // When text overflows the capsule (e.g. narrow Dock-matched pill or long album title),
    // center the whole-character [icon + labels] group so left and right margins match.
    BOOL symmetricOverflow=NO;
    if(anyOverflowed && !trailingIcon && isfinite(groupMinX) && groupMaxX>groupMinX) {
        CGFloat leftPad=groupMinX;
        CGFloat rightPad=glassW-groupMaxX;
        CGFloat symShift=(rightPad-leftPad)*0.5;
        if(symShift>0.25 && leftPad+symShift>=padLeft-0.5 && glassW-(groupMaxX+symShift)>=padLeft-0.5) {
            for(UIView *target in placedTargets) {
                BOOL nested=NO;
                for(UIView *other in placedTargets) {
                    if(other!=target && [target isDescendantOfView:other]){nested=YES;break;}
                }
                if(nested)continue;
                CGFloat localSym=[target.superview convertPoint:CGPointMake(symShift,0) fromView:entry].x-
                    [target.superview convertPoint:CGPointZero fromView:entry].x;
                HGAEpisodeForegroundState *shift=[byView objectForKey:target] ?: [HGAEpisodeForegroundState new];
                shift.view=target;
                if(HGAEpisodeCanResizeFrame(target)) {
                    if(!shift.ownsFrame || !CGRectEqualToRect(target.frame,shift.appliedFrame))shift.sourceFrame=target.frame;
                    CGRect f=target.frame;f.origin.x+=localSym;target.frame=f;
                    shift.ownsFrame=YES;shift.appliedFrame=target.frame;
                } else {
                    CGFloat totalLocal=(shift.ownsShift ? shift.appliedShiftX : 0.0)+localSym;
                    HGASetGeometry(target,totalLocal,0,1);
                    shift.ownsShift=YES;shift.appliedShiftX=totalLocal;
                }
                [byView setObject:shift forKey:target];
                if(![active containsObject:shift])[active addObject:shift];
            }
            groupMinX+=symShift;
            groupMaxX+=symShift;
            symmetricOverflow=YES;
        }
    }

    // Widen clipping or fixed-width ancestors (titleView / UIStackView) so enlarged
    // episode typography or widened labels are never clipped inside host 14pt boxes.
    NSMapTable<UIView *,NSNumber *> *ancestorReqWidth=[NSMapTable weakToStrongObjectsMapTable];
    for(HGAEpisodeForegroundState *state in visibleStates) {
        UIView *v=state.view;
        NSNumber *needNum=[neededWidthByView objectForKey:v];
        if(!needNum)continue;
        CGFloat needW=needNum.doubleValue;
        for(UIView *anc=v.superview;anc && anc!=entry && anc!=content;anc=anc.superview) {
            CGRect vInAnc=[v.superview convertRect:v.frame toView:anc];
            CGFloat reqMax=MAX(CGRectGetMaxX(vInAnc),CGRectGetMinX(vInAnc)+needW);
            CGRect ancInGlass=CGRectOffset([anc convertRect:anc.bounds toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
            CGFloat maxAllowedInAnc=MAX(0.0,rightLimit-CGRectGetMinX(ancInGlass)+2.0);
            CGFloat reqW=MIN(ceil(reqMax),ceil(maxAllowedInAnc));
            NSNumber *prev=[ancestorReqWidth objectForKey:anc];
            if(!prev || reqW>prev.doubleValue)[ancestorReqWidth setObject:@(reqW) forKey:anc];
        }
    }
    for(UIView *anc in ancestorReqWidth.keyEnumerator.allObjects) {
        CGFloat reqW=[[ancestorReqWidth objectForKey:anc] doubleValue];
        if(reqW<=1.0)continue;
        HGAEpisodeForegroundState *as=[byView objectForKey:anc] ?: [HGAEpisodeForegroundState new];
        as.view=anc;
        if(HGAEpisodeCanResizeFrame(anc)) {
            HGAEpisodeRestoreWidthConstraints(as);
            if(CGRectGetWidth(anc.frame)<reqW-0.25) {
                if(!as.ownsFrame || !CGRectEqualToRect(anc.frame,as.appliedFrame))as.sourceFrame=anc.frame;
                CGRect f=anc.frame;f.size.width=reqW;anc.frame=f;
                as.ownsFrame=YES;as.appliedFrame=anc.frame;
                [byView setObject:as forKey:anc];
                if(![active containsObject:as])[active addObject:as];
            }
        } else {
            if(HGAEpisodeEnsureAutoLayoutWidth(entry,anc,reqW,as)) {
                [byView setObject:as forKey:anc];
                if(![active containsObject:as])[active addObject:as];
            }
        }
    }

    CGFloat maskLeft=symmetricOverflow ? MAX(padLeft-0.5,groupMinX-0.5) : padLeft;
    CGFloat maskRight=symmetricOverflow ? MIN(glassW-padLeft+0.5,glassW-groupMinX+0.5) : rightLimit;
    CGRect allowedInEntry=CGRectMake(glassFrame.origin.x+maskLeft,-16.0,
        MAX(0.0,maskRight-maskLeft),CGRectGetHeight(entry.bounds)+32.0);
    for(UIStackView *stack in stacks) {
        HGAEpisodeForegroundState *state=[byView objectForKey:stack];
        if(!state.ownsClips || stack.hidden)continue;
        CGRect local=[entry convertRect:allowedInEntry toView:stack];
        if(CGRectIsEmpty(local))continue;
        if(stack.translatesAutoresizingMaskIntoConstraints && CGRectGetMinX(local)<=0.25 &&
           CGRectGetMaxX(local)>=24 && CGRectGetMaxX(local)<CGRectGetWidth(stack.bounds)-0.5) {
            CGRect target=stack.frame;target.size.width=CGRectGetMaxX(local);
            stack.frame=target;state.appliedFrame=stack.frame;state.ownsFrame=YES;
        }
        if(!state.clipMask)state.clipMask=[CAShapeLayer layer];
        state.clipMask.path=[UIBezierPath bezierPathWithRect:local].CGPath;
        if(stack.layer.mask!=state.clipMask) {
            state.sourceMask=stack.layer.mask;stack.layer.mask=state.clipMask;
        }
        state.ownsMask=YES;
    }

    for(HGAEpisodeForegroundState *old in previous)
        if(![active containsObject:old])HGARestoreEpisodeForegroundItem(old);
    objc_setAssociatedObject(entry,&HGAEpisodeLabelsKey,active,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    NSNumber *fastKey=HGAEpisodeLabelFastKey(glassFrame,nodes,active);
    objc_setAssociatedObject(entry,&HGAEpisodeLabelsCacheKey,fastKey,OBJC_ASSOCIATION_COPY_NONATOMIC);
}

static void HGARestoreEpisodeContentWidth(HGAEpisodeSurfaceState *state) {
    UIView *view=state.view;
    if(state.resizedContent && fabs(CGRectGetWidth(view.frame)-state.appliedWidth)<0.01) {
        CGRect frame=view.frame;frame.size.width=state.sourceWidth;view.frame=frame;
    }
    state.resizedContent=NO;
}
static void HGARestoreEpisodeSurface(HGAEpisodeSurfaceState *state) {
    UIView *view=state.view;
    if(!view)return;
    HGARestoreEpisodeContentWidth(state);
    if(state.clearsBackground && [view.backgroundColor isEqual:UIColor.clearColor])
        view.backgroundColor=state.background;
    if(state.clearsLayerBackground && (!view.layer.backgroundColor || CGColorGetAlpha(view.layer.backgroundColor)==0))
        view.layer.backgroundColor=state.layerBackground.CGColor;
    if(state.rounded) {
        if(fabs(view.layer.cornerRadius-state.appliedRadius)<0.001)view.layer.cornerRadius=state.radius;
        if([view.layer.cornerCurve isEqual:kCACornerCurveContinuous])view.layer.cornerCurve=state.curve;
        if(view.layer.maskedCorners==HGAEpisodeAllCorners)view.layer.maskedCorners=state.corners;
        if(view.clipsToBounds)view.clipsToBounds=state.clips;
    }
    state.clearsBackground=NO;state.clearsLayerBackground=NO;state.rounded=NO;
    if(objc_getAssociatedObject(view,&HGAEpisodeWrapperKey)==state)
        objc_setAssociatedObject(view,&HGAEpisodeWrapperKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static void HGAApplyEpisodeSurface(HGAEpisodeSurfaceState *state,CGFloat radius,BOOL clear,BOOL round) {
    UIView *view=state.view;
    if(clear) {
        if(!state.clearsBackground || ![view.backgroundColor isEqual:UIColor.clearColor])
            state.background=view.backgroundColor;
        state.clearsBackground=YES;
        if(![view.backgroundColor isEqual:UIColor.clearColor])view.backgroundColor=UIColor.clearColor;
    }
    CGColorRef layerPaint=view.layer.backgroundColor;
    if(layerPaint && CGColorGetAlpha(layerPaint)>0) {
        state.layerBackground=[UIColor colorWithCGColor:layerPaint];
        state.clearsLayerBackground=YES;
        view.layer.backgroundColor=nil;
    }
    if(!round)return;
    if(!state.rounded || fabs(view.layer.cornerRadius-state.appliedRadius)>0.001)state.radius=view.layer.cornerRadius;
    if(!state.rounded || ![view.layer.cornerCurve isEqual:kCACornerCurveContinuous])state.curve=view.layer.cornerCurve;
    if(!state.rounded || view.layer.maskedCorners!=HGAEpisodeAllCorners)state.corners=view.layer.maskedCorners;
    if(!state.rounded || !view.clipsToBounds)state.clips=view.clipsToBounds;
    state.rounded=YES;state.appliedRadius=radius;
    if(fabs(view.layer.cornerRadius-radius)>0.001)view.layer.cornerRadius=radius;
    if(![view.layer.cornerCurve isEqual:kCACornerCurveContinuous])view.layer.cornerCurve=kCACornerCurveContinuous;
    if(view.layer.maskedCorners!=HGAEpisodeAllCorners)view.layer.maskedCorners=HGAEpisodeAllCorners;
    if(!view.clipsToBounds)view.clipsToBounds=YES;
}
static BOOL HGAEpisodeSameSurface(UIView *candidate,UIView *entry) {
    if(!candidate || !CGAffineTransformIsIdentity(candidate.transform))return NO;
    HGAEpisodeInsetState *inset=objc_getAssociatedObject(entry,&HGAEpisodeInsetKey);
    if(candidate==entry.superview && inset &&
        CGSizeEqualToSize(candidate.bounds.size,inset.sourceBounds.size) &&
        fabs(CGRectGetMidX(candidate.bounds)-inset.sourceCenterX)<0.5 &&
        fabs(CGRectGetMidY(candidate.bounds)-entry.center.y)<0.5)return YES;
    if(!inset && !CGAffineTransformIsIdentity(entry.transform))return NO;
    CGRect rect=[candidate convertRect:candidate.bounds toView:entry];
    if(inset && fabs(rect.size.width-inset.sourceBounds.size.width)<0.5 &&
        fabs(rect.origin.y-entry.bounds.origin.y)<0.5 && fabs(rect.size.height-entry.bounds.size.height)<0.5) {
        CGFloat margin=(inset.sourceBounds.size.width-entry.bounds.size.width)/2;
        // The verified single-child wrapper retains native width. A native
        // content child may still be waiting for its next width layout pass.
        if(fabs(rect.origin.x-entry.bounds.origin.x+margin+inset.appliedCenterX-inset.sourceCenterX)<0.5 ||
            fabs(rect.origin.x-entry.bounds.origin.x)<0.5)return YES;
    }
    return fabs(rect.origin.x-entry.bounds.origin.x)<0.5 &&
        fabs(rect.origin.y-entry.bounds.origin.y)<0.5 &&
        fabs(rect.size.width-entry.bounds.size.width)<0.5 &&
        fabs(rect.size.height-entry.bounds.size.height)<0.5;
}
static void HGAEpisodeWrapperChanged(UIView *wrapper) {
    HGAEpisodeSurfaceState *state=objc_getAssociatedObject(wrapper,&HGAEpisodeWrapperKey);
    if(!state)return;
    UIView *entry=state.owner;
    if(!entry || entry.superview!=wrapper || wrapper.subviews.count!=1 ||
        !HGAEpisodeSameSurface(wrapper,entry)) {
        HGARestoreEpisodeSurface(state);
        [entry setNeedsLayout];
    }
}
static void HGAApplyEpisodeCorners(UIView *entry,BOOL enabled,CGFloat radius) {
    if(!enabled) {
        HGARestoreEpisodeLabels(entry);
        HGARestoreEpisodeInset(entry);
    }
    NSArray<HGAEpisodeSurfaceState *> *previous=objc_getAssociatedObject(entry,&HGAEpisodeSurfacesKey);
    NSMutableArray<UIView *> *surfaces=[NSMutableArray array];
    NSMutableSet<UIView *> *shades=[NSMutableSet set];
    UIView *content=nil;
    HGAEpisodeInsetState *inset=objc_getAssociatedObject(entry,&HGAEpisodeInsetKey);
    if(enabled && entry.window && !CGRectIsEmpty(entry.bounds)) {
        [surfaces addObject:entry];
        for(UIView *child in entry.subviews) {
            if([child isKindOfClass:objc_lookUpClass("SSShortVideoDistributionContentBaseView")] ||
                [child isKindOfClass:objc_lookUpClass("SSShortVideoDistributionContentView")]) {
                content=child;break;
            }
        }
        // Eggplant repaints separate backing plates on entry or content when it
        // renders a new model, sometimes directly via CALayer.backgroundColor.
        UIView *backing=HGAViewGetter(entry,"subBackgroundView",entry);
        if(backing!=entry && object_getClass(backing)==UIView.class && !backing.subviews.count)
            [shades addObject:backing];
        for(UIView *owner in (content ? @[entry,content] : @[entry])) {
            for(UIView *paint in owner.subviews) {
                if(object_getClass(paint)!=UIView.class || paint.subviews.count)continue;
                if(CGRectGetWidth(paint.bounds)>=CGRectGetWidth(entry.bounds)*0.5 && CGRectGetHeight(paint.bounds)>=24)
                    [shades addObject:paint];
            }
        }
        for(UIView *shade in shades)if(![surfaces containsObject:shade])[surfaces addObject:shade];
        if(content)[surfaces addObject:content];
        for(UIView *child in HGADescendants(entry,32)) {
            NSString *name=NSStringFromClass(child.class);
            if(child!=entry && child!=content && ([name isEqual:@"SSShortVideoDistributionContentView"] ||
                [name isEqual:@"SSShortVideoBottomDistributionTextView"]) &&
                HGAEpisodeSameSurface(child,entry))[surfaces addObject:child];
        }
        UIView *wrapper=entry.superview;
        // The diagnostic hierarchy shows one entry inside this exact wrapper.
        // A wrapper with any other content must retain all of its own styling.
        if([NSStringFromClass(wrapper.class) isEqual:@"FQVShortVideoBaseInsertView"] &&
            wrapper.subviews.count==1 && HGAEpisodeSameSurface(wrapper,entry))
            [surfaces addObject:wrapper];
    }
    for(HGAEpisodeSurfaceState *state in previous)
        if(!state.view || ![surfaces containsObject:state.view])HGARestoreEpisodeSurface(state);
    if(!surfaces.count) {
        objc_setAssociatedObject(entry,&HGAEpisodeSurfacesKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        return;
    }
    NSMutableArray<HGAEpisodeSurfaceState *> *current=[NSMutableArray array];
    for(UIView *view in surfaces) {
        HGAEpisodeSurfaceState *state=nil;
        for(HGAEpisodeSurfaceState *candidate in previous)if(candidate.view==view){state=candidate;break;}
        if(!state){state=[HGAEpisodeSurfaceState new];state.view=view;state.owner=entry;}
        if(view==content && inset && CGAffineTransformIsIdentity(content.transform)) {
            // The host can reapply a 440pt-wide content frame under a 297pt
            // entry. Size its native layout (including the trailing arrow)
            // against the same width as the glass and keep the 44pt hit target.
            CGRect frame=content.frame;
            CGFloat width=CGRectGetWidth(frame),target=CGRectGetWidth(entry.bounds);
            if(fabs(CGRectGetMinX(frame)-CGRectGetMinX(entry.bounds))<0.5 && fabs(width-target)>0.01) {
                if(!state.resizedContent || fabs(width-state.appliedWidth)>0.01)state.sourceWidth=width;
                state.resizedContent=YES;state.appliedWidth=target;
                frame.size.width=target;content.frame=frame;
            }
        } else if(state.resizedContent)HGARestoreEpisodeContentWidth(state);
        HGAApplyEpisodeSurface(state,radius,view!=entry,![shades containsObject:view]);
        if(view==entry.superview)
            objc_setAssociatedObject(view,&HGAEpisodeWrapperKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        [current addObject:state];
    }
    objc_setAssociatedObject(entry,&HGAEpisodeSurfacesKey,current,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static char HGAEpisodeDiagKey;
static void HGALogEpisodeGlassState(UIView *view,HGAAppearanceMaterial *glass,NSString *reason) {
    static _Atomic uint64_t mountedSample, detachedSample;
    if(!view || !HGEnhancedDiagnostics() ||
       !HGDiagnosticSample(view.window ? &mountedSample : &detachedSample))return;
    NSString *effectClass=glass.effect ? NSStringFromClass(glass.effect.class) : @"none";
    NSString *materialId=glass ? [NSString stringWithFormat:@"%p",glass] : @"none";
    NSString *sig=[NSString stringWithFormat:@"%@|%@|%@|%d|%d",reason ?: @"",effectClass,materialId,view.hidden,view.window!=nil];
    NSString *prev=objc_getAssociatedObject(view,&HGAEpisodeDiagKey);
    if([prev isEqual:sig])return;
    objc_setAssociatedObject(view,&HGAEpisodeDiagKey,sig,OBJC_ASSOCIATION_COPY_NONATOMIC);
    HGLog(@"appearance.episode-glass",@{
        @"viewClass":NSStringFromClass(view.class),
        @"superviewClass":view.superview ? NSStringFromClass(view.superview.class) : @"none",
        @"reason":reason ?: @"",
        @"effectClass":effectClass,
        @"materialId":materialId,
        @"materialSignature":glass.materialSignature ?: @"",
        @"hidden":@(view.hidden),
        @"hasWindow":@(view.window!=nil),
        @"bounds":NSStringFromCGRect(view.bounds)
    });
}
static void HGAEpisodeReconcileWrapper(UIView *wrapper) {
    HGAEpisodeWrapperChanged(wrapper);
    if(!wrapper.window || wrapper.subviews.count!=1)return;
    UIView *entry=wrapper.subviews.firstObject;
    if([HGARole(entry) isEqual:@"episodes"])HGAppearanceProcessView(entry);
}
static void HGAEpisodeWrapperWillMove(UIView *wrapper) {
    if(wrapper.subviews.count!=1)return;
    UIView *entry=wrapper.subviews.firstObject;
    if(!objc_getAssociatedObject(entry,&HGAEpisodeInsetKey))return;
    HGAApplyEpisodeCorners(entry,NO,0);
    HGARemoveGlass(entry);
    HGALogEpisodeGlassState(entry,nil,@"wrapper-reparent");
    [entry setNeedsLayout];
}
