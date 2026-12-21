// The R10 scene contains this exact three-level episode-entry hierarchy. Keep
// rectangular host fills in the fixture so a rounded material alone cannot pass.
@interface FQVShortVideoBaseInsertView : UIView @end
@implementation FQVShortVideoBaseInsertView @end
@interface SSShortVideoBottomDistributionTextView : UIView
@property(nonatomic,strong) UILabel *textLabel;
@end
@implementation SSShortVideoBottomDistributionTextView @end
@interface SSShortVideoDistributionContentBaseView : UIView
@property(nonatomic,strong) UIImageView *imageView;
@property(nonatomic,strong) UIStackView *leftStackView;
@property(nonatomic,strong) UIStackView *centerStackView;
@property(nonatomic,strong) UIStackView *rightStackView;
@property(nonatomic,strong) SSShortVideoBottomDistributionTextView *titleView;
@end
@implementation SSShortVideoDistributionContentBaseView @end
@interface SSShortVideoDistributionContentView : SSShortVideoDistributionContentBaseView
@property(nonatomic,copy) void (^nativeArrange)(void);
- (void)adjustCenterStackView;
@end
@implementation SSShortVideoDistributionContentView
- (void)adjustCenterStackView { if(self.nativeArrange)self.nativeArrange(); }
@end
@interface HGAEpisodeTapFixture : NSObject
@property(nonatomic) NSUInteger taps;
- (void)open:(id)sender;
@end
@implementation HGAEpisodeTapFixture
- (void)open:(id)sender {self.taps++;}
@end

static CGRect HGATestEpisodeInk(UILabel *label,UIView *capsule) {
    CGRect text=[label textRectForBounds:label.bounds limitedToNumberOfLines:1];
    CGFloat width=MIN(text.size.width,[label sizeThatFits:CGSizeMake(CGFLOAT_MAX,text.size.height)].width);
    if(label.textAlignment==NSTextAlignmentRight)text.origin.x+=text.size.width-width;
    if(label.textAlignment==NSTextAlignmentCenter)text.origin.x+=(text.size.width-width)/2;
    text.size.width=width;
    return [label convertRect:text toView:capsule];
}
static BOOL HGATestEpisodeStartsAtLeft(UIView *icon,UILabel *label,UIView *capsule) {
    CGRect iconRect=[icon convertRect:icon.bounds toView:capsule];
    CGRect textRect=HGATestEpisodeInk(label,capsule);
    CGFloat leading=CGRectGetMinX(iconRect),gap=CGRectGetMinX(textRect)-CGRectGetMaxX(iconRect);
    if(label.text.length==0 || CGRectIsEmpty(textRect))return NO;
    for(UIView *node=label;node && node!=capsule.superview;node=node.superview) {
        if(node.hidden || node.alpha<=0.01)return NO;
        CGRect local=[capsule convertRect:textRect toView:node];
        if(node.clipsToBounds && !CGRectContainsRect(CGRectInset(node.bounds,-1,-1),local))return NO;
        if([node.layer.mask isKindOfClass:CAShapeLayer.class]) {
            CAShapeLayer *mask=(CAShapeLayer *)node.layer.mask;
            CGRect inMask=CGRectOffset(local,mask.bounds.origin.x-mask.frame.origin.x,mask.bounds.origin.y-mask.frame.origin.y);
            if(mask.path && !CGRectContainsRect(CGRectInset(CGPathGetBoundingBox(mask.path),-1,-1),inMask))return NO;
        }
    }
    return leading>=12 && leading<=26 && gap>=3 && gap<=10;
}

static void HGATestReusedPadEpisodeTitle(SSShortVideoBottomDistributionView *entry,SSShortVideoDistributionContentView *content) {
    UIView *glass=Find(entry,@"honggo.appearance.material");
    UIStackView *icons=[[UIStackView alloc] initWithFrame:CGRectMake(145,13,18,18)];
    UIImageView *play=[[UIImageView alloc] initWithFrame:icons.bounds];
    play.image=[UIImage systemImageNamed:@"play.rectangle.fill"];
    [icons addSubview:play];content.imageView=play;content.leftStackView=icons;[content addSubview:icons];
    UIStackView *center=[[UIStackView alloc] initWithFrame:CGRectMake(305,10,178,24)];
    center.clipsToBounds=YES;content.centerStackView=center;[content addSubview:center];
    SSShortVideoBottomDistributionTextView *title=[[SSShortVideoBottomDistributionTextView alloc] initWithFrame:center.bounds];
    title.clipsToBounds=YES;content.titleView=title;[center addSubview:title];
    content.userInteractionEnabled=YES;
    Layout(content);Layout(entry);
    CGRect firstGlyph=[play convertRect:play.bounds toView:glass];
    Check(glass && !play.hidden && !icons.hidden && title.subviews.count==0 &&
        fabs(CGRectGetMinX(firstGlyph)-16)<=0.5 && CGRectContainsRect(glass.bounds,firstGlyph),
        @"the host's mounted leading glyph is visible at 16pt on the first frame before any title label arrives");
    NSString *watch=@"观看完整漫剧 · 全80集";
    UILabel *label=[[UILabel alloc] initWithFrame:title.bounds];
    label.font=[UIFont systemFontOfSize:14];label.text=watch;title.textLabel=label;[title addSubview:label];
    Layout(content);
    Check(HGATestEpisodeStartsAtLeft(play,label,glass) && [label.text isEqualToString:watch],
        @"the iPad watch title arriving after an icon-only layout is fully visible beside the leading icon");

    NSMutableString *longAlbum=[NSMutableString stringWithString:@"合集 · 以平视视角看世界"];
    for(NSUInteger i=0;i<10;i++)[longAlbum appendString:@"记录平凡生活里的故事"];
    NSAttributedString *full=[[NSAttributedString alloc] initWithString:longAlbum
        attributes:@{NSFontAttributeName:label.font,NSForegroundColorAttributeName:UIColor.whiteColor}];
    CGRect hostCenter=CGRectMake(305,10,CGRectGetWidth(content.bounds)-20,24);
    center.bounds=(CGRect){CGPointZero,hostCenter.size};
    center.center=CGPointMake(CGRectGetMidX(hostCenter),CGRectGetMidY(hostCenter));
    title.frame=center.bounds;label.frame=title.bounds;
    label.attributedText=full;
    Layout(content);
    CGRect left=[play convertRect:play.bounds toView:glass],ink=HGATestEpisodeInk(label,glass);
    CGFloat leading=CGRectGetMinX(left),trailing=CGRectGetWidth(glass.bounds)-CGRectGetMaxX(ink);
    NSString *clipped=label.attributedText.string;
    Check(HGATestEpisodeStartsAtLeft(play,label,glass) && clipped.length>0 && clipped.length<full.length &&
        [full.string hasPrefix:clipped] && trailing>=leading-1 && trailing-leading<=label.font.pointSize+2,
        @"the reused album label shows the longest fitting prefix between matching content insets");
    HGAppearanceSet(@"player.episodeGlass",@NO,nil);Layout(entry);
    Check([label.attributedText isEqual:full] && CGRectEqualToRect(center.frame,hostCenter) &&
        CGAffineTransformIsIdentity(label.transform) && CGAffineTransformIsIdentity(icons.transform),
        @"disabling episode glass returns the latest native album title and stack geometry");

    HGAppearanceSet(@"player.episodeGlass",@YES,nil);Layout(entry);
    glass=Find(entry,@"honggo.appearance.material");
    NSString *shortAlbum=@"合集 · 以平视视角";
    label.text=shortAlbum;Layout(content);
    Check([label.text isEqualToString:shortAlbum] && HGATestEpisodeStartsAtLeft(play,label,glass),
        @"a short replacement on the same label does not inherit the preceding album's trim");
    [label removeFromSuperview];
    UILabel *replacement=[[UILabel alloc] initWithFrame:CGRectMake(130,0,170,24)];
    replacement.text=shortAlbum;replacement.font=label.font;
    [title addSubview:replacement];title.textLabel=replacement;
    for(NSUInteger pass=0;pass<2;pass++) {
        // The host can lay out the same model again without updating its string.
        center.center=CGPointMake(CGRectGetWidth(content.bounds)-40,22);
        Layout(content);
        Check(HGATestEpisodeStartsAtLeft(play,replacement,glass),
            @"a replaced label and a later geometry-only stack change retain the complete leading title");
    }
    [icons removeFromSuperview];[center removeFromSuperview];
    UIStackView *row=[[UIStackView alloc] initWithFrame:CGRectMake(130,10,500,24)];
    row.clipsToBounds=YES;
    UIImageView *albumIcon=[[UIImageView alloc] initWithFrame:CGRectMake(0,3,18,18)];
    albumIcon.image=[UIImage systemImageNamed:@"square.stack.3d.up.fill"];
    SSShortVideoBottomDistributionTextView *clippedTitle=[[SSShortVideoBottomDistributionTextView alloc]
        initWithFrame:CGRectMake(165,0,200,24)];
    clippedTitle.clipsToBounds=YES;
    UILabel *sharedLabel=[[UILabel alloc] initWithFrame:clippedTitle.bounds];sharedLabel.text=shortAlbum;
    clippedTitle.textLabel=sharedLabel;[clippedTitle addSubview:sharedLabel];
    [row addSubview:albumIcon];[row addSubview:clippedTitle];[content addSubview:row];
    content.imageView=albumIcon;content.leftStackView=nil;content.centerStackView=row;content.titleView=clippedTitle;
    Layout(content);
    Check(HGATestEpisodeStartsAtLeft(albumIcon,sharedLabel,glass) && [sharedLabel.text isEqual:shortAlbum],
        @"a shared stack keeps the complete label inside its independently clipping title wrapper after moving it beside the icon");
    content.nativeArrange=^{
        row.frame=CGRectMake(130,10,500,24);
        albumIcon.frame=CGRectMake(0,3,18,18);
        clippedTitle.frame=CGRectMake(0,0,200,24);
    };
    [content adjustCenterStackView];
    Check(HGATestEpisodeStartsAtLeft(albumIcon,sharedLabel,glass) && [sharedLabel.text isEqual:shortAlbum],
        @"after the native adaptive stack places the collection title over its icon, its text starts after the icon on the same update");
    content.nativeArrange=nil;
}

static BOOL HGAEpisodeRenderedCornersAreClear(UIView *view) {
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat defaultFormat];
    format.scale=1;format.opaque=NO;format.preferredRange=UIGraphicsImageRendererFormatRangeStandard;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:view.bounds.size format:format];
    UIImage *image=[renderer imageWithActions:^(UIGraphicsImageRendererContext *context){
        [view.layer renderInContext:context.CGContext];
    }];
    CGImageRef cg=image.CGImage;if(!cg)return NO;
    size_t width=CGImageGetWidth(cg),height=CGImageGetHeight(cg);
    if(width<10 || height<10)return NO;
    NSMutableData *pixels=[NSMutableData dataWithLength:width*height*4];
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef context=CGBitmapContextCreate(pixels.mutableBytes,width,height,8,width*4,space,
        kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);if(!context)return NO;
    CGContextDrawImage(context,CGRectMake(0,0,width,height),cg);CGContextRelease(context);
    const uint8_t *bytes=pixels.bytes;
    size_t samples[]={width+1,width*2-2,(height-2)*width+1,(height-1)*width-2};
    for(NSUInteger i=0;i<4;i++)if(bytes[samples[i]*4+3]>8)return NO;
    return bytes[((height/2)*width+width/2)*4+3]>245;
}
static void RunEpisodeGlassChecks(UIView *root) {
    HGAppearanceApply(@{@"enabled":@YES,@"player.episodeGlass":@YES,
        @"layout.episodes.hidden":@NO,@"layout.episodes.x":@0,
        @"layout.episodes.y":@0,@"layout.episodes.scale":@1},nil);
    CGFloat screenWidth=root.window.bounds.size.width;
    FQVShortVideoBaseInsertView *wideWrapper=[[FQVShortVideoBaseInsertView alloc] initWithFrame:CGRectMake(0,170,screenWidth,44)];
    wideWrapper.backgroundColor=UIColor.grayColor;
    SSShortVideoBottomDistributionView *wideEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:wideWrapper.bounds];
    SSShortVideoDistributionContentView *wideContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:wideEntry.bounds];
    // Device capture: the direct content retains the authored 440pt width.
    wideContent.autoresizingMask=UIViewAutoresizingNone;
    UIButton *trailing=[UIButton buttonWithType:UIButtonTypeCustom];
    trailing.frame=CGRectMake(screenWidth-32,0,32,44);trailing.autoresizingMask=UIViewAutoresizingFlexibleLeftMargin;
    [wideContent addSubview:trailing];
    UIView *wideBacking=[[UIView alloc] initWithFrame:wideContent.bounds];
    wideBacking.userInteractionEnabled=NO;wideBacking.backgroundColor=UIColor.blackColor;
    [wideContent addSubview:wideBacking];wideEntry.subBackgroundView=wideBacking;
    wideEntry.defaultContentView=wideContent;
    CGRect nativeWideFrame=wideEntry.frame;
    [wideEntry addSubview:wideContent];[wideWrapper addSubview:wideEntry];[root addSubview:wideWrapper];
    Layout(wideEntry);
    Check(CGRectGetMinX(wideEntry.frame)>=12 && CGRectGetMaxX(wideEntry.frame)<=screenWidth-12 &&
        CGRectEqualToRect(wideContent.bounds,wideEntry.bounds) && CGAffineTransformIsIdentity(wideEntry.transform) &&
        CGRectGetMaxX(trailing.frame)==CGRectGetWidth(wideEntry.bounds) &&
        [wideBacking.backgroundColor isEqual:UIColor.clearColor],
        @"edge-to-edge episode entry gains side margins through native layout width without scaling text");
    UIView *wideGlass=Find(wideEntry,@"honggo.appearance.material");
    Check(fabs(wideEntry.bounds.size.width-screenWidth*HGADockDefaultWidth)<0.01 && wideEntry.bounds.size.height==44 &&
        wideGlass.bounds.size.height==36 && HGTestMaterialRadius(wideGlass,18),
        @"the watching entry has a compact glass capsule inside its native-height hit target");
    CGRect insetWideFrame=wideEntry.frame;
    for(NSUInteger i=0;i<5;i++)Layout(wideEntry);
    Check(CGRectEqualToRect(wideEntry.frame,insetWideFrame) && [wideWrapper.backgroundColor isEqual:UIColor.clearColor],
        @"episode margin is stable across layouts and leaves no original full-width backing");
    UIView *capsule=Find(root.window,@"honggo.appearance.dock.capsule");
    id savedWidth=HGAppearanceValue(@"dock.width");
    HGAppearanceSet(@"player.episodeDockWidth",@YES,nil);
    for(NSNumber *ratio in @[@0.84,@0.97]) {
        HGAppearanceSet(@"dock.width",ratio,nil);
        Layout(wideEntry);
        CGRect entryRect=[wideEntry convertRect:wideGlass.frame toView:root.window];
        CGRect dockRect=[capsule convertRect:capsule.bounds toView:root.window];
        Check(capsule && fabs(CGRectGetMinX(entryRect)-CGRectGetMinX(dockRect))<0.5 &&
            fabs(CGRectGetMaxX(entryRect)-CGRectGetMaxX(dockRect))<0.5 &&
            CGRectGetWidth(wideContent.bounds)==CGRectGetWidth(wideGlass.bounds) &&
            wideEntry.bounds.size.height==44,@"the episode glass and native content follow both edges of the mounted Dock capsule");
    }
    HGAppearanceApply(@{@"player.episodeDockWidth":@NO,@"dock.width":@0.55},nil);
    Layout(wideEntry);
    Check(CGRectEqualToRect(wideEntry.frame,insetWideFrame),@"a shortened Dock leaves the fixed four-tab reference width centered when sync is off");
    HGAppearanceSet(@"dock.width",savedWidth,nil);
    wideContent.frame=nativeWideFrame;
    [wideEntry renderWithModel:@{@"background":UIColor.darkGrayColor,@"shade":UIColor.brownColor}];
    Check(CGRectEqualToRect(wideContent.bounds,wideEntry.bounds) &&
        [wideContent.backgroundColor isEqual:UIColor.clearColor] && [wideBacking.backgroundColor isEqual:UIColor.clearColor] &&
        [wideEntry hitTest:trailing.center withEvent:nil]==trailing,
        @"new-model native repaint removes the separate full-width backing and keeps the arrow hit target inside the glass");
    // Reproduce cell reuse for a medium-width collection entry (< 0.88 * screenWidth)
    // with a second inner pill layer and clipping rich text + episode suffix label.
    HGAppearanceSet(@"player.episodeDockWidth",@YES,nil);
    UIView *innerPlate=[[UIView alloc] initWithFrame:CGRectMake(0,4,297,36)];
    innerPlate.userInteractionEnabled=NO;
    innerPlate.layer.backgroundColor=[UIColor colorWithWhite:0 alpha:0.45].CGColor;
    [wideContent insertSubview:innerPlate aboveSubview:wideBacking];
    UIImageView *leadIcon=[[UIImageView alloc] initWithFrame:CGRectMake(14,15,14,14)];
    leadIcon.image=[UIImage systemImageNamed:@"square.stack.3d.up.fill"];
    [wideContent addSubview:leadIcon];
    NSMutableParagraphStyle *clipStyle=[NSMutableParagraphStyle new];
    clipStyle.lineBreakMode=NSLineBreakByClipping;
    UILabel *albumTitle=[[UILabel alloc] initWithFrame:CGRectMake(34,12,240,20)];
    albumTitle.numberOfLines=1;
    albumTitle.attributedText=[[NSAttributedString alloc] initWithString:@"合集 · 搞笑小品"
        attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:14 weight:UIFontWeightMedium],
                     NSParagraphStyleAttributeName:clipStyle}];
    UILabel *albumCount=[[UILabel alloc] initWithFrame:CGRectMake(276,12,80,20)];
    albumCount.numberOfLines=1;
    albumCount.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
    albumCount.text=@"· 全244集";
    [wideContent addSubview:albumTitle];[wideContent addSubview:albumCount];
    [trailing removeFromSuperview];
    [wideEntry renderWithModel:@{@"entryWidth":@356,@"background":UIColor.darkGrayColor,@"shade":UIColor.brownColor}];
    Layout(wideEntry);
    CGRect reusedGlass=[wideEntry convertRect:wideGlass.frame toView:root.window];
    CGRect currentDock=[capsule convertRect:capsule.bounds toView:root.window];
    CGFloat leftPad=CGRectGetMinX([leadIcon convertRect:leadIcon.bounds toView:wideGlass]);
    CGFloat rightInk=0;
    for(UILabel *lbl in @[albumTitle,albumCount]) {
        if(lbl.hidden || lbl.alpha<0.01)continue;
        CGRect tr=[lbl textRectForBounds:lbl.bounds limitedToNumberOfLines:1];
        if(!CGRectIsEmpty(tr))rightInk=MAX(rightInk,CGRectGetMaxX([lbl convertRect:tr toView:wideGlass]));
    }
    CGFloat rightPad=CGRectGetWidth(wideGlass.bounds)-rightInk;
    Check(fabs(CGRectGetMinX(reusedGlass)-CGRectGetMinX(currentDock))<0.5 &&
        fabs(CGRectGetMaxX(reusedGlass)-CGRectGetMaxX(currentDock))<0.5 &&
        (!innerPlate.layer.backgroundColor || CGColorGetAlpha(innerPlate.layer.backgroundColor)==0) &&
        HGATestEpisodeStartsAtLeft(leadIcon,albumTitle,wideGlass) && rightPad>leftPad+10 &&
        CGRectGetMinX(HGATestEpisodeInk(albumCount,wideGlass))>=CGRectGetMaxX(HGATestEpisodeInk(albumTitle,wideGlass))-0.5,
        @"a short collection title and episode count start beside the icon and leave the unused space on the right");
    // Simulate host SSShortVideoDistributionContentView relayout colliding leadIcon
    // with the label and slicing the trailing character against the capsule border.
    [albumCount removeFromSuperview];
    leadIcon.frame=CGRectMake(14,15,16,16);
    albumTitle.frame=CGRectMake(20,12,380,20);
    NSString *overflowingAlbum=@"合集 · 《国产经典抗战与历史战争电影合集》更新至第128集 · 全260集";
    albumTitle.attributedText=[[NSAttributedString alloc] initWithString:overflowingAlbum
        attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:14 weight:UIFontWeightMedium],
                     NSParagraphStyleAttributeName:clipStyle}];
    Layout(wideContent);
    CGRect iconInGlass=[leadIcon convertRect:leadIcon.bounds toView:wideGlass];
    CGRect titleTextRect=[albumTitle textRectForBounds:albumTitle.bounds limitedToNumberOfLines:1];
    CGRect titleInGlass=[albumTitle convertRect:titleTextRect toView:wideGlass];
    CGFloat symLeft=CGRectGetMinX(iconInGlass);
    CGFloat symRight=CGRectGetWidth(wideGlass.bounds)-CGRectGetMaxX(titleInGlass);
    Check(CGRectGetMinX(titleInGlass)>=CGRectGetMaxX(iconInGlass)+5.0 &&
        albumTitle.attributedText.length>0 &&
        albumTitle.attributedText.length<overflowingAlbum.length &&
        ![albumTitle.attributedText.string containsString:@"…"] &&
        [overflowingAlbum hasPrefix:albumTitle.attributedText.string] &&
        symLeft>=12 && symLeft<=26 && symRight>=symLeft-1 && symRight-symLeft<=albumTitle.font.pointSize+2,
        @"a long collection title keeps whole leading characters inside the same left and right padding budget");
    // Reproduce 7.4.5.33 centered multi-episode drama capsule: "观看完整短剧  [▶]  全20集"
    // inside 396pt wideGlass where the play icon sits BETWEEN two labels.
    [leadIcon removeFromSuperview];[albumTitle removeFromSuperview];
    UILabel *watchPrefix=[[UILabel alloc] initWithFrame:CGRectMake(118,12,88,20)];
    watchPrefix.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
    watchPrefix.text=@"观看完整短剧";
    UIImageView *midPlayIcon=[[UIImageView alloc] initWithFrame:CGRectMake(212,14,16,16)];
    midPlayIcon.image=[UIImage systemImageNamed:@"play.rectangle.fill"];
    UILabel *epTotal=[[UILabel alloc] initWithFrame:CGRectMake(234,12,48,20)];
    epTotal.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
    epTotal.text=@"全20集";
    [wideContent addSubview:watchPrefix];[wideContent addSubview:midPlayIcon];[wideContent addSubview:epTotal];
    Layout(wideContent);Layout(wideEntry);
    CGRect prefixInk=HGATestEpisodeInk(watchPrefix,wideGlass),totalInk=HGATestEpisodeInk(epTotal,wideGlass);
    Check(HGATestEpisodeStartsAtLeft(midPlayIcon,watchPrefix,wideGlass) &&
        [watchPrefix.text isEqualToString:@"观看完整短剧"] && [epTotal.text isEqualToString:@"全20集"] &&
        CGRectGetMinX(totalInk)>=CGRectGetMaxX(prefixInk)-0.5 && CGRectGetMinX(totalInk)-CGRectGetMaxX(prefixInk)<=10,
        @"a centered host title with a play icon between two labels becomes one leading icon followed by both complete labels");
    [watchPrefix removeFromSuperview];[midPlayIcon removeFromSuperview];[epTotal removeFromSuperview];
    [innerPlate removeFromSuperview];
    [wideContent addSubview:trailing];
    wideEntry.frame=nativeWideFrame;wideContent.frame=nativeWideFrame;
    HGAppearanceSet(@"player.episodeDockWidth",@NO,nil);
    Layout(wideEntry);
    HGAppearanceSet(@"player.episodeGlass",@NO,nil);
    Check(CGRectEqualToRect(wideEntry.frame,nativeWideFrame) && CGRectEqualToRect(wideContent.frame,nativeWideFrame) &&
        [wideBacking.backgroundColor isEqual:UIColor.brownColor] && [wideWrapper.backgroundColor isEqual:UIColor.grayColor],
        @"disabling episode glass restores the authored full-width entry and backing");
    [wideWrapper removeFromSuperview];HGAppearanceSet(@"player.episodeGlass",@YES,nil);
    CGRect frame=CGRectMake(0,0,300,44);
    FQVShortVideoBaseInsertView *wrapper=[[FQVShortVideoBaseInsertView alloc] initWithFrame:CGRectMake(10,220,300,44)];
    wrapper.backgroundColor=UIColor.darkGrayColor;
    SSShortVideoBottomDistributionView *entry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:frame];
    entry.backgroundColor=UIColor.grayColor;entry.layer.cornerRadius=3;
    entry.layer.maskedCorners=kCALayerMinXMinYCorner;
    SSShortVideoDistributionContentView *content=[[SSShortVideoDistributionContentView alloc] initWithFrame:frame];
    content.backgroundColor=UIColor.lightGrayColor;
    UIView *shade=[[UIView alloc] initWithFrame:frame];
    UIColor *nativeShade=[UIColor colorWithWhite:1 alpha:0.15];
    shade.backgroundColor=nativeShade;
    [content addSubview:shade];
    UIControl *button=[[UIControl alloc] initWithFrame:frame];button.backgroundColor=UIColor.systemBlueColor;
    HGAEpisodeTapFixture *action=[HGAEpisodeTapFixture new];
    [button addTarget:action action:@selector(open:) forControlEvents:UIControlEventTouchUpInside];
    [content addSubview:button];entry.defaultContentView=content;
    [entry addSubview:content];[wrapper addSubview:entry];[root addSubview:wrapper];
    Layout(entry);
    @try {
        UIView *material=Find(entry,@"honggo.appearance.material");
        Check(entry.clipsToBounds && wrapper.clipsToBounds && content.clipsToBounds &&
            fabs(entry.layer.cornerRadius-22)<0.01 && fabs(wrapper.layer.cornerRadius-22)<0.01 &&
            HGTestMaterialRadius(material,22),
            @"episode glass clips the native wrapper and content to the same capsule");
        Check([wrapper.backgroundColor isEqual:UIColor.clearColor] &&
            [content.backgroundColor isEqual:UIColor.clearColor] &&
            [shade.backgroundColor isEqual:UIColor.clearColor] && !shade.hidden &&
            [button.backgroundColor isEqual:UIColor.systemBlueColor],
            @"episode glass clears the native content and shade fills while keeping foreground and hit testing");
        Check(HGAEpisodeRenderedCornersAreClear(wrapper),
            @"episode rendering has transparent pixels at all four corners with opaque native content");
        Check(CGRectEqualToRect(entry.frame,frame) && CGRectEqualToRect(content.frame,frame) &&
            CGRectEqualToRect(button.frame,frame) &&
            [entry hitTest:CGPointMake(150,22) withEvent:nil]==button,
            @"episode corners preserve native geometry and center hit target");
        [button sendActionsForControlEvents:UIControlEventTouchUpInside];
        Check(action.taps==1,@"rounded episode entry forwards exactly one native action");
        for(NSUInteger i=0;i<8;i++)Layout(entry);
        Check(Count(entry,@"honggo.appearance.material")==1 && HGAEpisodeRenderedCornersAreClear(wrapper),
            @"repeated episode layout keeps a single rounded surface");
        UIColor *renderedBackground=[UIColor colorWithWhite:0 alpha:0.4];
        [entry renderWithModel:@{@"background":renderedBackground,@"shade":nativeShade}];
        Check([content.backgroundColor isEqual:UIColor.clearColor] && [shade.backgroundColor isEqual:UIColor.clearColor] &&
            Find(entry,@"honggo.appearance.material")==material,
            @"re-rendering the native entry keeps its glass and clears the repainted shade before the next layout");
        HGAppearanceSet(@"player.episodeGlass",@NO,nil);
        Check(!wrapper.clipsToBounds && !entry.clipsToBounds && !content.clipsToBounds &&
            fabs(entry.layer.cornerRadius-3)<0.01 && entry.layer.maskedCorners==kCALayerMinXMinYCorner &&
            [wrapper.backgroundColor isEqual:UIColor.darkGrayColor] &&
            [entry.backgroundColor isEqual:UIColor.grayColor] &&
            [content.backgroundColor isEqual:renderedBackground] && [shade.backgroundColor isEqual:nativeShade],
            @"disabling episode glass restores the latest native fills, clipping and individual corners");

        HGAppearanceSet(@"player.episodeGlass",@YES,nil);Layout(entry);
        content.backgroundColor=UIColor.systemRedColor;entry.layer.cornerRadius=7;
        HGAppearanceSet(@"player.episodeGlass",@NO,nil);
        Check([content.backgroundColor isEqual:UIColor.systemRedColor] && fabs(entry.layer.cornerRadius-7)<0.01,
            @"episode cleanup preserves later native background and corner updates");

        HGAppearanceSet(@"player.episodeGlass",@YES,nil);Layout(entry);
        UIView *other=[[UIView alloc] initWithFrame:wrapper.frame];other.backgroundColor=UIColor.systemGreenColor;
        [root addSubview:other];[other addSubview:entry];
        Check(!wrapper.clipsToBounds && [wrapper.backgroundColor isEqual:UIColor.darkGrayColor] &&
            !other.clipsToBounds && [other.backgroundColor isEqual:UIColor.systemGreenColor],
            @"same-window episode reuse immediately restores its old wrapper without requiring layout");
        [wrapper addSubview:entry];[other removeFromSuperview];Layout(entry);
        UIView *stableGlass=Find(entry,@"honggo.appearance.material");
        entry.hidden=YES;Layout(entry);
        Check(Find(entry,@"honggo.appearance.material")==stableGlass && entry.clipsToBounds &&
            [wrapper.backgroundColor isEqual:UIColor.clearColor],
            @"transient host hidden state preserves episode glass and clear backing while attached to the window");
        entry.hidden=NO;
        Check(Find(entry,@"honggo.appearance.material")==stableGlass && !entry.hidden &&
            [content.backgroundColor isEqual:UIColor.clearColor] && [wrapper.backgroundColor isEqual:UIColor.clearColor],
            @"unhiding the episode entry immediately keeps the same live glass surface without waiting for layout");
        [wrapper bringSubviewToFront:entry];
        [root bringSubviewToFront:wrapper];
        Check(Find(entry,@"honggo.appearance.material")==stableGlass && entry.clipsToBounds && wrapper.clipsToBounds &&
            [wrapper.backgroundColor isEqual:UIColor.clearColor],
            @"same-parent z-order reordering never tears down episode glass or wrapper corners");
        UIView *lateBacking=[[UIView alloc] initWithFrame:entry.bounds];
        lateBacking.backgroundColor=UIColor.blackColor;
        [entry addSubview:lateBacking];
        Check([lateBacking.backgroundColor isEqual:UIColor.clearColor] &&
            entry.subviews.firstObject==stableGlass,
            @"dynamically added host backing plates are cleared immediately behind the live glass");
        [lateBacking removeFromSuperview];
        [wrapper removeFromSuperview];
        [entry renderWithModel:@{@"background":UIColor.brownColor,@"shade":UIColor.darkGrayColor}];
        [root addSubview:wrapper];
        Check(Find(entry,@"honggo.appearance.material")!=nil &&
            [content.backgroundColor isEqual:UIColor.clearColor] && [wrapper.backgroundColor isEqual:UIColor.clearColor],
            @"re-attaching a wrapper after offscreen model rendering synchronously restores episode glass on frame zero");
        UIView *sibling=[[UIView alloc] initWithFrame:CGRectMake(0,0,20,20)];[wrapper addSubview:sibling];
        Check(!wrapper.clipsToBounds && [wrapper.backgroundColor isEqual:UIColor.darkGrayColor],
            @"adding native sibling content immediately releases wrapper clipping without requiring entry layout");
        [sibling removeFromSuperview];Layout(entry);
        [entry removeFromSuperview];
        Check(!wrapper.clipsToBounds && [wrapper.backgroundColor isEqual:UIColor.darkGrayColor] &&
            !entry.clipsToBounds && [content.backgroundColor isEqual:UIColor.brownColor],
            @"episode detach restores every owned surface without retaining the old wrapper");

        // 7.4.7 stacked episode capsule (275.66pt wide, leading icon stack at x=16,
        // overflowing text UIStackView at [38, 12, 269, 20], offscreen trailing stack at x=370).
        SSShortVideoBottomDistributionView *stackedEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(63,0,276,44)];
        SSShortVideoDistributionContentView *stackedContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:stackedEntry.bounds];
        UIStackView *leadStack=[[UIStackView alloc] initWithFrame:CGRectMake(16,12,20,20)];
        UIImageView *leadPlay=[[UIImageView alloc] initWithFrame:CGRectMake(0,0,20,20)];
        [leadStack addSubview:leadPlay];
        UIStackView *textStack=[[UIStackView alloc] initWithFrame:CGRectMake(38,12,269,20)];
        UILabel *longDrama=[[UILabel alloc] initWithFrame:CGRectMake(0,0,269,20)];
        longDrama.font=[UIFont systemFontOfSize:13 weight:UIFontWeightMedium];
        longDrama.text=@"漫剧 · 灵葫仙缘：葫中藏尽世间粮 · 全20集";
        [textStack addSubview:longDrama];
        UIStackView *offscreenTrail=[[UIStackView alloc] initWithFrame:CGRectMake(370,14,16,16)];
        [stackedContent addSubview:leadStack];[stackedContent addSubview:textStack];[stackedContent addSubview:offscreenTrail];
        [stackedEntry addSubview:stackedContent];[root addSubview:stackedEntry];
        HGAppearanceSet(@"player.episodeGlass",@YES,nil);
        Layout(stackedEntry);
        CGRect cappedTextInEntry=[textStack convertRect:textStack.bounds toView:stackedEntry];
        CGRect leadInEntry=[leadStack convertRect:leadStack.bounds toView:stackedEntry];
        CGFloat leftMargin=CGRectGetMinX(leadInEntry);
        CGFloat rightMargin=CGRectGetWidth(stackedEntry.bounds)-CGRectGetMaxX(cappedTextInEntry);
        Check(offscreenTrail.hidden && textStack.clipsToBounds && textStack.layer.mask!=nil &&
            longDrama.text.length<[@"漫剧 · 灵葫仙缘：葫中藏尽世间粮 · 全20集" length] &&
            ![longDrama.text hasSuffix:@"·"] && ![longDrama.text hasSuffix:@" " ] &&
            leftMargin>=14.0 && rightMargin>=14.0,
            @"7.4.7 stacked episode pill hides offscreen chevron, truncates whole characters cleanly with CA mask protection, and keeps symmetric >=14pt margins");
        HGAppearanceSet(@"player.episodeGlass",@NO,nil);Layout(stackedEntry);
        Check(!offscreenTrail.hidden && !textStack.layer.mask &&
            [longDrama.text isEqualToString:@"漫剧 · 灵葫仙缘：葫中藏尽世间粮 · 全20集"],
            @"disabling episode glass restores stacked episode pill full text, mask and trailing stack");
        [stackedEntry removeFromSuperview];

        // 7.4.7.32 split-gap episode pill: [▶] icon far left (x=36..51) and
        // "观看完整短剧 · 全96集" pushed far right (x=210..364) inside a 396pt capsule.
        SSShortVideoBottomDistributionView *splitEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(22,0,396,40)];
        SSShortVideoDistributionContentView *splitContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:splitEntry.bounds];
        UIImageView *splitPlay=[[UIImageView alloc] initWithFrame:CGRectMake(36,12.5,15,15)];
        UILabel *splitTitle=[[UILabel alloc] initWithFrame:CGRectMake(55,10,309,20)];
        splitTitle.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
        splitTitle.textAlignment=NSTextAlignmentRight;
        splitTitle.text=@"观看完整短剧 · 全96集";
        [splitContent addSubview:splitPlay];[splitContent addSubview:splitTitle];
        [splitEntry addSubview:splitContent];[root addSubview:splitEntry];
        HGAppearanceSet(@"player.episodeGlass",@YES,nil);
        Layout(splitEntry);
        Layout(splitEntry);
        CGRect splitPlayRect=[splitPlay convertRect:splitPlay.bounds toView:splitEntry];
        CGRect splitTitleTextBounds=[splitTitle textRectForBounds:splitTitle.bounds limitedToNumberOfLines:1];
        CGRect splitTitleInk=[splitTitle convertRect:splitTitleTextBounds toView:splitEntry];
        CGFloat splitGap=CGRectGetMinX(splitTitleInk)-CGRectGetMaxX(splitPlayRect);
        CGFloat splitLeftPad=CGRectGetMinX(splitPlayRect);
        CGFloat splitRightPad=CGRectGetWidth(splitEntry.bounds)-CGRectGetMaxX(splitTitleInk);
        Check(splitGap>=3.0 && splitGap<=10.0 && splitLeftPad>=12 && splitLeftPad<=26 &&
            splitRightPad>splitLeftPad+20 && [splitTitle.text isEqualToString:@"观看完整短剧 · 全96集"],
            @"a short watch entry keeps the complete title next to the leading play icon after a right-aligned host layout");
        [splitEntry removeFromSuperview];

        // Transiently hiding or restoring the Dock (comment/longpress sheet open,
        // hold-to-speed fade, or detail transition) must not stretch the episode capsule
        // back to full native width.
        UIView *dockView=Find(root.window,@"honggo.appearance.dock");
        if(dockView && !dockView.hidden) {
            UIView *hostBar=dockView.superview;
            FQVShortVideoBaseInsertView *holdWrapper=[[FQVShortVideoBaseInsertView alloc] initWithFrame:CGRectMake(0,170,screenWidth,44)];
            SSShortVideoBottomDistributionView *holdEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:holdWrapper.bounds];
            SSShortVideoDistributionContentView *holdContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:holdEntry.bounds];
            [holdEntry addSubview:holdContent];[holdWrapper addSubview:holdEntry];[root addSubview:holdWrapper];
            HGAppearanceApply(@{@"player.episodeDockWidth":@YES,@"dock.width":@0.72},nil);
            Layout(holdEntry);
            CGFloat matchedWidth=CGRectGetWidth(holdEntry.bounds);
            dockView.hidden=YES;
            Layout(holdEntry);
            CGFloat hiddenDockWidth=CGRectGetWidth(holdEntry.bounds);
            dockView.hidden=NO;
            HGAppearanceRestoreDock(hostBar);
            Layout(holdEntry);
            CGFloat restoredDockWidth=CGRectGetWidth(holdEntry.bounds);
            HGAppearanceLayoutDock(hostBar,nil);
            [holdWrapper removeFromSuperview];
            HGAppearanceApply(@{@"player.episodeDockWidth":@NO,@"dock.width":savedWidth},nil);
            Check(matchedWidth<screenWidth*0.85 && fabs(hiddenDockWidth-matchedWidth)<0.5 &&
                fabs(restoredDockWidth-matchedWidth)<0.5,
                @"hiding or transiently restoring the Dock does not stretch the episode capsule back to full width");
        }

        // AutoLayout-managed split-gap UIStackView inside a narrow 276pt capsule must
        // never collapse stack width to 0, blank out text, or fight AutoLayout frames.
        SSShortVideoBottomDistributionView *alEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(63,0,276,44)];
        SSShortVideoDistributionContentView *alContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:alEntry.bounds];
        UIStackView *alLeadStack=[[UIStackView alloc] initWithFrame:CGRectZero];
        alLeadStack.translatesAutoresizingMaskIntoConstraints=NO;
        UIImageView *alPlayIcon=[[UIImageView alloc] initWithFrame:CGRectMake(0,0,16,16)];
        [alLeadStack addArrangedSubview:alPlayIcon];
        UIStackView *alTextStack=[[UIStackView alloc] initWithFrame:CGRectZero];
        alTextStack.translatesAutoresizingMaskIntoConstraints=NO;
        UILabel *alTitle=[[UILabel alloc] initWithFrame:CGRectZero];
        alTitle.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
        alTitle.text=@"观看完整短剧 · 全96集";
        [alTextStack addArrangedSubview:alTitle];
        [alContent addSubview:alLeadStack];[alContent addSubview:alTextStack];
        [alEntry addSubview:alContent];[root addSubview:alEntry];
        [NSLayoutConstraint activateConstraints:@[
            [alLeadStack.leadingAnchor constraintEqualToAnchor:alContent.leadingAnchor constant:16],
            [alLeadStack.centerYAnchor constraintEqualToAnchor:alContent.centerYAnchor],
            [alPlayIcon.widthAnchor constraintEqualToConstant:16],
            [alPlayIcon.heightAnchor constraintEqualToConstant:16],
            [alTextStack.leadingAnchor constraintEqualToAnchor:alContent.leadingAnchor constant:220],
            [alTextStack.centerYAnchor constraintEqualToAnchor:alContent.centerYAnchor],
            [alTextStack.widthAnchor constraintEqualToConstant:154],
            [alTextStack.heightAnchor constraintEqualToConstant:20],
        ]];
        CGFloat alSettledWidth=0;
        BOOL alWidthStable=YES;
        for(NSUInteger pass=0;pass<10;pass++) {
            Layout(alContent);Layout(alEntry);
            if(pass==2)alSettledWidth=CGRectGetWidth(alTextStack.bounds);
            else if(pass>2 && fabs(CGRectGetWidth(alTextStack.bounds)-alSettledWidth)>0.25)alWidthStable=NO;
        }
        CGFloat alNeededWidth=[alTitle sizeThatFits:CGSizeMake(4096,20)].width;
        CGRect alPlayVisual=[alPlayIcon convertRect:alPlayIcon.bounds toView:alEntry];
        CGRect alTitleVisual=[alTitle convertRect:[alTitle textRectForBounds:alTitle.bounds limitedToNumberOfLines:1] toView:alEntry];
        CGFloat alGap=CGRectGetMinX(alTitleVisual)-CGRectGetMaxX(alPlayVisual);
        HGAppearanceSet(@"player.episodeGlass",@NO,nil);
        Layout(alContent);Layout(alEntry);
        CGFloat alRestoredWidth=CGRectGetWidth(alTextStack.bounds);
        HGAppearanceSet(@"player.episodeGlass",@YES,nil);
        Check(!alTextStack.hidden && !alTitle.hidden &&
            [alTitle.text isEqualToString:@"观看完整短剧 · 全96集"] &&
            alWidthStable && alSettledWidth>=alNeededWidth-0.5 &&
            fabs(alRestoredWidth-154.0)<0.5 &&
            alGap>=0.0 && alGap<=10.0 &&
            CGRectGetMinX(alPlayVisual)>=12.0 && CGRectGetMinX(alPlayVisual)<=26.0 &&
            CGRectGetMaxX(alTitleVisual)<=CGRectGetWidth(alEntry.bounds)-10.0,
            @"AutoLayout split-gap episode stack widens its fixed width constraint for enlarged text without frame-fighting, keeps full text unclipped inside 276pt, and restores 154pt on disable");
        [alEntry removeFromSuperview];

        // iPad portrait (820x1180) and landscape (1180x820) with floating TabBar.m glass
        // align the episode capsule to the floating glass bar instead of stretching full width.
        id savedDockEnabled=HGAppearanceValue(@"dock.enabled");
        HGAppearanceApply(@{@"dock.enabled":@NO,@"player.episodeDockWidth":@NO,@"player.episodeGlass":@YES},nil);
        UIWindow *ipadWindow=[[UIWindow alloc] initWithWindowScene:root.window.windowScene];
        ipadWindow.frame=CGRectMake(0,0,820,1180);
        UIViewController *ipadVC=[UIViewController new];
        ipadWindow.rootViewController=ipadVC;ipadWindow.hidden=NO;
        [ipadVC loadViewIfNeeded];ipadVC.view.frame=ipadWindow.bounds;
        SSTabBar *ipadBar=[[SSTabBar alloc] initWithFrame:CGRectMake(0,1126,820,54)];
        ipadBar.contentView.frame=CGRectMake(150,0,520,54);
        [ipadVC.view addSubview:ipadBar];
        Layout(ipadBar);
        FQVShortVideoBaseInsertView *ipadWrapper=[[FQVShortVideoBaseInsertView alloc] initWithFrame:CGRectMake(0,1060,820,44)];
        SSShortVideoBottomDistributionView *ipadEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:ipadWrapper.bounds];
        SSShortVideoDistributionContentView *ipadContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:ipadEntry.bounds];
        [ipadEntry addSubview:ipadContent];[ipadWrapper addSubview:ipadEntry];[ipadVC.view addSubview:ipadWrapper];
        Layout(ipadEntry);
        CGFloat ipadPortraitWidth=CGRectGetWidth(ipadEntry.bounds);
        [ipadWrapper removeFromSuperview];[ipadBar removeFromSuperview];
        ipadWindow.hidden=YES;ipadWindow.rootViewController=nil;ipadWindow.windowScene=nil;

        UIWindow *ipadLandWindow=[[UIWindow alloc] initWithWindowScene:root.window.windowScene];
        ipadLandWindow.frame=CGRectMake(0,0,1180,820);
        UIViewController *ipadLandVC=[UIViewController new];
        ipadLandWindow.rootViewController=ipadLandVC;ipadLandWindow.hidden=NO;
        [ipadLandVC loadViewIfNeeded];ipadLandVC.view.frame=ipadLandWindow.bounds;
        SSTabBar *ipadLandBar=[[SSTabBar alloc] initWithFrame:CGRectMake(0,766,1180,54)];
        ipadLandBar.contentView.frame=CGRectMake(150,0,880,54);
        [ipadLandVC.view addSubview:ipadLandBar];
        Layout(ipadLandBar);
        FQVShortVideoBaseInsertView *ipadLandWrapper=[[FQVShortVideoBaseInsertView alloc] initWithFrame:CGRectMake(0,700,1180,44)];
        SSShortVideoBottomDistributionView *ipadLandEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:ipadLandWrapper.bounds];
        SSShortVideoDistributionContentView *ipadLandContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:ipadLandEntry.bounds];
        [ipadLandEntry addSubview:ipadLandContent];[ipadLandWrapper addSubview:ipadLandEntry];[ipadLandVC.view addSubview:ipadLandWrapper];
        Layout(ipadLandEntry);
        CGFloat ipadLandscapeWidth=CGRectGetWidth(ipadLandEntry.bounds);
        ipadLandEntry.defaultContentView=ipadLandContent;
        HGATestReusedPadEpisodeTitle(ipadLandEntry,ipadLandContent);
        [ipadLandWrapper removeFromSuperview];[ipadLandBar removeFromSuperview];
        ipadLandWindow.hidden=YES;ipadLandWindow.rootViewController=nil;ipadLandWindow.windowScene=nil;
        HGAppearanceApply(@{@"dock.enabled":savedDockEnabled ?: @YES,@"player.episodeDockWidth":@NO},nil);
        if([root.nextResponder isKindOfClass:SSTabBarController.class]) {
            SSTabBarController *tabHost=(SSTabBarController *)root.nextResponder;
            HGAppearanceLayoutDock(tabHost.customTabBar,tabHost);
        }
        Check(fabs(ipadPortraitWidth-520.0)<1.0 && fabs(ipadLandscapeWidth-880.0)<1.0,
            @"iPad portrait and landscape episode capsules match the floating TabBar glass width instead of stretching to 738pt or 1180pt");

        // Primary text in an episode capsule must never be blanked out on a narrow transient frame.
        SSShortVideoBottomDistributionView *blankGuard=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(20,0,60,40)];
        SSShortVideoDistributionContentView *blankContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:blankGuard.bounds];
        UIStackView *blankStack=[[UIStackView alloc] initWithFrame:CGRectMake(58,10,180,20)];
        UILabel *blankLabel=[[UILabel alloc] initWithFrame:CGRectMake(0,0,180,20)];
        blankLabel.text=@"合集 · 刑侦纪实系列剧";
        [blankStack addSubview:blankLabel];[blankContent addSubview:blankStack];
        [blankGuard addSubview:blankContent];[root addSubview:blankGuard];
        Layout(blankGuard);
        blankGuard.frame=CGRectMake(20,0,276,40);
        blankContent.frame=blankGuard.bounds;
        blankStack.frame=CGRectMake(16,10,180,20);
        Layout(blankGuard);
        Check(!blankStack.hidden && !blankLabel.hidden && blankLabel.text.length>0,
            @"transient narrow episode layout never leaves the capsule blank or hides its text stack");
        [blankGuard removeFromSuperview];

        // Episode capsule width must stay rock-steady when layout.episodes.y / scale
        // are customized (e.g. y=-8, scale=0.70) across content relayouts and host frame resets.
        FQVShortVideoBaseInsertView *scaledWrap=[[FQVShortVideoBaseInsertView alloc] initWithFrame:CGRectMake(0,170,screenWidth,62)];
        SSShortVideoBottomDistributionView *scaledEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:scaledWrap.bounds];
        SSShortVideoDistributionContentView *scaledContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:scaledEntry.bounds];
        scaledEntry.defaultContentView=scaledContent;
        [scaledEntry addSubview:scaledContent];[scaledWrap addSubview:scaledEntry];[root addSubview:scaledWrap];
        HGAppearanceApply(@{@"player.episodeGlass":@YES,@"player.episodeDockWidth":@NO,
            @"layout.episodes.y":@-8,@"layout.episodes.scale":@0.70},nil);
        Layout(scaledContent);Layout(scaledEntry);
        CGFloat initialVisualW=CGRectGetWidth([scaledEntry convertRect:scaledEntry.bounds toView:root.window]);
        BOOL stableScaledWidth=initialVisualW<screenWidth*0.80 && initialVisualW>120.0;
        for(NSUInteger pass=0;pass<8;pass++) {
            if(pass%2==1)scaledEntry.frame=scaledWrap.bounds;
            Layout(scaledContent);Layout(scaledEntry);
            CGFloat curVisualW=CGRectGetWidth([scaledEntry convertRect:scaledEntry.bounds toView:root.window]);
            if(fabs(curVisualW-initialVisualW)>0.75)stableScaledWidth=NO;
        }
        HGAppearanceApply(@{@"layout.episodes.y":@0,@"layout.episodes.scale":@1.0},nil);
        [scaledWrap removeFromSuperview];
        Check(stableScaledWidth,
            @"customized episode capsule y/scale keeps constant inset width across content passes and host full-width frame resets");

        // Independent fonts.episodeSize matches the 16pt top channel bar by default,
        // responds to its slider (e.g. 20pt), composes with fonts.enabled scale, and restores on disable.
        SSShortVideoBottomDistributionView *fontEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(20,240,360,44)];
        SSShortVideoDistributionContentView *fontContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:fontEntry.bounds];
        SSShortVideoBottomDistributionTextView *fontText=[[SSShortVideoBottomDistributionTextView alloc] initWithFrame:CGRectMake(40,10,280,24)];
        UILabel *epLbl=[[UILabel alloc] initWithFrame:fontText.bounds];
        epLbl.attributedText=[[NSAttributedString alloc] initWithString:@"观看完整短剧 · 全340集"
            attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:21 weight:UIFontWeightMedium]}];
        fontText.textLabel=epLbl;[fontText addSubview:epLbl];
        fontContent.titleView=fontText;[fontContent addSubview:fontText];
        fontEntry.defaultContentView=fontContent;[fontEntry addSubview:fontContent];
        [root addSubview:fontEntry];
        HGAppearanceApply(@{@"enabled":@YES,@"fonts.enabled":@NO,@"fonts.episodeSize":@16},nil);
        Layout(fontText);Layout(fontEntry);
        UIFont *epDefaultFont=[epLbl.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        HGAppearanceSet(@"fonts.episodeSize",@20,nil);Layout(fontText);Layout(fontEntry);
        UIFont *epCustomFont=[epLbl.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        HGAppearanceApply(@{@"fonts.enabled":@YES,@"fonts.scale":@0.9},nil);Layout(fontText);Layout(fontEntry);
        UIFont *epScaledFont=[epLbl.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        HGAppearanceApply(@{@"enabled":@NO,@"fonts.enabled":@NO,@"fonts.episodeSize":@16},nil);Layout(fontEntry);
        UIFont *epRestoredFont=[epLbl.attributedText attribute:NSFontAttributeName atIndex:0 effectiveRange:NULL];
        HGAppearanceSet(@"enabled",@YES,nil);
        [fontEntry removeFromSuperview];
        Check(fabs(epDefaultFont.pointSize-16.0)<0.05 &&
            fabs(epCustomFont.pointSize-20.0)<0.05 &&
            fabs(epScaledFont.pointSize-18.0)<0.05 &&
            fabs(epRestoredFont.pointSize-21.0)<0.05,
            @"watching-full-episode title defaults to 16pt matching top channel bar, honors fonts.episodeSize slider and font scale, and restores host font when disabled");

        // Wide non-Dock-following capsule (full screen width inset to 90%) with host 14pt-sized
        // clipping containers (148pt wide) enlarged to 16pt must widen label, titleView and
        // centerStackView so the full "观看完整短剧 · 全627集" renders without chopping trailing digits.
        SSShortVideoBottomDistributionView *fullEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(0,240,screenWidth,44)];
        SSShortVideoDistributionContentView *fullContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:fullEntry.bounds];
        UIStackView *fullLead=[[UIStackView alloc] initWithFrame:CGRectMake(16,13,18,18)];
        UIImageView *fullPlay=[[UIImageView alloc] initWithFrame:fullLead.bounds];
        fullPlay.image=[UIImage systemImageNamed:@"play.rectangle.fill"];
        [fullLead addSubview:fullPlay];
        UIStackView *fullCenter=[[UIStackView alloc] initWithFrame:CGRectMake(40,10,148,24)];
        fullCenter.clipsToBounds=YES;
        SSShortVideoBottomDistributionTextView *fullTitleView=[[SSShortVideoBottomDistributionTextView alloc] initWithFrame:CGRectMake(0,0,148,24)];
        fullTitleView.clipsToBounds=YES;
        UILabel *fullLabel=[[UILabel alloc] initWithFrame:CGRectMake(0,0,148,24)];
        fullLabel.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
        fullLabel.text=@"观看完整短剧 · 全627集";
        fullTitleView.textLabel=fullLabel;[fullTitleView addSubview:fullLabel];
        [fullCenter addSubview:fullTitleView];
        fullContent.imageView=fullPlay;fullContent.leftStackView=fullLead;
        fullContent.centerStackView=fullCenter;fullContent.titleView=fullTitleView;
        [fullContent addSubview:fullLead];[fullContent addSubview:fullCenter];
        fullEntry.defaultContentView=fullContent;[fullEntry addSubview:fullContent];
        [root addSubview:fullEntry];
        HGAppearanceApply(@{@"enabled":@YES,@"player.episodeGlass":@YES,@"player.episodeDockWidth":@NO,@"fonts.episodeSize":@16},nil);
        Layout(fullContent);Layout(fullEntry);
        UIView *fullGlass=Find(fullEntry,@"honggo.appearance.material");
        CGFloat fullRequiredW=[fullLabel sizeThatFits:CGSizeMake(4096,24)].width;
        BOOL fullUnclipped=[fullLabel.text isEqualToString:@"观看完整短剧 · 全627集"] &&
            CGRectGetWidth(fullLabel.bounds)>=fullRequiredW-0.5 &&
            CGRectGetWidth(fullTitleView.bounds)>=fullRequiredW-0.5 &&
            CGRectGetWidth(fullCenter.bounds)>=fullRequiredW-0.5 &&
            HGATestEpisodeStartsAtLeft(fullPlay,fullLabel,fullGlass);
        HGAppearanceSet(@"player.episodeGlass",@NO,nil);Layout(fullEntry);
        BOOL fullRestored=fabs(CGRectGetWidth(fullLabel.bounds)-148.0)<0.5 &&
            fabs(CGRectGetWidth(fullTitleView.bounds)-148.0)<0.5 &&
            fabs(CGRectGetWidth(fullCenter.bounds)-148.0)<0.5;
        HGAppearanceSet(@"player.episodeGlass",@YES,nil);
        [fullEntry removeFromSuperview];
        Check(fullUnclipped && fullRestored,
            @"wide non-Dock episode pill widens host 14pt-sized label and clipping containers to show the full 16pt title unclipped and restores native widths on disable");

        // Narrow Dock-width capsule (256pt) with overflowing text trims cleanly on whole
        // characters with zero half-cut glyphs and equal left/right margins.
        SSShortVideoBottomDistributionView *symEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:CGRectMake(72,240,256,44)];
        SSShortVideoDistributionContentView *symContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:symEntry.bounds];
        UIStackView *symLead=[[UIStackView alloc] initWithFrame:CGRectMake(16,13,18,18)];
        UIImageView *symPlay=[[UIImageView alloc] initWithFrame:symLead.bounds];
        symPlay.image=[UIImage systemImageNamed:@"play.rectangle.fill"];
        [symLead addSubview:symPlay];
        UIStackView *symCenter=[[UIStackView alloc] initWithFrame:CGRectMake(40,10,148,24)];
        symCenter.clipsToBounds=YES;
        SSShortVideoBottomDistributionTextView *symTitleView=[[SSShortVideoBottomDistributionTextView alloc] initWithFrame:CGRectMake(0,0,148,24)];
        symTitleView.clipsToBounds=YES;
        UILabel *symLabel=[[UILabel alloc] initWithFrame:CGRectMake(0,0,148,24)];
        symLabel.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
        NSString *symLong=@"合集 · 仙界藏着个凡人细作 · 全627集";
        symLabel.text=symLong;
        symTitleView.textLabel=symLabel;[symTitleView addSubview:symLabel];
        [symCenter addSubview:symTitleView];
        symContent.imageView=symPlay;symContent.leftStackView=symLead;
        symContent.centerStackView=symCenter;symContent.titleView=symTitleView;
        [symContent addSubview:symLead];[symContent addSubview:symCenter];
        symEntry.defaultContentView=symContent;[symEntry addSubview:symContent];
        [root addSubview:symEntry];
        Layout(symContent);Layout(symEntry);
        UIView *symGlass=Find(symEntry,@"honggo.appearance.material");
        CGRect symIconRect=[symPlay convertRect:symPlay.bounds toView:symGlass];
        CGRect symInkRect=HGATestEpisodeInk(symLabel,symGlass);
        CGFloat symLeftMargin=CGRectGetMinX(symIconRect);
        CGFloat symRightMargin=CGRectGetWidth(symGlass.bounds)-CGRectGetMaxX(symInkRect);
        CGFloat symFitW=[symLabel sizeThatFits:CGSizeMake(4096,24)].width;
        BOOL symClean=symLabel.text.length>0 && symLabel.text.length<symLong.length &&
            [symLong hasPrefix:symLabel.text] &&
            ![symLabel.text containsString:@"…"] &&
            ![symLabel.text hasSuffix:@"·"] && ![symLabel.text hasSuffix:@" "] &&
            CGRectGetWidth(symLabel.bounds)>=symFitW-0.5 &&
            CGRectGetWidth(symTitleView.bounds)>=symFitW-0.5 &&
            CGRectGetWidth(symCenter.bounds)>=symFitW-0.5 &&
            symLeftMargin>=15.0 && symRightMargin>=15.0 &&
            fabs(symLeftMargin-symRightMargin)<=1.5;
        HGAppearanceSet(@"player.episodeGlass",@NO,nil);Layout(symEntry);
        BOOL symRestored=[symLabel.text isEqualToString:symLong] &&
            fabs(CGRectGetWidth(symLabel.bounds)-148.0)<0.5;
        HGAppearanceSet(@"player.episodeGlass",@YES,nil);
        [symEntry removeFromSuperview];
        Check(symClean && symRestored,
            @"narrow overflowing episode pill shows whole characters with no half-cut glyphs, keeps equal left and right margins, and restores full text on disable");

        // AutoLayout outer-feed episode capsule burst & fast-path regression:
        // Alternating HGAApplyEpisodeInset (282pt) and HGAEpisodeEnsureAutoLayoutWidth (child reqW)
        // under host full-width resets must bound layout mutations per view instead of resetting
        // mutationCount to 0 on every width alternation, and must cleanly survive 6+ iPad rotations.
        id savedOscDockEnabled=HGAppearanceValue(@"dock.enabled");
        id savedOscDockW=HGAppearanceValue(@"dock.width");
        id savedOscExtra=HGAppearanceValue(@"dock.extra");
        id savedOscHideHome=HGAppearanceValue(@"dock.hide.home");
        id savedOscHideTheater=HGAppearanceValue(@"dock.hide.theater");
        id savedOscHideStore=HGAppearanceValue(@"dock.hide.store");
        id savedOscHideMine=HGAppearanceValue(@"dock.hide.mine");
        id savedOscMatch=HGAppearanceValue(@"player.episodeDockWidth");
        BOOL oscApplied=HGAppearanceApply(@{
            @"dock.enabled":@YES,
            @"dock.width":@0.55,
            @"dock.extra":@NO,
            @"dock.hide.home":@NO,
            @"dock.hide.theater":@NO,
            @"dock.hide.store":@YES,
            @"dock.hide.mine":@NO,
            @"player.episodeDockWidth":@YES,
            @"player.episodeGlass":@YES
        },nil);
        UIWindow *oscWin=[[UIWindow alloc] initWithWindowScene:root.window.windowScene];
        oscWin.frame=CGRectMake(0,0,820,1180);
        SSTabBarController *oscTab=[SSTabBarController new];
        oscWin.rootViewController=oscTab;oscWin.hidden=NO;
        [oscTab loadViewIfNeeded];oscTab.view.frame=oscWin.bounds;
        SSTabBar *oscBar=oscTab.customTabBar;
        oscBar.frame=CGRectMake(0,1126,820,54);
        oscBar.contentView.frame=oscBar.bounds;
        HGAppearanceLayoutDock(oscBar,oscTab);Layout(oscBar);
        FQVShortVideoBaseInsertView *oscWrap=[[FQVShortVideoBaseInsertView alloc] initWithFrame:CGRectMake(0,1050,820,62)];
        SSShortVideoBottomDistributionView *oscEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:oscWrap.bounds];
        SSShortVideoDistributionContentView *oscContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:oscEntry.bounds];
        UIStackView *oscStack=[UIStackView new];
        oscStack.axis=UILayoutConstraintAxisHorizontal;
        oscStack.alignment=UIStackViewAlignmentCenter;
        oscStack.spacing=6.0;
        oscStack.translatesAutoresizingMaskIntoConstraints=NO;
        UIImageView *oscIcon=[[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"play.rectangle.fill"]];
        oscIcon.translatesAutoresizingMaskIntoConstraints=NO;
        SSShortVideoBottomDistributionTextView *oscTitleWrap=[SSShortVideoBottomDistributionTextView new];
        oscTitleWrap.translatesAutoresizingMaskIntoConstraints=NO;
        oscTitleWrap.clipsToBounds=YES;
        UILabel *oscLabel=[UILabel new];
        oscLabel.translatesAutoresizingMaskIntoConstraints=NO;
        oscLabel.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
        NSString *oscFull=@"别人末世我重生 · 观看完整短剧 · 全212集";
        oscLabel.attributedText=[[NSAttributedString alloc] initWithString:oscFull
            attributes:@{NSFontAttributeName:oscLabel.font,NSForegroundColorAttributeName:UIColor.whiteColor}];
        [oscTitleWrap addSubview:oscLabel];
        oscTitleWrap.textLabel=oscLabel;
        [oscStack addArrangedSubview:oscIcon];
        [oscStack addArrangedSubview:oscTitleWrap];
        [oscContent addSubview:oscStack];
        oscContent.imageView=oscIcon;oscContent.centerStackView=oscStack;oscContent.titleView=oscTitleWrap;
        oscEntry.defaultContentView=oscContent;
        [oscEntry addSubview:oscContent];[oscWrap addSubview:oscEntry];[oscTab.view insertSubview:oscWrap belowSubview:oscBar];
        [NSLayoutConstraint activateConstraints:@[
            [oscIcon.widthAnchor constraintEqualToConstant:18],
            [oscIcon.heightAnchor constraintEqualToConstant:18],
            [oscLabel.leadingAnchor constraintEqualToAnchor:oscTitleWrap.leadingAnchor],
            [oscLabel.trailingAnchor constraintEqualToAnchor:oscTitleWrap.trailingAnchor],
            [oscLabel.topAnchor constraintEqualToAnchor:oscTitleWrap.topAnchor],
            [oscLabel.bottomAnchor constraintEqualToAnchor:oscTitleWrap.bottomAnchor],
            [oscTitleWrap.widthAnchor constraintLessThanOrEqualToConstant:160],
            [oscStack.centerXAnchor constraintEqualToAnchor:oscContent.centerXAnchor],
            [oscStack.centerYAnchor constraintEqualToAnchor:oscContent.centerYAnchor],
        ]];
        // Settle initial AutoLayout constraint widening, then verify the next unchanged pass
        // hits HGAEpisodeLabelsFastMatch without re-attributing text:
        for(NSUInteger settle=0;settle<3;settle++){Layout(oscContent);Layout(oscEntry);}
        NSAttributedString *settledAttr=oscLabel.attributedText;
        Layout(oscContent);Layout(oscEntry);
        BOOL fastPathPreservedAttr=(oscLabel.attributedText==settledAttr);
        // Simulate 24 conflicting host resets within a single viewport: burst cap must bound mutations cleanly:
        for(NSUInteger spin=0;spin<24;spin++) {
            oscEntry.frame=oscWrap.bounds;
            oscContent.frame=oscEntry.bounds;
            Layout(oscContent);Layout(oscEntry);
        }
        // Now rotate across 6 consecutive Portrait <-> Landscape transitions (simulating 5+ videos rotated):
        BOOL multiRotCapsuleValid=YES;
        CGFloat lastOscCapW=0,lastOscCenterX=0,lastOscMidX=0;
        for(NSUInteger rot=0;rot<6;rot++) {
            BOOL land=(rot%2==0);
            oscWin.frame=land ? CGRectMake(0,0,1180,820) : CGRectMake(0,0,820,1180);
            oscTab.view.frame=oscWin.bounds;
            oscBar.frame=CGRectMake(0,land ? 766 : 1126,land ? 1180 : 820,54);
            oscBar.contentView.frame=oscBar.bounds;
            HGAppearanceLayoutDock(oscBar,oscTab);Layout(oscBar);
            oscWrap.frame=CGRectMake(0,land ? 690 : 1050,land ? 1180 : 820,62);
            oscEntry.frame=oscWrap.bounds;
            oscContent.frame=oscEntry.bounds;
            for(NSUInteger settle=0;settle<3;settle++){Layout(oscContent);Layout(oscEntry);}
            lastOscCapW=CGRectGetWidth(oscEntry.bounds);
            lastOscCenterX=oscEntry.center.x;
            lastOscMidX=CGRectGetMidX(oscWrap.bounds);
            multiRotCapsuleValid &= (lastOscCapW>=200.0 && lastOscCapW<=560.0 &&
                fabs(lastOscCenterX-lastOscMidX)<=1.0 &&
                oscLabel.attributedText.string.length>0);
        }
        if(!(oscApplied && fastPathPreservedAttr && multiRotCapsuleValid)) {
            NSLog(@"OSC_DIAG applied=%d fast=%d rot=%d capW=%.1f cx=%.1f mid=%.1f textLen=%lu",
                oscApplied,fastPathPreservedAttr,multiRotCapsuleValid,lastOscCapW,lastOscCenterX,lastOscMidX,
                (unsigned long)oscLabel.attributedText.string.length);
        }
        [oscWrap removeFromSuperview];
        oscWin.hidden=YES;oscWin.rootViewController=nil;oscWin.windowScene=nil;
        HGAppearanceApply(@{
            @"dock.enabled":savedOscDockEnabled ?: @YES,
            @"dock.width":savedOscDockW ?: @(HGADockDefaultWidth),
            @"dock.extra":savedOscExtra ?: @NO,
            @"dock.hide.home":savedOscHideHome ?: @NO,
            @"dock.hide.theater":savedOscHideTheater ?: @NO,
            @"dock.hide.store":savedOscHideStore ?: @NO,
            @"dock.hide.mine":savedOscHideMine ?: @NO,
            @"player.episodeDockWidth":savedOscMatch ?: @NO
        },nil);
        if([root.nextResponder isKindOfClass:SSTabBarController.class]) {
            SSTabBarController *tabHost=(SSTabBarController *)root.nextResponder;
            HGAppearanceLayoutDock(tabHost.customTabBar,tabHost);
        }
        Check(oscApplied && fastPathPreservedAttr && multiRotCapsuleValid,
            @"outer-feed AutoLayout episode capsule fast-matches unchanged passes, bounds conflicting host resets, and survives 6+ consecutive iPad rotations centered without oscillation");

        // 7.4.9.32 decorated trailing pill badge ("观看完整漫剧 · 全144集" + reddish "爆剧" pill):
        // The pill wrapper must move intact with its label instead of detaching the label left
        // and stranding an empty pill on the right, and must hide the wrapper on narrow overflow.
        HGAppearanceApply(@{@"enabled":@YES,@"player.episodeGlass":@YES,@"fonts.enabled":@NO},nil);
        UIView *badgeWrap=[[UIView alloc] initWithFrame:CGRectMake(22,640,396,44)];
        [root addSubview:badgeWrap];
        SSShortVideoBottomDistributionView *badgeEntry=[[SSShortVideoBottomDistributionView alloc] initWithFrame:badgeWrap.bounds];
        SSShortVideoDistributionContentView *badgeContent=[[SSShortVideoDistributionContentView alloc] initWithFrame:badgeEntry.bounds];
        UIImageView *badgeIcon=[[UIImageView alloc] initWithFrame:CGRectMake(14,13,18,18)];
        badgeIcon.image=[UIImage systemImageNamed:@"play.rectangle.fill"];
        UILabel *badgeMain=[[UILabel alloc] initWithFrame:CGRectMake(38,11,180,22)];
        badgeMain.font=[UIFont systemFontOfSize:15 weight:UIFontWeightMedium];
        badgeMain.text=@"观看完整漫剧 · 全144集";
        UIView *hotPill=[[UIView alloc] initWithFrame:CGRectMake(328,13,34,18)];
        hotPill.backgroundColor=UIColor.systemRedColor;
        hotPill.layer.cornerRadius=4.0;
        UILabel *hotText=[[UILabel alloc] initWithFrame:CGRectMake(4,1,26,16)];
        hotText.font=[UIFont systemFontOfSize:11 weight:UIFontWeightSemibold];
        hotText.textColor=UIColor.whiteColor;
        hotText.text=@"爆剧";
        [hotPill addSubview:hotText];
        [badgeContent addSubview:badgeIcon];
        [badgeContent addSubview:badgeMain];
        [badgeContent addSubview:hotPill];
        badgeContent.imageView=badgeIcon;
        badgeEntry.defaultContentView=badgeContent;
        [badgeEntry addSubview:badgeContent];
        [badgeWrap addSubview:badgeEntry];
        Layout(badgeContent);Layout(badgeEntry);
        CGRect mainInEntry=[badgeMain convertRect:badgeMain.bounds toView:badgeEntry];
        CGRect pillInEntry=[hotPill convertRect:hotPill.bounds toView:badgeEntry];
        CGRect hotInPill=[hotText convertRect:hotText.bounds toView:hotPill];
        BOOL pillAligned=!hotPill.hidden && !hotText.hidden &&
            CGRectContainsRect(CGRectInset(hotPill.bounds,-1.0,-1.0),hotInPill) &&
            CGRectGetMinX(pillInEntry)>=CGRectGetMaxX(mainInEntry)-1.0 &&
            CGRectGetMinX(pillInEntry)<CGRectGetMaxX(mainInEntry)+24.0;
        // Narrow capsule overflow must hide BOTH the label AND its reddish pill wrapper (no empty pill left behind).
        badgeWrap.frame=CGRectMake(22,640,210,44);
        badgeEntry.frame=badgeWrap.bounds;
        badgeContent.frame=badgeEntry.bounds;
        Layout(badgeContent);Layout(badgeEntry);
        BOOL pillHiddenOnOverflow=hotPill.hidden && hotText.hidden;
        // Disabling episodeGlass restores native pill position and visibility.
        HGAppearanceSet(@"player.episodeGlass",@NO,nil);
        Layout(badgeEntry);
        BOOL pillRestored=!hotPill.hidden && !hotText.hidden && fabs(CGRectGetMinX(hotPill.frame)-328.0)<0.5;
        [badgeWrap removeFromSuperview];
        Check(pillAligned && pillHiddenOnOverflow && pillRestored,
            @"decorated episode pill badges (爆剧) move intact with their label, hide their wrapper cleanly on overflow, and restore when disabled");
    }@finally {
        [entry removeFromSuperview];[wrapper removeFromSuperview];
        HGAppearanceSet(@"player.episodeGlass",@YES,nil);
    }
}
