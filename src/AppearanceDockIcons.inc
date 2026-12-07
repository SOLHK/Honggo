// Custom 24x24 vector Dock glyph renderer (outline unselected + solid cutout selected).
// Supports all 10 custom Dock icons across Home, Theater, Store, Mine, and Extra button.
#include <stdlib.h>

static const CGFloat HGADockIconLineWidth = 1.75;

typedef struct {
    const char *cursor;
} HGADockPathScanner;

static void HGADockSkipSeparators(HGADockPathScanner *scanner) {
    while (*scanner->cursor == ' ' || *scanner->cursor == ',' || *scanner->cursor == '\t' ||
           *scanner->cursor == '\n' || *scanner->cursor == '\r') {
        scanner->cursor++;
    }
}

static BOOL HGADockReadNumber(HGADockPathScanner *scanner, CGFloat *value) {
    HGADockSkipSeparators(scanner);
    char *end = NULL;
    double number = strtod(scanner->cursor, &end);
    if (end == scanner->cursor) return NO;
    scanner->cursor = end;
    *value = (CGFloat)number;
    return YES;
}

static BOOL HGADockNextIsNumber(HGADockPathScanner *scanner) {
    HGADockSkipSeparators(scanner);
    char c = *scanner->cursor;
    return (c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.';
}

static void HGADockAddArc(CGMutablePathRef path, CGPoint from, CGFloat rx, CGFloat ry, CGFloat rotation,
                          BOOL largeArc, BOOL sweep, CGPoint to) {
    if (CGPointEqualToPoint(from, to)) return;
    rx = fabs(rx);
    ry = fabs(ry);
    if (rx == 0 || ry == 0) {
        CGPathAddLineToPoint(path, NULL, to.x, to.y);
        return;
    }
    CGFloat phi = rotation * M_PI / 180.0;
    CGFloat cosPhi = cos(phi), sinPhi = sin(phi);
    CGFloat dx = (from.x - to.x) / 2.0, dy = (from.y - to.y) / 2.0;
    CGFloat x1 = cosPhi * dx + sinPhi * dy;
    CGFloat y1 = -sinPhi * dx + cosPhi * dy;

    CGFloat lambda = (x1 * x1) / (rx * rx) + (y1 * y1) / (ry * ry);
    if (lambda > 1) {
        rx *= sqrt(lambda);
        ry *= sqrt(lambda);
    }
    CGFloat numerator = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1;
    CGFloat denominator = rx * rx * y1 * y1 + ry * ry * x1 * x1;
    CGFloat coefficient = denominator > 0 ? sqrt(fmax(0, numerator / denominator)) : 0;
    if (largeArc == sweep) coefficient = -coefficient;
    CGFloat cxPrime = coefficient * rx * y1 / ry;
    CGFloat cyPrime = -coefficient * ry * x1 / rx;
    CGFloat cx = cosPhi * cxPrime - sinPhi * cyPrime + (from.x + to.x) / 2.0;
    CGFloat cy = sinPhi * cxPrime + cosPhi * cyPrime + (from.y + to.y) / 2.0;

    CGFloat ux = (x1 - cxPrime) / rx, uy = (y1 - cyPrime) / ry;
    CGFloat vx = (-x1 - cxPrime) / rx, vy = (-y1 - cyPrime) / ry;
    CGFloat start = atan2(uy, ux);
    CGFloat delta = atan2(ux * vy - uy * vx, ux * vx + uy * vy);
    if (!sweep && delta > 0) delta -= 2 * M_PI;
    if (sweep && delta < 0) delta += 2 * M_PI;

    NSInteger segments = (NSInteger)ceil(fabs(delta) / (M_PI / 2.0) - 1e-9);
    if (segments < 1) segments = 1;
    CGFloat step = delta / segments;
    CGFloat handle = 4.0 / 3.0 * tan(step / 4.0);
    CGFloat angle = start;
    for (NSInteger i = 0; i < segments; i++) {
        CGFloat a1 = angle, a2 = angle + step;
        CGFloat c1x = cos(a1) - handle * sin(a1), c1y = sin(a1) + handle * cos(a1);
        CGFloat c2x = cos(a2) + handle * sin(a2), c2y = sin(a2) - handle * cos(a2);
        CGFloat ex = cos(a2), ey = sin(a2);
        CGPoint p1 = CGPointMake(cx + rx * (cosPhi * c1x) - ry * (sinPhi * c1y), cy + rx * (sinPhi * c1x) + ry * (cosPhi * c1y));
        CGPoint p2 = CGPointMake(cx + rx * (cosPhi * c2x) - ry * (sinPhi * c2y), cy + rx * (sinPhi * c2x) + ry * (cosPhi * c2y));
        CGPoint p3 = (i == segments - 1) ? to
            : CGPointMake(cx + rx * (cosPhi * ex) - ry * (sinPhi * ey), cy + rx * (sinPhi * ex) + ry * (cosPhi * ey));
        CGPathAddCurveToPoint(path, NULL, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y);
        angle = a2;
    }
}

static CGPathRef HGADockSVGPathCreate(const char *data) {
    if (!data) return NULL;
    CGMutablePathRef path = CGPathCreateMutable();
    HGADockPathScanner scanner = { data };
    CGPoint current = CGPointZero, start = CGPointZero, lastControl = CGPointZero;
    char command = 0, previous = 0;

    while (1) {
        HGADockSkipSeparators(&scanner);
        char c = *scanner.cursor;
        if (c == '\0') break;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            command = c;
            scanner.cursor++;
        } else if (!command || !HGADockNextIsNumber(&scanner)) {
            CGPathRelease(path);
            return NULL;
        }
        BOOL relative = command >= 'a' && command <= 'z';
        char upper = relative ? (char)(command - 32) : command;
        CGFloat ox = relative ? current.x : 0, oy = relative ? current.y : 0;
        CGFloat v[7];

        switch (upper) {
            case 'Z':
                CGPathCloseSubpath(path);
                current = start;
                command = 0;
                break;
            case 'M':
                if (!HGADockReadNumber(&scanner, &v[0]) || !HGADockReadNumber(&scanner, &v[1])) goto fail;
                current = CGPointMake(ox + v[0], oy + v[1]);
                start = current;
                CGPathMoveToPoint(path, NULL, current.x, current.y);
                command = relative ? 'l' : 'L';
                break;
            case 'L':
                if (!HGADockReadNumber(&scanner, &v[0]) || !HGADockReadNumber(&scanner, &v[1])) goto fail;
                current = CGPointMake(ox + v[0], oy + v[1]);
                CGPathAddLineToPoint(path, NULL, current.x, current.y);
                break;
            case 'H':
                if (!HGADockReadNumber(&scanner, &v[0])) goto fail;
                current.x = ox + v[0];
                CGPathAddLineToPoint(path, NULL, current.x, current.y);
                break;
            case 'V':
                if (!HGADockReadNumber(&scanner, &v[0])) goto fail;
                current.y = oy + v[0];
                CGPathAddLineToPoint(path, NULL, current.x, current.y);
                break;
            case 'C':
                for (int i = 0; i < 6; i++) if (!HGADockReadNumber(&scanner, &v[i])) goto fail;
                CGPathAddCurveToPoint(path, NULL, ox + v[0], oy + v[1], ox + v[2], oy + v[3], ox + v[4], oy + v[5]);
                lastControl = CGPointMake(ox + v[2], oy + v[3]);
                current = CGPointMake(ox + v[4], oy + v[5]);
                break;
            case 'S': {
                for (int i = 0; i < 4; i++) if (!HGADockReadNumber(&scanner, &v[i])) goto fail;
                BOOL smooth = previous == 'C' || previous == 'S';
                CGPoint c1 = smooth ? CGPointMake(2 * current.x - lastControl.x, 2 * current.y - lastControl.y) : current;
                CGPathAddCurveToPoint(path, NULL, c1.x, c1.y, ox + v[0], oy + v[1], ox + v[2], oy + v[3]);
                lastControl = CGPointMake(ox + v[0], oy + v[1]);
                current = CGPointMake(ox + v[2], oy + v[3]);
                break;
            }
            case 'Q':
                for (int i = 0; i < 4; i++) if (!HGADockReadNumber(&scanner, &v[i])) goto fail;
                CGPathAddQuadCurveToPoint(path, NULL, ox + v[0], oy + v[1], ox + v[2], oy + v[3]);
                lastControl = CGPointMake(ox + v[0], oy + v[1]);
                current = CGPointMake(ox + v[2], oy + v[3]);
                break;
            case 'T': {
                for (int i = 0; i < 2; i++) if (!HGADockReadNumber(&scanner, &v[i])) goto fail;
                BOOL smooth = previous == 'Q' || previous == 'T';
                CGPoint ctrl = smooth ? CGPointMake(2 * current.x - lastControl.x, 2 * current.y - lastControl.y) : current;
                CGPathAddQuadCurveToPoint(path, NULL, ctrl.x, ctrl.y, ox + v[0], oy + v[1]);
                lastControl = ctrl;
                current = CGPointMake(ox + v[0], oy + v[1]);
                break;
            }
            case 'A': {
                for (int i = 0; i < 7; i++) if (!HGADockReadNumber(&scanner, &v[i])) goto fail;
                CGPoint to = CGPointMake(ox + v[5], oy + v[6]);
                HGADockAddArc(path, current, v[0], v[1], v[2], v[3] != 0, v[4] != 0, to);
                current = to;
                break;
            }
            default:
                goto fail;
        }
        previous = upper;
    }
    return path;

fail:
    CGPathRelease(path);
    return NULL;
}

static void HGADockDrawPath(CGContextRef context, const char *data, CGPathDrawingMode mode, CGFloat lineWidth) {
    CGPathRef path = HGADockSVGPathCreate(data);
    if (!path) return;
    CGContextAddPath(context, path);
    CGContextSetLineWidth(context, lineWidth);
    CGContextDrawPath(context, mode);
    CGPathRelease(path);
}

static void HGADockDrawCircle(CGContextRef context, CGFloat cx, CGFloat cy, CGFloat r, CGPathDrawingMode mode, CGFloat lineWidth) {
    CGContextAddEllipseInRect(context, CGRectMake(cx - r, cy - r, r * 2.0, r * 2.0));
    CGContextSetLineWidth(context, lineWidth);
    CGContextDrawPath(context, mode);
}

static void HGADockDrawRoundedRect(CGContextRef context, CGRect rect, CGFloat radius, CGPathDrawingMode mode, CGFloat lineWidth) {
    CGPathRef path = CGPathCreateWithRoundedRect(rect, radius, radius, NULL);
    CGContextAddPath(context, path);
    CGContextSetLineWidth(context, lineWidth);
    CGContextDrawPath(context, mode);
    CGPathRelease(path);
}

static void HGADockBeginCut(CGContextRef context) {
    CGContextSetBlendMode(context, kCGBlendModeClear);
}

static void HGADockEndCut(CGContextRef context) {
    CGContextSetBlendMode(context, kCGBlendModeNormal);
}

// 1. IG 房屋 (图三左1)
static const char *const kHGAIGHouse =
    "M11.15 4.25 L4.85 9.65 A1.75 1.75 0 0 0 4.25 10.98 V18.5 A1.35 1.35 0 0 0 5.6 19.85 "
    "H8.55 A0.8 0.8 0 0 0 9.35 19.05 V15.3 A2.65 2.65 0 0 1 14.65 15.3 V19.05 A0.8 0.8 0 0 0 15.45 19.85 "
    "H18.4 A1.35 1.35 0 0 0 19.75 18.5 V10.98 A1.75 1.75 0 0 0 19.15 9.65 L12.85 4.25 A1.3 1.3 0 0 0 11.15 4.25 Z";
static const char *const kHGAIGHouseSolid =
    "M11.15 4.25 L4.85 9.65 A1.75 1.75 0 0 0 4.25 10.98 V18.5 A1.35 1.35 0 0 0 5.6 19.85 "
    "H18.4 A1.35 1.35 0 0 0 19.75 18.5 V10.98 A1.75 1.75 0 0 0 19.15 9.65 L12.85 4.25 A1.3 1.3 0 0 0 11.15 4.25 Z";
static const char *const kHGAIGHouseArchCut = "M9.35 21.4 V15.2 A2.65 2.65 0 0 1 14.65 15.2 V21.4 Z";

// 2. 竖屏播放 (图三左2)
static const char *const kHGAPortraitPlayTri =
    "M10.15 9.85 C10.15 9.15 10.9 8.75 11.48 9.12 L14.85 11.27 C15.38 11.61 15.38 12.39 14.85 12.73 "
    "L11.48 14.88 C10.9 15.25 10.15 14.85 10.15 14.15 Z";

// 3. 纸飞机 (图三左3)
static const char *const kHGAPaperPlane =
    "M19.85 6.85 L13.15 19.15 C12.68 20.02 11.4 19.9 11.1 18.96 L9.35 12.65 L4.18 7.55 "
    "C3.48 6.86 3.97 5.68 4.96 5.68 H18.92 C19.74 5.68 20.25 6.12 19.85 6.85 Z";
static const char *const kHGAPaperPlaneCreaseStroke = "M9.45 12.55 L19.1 6.35";
static const char *const kHGAPaperPlaneCreaseCut = "M9.35 12.65 L16.5 8.05";

// 4. 横屏播放 (图四左1)
static const char *const kHGALandscapePlayTri =
    "M10.05 9.65 C10.05 8.95 10.82 8.53 11.42 8.9 L15.2 11.25 C15.76 11.6 15.76 12.4 15.2 12.75 "
    "L11.42 15.1 C10.82 15.47 10.05 15.05 10.05 14.35 Z";

// 5. 双人剪影 (图四左2)
static const char *const kHGADuoRightBody =
    "M9.05 18.25 C9.35 14.75 11.65 12.75 14.6 12.75 C17.55 12.75 19.85 14.75 20.15 18.25 "
    "A1.05 1.05 0 0 1 19.1 19.45 H10.1 A1.05 1.05 0 0 1 9.05 18.25 Z";
static const char *const kHGADuoLeftBodyFill =
    "M3.75 18.45 C3.95 15.65 5.6 13.95 7.85 13.95 C9.2 13.95 10.3 14.45 11.1 15.35 V19.45 H4.75 "
    "A1.0 1.0 0 0 1 3.75 18.45 Z";
static const char *const kHGADuoLeftBodyStroke =
    "M8.1 19.45 H4.75 A1.0 1.0 0 0 1 3.75 18.45 C3.95 15.65 5.6 13.95 7.85 13.95 C8.6 13.95 9.25 14.12 9.85 14.42";

// 6. 圆框人像 (图四左3)
static const char *const kHGACircleMeShoulderArc = "M6.2 18.6 C7.15 15.65 9.35 14.2 12.0 14.2 C14.65 14.2 16.85 15.65 17.8 18.6";

// 7. TikTok 房屋 (图五左1)
static const char *const kHGATikTokHouse =
    "M11.0 4.55 L4.95 9.65 A2.1 2.1 0 0 0 4.2 11.25 V17.65 A2.1 2.1 0 0 0 6.3 19.75 H17.7 "
    "A2.1 2.1 0 0 0 19.8 17.65 V11.25 A2.1 2.1 0 0 0 19.05 9.65 L13.0 4.55 A1.55 1.55 0 0 0 11.0 4.55 Z";
static const char *const kHGATikTokHouseSlot = "M12 13.1 V16.45";

// 8. TikTok 双人 (图五左2)
static const char *const kHGATikTokFriendsLeftBody =
    "M3.75 18.35 C4.05 14.95 6.2 13.0 9.0 13.0 C11.8 13.0 13.95 14.95 14.25 18.35 "
    "A1.05 1.05 0 0 1 13.2 19.5 H4.8 A1.05 1.05 0 0 1 3.75 18.35 Z";
static const char *const kHGATikTokFriendsRightFill =
    "M12.9 15.1 C13.75 14.2 14.95 13.85 16.25 13.85 C18.5 13.85 20.05 15.55 20.25 18.45 "
    "A0.98 0.98 0 0 1 19.27 19.5 H12.9 Z";
static const char *const kHGATikTokFriendsRightStroke =
    "M14.2 14.35 C14.8 14.0 15.5 13.85 16.25 13.85 C18.5 13.85 20.05 15.55 20.25 18.45 "
    "A0.98 0.98 0 0 1 19.27 19.5 H15.8";

// 9. TikTok 气泡 (图五左3)
static const char *const kHGATikTokInboxBubble =
    "M7.4 4.4 H16.6 A3.2 3.2 0 0 1 19.8 7.6 V13.6 A3.2 3.2 0 0 1 16.6 16.8 H11.8 "
    "L8.55 19.75 A0.65 0.65 0 0 1 7.45 19.27 V16.8 H7.4 A3.2 3.2 0 0 1 4.2 13.6 V7.6 A3.2 3.2 0 0 1 7.4 4.4 Z";
static const char *const kHGATikTokInboxDash = "M9.5 10.6 H14.5";

// 10. TikTok 人像 (图五左4)
static const char *const kHGATikTokMeBody =
    "M4.75 18.4 C5.15 15.0 7.95 13.3 12.0 13.3 C16.05 13.3 18.85 15.0 19.25 18.4 "
    "A1.15 1.15 0 0 1 18.1 19.7 H5.9 A1.15 1.15 0 0 1 4.75 18.4 Z";

static BOOL HGADockDrawCustomGlyph(CGContextRef context, NSString *iconID, BOOL filled, CGRect rect, CGColorRef color) {
    if (!context || !iconID.length || [iconID isEqual:@"default"]) return NO;
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, CGRectGetMinX(rect), CGRectGetMinY(rect));
    CGFloat scale = CGRectGetWidth(rect) / 24.0;
    CGContextScaleCTM(context, scale, scale);
    CGContextSetLineCap(context, kCGLineCapRound);
    CGContextSetLineJoin(context, kCGLineJoinRound);
    if (color) {
        CGContextSetFillColorWithColor(context, color);
        CGContextSetStrokeColorWithColor(context, color);
    }

    BOOL drawn = YES;
    if ([iconID isEqual:@"igHouse"]) {
        if (filled) {
            HGADockDrawPath(context, kHGAIGHouseSolid, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockBeginCut(context);
            HGADockDrawPath(context, kHGAIGHouseArchCut, kCGPathFill, 0);
            HGADockEndCut(context);
        } else {
            HGADockDrawPath(context, kHGAIGHouse, kCGPathStroke, HGADockIconLineWidth);
        }
    } else if ([iconID isEqual:@"portraitPlay"]) {
        if (filled) {
            HGADockDrawRoundedRect(context, CGRectMake(5.7, 3.8, 12.6, 16.4), 4.1, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockBeginCut(context);
            HGADockDrawPath(context, kHGAPortraitPlayTri, kCGPathFill, 0);
            HGADockEndCut(context);
        } else {
            HGADockDrawRoundedRect(context, CGRectMake(5.7, 3.8, 12.6, 16.4), 4.1, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGAPortraitPlayTri, kCGPathFill, 0);
        }
    } else if ([iconID isEqual:@"landscapePlay"]) {
        if (filled) {
            HGADockDrawRoundedRect(context, CGRectMake(3.8, 5.7, 16.4, 12.6), 3.4, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockBeginCut(context);
            HGADockDrawPath(context, kHGALandscapePlayTri, kCGPathFill, 0);
            HGADockEndCut(context);
        } else {
            HGADockDrawRoundedRect(context, CGRectMake(3.8, 5.7, 16.4, 12.6), 3.4, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGALandscapePlayTri, kCGPathFill, 0);
        }
    } else if ([iconID isEqual:@"tiktokHouse"]) {
        if (filled) {
            HGADockDrawPath(context, kHGATikTokHouse, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockBeginCut(context);
            HGADockDrawPath(context, kHGATikTokHouseSlot, kCGPathStroke, 2.05);
            HGADockEndCut(context);
        } else {
            HGADockDrawPath(context, kHGATikTokHouse, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGATikTokHouseSlot, kCGPathStroke, HGADockIconLineWidth);
        }
    } else if ([iconID isEqual:@"duoSilhouette"]) {
        if (filled) {
            HGADockDrawCircle(context, 7.2, 9.1, 2.15, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGADuoLeftBodyFill, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockBeginCut(context);
            HGADockDrawCircle(context, 14.6, 7.6, 2.85, kCGPathFillStroke, HGADockIconLineWidth + 2.0);
            HGADockDrawPath(context, kHGADuoRightBody, kCGPathFillStroke, HGADockIconLineWidth + 2.0);
            HGADockEndCut(context);
            HGADockDrawCircle(context, 14.6, 7.6, 2.85, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGADuoRightBody, kCGPathFillStroke, HGADockIconLineWidth);
        } else {
            HGADockDrawCircle(context, 14.6, 7.6, 2.85, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGADuoRightBody, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawCircle(context, 7.2, 9.1, 2.15, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGADuoLeftBodyStroke, kCGPathStroke, HGADockIconLineWidth);
        }
    } else if ([iconID isEqual:@"tiktokFriends"]) {
        if (filled) {
            HGADockDrawCircle(context, 16.5, 8.9, 2.15, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGATikTokFriendsRightFill, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockBeginCut(context);
            HGADockDrawCircle(context, 9.0, 7.6, 2.8, kCGPathFillStroke, HGADockIconLineWidth + 2.0);
            HGADockDrawPath(context, kHGATikTokFriendsLeftBody, kCGPathFillStroke, HGADockIconLineWidth + 2.0);
            HGADockEndCut(context);
            HGADockDrawCircle(context, 9.0, 7.6, 2.8, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGATikTokFriendsLeftBody, kCGPathFillStroke, HGADockIconLineWidth);
        } else {
            HGADockDrawCircle(context, 9.0, 7.6, 2.8, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGATikTokFriendsLeftBody, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawCircle(context, 16.5, 8.9, 2.15, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGATikTokFriendsRightStroke, kCGPathStroke, HGADockIconLineWidth);
        }
    } else if ([iconID isEqual:@"paperPlane"]) {
        if (filled) {
            HGADockDrawPath(context, kHGAPaperPlane, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockBeginCut(context);
            HGADockDrawPath(context, kHGAPaperPlaneCreaseCut, kCGPathStroke, 1.75);
            HGADockEndCut(context);
        } else {
            HGADockDrawPath(context, kHGAPaperPlane, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGAPaperPlaneCreaseStroke, kCGPathStroke, HGADockIconLineWidth);
        }
    } else if ([iconID isEqual:@"tiktokInbox"]) {
        if (filled) {
            HGADockDrawPath(context, kHGATikTokInboxBubble, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockBeginCut(context);
            HGADockDrawPath(context, kHGATikTokInboxDash, kCGPathStroke, 2.1);
            HGADockEndCut(context);
        } else {
            HGADockDrawPath(context, kHGATikTokInboxBubble, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGATikTokInboxDash, kCGPathStroke, 2.0);
        }
    } else if ([iconID isEqual:@"circleAvatar"]) {
        if (filled) {
            HGADockDrawCircle(context, 12.0, 12.0, 8.35, kCGPathFillStroke, HGADockIconLineWidth);
            CGContextSaveGState(context);
            CGContextAddEllipseInRect(context, CGRectMake(12.0 - 7.8, 12.0 - 7.8, 15.6, 15.6));
            CGContextClip(context);
            HGADockBeginCut(context);
            HGADockDrawCircle(context, 12.0, 9.3, 2.85, kCGPathFill, 0);
            CGContextAddEllipseInRect(context, CGRectMake(12.0 - 5.6, 19.6 - 5.6, 11.2, 11.2));
            CGContextDrawPath(context, kCGPathFill);
            HGADockEndCut(context);
            CGContextRestoreGState(context);
        } else {
            HGADockDrawCircle(context, 12.0, 12.0, 8.35, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawCircle(context, 12.0, 9.4, 2.55, kCGPathStroke, 1.65);
            CGContextSaveGState(context);
            CGContextAddEllipseInRect(context, CGRectMake(12.0 - 8.15, 12.0 - 8.15, 16.3, 16.3));
            CGContextClip(context);
            HGADockDrawPath(context, kHGACircleMeShoulderArc, kCGPathStroke, 1.65);
            CGContextRestoreGState(context);
        }
    } else if ([iconID isEqual:@"tiktokProfile"]) {
        if (filled) {
            HGADockDrawCircle(context, 12.0, 7.6, 3.25, kCGPathFillStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGATikTokMeBody, kCGPathFillStroke, HGADockIconLineWidth);
        } else {
            HGADockDrawCircle(context, 12.0, 7.6, 3.25, kCGPathStroke, HGADockIconLineWidth);
            HGADockDrawPath(context, kHGATikTokMeBody, kCGPathStroke, HGADockIconLineWidth);
        }
    } else {
        drawn = NO;
    }

    CGContextRestoreGState(context);
    return drawn;
}

static BOOL HGADockHasCustomIcon(NSString *iconID) {
    static NSSet<NSString *> *known;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        known = [NSSet setWithArray:@[
            @"igHouse", @"portraitPlay", @"landscapePlay", @"tiktokHouse",
            @"duoSilhouette", @"tiktokFriends", @"paperPlane", @"tiktokInbox",
            @"circleAvatar", @"tiktokProfile"
        ]];
    });
    return iconID.length > 0 && [known containsObject:iconID];
}

static NSString *HGADockCustomIconForTab(NSString *tabKey) {
    if (!tabKey.length) return @"default";
    NSString *val = HGAppearanceString([@"dock.icon." stringByAppendingString:tabKey]);
    return HGADockHasCustomIcon(val) ? val : @"default";
}

static NSString *HGADockCustomIconForExtra(NSString *action) {
    NSString *explicitExtra = HGAppearanceString(@"dock.icon.extra");
    if (HGADockHasCustomIcon(explicitExtra)) return explicitExtra;
    if ([@[@"home", @"theater", @"store", @"mine"] containsObject:action])
        return HGADockCustomIconForTab(action);
    return @"default";
}

static UIImage *HGADockCustomIconImage(NSString *iconID, CGFloat pointSize, BOOL filled, UIColor *tintColor) {
    if (!HGADockHasCustomIcon(iconID)) return nil;
    static NSCache<NSString *, UIImage *> *templateCache;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        templateCache = [NSCache new];
        templateCache.countLimit = 128;
    });
    CGFloat side = ceil(MAX(14.0, pointSize * 1.12));
    NSString *key = [NSString stringWithFormat:@"%@|%.1f|%d", iconID, side, filled ? 1 : 0];
    UIImage *base = [templateCache objectForKey:key];
    if (!base) {
        UIGraphicsImageRendererFormat *fmt = [UIGraphicsImageRendererFormat preferredFormat];
        fmt.opaque = NO;
        UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(side, side) format:fmt];
        UIImage *raw = [renderer imageWithActions:^(UIGraphicsImageRendererContext *ctx) {
            HGADockDrawCustomGlyph(ctx.CGContext, iconID, filled, CGRectMake(0, 0, side, side), UIColor.blackColor.CGColor);
        }];
        base = [raw imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];
        if (base) [templateCache setObject:base forKey:key];
    }
    if (!tintColor) return base;
    return [base imageWithTintColor:tintColor renderingMode:UIImageRenderingModeAlwaysOriginal];
}
