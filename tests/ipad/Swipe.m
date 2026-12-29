#import <UIKit/UIKit.h>
#import <XCTest/XCTest.h>

@interface HGEdgeTests : XCTestCase @end
@implementation HGEdgeTests
- (void)testSplitGestures {
    self.continueAfterFailure=NO;
    XCUIApplication *app=[[XCUIApplication alloc] initWithBundleIdentifier:@"org.honggo.regression.Split"];
    [app launch];
    XCUIDevice.sharedDevice.orientation=UIDeviceOrientationLandscapeLeft;
    XCUIElement *status=app.staticTexts[@"result"];
    XCTAssertTrue([status waitForExistenceWithTimeout:15]);
    XCTAssertGreaterThan(app.frame.size.width,app.frame.size.height);
    for(int i=0;i<8;i++) {
        XCUICoordinate *edge=[[app coordinateWithNormalizedOffset:CGVectorMake(1,0.4)]
            coordinateWithOffset:CGVectorMake(-16,0)];
        CGFloat delta=(i%2==0) ? -105 : -340;
        [edge pressForDuration:0.12 thenDragToCoordinate:[edge coordinateWithOffset:CGVectorMake(delta,0)]
            withVelocity:450 thenHoldForDuration:0.1];
        NSString *expected=[NSString stringWithFormat:@"done-%d",i+1];
        NSPredicate *predicate=[NSPredicate predicateWithFormat:@"label == %@",expected];
        [self expectationForPredicate:predicate evaluatedWithObject:status handler:nil];
        [self waitForExpectationsWithTimeout:8 handler:nil];
    }
}
@end
