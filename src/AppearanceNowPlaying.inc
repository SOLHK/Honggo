// Only the host short-video publishers use this gate. Keep PiP, audio and
// other owners of the app's MediaPlayer center on their native paths.
static char HGALastEpisodeMediaKey,HGAHeldEpisodeMediaKey;
static BOOL HGAHideEpisodeMedia,HGAEpisodeForeground;
static void (*HGAOriginalEpisodeMedia)(id,SEL,id);
static void (*HGAOriginalShortVideoResign)(id,SEL,id);
static BOOL HGAEpisodeMediaSource(id player) {
    return [player isKindOfClass:objc_lookUpClass("FQVShortVideoListVCRemoteControlComponent")] ||
        [player isKindOfClass:objc_lookUpClass("FQVBackgroundPlayManager")];
}
static id HGASystemMediaCenter(void) {
    return HGReadObjectGetter(objc_lookUpClass("MPNowPlayingInfoCenter"),"defaultCenter");
}
static BOOL HGABackgroundEpisodePlaying(id player) {
    if(![player isKindOfClass:objc_lookUpClass("FQVBackgroundPlayManager")])return NO;
    SEL playing=sel_registerName("isPlaying");
    Method method=class_getInstanceMethod(object_getClass(player),playing);
    return method && !strcmp(method_getTypeEncoding(method),"B16@0:8") && ((BOOL(*)(id,SEL))objc_msgSend)(player,playing);
}
static BOOL HGAHoldEpisodePublication(id player) {
    return __atomic_load_n(&HGAHideEpisodeMedia,__ATOMIC_ACQUIRE) &&
        (__atomic_load_n(&HGAEpisodeForeground,__ATOMIC_ACQUIRE) || !HGABackgroundEpisodePlaying(player));
}
static void HGAWithdrawEpisodeMedia(id center,id player) {
    if(objc_getAssociatedObject(center,&HGAHeldEpisodeMediaKey))return;
    id media=HGASystemMediaCenter();
    NSDictionary *shown=HGReadObjectGetter(media,"nowPlayingInfo");
    NSDictionary *published=objc_getAssociatedObject(center,&HGALastEpisodeMediaKey);
    if(shown && ([shown isEqual:published] || [shown isEqual:HGReadObjectGetter(player,"nowPlayingInfo")])) {
        // Clear only the dictionary we own. Calling the host's nil setter
        // here would also stop its remote-control event registration.
        ((void(*)(id,SEL,id))objc_msgSend)(media,sel_registerName("setNowPlayingInfo:"),nil);
    }
    objc_setAssociatedObject(center,&HGAHeldEpisodeMediaKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    objc_setAssociatedObject(center,&HGALastEpisodeMediaKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static void HGASetEpisodeMedia(id center,SEL selector,id info) {
    @synchronized(center) {
        id player=HGReadObjectGetter(center,"playingPlayer");
        BOOL episode=HGAEpisodeMediaSource(player);
        if(info && episode && HGAHoldEpisodePublication(player)) {
            HGAWithdrawEpisodeMedia(center,player);
            return;
        }
        BOOL held=objc_getAssociatedObject(center,&HGAHeldEpisodeMediaKey)!=nil;
        objc_setAssociatedObject(center,&HGAHeldEpisodeMediaKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        objc_setAssociatedObject(center,&HGALastEpisodeMediaKey,
            episode && [info isKindOfClass:NSDictionary.class] ? [info copy] : nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        // A late resignation from a suppressed episode must not clear media
        // that another publisher installed after it.
        if(!info && held && (!player || episode) && HGReadObjectGetter(HGASystemMediaCenter(),"nowPlayingInfo"))return;
        HGAOriginalEpisodeMedia(center,selector,info);
    }
}
static void HGAUpdateEpisodeMedia(BOOL foreground) {
    if(!HGAOriginalEpisodeMedia)return;
    BOOL hide=HGAppearanceFlag(@"player.hideNowPlayingIsland");
    BOOL oldForeground=__atomic_exchange_n(&HGAEpisodeForeground,foreground,__ATOMIC_ACQ_REL);
    BOOL oldHide=__atomic_exchange_n(&HGAHideEpisodeMedia,hide,__ATOMIC_ACQ_REL);
    if(oldHide==hide && oldForeground==foreground)return;
    id center=HGReadObjectGetter(objc_lookUpClass("FQVNowPlayingInfoCenter"),"defaultCenter");
    @synchronized(center) {
        id player=HGReadObjectGetter(center,"playingPlayer");
        if(HGAEpisodeMediaSource(player) && HGAHoldEpisodePublication(player)) {
            HGAWithdrawEpisodeMedia(center,player);
        }else if(objc_getAssociatedObject(center,&HGAHeldEpisodeMediaKey) || (oldHide && !hide)) {
            objc_setAssociatedObject(center,&HGAHeldEpisodeMediaKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            if(HGAEpisodeMediaSource(player) && !HGReadObjectGetter(HGASystemMediaCenter(),"nowPlayingInfo"))
                ((void(*)(id,SEL))objc_msgSend)(center,sel_registerName("refreshNowPlayingInfo"));
        }
    }
}
// The 7.4.7 short-video observer starts either a media Island or a recent-video
// activity on resign. The host's targeted cleanup cancels pending operations
// and ends an active short-video card. Other activity owners use other paths.
static void HGAShortVideoResign(id service,SEL cmd,id note) {
    if(!HGAppearanceFlag(@"player.hideNowPlayingIsland")) {
        HGAOriginalShortVideoResign(service,cmd,note);
        return;
    }
    ((void(*)(id,SEL,BOOL))objc_msgSend)(service,sel_registerName("setPendingShortVideoResignRequest:"),NO);
    ((void(*)(id,SEL))objc_msgSend)(service,sel_registerName("resetMediaIslandLiveActivityPreparation"));
    ((void(*)(id,SEL))objc_msgSend)(service,sel_registerName("clearCurrentShortVideoLiveActivity"));
}
static void HGAInstallEpisodeMedia(void) {
    Class service=objc_lookUpClass("SSBookLiveActivityService");
    if(service && !HGAOriginalShortVideoResign) {
        Method pending=class_getInstanceMethod(service,sel_registerName("setPendingShortVideoResignRequest:"));
        Method reset=class_getInstanceMethod(service,sel_registerName("resetMediaIslandLiveActivityPreparation"));
        Method clear=class_getInstanceMethod(service,sel_registerName("clearCurrentShortVideoLiveActivity"));
        if(pending && reset && clear && !strcmp(method_getTypeEncoding(pending),"v20@0:8B16") &&
           !strcmp(method_getTypeEncoding(reset),"v16@0:8") && !strcmp(method_getTypeEncoding(clear),"v16@0:8"))
            HGAOriginalShortVideoResign=(void(*)(id,SEL,id))HGInstallVerifiedHook(service,
                sel_registerName("applicationWillResignActiveForShortVideo:"),"v24@0:8@16",(IMP)HGAShortVideoResign,@"appearance");
    }
    if(HGAOriginalEpisodeMedia)return;
    Class host=objc_lookUpClass("FQVNowPlayingInfoCenter"),media=objc_lookUpClass("MPNowPlayingInfoCenter");
    SEL setter=sel_registerName("setNowPlayingInfo:");
    Method write=class_getInstanceMethod(media,setter);
    Method refresh=class_getInstanceMethod(host,sel_registerName("refreshNowPlayingInfo"));
    if(!write || strcmp(method_getTypeEncoding(write),"v24@0:8@16") ||
        !refresh || strcmp(method_getTypeEncoding(refresh),"v16@0:8"))return;
    HGAOriginalEpisodeMedia=(void(*)(id,SEL,id))HGInstallVerifiedHook(host,setter,"v24@0:8@16",(IMP)HGASetEpisodeMedia,@"appearance");
    if(!HGAOriginalEpisodeMedia)return;
    __atomic_store_n(&HGAHideEpisodeMedia,HGAppearanceFlag(@"player.hideNowPlayingIsland"),__ATOMIC_RELEASE);
    __atomic_store_n(&HGAEpisodeForeground,
        NSThread.isMainThread ? (UIApplication.sharedApplication.applicationState!=UIApplicationStateBackground) : YES,
        __ATOMIC_RELEASE);
    for(NSString *name in @[UIApplicationWillEnterForegroundNotification,UIApplicationDidEnterBackgroundNotification]) {
        [NSNotificationCenter.defaultCenter addObserverForName:name object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) {
            HGAUpdateEpisodeMedia([note.name isEqual:UIApplicationWillEnterForegroundNotification]);
        }];
    }
}
