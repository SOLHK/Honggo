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
    if (params && [objc_getAssociatedObject(params,&HGAPreviewDifferentTargetKey) boolValue]) return NO;
    if (HGAppearanceFlag(@"player.homePreviewRepair")) {
        NSString *requestedVid=HGReadObjectGetter(params,"vid");
        NSString *currentVid=HGReadObjectGetter(HGReadObjectGetter(HGReadObjectGetter(currentVideoDataModel,"shortVideoModel"),"videoData"),"vid");
        if (requestedVid.length && currentVid.length && ![requestedVid isEqual:currentVid]) return NO;
    }
    return HGAOriginalShouldReuseSeriesPlaceholder ? HGAOriginalShouldReuseSeriesPlaceholder(component,cmd,params,currentVideoDataModel) : NO;
}

static void HGAPrepareSeries(id manager,SEL cmd,id context,id<HGAPreviewOpenParams> params,NSInteger feedType) {
    BOOL relevant=[params isKindOfClass:objc_lookUpClass("FQVShortVideoOpenParams")] &&
        [[params fromAreaModel] isKindOfClass:objc_lookUpClass("FQVShortVideoAreaModel")] &&
        [params fromAreaModel].area==11 && ![params episodeIndexNumber] && [params quaPlayFrom]!=901;
    id model=relevant ? HGReadObjectGetter(context,"currentPlayModel") : nil;
    HGAOriginalPrepareSeries(manager,cmd,context,params,feedType);
    if (relevant) {
        NSString *result=HGARepairPreviewTarget(model,context,params);
        HGLog(@"playback.preview-entry",@{@"reason":result});
    }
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
static BOOL (*HGAOriginalCollectTaskRemind)(id,SEL);
static void (*HGAOriginalExitRetentionDidMove)(id,SEL);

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
@property(nonatomic) NSUInteger mutationCount;
@end
@implementation HGAEpisodeLayoutBurstState @end
static char HGAEpisodeLayoutBurstKey;
static void HGAEpisodeResetLayoutBurst(UIView *entry) {
    if(!entry)return;
    objc_setAssociatedObject(entry,&HGAEpisodeLayoutBurstKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static BOOL HGAEpisodeAllowLayoutMutation(UIView *entry,CGFloat targetWidth) {
    if(!entry)return NO;
    HGAEpisodeLayoutBurstState *burst=objc_getAssociatedObject(entry,&HGAEpisodeLayoutBurstKey);
    CFTimeInterval now=CACurrentMediaTime();
    if(!burst) {
        burst=[HGAEpisodeLayoutBurstState new];
        burst.windowStart=now;
        burst.lastTargetWidth=targetWidth;
        objc_setAssociatedObject(entry,&HGAEpisodeLayoutBurstKey,burst,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    if(now-burst.windowStart>0.15 || fabs(burst.lastTargetWidth-targetWidth)>0.5) {
        burst.windowStart=now;
        burst.lastTargetWidth=targetWidth;
        burst.mutationCount=0;
    }
    if(burst.mutationCount>=16)return NO;
    burst.mutationCount++;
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
        if(HGALayoutReceiver!=entry)[entry setNeedsLayout];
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
@end
@implementation HGAEpisodeForegroundState @end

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
    if(!view)return;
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
    if(state.ownsFrame && CGRectEqualToRect(view.frame,state.appliedFrame))
        view.frame=state.sourceFrame;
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
                if(!value)[measure addAttribute:NSFontAttributeName value:fallbackFont range:range];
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

static NSUInteger HGAEpisodeFittingPrefixLength(UIView *label,NSAttributedString *rich,NSString *plain,CGFloat maxWidth) {
    NSString *full=rich.length ? rich.string : plain;
    if(!full.length || maxWidth<=1.0)return 0;
    if(HGAEpisodeSingleLineWidth(label,rich,plain)<=maxWidth+0.25)return full.length;
    NSUInteger cursor=full.length;
    while(cursor>0) {
        NSRange seq=[full rangeOfComposedCharacterSequenceAtIndex:cursor-1];
        cursor=seq.location;
        while(cursor>0) {
            unichar tail=[full characterAtIndex:cursor-1];
            if(tail==' ' || tail==0x00A0 || tail==0x3000 || tail==0x00B7 || tail==0x2022 ||
               tail==0x3001 || tail==':' || tail==0xFF1A || tail=='-' || tail=='|')cursor--;
            else break;
        }
        if(!cursor)break;
        NSAttributedString *subRich=rich.length ? [rich attributedSubstringFromRange:NSMakeRange(0,cursor)] : nil;
        NSString *subPlain=rich.length ? nil : [full substringToIndex:cursor];
        if(HGAEpisodeSingleLineWidth(label,subRich,subPlain)<=maxWidth-0.5)return cursor;
    }
    return 0;
}

static UIStackView *HGAEpisodeTopStackContainer(UIView *view,UIView *entry) {
    UIStackView *topStack=nil;
    for(UIView *p=view.superview;p && p!=entry;p=p.superview) {
        if([p isKindOfClass:UIStackView.class])topStack=(UIStackView *)p;
    }
    return topStack;
}

static CGRect HGAEpisodeItemInkRect(UIView *v,CGRect baseFrame,UIView *entry,CGRect glassFrame,NSMapTable<UIView *,HGAEpisodeForegroundState *> *byView) {
    CGFloat shiftX=0;
    for(UIView *node=v;node && node!=entry;node=node.superview) {
        HGAEpisodeForegroundState *ns=[byView objectForKey:node];
        if(ns.ownsShift)shiftX+=node.transform.tx;
    }
    CGRect localRect=baseFrame;
    if([v isKindOfClass:UILabel.class]) {
        UILabel *lbl=(UILabel *)v;
        CGRect bounds=(CGRect){CGPointZero,baseFrame.size};
        CGRect tr=[lbl textRectForBounds:bounds limitedToNumberOfLines:1];
        if(CGRectIsEmpty(tr))tr=bounds;
        CGFloat inkW=MIN(CGRectGetWidth(tr),HGAEpisodeSingleLineWidth(lbl,lbl.attributedText,lbl.text));
        CGFloat inkX=tr.origin.x;
        if(inkW>0 && inkW<CGRectGetWidth(tr)-0.5) {
            if(lbl.textAlignment==NSTextAlignmentRight)inkX=CGRectGetMaxX(tr)-inkW;
            else if(lbl.textAlignment==NSTextAlignmentCenter)inkX=CGRectGetMidX(tr)-inkW*0.5;
        }
        localRect=CGRectMake(baseFrame.origin.x+inkX,baseFrame.origin.y+tr.origin.y,
            inkW>0?inkW:tr.size.width,tr.size.height);
    } else if(HGAEpisodeIsTextNode(v)) {
        CGFloat inkW=HGAEpisodeSingleLineWidth(v,HGAEpisodeNodeRichText(v),HGAEpisodeNodeText(v));
        if(inkW>0 && inkW<baseFrame.size.width)localRect.size.width=inkW;
    }
    CGRect inEntry=v.superview ? [v.superview convertRect:localRect toView:entry] : localRect;
    return CGRectOffset(inEntry,-glassFrame.origin.x-shiftX,-glassFrame.origin.y);
}

static BOOL HGAEpisodeStackContainsText(UIView *stack) {
    for(UIView *desc in HGADescendants(stack,24)) {
        if(desc==stack)continue;
        if(HGAEpisodeIsTextNode(desc))return YES;
    }
    return NO;
}

static NSString *HGAEpisodeLabelFastKey(CGRect glassFrame,NSArray<HGAEpisodeForegroundState *> *previous) {
    NSMutableString *sig=[NSMutableString stringWithFormat:@"%.1f,%.1f,%.1f,%.1f|%lu",
        glassFrame.origin.x,glassFrame.origin.y,glassFrame.size.width,glassFrame.size.height,(unsigned long)previous.count];
    for(HGAEpisodeForegroundState *s in previous) {
        UIView *v=s.view;
        if(!v)return nil;
        if(s.ownsFrame && !CGRectEqualToRect(v.frame,s.appliedFrame))return nil;
        if(s.ownsHidden && !v.hidden)return nil;
        if(s.ownsMask && v.layer.mask!=s.clipMask)return nil;
        if(s.ownsShift && fabs(v.transform.tx-s.appliedShiftX)>0.25)return nil;
        if(HGAEpisodeIsTextNode(v)) {
            NSString *cur=HGAEpisodeNodeRichText(v).string ?: HGAEpisodeNodeText(v) ?: @"";
            if(s.ownsRichText && ![HGAEpisodeNodeRichText(v) isEqual:s.appliedRichText])return nil;
            if(s.ownsText && ![cur isEqualToString:s.appliedText ?: @""])return nil;
            [sig appendFormat:@"|t:%@:%d:%.0f:%.1f",cur,(int)v.hidden,v.frame.size.width,s.ownsShift?s.appliedShiftX:0.0];
        } else {
            [sig appendFormat:@"|v:%d:%.0f,%.0f:%.1f",(int)v.hidden,v.frame.origin.x,v.frame.size.width,s.ownsShift?s.appliedShiftX:0.0];
        }
    }
    return sig;
}

static void HGAApplyEpisodeLabels(UIView *entry,CGRect glassFrame,BOOL enabled) {
    if(!enabled || !entry.window || CGRectIsEmpty(glassFrame)) {
        HGARestoreEpisodeLabels(entry);
        return;
    }
    // Guard against transient pre-layout / collapsing widths that would hide primary text.
    if(CGRectGetWidth(glassFrame)<80.0 || CGRectGetHeight(glassFrame)<12.0)return;
    NSArray<HGAEpisodeForegroundState *> *previous=objc_getAssociatedObject(entry,&HGAEpisodeLabelsKey);
    if(previous.count) {
        NSString *cached=objc_getAssociatedObject(entry,&HGAEpisodeLabelsCacheKey);
        NSString *fast=HGAEpisodeLabelFastKey(glassFrame,previous);
        if(cached && fast && [cached isEqualToString:fast])return;
    }
    NSMapTable<UIView *,HGAEpisodeForegroundState *> *byView=[NSMapTable weakToStrongObjectsMapTable];
    for(HGAEpisodeForegroundState *s in previous) {
        if(!s.view)continue;
        // Temporarily clear prior centering shift, mask and frame-based stack cap so measurements use native positions.
        // Never call synchronous layoutIfNeeded here: doing so inside layoutSubviews can spin AutoLayout at 100% CPU.
        if(s.ownsShift){HGARestoreGeometry(s.view);s.ownsShift=NO;s.appliedShiftX=0;}
        if(s.ownsMask && s.view.layer.mask==s.clipMask){s.view.layer.mask=s.sourceMask;s.ownsMask=NO;}
        if([s.view isKindOfClass:UIStackView.class] && s.ownsFrame && CGRectEqualToRect(s.view.frame,s.appliedFrame)) {
            s.view.frame=s.sourceFrame;s.ownsFrame=NO;
        }
        [byView setObject:s forKey:s.view];
    }

    NSMutableArray<UIView *> *inlineItems=[NSMutableArray array];
    NSMutableArray<UIImageView *> *candidateIcons=[NSMutableArray array];
    NSMutableArray<UIStackView *> *stacks=[NSMutableArray array];
    CGFloat glassW=CGRectGetWidth(glassFrame);
    CGFloat maxLabelMaxX=0;
    for(UIView *node in HGADescendants(entry,96)) {
        if(node==entry || !CGAffineTransformIsIdentity(node.transform))continue;
        HGAEpisodeForegroundState *old=[byView objectForKey:node];
        BOOL wasHidden=old && old.ownsHidden ? old.sourceHidden : node.hidden;
        if(wasHidden || node.alpha<0.01)continue;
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
    if(!inlineItems.count) {
        HGARestoreEpisodeLabels(entry);
        return;
    }

    UIImageView *trailingIcon=nil;
    for(UIImageView *icon in candidateIcons) {
        HGAEpisodeForegroundState *old=[byView objectForKey:icon];
        CGRect baseFrame=(old && old.ownsFrame && CGRectEqualToRect(icon.frame,old.appliedFrame)) ? old.sourceFrame : icon.frame;
        CGRect inGlass=CGRectOffset([icon.superview convertRect:baseFrame toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
        if(CGRectGetWidth(inGlass)<=18 && CGRectGetMaxX(inGlass)<=glassW-6 &&
           CGRectGetMinX(inGlass)>glassW*0.78 && CGRectGetMinX(inGlass)>=maxLabelMaxX-2.0) {
            trailingIcon=icon;
        } else if(CGRectGetMinX(inGlass)<glassW-12.0) {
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

    CGFloat firstMinX=CGFLOAT_MAX;
    for(UIView *item in inlineItems) {
        HGAEpisodeForegroundState *old=[byView objectForKey:item];
        CGRect base=(old && old.ownsFrame && CGRectEqualToRect(item.frame,old.appliedFrame)) ? old.sourceFrame : item.frame;
        CGRect r=CGRectOffset([item.superview convertRect:base toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
        firstMinX=MIN(firstMinX,CGRectGetMinX(r));
    }
    CGFloat padLeft=isfinite(firstMinX) ? MIN(25.0,MAX(14.0,firstMinX)) : 16.0;
    CGFloat rightLimit=glassW-padLeft;
    if(trailingIcon) {
        HGAEpisodeForegroundState *old=[byView objectForKey:trailingIcon];
        CGRect base=(old && old.ownsFrame && CGRectEqualToRect(trailingIcon.frame,old.appliedFrame)) ? old.sourceFrame : trailingIcon.frame;
        CGRect tr=CGRectOffset([trailingIcon.superview convertRect:base toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
        rightLimit=MIN(rightLimit,CGRectGetMinX(tr)-6.0);
    }

    // Check whether the host's native inline layout already fits inside the
    // capsule without icon/label overlap or label text truncation. When native
    // layout is clean (e.g. centered "观看完整短剧 [▶] 全20集" inside 396pt),
    // leave every native frame untouched so AutoLayout-managed icons never collide.
    BOOL anyNativeOverlapOrOverflow=NO;
    BOOL hasNativeSplitGap=NO;
    CGFloat prevNativeMaxX=-CGFLOAT_MAX;
    CGFloat prevNativeInkMaxX=-CGFLOAT_MAX;
    for(UIView *item in inlineItems) {
        HGAEpisodeForegroundState *old=[byView objectForKey:item];
        CGRect base=(old && old.ownsFrame && CGRectEqualToRect(item.frame,old.appliedFrame)) ? old.sourceFrame : item.frame;
        CGRect inGlass=CGRectOffset([item.superview convertRect:base toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
        CGRect inkGlass=HGAEpisodeItemInkRect(item,base,entry,glassFrame,byView);
        if(!trailingIcon && prevNativeInkMaxX>-1e9 && CGRectGetMinX(inkGlass)-prevNativeInkMaxX>24.0) {
            hasNativeSplitGap=YES;
            anyNativeOverlapOrOverflow=YES;
        }
        if(CGRectGetMinX(inGlass)<11.5 || CGRectGetMaxX(inGlass)>rightLimit+0.5 ||
           CGRectGetMinX(inGlass)<prevNativeMaxX-0.5) {
            anyNativeOverlapOrOverflow=YES;
        }
        if(!anyNativeOverlapOrOverflow && HGAEpisodeIsTextNode(item)) {
            NSAttributedString *curRich=HGAEpisodeNodeRichText(item);
            NSString *curText=HGAEpisodeNodeText(item);
            BOOL matchesRich=old && old.ownsRichText && [curRich isEqual:old.appliedRichText];
            BOOL matchesPlain=old && old.ownsText && [curText isEqualToString:old.appliedText ?: @""];
            NSAttributedString *baseRich=(matchesRich || matchesPlain) ? old.sourceRichText : curRich;
            NSString *baseText=(matchesRich || matchesPlain) ? old.sourceText : curText;
            CGFloat fullW=HGAEpisodeSingleLineWidth(item,baseRich,baseText);
            if(fullW>CGRectGetWidth(inGlass)+1.5 || CGRectGetMinX(inGlass)+fullW>rightLimit+0.5) {
                anyNativeOverlapOrOverflow=YES;
            }
        }
        prevNativeMaxX=CGRectGetMaxX(inGlass);
        prevNativeInkMaxX=CGRectGetMaxX(inkGlass);
    }
    if(!anyNativeOverlapOrOverflow) {
        HGARestoreEpisodeLabels(entry);
        return;
    }

    NSMutableArray<HGAEpisodeForegroundState *> *active=[NSMutableArray array];
    NSMutableArray<HGAEpisodeForegroundState *> *visibleStates=[NSMutableArray array];
    CGFloat cursorX=padLeft;
    BOOL needsAdjustment=hasNativeSplitGap;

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
        if(CGRectGetMinX(inGlass)>=glassW-4.0 && CGRectGetWidth(inGlass)<=36.0 && !HGAEpisodeStackContainsText(stack)) {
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
                CGFloat cappedW=rightLimit-CGRectGetMinX(inGlass);
                if(stack.translatesAutoresizingMaskIntoConstraints && !hasNativeSplitGap && cappedW>=24.0) {
                    CGRect capped=inGlass;
                    capped.size.width=cappedW;
                    CGRect targetInEntry=CGRectOffset(capped,glassFrame.origin.x,glassFrame.origin.y);
                    CGRect targetFrame=[stack.superview convertRect:targetInEntry fromView:entry];
                    s.appliedFrame=targetFrame;s.ownsFrame=YES;
                    if(!CGRectEqualToRect(stack.frame,targetFrame))stack.frame=targetFrame;
                }
                [byView setObject:s forKey:stack];
                [active addObject:s];
            }
        }
    }

    BOOL hasVisibleText=NO;
    for(NSUInteger idx=0;idx<inlineItems.count;idx++) {
        UIView *item=inlineItems[idx];
        BOOL inStack=[item.superview isKindOfClass:UIStackView.class];
        BOOL nextIsIcon=(idx+1<inlineItems.count) && [inlineItems[idx+1] isKindOfClass:UIImageView.class];
        if([item isKindOfClass:UIImageView.class]) {
            UIImageView *icon=(UIImageView *)item;
            HGAEpisodeForegroundState *s=[byView objectForKey:icon] ?: [HGAEpisodeForegroundState new];
            if(!s.ownsFrame || !CGRectEqualToRect(icon.frame,s.appliedFrame))s.sourceFrame=icon.frame;
            if(!s.ownsHidden || !icon.hidden)s.sourceHidden=icon.hidden;
            s.view=icon;
            CGRect inGlass=CGRectOffset([icon.superview convertRect:s.sourceFrame toView:entry],-glassFrame.origin.x,-glassFrame.origin.y);
            if(CGRectGetMinX(inGlass)<cursorX-0.25) {
                inGlass.origin.x=cursorX;
                needsAdjustment=YES;
            }
            if(CGRectGetMaxX(inGlass)>rightLimit+0.5) {
                if(s.ownsFrame && CGRectEqualToRect(icon.frame,s.appliedFrame))icon.frame=s.sourceFrame;
                s.ownsFrame=NO;s.ownsHidden=YES;
                if(!icon.hidden)icon.hidden=YES;
                needsAdjustment=YES;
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
        if(CGRectGetMinX(inGlass)<cursorX-0.25) {
            inGlass.origin.x=cursorX;
            needsAdjustment=YES;
        }
        CGFloat effectiveX=(hasNativeSplitGap && CGRectGetMinX(inGlass)>cursorX+24.0) ? cursorX : CGRectGetMinX(inGlass);
        CGFloat availW=rightLimit-effectiveX;
        NSUInteger fitLen=HGAEpisodeFittingPrefixLength(lbl,baseRich,baseText,availW);
        // Never leave a multi-character trailing tag chopped to a single dangling
        // character at the right border (e.g. "· 全80集" -> "· 全"), and never hide
        // the primary text label (would leave an empty blank capsule).
        if(hasVisibleText && full.length>=3 && fitLen==1)fitLen=0;
        if((fitLen==0 || availW<12.0) && hasVisibleText) {
            if(s.ownsRichText && [curRich isEqual:s.appliedRichText])HGAEpisodeSetNodeRichText(lbl,s.sourceRichText);
            if(s.ownsText && [curText isEqualToString:s.appliedText ?: @""])HGAEpisodeSetNodeText(lbl,s.sourceText);
            if(s.ownsBreakMode && curBreak==s.appliedBreakMode)HGAEpisodeSetBreakMode(lbl,s.sourceBreakMode);
            if(s.ownsFrame && CGRectEqualToRect(lbl.frame,s.appliedFrame))lbl.frame=s.sourceFrame;
            s.ownsRichText=NO;s.ownsText=NO;s.ownsBreakMode=NO;s.ownsFrame=NO;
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
            needsAdjustment=YES;
            [active addObject:s];
            continue;
        }
        if(!hasVisibleText && (fitLen==0 || availW<12.0)) {
            // Primary text cannot fit in current transient geometry; keep native text visible.
            HGARestoreEpisodeLabels(entry);
            return;
        }
        hasVisibleText=YES;
        if(s.ownsHidden && lbl.hidden)lbl.hidden=s.sourceHidden;
        s.ownsHidden=NO;

        BOOL trimmed=(fitLen<full.length);
        if(trimmed)needsAdjustment=YES;
        if(baseRich.length) {
            NSAttributedString *clipped=HGAClippedEpisodeRichText(baseRich,fitLen);
            if(clipped && (trimmed || ![baseRich isEqual:clipped])) {
                s.appliedRichText=clipped;s.ownsRichText=YES;s.ownsText=NO;
                if(![curRich isEqual:clipped])HGAEpisodeSetNodeRichText(lbl,clipped);
            } else if(s.ownsRichText) {
                if([curRich isEqual:s.appliedRichText])HGAEpisodeSetNodeRichText(lbl,baseRich);
                s.ownsRichText=NO;s.appliedRichText=nil;
            }
            CGFloat measuredW=HGAEpisodeSingleLineWidth(lbl,s.ownsRichText ? s.appliedRichText : baseRich,nil);
            inGlass.size.width=MIN(availW,MAX(1.0,measuredW+2.0));
        } else {
            NSString *clippedText=trimmed ? [full substringToIndex:fitLen] : full;
            if(trimmed) {
                s.appliedText=clippedText;s.ownsText=YES;s.ownsRichText=NO;
                if(![curText isEqualToString:clippedText])HGAEpisodeSetNodeText(lbl,clippedText);
            } else if(s.ownsText) {
                if([curText isEqualToString:s.appliedText ?: @""])HGAEpisodeSetNodeText(lbl,baseText);
                s.ownsText=NO;s.appliedText=nil;
            }
            CGFloat measuredW=HGAEpisodeSingleLineWidth(lbl,nil,clippedText);
            inGlass.size.width=MIN(availW,MAX(1.0,measuredW+2.0));
        }
        s.ownsBreakMode=YES;
        s.appliedBreakMode=NSLineBreakByClipping;
        if(curBreak!=NSLineBreakByClipping)HGAEpisodeSetBreakMode(lbl,NSLineBreakByClipping);

        if(!inStack) {
            CGRect targetInEntry=CGRectOffset(inGlass,glassFrame.origin.x,glassFrame.origin.y);
            CGRect targetFrame=[lbl.superview convertRect:targetInEntry fromView:entry];
            s.appliedFrame=targetFrame;s.ownsFrame=YES;
            if(!CGRectEqualToRect(lbl.frame,targetFrame))lbl.frame=targetFrame;
        }
        cursorX=CGRectGetMaxX(inGlass)+(nextIsIcon ? 6.0 : 2.0);
        [byView setObject:s forKey:lbl];
        [active addObject:s];
        [visibleStates addObject:s];
    }

    if(!hasVisibleText || !visibleStates.count) {
        HGARestoreEpisodeLabels(entry);
        return;
    }

    // Center the visible [icon + whole-character labels] group horizontally inside
    // the capsule so left and right empty margins match identically. Also collapse
    // abnormal icon-to-text split gaps (>24pt) produced when the host stretches a
    // short "观看完整短剧 · 全N集" row across a wide container.
    if(!trailingIcon && visibleStates.count) {
        CGFloat minInk=CGFLOAT_MAX,maxInk=0;
        BOOL usesStacks=NO;
        BOOL hasSplitGap=NO;
        NSMutableArray<NSValue *> *inkRects=[NSMutableArray arrayWithCapacity:visibleStates.count];
        CGFloat prevInkMax=-CGFLOAT_MAX;
        for(HGAEpisodeForegroundState *s in visibleStates) {
            UIView *v=s.view;
            if(HGAEpisodeTopStackContainer(v,entry))usesStacks=YES;
            CGRect base=(hasNativeSplitGap && s.ownsFrame && CGRectEqualToRect(v.frame,s.appliedFrame)) ? s.sourceFrame : v.frame;
            CGRect r=HGAEpisodeItemInkRect(v,base,entry,glassFrame,byView);
            [inkRects addObject:[NSValue valueWithCGRect:r]];
            if(prevInkMax>-1e9 && CGRectGetMinX(r)-prevInkMax>24.0)hasSplitGap=YES;
            prevInkMax=CGRectGetMaxX(r);
            minInk=MIN(minInk,CGRectGetMinX(r));
            maxInk=MAX(maxInk,CGRectGetMaxX(r));
        }
        if(isfinite(minInk) && maxInk>minInk) {
            CGFloat finalLeftPad=padLeft;
            CGFloat finalRightInk=maxInk;
            if(hasSplitGap && visibleStates.count>=2) {
                CGFloat totalW=0;
                for(NSUInteger i=0;i<visibleStates.count;i++) {
                    totalW+=CGRectGetWidth(inkRects[i].CGRectValue);
                    if(i+1<visibleStates.count) {
                        BOOL gapForIcon=[visibleStates[i].view isKindOfClass:UIImageView.class] ||
                            [visibleStates[i+1].view isKindOfClass:UIImageView.class];
                        totalW+=(gapForIcon ? 6.0 : 2.0);
                    }
                }
                CGFloat destX=MAX(12.0,(glassW-totalW)*0.5);
                finalLeftPad=destX;
                finalRightInk=destX+totalW;
                NSMapTable<UIView *,NSNumber *> *containerShifts=[NSMapTable strongToStrongObjectsMapTable];
                for(NSUInteger i=0;i<visibleStates.count;i++) {
                    HGAEpisodeForegroundState *s=visibleStates[i];
                    UIView *v=s.view;
                    CGRect r=inkRects[i].CGRectValue;
                    CGFloat delta=destX-CGRectGetMinX(r);
                    BOOL gapForIcon=[v isKindOfClass:UIImageView.class] ||
                        (i+1<visibleStates.count && [visibleStates[i+1].view isKindOfClass:UIImageView.class]);
                    destX+=CGRectGetWidth(r)+(i+1<visibleStates.count ? (gapForIcon ? 6.0 : 2.0) : 0.0);
                    if(usesStacks) {
                        UIView *topContainer=HGAEpisodeTopStackContainer(v,entry);
                        NSNumber *parentShift=topContainer ? [containerShifts objectForKey:topContainer] : nil;
                        UIView *target=(topContainer && !parentShift) ? topContainer : v;
                        CGFloat appliedDelta=parentShift ? (delta-parentShift.doubleValue) : delta;
                        if(target==topContainer)[containerShifts setObject:@(appliedDelta) forKey:topContainer];
                        if(fabs(appliedDelta)>0.25) {
                            HGAEpisodeForegroundState *ts=[byView objectForKey:target] ?: [HGAEpisodeForegroundState new];
                            ts.view=target;
                            HGASetGeometry(target,appliedDelta,0,1);
                            ts.ownsShift=YES;
                            ts.appliedShiftX=appliedDelta;
                            [byView setObject:ts forKey:target];
                            if(![active containsObject:ts])[active addObject:ts];
                        }
                    } else {
                        CGRect base=(s.ownsFrame && CGRectEqualToRect(v.frame,s.appliedFrame)) ? s.sourceFrame : v.frame;
                        CGRect inEntry=[v.superview convertRect:base toView:entry];
                        inEntry.origin.x+=delta;
                        CGRect shifted=[v.superview convertRect:inEntry fromView:entry];
                        s.appliedFrame=shifted;s.ownsFrame=YES;
                        if(!CGRectEqualToRect(v.frame,shifted))v.frame=shifted;
                    }
                }
            } else {
                // Tighten any frame-capped text UIStackView to the trimmed visible ink so
                // symmetric horizontal centering never pushes its clipped bounds past rightLimit.
                if(usesStacks) {
                    for(UIStackView *stack in stacks) {
                        HGAEpisodeForegroundState *ss=[byView objectForKey:stack];
                        if(!ss || !ss.ownsClips || !ss.ownsFrame || !stack.translatesAutoresizingMaskIntoConstraints)continue;
                        CGRect sInGlass=CGRectOffset([stack.superview convertRect:stack.frame toView:entry],
                            -glassFrame.origin.x,-glassFrame.origin.y);
                        CGFloat tightW=MAX(0,MIN(CGRectGetWidth(sInGlass),maxInk-CGRectGetMinX(sInGlass)+2.0));
                        if(tightW>=24.0 && tightW<CGRectGetWidth(sInGlass)-0.5) {
                            CGRect tightened=sInGlass;tightened.size.width=tightW;
                            CGRect targetInEntry=CGRectOffset(tightened,glassFrame.origin.x,glassFrame.origin.y);
                            CGRect targetFrame=[stack.superview convertRect:targetInEntry fromView:entry];
                            ss.appliedFrame=targetFrame;
                            if(!CGRectEqualToRect(stack.frame,targetFrame))stack.frame=targetFrame;
                        }
                    }
                }
                CGFloat rightPad=glassW-maxInk;
                CGFloat shift=(rightPad-minInk)*0.5;
                CGFloat appliedShift=0;
                if(fabs(shift)>0.25 && (needsAdjustment || minInk<11.0 || rightPad<11.0 || fabs(rightPad-minInk)>3.0) &&
                   minInk+shift>=8.0 && glassW-(maxInk+shift)>=8.0) {
                    appliedShift=shift;
                    if(usesStacks) {
                        NSMutableSet<UIView *> *shiftedTargets=[NSMutableSet set];
                        for(HGAEpisodeForegroundState *s in visibleStates) {
                            UIView *target=HGAEpisodeTopStackContainer(s.view,entry) ?: s.view;
                            if([shiftedTargets containsObject:target])continue;
                            [shiftedTargets addObject:target];
                            HGAEpisodeForegroundState *ts=[byView objectForKey:target] ?: [HGAEpisodeForegroundState new];
                            ts.view=target;
                            HGASetGeometry(target,shift,0,1);
                            ts.ownsShift=YES;
                            ts.appliedShiftX=shift;
                            [byView setObject:ts forKey:target];
                            if(![active containsObject:ts])[active addObject:ts];
                        }
                    } else {
                        for(HGAEpisodeForegroundState *s in visibleStates) {
                            UIView *v=s.view;
                            CGRect base=s.ownsFrame ? s.appliedFrame : s.sourceFrame;
                            CGRect inEntry=[v.superview convertRect:base toView:entry];
                            inEntry.origin.x+=shift;
                            CGRect shifted=[v.superview convertRect:inEntry fromView:entry];
                            s.appliedFrame=shifted;s.ownsFrame=YES;
                            if(!CGRectEqualToRect(v.frame,shifted))v.frame=shifted;
                        }
                    }
                }
                finalLeftPad=MAX(12.0,MIN(padLeft,minInk+appliedShift));
                finalRightInk=maxInk+appliedShift;
            }
            // Install a CoreAnimation clip mask on any overflowing text UIStackView so
            // AutoLayout stays completely untouched while zero ink renders past the margin.
            if(usesStacks) {
                CGFloat safeRightInEntry=glassFrame.origin.x+MIN(glassW-10.0,MAX(glassW-finalLeftPad,finalRightInk+2.0));
                CGFloat safeLeftInEntry=glassFrame.origin.x+MAX(4.0,MIN(finalLeftPad-2.0,10.0));
                for(UIStackView *stack in stacks) {
                    if(stack.hidden)continue;
                    HGAEpisodeForegroundState *ss=[byView objectForKey:stack];
                    if(!ss || !ss.ownsClips)continue;
                    CGRect allowedInEntry=CGRectMake(safeLeftInEntry,-16.0,
                        MAX(0,safeRightInEntry-safeLeftInEntry),CGRectGetHeight(entry.bounds)+32.0);
                    CGRect allowedInStack=[entry convertRect:allowedInEntry toView:stack];
                    if(CGRectGetWidth(allowedInStack)<=1.0 || CGRectGetHeight(allowedInStack)<=1.0)continue;
                    if(!ss.clipMask)ss.clipMask=[CAShapeLayer layer];
                    ss.clipMask.path=[UIBezierPath bezierPathWithRect:allowedInStack].CGPath;
                    if(stack.layer.mask!=ss.clipMask) {
                        ss.sourceMask=stack.layer.mask;
                        stack.layer.mask=ss.clipMask;
                    }
                    ss.ownsMask=YES;
                }
            }
        }
    }

    for(HGAEpisodeForegroundState *old in previous)
        if(![active containsObject:old])HGARestoreEpisodeForegroundItem(old);
    objc_setAssociatedObject(entry,&HGAEpisodeLabelsKey,active,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    NSString *fastKey=HGAEpisodeLabelFastKey(glassFrame,active);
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
