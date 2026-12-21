// Exercise the host setter and lifecycle policy with an isolated media center.
// The simulator's actual Now Playing registration is never accessed.
#import <objc/message.h>
@interface HGMediaFixture : NSObject
@property(nonatomic,copy) NSDictionary *nowPlayingInfo;
+ (instancetype)defaultCenter;
@end
@implementation HGMediaFixture
+ (instancetype)defaultCenter {static HGMediaFixture *fixture;return fixture ?: (fixture=[self new]);}
@end
@interface HGEpisodeSourceFixture : NSObject
@property(nonatomic,copy) NSDictionary *nowPlayingInfo;
@end
@implementation HGEpisodeSourceFixture @end
@interface HGBackgroundSourceFixture : HGEpisodeSourceFixture
@property(nonatomic) BOOL isPlaying;
@end
@implementation HGBackgroundSourceFixture @end
@interface HGShortVideoActivityFixture : NSObject
@property(nonatomic) BOOL pendingShortVideoResignRequest;
@property(nonatomic) NSUInteger presentations, resets, clears;
- (void)applicationWillResignActiveForShortVideo:(id)note;
- (void)resetMediaIslandLiveActivityPreparation;
- (void)clearCurrentShortVideoLiveActivity;
@end
@implementation HGShortVideoActivityFixture
- (void)applicationWillResignActiveForShortVideo:(id)note { self.presentations++; }
- (void)resetMediaIslandLiveActivityPreparation { self.resets++; }
- (void)clearCurrentShortVideoLiveActivity { self.clears++; }
@end
@interface HGEpisodeCenterFixture : NSObject
@property(nonatomic,strong) id playingPlayer;
+ (instancetype)defaultCenter;
- (void)setNowPlayingInfo:(NSDictionary *)info;
- (void)refreshNowPlayingInfo;
@end
@implementation HGEpisodeCenterFixture
+ (instancetype)defaultCenter {static HGEpisodeCenterFixture *fixture;return fixture ?: (fixture=[self new]);}
- (void)setNowPlayingInfo:(NSDictionary *)info {HGMediaFixture.defaultCenter.nowPlayingInfo=info;}
- (void)refreshNowPlayingInfo {[self setNowPlayingInfo:HGReadObjectGetter(self.playingPlayer,"nowPlayingInfo")];}
@end
static Class HGMediaFixtureClass(const char *name) {
    if(!strcmp(name,"MPNowPlayingInfoCenter"))return HGMediaFixture.class;
    if(!strcmp(name,"FQVNowPlayingInfoCenter"))return HGEpisodeCenterFixture.class;
    if(!strcmp(name,"FQVShortVideoListVCRemoteControlComponent"))return HGEpisodeSourceFixture.class;
    if(!strcmp(name,"FQVBackgroundPlayManager"))return HGBackgroundSourceFixture.class;
    if(!strcmp(name,"SSBookLiveActivityService"))return HGShortVideoActivityFixture.class;
    return Nil;
}
#define objc_lookUpClass HGMediaFixtureClass
#include "../src/AppearanceNowPlaying.inc"
#undef objc_lookUpClass

static void RunEpisodeMediaChecks(void) {
    NSDictionary *saved=HGAppearanceValues();
    HGAInstallEpisodeMedia();
    HGEpisodeCenterFixture *center=HGEpisodeCenterFixture.defaultCenter;
    HGMediaFixture *system=HGMediaFixture.defaultCenter;
    HGEpisodeSourceFixture *source=[HGEpisodeSourceFixture new];
    NSDictionary *first=@{@"episode":@1},*second=@{@"episode":@2},*foreign=@{@"audio":@1};
    source.nowPlayingInfo=first;center.playingPlayer=source;
    HGAppearanceApply(@{@"enabled":@NO,@"player.hideNowPlayingIsland":@NO},nil);
    HGAUpdateEpisodeMedia(YES);
    [center setNowPlayingInfo:first];
    HGAppearanceSet(@"player.hideNowPlayingIsland",@YES,nil);HGAUpdateEpisodeMedia(YES);
    source.nowPlayingInfo=second;[center setNowPlayingInfo:second];
    Check(!system.nowPlayingInfo,@"enabling while playing clears the episode and holds the next foreground update");
    HGAUpdateEpisodeMedia(NO);
    [center setNowPlayingInfo:second];
    HGShortVideoActivityFixture *activity=[HGShortVideoActivityFixture new];
    activity.pendingShortVideoResignRequest=YES;[activity applicationWillResignActiveForShortVideo:nil];
    Check(!system.nowPlayingInfo && !activity.pendingShortVideoResignRequest && activity.resets==1 &&
        activity.clears==1 && activity.presentations==0,@"leaving the app clears both short-video publishers and holds late metadata");
    HGBackgroundSourceFixture *audio=[HGBackgroundSourceFixture new];
    audio.nowPlayingInfo=second;center.playingPlayer=audio;[center setNowPlayingInfo:second];
    Check(!system.nowPlayingInfo,@"an idle background manager does not resurrect the Island");
    audio.isPlaying=YES;[center setNowPlayingInfo:second];
    Check([system.nowPlayingInfo isEqual:second],@"intentional background playback publishes its system controls");
    center.playingPlayer=source;
    HGAUpdateEpisodeMedia(YES);HGAppearanceSet(@"player.hideNowPlayingIsland",@NO,nil);HGAUpdateEpisodeMedia(YES);
    [activity applicationWillResignActiveForShortVideo:nil];
    Check([system.nowPlayingInfo isEqual:second] && activity.presentations==1,@"enabling the Island restores the two native publishers");
    system.nowPlayingInfo=foreign;HGAppearanceSet(@"player.hideNowPlayingIsland",@YES,nil);HGAUpdateEpisodeMedia(YES);
    [center setNowPlayingInfo:second];HGAUpdateEpisodeMedia(NO);
    Check([system.nowPlayingInfo isEqual:foreign],@"hiding and restoring a drama never replace the audio that took ownership");
    HGAUpdateEpisodeMedia(YES);center.playingPlayer=[NSObject new];[center setNowPlayingInfo:foreign];
    Check([system.nowPlayingInfo isEqual:foreign],@"other host publishers keep their native setter");

    // Closing / force-quitting the app must tear down short-video Live Activities
    // and owned drama Now Playing even when player.hideNowPlayingIsland is OFF.
    HGAppearanceApply(@{@"enabled":@YES,@"player.hideNowPlayingIsland":@NO},nil);
    HGAUpdateEpisodeMedia(YES);
    center.playingPlayer=source;
    [center setNowPlayingInfo:second];
    HGShortVideoActivityFixture *termActivity=[HGShortVideoActivityFixture new];
    termActivity.pendingShortVideoResignRequest=YES;
    [termActivity applicationWillResignActiveForShortVideo:nil];
    BOOL presentedBeforeClose=(termActivity.presentations==1 && [system.nowPlayingInfo isEqual:second]);
    [NSNotificationCenter.defaultCenter postNotificationName:UIApplicationWillTerminateNotification object:nil];
    BOOL clearedOnTerminate=(termActivity.clears==1 && termActivity.resets==1 &&
        !termActivity.pendingShortVideoResignRequest && system.nowPlayingInfo==nil);
    system.nowPlayingInfo=foreign;
    termActivity.pendingShortVideoResignRequest=YES;
    [NSNotificationCenter.defaultCenter postNotificationName:UISceneDidDisconnectNotification
        object:UIApplication.sharedApplication.connectedScenes.anyObject];
    BOOL clearedOnSceneDisconnect=(termActivity.clears==2 && termActivity.resets==2 &&
        !termActivity.pendingShortVideoResignRequest && [system.nowPlayingInfo isEqual:foreign]);
    Check(presentedBeforeClose && clearedOnTerminate && clearedOnSceneDisconnect,
        @"app termination and last-scene disconnect clear short-video Live Activities and owned episode metadata while preserving foreign audio");

    center.playingPlayer=nil;system.nowPlayingInfo=nil;HGAppearanceApply(saved,nil);HGAUpdateEpisodeMedia(NO);
}
