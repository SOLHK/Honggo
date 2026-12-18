// The list builds a fresh resolution item for preloading, initial playback and
// live history reconciliation. Only the first two ask the item for its final
// preload resolution. The live reconciliation reads forceResolutionTypeNumber.
static char HGAFeedResolutionLabelsKey;

static id HGAResolutionFailureLock(void) {
    static NSObject *lock;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ lock=[NSObject new]; });
    return lock;
}

static NSMutableDictionary<NSString *, NSMutableSet<NSNumber *> *> *HGAFailedResolutionsMap(void) {
    static NSMutableDictionary *map;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ map=[NSMutableDictionary dictionary]; });
    return map;
}

static NSMutableDictionary<NSString *, NSNumber *> *HGALastForcedResolutionMap(void) {
    static NSMutableDictionary *map;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ map=[NSMutableDictionary dictionary]; });
    return map;
}

static NSMutableArray<NSString *> *HGAResolutionKeyOrderList(void) {
    static NSMutableArray *order;
    static dispatch_once_t once;
    dispatch_once(&once, ^{ order=[NSMutableArray array]; });
    return order;
}

static void HGATouchResolutionKeyLocked(NSString *key) {
    if (!key.length) return;
    NSMutableArray<NSString *> *order=HGAResolutionKeyOrderList();
    [order removeObject:key];
    [order addObject:key];
    while (order.count>64) {
        NSString *evict=order.firstObject;
        [order removeObjectAtIndex:0];
        [HGAFailedResolutionsMap() removeObjectForKey:evict];
        [HGALastForcedResolutionMap() removeObjectForKey:evict];
    }
}

static NSString *HGAReadNonEmptyStringGetter(id object, const char *getter) {
    id value=HGReadObjectGetter(object, getter);
    return ([value isKindOfClass:NSString.class] && [(NSString *)value length]>0) ? (NSString *)value : nil;
}

static NSString *HGAResolutionModelKey(id model) {
    if (!model) return nil;
    static const char *const kIDGetters[]={"videoID","vid","videoId"};
    for (size_t i=0;i<sizeof(kIDGetters)/sizeof(kIDGetters[0]);i++) {
        NSString *vid=HGAReadNonEmptyStringGetter(model, kIDGetters[i]);
        if (vid) return [@"vid:" stringByAppendingString:vid];
    }
    id info=HGReadObjectGetter(model, "videoInfo");
    for (size_t i=0;i<sizeof(kIDGetters)/sizeof(kIDGetters[0]);i++) {
        NSString *vid=HGAReadNonEmptyStringGetter(info, kIDGetters[i]);
        if (vid) return [@"vid:" stringByAppendingString:vid];
    }
    return [NSString stringWithFormat:@"ptr:%p", (__bridge void *)model];
}

static NSString *HGAResolutionKeyFromPlayback(id player, id engine) {
    id model=HGReadObjectGetter(engine, "videoModel");
    if (!model) model=HGReadObjectGetter(player, "videoModel");
    if (!model) model=HGReadObjectGetter(HGReadObjectGetter(player, "resolutionItem"), "videoModel");
    if (model) return HGAResolutionModelKey(model);
    static const char *const kIDGetters[]={"videoID","vid","videoId"};
    id sources[]={engine, player, HGReadObjectGetter(player, "model"), HGReadObjectGetter(player, "videoInfo")};
    for (size_t s=0;s<sizeof(sources)/sizeof(sources[0]);s++) {
        if (!sources[s]) continue;
        for (size_t i=0;i<sizeof(kIDGetters)/sizeof(kIDGetters[0]);i++) {
            NSString *vid=HGAReadNonEmptyStringGetter(sources[s], kIDGetters[i]);
            if (vid) return [@"vid:" stringByAppendingString:vid];
        }
    }
    return nil;
}

static BOOL HGAReadUnsignedResolutionGetter(id object, NSUInteger *outResolution) {
    if (!object || !outResolution) return NO;
    Class cls=object_getClass(object);
    static const char *const kGetters[]={"currentResolution","currentResolutionType"};
    for (size_t i=0;i<sizeof(kGetters)/sizeof(kGetters[0]);i++) {
        SEL sel=sel_registerName(kGetters[i]);
        Method m=class_getInstanceMethod(cls, sel);
        const char *enc=m ? method_getTypeEncoding(m) : NULL;
        if (!enc) continue;
        if (strcmp(enc, "Q16@0:8")==0) {
            *outResolution=((NSUInteger(*)(id,SEL))objc_msgSend)(object, sel);
            return YES;
        }
        if (strcmp(enc, "q16@0:8")==0) {
            NSInteger value=((NSInteger(*)(id,SEL))objc_msgSend)(object, sel);
            if (value>=0) {
                *outResolution=(NSUInteger)value;
                return YES;
            }
        }
    }
    return NO;
}

static BOOL HGAModelSupportsPlayableResolution(id model, NSUInteger resolution) {
    if (!model) return NO;
    Class cls=object_getClass(model);
    SEL infoSel=sel_registerName("videoInfoForType:");
    Method infoMethod=class_getInstanceMethod(cls, infoSel);
    const char *enc=infoMethod ? method_getTypeEncoding(infoMethod) : NULL;
    if (!enc) return YES;
    id info=nil;
    if (strcmp(enc, "@24@0:8Q16")==0) {
        info=((id(*)(id,SEL,NSUInteger))objc_msgSend)(model, infoSel, resolution);
    } else if (strcmp(enc, "@24@0:8q16")==0) {
        info=((id(*)(id,SEL,NSInteger))objc_msgSend)(model, infoSel, (NSInteger)resolution);
    } else {
        return YES;
    }
    if (!info) return NO;

    Class infoClass=object_getClass(info);
    BOOL sawURLGetter=NO;
    static const char *const kURLStringGetters[]={"mainURLStr","backupURL1","backupURL2","backupURL3"};
    for (size_t i=0;i<sizeof(kURLStringGetters)/sizeof(kURLStringGetters[0]);i++) {
        SEL sel=sel_registerName(kURLStringGetters[i]);
        Method m=class_getInstanceMethod(infoClass, sel);
        const char *mEnc=m ? method_getTypeEncoding(m) : NULL;
        if (!mEnc || strcmp(mEnc, "@16@0:8")!=0) continue;
        sawURLGetter=YES;
        id value=((id(*)(id,SEL))objc_msgSend)(info, sel);
        if ([value isKindOfClass:NSString.class] && [(NSString *)value length]>0) return YES;
    }
    static const char *const kURLArrayGetters[]={"urlList","allURLs"};
    for (size_t i=0;i<sizeof(kURLArrayGetters)/sizeof(kURLArrayGetters[0]);i++) {
        SEL sel=sel_registerName(kURLArrayGetters[i]);
        Method m=class_getInstanceMethod(infoClass, sel);
        const char *mEnc=m ? method_getTypeEncoding(m) : NULL;
        if (!mEnc || strcmp(mEnc, "@16@0:8")!=0) continue;
        sawURLGetter=YES;
        id value=((id(*)(id,SEL))objc_msgSend)(info, sel);
        if ([value isKindOfClass:NSArray.class]) {
            for (id entry in (NSArray *)value) {
                if ([entry isKindOfClass:NSString.class] && [(NSString *)entry length]>0) return YES;
            }
        }
    }
    return !sawURLGetter;
}

void HGARecordPlaybackResolutionFailure(id player, id engine, id error) {
    NSString *key=HGAResolutionKeyFromPlayback(player, engine);
    if (!key.length) return;
    NSUInteger activeRes=0;
    BOOL hasActive=HGAReadUnsignedResolutionGetter(engine, &activeRes) ||
        HGAReadUnsignedResolutionGetter(player, &activeRes);
    NSNumber *recorded=nil;
    @synchronized(HGAResolutionFailureLock()) {
        NSMutableSet<NSNumber *> *failed=HGAFailedResolutionsMap()[key];
        if (!failed) {
            failed=[NSMutableSet set];
            HGAFailedResolutionsMap()[key]=failed;
        }
        NSNumber *lastForced=HGALastForcedResolutionMap()[key];
        if (hasActive) {
            [failed addObject:@(activeRes)];
            recorded=@(activeRes);
        }
        // When a forced resolution fails before currentResolution updates (or
        // matches the reported resolution), always back off that forced choice.
        if (lastForced) {
            [failed addObject:lastForced];
            if (!recorded) recorded=lastForced;
        }
        HGATouchResolutionKeyLocked(key);
    }
    if (recorded && HGEnhancedDiagnostics()) {
        NSError *err=[error isKindOfClass:NSError.class] ? (NSError *)error : nil;
        HGLog(@"playback.resolution-failure", @{
            @"resolution": recorded,
            @"code": @(err ? err.code : 0),
        });
    }
}

static void HGATagFeedResolutionItem(id item,id component) {
    if(!item || !HGAppearanceFlag(@"player.highestQuality"))return;
    id context=HGReadObjectGetter(component,"listVCContext");
    BOOL hasEntrance=NO;
    if(!HGABoolGetter(HGReadObjectGetter(context,"config"),@"enableResolutionEntrance",&hasEntrance) || !hasEntrance)return;
    Class experiments=objc_lookUpClass("FQVShortVideoABTestHelper");
    SEL control=sel_registerName("shortVideoResolutionControl");
    Method method=class_getClassMethod(experiments,control);
    if(!method || strcmp(method_getTypeEncoding(method),"Q16@0:8") ||
        !((NSUInteger(*)(id,SEL))objc_msgSend)(experiments,control))return;

    // The native menu maps the player's supported IDs through this dictionary.
    // The incoming asset supplies its own supported IDs when the host selects a stream.
    id labels=HGReadObjectGetter(component,"videoAllowResolutionDict");
    if([labels isKindOfClass:NSDictionary.class])
        objc_setAssociatedObject(item,&HGAFeedResolutionLabelsKey,labels,OBJC_ASSOCIATION_COPY_NONATOMIC);
}

static NSUInteger HGAInitialFeedResolution(id item,NSArray *supported,id model,NSUInteger native) {
    NSDictionary *labels=objc_getAssociatedObject(item,&HGAFeedResolutionLabelsKey);
    if(!labels || !HGAppearanceFlag(@"player.highestQuality") || ![supported isKindOfClass:NSArray.class] ||
        ![model isKindOfClass:objc_lookUpClass("TTVideoEngineModel")] || model!=HGReadObjectGetter(item,"videoModel"))return native;

    NSString *key=HGAResolutionModelKey(model);
    NSSet<NSNumber *> *failed=nil;
    NSNumber *lastForced=nil;
    if (key.length) {
        @synchronized(HGAResolutionFailureLock()) {
            NSSet<NSNumber *> *stored=HGAFailedResolutionsMap()[key];
            if (stored.count) failed=[stored copy];
            lastForced=HGALastForcedResolutionMap()[key];
        }
    }

    // Keep downloaded streams, explicit selections, and bytes already preloaded
    // at another resolution. Only bypass a host-carried number when it matches
    // our own previously forced resolution that just errored on this model.
    id forcedNumber=HGReadObjectGetter(item,"forceResolutionTypeNumber");
    id cachedNumber=HGReadObjectGetter(item,"resolutionTypeNumberWithCache");
    BOOL retryingFailedForced=NO;
    if (forcedNumber || cachedNumber) {
        NSNumber *carried=[forcedNumber isKindOfClass:NSNumber.class] ? (NSNumber *)forcedNumber :
            ([cachedNumber isKindOfClass:NSNumber.class] ? (NSNumber *)cachedNumber : nil);
        if (carried && lastForced && [carried isEqual:lastForced] && [failed containsObject:carried]) {
            retryingFailedForced=YES;
        } else {
            return native;
        }
    }

    NSInteger highest=0;
    NSUInteger choice=native;
    BOOL foundPlayable=NO;
    // FQVPlayer filters the engine's playable IDs to these five menu entries.
    NSArray *menuIDs=@[@0,@1,@8,@2,@3];
    for(NSNumber *identifier in supported) {
        if(![menuIDs containsObject:identifier])continue;
        if([failed containsObject:identifier])continue;
        NSString *label=labels[identifier];
        if(![label isKindOfClass:NSString.class])continue;
        NSInteger lines=label.integerValue;
        if(lines>highest && [label isEqualToString:[NSString stringWithFormat:@"%ldP",(long)lines]]) {
            if(!HGAModelSupportsPlayableResolution(model, identifier.unsignedIntegerValue))continue;
            highest=lines;
            choice=identifier.unsignedIntegerValue;
            foundPlayable=YES;
        }
    }

    if (!foundPlayable) {
        if (retryingFailedForced && [failed containsObject:@(native)]) {
            // Every labeled candidate failed; fall back to any remaining
            // supported menu entry that has not failed yet.
            for (NSNumber *identifier in supported) {
                if (![menuIDs containsObject:identifier] || [failed containsObject:identifier]) continue;
                if (!HGAModelSupportsPlayableResolution(model, identifier.unsignedIntegerValue)) continue;
                choice=identifier.unsignedIntegerValue;
                foundPlayable=YES;
                break;
            }
        }
        if (!foundPlayable) choice=native;
    }

    if (key.length) {
        @synchronized(HGAResolutionFailureLock()) {
            if (choice!=native) {
                HGALastForcedResolutionMap()[key]=@(choice);
                HGATouchResolutionKeyLocked(key);
            } else {
                [HGALastForcedResolutionMap() removeObjectForKey:key];
            }
        }
    }
    if (failed.count && HGEnhancedDiagnostics()) {
        HGLog(@"playback.resolution-backoff", @{
            @"native": @(native),
            @"selected": @(choice),
            @"failedCount": @(failed.count),
        });
    }
    return choice;
}
