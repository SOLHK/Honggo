#import <UIKit/UIKit.h>
#import <XCTest/XCTest.h>

@interface HGEdgeTests : XCTestCase @end
@implementation HGEdgeTests
- (void)testSplitGestures {
    self.continueAfterFailure=NO;
    XCUIApplication *app=[[XCUIApplication alloc] initWithBundleIdentifier:@"org.honggo.regression.Split"];
    XCUIDevice.sharedDevice.orientation=UIDeviceOrientationLandscapeLeft;
    [app launch];
    XCUIElement *status=app.staticTexts[@"result"];
    XCUIElement *window=app.windows.firstMatch;
    NSPredicate *ready=[NSPredicate predicateWithBlock:^BOOL(id value, NSDictionary *bindings) {
        if(!window.exists || !status.exists)return NO;
        CGSize size=window.frame.size;
        return size.width>size.height && size.height>=600 && [status.label isEqualToString:@"ready"];
    }];
    XCTestExpectation *startup=[[XCTNSPredicateExpectation alloc] initWithPredicate:ready object:app];
    XCTWaiterResult startupResult=[XCTWaiter waitForExpectations:@[startup] timeout:30];
    XCTAssertEqual(startupResult,XCTWaiterResultCompleted,
        @"Landscape ready timeout: window=%@ app=%@ status=%@",
        window.exists ? NSStringFromCGRect(window.frame) : @"missing",
        NSStringFromCGRect(app.frame),status.exists ? status.label : @"missing");
    if(startupResult!=XCTWaiterResultCompleted)return;
    XCTAssertGreaterThan(app.frame.size.width,app.frame.size.height);
    for(int i=0;i<8;i++) {
        BOOL close=i%4>=2, cancel=i%2==0;
        NSString *gesture=[NSString stringWithFormat:@"%d/8 %@ %@ %@",
            i+1,i<4 ? @"episodes" : @"comment",
            close ? @"close" : @"open",cancel ? @"cancel" : @"finish"];
        XCUICoordinate *edge=[[window coordinateWithNormalizedOffset:CGVectorMake(1,0.4)]
            coordinateWithOffset:CGVectorMake(close ? -366 : -16,0)];
        CGFloat delta=(close ? 1 : -1)*(cancel ? 105 : 340);
        NSLog(@"Gesture %@ dx=%.0f",gesture,delta);
        [edge pressForDuration:0.12 thenDragToCoordinate:[edge coordinateWithOffset:CGVectorMake(delta,0)]
            withVelocity:450 thenHoldForDuration:0.1];
        NSString *expected=[NSString stringWithFormat:@"done-%d",i+1];
        NSPredicate *predicate=[NSPredicate predicateWithFormat:@"label == %@",expected];
        XCTestExpectation *done=[[XCTNSPredicateExpectation alloc] initWithPredicate:predicate object:status];
        XCTWaiterResult result=[XCTWaiter waitForExpectations:@[done] timeout:10];
        XCTAssertEqual(result,XCTWaiterResultCompleted,
            @"Gesture %@ timeout: expected=%@ actual=%@ dx=%.0f window=%@",
            gesture,expected,status.exists ? status.label : @"missing",delta,
            window.exists ? NSStringFromCGRect(window.frame) : @"missing");
        if(result!=XCTWaiterResultCompleted)return;
    }
}
@end
