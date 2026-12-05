// SSRedDot also feeds storage and reporting. Apply the preference only while
// the tab, profile or sidebar is reading a badge to build its presentation.
static _Thread_local BOOL HGAFilteringMessageDots;
static BOOL (*HGANativeDotShouldShow)(id,SEL);
static int (*HGANativeGameReminderType)(id,SEL);
static void (*HGANativeCheckTabDots)(id,SEL);
static void (*HGANativeRefreshSidebarCell)(id,SEL,id);
static void (*HGANativeDrawerDot)(id,SEL,NSInteger,BOOL);
static NSHashTable *HGAMessageTabOwners, *HGAMessageSidebarCells;
static NSMapTable *HGAMessageDrawerDots;
// Both host versions publish SSRedDotIdMyShortVideoComment to this drawer row.
static const NSInteger HGACommentDrawerRow=135, HGAGameDrawerRow=105;

static BOOL HGAMessageOnlyDot(id dot) {
    NSString *identifier=HGReadObjectGetter(dot,"redDotId");
    if ([identifier isEqual:@"SSRedDotIdMyMessage"] || [identifier isEqual:@"SSRedDotIdMyShortVideoComment"] ||
        [identifier isEqual:@"SSRedDotIdMySliderBarGameCenter"] || [identifier isEqual:@"SSRedDotIdMyJGZoneGameCenter"]) return YES;
    if (![identifier isEqual:@"SSRedDotIdMy"] && ![identifier isEqual:@"SSRedDotIdMySliderBarButton"]) return NO;
    NSArray *children=HGReadObjectGetter(dot,"subRedDots");
    if (![children isKindOfClass:NSArray.class]) return NO;
    BOOL containsMessage=NO;
    for (id child in children) {
        BOOL excluded=NO;
        if (!HGABoolGetter(child,@"hideInParent",&excluded)) return NO;
        if (excluded) continue;
        // Bypass this presentation hook to inspect the host's current child state.
        if (!HGANativeDotShouldShow(child,sel_registerName("shouldShow"))) continue;
        if (!HGAMessageOnlyDot(child)) return NO;
        containsMessage=YES;
    }
    return containsMessage;
}

static BOOL HGAMessageDotShouldShow(id dot,SEL cmd) {
    BOOL shown=HGANativeDotShouldShow(dot,cmd);
    return shown && !(HGAFilteringMessageDots && HGAMessageOnlyDot(dot));
}

// The KMP game tile also builds its game-progress dot independently of SSRedDot.
static int HGAGameReminderType(id owner,SEL cmd) {
    return HGAFilteringMessageDots ? 0 : HGANativeGameReminderType(owner,cmd);
}

static void HGACheckTabDots(id tabs,SEL cmd) {
    [HGAMessageTabOwners addObject:tabs];
    BOOL previous=HGAFilteringMessageDots;
    HGAFilteringMessageDots=HGAppearanceFlag(@"chrome.hideMessageRedDot");
    @try { HGANativeCheckTabDots(tabs,cmd); }
    @finally { HGAFilteringMessageDots=previous; }
}

static void HGARefreshSidebarMessageDot(id cell,SEL cmd,id item) {
    [HGAMessageSidebarCells addObject:cell];
    BOOL previous=HGAFilteringMessageDots;
    HGAFilteringMessageDots=HGAppearanceFlag(@"chrome.hideMessageRedDot");
    @try { HGANativeRefreshSidebarCell(cell,cmd,item); }
    @finally { HGAFilteringMessageDots=previous; }
}

static void HGAUpdateDrawerDot(id owner,SEL cmd,NSInteger row,BOOL shown) {
    if (row==HGACommentDrawerRow || row==HGAGameDrawerRow) {
        NSMutableDictionary *rows=[HGAMessageDrawerDots objectForKey:owner];
        if (!rows) { rows=[NSMutableDictionary dictionary]; [HGAMessageDrawerDots setObject:rows forKey:owner]; }
        rows[@(row)]=@(shown);
        shown=shown && !HGAppearanceFlag(@"chrome.hideMessageRedDot");
    }
    HGANativeDrawerDot(owner,cmd,row,shown);
}

static void HGAInstallMessageDotHooks(void) {
    Class dot=objc_lookUpClass("SSRedDot");
    if (!HGANativeDotShouldShow)
        HGANativeDotShouldShow=(BOOL(*)(id,SEL))HGInstallVerifiedHook(dot,sel_registerName("shouldShow"),
            "B16@0:8",(IMP)HGAMessageDotShouldShow,@"appearance");
    if (!HGANativeDotShouldShow) return;
    if (!HGANativeGameReminderType)
        HGANativeGameReminderType=(int(*)(id,SEL))HGInstallVerifiedHook(objc_lookUpClass("SSUserDataManager"),
            sel_registerName("gameCenterReminderDotType"),"i16@0:8",(IMP)HGAGameReminderType,@"appearance");
    if (!HGANativeCheckTabDots) {
        HGAMessageTabOwners=[NSHashTable weakObjectsHashTable];
        HGANativeCheckTabDots=(void(*)(id,SEL))HGInstallVerifiedHook(objc_lookUpClass("SSTabBarController"),
            sel_registerName("checkRedDot"),"v16@0:8",(IMP)HGACheckTabDots,@"appearance");
    }
    if (!HGANativeRefreshSidebarCell) {
        HGAMessageSidebarCells=[NSHashTable weakObjectsHashTable];
        HGANativeRefreshSidebarCell=(void(*)(id,SEL,id))HGInstallVerifiedHook(objc_lookUpClass("SSMyUserSideBarViewCell"),
            sel_registerName("refreshWithItem:"),"v24@0:8@16",(IMP)HGARefreshSidebarMessageDot,@"appearance");
    }
    if (!HGANativeDrawerDot) {
        HGAMessageDrawerDots=[NSMapTable weakToStrongObjectsMapTable];
        HGANativeDrawerDot=(void(*)(id,SEL,NSInteger,BOOL))HGInstallVerifiedHook(objc_lookUpClass("SSMinePageKMPDepend"),
            sel_registerName("updateSidebarItemRedDotForCellType:show:"),"v28@0:8q16B24",(IMP)HGAUpdateDrawerDot,@"appearance");
    }
}

static void HGARefreshMessageDots(void) {
    static BOOL lastHidden;
    BOOL hidden=HGAppearanceFlag(@"chrome.hideMessageRedDot");
    if (hidden==lastHidden) return;
    lastHidden=hidden;
    for (id tabs in HGAMessageTabOwners.allObjects)
        HGACheckTabDots(tabs,sel_registerName("checkRedDot"));
    for (UIView *cell in HGAMessageSidebarCells.allObjects) {
        id item=HGReadObjectGetter(cell,"item");
        if (cell.window && item) HGARefreshSidebarMessageDot(cell,sel_registerName("refreshWithItem:"),item);
    }
    for (id owner in HGAMessageDrawerDots.keyEnumerator.allObjects) {
        NSDictionary *rows=[[HGAMessageDrawerDots objectForKey:owner] copy];
        for (NSNumber *row in rows)
            HGANativeDrawerDot(owner,sel_registerName("updateSidebarItemRedDotForCellType:show:"),row.integerValue,
                !hidden && [rows[row] boolValue]);
    }
}
