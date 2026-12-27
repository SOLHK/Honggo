@interface FQVShortVideoSettingsViewController_hmd_subfix_ : FQVShortVideoSettingsViewController @end
@implementation FQVShortVideoSettingsViewController_hmd_subfix_ @end
@interface FQVTransitionView : UIView
@property(nonatomic,strong) UIView *bgView;
@property(nonatomic,strong) UIView *topContentView;
@property(nonatomic,strong) UIView *arrowView;
@property(nonatomic) BOOL bubbleStyleEnabled;
- (void)layout;
@end
@implementation FQVTransitionView
- (void)layout {
    if(self.bubbleStyleEnabled)self.arrowView.hidden=NO;
}
@end
@interface SSShortVideoDefaultPlayRateEntranceView : UIView
@property(nonatomic,strong) UILabel *titleLabel;
@property(nonatomic,strong) UIImageView *arrowImageView;
- (void)configureAppearanceWithLandscapeStyleEnabled:(BOOL)landscape;
@end
@implementation SSShortVideoDefaultPlayRateEntranceView
- (void)configureAppearanceWithLandscapeStyleEnabled:(BOOL)landscape {
    self.backgroundColor=landscape ? UIColor.blackColor : UIColor.whiteColor;
    self.titleLabel.textColor=landscape ? UIColor.whiteColor : UIColor.blackColor;
}
@end
@interface FQVShortVideoSelectViewControllerCell : UITableViewCell {
    UILabel *_titleLabel;
    UIImageView *_checkView;
    UIView *_selectedView;
}
@property(nonatomic,strong) UILabel *titleLabel;
@property(nonatomic,strong) UIImageView *checkView;
@property(nonatomic,strong) UIView *selectedView;
- (void)setSelect:(BOOL)selected;
- (void)adaptiveSubViews;
@end
@implementation FQVShortVideoSelectViewControllerCell
@synthesize titleLabel=_titleLabel,checkView=_checkView,selectedView=_selectedView;
- (void)setSelect:(BOOL)selected {
    self.selectedView.backgroundColor=selected ? [UIColor colorWithWhite:0.95 alpha:1.0] : UIColor.whiteColor;
    self.titleLabel.textColor=selected ? UIColor.systemOrangeColor : UIColor.blackColor;
}
- (void)adaptiveSubViews {}
@end
@interface FQVShortVideoSelectViewController : UIViewController
@property(nonatomic,strong) UITableView *tableView;
@property(nonatomic,strong) UIVisualEffectView *blurView;
@property(nonatomic,strong) UIView *effectViewContentView;
- (void)updateDarkModeIfNeed;
- (void)layoutAdaptiveSubViews;
@end
@implementation FQVShortVideoSelectViewController
- (void)updateDarkModeIfNeed {}
- (void)layoutAdaptiveSubViews {}
@end
@interface HGASheetPlayerContainerFixture : UIView
@property(nonatomic,weak) UIView *realPlayerView;
@end
@implementation HGASheetPlayerContainerFixture @end
@interface HGASheetTopPreviewFixture : UIView
@property(nonatomic,strong) UIView *playerContainerView;
@end
@implementation HGASheetTopPreviewFixture @end
@interface SSShortVideoMorePanelShareHeaderView : UIView
@property(nonatomic,strong) UICollectionView *collectionView;
@end
@implementation SSShortVideoMorePanelShareHeaderView @end
@interface SSShortVideoMorePanelShareHeaderCell : UICollectionViewCell
@property(nonatomic,strong) UIImageView *iconView;
@property(nonatomic,strong) UIView *iconBackgroundView;
@end
@implementation SSShortVideoMorePanelShareHeaderCell @end
@interface FQVShortVideoSettingsCell : UITableViewCell
- (void)refreshUIWhenApplayNewStyle;
- (void)setItem:(id)item;
@end
@implementation FQVShortVideoSettingsCell
- (void)refreshUIWhenApplayNewStyle {}
- (void)setItem:(id)item {}
@end
@interface FQVShortVideoSettingsArrowCell : FQVShortVideoSettingsCell
@property(nonatomic,strong) UIImageView *iconImageView;
@property(nonatomic,strong) UIImageView *nextImageView;
@property(nonatomic,strong) UILabel *titleLabel;
@property(nonatomic,strong) UIColor *nativePaint;
@property(nonatomic,copy) NSAttributedString *nativeTitle;
@end
@implementation FQVShortVideoSettingsArrowCell
- (void)refreshUIWhenApplayNewStyle {
    [super refreshUIWhenApplayNewStyle];
    self.backgroundColor=self.nativePaint;
    self.contentView.backgroundColor=self.nativePaint;
    self.titleLabel.attributedText=self.nativeTitle;
    self.iconImageView.tintColor=UIColor.blackColor;
    self.nextImageView.tintColor=UIColor.blackColor;
}
@end
@interface FQVShortVideoSettingsSwitchCell : FQVShortVideoSettingsCell
@property(nonatomic,strong) UILabel *titleLabel;
@property(nonatomic,strong) UIFont *nativeTitleFont;
@end
@implementation FQVShortVideoSettingsSwitchCell
- (void)refreshUIWhenApplayNewStyle {
    [super refreshUIWhenApplayNewStyle];
    if(self.nativeTitleFont)self.titleLabel.font=self.nativeTitleFont;
}
@end
@interface FQVShortVideoSettingsArrowWithInfoCell : FQVShortVideoSettingsCell
@property(nonatomic,strong) UILabel *titleLabel;
@property(nonatomic,strong) UILabel *infoLabel;
@property(nonatomic,strong) UIImageView *nextImageView;
@property(nonatomic,strong) UIFont *nativeTitleFont;
@property(nonatomic,strong) UIFont *nativeInfoFont;
- (void)setInfoLabelText:(NSString *)text;
@end
@implementation FQVShortVideoSettingsArrowWithInfoCell
- (void)refreshUIWhenApplayNewStyle {
    [super refreshUIWhenApplayNewStyle];
    if(self.nativeTitleFont)self.titleLabel.font=self.nativeTitleFont;
    if(self.nativeInfoFont)self.infoLabel.font=self.nativeInfoFont;
}
- (void)setInfoLabelText:(NSString *)text {
    self.infoLabel.text=text;
    if(self.nativeInfoFont)self.infoLabel.font=self.nativeInfoFont;
}
@end
@interface FQVShortVideoSettingsSwitchOptionCell : FQVShortVideoSettingsCell
@property(nonatomic,strong) UILabel *titleLabel;
@property(nonatomic,strong) UIControl *settingsControl;
@property(nonatomic,strong) UILabel *settingsLabel;
@property(nonatomic,strong) UIFont *nativeTitleFont;
@property(nonatomic,strong) UIFont *nativeSettingsFont;
- (void)updateSettingsControlAppearance;
@end
@implementation FQVShortVideoSettingsSwitchOptionCell
- (void)refreshUIWhenApplayNewStyle {
    [super refreshUIWhenApplayNewStyle];
    if(self.nativeTitleFont)self.titleLabel.font=self.nativeTitleFont;
}
- (void)updateSettingsControlAppearance {
    if(self.nativeSettingsFont)self.settingsLabel.font=self.nativeSettingsFont;
}
@end
@interface FQVShortVideoSettingsOptionCell : FQVShortVideoSettingsCell
@property(nonatomic,strong) UILabel *titleLabel;
@end
@implementation FQVShortVideoSettingsOptionCell @end
@interface FQVShortVideoSettingsOptionView : UIView
@property(nonatomic,getter=isSelected,setter=setIsSelected:) BOOL selected;
@property(nonatomic,strong) CALayer *shadowLayer;
@end
@implementation FQVShortVideoSettingsOptionView
- (void)setIsSelected:(BOOL)value {
    _selected=value;
    self.layer.backgroundColor=(value ? UIColor.whiteColor : UIColor.clearColor).CGColor;
}
@end
@interface FQVShortVideoSettingsSwitchOptionView : UIView
@property(nonatomic) BOOL optionSelected;
@property(nonatomic,strong) UIView *selectionBackgroundView;
@end
@implementation FQVShortVideoSettingsSwitchOptionView
- (void)setOptionSelected:(BOOL)value {
    _optionSelected=value;
    self.selectionBackgroundView.backgroundColor=value ? UIColor.whiteColor : UIColor.clearColor;
}
@end
@interface FQCShortVideoCommentListViewController : UIViewController @end
@implementation FQCShortVideoCommentListViewController @end
@interface FQCShortVideoCommentListViewController_hmd_subfix_ : FQCShortVideoCommentListViewController @end
@implementation FQCShortVideoCommentListViewController_hmd_subfix_ @end
@interface FQVSplitViewBackgroundViewController : UIViewController @end
@implementation FQVSplitViewBackgroundViewController @end
@interface FQVSplitSecondaryViewController : UINavigationController @end
@implementation FQVSplitSecondaryViewController @end
@interface FQCShortVideoCommentListCollectionView : UICollectionView @end
@implementation FQCShortVideoCommentListCollectionView @end
@interface FQCShortVideoCommentSearchEntranceView : UIView @end
@implementation FQCShortVideoCommentSearchEntranceView @end
@interface FQCShortVideoTitleModel : NSObject
@property(nonatomic,copy) NSString *header;
@end
@implementation FQCShortVideoTitleModel @end
@interface FQCShortVideoCommentListViewModel : NSObject
@property(nonatomic,copy) NSArray *titleModels;
@end
@implementation FQCShortVideoCommentListViewModel @end
@interface FQCShortVideoCommentTopSectionPlugin : NSObject
- (BOOL)shouldShowRankActivity;
@end
@implementation FQCShortVideoCommentTopSectionPlugin
- (BOOL)shouldShowRankActivity { return YES; }
@end
@interface FQCShortVideoBottomToolBar : UIView
@property(nonatomic,strong) UIView *contentLabel;
@end
@implementation FQCShortVideoBottomToolBar @end
@interface SSUGShareScreenshotProcessor : NSObject
@property(nonatomic) BOOL available;
@property(nonatomic) NSUInteger nativeChecks;
- (BOOL)canShareWithGlobalState;
@end
@implementation SSUGShareScreenshotProcessor
- (BOOL)canShareWithGlobalState { self.nativeChecks++;return self.available; }
@end
@interface SSUGCleanScreenshotHelper : NSObject
- (BOOL)isCleanScreenshotShareEnabled;
@end
@implementation SSUGCleanScreenshotHelper
- (BOOL)isCleanScreenshotShareEnabled { return YES; }
@end
@interface SSBizVideoScanShoppingService : NSObject
- (BOOL)enableVideoScreenshotShare;
@end
@implementation SSBizVideoScanShoppingService
- (BOOL)enableVideoScreenshotShare { return YES; }
@end
@interface FQCShortVideoNewEditorView : UIView
@property(nonatomic,strong) UIView *funcView,*sendButton,*contentView,*inputContainerView;
- (void)resetContentViewPosition;
- (void)setupLayout;
@end
@implementation FQCShortVideoNewEditorView
- (void)setupLayout {
    // UIKit will compensate a pre-existing translation when writing the frame.
    self.inputContainerView.frame=CGRectMake(0,0,self.bounds.size.width,164);
}
- (void)resetContentViewPosition {
    self.inputContainerView.transform=CGAffineTransformIdentity;
    CGRect r=self.inputContainerView.frame;r.origin.y=0;self.inputContainerView.frame=r;
}
@end
@interface FQCWTextView : UITextView
@property(nonatomic,strong) UIColor *placeholderColor;
@end
@implementation FQCWTextView @end
@interface FQCShortVideoNewEditorInputInnerRightView : UIView @end
@implementation FQCShortVideoNewEditorInputInnerRightView @end
@interface FQCShortVideoNewEditorGradientButton : UIButton @end
@implementation FQCShortVideoNewEditorGradientButton @end
@interface FQCCommunitySubEmojiPanelView : UIView @end
@implementation FQCCommunitySubEmojiPanelView @end
@interface HGATestYYTextLayout : NSObject
@property(nonatomic,copy) NSAttributedString *text;
@end
@implementation HGATestYYTextLayout @end
@interface YYLabel : UIView
@property(nonatomic,strong) UIFont *font;
@property(nonatomic,strong) UIColor *textColor;
@property(nonatomic,copy) NSString *text;
@property(nonatomic,copy) NSAttributedString *attributedText;
@property(nonatomic,strong) HGATestYYTextLayout *textLayout;
@property(nonatomic) BOOL ignoreCommonProperties;
@end
@implementation YYLabel
- (void)setFont:(UIFont *)font {
    if(self.ignoreCommonProperties)return;
    _font=font;
}
- (void)setAttributedText:(NSAttributedString *)attributedText {
    if(self.ignoreCommonProperties)return;
    _attributedText=[attributedText copy];
    if(attributedText) {
        HGATestYYTextLayout *layout=[HGATestYYTextLayout new];
        layout.text=_attributedText;
        _textLayout=layout;
    }
}
- (void)setTextLayout:(HGATestYYTextLayout *)textLayout {
    _textLayout=textLayout;
    if(!self.ignoreCommonProperties)_attributedText=[textLayout.text copy];
}
@end
@interface SSCommunityUserInfoView : UIView @end
@implementation SSCommunityUserInfoView @end
@interface FQCShortVideoCommentContentLabel : YYLabel @end
@implementation FQCShortVideoCommentContentLabel @end
@interface FQReadingNavigationBar : UIView
@property(nonatomic,strong) UIView *backgroundView;
@end
@implementation FQReadingNavigationBar @end
@interface FQCShortVideoCommentTitleView : UIView
@property(nonatomic,strong) UIView *currentItemView;
@property(nonatomic,strong) UIView *otherItemView;
- (void)updateWithModels:(id)models;
@end
@implementation FQCShortVideoCommentTitleView
- (void)updateWithModels:(id)models {
    self.backgroundColor=UIColor.darkGrayColor;
    self.currentItemView.backgroundColor=UIColor.darkGrayColor;
}
@end
@interface FQCShortVideoCommentSeriesIntroCell : UICollectionViewCell
@property(nonatomic,strong) YYLabel *contentLabel;
- (void)configTheme:(BOOL)dark;
- (void)setModel:(id)model;
- (void)refreshContentLabel;
@end
@implementation FQCShortVideoCommentSeriesIntroCell
- (void)configTheme:(BOOL)dark {
    self.backgroundColor=dark ? UIColor.blackColor : UIColor.whiteColor;
    self.contentView.backgroundColor=self.backgroundColor;
}
- (void)setModel:(id)model { self.contentView.backgroundColor=UIColor.blackColor; }
- (void)refreshContentLabel {}
@end
@interface FQCShortVideoCommentCommonCell : UICollectionViewCell
- (void)configTheme:(BOOL)dark;
@end
@implementation FQCShortVideoCommentCommonCell
- (void)configTheme:(BOOL)dark {self.backgroundColor=dark ? UIColor.blackColor : UIColor.whiteColor;}
@end
@interface FQCShortVideoCommentCell : FQCShortVideoCommentCommonCell @end
@implementation FQCShortVideoCommentCell @end
@interface FQCShortVideoCommentReplyCell : FQCShortVideoCommentCommonCell
- (void)setModel:(id)model;
@end
@implementation FQCShortVideoCommentReplyCell
- (void)setModel:(id)model {self.contentView.backgroundColor=model;}
@end
@interface FQCShortVideoCommentSectionFooterView : UICollectionReusableView
- (void)setupTheme;
- (void)setModel:(id)model animation:(BOOL)animated;
@end
@implementation FQCShortVideoCommentSectionFooterView
- (void)setupTheme {self.backgroundColor=UIColor.whiteColor;}
- (void)setModel:(id)model animation:(BOOL)animated {self.backgroundColor=model;}
@end
static NSInteger HGAFixtureShareMode=2;
@interface SSShortVideoSharePanelPresenter : NSObject
+ (NSInteger)presentationMode;
+ (void)presentNativeSharePanelWithParams:(id)params;
@end
@implementation SSShortVideoSharePanelPresenter
+ (NSInteger)presentationMode {return HGAFixtureShareMode;}
+ (void)presentNativeSharePanelWithParams:(id)params {}
@end
@interface SSShortVideoRightInteractionShareViewManager : NSObject
@property(nonatomic) NSInteger requestedMode;
@property(nonatomic,strong) id receivedView;
- (void)shareViewDidClick:(id)view;
@end
@implementation SSShortVideoRightInteractionShareViewManager
- (void)shareViewDidClick:(id)view {
    self.receivedView=view;self.requestedMode=[SSShortVideoSharePanelPresenter presentationMode];
}
@end
@interface HGASheetDrawingFixture : UIView @end
@implementation HGASheetDrawingFixture @end
@interface HGASharePreviewRows : NSObject <UITableViewDataSource> @end
@implementation HGASharePreviewRows
- (NSInteger)numberOfSectionsInTableView:(UITableView *)tableView{return 2;}
- (NSInteger)tableView:(UITableView *)tableView numberOfRowsInSection:(NSInteger)section{return section==0?5:1;}
- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)path {
    UITableViewCell *cell=[[UITableViewCell alloc] initWithStyle:UITableViewCellStyleValue1 reuseIdentifier:nil];
    NSArray *titles=@[@"当前倍速",@"清晰度",@"清屏播放",@"弹幕",@"画幅设置",@"投屏"];
    NSArray *symbols=@[@"speedometer",@"play.rectangle",@"viewfinder",@"text.bubble",@"aspectratio",@"airplay.video"];
    NSUInteger index=path.section?5:(NSUInteger)path.row;
    cell.textLabel.text=titles[index];cell.textLabel.font=[UIFont systemFontOfSize:16 weight:UIFontWeightMedium];
    cell.imageView.image=[UIImage systemImageNamed:symbols[index]];cell.imageView.tintColor=UIColor.labelColor;
    if(index<2)cell.detailTextLabel.text=index==0?@"1x":@"720P";
    else if(index==3){UISwitch *toggle=[UISwitch new];toggle.on=YES;toggle.onTintColor=UIColor.systemOrangeColor;cell.accessoryView=toggle;}
    else cell.accessoryType=UITableViewCellAccessoryDisclosureIndicator;
    return cell;
}
@end
static BOOL HGANightThemeEnabledForTests;
@interface HGANightThemeServiceFixture : NSObject
- (BOOL)isCurrentDarkMode;
- (id)getProtocolService:(Protocol *)proto;
@end
@implementation HGANightThemeServiceFixture
- (BOOL)isCurrentDarkMode { return HGANightThemeEnabledForTests; }
- (id)getProtocolService:(Protocol *)proto {
    return (HGANightThemeEnabledForTests && proto && strcmp(protocol_getName(proto),"SSAdaptiveUIColorProtocol")==0) ? self : nil;
}
@end
static void HGAEnsureNightThemeCenterRegistered(void) {
    static dispatch_once_t once;
    dispatch_once(&once,^{
        if(!objc_getProtocol("SSAdaptiveUIColorProtocol")) {
            Protocol *p=objc_allocateProtocol("SSAdaptiveUIColorProtocol");
            if(p)objc_registerProtocol(p);
        }
        if(!objc_lookUpClass("HTSServiceCenter")) {
            Class cls=objc_allocateClassPair(NSObject.class,"HTSServiceCenter",0);
            if(cls) {
                HGANightThemeServiceFixture *shared=[HGANightThemeServiceFixture new];
                IMP imp=imp_implementationWithBlock(^id(__unused id receiver){
                    return HGANightThemeEnabledForTests ? shared : nil;
                });
                class_addMethod(object_getClass(cls),sel_registerName("defaultCenter"),imp,"@16@0:8");
                objc_registerClassPair(cls);
            }
        }
    });
}
static void RunNightModeSheetInkChecks(UIViewController *host) {
    HGAEnsureNightThemeCenterRegistered();
    UIView *root=host.view;
    NSDictionary *saved=HGAppearanceValues();
    UIUserInterfaceStyle savedStyle=host.overrideUserInterfaceStyle;
    host.overrideUserInterfaceStyle=UIUserInterfaceStyleLight;
    if(@available(iOS 17.0,*)){[host updateTraitsIfNeeded];[root updateTraitsIfNeeded];}
    HGANightThemeEnabledForTests=YES;

    FQCShortVideoCommentListViewController *commentPanel=[FQCShortVideoCommentListViewController_hmd_subfix_ new];
    [host addChildViewController:commentPanel];[commentPanel loadViewIfNeeded];
    CGFloat width=root.bounds.size.width;
    commentPanel.view.frame=CGRectMake(0,root.bounds.size.height-420,width,420);
    commentPanel.view.backgroundColor=UIColor.blackColor;
    FQCShortVideoCommentPanelTitleView *header=[[FQCShortVideoCommentPanelTitleView alloc] initWithFrame:CGRectMake(0,0,width,48)];
    UILabel *headerLabel=[[UILabel alloc] initWithFrame:CGRectMake(16,12,160,24)];
    UIColor *darkText=[UIColor colorWithWhite:0.12 alpha:1];
    headerLabel.text=@"评论 128";
    headerLabel.textColor=darkText;
    [header addSubview:headerLabel];
    FQReadingNavigationBar *navBar=[[FQReadingNavigationBar alloc] initWithFrame:CGRectMake(0,0,width,48)];
    navBar.backgroundColor=UIColor.blackColor;
    navBar.backgroundView=[[UIView alloc] initWithFrame:navBar.bounds];
    navBar.backgroundView.backgroundColor=UIColor.blackColor;
    [navBar addSubview:navBar.backgroundView];
    FQCShortVideoCommentTitleView *promoBar=[[FQCShortVideoCommentTitleView alloc] initWithFrame:CGRectMake(0,48,width,40)];
    promoBar.backgroundColor=UIColor.darkGrayColor;
    promoBar.currentItemView=[[UIView alloc] initWithFrame:promoBar.bounds];
    promoBar.currentItemView.backgroundColor=UIColor.darkGrayColor;
    [promoBar addSubview:promoBar.currentItemView];
    FQCShortVideoCommentListCollectionView *list=[[FQCShortVideoCommentListCollectionView alloc]
        initWithFrame:CGRectMake(0,48,width,320) collectionViewLayout:[UICollectionViewFlowLayout new]];
    FQCShortVideoCommentSeriesIntroCell *introCell=[[FQCShortVideoCommentSeriesIntroCell alloc] initWithFrame:CGRectMake(0,0,width,120)];
    introCell.backgroundColor=UIColor.blackColor;
    introCell.contentView.backgroundColor=UIColor.blackColor;
    FQCShortVideoCommentContentLabel *yyBody=[[FQCShortVideoCommentContentLabel alloc] initWithFrame:CGRectMake(16,8,width-32,80)];
    NSMutableAttributedString *yySource=[[NSMutableAttributedString alloc] initWithString:@"就喜欢看这种爽剧 收起"];
    [yySource addAttribute:NSForegroundColorAttributeName value:[UIColor colorWithWhite:0.08 alpha:1] range:NSMakeRange(0,8)];
    [yySource addAttribute:@"CTForegroundColor" value:(__bridge id)[UIColor colorWithWhite:0.08 alpha:1].CGColor range:NSMakeRange(0,8)];
    [yySource addAttribute:NSForegroundColorAttributeName value:UIColor.systemBlueColor range:NSMakeRange(9,2)];
    yyBody.textColor=[UIColor colorWithWhite:0.08 alpha:1];
    yyBody.attributedText=[yySource copy];
    introCell.contentLabel=yyBody;
    [introCell.contentView addSubview:yyBody];
    FQCShortVideoCommentReplyCell *row=[[FQCShortVideoCommentReplyCell alloc] initWithFrame:CGRectMake(0,12,width,64)];
    UILabel *richReply=[[UILabel alloc] initWithFrame:CGRectMake(24,8,width-48,36)];
    NSMutableAttributedString *sourceRich=[[NSMutableAttributedString alloc] initWithString:@"@追剧人 回复：这段反转太绝了"];
    [sourceRich addAttribute:NSForegroundColorAttributeName value:UIColor.systemBlueColor range:NSMakeRange(0,4)];
    [sourceRich addAttribute:NSForegroundColorAttributeName value:[UIColor colorWithWhite:0.10 alpha:1] range:NSMakeRange(4,sourceRich.length-4)];
    richReply.attributedText=[sourceRich copy];
    [row.contentView addSubview:richReply];
    FQCShortVideoCommentSectionFooterView *footer=[[FQCShortVideoCommentSectionFooterView alloc] initWithFrame:CGRectMake(0,80,width,34)];
    UIButton *expandBtn=[UIButton buttonWithType:UIButtonTypeCustom];
    expandBtn.frame=CGRectMake(24,0,140,34);
    UIColor *darkBtnColor=[UIColor colorWithWhite:0.18 alpha:1];
    [expandBtn setTitle:@"展开 6 条回复" forState:UIControlStateNormal];
    [expandBtn setTitleColor:darkBtnColor forState:UIControlStateNormal];
    [footer addSubview:expandBtn];
    [list addSubview:introCell];[list addSubview:row];[list addSubview:footer];
    [commentPanel.view addSubview:navBar];[commentPanel.view addSubview:promoBar];
    [commentPanel.view addSubview:header];[commentPanel.view addSubview:list];
    [root addSubview:commentPanel.view];[commentPanel didMoveToParentViewController:host];

    BOOL allMaterialsWhite=YES;
    for(NSArray<NSString *> *combo in @[@[@"regular",@"inherit"],@[@"blur",@"inherit"],@[@"regular",@"gaussian"],@[@"regular",@"frosted"]]) {
        HGAppearanceApply(@{@"enabled":@YES,@"panels.comment":@YES,@"panels.material":combo[0],@"panels.commentMaterial":combo[1]},nil);
        [commentPanel viewDidLayoutSubviews];Layout(navBar);Layout(promoBar);Layout(header);Layout(introCell);Layout(row);Layout(footer);
        CGFloat hw=0,rw=0,bw=0,yyw=0;
        [headerLabel.textColor getWhite:&hw alpha:NULL];
        UIColor *mention=[richReply.attributedText attribute:NSForegroundColorAttributeName atIndex:0 effectiveRange:NULL];
        UIColor *body=[richReply.attributedText attribute:NSForegroundColorAttributeName atIndex:6 effectiveRange:NULL];
        [body getWhite:&rw alpha:NULL];
        UIColor *yyMain=[yyBody.attributedText attribute:NSForegroundColorAttributeName atIndex:0 effectiveRange:NULL];
        UIColor *yyLink=[yyBody.attributedText attribute:NSForegroundColorAttributeName atIndex:9 effectiveRange:NULL];
        id staleCT=[yyBody.attributedText attribute:@"CTForegroundColor" atIndex:0 effectiveRange:NULL];
        [yyMain getWhite:&yyw alpha:NULL];
        [[expandBtn titleColorForState:UIControlStateNormal] getWhite:&bw alpha:NULL];
        allMaterialsWhite &= (hw>0.90 && [mention isEqual:UIColor.systemBlueColor] && rw>0.90 && bw>0.75 &&
            yyw>0.90 && [yyLink isEqual:UIColor.systemBlueColor] && !staleCT &&
            [introCell.backgroundColor isEqual:UIColor.clearColor] && [introCell.contentView.backgroundColor isEqual:UIColor.clearColor] &&
            [navBar.backgroundView.backgroundColor isEqual:UIColor.clearColor] &&
            [promoBar.backgroundColor isEqual:UIColor.clearColor] && [promoBar.currentItemView.backgroundColor isEqual:UIColor.clearColor]);
    }
    Check(allMaterialsWhite,
        @"Night Mode clears comment intro cell, navBar backgroundView, promo bar, and converts YYLabel/UILabel comment bodies to white while stripping stale CTForegroundColor and preserving blue links");

    HGAppearanceSet(@"panels.comment",@NO,nil);
    [commentPanel viewDidLayoutSubviews];
    Check([headerLabel.textColor isEqual:darkText] && [richReply.attributedText isEqual:sourceRich] &&
        [yyBody.attributedText isEqual:yySource],
        @"disabling Night Mode comment glass restores exact original UILabel and YYLabel attributed text colors");

    [commentPanel.view removeFromSuperview];[commentPanel removeFromParentViewController];
    HGANightThemeEnabledForTests=NO;
    host.overrideUserInterfaceStyle=savedStyle;
    HGAppearanceApply(saved,nil);
}
static void RunCommentSheetAppearanceChecks(UIViewController *host) {
    RunNightModeSheetInkChecks(host);
    UIView *root=host.view;
    UIView *dock=Find(root,@"honggo.appearance.dock");
    BOOL dockWasVisible=dock && !dock.hidden;
    NSString *savedMaterial=HGAppearanceString(@"panels.material");
    HGAppearanceSet(@"panels.material",@"regular",nil);
    FQVTransitionView *transition=[[FQVTransitionView alloc] initWithFrame:root.bounds];
    transition.backgroundColor=UIColor.blackColor;
    transition.bgView=[[UIView alloc] initWithFrame:transition.bounds];
    UIColor *scrim=[UIColor.blackColor colorWithAlphaComponent:0.35];
    transition.bgView.backgroundColor=scrim;
    [transition addSubview:transition.bgView];[root addSubview:transition];
    FQCShortVideoCommentListViewController *panel=[FQCShortVideoCommentListViewController_hmd_subfix_ new];
    [host addChildViewController:panel];[panel loadViewIfNeeded];
    CGFloat width=root.bounds.size.width;
    panel.view.frame=CGRectMake(0,root.bounds.size.height-450,width,450);
    panel.view.backgroundColor=UIColor.whiteColor;
    FQCShortVideoCommentPanelTitleView *title=[[FQCShortVideoCommentPanelTitleView alloc] initWithFrame:CGRectMake(0,0,width,50)];
    FQCShortVideoCommentListCollectionView *list=[[FQCShortVideoCommentListCollectionView alloc]
        initWithFrame:CGRectMake(0,50,width,330) collectionViewLayout:[UICollectionViewFlowLayout new]];
    // UIKit reapplies its adaptive collection background when this list lays out.
    UIColor *nativeListColor=UIColor.systemBackgroundColor;
    list.backgroundColor=nativeListColor;title.backgroundColor=UIColor.whiteColor;
    FQCShortVideoBottomToolBar *toolbar=[[FQCShortVideoBottomToolBar alloc] initWithFrame:CGRectMake(0,380,width,70)];
    toolbar.backgroundColor=UIColor.whiteColor;
    UIBlurEffect *stockBlur=[UIBlurEffect effectWithStyle:UIBlurEffectStyleSystemMaterial];
    UIVisualEffectView *nativeBlur=[[UIVisualEffectView alloc] initWithEffect:stockBlur];
    nativeBlur.frame=toolbar.bounds;[toolbar addSubview:nativeBlur];
    UITextField *editor=[[UITextField alloc] initWithFrame:CGRectMake(10,10,width-20,36)];
    editor.text=@"保留评论输入";[nativeBlur.contentView addSubview:editor];
    [panel.view addSubview:title];[panel.view addSubview:list];[panel.view addSubview:toolbar];
    [transition addSubview:panel.view];[panel didMoveToParentViewController:host];
    for(NSUInteger i=0;i<3;i++){Layout(title);Layout(list);Layout(toolbar);[panel viewDidLayoutSubviews];}
    UIVisualEffectView *material=(id)Find(panel.view,@"honggo.appearance.material");
    Check(material && panel.view.subviews.firstObject==material && Count(panel.view,@"honggo.appearance.material")==1 &&
        !Find(list,@"honggo.appearance.material") && !Find(toolbar,@"honggo.appearance.material"),
        @"the observed comment controller installs one material behind its title list and composer");
    if(dockWasVisible)Check(dock.hidden,@"an open comment sheet covers the Dock behind its transparent editor");
    Check([list.backgroundColor isEqual:UIColor.clearColor] && [title.backgroundColor isEqual:UIColor.clearColor] &&
        [toolbar.backgroundColor isEqual:UIColor.clearColor] && !nativeBlur.effect && editor.superview==nativeBlur.contentView,
        @"comment covers and native toolbar blur are cleared without replacing the text field");
    if(@available(iOS 26.0,*)) {
        if(HGNativeGlassConfigured() && !UIAccessibilityIsReduceTransparencyEnabled()) {
            Layout(material);
            UIColor *commentTint=((UIGlassEffect *)material.effect).tintColor;
            CGFloat cta=commentTint ? CGColorGetAlpha(commentTint.CGColor) : 0;
            Check([material.effect isKindOfClass:UIGlassEffect.class] &&
                [[material valueForKey:@"style"] isEqual:@"regular"] &&
                commentTint!=nil && cta>=0.20 && cta<=0.45 &&
                [material.contentView.backgroundColor isEqual:UIColor.clearColor] &&
                [transition.bgView.backgroundColor isEqual:UIColor.clearColor],
                @"comment regular liquid glass keeps balanced density without downgrading to clear or adding a color layer");
        }
    }
    NSString *savedCommentMaterial=HGAppearanceString(@"panels.commentMaterial");
    if (!UIAccessibilityIsReduceTransparencyEnabled()) {
        HGAppearanceSet(@"panels.commentMaterial",@"gaussian",nil);
        [panel viewDidLayoutSubviews];Layout(material);
        CALayer *gaussian=[material valueForKey:@"gaussianBackdrop"];
        Check((gaussian.superlayer==material.layer && gaussian.filters.count==1) ||
            (!gaussian && [material.effect isKindOfClass:UIBlurEffect.class]),@"Gaussian blur samples behind the native comment list");
        HGAppearanceSet(@"panels.commentMaterial",@"frosted",nil);
        [panel viewDidLayoutSubviews];Layout(material);
        BOOL frostedNativeGlass=NO;
        if(@available(iOS 26.0,*)) {
            frostedNativeGlass=HGNativeGlassConfigured() &&
                [material.effect isKindOfClass:UIGlassEffect.class] &&
                ((UIGlassEffect *)material.effect).tintColor!=nil &&
                [[material valueForKey:@"style"] isEqual:@"frosted"];
        }
        BOOL frostedFallback=!HGNativeGlassConfigured() &&
            [material.effect isKindOfClass:UIBlurEffect.class] &&
            [[material valueForKey:@"style"] isEqual:@"blur"];
        Check(!gaussian.superlayer && ![material valueForKey:@"gaussianBackdrop"] &&
            (frostedNativeGlass || frostedFallback) && editor.superview==nativeBlur.contentView,
            @"frosted glass uses genuine 3D frosted Liquid Glass on iOS 26+ (or blur fallback) rather than flat Gaussian blur");
        HGAppearanceSet(@"panels.commentMaterial",savedCommentMaterial,nil);
        [panel viewDidLayoutSubviews];Layout(material);
    }
    FQCShortVideoCommentReplyCell *reply=[[FQCShortVideoCommentReplyCell alloc] initWithFrame:CGRectMake(0,90,width,82)];
    FQCShortVideoCommentSectionFooterView *footer=[[FQCShortVideoCommentSectionFooterView alloc] initWithFrame:CGRectMake(0,172,width,33)];
    UILabel *replyLabel=[[UILabel alloc] initWithFrame:CGRectMake(30,4,140,30)];
    replyLabel.text=@"原回复";
    [reply.contentView addSubview:replyLabel];[list addSubview:reply];[list addSubview:footer];
    UIButton *toggle=[[UIButton alloc] initWithFrame:CGRectMake(30,0,100,33)];
    [toggle setTitle:@"展开" forState:UIControlStateNormal];
    __block NSUInteger taps=0;
    [toggle addAction:[UIAction actionWithHandler:^(UIAction *action){ taps++; }] forControlEvents:UIControlEventTouchUpInside];
    [footer addSubview:toggle];
    [footer setupTheme];
    [reply configTheme:NO];[reply setModel:UIColor.whiteColor];
    Check([footer.backgroundColor isEqual:UIColor.clearColor] && [reply.backgroundColor isEqual:UIColor.clearColor] &&
        [reply.contentView.backgroundColor isEqual:UIColor.clearColor],
        @"the newly mounted collapse footer and expanded reply reapply transparency after native updates");
    [footer setModel:UIColor.systemGray6Color animation:YES];
    [toggle sendActionsForControlEvents:UIControlEventTouchUpInside];
    Check([footer.backgroundColor isEqual:UIColor.clearColor] && taps==1 && [replyLabel.text isEqual:@"原回复"],
        @"changing the footer model keeps the existing toggle action and reply text");
    HGAppearanceSet(@"panels.comment",@NO,nil);
    Check([nativeBlur.effect isKindOfClass:UIBlurEffect.class],@"disabling comment glass restores the native toolbar effect");
    Check(!Find(panel.view,@"honggo.appearance.material"),@"disabling comment glass removes its material");
    Check([list.backgroundColor isEqual:nativeListColor],@"disabling comment glass restores the adaptive native list color");
    Check([toolbar.backgroundColor isEqual:UIColor.whiteColor] && [title.backgroundColor isEqual:UIColor.whiteColor],
        @"disabling comment glass restores the title and toolbar colors");
    Check([footer.backgroundColor isEqual:UIColor.systemGray6Color] && [reply.backgroundColor isEqual:UIColor.whiteColor] &&
        [reply.contentView.backgroundColor isEqual:UIColor.whiteColor] && [transition.bgView.backgroundColor isEqual:scrim],
        @"disabling comment glass restores the latest native footer, reply, and dimmer paints");
    Check([editor.text isEqual:@"保留评论输入"],@"disabling comment glass keeps the original input text");
    if(dockWasVisible)Check(!dock.hidden,@"comment sheet cleanup restores Dock visibility");
    [panel.view removeFromSuperview];[panel removeFromParentViewController];[transition removeFromSuperview];
    HGAppearanceApply(@{@"panels.comment":@YES,@"panels.material":savedMaterial},nil);

    // Floating bottom comment capsule (图五) and detached popup editor card (图六/图七).
    FQCShortVideoBottomToolBar *richBar=[[FQCShortVideoBottomToolBar alloc] initWithFrame:CGRectMake(0,root.bounds.size.height-90,width,90)];
    richBar.backgroundColor=UIColor.whiteColor;
    UIVisualEffectView *barBlur=[[UIVisualEffectView alloc] initWithEffect:[UIBlurEffect effectWithStyle:UIBlurEffectStyleSystemMaterial]];
    barBlur.frame=richBar.bounds;[richBar addSubview:barBlur];
    UIView *barCover=[[UIView alloc] initWithFrame:richBar.bounds];barCover.backgroundColor=UIColor.whiteColor;[richBar addSubview:barCover];
    UIView *barHairline=[[UIView alloc] initWithFrame:CGRectMake(0,0,width,0.5)];barHairline.backgroundColor=UIColor.separatorColor;[richBar addSubview:barHairline];
    UIView *innerPill=[[UIView alloc] initWithFrame:CGRectMake(16,10,width-112,36)];
    innerPill.backgroundColor=UIColor.secondarySystemBackgroundColor;
    UILabel *promptLabel=[[UILabel alloc] initWithFrame:CGRectMake(12,8,width-136,20)];
    promptLabel.text=@"有趣评论千千万，不如你也来一条？";[innerPill addSubview:promptLabel];[richBar addSubview:innerPill];
    UIButton *emojiBtn=[UIButton buttonWithType:UIButtonTypeCustom];
    emojiBtn.frame=CGRectMake(width-44,14,28,28);[richBar addSubview:emojiBtn];
    [root addSubview:richBar];Layout(richBar);
    UIVisualEffectView *floatingBarGlass=(id)Find(richBar,@"honggo.appearance.comment.bar");
    Check(floatingBarGlass && fabs(CGRectGetMinX(floatingBarGlass.frame)-12)<0.01 &&
        fabs(CGRectGetWidth(floatingBarGlass.frame)-(width-24))<0.01 && fabs(CGRectGetHeight(floatingBarGlass.frame)-44)<0.01 &&
        [richBar.backgroundColor isEqual:UIColor.clearColor] && [barCover.backgroundColor isEqual:UIColor.clearColor] &&
        [innerPill.backgroundColor isEqual:UIColor.clearColor] && !barBlur.effect && barHairline.hidden,
        @"comment bottom toolbar floats as an inset 44pt glass capsule while clearing full-width covers and inner pill fill");
    HGAppearanceSet(@"panels.commentInputMaterial",@"blur",nil);Layout(richBar);Layout(floatingBarGlass);
    NSString *expectedBarBlurStyle=HGNativeGlassConfigured() ? @"frosted" : @"blur";
    Class expectedBarBlurClass=HGNativeGlassConfigured() ? NSClassFromString(@"UIGlassEffect") : UIBlurEffect.class;
    Check([[floatingBarGlass valueForKey:@"style"] isEqual:expectedBarBlurStyle] &&
        (UIAccessibilityIsReduceTransparencyEnabled() || [floatingBarGlass.effect isKindOfClass:expectedBarBlurClass]),
        @"comment floating bar switches cleanly to frosted glass style");
    HGAppearanceSet(@"panels.commentFloatingBar",@NO,nil);Layout(richBar);
    Check(!Find(richBar,@"honggo.appearance.comment.bar") && [richBar.backgroundColor isEqual:UIColor.whiteColor] &&
        [innerPill.backgroundColor isEqual:UIColor.secondarySystemBackgroundColor] && barBlur.effect!=nil && !barHairline.hidden,
        @"disabling the floating comment bar restores native full-width toolbar covers, blur and hairline");
    HGAppearanceApply(@{@"panels.commentFloatingBar":@YES,@"panels.commentInputMaterial":@"liquid"},nil);
    [richBar removeFromSuperview];

    FQCShortVideoNewEditorView *popupEditor=[[FQCShortVideoNewEditorView alloc] initWithFrame:root.bounds];
    popupEditor.clipsToBounds=YES;
    UIView *editorScrim=[[UIView alloc] initWithFrame:popupEditor.bounds];
    UIColor *editorScrimColor=[UIColor colorWithWhite:0 alpha:0.35];
    editorScrim.backgroundColor=editorScrimColor;[popupEditor addSubview:editorScrim];
    UIView *slidingBox=[[UIView alloc] initWithFrame:CGRectMake(0,444,width,512)];
    slidingBox.backgroundColor=UIColor.whiteColor;slidingBox.clipsToBounds=YES;[popupEditor addSubview:slidingBox];
    UIView *inputCard=[[UIView alloc] initWithFrame:CGRectMake(0,0,width,164)];
    inputCard.backgroundColor=UIColor.whiteColor;inputCard.clipsToBounds=YES;[slidingBox addSubview:inputCard];
    UITextView *textBox=[[UITextView alloc] initWithFrame:CGRectMake(16,12,width-32,56)];
    textBox.backgroundColor=UIColor.systemGray6Color;[inputCard addSubview:textBox];
    UIView *quickEmoji=[[UIView alloc] initWithFrame:CGRectMake(0,116,width,48)];
    quickEmoji.backgroundColor=UIColor.whiteColor;[inputCard addSubview:quickEmoji];
    [root addSubview:popupEditor];Layout(popupEditor);
    UIVisualEffectView *detachedCardGlass=(id)Find(inputCard,@"honggo.appearance.comment.editor");
    Check(detachedCardGlass && fabs(CGRectGetMinX(detachedCardGlass.frame)-12)<0.01 &&
        fabs(CGRectGetMinY(detachedCardGlass.frame))<0.01 &&
        fabs(CGRectGetWidth(detachedCardGlass.frame)-(width-24))<0.01 && fabs(CGRectGetHeight(detachedCardGlass.frame)-164)<0.01 &&
        fabs(inputCard.transform.ty+16)<0.01 && fabs(textBox.transform.ty-4)<0.01 &&
        !popupEditor.clipsToBounds && !slidingBox.clipsToBounds && !inputCard.clipsToBounds &&
        [slidingBox.backgroundColor isEqual:UIColor.clearColor] && [inputCard.backgroundColor isEqual:UIColor.clearColor] &&
        [textBox.backgroundColor isEqual:UIColor.clearColor] && [editorScrim.backgroundColor isEqual:UIColor.clearColor],
        @"popup comment editor detaches unclipped inside inputCard bounds with 16pt keyboard separation");
    HGAppearanceSet(@"panels.commentInputMaterial",@"blur",nil);Layout(popupEditor);Layout(detachedCardGlass);
    Check([[detachedCardGlass valueForKey:@"style"] isEqual:expectedBarBlurStyle],
        @"detached popup comment editor switches between liquid glass and frosted glass");
    HGAppearanceSet(@"panels.commentDetachedInput",@NO,nil);Layout(popupEditor);
    Check(!Find(inputCard,@"honggo.appearance.comment.editor") && CGAffineTransformIsIdentity(inputCard.transform) &&
        popupEditor.clipsToBounds && slidingBox.clipsToBounds && [inputCard.backgroundColor isEqual:UIColor.whiteColor] &&
        [textBox.backgroundColor isEqual:UIColor.systemGray6Color] && [editorScrim.backgroundColor isEqual:editorScrimColor],
        @"disabling detached comment input restores original edge-to-edge white composer and keyboard alignment");
    HGAppearanceApply(@{@"panels.commentDetachedInput":@YES,@"panels.commentInputMaterial":@"liquid"},nil);
    [popupEditor removeFromSuperview];

    // 7.4.7+ detached comment editor where inputCard is shorter (60pt), positioned at
    // keyboard height (y=460) directly under editor with an inner rounded UITextView box.
    FQCShortVideoNewEditorView *directEditor=[[FQCShortVideoNewEditorView alloc] initWithFrame:root.bounds];
    UIView *directScrim=[[UIView alloc] initWithFrame:directEditor.bounds];
    directScrim.backgroundColor=[UIColor colorWithWhite:0 alpha:0.30];
    [directEditor addSubview:directScrim];
    UIView *directCard=[[UIView alloc] initWithFrame:CGRectMake(0,460,width,60)];
    directCard.backgroundColor=UIColor.whiteColor;directCard.clipsToBounds=YES;
    [directEditor addSubview:directCard];
    UIView *textWrap=[[UIView alloc] initWithFrame:CGRectMake(14,10,width-84,40)];
    textWrap.backgroundColor=UIColor.systemGray6Color;
    UITextView *directText=[[UITextView alloc] initWithFrame:CGRectMake(6,4,width-96,32)];
    directText.backgroundColor=UIColor.systemGray6Color;
    [textWrap addSubview:directText];[directCard addSubview:textWrap];
    [root addSubview:directEditor];Layout(directEditor);
    UIVisualEffectView *directGlass=(id)Find(directCard,@"honggo.appearance.comment.editor");
    Check(directGlass && fabs(CGRectGetMinX(directGlass.frame)-12)<0.01 &&
        fabs(CGRectGetMinY(directGlass.frame))<0.01 &&
        fabs(CGRectGetWidth(directGlass.frame)-(width-24))<0.01 && fabs(CGRectGetHeight(directGlass.frame)-60)<0.01 &&
        fabs(directCard.transform.ty+16)<0.01 && [directCard.backgroundColor isEqual:UIColor.clearColor] &&
        [textWrap.backgroundColor isEqual:UIColor.clearColor] && [directText.backgroundColor isEqual:UIColor.clearColor],
        @"7.4.7 detached comment editor anchored on UITextView floats 16pt above keyboard even when inputCard is 60pt");
    HGAppearanceSet(@"panels.commentDetachedInput",@NO,nil);Layout(directEditor);
    Check(!Find(directCard,@"honggo.appearance.comment.editor") && CGAffineTransformIsIdentity(directCard.transform) &&
        [directCard.backgroundColor isEqual:UIColor.whiteColor] && [textWrap.backgroundColor isEqual:UIColor.systemGray6Color],
        @"disabling detached comment input restores direct-card editor layout and wrapper color");
    HGAppearanceSet(@"panels.commentDetachedInput",@YES,nil);
    [directEditor removeFromSuperview];

    // 7.4.7.32 wide UIControl comment bottom bar (width == barW - 16) and compact 84pt docked editor.
    FQCShortVideoBottomToolBar *wideBar=[[FQCShortVideoBottomToolBar alloc] initWithFrame:CGRectMake(0,root.bounds.size.height-76,width,76)];
    wideBar.backgroundColor=UIColor.whiteColor;
    UIControl *wideTapBox=[[UIControl alloc] initWithFrame:CGRectMake(8,8,width-16,40)];
    wideTapBox.backgroundColor=UIColor.secondarySystemBackgroundColor;
    UILabel *widePrompt=[[UILabel alloc] initWithFrame:CGRectMake(12,10,240,20)];
    widePrompt.text=@"有趣评论千千万，不如你也来一条？";
    [wideTapBox addSubview:widePrompt];[wideBar addSubview:wideTapBox];
    [root addSubview:wideBar];Layout(wideBar);
    Check(Find(wideBar,@"honggo.appearance.comment.bar")!=nil &&
        [wideBar.backgroundColor isEqual:UIColor.clearColor] &&
        [wideTapBox.backgroundColor isEqual:UIColor.clearColor],
        @"7.4.7.32 full-width UIControl comment bottom bar floats as an inset glass capsule");
    [wideBar removeFromSuperview];

    FQCShortVideoNewEditorView *compactEditor=[[FQCShortVideoNewEditorView alloc] initWithFrame:CGRectMake(0,480,width,84)];
    compactEditor.backgroundColor=UIColor.whiteColor;compactEditor.clipsToBounds=YES;
    UITextView *compactText=[[UITextView alloc] initWithFrame:CGRectMake(16,12,width-88,44)];
    compactText.backgroundColor=UIColor.systemGray6Color;
    [compactEditor addSubview:compactText];
    [root addSubview:compactEditor];Layout(compactEditor);
    UIVisualEffectView *compactEditorGlass=(id)Find(compactEditor,@"honggo.appearance.comment.editor");
    Check(compactEditorGlass && fabs(CGRectGetMinX(compactEditorGlass.frame)-12)<0.01 &&
        !compactEditor.clipsToBounds &&
        fabs(compactEditor.transform.ty+16)<0.01 && [compactEditor.backgroundColor isEqual:UIColor.clearColor] &&
        [compactText.backgroundColor isEqual:UIColor.clearColor],
        @"7.4.7.32 compact docked comment editor (<240pt height) detaches unclipped 16pt above the keyboard");
    [compactEditor removeFromSuperview];

    // 7.4.7 comment sheet presented after offscreen layout: viewDidAppear and child surface layout
    // still mount sheet glass and clear FQCShortVideoCommentCell and opaque modal nav wrapper.
    FQVTransitionView *lateTransition=[[FQVTransitionView alloc] initWithFrame:root.bounds];
    lateTransition.backgroundColor=UIColor.blackColor;
    UIView *modalNavView=[[UIView alloc] initWithFrame:CGRectMake(0,root.bounds.size.height-520,width,520)];
    modalNavView.backgroundColor=UIColor.whiteColor;
    [lateTransition addSubview:modalNavView];
    [root addSubview:lateTransition];
    FQCShortVideoCommentListViewController *lateComment=[FQCShortVideoCommentListViewController_hmd_subfix_ new];
    [host addChildViewController:lateComment];[lateComment loadViewIfNeeded];
    lateComment.view.frame=modalNavView.bounds;lateComment.view.backgroundColor=UIColor.whiteColor;
    FQCShortVideoBottomToolBar *lateBar=[[FQCShortVideoBottomToolBar alloc] initWithFrame:CGRectMake(0,430,width,90)];
    lateBar.backgroundColor=UIColor.whiteColor;
    [lateComment.view addSubview:lateBar];
    [modalNavView addSubview:lateComment.view];[lateComment didMoveToParentViewController:host];
    // Trigger ONLY toolbar layout (simulating missed viewDidLayoutSubviews after offscreen init).
    Layout(lateBar);
    Check(Find(lateComment.view,@"honggo.appearance.material")!=nil &&
        [modalNavView.backgroundColor isEqual:UIColor.clearColor],
        @"comment child surface layout attaches sheet material and clears opaque modal nav wrapper even when controller layout did not rerun");
    [lateComment.view removeFromSuperview];[lateComment removeFromParentViewController];
    [lateTransition removeFromSuperview];

    // 1.8.2 regression (real 7.4.7.32 / iOS 27.3 detached comment composer):
    // Sibling FQCShortVideoNewEditorView over Dark comment sheet with CAShapeLayer top-corner
    // mask on slidingBox (tucked 16pt behind keyboard), Light system appearance, and lifted
    // hit-testing above slidingBox.bounds.
    CGFloat rootH=CGRectGetHeight(root.bounds);
    CGFloat kbH=348.0,kbTop=rootH-kbH;
    FQVTransitionView *sibTransition=[[FQVTransitionView alloc] initWithFrame:root.bounds];
    UIView *sibContainer=[[UIView alloc] initWithFrame:CGRectMake(0,382,width,rootH-382)];
    [sibTransition addSubview:sibContainer];[root addSubview:sibTransition];
    FQCShortVideoCommentListViewController *sibComment=[FQCShortVideoCommentListViewController_hmd_subfix_ new];
    [host addChildViewController:sibComment];[sibComment loadViewIfNeeded];
    sibComment.view.frame=sibContainer.bounds;sibComment.view.backgroundColor=UIColor.blackColor;
    sibComment.view.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    FQCShortVideoBottomToolBar *sibBar=[[FQCShortVideoBottomToolBar alloc] initWithFrame:CGRectMake(0,sibContainer.bounds.size.height-90,width,90)];
    [sibComment.view addSubview:sibBar];
    [sibContainer addSubview:sibComment.view];[sibComment didMoveToParentViewController:host];
    Layout(sibComment.view);Layout(sibBar);

    FQCShortVideoNewEditorView *sibEditor=[[FQCShortVideoNewEditorView alloc] initWithFrame:root.bounds];
    UIView *sibScrim=[[UIView alloc] initWithFrame:sibEditor.bounds];
    sibScrim.backgroundColor=[UIColor colorWithWhite:0 alpha:0.35];[sibEditor addSubview:sibScrim];
    UIView *sibSliding=[[UIView alloc] initWithFrame:CGRectMake(0,kbTop-148.0,width,rootH-(kbTop-148.0))];
    sibSliding.backgroundColor=UIColor.whiteColor;sibSliding.clipsToBounds=YES;
    CAShapeLayer *hostTopCornerMask=[CAShapeLayer layer];
    hostTopCornerMask.path=[UIBezierPath bezierPathWithRoundedRect:sibSliding.bounds
        byRoundingCorners:UIRectCornerTopLeft|UIRectCornerTopRight cornerRadii:CGSizeMake(12,12)].CGPath;
    sibSliding.layer.mask=hostTopCornerMask;
    [sibEditor addSubview:sibSliding];
    UIView *sibCard=[[UIView alloc] initWithFrame:CGRectMake(0,0,width,164)];
    sibCard.backgroundColor=UIColor.whiteColor;sibCard.clipsToBounds=YES;
    CAShapeLayer *hostCardMask=[CAShapeLayer layer];
    hostCardMask.path=[UIBezierPath bezierPathWithRect:sibCard.bounds].CGPath;
    sibCard.layer.mask=hostCardMask;
    [sibSliding addSubview:sibCard];
    sibEditor.contentView=sibSliding;sibEditor.inputContainerView=sibCard;
    FQCWTextView *sibText=[[FQCWTextView alloc] initWithFrame:CGRectMake(16,12,width-32,56)];
    sibText.backgroundColor=UIColor.whiteColor;sibText.textColor=UIColor.blackColor;
    sibText.placeholderColor=UIColor.darkGrayColor;
    UILabel *sibPlaceholder=[[UILabel alloc] initWithFrame:CGRectMake(8,8,width-48,20)];
    sibPlaceholder.text=@"有趣评论千千万，不如你也来一条？";
    sibPlaceholder.textColor=[UIColor colorWithWhite:0.35 alpha:1.0];
    [sibText addSubview:sibPlaceholder];
    [sibCard addSubview:sibText];
    FQCShortVideoNewEditorInputInnerRightView *sibInnerRight=[[FQCShortVideoNewEditorInputInnerRightView alloc] initWithFrame:CGRectMake(8,78,156,28)];
    UIImageView *sibIcon=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"photo"]];
    sibIcon.frame=CGRectMake(4,2,24,24);sibIcon.tintColor=UIColor.blackColor;
    UIView *actionRow=[[UIView alloc] initWithFrame:CGRectMake(0,72,width,40)];
    [sibCard addSubview:actionRow];
    sibInnerRight.frame=CGRectMake(8,6,156,28);
    [sibInnerRight addSubview:sibIcon];[actionRow addSubview:sibInnerRight];sibEditor.funcView=sibInnerRight;
    FQCShortVideoNewEditorGradientButton *sibSendBtn=[[FQCShortVideoNewEditorGradientButton alloc] initWithFrame:CGRectMake(width-64,78,56,28)];
    sibSendBtn.frame=CGRectMake(width-64,6,56,28);[actionRow addSubview:sibSendBtn];sibEditor.sendButton=sibSendBtn;
    FQCCommunitySubEmojiPanelView *sibEmojiStrip=[[FQCCommunitySubEmojiPanelView alloc] initWithFrame:CGRectMake(0,116,width,48)];
    sibEmojiStrip.backgroundColor=UIColor.whiteColor;
    UIView *sibHairline=[[UIView alloc] initWithFrame:CGRectMake(0,0,width,0.5)];
    sibHairline.backgroundColor=UIColor.separatorColor;[sibEmojiStrip addSubview:sibHairline];
    [sibCard addSubview:sibEmojiStrip];
    [root addSubview:sibEditor];Layout(sibEditor);
    CGRect kbScreen=[root.window convertRect:CGRectMake(0,kbTop,width,kbH) toWindow:nil];
    [NSNotificationCenter.defaultCenter postNotificationName:UIKeyboardWillShowNotification object:nil
        userInfo:@{UIKeyboardFrameEndUserInfoKey:[NSValue valueWithCGRect:kbScreen]}];
    UIVisualEffectView *sibEditorGlass=(id)Find(sibCard,@"honggo.appearance.comment.editor");
    CGRect sibCardWin=[sibCard convertRect:sibCard.bounds toView:root.window];
    CGFloat phWhite=0,phAlpha=0;
    BOOL phBright=[sibPlaceholder.textColor getWhite:&phWhite alpha:&phAlpha] && phWhite>=0.75;
    BOOL sibInitialClean=sibEditorGlass && sibSliding.layer.mask==nil && sibCard.layer.mask==nil &&
        !sibSliding.layer.masksToBounds && !sibCard.layer.masksToBounds && sibHairline.hidden &&
        sibEditorGlass.overrideUserInterfaceStyle==UIUserInterfaceStyleDark &&
        [sibText.textColor isEqual:UIColor.whiteColor] &&
        [sibText.placeholderColor isEqual:[UIColor colorWithWhite:1.0 alpha:0.60]] &&
        phBright && [sibIcon.tintColor isEqual:UIColor.whiteColor] &&
        fabs(CGRectGetMinY(sibEditorGlass.frame))<0.01 &&
        fabs(CGRectGetHeight(sibEditorGlass.frame)-164.0)<0.01 &&
        fabs(CGRectGetMaxY(sibCardWin)-(kbTop-16.0))<0.5 &&
        CGRectGetMinX(sibInnerRight.frame)>=29.5 &&
        CGRectGetMaxX(sibSendBtn.frame)<=width-29.5 &&
        CGRectGetMinX(sibEmojiStrip.frame)>=12.0 &&
        CGRectGetMaxX(sibEmojiStrip.frame)<=width-12.0;
    UIView *hitTopText=[sibEditor hitTest:CGPointMake(width*0.5,kbTop-156.0) withEvent:nil];
    UIView *hitHeadroom=[sibEditor hitTest:CGPointMake(width*0.5,kbTop-176.0) withEvent:nil];
    UIView *hitOutside=[sibEditor hitTest:CGPointMake(width*0.5,120.0) withEvent:nil];
    UIView *hitKbGap=[sibEditor hitTest:CGPointMake(width*0.5,kbTop-8.0) withEvent:nil];
    BOOL sibHitTestClean=(hitTopText==sibText || [hitTopText isDescendantOfView:sibText]) &&
        hitHeadroom==sibCard && hitOutside==sibScrim && hitKbGap==sibSliding;
    // Simulate host keyboard animation re-applying btd_addCorner: mask and resetting child frames.
    sibSliding.layer.mask=hostTopCornerMask;
    sibInnerRight.frame=CGRectMake(16,6,156,28);
    sibSendBtn.frame=CGRectMake(width-72,6,56,28);
    [NSNotificationCenter.defaultCenter postNotificationName:UIKeyboardWillChangeFrameNotification object:nil
        userInfo:@{UIKeyboardFrameEndUserInfoKey:[NSValue valueWithCGRect:kbScreen]}];
    CGRect sibCardWinAfter=[sibCard convertRect:sibCard.bounds toView:root.window];
    BOOL sibAfterKeyboardClean=sibSliding.layer.mask==nil &&
        sibEditorGlass.overrideUserInterfaceStyle==UIUserInterfaceStyleDark &&
        fabs(CGRectGetMaxY(sibCardWinAfter)-(kbTop-16.0))<0.5 &&
        CGRectGetMinX(sibInnerRight.frame)>=29.5 &&
        CGRectGetMaxX(sibSendBtn.frame)<=width-29.5 &&
        CGRectGetMinX(sibEmojiStrip.frame)>=12.0 &&
        CGRectGetMaxX(sibEmojiStrip.frame)<=width-12.0;
    // 1.9.3/1.9.4 regression: typing makes the host re-layout the composer (card
    // transform reset, btd_addCorner: mask re-applied on slidingBox) via either
    // UITextViewTextDidChangeNotification or FQCWTextView subview layout without
    // any keyboard notification.
    sibSliding.layer.mask=hostTopCornerMask;
    sibCard.transform=CGAffineTransformIdentity;
    sibText.text=@"123";
    [NSNotificationCenter.defaultCenter postNotificationName:UITextViewTextDidChangeNotification object:sibText];
    CGRect sibCardWinTyped=[sibCard convertRect:sibCard.bounds toView:root.window];
    BOOL sibTypingClean=sibSliding.layer.mask==nil && !sibSliding.layer.masksToBounds &&
        fabs(CGRectGetMinY(sibEditorGlass.frame))<0.01 &&
        fabs(CGRectGetMaxY(sibCardWinTyped)-(kbTop-16.0))<0.5;
    // The host can finish positioning after the final text notification.
    for(NSString *draft in @[@"123456",@"123456789",@""]) {
        sibText.text=draft;
        [sibEditor resetContentViewPosition];
        CGRect live=[sibCard convertRect:sibCard.bounds toView:root.window];
        sibTypingClean &= fabs(CGRectGetMaxY(live)-(kbTop-16))<0.5;
    }
    // Also verify FQCWTextView subview layout alone restores unclipped lift.
    sibSliding.layer.mask=hostTopCornerMask;
    sibCard.transform=CGAffineTransformIdentity;
    [sibText setNeedsLayout];[sibText layoutIfNeeded];
    CGRect sibCardWinRelayout=[sibCard convertRect:sibCard.bounds toView:root.window];
    sibTypingClean &= sibSliding.layer.mask==nil && !sibSliding.layer.masksToBounds &&
        fabs(CGRectGetMaxY(sibCardWinRelayout)-(kbTop-16.0))<0.5;
    if(!sibTypingClean)NSLog(@"COMMENT_TYPING mask=%@ card=%@ relayout=%@ kbTop=%.1f",sibSliding.layer.mask,
        NSStringFromCGRect(sibCardWinTyped),NSStringFromCGRect(sibCardWinRelayout),kbTop);
    sibAfterKeyboardClean &= sibTypingClean;
    if(UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPhone) {
        // 7.5.1.33: full-screen KVO editor, 164pt card, 348pt keyboard.
        CGRect box=sibSliding.frame;box.origin.y=kbTop-164;sibSliding.frame=box;
        for(NSUInteger i=0;i<10;i++) {
            [sibEditor setupLayout];
            CGRect live=[sibCard convertRect:sibCard.bounds toView:root.window];
            sibAfterKeyboardClean &= fabs(CGRectGetMaxY(live)-(kbTop-16))<0.5 &&
                fabs(sibCard.transform.ty+16)<0.5 && [sibText.text isEqual:@""];
        }
    }
    HGAppearanceSet(@"panels.commentDetachedInput",@NO,nil);Layout(sibEditor);
    CGFloat phRestoredWhite=0,phRestoredAlpha=0;
    BOOL phRestored=[sibPlaceholder.textColor getWhite:&phRestoredWhite alpha:&phRestoredAlpha] && fabs(phRestoredWhite-0.35)<0.02;
    BOOL sibRestored=(sibSliding.layer.mask==hostTopCornerMask) && (sibCard.layer.mask==hostCardMask) &&
        CGAffineTransformIsIdentity(sibCard.transform) &&
        CGAffineTransformIsIdentity(sibEmojiStrip.transform) && !sibHairline.hidden &&
        [sibText.textColor isEqual:UIColor.blackColor] &&
        [sibText.placeholderColor isEqual:UIColor.darkGrayColor] &&
        phRestored && [sibIcon.tintColor isEqual:UIColor.blackColor];
    HGAppearanceSet(@"panels.commentDetachedInput",@YES,nil);
    [NSNotificationCenter.defaultCenter postNotificationName:UIKeyboardDidHideNotification object:nil];
    [sibEditor removeFromSuperview];
    [sibComment.view removeFromSuperview];[sibComment removeFromParentViewController];
    [sibTransition removeFromSuperview];
    Check(sibInitialClean && sibHitTestClean && sibAfterKeyboardClean && sibRestored,
        @"sibling detached comment editor strips host CAShapeLayer masks, maintains 16pt keyboard clearance, routes lifted hit-tests to UITextView, inherits Dark sheet ink/icons, and restores cleanly");

    // 1.9.4 regression: detached editor mounted inside a clipped sticky-top comment
    // container (>420pt tall) below the shrunk video unclips that ancestor when the
    // lifted glass card crosses its top edge and restores clipsToBounds when disabled.
    UIView *stickyHost=[[UIView alloc] initWithFrame:CGRectMake(0,kbTop-148.0,width,rootH-(kbTop-148.0))];
    stickyHost.clipsToBounds=YES;
    FQCShortVideoNewEditorView *stickyEditor=[[FQCShortVideoNewEditorView alloc] initWithFrame:stickyHost.bounds];
    UIView *stickyCard=[[UIView alloc] initWithFrame:CGRectMake(0,0,width,164)];
    stickyCard.clipsToBounds=YES;
    FQCWTextView *stickyText=[[FQCWTextView alloc] initWithFrame:CGRectMake(16,12,width-32,56)];
    [stickyCard addSubview:stickyText];[stickyEditor addSubview:stickyCard];
    [stickyHost addSubview:stickyEditor];[root addSubview:stickyHost];
    [NSNotificationCenter.defaultCenter postNotificationName:UIKeyboardWillShowNotification object:nil
        userInfo:@{UIKeyboardFrameEndUserInfoKey:[NSValue valueWithCGRect:kbScreen]}];
    Layout(stickyEditor);
    BOOL stickyUnclipped=!stickyHost.clipsToBounds && !stickyHost.layer.masksToBounds &&
        !stickyCard.clipsToBounds && Find(stickyCard,@"honggo.appearance.comment.editor")!=nil;
    HGAppearanceSet(@"panels.commentDetachedInput",@NO,nil);Layout(stickyEditor);
    BOOL stickyRestored=stickyHost.clipsToBounds && stickyCard.clipsToBounds &&
        Find(stickyCard,@"honggo.appearance.comment.editor")==nil;
    HGAppearanceSet(@"panels.commentDetachedInput",@YES,nil);
    [NSNotificationCenter.defaultCenter postNotificationName:UIKeyboardDidHideNotification object:nil];
    [stickyHost removeFromSuperview];
    Check(stickyUnclipped && stickyRestored,
        @"detached comment editor unclips tall sticky-top ancestor containers when lifted above their top edge and restores clipping cleanly");

    // iPad landscape split-view comment panel ([790, 0, 390, 820] inside 1180x820 window,
    // hosted by FQVSplitViewBackgroundViewController -> FQVSplitSecondaryViewController without FQVTransitionView):
    UIWindow *splitWin=HGPlaybackFixtureWindow(root,CGSizeMake(1180,820));
    FQVSplitViewBackgroundViewController *splitBg=[FQVSplitViewBackgroundViewController new];
    splitBg.view=[[UIView alloc] initWithFrame:splitWin.bounds];
    splitBg.view.backgroundColor=UIColor.clearColor;
    [splitWin.rootViewController addChildViewController:splitBg];
    [splitWin.rootViewController.view addSubview:splitBg.view];
    [splitBg didMoveToParentViewController:splitWin.rootViewController];
    FQCShortVideoCommentListViewController *splitComment=[FQCShortVideoCommentListViewController_hmd_subfix_ new];
    [splitComment loadViewIfNeeded];
    splitComment.view.frame=CGRectMake(0,0,390,820);
    splitComment.view.backgroundColor=UIColor.whiteColor;
    UILabel *splitCommentText=[[UILabel alloc] initWithFrame:CGRectMake(69,42,305,31)];
    splitCommentText.text=@"这个剧一看就是制作精良";
    splitCommentText.textColor=[UIColor colorWithWhite:0.10 alpha:1.0];
    [splitComment.view addSubview:splitCommentText];
    FQCShortVideoBottomToolBar *splitToolbar=[[FQCShortVideoBottomToolBar alloc] initWithFrame:CGRectMake(0,739,390,81)];
    splitToolbar.backgroundColor=UIColor.whiteColor;
    UIControl *splitTapBox=[[UIControl alloc] initWithFrame:CGRectMake(16,10,256,36)];
    splitTapBox.backgroundColor=UIColor.secondarySystemBackgroundColor;
    [splitToolbar addSubview:splitTapBox];
    [splitComment.view addSubview:splitToolbar];
    FQVSplitSecondaryViewController *splitSecondary=[[FQVSplitSecondaryViewController alloc] initWithRootViewController:splitComment];
    splitSecondary.navigationBarHidden=YES;
    [splitBg addChildViewController:splitSecondary];
    [splitSecondary loadViewIfNeeded];
    splitSecondary.view.frame=CGRectMake(790,0,390,820);
    [splitBg.view addSubview:splitSecondary.view];
    [splitSecondary didMoveToParentViewController:splitBg];
    [splitSecondary beginAppearanceTransition:YES animated:NO];
    [splitSecondary endAppearanceTransition];
    [splitWin layoutIfNeeded];
    Layout(splitSecondary.view);
    splitSecondary.view.backgroundColor=UIColor.whiteColor;
    [splitSecondary viewDidLayoutSubviews];
    [splitComment viewDidLayoutSubviews];
    Layout(splitToolbar);
    CGFloat splitR=0,splitG=0,splitB=0,splitA=0;
    [[splitCommentText.textColor resolvedColorWithTraitCollection:splitComment.view.traitCollection]
        getRed:&splitR green:&splitG blue:&splitB alpha:&splitA];
    BOOL splitExpectsDarkClear=HGNativeGlassConfigured() && !UIAccessibilityIsReduceTransparencyEnabled();
    BOOL splitGlassInstalled=Find(splitComment.view,@"honggo.appearance.material")!=nil &&
        Find(splitToolbar,@"honggo.appearance.comment.bar")!=nil &&
        [splitSecondary.view.backgroundColor isEqual:UIColor.clearColor] &&
        (!splitExpectsDarkClear || (splitComment.view.overrideUserInterfaceStyle==UIUserInterfaceStyleDark &&
            (0.2126*splitR+0.7152*splitG+0.0722*splitB)>0.75));
    HGAppearanceSet(@"panels.comment",@NO,nil);
    CGFloat restoredR=0,restoredG=0,restoredB=0,restoredA=0;
    [[splitCommentText.textColor resolvedColorWithTraitCollection:splitComment.view.traitCollection]
        getRed:&restoredR green:&restoredG blue:&restoredB alpha:&restoredA];
    BOOL splitGlassRestored=Find(splitComment.view,@"honggo.appearance.material")==nil &&
        [splitSecondary.view.backgroundColor isEqual:UIColor.whiteColor] &&
        [splitComment.view.backgroundColor isEqual:UIColor.whiteColor] &&
        (0.2126*restoredR+0.7152*restoredG+0.0722*restoredB)<0.20;
    if(!(splitGlassInstalled && splitGlassRestored))
        NSLog(@"SPLIT_DIAG win=%@ frame=%@ mat=%@ bar=%@ secBg=%@ comBg=%@ style=%ld lum=%.3f/%.3f",
            splitComment.view.window,NSStringFromCGRect([splitComment.view convertRect:splitComment.view.bounds toView:splitWin]),
            Find(splitComment.view,@"honggo.appearance.material"),Find(splitToolbar,@"honggo.appearance.comment.bar"),
            splitSecondary.view.backgroundColor,splitComment.view.backgroundColor,
            (long)splitComment.view.overrideUserInterfaceStyle,
            0.2126*splitR+0.7152*splitG+0.0722*splitB,0.2126*restoredR+0.7152*restoredG+0.0722*restoredB);
    HGAppearanceSet(@"panels.comment",@YES,nil);
    [splitSecondary willMoveToParentViewController:nil];
    [splitSecondary.view removeFromSuperview];
    [splitSecondary removeFromParentViewController];
    [splitBg willMoveToParentViewController:nil];
    [splitBg.view removeFromSuperview];
    [splitBg removeFromParentViewController];
    splitWin.hidden=YES;
    Check(splitGlassInstalled && splitGlassRestored,
        @"iPad landscape split-view comment pane installs full-height Liquid Glass, clears FQVSplitSecondaryViewController wrappers, converts dark text to light ink, and restores cleanly");
}
static void RunFeedShareRouteChecks(void) {
    SSShortVideoRightInteractionShareViewManager *manager=[SSShortVideoRightInteractionShareViewManager new];
    id tappedView=[NSObject new];
    [manager shareViewDidClick:tappedView];
    Check(manager.receivedView==tappedView && manager.requestedMode==1 && [SSShortVideoSharePanelPresenter presentationMode]==2,
        @"feed share keeps the original action and uses the native fallback within that action only");
    HGAFixtureShareMode=0;
    [manager shareViewDidClick:tappedView];
    Check(manager.requestedMode==0,@"existing legacy share mode remains available");
    HGAFixtureShareMode=2;
    HGAppearanceSet(@"panels.share",@NO,nil);
    [manager shareViewDidClick:tappedView];
    Check(manager.requestedMode==2,@"disabling share appearance restores the existing Compose route");
    HGAppearanceSet(@"panels.share",@YES,nil);
}
static BOOL HGAWriteModulePreview(UIView *view,NSString *filename) {
    Layout(view);
    for(UIView *child in view.subviews)Layout(child);
    [CATransaction flush];
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat defaultFormat];
    format.scale=2;format.opaque=NO;format.preferredRange=UIGraphicsImageRendererFormatRangeStandard;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:view.bounds.size format:format];
    __block BOOL captured=NO;
    UIImage *image=[renderer imageWithActions:^(UIGraphicsImageRendererContext *context){
        captured=[view drawViewHierarchyInRect:view.bounds afterScreenUpdates:YES];
    }];
    NSURL *directory=[NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    [NSFileManager.defaultManager createDirectoryAtURL:directory withIntermediateDirectories:YES attributes:nil error:nil];
    return captured && [UIImagePNGRepresentation(image) writeToURL:[directory URLByAppendingPathComponent:filename] atomically:YES];
}
static BOOL HGASaveActionPreview(UIView *root) {
    NSDictionary *before=HGAppearanceValues();
    NSMutableDictionary *layout=[NSMutableDictionary dictionary];
    for(NSString *role in @[@"like",@"collect",@"comment",@"share"]){
        layout[[@"layout." stringByAppendingFormat:@"%@.x",role]]=@0;
        layout[[@"layout." stringByAppendingFormat:@"%@.y",role]]=@0;
        layout[[@"layout." stringByAppendingFormat:@"%@.scale",role]]=@1;
        layout[[@"layout." stringByAppendingFormat:@"%@.hidden",role]]=@NO;
    }
    HGAppearanceApply(layout,nil);
    UIView *canvas=[[UIView alloc] initWithFrame:CGRectMake(8,100,160,348)];
    canvas.backgroundColor=[UIColor colorWithWhite:0.1 alpha:1];[root addSubview:canvas];
    NSArray *classes=@[SSShortVideoRightInteractionCollectView.class,SSShortVideoRightInteractionCommentView.class,
        SSShortVideoRightInteractionLikeView.class,SSShortVideoRightInteractionShareView.class];
    NSArray *counts=@[@"10.1万",@"572",@"2万",@"1256"];
    for(NSUInteger i=0;i<classes.count;i++) {
        HGAActionFixture *view=[[classes[i] alloc] initWithFrame:CGRectMake(57,14+i*82,46,62)];
        if([view isKindOfClass:SSShortVideoRightInteractionLikeView.class])
            ((SSShortVideoRightInteractionLikeView *)view).model=[SSShortVideoRightInteractionLikeModel new];
        view.iconImageView.frame=CGRectMake(8,4,30,30);view.iconImageView.tintColor=UIColor.systemBlueColor;
        view.countLabel.frame=CGRectMake(-4,44,54,18);view.countLabel.text=counts[i];
        view.countLabel.font=[UIFont systemFontOfSize:12];view.countLabel.textColor=UIColor.whiteColor;view.countLabel.textAlignment=NSTextAlignmentCenter;
        [canvas addSubview:view];Layout(view);
    }
    BOOL saved=HGAWriteModulePreview(canvas,@"action-preview.png");
    [canvas removeFromSuperview];HGAppearanceApply(before,nil);return saved;
}

static BOOL HGAIconHasOnlyNeutralPixels(UIImage *image) {
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat defaultFormat];
    format.scale=1;format.opaque=NO;format.preferredRange=UIGraphicsImageRendererFormatRangeStandard;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(40,40) format:format];
    UIImage *rendered=[renderer imageWithActions:^(UIGraphicsImageRendererContext *context){[image drawInRect:CGRectMake(2,2,36,36)];}];
    uint8_t pixels[40*40*4]={0};CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef context=CGBitmapContextCreate(pixels,40,40,8,40*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);if(!context || !rendered.CGImage){if(context)CGContextRelease(context);return NO;}
    CGContextDrawImage(context,CGRectMake(0,0,40,40),rendered.CGImage);CGContextRelease(context);
    NSUInteger visible=0;
    for(NSUInteger i=0;i<40*40;i++) {
        const uint8_t *pixel=pixels+i*4;
        if(pixel[3]<180)continue;visible++;
        if(fabs((double)pixel[0]-(double)pixel[1])>4 || fabs((double)pixel[1]-(double)pixel[2])>4)return NO;
    }
    return visible>20;
}
static uint8_t HGAActionPixelAlpha(UIImage *image,CGFloat x,CGFloat y) {
    CGImageRef source=image.CGImage;
    if(!source)return 0;
    CGRect pixelRect=CGRectMake(floor(x*image.scale),floor(y*image.scale),1,1);
    CGImageRef pixelImage=CGImageCreateWithImageInRect(source,pixelRect);
    if(!pixelImage)return 0;
    uint8_t pixel[4]={0};
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef context=CGBitmapContextCreate(pixel,1,1,8,4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);
    if(context){CGContextDrawImage(context,CGRectMake(0,0,1,1),pixelImage);CGContextRelease(context);}
    CGImageRelease(pixelImage);
    return pixel[3];
}
static void RunActionIconChoices(UIView *root) {
    NSDictionary *saved=HGAppearanceValues();
    NSMutableArray<HGAActionFixture *> *controls=[NSMutableArray array];
    NSArray *classes=@[SSShortVideoRightInteractionCollectView.class,SSShortVideoRightInteractionCommentView.class,
        SSShortVideoRightInteractionLikeView.class,SSShortVideoRightInteractionShareView.class];
    for(Class type in classes) {
        HGAActionFixture *control=[[type alloc] initWithFrame:CGRectMake(18+50*controls.count,170,46,62)];
        if([control isKindOfClass:SSShortVideoRightInteractionLikeView.class])
            ((SSShortVideoRightInteractionLikeView *)control).model=[SSShortVideoRightInteractionLikeModel new];
        [root addSubview:control];
        [controls addObject:control];
    }
    HGAppearanceApply(@{@"enabled":@YES,@"player.rightGlass":@YES,@"player.actionStyle":@"flat"},nil);
    BOOL flatActions=YES;
    for(HGAActionFixture *action in controls) {
        Layout(action);
        [action sendActionsForControlEvents:UIControlEventTouchUpInside];
        UIVisualEffectView *plate=(id)Find(action,@"honggo.appearance.material");
        Layout(plate);
        flatActions &= plate && !plate.effect && !plate.userInteractionEnabled && !action.iconImageView.image.isSymbolImage &&
            HGAActionPixelAlpha(action.iconImageView.image,13,15)>230 &&
            [action.countLabel.text isEqual:@"123"] && action.taps==1;
    }
    Check(flatActions,@"flat actions draw filled glyphs on a neutral disc and retain their host counts and taps");
    SSShortVideoRightInteractionLikeView *like=(id)controls[2];
    UIImage *unselected=like.iconImageView.image;
    like.model.isLiked=YES; Layout(like);
    Check(![unselected isEqual:like.iconImageView.image] && [like.iconImageView.tintColor isEqual:UIColor.systemPinkColor],
        @"the flat heart follows the current liked state");
    HGAppearanceSet(@"player.actionStyle",@"glass",nil);
    Layout(like);
    Check(Count(like,@"honggo.appearance.material")==1 && ![like.iconImageView.tintColor isEqual:UIColor.systemPinkColor],
        @"returning to glass restores the host glyph when custom icons are off");
    for(UIView *control in controls)[control removeFromSuperview];
    HGAppearanceApply(saved,nil);
}
static void RunRightRailSizing(UIView *root) {
    NSDictionary *saved=HGAppearanceValues();
    NSArray<NSString *> *roles=@[@"collect",@"comment",@"like",@"share"];
    NSArray *classes=@[SSShortVideoRightInteractionCollectView.class,SSShortVideoRightInteractionCommentView.class,
        SSShortVideoRightInteractionLikeView.class,SSShortVideoRightInteractionShareView.class];
    NSMutableArray<FQVShortVideoPlayerCellView *> *canvases=[NSMutableArray array];
    NSMutableArray<SSShortVideoRightInteractionView *> *rails=[NSMutableArray array];
    NSMutableArray<NSArray<HGAActionFixture *> *> *groups=[NSMutableArray array];
    SSShortVideoOutterSeriesLeftContainerView *metadata=nil;
    UIView *homeInfo=nil;
    for(NSUInteger page=0;page<2;page++) {
        FQVShortVideoPlayerCellView *canvas=[[FQVShortVideoPlayerCellView alloc] initWithFrame:CGRectMake(0,84,402,700)];
        [root addSubview:canvas];[canvases addObject:canvas];
        UIView *info=[[NSClassFromString(page==0 ? @"SSShortVideoOutterSeriesInfoView" : @"FQVShortVideoBaseInfoView") alloc]
            initWithFrame:canvas.bounds];
        [canvas addSubview:info];
        if(page==0) {
            homeInfo=info;
            metadata=[[SSShortVideoOutterSeriesLeftContainerView alloc] initWithFrame:CGRectMake(16,490,274,80)];
            [info addSubview:metadata];
        }
        SSShortVideoRightInteractionView *rail=[[SSShortVideoRightInteractionView alloc]
            initWithFrame:CGRectMake(344,240+45*page,46,284)];
        [info addSubview:rail];[rails addObject:rail];
        NSMutableArray<HGAActionFixture *> *actions=[NSMutableArray array];
        for(NSUInteger j=0;j<classes.count;j++) {
            CGFloat width=page==0 ? 46 : 38;
            HGAActionFixture *action=[[classes[j] alloc] initWithFrame:CGRectMake(0,74*j,width,62)];
            if([action isKindOfClass:SSShortVideoRightInteractionLikeView.class])
                ((SSShortVideoRightInteractionLikeView *)action).model=[SSShortVideoRightInteractionLikeModel new];
            action.iconImageView.frame=CGRectMake((width-30)/2,4,30,30);
            [rail addSubview:action];[actions addObject:action];
        }
        [groups addObject:actions];
    }
    @try {
        BOOL consistent=YES;
        for(NSString *style in @[@"glass",@"flat"]) {
            for(NSNumber *setting in @[@(1-0.35*(50-39)/49),@1.4]) {
                NSMutableDictionary *patch=[@{@"enabled":@YES,@"glass.enabled":@YES,@"player.rightGlass":@YES,@"player.actionStyle":style,
                    @"player.collectGlyph":@"star",@"layout.info.x":@(-22),@"layout.info.y":@19,@"layout.info.scale":@0.8}
                    mutableCopy];
                for(NSString *role in roles) {
                    NSString *prefix=[@"layout." stringByAppendingString:role];
                    patch[[prefix stringByAppendingString:@".x"]]=@12.8;
                    patch[[prefix stringByAppendingString:@".y"]]=@0;
                    patch[[prefix stringByAppendingString:@".scale"]]=setting;
                    patch[[prefix stringByAppendingString:@".hidden"]]=@NO;
                }
                consistent &= HGAppearanceApply(patch,nil);
                Layout(homeInfo);Layout(metadata);
                for(NSUInteger page=0;page<groups.count;page++) {
                    Layout(rails[page]);
                    for(HGAActionFixture *action in groups[page]) {
                        Layout(action);
                        CGAffineTransform expected=action.transform;
                        Layout(action);
                        UIView *disc=Find(action,@"honggo.appearance.material");
                        if(!disc){consistent=NO;continue;}
                        CGRect plate=[disc convertRect:disc.bounds toView:canvases[page]];
                        CGFloat right=CGRectGetMaxX(canvases[page].bounds)-canvases[page].safeAreaInsets.right;
                        consistent &= fabs(CGRectGetWidth(plate)-44*setting.doubleValue)<0.05 &&
                            CGRectGetMaxX(plate)<=right-12+0.05 &&
                            CGAffineTransformEqualToTransform(action.transform,expected);
                    }
                }
                consistent &= CGAffineTransformIsIdentity(homeInfo.transform) &&
                    fabs(metadata.transform.a-0.8)<0.01 && fabs(metadata.transform.tx+22)<0.01;
            }
        }
        Check(consistent,@"Home and full-series action sizes agree at both settings and leave room at the right edge");
        BOOL nativeTaps=YES;
        for(NSUInteger page=0;page<groups.count;page++) {
            for(NSUInteger j=0;j<roles.count;j++) {
                HGAppearanceSet([NSString stringWithFormat:@"layout.%@.x",roles[j]],@(-30),nil);
                HGAActionFixture *action=groups[page][j];
                Layout(action);
                CGPoint tap=[action convertPoint:CGPointMake(2,20) toView:rails[page]];
                UIView *hit=[rails[page] hitTest:tap withEvent:nil];
                nativeTaps &= tap.x<0 && hit && (hit==action || [hit isDescendantOfView:action]);
            }
        }
        Check(nativeTaps,@"offset rail actions still hit their native control or native subview");
        HGAppearanceSet(@"enabled",@NO,nil);
        BOOL restored=CGAffineTransformIsIdentity(metadata.transform);
        for(NSArray<HGAActionFixture *> *actions in groups)
            for(HGAActionFixture *action in actions)
                restored &= CGAffineTransformIsIdentity(action.transform);
        Check(restored,@"disabling appearance returns both action rails and the Home metadata to native geometry");
    }@finally {
        for(UIView *canvas in canvases)[canvas removeFromSuperview];
        HGAppearanceApply(saved,nil);
    }
}

static void RunActionShareAppearanceChecks(SSTabBarController *host) {
    UIView *root=host.view;
    NSDictionary *before=HGAppearanceValues();
    HGAppearanceApply(@{@"enabled":@YES,@"player.actionStyle":@"flat",
        @"player.rightGlass":@YES,@"panels.longpress":@YES,@"panels.share":@YES,
        @"panels.material":@"regular",@"panels.opacity":@0.28},nil);
    SSShortVideoRightInteractionCommentView *comment=[[SSShortVideoRightInteractionCommentView alloc] initWithFrame:CGRectMake(20,100,46,62)];
    comment.iconImageView.tintColor=UIColor.systemBlueColor;comment.iconImageView.contentMode=UIViewContentModeScaleToFill;
    UIImageSymbolConfiguration *nativeConfiguration=[UIImageSymbolConfiguration configurationWithPointSize:32 weight:UIImageSymbolWeightHeavy];
    comment.iconImageView.preferredSymbolConfiguration=nativeConfiguration;
    UIImage *nativeImage=comment.iconImageView.image;
    CGRect touchFrame=comment.frame,countFrame=comment.countLabel.frame;
    [root addSubview:comment];Layout(comment);
    @try {
        Check([comment.iconImageView.tintColor isEqual:UIColor.whiteColor] &&
            comment.iconImageView.image.renderingMode==UIImageRenderingModeAlwaysOriginal &&
            HGAIconHasOnlyNeutralPixels(comment.iconImageView.image),
            @"right action glyphs render neutral white over the glass");
        Check(comment.iconImageView.contentMode==UIViewContentModeScaleAspectFit &&
            CGRectEqualToRect(comment.frame,touchFrame) && CGRectEqualToRect(comment.countLabel.frame,countFrame),
            @"solid glyph proportions preserve the native action and count geometry");
        UIView *material=Find(comment,@"honggo.appearance.material");
        CGRect glyph=[comment.iconImageView convertRect:comment.iconImageView.bounds toView:comment];
        Check(material && fabs(material.bounds.size.width-44)<0.01 &&
            MAX(glyph.size.width,glyph.size.height)>24 && CGRectContainsRect(CGRectInset(material.frame,5,0),glyph) &&
            !material.userInteractionEnabled && material.alpha==1,
            @"right actions leave visible glass around a readable glyph without taking over native touches");
        [comment sendActionsForControlEvents:UIControlEventTouchUpInside];
        Check(comment.taps==1,@"redrawn right action still delivers one original tap");
        for(NSUInteger i=0;i<8;i++)Layout(comment);
        Check(Count(comment,@"honggo.appearance.material")==1 && HGAIconHasOnlyNeutralPixels(comment.iconImageView.image),
            @"right action reuse keeps a single surface and stable neutral rendering");
        HGAppearanceSet(@"player.actionStyle",@"glass",nil);
        Check([comment.iconImageView.tintColor isEqual:UIColor.systemBlueColor] &&
            comment.iconImageView.contentMode==UIViewContentModeScaleToFill &&
            [comment.iconImageView.preferredSymbolConfiguration isEqual:nativeConfiguration] &&
            ImageContentEqual(comment.iconImageView.image,nativeImage),
            @"disabling redrawn icons restores native tint content mode symbol configuration and image");
    }@finally {[comment removeFromSuperview];HGAppearanceSet(@"player.actionStyle",@"flat",nil);}

    // A real action image view can be rectangular even when its hit owner is
    // square. Verify that its long edge cannot balloon into the count/dock.
    SSShortVideoRightInteractionShareView *share=[[SSShortVideoRightInteractionShareView alloc] initWithFrame:CGRectMake(76,100,46,62)];
    share.iconImageView.frame=CGRectMake(14,2,18,36);
    CGRect shareTouch=share.frame,shareCount=share.countLabel.frame;
    [root addSubview:share];Layout(share);
    @try {
        CGRect iconRect=[share.iconImageView convertRect:share.iconImageView.bounds toView:share];
        UIView *material=Find(share,@"honggo.appearance.material");
        Check(fabs(material.bounds.size.width-44)<0.01 && MAX(iconRect.size.width,iconRect.size.height)<=26.33 &&
            CGRectEqualToRect(share.frame,shareTouch) && CGRectEqualToRect(share.countLabel.frame,shareCount),
            @"tall native action icon fits the requested longest edge without moving count or hit owner");
        CGAffineTransform first=share.iconImageView.transform;
        for(NSUInteger i=0;i<8;i++)Layout(share);
        Check(CGAffineTransformEqualToTransform(first,share.iconImageView.transform),
            @"rectangular right-action icon scale stays stable across native reuse");
        share.bounds=CGRectMake(0,0,36,62);Layout(share);
        iconRect=[share.iconImageView convertRect:share.iconImageView.bounds toView:share];
        Check(CGRectContainsRect(share.bounds,material.frame) && fabs(material.bounds.size.width-36)<0.01 &&
            MAX(iconRect.size.width,iconRect.size.height)<=23.05,
            @"narrow host buttons keep the glass and padded glyph inside their owner");
        HGAppearanceSet(@"player.actionStyle",@"glass",nil);
        Check(CGAffineTransformIsIdentity(share.iconImageView.transform),
            @"disabling rectangular icon styling restores the native image transform");
    }@finally {
        [share removeFromSuperview];HGAppearanceSet(@"player.actionStyle",@"flat",nil);
    }
    RunActionIconChoices(root);
    RunRightRailSizing(root);
    Check(HGASaveActionPreview(root),@"controlled UIKit right-action preview renders to PNG for visual review");

    FQVShortVideoSettingsViewController_hmd_subfix_ *panel=[FQVShortVideoSettingsViewController_hmd_subfix_ new];
    [host addChildViewController:panel];[panel loadViewIfNeeded];
    panel.view.frame=CGRectMake(0,root.bounds.size.height-500,root.bounds.size.width,500);panel.view.backgroundColor=UIColor.grayColor;
    panel.view.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    panel.view.layer.cornerRadius=6;panel.view.layer.maskedCorners=kCALayerMinXMaxYCorner;panel.view.clipsToBounds=YES;
    FQVTransitionView *transition=[[FQVTransitionView alloc] initWithFrame:root.bounds];
    UIColor *darkSurround=[UIColor colorWithWhite:0.09 alpha:1];
    transition.backgroundColor=darkSurround;
    transition.bgView=[[UIView alloc] initWithFrame:transition.bounds];
    UIColor *scrim=[UIColor.blackColor colorWithAlphaComponent:0.32];
    transition.bgView.backgroundColor=scrim;
    [transition addSubview:transition.bgView];
    UIButton *outsideTap=[UIButton buttonWithType:UIButtonTypeCustom];outsideTap.frame=transition.bounds;
    [transition addSubview:outsideTap];

    UIBlurEffect *hostBlur=[UIBlurEffect effectWithStyle:UIBlurEffectStyleDark];
    panel.useBlurBackground=YES;
    panel.blurView=[[UIVisualEffectView alloc] initWithEffect:hostBlur];panel.blurView.frame=panel.view.bounds;
    panel.effectViewContentView=[[UIView alloc] initWithFrame:panel.view.bounds];
    UIColor *hostTint=[UIColor.whiteColor colorWithAlphaComponent:0.45];
    panel.effectViewContentView.backgroundColor=hostTint;
    [panel.blurView.contentView addSubview:panel.effectViewContentView];[panel.view addSubview:panel.blurView];
    UITableView *table=[[UITableView alloc] initWithFrame:CGRectMake(0,28,panel.view.bounds.size.width,472) style:UITableViewStyleInsetGrouped];
    panel.tableView=table;
    UIView *tableBacking=[UIView new];
    UIColor *tableMatte=[UIColor colorWithWhite:0.14 alpha:0.44];
    tableBacking.backgroundColor=tableMatte;table.backgroundView=tableBacking;
    table.backgroundColor=UIColor.grayColor;[panel.view addSubview:table];
    SSShortVideoMorePanelShareHeaderView *header=[[SSShortVideoMorePanelShareHeaderView alloc] initWithFrame:CGRectMake(0,0,panel.view.bounds.size.width,98)];
    header.backgroundColor=UIColor.whiteColor;table.tableHeaderView=header;
    SSShortVideoMorePanelShareHeaderCell *cell=[[SSShortVideoMorePanelShareHeaderCell alloc] initWithFrame:CGRectMake(100,8,52,70)];
    cell.iconBackgroundView=[[UIView alloc] initWithFrame:CGRectMake(0,0,52,52)];
    cell.iconBackgroundView.backgroundColor=UIColor.systemGreenColor;
    UIImage *nativeIcon=[[UIImage systemImageNamed:@"bubble.left.and.bubble.right.fill"] imageWithRenderingMode:UIImageRenderingModeAlwaysOriginal];
    cell.iconView=[[UIImageView alloc] initWithImage:nativeIcon];cell.iconView.frame=CGRectMake(12,12,28,28);
    cell.iconView.tintColor=UIColor.systemBlueColor;
    [cell.contentView addSubview:cell.iconBackgroundView];[cell.contentView addSubview:cell.iconView];[header addSubview:cell];
    UILabel *destinationLabel=[[UILabel alloc] initWithFrame:CGRectMake(4,54,48,16)];
    destinationLabel.text=@"分享";destinationLabel.textColor=UIColor.blackColor;
    [cell.contentView addSubview:destinationLabel];
    UIView *selection=[[UIView alloc] initWithFrame:CGRectMake(170,8,42,24)];selection.backgroundColor=UIColor.whiteColor;
    UILabel *selectionLabel=[[UILabel alloc] initWithFrame:selection.bounds];selectionLabel.text=@"720P";
    selectionLabel.textColor=UIColor.blackColor;[selection addSubview:selectionLabel];[header addSubview:selection];
    UIButton *destination=[UIButton buttonWithType:UIButtonTypeCustom];destination.frame=CGRectMake(20,8,52,52);
    destination.backgroundColor=UIColor.systemGreenColor;[destination setTitle:@"微信" forState:UIControlStateNormal];
    [header addSubview:destination];
    HGAEpisodeTapFixture *action=[HGAEpisodeTapFixture new];
    [destination addTarget:action action:@selector(open:) forControlEvents:UIControlEventTouchUpInside];
    HGAEpisodeTapFixture *outsideAction=[HGAEpisodeTapFixture new];
    [outsideTap addTarget:outsideAction action:@selector(open:) forControlEvents:UIControlEventTouchUpInside];
    HGASheetDrawingFixture *drawing=[[HGASheetDrawingFixture alloc] initWithFrame:CGRectMake(0,120,panel.view.bounds.size.width,80)];
    drawing.backgroundColor=UIColor.whiteColor;[panel.view addSubview:drawing];
    UIView *handle=[[UIView alloc] initWithFrame:CGRectMake((panel.view.bounds.size.width-36)/2,8,36,4)];
    handle.backgroundColor=UIColor.darkGrayColor;[panel.view addSubview:handle];
    HGAppearanceSet(@"dock.enabled",@YES,nil);
    HGAppearanceLayoutDock(host.customTabBar,host);
    UIView *dock=Find(host.customTabBar,@"honggo.appearance.dock");
    Check(dock && !dock.hidden,@"custom dock is visible before a bottom action sheet appears");
    [transition addSubview:panel.view];[root addSubview:transition];[panel didMoveToParentViewController:host];
    Layout(panel.view);[panel viewDidLayoutSubviews];
    CGRect originalTable=table.frame,originalDestination=destination.frame;
    @try {
        UIVisualEffectView *base=(id)Find(panel.view,@"honggo.appearance.material");Layout(base);
        UITraitCollection *light=[UITraitCollection traitCollectionWithUserInterfaceStyle:UIUserInterfaceStyleLight];
        UITraitCollection *dark=[UITraitCollection traitCollectionWithUserInterfaceStyle:UIUserInterfaceStyleDark];
        BOOL reduced=UIAccessibilityIsReduceTransparencyEnabled();
        BOOL nativeGlass=HGNativeGlassConfigured() && !reduced;
        UIColor *paint=base.contentView.backgroundColor;
        BOOL clearOptics=NO;
        if(@available(iOS 26.0,*)) {
            if(nativeGlass && [base.effect isKindOfClass:UIGlassEffect.class]) {
                UIColor *panelTint=((UIGlassEffect *)base.effect).tintColor;
                CGFloat ta=panelTint ? CGColorGetAlpha(panelTint.CGColor) : 0;
                clearOptics=[paint isEqual:UIColor.clearColor] && panelTint!=nil && ta>=0.20 && ta<=0.45 &&
                    !base.clipsToBounds && !panel.view.clipsToBounds &&
                    fabs([base effectiveRadiusForCorner:UIRectCornerTopLeft]-28)<0.01 &&
                    fabs([base effectiveRadiusForCorner:UIRectCornerBottomRight]-28)<0.01;
            }
        }
        CGFloat lightWhite=0,lightAlpha=0,darkWhite=0,darkAlpha=0;
        [[paint resolvedColorWithTraitCollection:light] getWhite:&lightWhite alpha:&lightAlpha];
        [[paint resolvedColorWithTraitCollection:dark] getWhite:&darkWhite alpha:&darkAlpha];
        Class expectedEffect=nativeGlass ? NSClassFromString(@"UIGlassEffect") : UIBlurEffect.class;
        BOOL readableFill=lightWhite>0.95 && darkWhite<0.2 && lightAlpha>0.68 && darkAlpha>0.60;
        Check(base && (reduced ? !base.effect : [base.effect isKindOfClass:expectedEffect]) && !base.userInteractionEnabled &&
            (nativeGlass ? clearOptics : readableFill) &&
            panel.view.subviews.firstObject==base,
            @"longpress uses one untinted, unclipped native glass card or its accessible fallback fill");
        Check(!panel.blurView.effect && [panel.effectViewContentView.backgroundColor isEqual:UIColor.clearColor],
            @"a verified native settings blur and its tint are removed beneath the replacement card");
        if(nativeGlass) {
            CGFloat labelLevel=0;
            [destinationLabel.textColor getWhite:&labelLevel alpha:NULL];
            UIColor *iconDark=[cell.iconView.tintColor resolvedColorWithTraitCollection:cell.iconView.traitCollection];
            Check(labelLevel>0.9 && [iconDark isEqual:UIColor.whiteColor] && [selectionLabel.textColor isEqual:UIColor.blackColor] &&
                [transition.bgView.backgroundColor isEqual:UIColor.clearColor] &&
                [transition hitTest:CGPointMake(100,80) withEvent:nil]==outsideTap,
                @"dark playback uses light ink, preserves selection contrast and clears only the scrim paint");
            [outsideTap sendActionsForControlEvents:UIControlEventTouchUpInside];
            Check(outsideAction.taps==1,@"clearing a separate scrim preserves the native outside dismissal action");
            transition.backgroundColor=[UIColor colorWithWhite:0.96 alpha:1];
            [panel viewDidLayoutSubviews];Layout(panel.view);
            UIColor *iconLight=[cell.iconView.tintColor resolvedColorWithTraitCollection:cell.iconView.traitCollection];
            Check([destinationLabel.textColor isEqual:UIColor.blackColor] && [iconLight isEqual:UIColor.blackColor],
                @"the same card uses dark labels and icons over a light playback surround");
            HGAppearanceSet(@"panels.material",@"blur",nil);Layout(base);
            Check([base.effect isKindOfClass:UIBlurEffect.class] && [transition.bgView.backgroundColor isEqual:scrim] &&
                panel.view.clipsToBounds,@"classic blur restores the native scrim and uses traditional card clipping");
            HGAppearanceSet(@"panels.material",@"regular",nil);
            transition.backgroundColor=darkSurround;
            [panel viewDidLayoutSubviews];Layout(panel.view);
        }
        HGAppearanceLayoutDock(host.customTabBar,host);
        Check(dock.hidden,@"mounted longpress sheet keeps the Dock out of its backdrop even after a Dock refresh");

        // Match a row that is only dequeued after the user scrolls to the end.
        FQVShortVideoSettingsArrowCell *lateRow=[[FQVShortVideoSettingsArrowCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        lateRow.frame=CGRectMake(20,425,panel.view.bounds.size.width-40,54);
        UIColor *nativeRowColor=UIColor.systemBackgroundColor;
        lateRow.backgroundColor=nativeRowColor;lateRow.contentView.backgroundColor=nativeRowColor;
        [panel.view addSubview:lateRow];Layout(lateRow);
        Check([lateRow.backgroundColor isEqual:UIColor.clearColor] &&
            [lateRow.contentView.backgroundColor isEqual:UIColor.clearColor],
            @"late-mounted bottom function rows blend into the main glass instead of making an opaque card");
        FQVShortVideoSettingsArrowCell *nativeRow=[[FQVShortVideoSettingsArrowCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        nativeRow.frame=CGRectMake(20,380,table.bounds.size.width-40,40);
        nativeRow.overrideUserInterfaceStyle=UIUserInterfaceStyleLight;
        nativeRow.nativePaint=[UIColor colorWithWhite:0.14 alpha:0.46];
        nativeRow.nativeTitle=[[NSAttributedString alloc] initWithString:@"清屏播放" attributes:
            @{NSForegroundColorAttributeName:UIColor.blackColor,NSFontAttributeName:[UIFont boldSystemFontOfSize:14]}];
        nativeRow.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(40,8,125,24)];
        nativeRow.iconImageView=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"viewfinder"]];
        nativeRow.iconImageView.frame=CGRectMake(8,8,24,24);
        nativeRow.nextImageView=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"chevron.right"]];
        nativeRow.nextImageView.frame=CGRectMake(nativeRow.bounds.size.width-28,12,16,16);
        [nativeRow.contentView addSubview:nativeRow.titleLabel];[nativeRow.contentView addSubview:nativeRow.iconImageView];
        [nativeRow.contentView addSubview:nativeRow.nextImageView];[table addSubview:nativeRow];
        [nativeRow refreshUIWhenApplayNewStyle];
        if(nativeGlass) {
            CGFloat white=0,alpha=0;
            UIColor *labelInk=[nativeRow.titleLabel.attributedText attribute:NSForegroundColorAttributeName atIndex:0 effectiveRange:NULL];
            [labelInk getWhite:&white alpha:&alpha];
            Check([tableBacking.backgroundColor isEqual:UIColor.clearColor] &&
                [nativeRow.backgroundColor isEqual:UIColor.clearColor] && [nativeRow.contentView.backgroundColor isEqual:UIColor.clearColor] &&
                white>0.9 && alpha>0.9 && [nativeRow.iconImageView.tintColor isEqual:UIColor.whiteColor] &&
                [nativeRow.nextImageView.tintColor isEqual:[UIColor.whiteColor colorWithAlphaComponent:0.64]],
                @"an inset row's original theme refresh cannot restore its dark matte or dark text and arrows over clear glass");
        }
        FQVShortVideoSettingsOptionView *resolution=[[FQVShortVideoSettingsOptionView alloc] initWithFrame:CGRectMake(120,310,45,30)];
        resolution.shadowLayer=[CALayer layer];
        resolution.shadowLayer.backgroundColor=UIColor.whiteColor.CGColor;
        [resolution.layer insertSublayer:resolution.shadowLayer atIndex:0];
        // 7.4.7+ speed/resolution chip paints solid white on a child wrapper UIView around the UILabel.
        FQVShortVideoSettingsOptionView *speedChip=[[FQVShortVideoSettingsOptionView alloc] initWithFrame:CGRectMake(60,310,37,30)];
        UIView *speedChipPlate=[[UIView alloc] initWithFrame:speedChip.bounds];
        speedChipPlate.backgroundColor=UIColor.whiteColor;
        UILabel *speedChipLabel=[[UILabel alloc] initWithFrame:CGRectMake(1,1,35,28)];
        speedChipLabel.text=@"1x";speedChipLabel.textColor=[UIColor colorWithWhite:0.12 alpha:1];
        [speedChipPlate addSubview:speedChipLabel];[speedChip addSubview:speedChipPlate];
        FQVShortVideoSettingsSwitchOptionView *speed=[[FQVShortVideoSettingsSwitchOptionView alloc] initWithFrame:CGRectMake(190,310,62,30)];
        speed.selectionBackgroundView=[[UIView alloc] initWithFrame:speed.bounds];[speed addSubview:speed.selectionBackgroundView];
        [panel.view addSubview:resolution];[panel.view addSubview:speedChip];[panel.view addSubview:speed];
        [resolution setIsSelected:YES];[speedChip setIsSelected:YES];speed.optionSelected=YES;
        [panel viewDidLayoutSubviews];
        CGFloat chipLabelWhite=0;
        [speedChipLabel.textColor getWhite:&chipLabelWhite alpha:NULL];
        Check(CGColorGetAlpha(resolution.layer.backgroundColor)<0.4 &&
            CGColorGetAlpha(resolution.layer.backgroundColor)>0.05 && CGColorGetAlpha(resolution.shadowLayer.backgroundColor)<0.4 &&
            CGColorGetAlpha(speedChipPlate.layer.backgroundColor)<0.4 &&
            CGColorGetAlpha(speedChipPlate.layer.backgroundColor)>0.05 &&
            (!nativeGlass || chipLabelWhite>0.90) &&
            CGColorGetAlpha(speed.selectionBackgroundView.layer.backgroundColor)<0.4 &&
            CGColorGetAlpha(speed.selectionBackgroundView.layer.backgroundColor)>0.05,
            @"native speed and quality selection including 7.4.7 child wrapper plates use a translucent highlight with readable text");
        [resolution setIsSelected:NO];[speedChip setIsSelected:NO];speed.optionSelected=NO;
        Check(CGColorGetAlpha(resolution.layer.backgroundColor)<0.01 &&
            CGColorGetAlpha(speedChipPlate.layer.backgroundColor)>0.99 &&
            CGColorGetAlpha(speed.selectionBackgroundView.layer.backgroundColor)<0.01,
            @"moving the selection restores child wrapper plate and leaves previous positions clear");
        [resolution setIsSelected:YES];[speedChip setIsSelected:YES];speed.optionSelected=YES;
        Class containerCls=objc_allocateClassPair(UIView.class,"FQVShortVideoSettingsSwitchOptionContainerView",0);
        if(containerCls)objc_registerClassPair(containerCls);
        else containerCls=objc_lookUpClass("FQVShortVideoSettingsSwitchOptionContainerView");
        UIView *optContainer=[[containerCls alloc] initWithFrame:CGRectMake(20,342,360,34)];
        UIView *sliderPill=[[UIView alloc] initWithFrame:CGRectMake(127,3,60,28)];
        sliderPill.backgroundColor=UIColor.whiteColor;
        UIView *sliderShadow=[[UIView alloc] initWithFrame:CGRectMake(127,3,60,28)];
        sliderShadow.backgroundColor=UIColor.whiteColor;
        [optContainer addSubview:sliderShadow];[optContainer addSubview:sliderPill];
        [panel.view addSubview:optContainer];
        [panel viewDidLayoutSubviews];
        Check(CGColorGetAlpha(sliderPill.layer.backgroundColor)<0.4 &&
            CGColorGetAlpha(sliderPill.layer.backgroundColor)>0.05 &&
            CGColorGetAlpha(sliderShadow.layer.backgroundColor)<0.4,
            @"7.4.7.32 option container converts both primary and backing solid-white slider pills to translucent glass");
        [optContainer removeFromSuperview];
        // 7.4.7.32 resolution chip (1080P): UILabel paints backgroundColor directly while layer.backgroundColor is NULL.
        FQVShortVideoSettingsOptionView *resChip=[[FQVShortVideoSettingsOptionView alloc] initWithFrame:CGRectMake(250,12,45,30)];
        UIView *resContent=[[UIView alloc] initWithFrame:resChip.bounds];
        UILabel *resLabel=[[UILabel alloc] initWithFrame:CGRectMake(0,0,45,30)];
        resLabel.text=@"1080P";resLabel.backgroundColor=UIColor.whiteColor;resLabel.layer.backgroundColor=NULL;
        [resContent addSubview:resLabel];[resChip addSubview:resContent];
        [panel.view addSubview:resChip];
        [resChip setIsSelected:YES];
        [panel viewDidLayoutSubviews];
        [panel viewDidLayoutSubviews];
        CGFloat resLabelAlpha=resLabel.backgroundColor ? CGColorGetAlpha(resLabel.backgroundColor.CGColor) : 0;
        Check(resLabelAlpha>0.05 && resLabelAlpha<0.4,
            @"7.4.7.32 resolution UILabel white backgroundColor is converted to translucent glass instead of staying a solid white block");
        Check([table.backgroundColor isEqual:UIColor.clearColor] && [header.backgroundColor isEqual:UIColor.clearColor] &&
            [destination.backgroundColor isEqual:UIColor.systemGreenColor] && [drawing.backgroundColor isEqual:UIColor.whiteColor],
            @"share sheet clears neutral backings and preserves unknown drawing surfaces");
        Check(cell.iconView.image.renderingMode==UIImageRenderingModeAlwaysTemplate &&
            [[cell.iconView.tintColor resolvedColorWithTraitCollection:light] isEqual:UIColor.blackColor] &&
            [[cell.iconView.tintColor resolvedColorWithTraitCollection:dark] isEqual:UIColor.whiteColor] &&
            ![cell.iconBackgroundView.backgroundColor isEqual:UIColor.systemGreenColor],
            @"native share destinations retain their glyph with theme-aware black or white ink and a neutral tile");
        UIGraphicsImageRenderer *tile=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(48,48)];
        cell.iconView.image=[tile imageWithActions:^(UIGraphicsImageRendererContext *context) {
            [UIColor.greenColor setFill];[context fillRect:CGRectMake(0,0,48,48)];
            [UIColor.whiteColor setFill];[context fillRect:CGRectMake(14,16,20,16)];
        }];
        Layout(cell);
        Check(HGAActionPixelAlpha(cell.iconView.image,8,8)==0 && HGAActionPixelAlpha(cell.iconView.image,24,24)>200,
            @"a destination image with a baked brand tile keeps an opaque glyph and transparent surrounding pixels");
        cell.iconView.image=nativeIcon;Layout(cell);
        CACornerMask cardCorners=kCALayerMinXMinYCorner|kCALayerMaxXMinYCorner|kCALayerMinXMaxYCorner|kCALayerMaxXMaxYCorner;
        BOOL shape=nativeGlass ? !panel.view.clipsToBounds : (panel.view.clipsToBounds &&
            fabs(panel.view.layer.cornerRadius-28)<0.01 && panel.view.layer.maskedCorners==cardCorners);
        Check(shape &&
            CGRectEqualToRect(table.frame,originalTable) && CGRectEqualToRect(destination.frame,originalDestination),
            @"sheet uses one continuous four-corner card without moving native table rows or share destinations");
        [destination sendActionsForControlEvents:UIControlEventTouchUpInside];
        Check(action.taps==1 && [destination titleForState:UIControlStateNormal].length>0 && destination.superview==header,
            @"longpress share destination retains its original title hierarchy and action");
        for(NSUInteger i=0;i<6;i++){Layout(header);[panel viewDidLayoutSubviews];}
        Check(Count(panel.view,@"honggo.appearance.material")==1,
            @"repeated native panel and header layouts never stack materials");
        HGASharePreviewRows *previewRows=[HGASharePreviewRows new];
        table.dataSource=previewRows;table.rowHeight=56;[table reloadData];Layout(table);
        drawing.hidden=YES;
        UIView *previewBackdrop=[[UIView alloc] initWithFrame:root.bounds];previewBackdrop.backgroundColor=[UIColor colorWithWhite:0.08 alpha:1];
        [transition insertSubview:previewBackdrop belowSubview:panel.view];
        Check(HGAWriteModulePreview(panel.view,@"share-preview.png"),@"controlled UIKit longpress sheet preview renders to PNG for visual review");
        [previewBackdrop removeFromSuperview];drawing.hidden=NO;
        table.dataSource=nil;[table reloadData];
        // Match the device's split hierarchy where topContentView shrinks the real
        // video at the top with black sidebars. Glass must sample the real backdrop
        // behind the sheet and NEVER inject a fake full-screen video portal clone.
        TTPlayerView *renderer=[[TTPlayerView alloc] initWithFrame:CGRectMake(162,61,115,226)];
        [transition insertSubview:renderer atIndex:0];
        HGASheetTopPreviewFixture *topPreview=[[HGASheetTopPreviewFixture alloc] initWithFrame:CGRectMake(0,0,440,287)];
        HGASheetPlayerContainerFixture *container=[[HGASheetPlayerContainerFixture alloc] initWithFrame:renderer.frame];
        [container addSubview:[[UIView alloc] initWithFrame:container.bounds]];
        container.realPlayerView=renderer;topPreview.playerContainerView=container;[topPreview addSubview:container];
        transition.topContentView=topPreview;[transition insertSubview:topPreview belowSubview:outsideTap];
        [panel viewDidLayoutSubviews];
        Check(!Find(panel.view,@"honggo.appearance.sheet.video") && panel.view.subviews.firstObject==base &&
            !renderer.hidden && [transition hitTest:CGPointMake(100,80) withEvent:nil]==outsideTap,
            @"longpress glass samples the actual underlying backdrop without injecting a fake full-screen video clone");
        if(!reduced) {
            HGAppearanceSet(@"panels.longpressMaterial",@"blur",nil);[panel viewDidLayoutSubviews];Layout(base);
            BOOL frostedLongpress=NO;
            if(@available(iOS 26.0,*)) {
                UIColor *tint=((UIGlassEffect *)base.effect).tintColor;
                CGFloat r=0,g=0,b=0,a=0;
                BOOL hasTint=tint && [tint getRed:&r green:&g blue:&b alpha:&a];
                frostedLongpress=nativeGlass && [base.effect isKindOfClass:UIGlassEffect.class] &&
                    hasTint && r>0.5 && g>0.5 && b>0.5 && a>0.10 && [[base valueForKey:@"style"] isEqual:@"frosted"];
            }
            BOOL fallbackLongpress=!nativeGlass && [base.effect isKindOfClass:UIBlurEffect.class];
            Check((frostedLongpress || fallbackLongpress) && !Find(panel.view,@"honggo.appearance.sheet.video"),
                @"choosing blur for longpress renders genuine 3D frosted Liquid Glass on iOS 26+ over the real backdrop without a fake video clone");
            HGAppearanceSet(@"panels.longpressMaterial",@"inherit",nil);
        }
        HGAppearanceSet(@"panels.longpress",@NO,nil);
        Check(!Find(panel.view,@"honggo.appearance.sheet.video") && !renderer.hidden,
            @"disabling longpress leaves the host renderer untouched");
        Check(!dock.hidden,@"disabling longpress glass restores Dock visibility");
        Check([lateRow.backgroundColor isEqual:nativeRowColor] && [lateRow.contentView.backgroundColor isEqual:nativeRowColor],
            @"disabling longpress glass restores native function row colors");
        Check(CGColorGetAlpha(resolution.layer.backgroundColor)>0.99 &&
            CGColorGetAlpha(speed.selectionBackgroundView.layer.backgroundColor)>0.99 &&
            [resLabel.backgroundColor isEqual:UIColor.whiteColor],
            @"disabling longpress glass restores both native selected plates and resolution UILabel fill");
        [resChip removeFromSuperview];
        Check(!Find(panel.view,@"honggo.appearance.material") &&
            [table.backgroundColor isEqual:UIColor.grayColor] && [header.backgroundColor isEqual:UIColor.whiteColor] &&
            [panel.view.backgroundColor isEqual:UIColor.grayColor] && panel.view.clipsToBounds &&
            fabs(panel.view.layer.cornerRadius-6)<0.01 && panel.view.layer.maskedCorners==kCALayerMinXMaxYCorner,
            @"disabling longpress styling fully restores its native fills clipping and corners");
        Check([panel.blurView.effect isEqual:hostBlur] && [panel.effectViewContentView.backgroundColor isEqual:hostTint] &&
            [transition.bgView.backgroundColor isEqual:scrim] && [destinationLabel.textColor isEqual:UIColor.blackColor] &&
            panel.view.overrideUserInterfaceStyle==UIUserInterfaceStyleDark,
            @"disabling the card restores the verified host blur, tint, scrim and label ink");
        Check([tableBacking.backgroundColor isEqual:tableMatte] && [nativeRow.backgroundColor isEqual:nativeRow.nativePaint] &&
            [nativeRow.titleLabel.attributedText isEqual:nativeRow.nativeTitle] &&
            [nativeRow.nextImageView.tintColor isEqual:UIColor.blackColor],
            @"disabling the card restores the native table and row paints, rich title and trailing glyph");
        Check(cell.iconView.image==nativeIcon && [cell.iconView.tintColor isEqual:UIColor.systemBlueColor] &&
            [cell.iconBackgroundView.backgroundColor isEqual:UIColor.systemGreenColor],@"share icon, tint and tile restore on disable");
        HGAppearanceSet(@"panels.longpress",@YES,nil);[panel viewDidLayoutSubviews];
        table.backgroundColor=UIColor.systemOrangeColor;panel.view.layer.cornerRadius=11;
        HGAppearanceSet(@"panels.longpress",@NO,nil);
        Check([table.backgroundColor isEqual:UIColor.systemOrangeColor] && fabs(panel.view.layer.cornerRadius-11)<0.01,
            @"panel cleanup preserves later host background and corner changes");
        SSVideoSharePanelViewController *fullScreen=[SSVideoSharePanelViewController new];
        [host addChildViewController:fullScreen];[fullScreen loadViewIfNeeded];
        fullScreen.view.frame=root.bounds;
        UIColor *dismissalColour=[UIColor.blackColor colorWithAlphaComponent:0.4];fullScreen.view.backgroundColor=dismissalColour;
        UIButton *dismiss=[UIButton buttonWithType:UIButtonTypeCustom];dismiss.frame=fullScreen.view.bounds;
        [dismiss addTarget:action action:@selector(open:) forControlEvents:UIControlEventTouchUpInside];
        [fullScreen.view addSubview:dismiss];[transition addSubview:fullScreen.view];
        [fullScreen didMoveToParentViewController:host];[fullScreen viewDidLayoutSubviews];
        Check(!Find(fullScreen.view,@"honggo.appearance.material") && [fullScreen.view.backgroundColor isEqual:dismissalColour],
            @"an unverified full-screen share dismissal region is never converted to an opaque sheet");
        [dismiss sendActionsForControlEvents:UIControlEventTouchUpInside];
        Check(action.taps==2,@"native full-screen share dismissal action remains intact");
        UIView *shareSheet=[[UIView alloc] initWithFrame:CGRectMake(0,fullScreen.view.bounds.size.height-250,
            fullScreen.view.bounds.size.width,250)];
        shareSheet.backgroundColor=UIColor.whiteColor;
        fullScreen.panelView=shareSheet;[fullScreen.view addSubview:shareSheet];[fullScreen viewDidLayoutSubviews];
        UIVisualEffectView *nativeSharePanel=(id)Find(shareSheet,@"honggo.appearance.material");Layout(nativeSharePanel);
        Check(nativeSharePanel.superview==shareSheet && (reduced ? !nativeSharePanel.effect : [nativeSharePanel.effect isKindOfClass:expectedEffect]) &&
            Count(fullScreen.view,@"honggo.appearance.material")==1 && shareSheet.layer.maskedCorners==cardCorners &&
            [fullScreen.view.backgroundColor isEqual:dismissalColour] && !nativeSharePanel.userInteractionEnabled && dock.hidden,
            @"verified native share panel receives the same material within its dismissible full-screen wrapper");
        if(nativeGlass)Check([nativeSharePanel.contentView.backgroundColor isEqual:UIColor.clearColor] &&
            [transition.bgView.backgroundColor isEqual:UIColor.clearColor],@"share also uses the untinted backdrop");
        if(!reduced) {
            HGAppearanceSet(@"panels.shareMaterial",@"blur",nil);Layout(nativeSharePanel);
            BOOL frostedShare=NO;
            if(@available(iOS 26.0,*)) {
                frostedShare=nativeGlass && [nativeSharePanel.effect isKindOfClass:UIGlassEffect.class] &&
                    ((UIGlassEffect *)nativeSharePanel.effect).tintColor!=nil &&
                    [[nativeSharePanel valueForKey:@"style"] isEqual:@"frosted"];
            }
            BOOL fallbackShare=!nativeGlass && [nativeSharePanel.effect isKindOfClass:UIBlurEffect.class];
            Check(!Find(shareSheet,@"honggo.appearance.sheet.video") && shareSheet.subviews.firstObject==nativeSharePanel &&
                (frostedShare || fallbackShare) && [HGAppearanceString(@"panels.longpressMaterial") isEqual:@"inherit"],
                @"the short share sheet switches to its own translucent blur without injecting a duplicate video portal");
            HGAppearanceSet(@"panels.shareMaterial",@"inherit",nil);
        }
        HGAppearanceSet(@"panels.share",@NO,nil);
        Check(!Find(shareSheet,@"honggo.appearance.material") && [shareSheet.backgroundColor isEqual:UIColor.whiteColor],
            @"standalone share control restores its native backing independently of longpress");
        HGAppearanceSet(@"panels.share",@YES,nil);[fullScreen viewDidLayoutSubviews];
        Check(dock.hidden,@"reattaching native share glass hides the underlying Dock again");
        [fullScreen.view removeFromSuperview];[fullScreen removeFromParentViewController];
        Check(!dock.hidden && [transition.bgView.backgroundColor isEqual:scrim],
            @"native share dismissal restores the Dock and separate scrim when the sheet detaches");

        // 7.4.7.32 Speed popover (with white SSShortVideoDefaultPlayRateEntranceView + bubble arrow)
        // and Resolution popover (FQVShortVideoSelectViewController, 1080P/720P) under panels.speed:
        HGAppearanceApply(@{@"enabled":@YES,@"panels.speed":@YES,@"panels.material":@"clear"},nil);
        FQVTransitionView *speedTrans=[[FQVTransitionView alloc] initWithFrame:root.bounds];
        speedTrans.backgroundColor=UIColor.blackColor;
        speedTrans.bubbleStyleEnabled=YES;
        UIImageView *speedArrow=[[UIImageView alloc] initWithFrame:CGRectMake(260,460,16,8)];
        speedTrans.arrowView=speedArrow;[speedTrans addSubview:speedArrow];
        [root addSubview:speedTrans];

        FQVShortVideoNewSpeedSelectController *speedVC=[FQVShortVideoNewSpeedSelectController new];
        [host addChildViewController:speedVC];[speedVC loadViewIfNeeded];
        speedVC.view.frame=CGRectMake(190,220,168,240);
        speedVC.view.backgroundColor=UIColor.whiteColor;
        UITableView *speedTable=[[UITableView alloc] initWithFrame:CGRectMake(0,0,168,196) style:UITableViewStylePlain];
        speedTable.backgroundColor=UIColor.whiteColor;
        speedVC.tableView=speedTable;[speedVC.view addSubview:speedTable];
        SSShortVideoDefaultPlayRateEntranceView *entrance=[[SSShortVideoDefaultPlayRateEntranceView alloc] initWithFrame:CGRectMake(0,196,168,44)];
        entrance.backgroundColor=UIColor.whiteColor;
        entrance.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(12,10,120,24)];
        entrance.titleLabel.font=[UIFont systemFontOfSize:18];
        entrance.titleLabel.text=@"默认倍速设置";entrance.titleLabel.textColor=UIColor.blackColor;
        entrance.arrowImageView=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"chevron.right"]];
        entrance.arrowImageView.frame=CGRectMake(140,14,12,16);entrance.arrowImageView.tintColor=UIColor.blackColor;
        [entrance addSubview:entrance.titleLabel];[entrance addSubview:entrance.arrowImageView];
        [speedVC.view addSubview:entrance];
        [speedTrans addSubview:speedVC.view];[speedVC didMoveToParentViewController:host];
        [speedVC viewDidLayoutSubviews];
        [entrance configureAppearanceWithLandscapeStyleEnabled:NO];
        [speedTrans layout];
        CGFloat entR=0,entG=0,entB=0,entA=0;
        [[entrance.titleLabel.textColor resolvedColorWithTraitCollection:speedVC.view.traitCollection]
            getRed:&entR green:&entG blue:&entB alpha:&entA];
        BOOL speedFontOK=fabs(entrance.titleLabel.font.pointSize-13.0)<0.01;
        BOOL speedClearGlass=Find(speedVC.view,@"honggo.appearance.material")!=nil &&
            [entrance.backgroundColor isEqual:UIColor.clearColor] &&
            speedArrow.hidden &&
            (!nativeGlass || (0.2126*entR+0.7152*entG+0.0722*entB)>0.75);
        [speedVC.view removeFromSuperview];[speedVC removeFromParentViewController];
        Check(speedClearGlass && speedFontOK && !speedArrow.hidden,
            @"speed popover clears default-speed entrance white block, harmonizes entrance typography to 13pt, keeps bubble arrow hidden across FQVTransitionView layout, and restores arrow on dismiss");

        FQVShortVideoSelectViewController *resVC=[FQVShortVideoSelectViewController new];
        [host addChildViewController:resVC];[resVC loadViewIfNeeded];
        resVC.view.frame=CGRectMake(210,240,140,220);
        resVC.view.backgroundColor=UIColor.whiteColor;
        UITableView *resTable=[[UITableView alloc] initWithFrame:resVC.view.bounds style:UITableViewStylePlain];
        resTable.backgroundColor=UIColor.whiteColor;
        resVC.tableView=resTable;[resVC.view addSubview:resTable];
        FQVShortVideoSelectViewControllerCell *sel1080=[[FQVShortVideoSelectViewControllerCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        sel1080.frame=CGRectMake(0,0,140,44);sel1080.backgroundColor=UIColor.whiteColor;
        sel1080.selectedView=[[UIView alloc] initWithFrame:sel1080.bounds];sel1080.selectedView.backgroundColor=UIColor.whiteColor;
        sel1080.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(12,10,80,24)];sel1080.titleLabel.font=[UIFont systemFontOfSize:18];sel1080.titleLabel.text=@"1080P";
        [sel1080.contentView addSubview:sel1080.selectedView];[sel1080.contentView addSubview:sel1080.titleLabel];
        [resTable addSubview:sel1080];
        FQVShortVideoSelectViewControllerCell *unsel720=[[FQVShortVideoSelectViewControllerCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        unsel720.frame=CGRectMake(0,44,140,44);unsel720.backgroundColor=UIColor.whiteColor;
        unsel720.selectedView=[[UIView alloc] initWithFrame:unsel720.bounds];unsel720.selectedView.backgroundColor=UIColor.whiteColor;
        unsel720.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(12,10,80,24)];unsel720.titleLabel.font=[UIFont systemFontOfSize:18];unsel720.titleLabel.text=@"720P";
        [unsel720.contentView addSubview:unsel720.selectedView];[unsel720.contentView addSubview:unsel720.titleLabel];
        [resTable addSubview:unsel720];
        [speedTrans addSubview:resVC.view];[resVC didMoveToParentViewController:host];
        [sel1080 setSelect:YES];[unsel720 setSelect:NO];
        [resVC viewDidLayoutSubviews];[resVC updateDarkModeIfNeed];
        [speedTrans layout];
        CGFloat oR=0,oG=0,oB=0,oA=0,wR=0,wG=0,wB=0,wA=0;
        [[sel1080.titleLabel.textColor resolvedColorWithTraitCollection:resVC.view.traitCollection] getRed:&oR green:&oG blue:&oB alpha:&oA];
        [[unsel720.titleLabel.textColor resolvedColorWithTraitCollection:resVC.view.traitCollection] getRed:&wR green:&wG blue:&wB alpha:&wA];
        BOOL resFontHarmonized=fabs(sel1080.titleLabel.font.pointSize-14.0)<0.01 &&
            fabs(unsel720.titleLabel.font.pointSize-14.0)<0.01;
        BOOL resGlassOK=Find(resVC.view,@"honggo.appearance.material")!=nil &&
            [resTable.backgroundColor isEqual:UIColor.clearColor] &&
            [sel1080.selectedView.backgroundColor isEqual:UIColor.clearColor] &&
            [unsel720.backgroundColor isEqual:UIColor.clearColor] &&
            speedArrow.hidden && (oR-oB)>0.3 &&
            (!nativeGlass || (0.2126*wR+0.7152*wG+0.0722*wB)>0.75);
        HGAppearanceApply(@{@"fonts.enabled":@YES,@"fonts.scale":@1.1},nil);[resVC viewDidLayoutSubviews];
        BOOL resFontScaled=fabs(sel1080.titleLabel.font.pointSize-14.0*1.1)<0.05;
        HGAppearanceApply(@{@"enabled":@NO,@"fonts.enabled":@NO,@"fonts.scale":@1.0,@"panels.speed":@NO},nil);
        BOOL resRestored=Find(resVC.view,@"honggo.appearance.material")==nil && !speedArrow.hidden &&
            fabs(sel1080.titleLabel.font.pointSize-18.0)<0.01 && fabs(unsel720.titleLabel.font.pointSize-18.0)<0.01;
        [resVC.view removeFromSuperview];[resVC removeFromParentViewController];
        [speedTrans removeFromSuperview];
        Check(resGlassOK && resFontHarmonized && resFontScaled && resRestored,
            @"resolution popover adopts clear Liquid Glass, harmonizes option fonts to 14pt with custom scale support, preserves orange selection, hides bubble arrow, and restores cleanly");

        // Comment panel iOS typography harmonization + dark-glass ink coexistence & lossless restoration:
        HGAppearanceApply(@{@"enabled":@YES,@"fonts.enabled":@NO,@"panels.comment":@YES,@"panels.material":@"clear"},nil);
        FQVTransitionView *typoTrans=[[FQVTransitionView alloc] initWithFrame:root.bounds];
        typoTrans.backgroundColor=UIColor.blackColor;
        [root addSubview:typoTrans];
        FQCShortVideoCommentListViewController *typoPanel=[FQCShortVideoCommentListViewController_hmd_subfix_ new];
        [host addChildViewController:typoPanel];[typoPanel loadViewIfNeeded];
        typoPanel.view.frame=CGRectMake(0,root.bounds.size.height-440,root.bounds.size.width,440);
        typoPanel.view.backgroundColor=UIColor.whiteColor;
        FQCShortVideoCommentPanelTitleView *typoHeader=[[FQCShortVideoCommentPanelTitleView alloc] initWithFrame:CGRectMake(0,0,root.bounds.size.width,44)];
        UILabel *typoCount=[[UILabel alloc] initWithFrame:CGRectMake(80,10,160,24)];
        typoCount.font=[UIFont boldSystemFontOfSize:18];typoCount.text=@"161条评论";typoCount.textColor=[UIColor colorWithWhite:0.10 alpha:1];
        [typoHeader addSubview:typoCount];
        FQCShortVideoCommentSearchEntranceView *typoSearch=[[FQCShortVideoCommentSearchEntranceView alloc] initWithFrame:CGRectMake(0,44,root.bounds.size.width,34)];
        UILabel *typoSearchLbl=[[UILabel alloc] initWithFrame:CGRectMake(16,6,260,22)];
        typoSearchLbl.font=[UIFont systemFontOfSize:16];typoSearchLbl.text=@"大家都在搜：重生2002";
        [typoSearch addSubview:typoSearchLbl];
        FQCShortVideoCommentCommonCell *typoCell=[[FQCShortVideoCommentCommonCell alloc] initWithFrame:CGRectMake(0,82,root.bounds.size.width,120)];
        UILabel *typoAuthor=[[UILabel alloc] initWithFrame:CGRectMake(52,8,200,20)];
        typoAuthor.font=[UIFont systemFontOfSize:15];typoAuthor.text=@"龙虎山新秀路大少";typoAuthor.textColor=[UIColor colorWithWhite:0.35 alpha:1];
        FQCShortVideoCommentContentLabel *typoBody=[[FQCShortVideoCommentContentLabel alloc] initWithFrame:CGRectMake(52,32,260,54)];
        NSMutableParagraphStyle *ps=[NSMutableParagraphStyle new];ps.minimumLineHeight=25.0;ps.maximumLineHeight=25.0;
        NSMutableAttributedString *bodySource=[[NSMutableAttributedString alloc] initWithString:@"男主这样才有资格重生 @作者" attributes:@{
            NSFontAttributeName:[UIFont systemFontOfSize:17],
            NSForegroundColorAttributeName:[UIColor colorWithWhite:0.10 alpha:1],
            NSParagraphStyleAttributeName:ps
        }];
        [bodySource addAttribute:NSForegroundColorAttributeName value:UIColor.systemBlueColor range:NSMakeRange(11,3)];
        typoBody.font=[UIFont systemFontOfSize:17];typoBody.textColor=[UIColor colorWithWhite:0.10 alpha:1];
        typoBody.attributedText=[bodySource copy];
        UILabel *typoMeta=[[UILabel alloc] initWithFrame:CGRectMake(52,92,80,18)];
        typoMeta.font=[UIFont systemFontOfSize:13.0];typoMeta.text=@"1天前";
        UIButton *typoReplyBtn=[UIButton buttonWithType:UIButtonTypeCustom];
        typoReplyBtn.frame=CGRectMake(136,92,48,18);typoReplyBtn.titleLabel.font=[UIFont systemFontOfSize:13.5];
        [typoReplyBtn setTitle:@"回复" forState:UIControlStateNormal];[typoReplyBtn layoutIfNeeded];
        [typoCell.contentView addSubview:typoAuthor];[typoCell.contentView addSubview:typoBody];
        [typoCell.contentView addSubview:typoMeta];[typoCell.contentView addSubview:typoReplyBtn];
        FQCShortVideoCommentSectionFooterView *typoFooter=[[FQCShortVideoCommentSectionFooterView alloc] initWithFrame:CGRectMake(0,206,root.bounds.size.width,30)];
        UILabel *typoExpand=[[UILabel alloc] initWithFrame:CGRectMake(52,4,140,20)];
        typoExpand.font=[UIFont systemFontOfSize:14];typoExpand.text=@"展开1条回复";
        [typoFooter addSubview:typoExpand];
        FQCShortVideoBottomToolBar *typoBar=[[FQCShortVideoBottomToolBar alloc] initWithFrame:CGRectMake(0,390,root.bounds.size.width,50)];
        UILabel *typoPlaceholder=[[UILabel alloc] initWithFrame:CGRectMake(16,12,240,24)];
        typoPlaceholder.font=[UIFont systemFontOfSize:16];typoPlaceholder.text=@"有趣评论千千万，不如你也来一条？";
        [typoBar addSubview:typoPlaceholder];
        [typoPanel.view addSubview:typoHeader];[typoPanel.view addSubview:typoSearch];
        [typoPanel.view addSubview:typoCell];[typoPanel.view addSubview:typoFooter];[typoPanel.view addSubview:typoBar];
        [typoTrans addSubview:typoPanel.view];[typoPanel didMoveToParentViewController:host];
        [typoPanel viewDidLayoutSubviews];Layout(typoHeader);Layout(typoSearch);Layout(typoCell);Layout(typoFooter);Layout(typoBar);
        UIFont *harmonizedBodyFont=[typoBody.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        NSParagraphStyle *harmonizedPS=[typoBody.attributedText attribute:NSParagraphStyleAttributeName atIndex:0 effectiveRange:NULL];
        UIColor *harmonizedBodyInk=[typoBody.attributedText attribute:NSForegroundColorAttributeName atIndex:0 effectiveRange:NULL];
        UIColor *harmonizedMentionInk=[typoBody.attributedText attribute:NSForegroundColorAttributeName atIndex:11 effectiveRange:NULL];
        CGFloat hbW=0;[harmonizedBodyInk getWhite:&hbW alpha:NULL];
        CGFloat hCount=typoCount.font.pointSize,hSearch=typoSearchLbl.font.pointSize,hAuthor=typoAuthor.font.pointSize;
        CGFloat hBody=typoBody.font.pointSize,hMeta=typoMeta.font.pointSize,hReply=typoReplyBtn.titleLabel.font.pointSize;
        CGFloat hExpand=typoExpand.font.pointSize,hPh=typoPlaceholder.font.pointSize;
        BOOL commentTypoOK=fabs(hCount-15.0)<0.01 &&
            fabs(hSearch-13.0)<0.01 &&
            fabs(hAuthor-12.5)<0.01 &&
            fabs(harmonizedBodyFont.pointSize-14.0)<0.01 &&
            fabs(hBody-14.0)<0.01 &&
            harmonizedPS.minimumLineHeight<24.0 && harmonizedPS.minimumLineHeight>=17.5 &&
            fabs(hMeta-11.5)<0.01 &&
            fabs(hReply-11.5)<0.01 &&
            fabs(hExpand-12.0)<0.01 &&
            fabs(hPh-13.5)<0.01 &&
            [harmonizedMentionInk isEqual:UIColor.systemBlueColor] && (!nativeGlass || hbW>0.90);
        HGAppearanceSet(@"panels.comment",@NO,nil);[typoPanel viewDidLayoutSubviews];
        UIColor *restoredBodyInk=[typoBody.attributedText attribute:NSForegroundColorAttributeName atIndex:0 effectiveRange:NULL];
        UIFont *stillHarmonizedBodyFont=[typoBody.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        CGFloat rbW=1;[restoredBodyInk getWhite:&rbW alpha:NULL];
        BOOL commentGlassOffPreservesTypo=(rbW<0.15 && fabs(stillHarmonizedBodyFont.pointSize-14.0)<0.01);
        HGAppearanceSet(@"enabled",@NO,nil);
        UIFont *restoredBodyFont=[typoBody.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        NSParagraphStyle *restoredPS=[typoBody.attributedText attribute:NSParagraphStyleAttributeName atIndex:0 effectiveRange:NULL];
        BOOL commentTypoRestored=fabs(typoCount.font.pointSize-18.0)<0.01 &&
            fabs(typoAuthor.font.pointSize-15.0)<0.01 &&
            fabs(restoredBodyFont.pointSize-17.0)<0.01 &&
            fabs(restoredPS.minimumLineHeight-25.0)<0.01 &&
            fabs(typoMeta.font.pointSize-13.0)<0.01 &&
            fabs(typoExpand.font.pointSize-14.0)<0.01 &&
            fabs(typoPlaceholder.font.pointSize-16.0)<0.01;
        if(!(commentTypoOK && commentGlassOffPreservesTypo && commentTypoRestored)) {
            NSLog(@"BETA9_COMMENT_TYPO ok=%d glassOff=%d restored=%d count=%.2f search=%.2f author=%.2f body=%.2f/%.2f lh=%.2f meta=%.2f reply=%.2f expand=%.2f ph=%.2f hbW=%.2f rbW=%.2f rBody=%.2f rLH=%.2f",
                commentTypoOK,commentGlassOffPreservesTypo,commentTypoRestored,
                hCount,hSearch,hAuthor,harmonizedBodyFont.pointSize,hBody,harmonizedPS.minimumLineHeight,
                hMeta,hReply,hExpand,hPh,hbW,rbW,restoredBodyFont.pointSize,restoredPS.minimumLineHeight);
        }
        [typoPanel.view removeFromSuperview];[typoPanel removeFromParentViewController];
        [typoTrans removeFromSuperview];
        Check(commentTypoOK && commentGlassOffPreservesTypo && commentTypoRestored,
            @"comment panel harmonizes header/search/author/body/metadata/footer/composer typography cleanly alongside dark-glass ink and restores colors and fonts orthogonally");

        // Repeatedly opening/closing comment panel with 15 hidden pooled cells, detached cell rebinding,
        // YYLabel ignoreCommonProperties + setTextLayout: (20pt cached layout inside 21.5pt frame),
        // CTFontRef attributes, and FQCShortVideoCommentReplyCell must NEVER revert to 20pt or clip glyphs:
        HGAppearanceApply(@{@"enabled":@YES,@"fonts.enabled":@NO,@"panels.comment":@YES,@"panels.material":@"clear"},nil);
        FQVTransitionView *poolTrans=[[FQVTransitionView alloc] initWithFrame:root.bounds];
        poolTrans.backgroundColor=UIColor.blackColor;
        [root addSubview:poolTrans];
        FQCShortVideoCommentListViewController *poolPanel=[FQCShortVideoCommentListViewController_hmd_subfix_ new];
        [host addChildViewController:poolPanel];[poolPanel loadViewIfNeeded];
        poolPanel.view.frame=CGRectMake(0,root.bounds.size.height-440,root.bounds.size.width,440);
        poolPanel.view.backgroundColor=UIColor.whiteColor;
        UICollectionViewFlowLayout *poolFlow=[UICollectionViewFlowLayout new];
        FQCShortVideoCommentListCollectionView *poolList=[[FQCShortVideoCommentListCollectionView alloc]
            initWithFrame:poolPanel.view.bounds collectionViewLayout:poolFlow];
        [poolPanel.view addSubview:poolList];
        // Populate 15 hidden pooled cells (~45 subviews each = 675 hidden nodes) ahead of visible cells:
        for(NSUInteger p=0;p<15;p++) {
            FQCShortVideoCommentCell *pooled=[[FQCShortVideoCommentCell alloc] initWithFrame:CGRectMake(0,0,390,84)];
            pooled.hidden=YES;
            for(NSUInteger k=0;k<44;k++)[pooled.contentView addSubview:[[UIView alloc] initWithFrame:CGRectMake(0,0,10,10)]];
            [poolList addSubview:pooled];
        }
        // Build visible primary cell ("实在貌美") & reply cell ("回复 用户名 : 一点不像") while detached (window == nil):
        FQCShortVideoCommentCell *visCell=[[FQCShortVideoCommentCell alloc] initWithFrame:CGRectMake(0,84,390,84)];
        SSCommunityUserInfoView *visUserInfo=[[SSCommunityUserInfoView alloc] initWithFrame:CGRectMake(52,8,180,22)];
        YYLabel *visAuthor=[[YYLabel alloc] initWithFrame:visUserInfo.bounds];
        visAuthor.font=[UIFont systemFontOfSize:16];
        visAuthor.attributedText=[[NSAttributedString alloc] initWithString:@"无缘机"
            attributes:@{NSForegroundColorAttributeName:[UIColor colorWithWhite:0.45 alpha:1]}];
        [visUserInfo addSubview:visAuthor];
        FQCShortVideoCommentContentLabel *visBody=[[FQCShortVideoCommentContentLabel alloc] initWithFrame:CGRectMake(52,32,290,21.5)];
        visBody.font=[UIFont systemFontOfSize:20];
        NSMutableParagraphStyle *tallPS=[NSMutableParagraphStyle new];
        tallPS.minimumLineHeight=28.0;tallPS.maximumLineHeight=28.0;
        CTFontRef ctFont20=CTFontCreateWithName(CFSTR("Helvetica"),20.0,NULL);
        NSDictionary *layoutAttrs20=@{
            @"CTFont":(__bridge id)ctFont20,
            NSForegroundColorAttributeName:[UIColor colorWithWhite:0.10 alpha:1],
            NSParagraphStyleAttributeName:tallPS
        };
        if(ctFont20)CFRelease(ctFont20);
        NSAttributedString *attr20=[[NSAttributedString alloc] initWithString:@"实在貌美" attributes:layoutAttrs20];
        HGATestYYTextLayout *cachedLayout20=[HGATestYYTextLayout new];
        cachedLayout20.text=attr20;
        visBody.ignoreCommonProperties=YES;
        [visBody setTextLayout:cachedLayout20];
        [visCell.contentView addSubview:visUserInfo];[visCell.contentView addSubview:visBody];

        FQCShortVideoCommentReplyCell *visReply=[[FQCShortVideoCommentReplyCell alloc] initWithFrame:CGRectMake(0,172,390,76)];
        FQCShortVideoCommentContentLabel *replyBody=[[FQCShortVideoCommentContentLabel alloc] initWithFrame:CGRectMake(52,28,290,21.5)];
        replyBody.font=[UIFont systemFontOfSize:19.5];
        NSMutableAttributedString *replyAttr=[[NSMutableAttributedString alloc] initWithString:@"回复 用户名42608007 : 一点不像"
            attributes:@{NSForegroundColorAttributeName:[UIColor colorWithWhite:0.12 alpha:1]}];
        [replyAttr addAttribute:NSForegroundColorAttributeName value:[UIColor colorWithWhite:0.50 alpha:1] range:NSMakeRange(3,11)];
        replyBody.attributedText=replyAttr;
        [visReply.contentView addSubview:replyBody];

        BOOL allCyclesHarmonized=YES;
        for(NSUInteger cycle=0;cycle<4;cycle++) {
            // Simulate detached cell reuse & rebind before panel attaches to window:
            [poolPanel.view removeFromSuperview];
            visBody.ignoreCommonProperties=YES;
            [visBody setTextLayout:cachedLayout20];
            [visReply setModel:UIColor.whiteColor];
            HGAppearanceProcessView(visCell);
            HGAppearanceProcessView(visReply);
            if(visCell.superview!=poolList)[poolList addSubview:visCell];
            if(visReply.superview!=poolList)[poolList addSubview:visReply];
            [poolTrans addSubview:poolPanel.view];
            [poolPanel viewWillAppear:NO];[poolPanel viewDidAppear:NO];
            // Simulate host configTheme: during/after trait update rewriting 20pt textLayout:
            visBody.ignoreCommonProperties=YES;
            [visBody setTextLayout:cachedLayout20];
            [visCell configTheme:YES];
            [poolPanel viewDidLayoutSubviews];

            NSAttributedString *curVisText=visBody.textLayout.text ?: visBody.attributedText;
            UIFont *curVisFont=[curVisText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
            NSParagraphStyle *curVisPS=[curVisText attribute:NSParagraphStyleAttributeName atIndex:0 effectiveRange:NULL];
            UIFont *curAuthorFont=[visAuthor.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
            UIFont *curReplyFont=[replyBody.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
            BOOL cycleOK=!visBody.ignoreCommonProperties &&
                curVisFont!=nil && fabs(curVisFont.pointSize-14.0)<0.01 &&
                (!curVisPS || curVisPS.minimumLineHeight<=21.0) &&
                curAuthorFont!=nil && fabs(curAuthorFont.pointSize-12.5)<0.01 &&
                curReplyFont!=nil && fabs(curReplyFont.pointSize-14.0)<0.01 &&
                CGColorGetAlpha(visReply.contentView.backgroundColor.CGColor)<0.05;
            if(!cycleOK)allCyclesHarmonized=NO;
        }
        HGAppearanceSet(@"enabled",@NO,nil);
        BOOL poolRestored=visBody.ignoreCommonProperties &&
            fabs(replyBody.font.pointSize-19.5)<0.01;
        [poolPanel.view removeFromSuperview];[poolPanel removeFromParentViewController];
        [poolTrans removeFromSuperview];
        Check(allCyclesHarmonized && poolRestored,
            @"comment panel keeps 14pt/12.5pt typography and unclipped line height across repeated open/close cycles, 15 pooled hidden cells, YYLabel setTextLayout:/ignoreCommonProperties, CTFontRef runs, and reply cells");

        // === 1.8.7 regression: Half-screen comment panel 34pt G2 continuous-curvature top corners ===
        HGAppearanceApply(@{@"enabled":@YES,@"panels.comment":@YES,@"panels.material":@"clear"},nil);
        FQVTransitionView *curveTrans=[[FQVTransitionView alloc] initWithFrame:root.bounds];
        curveTrans.backgroundColor=UIColor.blackColor;
        [root addSubview:curveTrans];
        UIView *modalWrap=[[UIView alloc] initWithFrame:CGRectMake(0,root.bounds.size.height-520,root.bounds.size.width,520)];
        modalWrap.clipsToBounds=YES;
        modalWrap.layer.cornerRadius=12.0;
        modalWrap.layer.cornerCurve=kCACornerCurveCircular;
        CAShapeLayer *wrapMask12=[CAShapeLayer layer];
        wrapMask12.path=[UIBezierPath bezierPathWithRoundedRect:modalWrap.bounds
            byRoundingCorners:UIRectCornerTopLeft|UIRectCornerTopRight cornerRadii:CGSizeMake(12,12)].CGPath;
        modalWrap.layer.mask=wrapMask12;
        [curveTrans addSubview:modalWrap];

        FQCShortVideoCommentListViewController *curvePanel=[FQCShortVideoCommentListViewController_hmd_subfix_ new];
        [host addChildViewController:curvePanel];[curvePanel loadViewIfNeeded];
        curvePanel.view.frame=modalWrap.bounds;
        curvePanel.view.backgroundColor=UIColor.whiteColor;
        curvePanel.view.clipsToBounds=NO;
        curvePanel.view.layer.cornerRadius=12.0;
        curvePanel.view.layer.cornerCurve=kCACornerCurveCircular;
        CAShapeLayer *panelMask12=[CAShapeLayer layer];
        panelMask12.path=wrapMask12.path;
        curvePanel.view.layer.mask=panelMask12;
        FQReadingNavigationBar *curveNav=[[FQReadingNavigationBar alloc] initWithFrame:CGRectMake(0,0,modalWrap.bounds.size.width,48)];
        curveNav.clipsToBounds=YES;
        curveNav.layer.cornerRadius=8.0;
        curveNav.layer.cornerCurve=kCACornerCurveCircular;
        [curvePanel.view addSubview:curveNav];
        [modalWrap addSubview:curvePanel.view];[curvePanel didMoveToParentViewController:host];
        [curvePanel viewDidLayoutSubviews];
        UIVisualEffectView *curveGlass=(id)Find(curvePanel.view,@"honggo.appearance.material");
        Layout(curveGlass);
        // Simulate host FQVTransitionView re-imposing a 12pt circular mask during transition layout:
        curvePanel.view.layer.mask=panelMask12;
        [curveTrans layout];
        CACornerMask topTwo=(kCALayerMinXMinYCorner|kCALayerMaxXMinYCorner);
        BOOL curveCornersOK=curveGlass!=nil &&
            modalWrap.layer.mask==nil && curvePanel.view.layer.mask==nil &&
            curvePanel.view.clipsToBounds &&
            fabs(curvePanel.view.layer.cornerRadius-34.0)<0.01 &&
            [curvePanel.view.layer.cornerCurve isEqual:kCACornerCurveContinuous] &&
            curvePanel.view.layer.maskedCorners==topTwo &&
            fabs(modalWrap.layer.cornerRadius-34.0)<0.01 &&
            [modalWrap.layer.cornerCurve isEqual:kCACornerCurveContinuous] &&
            modalWrap.layer.maskedCorners==topTwo &&
            fabs(curveNav.layer.cornerRadius-34.0)<0.01 &&
            [curveNav.layer.cornerCurve isEqual:kCACornerCurveContinuous] &&
            curveNav.layer.maskedCorners==topTwo;
        if(@available(iOS 26.0,*)) {
            if(nativeGlass) {
                curveCornersOK &= fabs([curveGlass effectiveRadiusForCorner:UIRectCornerTopLeft]-34.0)<0.01 &&
                    fabs([curveGlass effectiveRadiusForCorner:UIRectCornerTopRight]-34.0)<0.01 &&
                    fabs([curveGlass effectiveRadiusForCorner:UIRectCornerBottomLeft]-0.0)<0.01 &&
                    fabs([curveGlass effectiveRadiusForCorner:UIRectCornerBottomRight]-0.0)<0.01;
            }
        }
        HGAppearanceSet(@"panels.comment",@NO,nil);
        [curvePanel viewDidLayoutSubviews];
        BOOL curveRestored=modalWrap.layer.mask==wrapMask12 &&
            curvePanel.view.layer.mask==panelMask12 &&
            !curvePanel.view.clipsToBounds &&
            fabs(curvePanel.view.layer.cornerRadius-12.0)<0.01 &&
            [curvePanel.view.layer.cornerCurve isEqual:kCACornerCurveCircular] &&
            fabs(modalWrap.layer.cornerRadius-12.0)<0.01 &&
            fabs(curveNav.layer.cornerRadius-8.0)<0.01;
        if(!(curveCornersOK && curveRestored)) {
            NSLog(@"COMMENT_CURVE_187 ok=%d rest=%d wrapMask=%d panelMask=%d clips=%d pR=%.2f wR=%.2f nR=%.2f",
                curveCornersOK,curveRestored,modalWrap.layer.mask!=nil,curvePanel.view.layer.mask!=nil,
                curvePanel.view.clipsToBounds,curvePanel.view.layer.cornerRadius,
                modalWrap.layer.cornerRadius,curveNav.layer.cornerRadius);
        }
        [curvePanel.view removeFromSuperview];[curvePanel removeFromParentViewController];
        [curveTrans removeFromSuperview];
        Check(curveCornersOK && curveRestored,
            @"comment panel strips host 12pt circular masks across wrapper/sheet/header, enforces 34pt G2 continuous top-only curvature with flat bottom corners, survives transition relayout, and restores losslessly");

        // === 1.6.1beta5 regression: iPad long-press popup typography harmonization ===
        HGAppearanceApply(@{@"enabled":@YES,@"fonts.enabled":@NO,@"fonts.scale":@1.0,@"panels.longpress":@YES,@"panels.material":@"clear"},nil);
        UIWindow *padLPWin=[[UIWindow alloc] initWithWindowScene:root.window.windowScene];
        padLPWin.frame=CGRectMake(0,0,820,1180);
        UIViewController *padLPHost=[UIViewController new];
        padLPWin.rootViewController=padLPHost;padLPWin.hidden=NO;[padLPHost loadViewIfNeeded];
        padLPHost.view.frame=padLPWin.bounds;
        FQVTransitionView *padLPTrans=[[FQVTransitionView alloc] initWithFrame:padLPHost.view.bounds];
        padLPTrans.backgroundColor=UIColor.blackColor;
        [padLPHost.view addSubview:padLPTrans];
        FQVShortVideoSettingsViewController *padLP=[FQVShortVideoSettingsViewController_hmd_subfix_ new];
        [padLPHost addChildViewController:padLP];[padLP loadViewIfNeeded];
        padLP.view.frame=CGRectMake(200,236,420,708);
        padLP.view.backgroundColor=[UIColor colorWithWhite:0.14 alpha:0.9];
        UITableView *padLPTable=[[UITableView alloc] initWithFrame:CGRectMake(0,28,420,680) style:UITableViewStyleInsetGrouped];
        padLP.tableView=padLPTable;[padLP.view addSubview:padLPTable];

        // Share header with one normal 11.5pt caption and one oversized 15pt caption:
        SSShortVideoMorePanelShareHeaderView *padShareHdr=[[SSShortVideoMorePanelShareHeaderView alloc] initWithFrame:CGRectMake(0,0,420,87)];
        SSShortVideoMorePanelShareHeaderCell *padShareWx=[[SSShortVideoMorePanelShareHeaderCell alloc] initWithFrame:CGRectMake(8,0,68,75)];
        UILabel *padWxLbl=[[UILabel alloc] initWithFrame:CGRectMake(0,56,68,19)];
        padWxLbl.text=@"微信";padWxLbl.font=[UIFont systemFontOfSize:11.5];
        [padShareWx.contentView addSubview:padWxLbl];[padShareHdr addSubview:padShareWx];
        SSShortVideoMorePanelShareHeaderCell *padShareWb=[[SSShortVideoMorePanelShareHeaderCell alloc] initWithFrame:CGRectMake(80,0,68,75)];
        UILabel *padWbLbl=[[UILabel alloc] initWithFrame:CGRectMake(0,56,68,19)];
        padWbLbl.text=@"微博";padWbLbl.font=[UIFont systemFontOfSize:15.0];
        [padShareWb.contentView addSubview:padWbLbl];[padShareHdr addSubview:padShareWb];
        [padLPTable addSubview:padShareHdr];

        // Row 0: SwitchOptionCell (当前倍速 20pt + 设置默认倍速 17pt + 1.25x chip 17pt):
        FQVShortVideoSettingsSwitchOptionCell *padSpeedRow=[[FQVShortVideoSettingsSwitchOptionCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        padSpeedRow.frame=CGRectMake(16,87,388,140);
        padSpeedRow.nativeTitleFont=[UIFont systemFontOfSize:20.0 weight:UIFontWeightMedium];
        padSpeedRow.nativeSettingsFont=[UIFont systemFontOfSize:17.0];
        padSpeedRow.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(49,19,80,28)];
        padSpeedRow.titleLabel.text=@"当前倍速";padSpeedRow.titleLabel.font=padSpeedRow.nativeTitleFont;
        padSpeedRow.settingsControl=[[UIControl alloc] initWithFrame:CGRectMake(246,2,125,62)];
        padSpeedRow.settingsLabel=[[UILabel alloc] initWithFrame:CGRectMake(0,19,102,24)];
        padSpeedRow.settingsLabel.text=@"设置默认倍速";padSpeedRow.settingsLabel.font=padSpeedRow.nativeSettingsFont;
        [padSpeedRow.settingsControl addSubview:padSpeedRow.settingsLabel];
        Class lpOptContCls=objc_lookUpClass("FQVShortVideoSettingsSwitchOptionContainerView");
        UIView *padSpeedCont=[[lpOptContCls alloc] initWithFrame:CGRectMake(17,76,354,48)];
        FQVShortVideoSettingsSwitchOptionView *padSpeedOpt=[[FQVShortVideoSettingsSwitchOptionView alloc] initWithFrame:CGRectMake(119,3,58,42)];
        UILabel *padSpeedChipLbl=[[UILabel alloc] initWithFrame:CGRectMake(0,0,58,42)];
        padSpeedChipLbl.text=@"1.25x";padSpeedChipLbl.font=[UIFont systemFontOfSize:17.0];
        [padSpeedOpt addSubview:padSpeedChipLbl];[padSpeedCont addSubview:padSpeedOpt];
        [padSpeedRow.contentView addSubview:padSpeedRow.titleLabel];
        [padSpeedRow.contentView addSubview:padSpeedRow.settingsControl];
        [padSpeedRow.contentView addSubview:padSpeedCont];
        [padLPTable addSubview:padSpeedRow];

        // Row 1: OptionCell (清晰度 20pt + 720P chip 17pt):
        FQVShortVideoSettingsOptionCell *padResRow=[[FQVShortVideoSettingsOptionCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        padResRow.frame=CGRectMake(16,227,388,54);
        padResRow.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(42,13,60,28)];
        padResRow.titleLabel.text=@"清晰度";padResRow.titleLabel.font=[UIFont systemFontOfSize:20.0];
        FQVShortVideoSettingsOptionView *padResOpt=[[FQVShortVideoSettingsOptionView alloc] initWithFrame:CGRectMake(191,6,63,42)];
        UILabel *padResChipLbl=[[UILabel alloc] initWithFrame:CGRectMake(1,1,61,40)];
        padResChipLbl.text=@"720P";padResChipLbl.font=[UIFont systemFontOfSize:17.0];
        [padResOpt addSubview:padResChipLbl];
        [padResRow.contentView addSubview:padResRow.titleLabel];[padResRow.contentView addSubview:padResOpt];
        [padLPTable addSubview:padResRow];

        // Row 2: SwitchCell (弹幕 20pt):
        FQVShortVideoSettingsSwitchCell *padDanRow=[[FQVShortVideoSettingsSwitchCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        padDanRow.frame=CGRectMake(16,281,388,54);
        padDanRow.nativeTitleFont=[UIFont systemFontOfSize:20.0];
        padDanRow.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(42,13,40,28)];
        padDanRow.titleLabel.text=@"弹幕";padDanRow.titleLabel.font=padDanRow.nativeTitleFont;
        [padDanRow.contentView addSubview:padDanRow.titleLabel];
        [padLPTable addSubview:padDanRow];

        // Row 3: ArrowCell with attributedText (清屏播放 20pt bold black -> 15pt bold white over clear glass):
        FQVShortVideoSettingsArrowCell *padArrowRow=[[FQVShortVideoSettingsArrowCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        padArrowRow.frame=CGRectMake(16,335,388,54);
        padArrowRow.nativePaint=[UIColor colorWithWhite:0.14 alpha:0.46];
        padArrowRow.nativeTitle=[[NSAttributedString alloc] initWithString:@"清屏播放" attributes:
            @{NSForegroundColorAttributeName:UIColor.blackColor,NSFontAttributeName:[UIFont boldSystemFontOfSize:20.0]}];
        padArrowRow.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(42,13,80,28)];
        padArrowRow.titleLabel.attributedText=padArrowRow.nativeTitle;
        [padArrowRow.contentView addSubview:padArrowRow.titleLabel];
        [padLPTable addSubview:padArrowRow];

        // Row 4: ArrowWithInfoCell (字体大小 21pt + 大号 17pt):
        FQVShortVideoSettingsArrowWithInfoCell *padInfoRow=[[FQVShortVideoSettingsArrowWithInfoCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        padInfoRow.frame=CGRectMake(16,389,388,54);
        padInfoRow.nativeTitleFont=[UIFont systemFontOfSize:21.0];
        padInfoRow.nativeInfoFont=[UIFont systemFontOfSize:17.0];
        padInfoRow.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(42,13,80,28)];
        padInfoRow.titleLabel.text=@"字体大小";padInfoRow.titleLabel.font=padInfoRow.nativeTitleFont;
        padInfoRow.infoLabel=[[UILabel alloc] initWithFrame:CGRectMake(320,15,34,24)];
        padInfoRow.infoLabel.text=@"大号";padInfoRow.infoLabel.font=padInfoRow.nativeInfoFont;
        [padInfoRow.contentView addSubview:padInfoRow.titleLabel];[padInfoRow.contentView addSubview:padInfoRow.infoLabel];
        [padLPTable addSubview:padInfoRow];

        [padLPTrans addSubview:padLP.view];[padLP didMoveToParentViewController:padLPHost];
        [padLP viewDidLayoutSubviews];
        [padSpeedRow refreshUIWhenApplayNewStyle];
        [padSpeedRow updateSettingsControlAppearance];
        [padDanRow refreshUIWhenApplayNewStyle];
        [padArrowRow refreshUIWhenApplayNewStyle];
        [padInfoRow refreshUIWhenApplayNewStyle];
        [padInfoRow setInfoLabelText:@"大号"];
        UIFont *padArrowFont=[padArrowRow.titleLabel.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        UIColor *padArrowInk=[padArrowRow.titleLabel.attributedText attribute:NSForegroundColorAttributeName atIndex:0 effectiveRange:NULL];
        CGFloat padArrowWhite=0;[padArrowInk getWhite:&padArrowWhite alpha:NULL];
        BOOL padLPHarmonized=fabs(padWxLbl.font.pointSize-11.5)<0.01 &&
            fabs(padWbLbl.font.pointSize-12.0)<0.01 &&
            fabs(padSpeedRow.titleLabel.font.pointSize-15.0)<0.01 &&
            fabs(padSpeedRow.settingsLabel.font.pointSize-13.0)<0.01 &&
            fabs(padSpeedChipLbl.font.pointSize-13.5)<0.01 &&
            fabs(padResRow.titleLabel.font.pointSize-15.0)<0.01 &&
            fabs(padResChipLbl.font.pointSize-13.5)<0.01 &&
            fabs(padDanRow.titleLabel.font.pointSize-15.0)<0.01 &&
            fabs(padArrowFont.pointSize-15.0)<0.01 &&
            (!nativeGlass || padArrowWhite>0.90) &&
            fabs(padInfoRow.titleLabel.font.pointSize-15.0)<0.01 &&
            fabs(padInfoRow.infoLabel.font.pointSize-13.0)<0.01;
        // Custom scale multiplies harmonized targets cleanly:
        HGAppearanceApply(@{@"fonts.enabled":@YES,@"fonts.scale":@1.1},nil);[padLP viewDidLayoutSubviews];
        BOOL padLPScaled=fabs(padSpeedRow.titleLabel.font.pointSize-15.0*1.1)<0.05 &&
            fabs(padSpeedChipLbl.font.pointSize-13.5*1.1)<0.05 &&
            fabs(padInfoRow.infoLabel.font.pointSize-13.0*1.1)<0.05;
        // iPhone (440x956) long-press popup keeps native sizes untouched when fonts.enabled=NO:
        HGAppearanceApply(@{@"fonts.enabled":@NO,@"fonts.scale":@1.0},nil);
        FQVShortVideoSettingsViewController *phoneLP=[FQVShortVideoSettingsViewController_hmd_subfix_ new];
        [host addChildViewController:phoneLP];[phoneLP loadViewIfNeeded];
        phoneLP.view.frame=CGRectMake(0,root.bounds.size.height-320,root.bounds.size.width,320);
        FQVShortVideoSettingsSwitchCell *phoneRow=[[FQVShortVideoSettingsSwitchCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
        phoneRow.frame=CGRectMake(16,40,388,54);
        phoneRow.titleLabel=[[UILabel alloc] initWithFrame:CGRectMake(42,13,80,28)];
        phoneRow.titleLabel.text=@"弹幕";phoneRow.titleLabel.font=[UIFont systemFontOfSize:20.0];
        [phoneRow.contentView addSubview:phoneRow.titleLabel];[phoneLP.view addSubview:phoneRow];
        [root addSubview:phoneLP.view];[phoneLP didMoveToParentViewController:host];
        [phoneLP viewDidLayoutSubviews];Layout(phoneRow);
        BOOL phoneLPUnchanged=fabs(phoneRow.titleLabel.font.pointSize-20.0)<0.01;
        [phoneLP.view removeFromSuperview];[phoneLP removeFromParentViewController];
        // Master disable restores every iPad long-press font losslessly:
        HGAppearanceSet(@"enabled",@NO,nil);
        UIFont *restoredPadArrowFont=[padArrowRow.titleLabel.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        BOOL padLPRestored=fabs(padWbLbl.font.pointSize-15.0)<0.01 &&
            fabs(padSpeedRow.titleLabel.font.pointSize-20.0)<0.01 &&
            fabs(padSpeedRow.settingsLabel.font.pointSize-17.0)<0.01 &&
            fabs(padSpeedChipLbl.font.pointSize-17.0)<0.01 &&
            fabs(padResRow.titleLabel.font.pointSize-20.0)<0.01 &&
            fabs(padResChipLbl.font.pointSize-17.0)<0.01 &&
            fabs(padDanRow.titleLabel.font.pointSize-20.0)<0.01 &&
            fabs(restoredPadArrowFont.pointSize-20.0)<0.01 &&
            fabs(padInfoRow.titleLabel.font.pointSize-21.0)<0.01 &&
            fabs(padInfoRow.infoLabel.font.pointSize-17.0)<0.01;
        [padLP.view removeFromSuperview];[padLP removeFromParentViewController];
        padLPWin.hidden=YES;padLPWin.rootViewController=nil;padLPWin.windowScene=nil;
        Check(padLPHarmonized && padLPScaled && phoneLPUnchanged && padLPRestored,
            [NSString stringWithFormat:@"iPad long-press popup harmonizes titles/options/info/share typography to unified iOS proportions alongside dark-glass ink and custom scale while preserving iPhone native sizes and lossless restore (harm=%d scale=%d phone=%d rest=%d)",
             padLPHarmonized,padLPScaled,phoneLPUnchanged,padLPRestored]);

        // Comment sheet element visibility toggles (collapse button, hot search + top inset,
        // placeholder-only hide keeping input box & typed drafts; works with panels.comment OFF too).
        HGAppearanceApply(@{@"enabled":@YES,@"panels.comment":@NO,
            @"panels.commentHideCloseButton":@NO,@"panels.commentHideHotSearch":@NO,@"panels.commentHideInputPlaceholder":@NO},nil);
        FQCShortVideoCommentListViewController *commentVC=[FQCShortVideoCommentListViewController new];
        [host addChildViewController:commentVC];
        commentVC.view.frame=CGRectMake(0,root.bounds.size.height-520,root.bounds.size.width,520);
        [root addSubview:commentVC.view];
        [commentVC didMoveToParentViewController:host];
        UIButton *collapseBtn=[UIButton buttonWithType:UIButtonTypeCustom];
        collapseBtn.frame=CGRectMake(16,12,24,24);
        [collapseBtn addTarget:commentVC action:sel_registerName("backBtnClick:") forControlEvents:UIControlEventTouchUpInside];
        [commentVC.view addSubview:collapseBtn];
        UICollectionViewFlowLayout *cLayout=[UICollectionViewFlowLayout new];
        FQCShortVideoCommentListCollectionView *cList=[[FQCShortVideoCommentListCollectionView alloc]
            initWithFrame:CGRectMake(0,50,root.bounds.size.width,380) collectionViewLayout:cLayout];
        cList.contentInset=UIEdgeInsetsMake(34,0,0,0);
        cList.contentOffset=CGPointMake(0,-34);
        FQCShortVideoCommentContentLabel *hotSearch=[[FQCShortVideoCommentContentLabel alloc]
            initWithFrame:CGRectMake(16,-28,root.bounds.size.width-32,20)];
        hotSearch.text=@"大家都在搜：凡人修仙";
        [cList addSubview:hotSearch];
        [commentVC.view addSubview:cList];
        FQCShortVideoBottomToolBar *cBar=[[FQCShortVideoBottomToolBar alloc]
            initWithFrame:CGRectMake(0,430,root.bounds.size.width,90)];
        UIView *cInputBox=[[UIView alloc] initWithFrame:CGRectMake(16,10,root.bounds.size.width-112,36)];
        UILabel *cPlaceholder=[[UILabel alloc] initWithFrame:CGRectMake(12,8,260,20)];
        cPlaceholder.text=@"有趣评论千千万，不如你也来一条?";
        FQCShortVideoCommentContentLabel *cDraft=[[FQCShortVideoCommentContentLabel alloc]
            initWithFrame:CGRectMake(12,8,260,20)];
        cDraft.text=@"已输入的草稿内容";
        cBar.contentLabel=cDraft;
        [cInputBox addSubview:cPlaceholder];
        [cInputBox addSubview:cDraft];
        [cBar addSubview:cInputBox];
        UIButton *cEmoji=[UIButton buttonWithType:UIButtonTypeCustom];
        cEmoji.frame=CGRectMake(root.bounds.size.width-44,14,28,28);
        [cBar addSubview:cEmoji];
        [commentVC.view addSubview:cBar];
        HGAppearanceProcessController(commentVC);
        BOOL defaultAllShown=!collapseBtn.hidden && !hotSearch.hidden && fabs(cList.contentInset.top-34.0)<0.5 &&
            !cPlaceholder.hidden && !cInputBox.hidden && !cDraft.hidden && !cEmoji.hidden;
        HGAppearanceApply(@{@"panels.commentHideCloseButton":@YES,@"panels.commentHideHotSearch":@YES,
            @"panels.commentHideInputPlaceholder":@YES},nil);
        HGAppearanceProcessController(commentVC);
        FQCShortVideoCommentTopSectionPlugin *activity=[FQCShortVideoCommentTopSectionPlugin new];
        FQCShortVideoCommentListViewModel *listModel=[FQCShortVideoCommentListViewModel new];
        FQCShortVideoTitleModel *reward=[FQCShortVideoTitleModel new],*notice=[FQCShortVideoTitleModel new];
        reward.header=@"活动";notice.header=@"公告";
        listModel.titleModels=@[reward];
        BOOL activityVisible=[activity shouldShowRankActivity] && listModel.titleModels.count==1;
        HGAppearanceSet(@"panels.commentHideActivity",@YES,nil);
        BOOL activityOff=![activity shouldShowRankActivity] && listModel.titleModels.count==0;
        NSArray *rotation=@[reward,notice];
        listModel.titleModels=rotation;
        Check([listModel.titleModels isEqual:@[notice]] && rotation.count==2,
            @"the comment title rotation keeps ordinary notices and leaves source models intact");
        cDraft.text=@"有趣评论千千万，不如你也来一条？";
        HGAppearanceProcessController(commentVC);
        BOOL sharedHintHidden=cDraft.hidden;
        cDraft.text=@"已输入的草稿内容";
        HGAppearanceProcessController(commentVC);
        HGAppearanceSet(@"panels.commentHideActivity",@NO,nil);
        Check(activityVisible && activityOff && [activity shouldShowRankActivity] &&
            [listModel.titleModels isEqual:rotation] && sharedHintHidden && !cDraft.hidden,
            @"rank activity can be disabled independently and reused hint label becomes visible for a draft");
        BOOL hiddenWithoutGlass=collapseBtn.hidden && hotSearch.hidden && fabs(cList.contentInset.top)<0.5 &&
            fabs(cList.contentOffset.y)<0.5 && cPlaceholder.hidden &&
            !cInputBox.hidden && !cDraft.hidden && !cEmoji.hidden;
        HGAppearanceSet(@"panels.comment",@YES,nil);
        HGAppearanceProcessController(commentVC);
        BOOL hiddenWithGlass=collapseBtn.hidden && hotSearch.hidden && cPlaceholder.hidden &&
            !cInputBox.hidden && !cDraft.hidden && !cEmoji.hidden;
        HGAppearanceApply(@{@"panels.commentHideCloseButton":@NO,@"panels.commentHideHotSearch":@NO,
            @"panels.commentHideInputPlaceholder":@NO},nil);
        HGAppearanceProcessController(commentVC);
        BOOL restoredAll=!collapseBtn.hidden && !hotSearch.hidden && fabs(cList.contentInset.top-34.0)<0.5 &&
            !cPlaceholder.hidden && !cInputBox.hidden && !cDraft.hidden && !cEmoji.hidden;
        [commentVC willMoveToParentViewController:nil];[commentVC.view removeFromSuperview];[commentVC removeFromParentViewController];
        Check(defaultAllShown && hiddenWithoutGlass && hiddenWithGlass && restoredAll,
            @"comment sheet toggles independently hide collapse button, hot search (+ inset), and placeholder text only without hiding the input box or draft");
    }@finally {
        [panel.view removeFromSuperview];[panel removeFromParentViewController];
        [transition removeFromSuperview];
        HGAppearanceReset();HGAppearanceApply(before,nil);
    }
}
