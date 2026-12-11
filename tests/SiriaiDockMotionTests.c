#include "../src/SiriaiDockMotion.h"
#include <assert.h>
#include <stdio.h>

// 1. Complete DYe siriai_dock_motion_test.c verification suite
static void check_centered_dock(double screen, double capsule, double capsuleHeight, double camera, double bottomLimit) {
    double gap = camera > 0.0 ? 8.0 : 0.0;
    double width = capsule + gap + camera;
    double left = (screen - width) / 2.0;
    double previous = width;
    double previousGlyph = 1.0;
    double previousMapped = 0.0;
    for (int sample = 0; sample <= 1000; sample++) {
        double p = sample / 1000.0;
        double mapped = DKSiriaiGeometryProgress(p);
        if (sample > 0) {
            double slope = (mapped - previousMapped) * 1000.0;
            assert(slope > 0.24 && slope < 1.35);
        }
        previousMapped = mapped;
        DKSiriaiDockGeometry shape = DKSiriaiDockShape(capsule, capsuleHeight, camera, gap, bottomLimit, p);
        double groupLeft = left + shape.centerX - shape.width / 2.0;
        double groupRight = camera > 0.0 ? left + shape.cameraX + camera * shape.cameraScale / 2.0
                                         : groupLeft + shape.width;
        assert(fabs((groupLeft + groupRight) / 2.0 - screen / 2.0) < 1e-9);
        assert(shape.width > 0.0 && shape.height > 0.0 && shape.surfaceAlpha == 1.0);
        assert(shape.whiteAmount == 0.0);
        assert(groupRight - groupLeft <= previous + 1e-9);
        assert(shape.centerY + shape.height / 2.0 <= bottomLimit + 1e-9);
        assert(shape.cameraY + camera * shape.cameraScale / 2.0 <= bottomLimit + 1e-9);
        assert(fabs(shape.glyphScale - shape.cameraScale) < 1e-12);
        assert(shape.glyphScale >= 0.0 && shape.glyphScale <= previousGlyph + 1e-9);
        if (p >= 0.62) assert(shape.captionAmount == 0.0);
        if (p >= 0.78) assert(shape.contentAlpha == 0.0);
        previousGlyph = shape.glyphScale;
        previous = groupRight - groupLeft;
    }

    DKSiriaiDockGeometry line = DKSiriaiDockShape(capsule, capsuleHeight, camera, gap, bottomLimit, 1.0);
    DKSiriaiDockGeometry tint = DKSiriaiDockShape(capsule, capsuleHeight, camera, gap, bottomLimit, 1.08);
    DKSiriaiDockGeometry white = DKSiriaiDockShape(capsule, capsuleHeight, camera, gap, bottomLimit, DKSiriaiWhiteProgress);
    DKSiriaiDockGeometry fade = DKSiriaiDockShape(capsule, capsuleHeight, camera, gap, bottomLimit, 1.25);
    DKSiriaiDockGeometry hidden = DKSiriaiDockShape(capsule, capsuleHeight, camera, gap, bottomLimit, DKSiriaiHiddenProgress);
    DKSiriaiDockGeometry almost = DKSiriaiDockShape(capsule, capsuleHeight, camera, gap, bottomLimit, nextafter(1.0, 0.0));
    assert(almost.whiteAmount == 0.0 && almost.surfaceAlpha == 1.0);
    assert(line.contentAlpha == 0.0 && line.whiteAmount == 0.0 && line.surfaceAlpha == 1.0);
    assert(fabs(tint.whiteAmount - 0.5) < 1e-9 && tint.surfaceAlpha == 1.0);
    assert(white.whiteAmount == 1.0 && white.surfaceAlpha == 1.0);
    assert(fade.whiteAmount == 1.0 && hidden.whiteAmount == 1.0);
    assert(fabs(left + line.centerX - screen / 2.0) < 1e-9 && fabs(line.width - width * DKSiriaiLineWidthRatio) < 1e-9);
    assert(fade.surfaceAlpha > 0.0 && fade.surfaceAlpha < 1.0 && hidden.surfaceAlpha == 0.0);
    assert(line.centerX == tint.centerX && line.centerY == tint.centerY && line.width == tint.width && line.height == tint.height);
    assert(line.centerX == hidden.centerX && line.centerY == hidden.centerY && line.width == hidden.width);
}

static void check_tiktok_synchronous_scale_curve(void) {
    assert(DKTikTokScaleProgress(0.0) == 0.0);
    assert(DKTikTokScaleProgress(1.0) == 1.0);
    assert(DKFeedItemLift(0.0) == 1.0);
    assert(DKFeedItemLift(1.0) == 0.0);
    assert(fabs(DKFeedCaptionScaleFactor(0.0) - 1.0) < 1e-12);
    assert(fabs(DKFeedCaptionScaleFactor(1.0) - 0.72) < 1e-12);
    assert(DKFeedCaptionAlpha(0.0) == 1.0);
    assert(DKFeedCaptionAlpha(1.0) == 0.0);

    // Finite-math safety guards (never propagate NaN/Inf into CoreAnimation)
    double nanVel = 0.0 / 0.0;
    assert(DKFeedSpringStep(0.0 / 0.0, 1.0, &nanVel, 1.0 / 60.0, 0) == 1.0 && nanVel == 0.0);

    // C1 slope continuity across both 0.0 and 1.0 into elastic overtravel
    const double h = 1e-6;
    assert(fabs((DKTikTokScaleProgress(h) - 0.0) / h - (0.0 - DKTikTokScaleProgress(-h)) / h) < 1e-4);
    assert(fabs((DKTikTokScaleProgress(1.0 + h) - 1.0) / h - (1.0 - DKTikTokScaleProgress(1.0 - h)) / h) < 1e-4);
    assert(fabs((DKFeedItemLift(h) - 1.0) / h - (1.0 - DKFeedItemLift(-h)) / h) < 1e-4);

    // Strictly monotonic everywhere from -0.2 to +1.2 with in-place non-overlapping icon & caption geometry
    double prev = DKTikTokScaleProgress(-0.2);
    double prevCaptionWorld = (1.0 - 0.20 * prev) * DKFeedCaptionScaleFactor(prev);
    for (int i = -199; i <= 1200; i++) {
        double shown = i / 1000.0;
        double cur = DKTikTokScaleProgress(shown);
        assert(cur > prev);
        double sy = 1.0 - 0.20 * cur;
        double captionWorld = sy * DKFeedCaptionScaleFactor(cur);
        if (cur <= 1.0) assert(captionWorld < prevCaptionWorld);
        if (cur < 0.0) assert(captionWorld > 1.0 && sy > 1.0);
        if (cur > 0.0 && cur < 1.0) {
            double prevLift = DKFeedItemLift(prev);
            double curLift = DKFeedItemLift(cur);
            assert(curLift < prevLift);
        }
        if (DKFeedCaptionAlpha(cur) > 0.0) {
            double iconInkBottom = (DKFeedIconBaseOffsetY(cur) + 9.5) * sy;
            double captionInkTop = (DKFeedCaptionBaseOffsetY(cur) - 3.8 * DKFeedCaptionScaleFactor(cur)) * sy;
            assert(captionInkTop - iconInkBottom > 1.8);
            double drop = 2.4 * fmax(-0.18, fmin(1.18, cur));
            double screenCaptionY = drop + DKFeedCaptionBaseOffsetY(cur) * sy;
            if (cur >= 0.0) assert(fabs(screenCaptionY - 13.2) < 0.45);
        }
        prev = cur;
        prevCaptionWorld = captionWorld;
    }
}

static void check_spring_invariance_and_single_rebound(int siriai) {
    const double rates[] = {30.0, 60.0, 120.0};
    for (int end = 0; end <= 1; end++) {
        double start = end == 1 ? 0.0 : 1.0;
        double direction = end == 1 ? 1.0 : -1.0;
        double refPeak = 0.0;
        for (int r = 0; r < 3; r++) {
            double hz = rates[r];
            double dt = 1.0 / hz;
            double x = start, v = 0.0;
            double peakOutward = 0.0;
            int crossedGoal = 0;
            int returning = 0;
            double prev = x;
            for (int step = 0; step < (int)(hz * 1.0); step++) {
                double next = DKFeedSpringStep(x, (double)end, &v, dt, siriai);
                double outward = direction * (next - (double)end);
                if (outward > 0.0) crossedGoal = 1;
                if (crossedGoal && direction * (next - prev) < -1e-12) returning = 1;
                if (returning) {
                    assert(direction * (next - prev) <= 1e-12);
                    assert(outward >= -1e-12);
                }
                if (outward > peakOutward) peakOutward = outward;
                prev = x = next;
            }
            assert(crossedGoal && returning);
            assert(x == (double)end && v == 0.0);
            assert(peakOutward > 0.035 && peakOutward < 0.060);
            if (r == 0) refPeak = peakOutward;
            else assert(fabs(peakOutward - refPeak) < 0.002);
        }
    }
}

static void check_velocity_preserving_reversals(void) {
    double x = 0.80, v = 0.0;
    const double dt = 1.0 / 120.0;
    for (int i = 0; i < 11; i++) x = DKFeedSpringStep(x, 0.0, &v, dt, 0);
    assert(x < 0.55 && v < -1.5);
    double vBeforeFlip = v;
    double xNext = DKFeedSpringStep(x, 1.0, &v, dt, 0);
    assert(xNext < x);
    assert(v > vBeforeFlip && v < 0.0);
    for (int i = 0; i < 6; i++) xNext = DKFeedSpringStep(xNext, 1.0, &v, dt, 0);
    assert(v > 0.0);
    for (int i = 0; i < 90; i++) xNext = DKFeedSpringStep(xNext, 1.0, &v, dt, 0);
    assert(xNext == 1.0 && v == 0.0);
}

static void check_continuous_drag_and_rapid_reversals(void) {
    assert(fabs(DKFeedContinuousDragTarget(0.0, -1, 0.0) - 0.0) < 1e-12);
    assert(fabs(DKFeedContinuousDragTarget(1.0, 1, 0.0) - 1.0) < 1e-12);
    assert(fabs(DKFeedContinuousDragTarget(0.43, -1, 0.0) - 0.43) < 1e-12);
    assert(fabs(DKFeedContinuousDragTarget(0.43, 1, 0.0) - 0.43) < 1e-12);

    double prev = 0.0;
    for (int i = 1; i <= 300; i++) {
        double s = i * 0.1;
        double cur = DKFeedContinuousDragTarget(0.0, -1, s);
        if (s <= DKFeedDragStroke) assert(cur > prev);
        else assert(fabs(cur - 1.0) < 1e-12);
        prev = cur;
    }
    const double eps = 1e-4;
    double slopeAtStart = (DKFeedContinuousDragTarget(0.0, -1, eps) - 0.0) / eps;
    double slopeAtEnd = (1.0 - DKFeedContinuousDragTarget(0.0, -1, DKFeedDragStroke - eps)) / eps;
    assert(slopeAtStart < 1e-3 && slopeAtEnd < 1e-3);

    double shown = 0.0, vel = 0.0;
    double anchor = 0.0;
    const double dt = 1.0 / 120.0;
    for (int step = 1; step <= 18; step++) {
        double target = DKFeedContinuousDragTarget(anchor, -1, step * 1.4);
        double next = DKFeedSpringStep(shown, target, &vel, dt, 0);
        assert(fabs(next - shown) < 0.08);
        shown = next;
    }
    assert(shown > 0.20 && shown < 0.85 && vel > 1.0);
    anchor = shown;
    double velAtTurn = vel;
    for (int step = 1; step <= 26; step++) {
        double target = DKFeedContinuousDragTarget(anchor, 1, step * 1.5);
        double prevVel = vel;
        double next = DKFeedSpringStep(shown, target, &vel, dt, 0);
        assert(fabs(next - shown) < 0.08);
        assert(fabs(vel - prevVel) < 3.2);
        shown = next;
    }
    assert(vel < 0.0 && velAtTurn > 0.0);

    double v = 0.0;
    DKFeedApplySwipeImpulse(0.0, 1.0, &v, -1200.0);
    assert(v > 1.0 && v <= 2.8);
    double gentleV = 0.4;
    DKFeedApplySwipeImpulse(0.15, 1.0, &gentleV, -120.0);
    assert(fabs(gentleV - 0.4) < 1e-12);
    double opposing = -3.0;
    DKFeedApplySwipeImpulse(0.2, 1.0, &opposing, -1500.0);
    assert(opposing == -3.0);

    DKFeedSpringConfig cancelCfg = DKFeedResolveSpringConfig(0, 1, 0.0, 0);
    DKFeedSpringConfig gentleCfg = DKFeedResolveSpringConfig(0, 0, 100.0, 0);
    DKFeedSpringConfig fastCfg   = DKFeedResolveSpringConfig(0, 0, 1000.0, 0);
    assert(cancelCfg.omega0 < fastCfg.omega0 && cancelCfg.zeta > fastCfg.zeta);
    assert(gentleCfg.omega0 < fastCfg.omega0 && gentleCfg.zeta > fastCfg.zeta);

    double gx = 0.06, gv = 0.2;
    double minX = gx;
    for (int i = 0; i < 120; i++) {
        gx = DKFeedSpringStepConfigured(gx, 0.0, &gv, 1.0 / 120.0, cancelCfg);
        if (gx < minX) minX = gx;
    }
    assert(gx == 0.0 && gv == 0.0 && minX > -0.002);
}

static void check_rebound_shape(double capsule, double camera, double bottomLimit) {
    double gap = camera > 0.0 ? 8.0 : 0.0;
    double width = capsule + gap + camera;
    for (int end = 0; end <= 1; end++) {
        DKSiriaiDockGeometry rest = DKSiriaiDockShape(capsule, 62.0, camera, gap, bottomLimit, end);
        DKSiriaiDockGeometry shape = rest;
        DKSiriaiApplyRebound(&shape, end == 1 ? 0.045 : -0.045, width, camera, bottomLimit);
        double left = shape.centerX - shape.width * 0.5;
        double right = camera > 0.0 ? shape.cameraX + camera * shape.cameraScale * 0.5 : left + shape.width;
        double restGroup = rest.width + (camera + gap) * rest.cameraScale;

        double outward = end == 1 ? 1e-6 : -1e-6;
        DKSiriaiDockGeometry inside = DKSiriaiDockShape(capsule, 62.0, camera, gap, bottomLimit, end - outward);
        DKSiriaiDockGeometry outside = rest;
        DKSiriaiApplyRebound(&outside, outward, width, camera, bottomLimit);
        double insideSpan = inside.width;
        double outsideSpan = outside.width;
        if (camera > 0.0) {
            insideSpan = inside.cameraX + camera * inside.cameraScale * 0.5 - (inside.centerX - inside.width * 0.5);
            outsideSpan = outside.cameraX + camera * outside.cameraScale * 0.5 - (outside.centerX - outside.width * 0.5);
        }
        double approachSlope = (restGroup - insideSpan) / outward;
        double reboundSlope = (outsideSpan - restGroup) / outward;
        assert(approachSlope < 0.0 && fabs(approachSlope - reboundSlope) < 0.01);
        assert(fabs((left + right) * 0.5 - width * 0.5) < 1e-9);
        if (end == 0) {
            assert((right - left) / restGroup > 1.022);
            assert(fabs(shape.glyphScale - shape.height / rest.height) < 1e-9);
            if (camera > 0.0) assert(fabs(shape.glyphScale - shape.cameraScale) < 1e-9);
        } else {
            assert((right - left) / restGroup < 0.950);
        }
        assert(shape.whiteAmount == 0.0 && shape.surfaceAlpha == 1.0 && shape.height > 0.0);
        assert(shape.centerY - shape.height * 0.5 >= -1e-9);
        assert(shape.centerY + shape.height * 0.5 <= bottomLimit + 1e-9);
    }
}

static void check_feed_pan_first_swipe_and_edge_cases(void) {
    DKFeedPanState state;
    DKFeedPanDecision d;

    // 1. Cold-start / ProMotion-idle sparse-frame flick: Began barely clears deadzone, Ended carries real displacement.
    DKFeedPanReset(&state, 0, 0, 0.0);
    d = DKFeedPanStep(&state, 0.0, -1.6, -20.0, 1.6, 0.0, 0);
    assert(d.action == DKFeedPanActionUpdate && d.targetCompact == 1);
    d = DKFeedPanStep(&state, 0.0, -42.0, 0.0, 42.0, 0.01, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 1);

    // 2. Idle compact Dock swipe-down sparse-frame flick (both TikTok compact and Siriai hidden line).
    DKFeedPanReset(&state, 1, 0, 1.0);
    d = DKFeedPanStep(&state, 0.0, 1.5, 10.0, -1.5, 1.0, 0);
    assert(d.action == DKFeedPanActionUpdate && d.targetCompact == 0);
    d = DKFeedPanStep(&state, 0.0, 38.0, 40.0, -38.0, 0.99, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 0);

    // 3. Single-frame deferred mount recovery: first eligible sample arrives on Ended.
    DKFeedPanReset(&state, 0, 0, 0.0);
    d = DKFeedPanStep(&state, -12.0, -35.0, -120.0, 35.0, 0.0, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 1);

    // 4. Natural one-handed diagonal thumb arc (|dy|/|dx| = 1.10 <= 1.2) where the vertical feed actually scrolled.
    DKFeedPanReset(&state, 0, 0, 0.0);
    d = DKFeedPanStep(&state, -20.0, -22.0, -250.0, 22.0, 0.0, 0);
    assert(d.action == DKFeedPanActionUpdate && d.targetCompact == 1 && d.dragTarget > 0.5);
    d = DKFeedPanStep(&state, -50.0, -56.0, -400.0, 56.0, 0.7, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 1);

    // 5. Genuine horizontal swipe (profile / sidebar): table did NOT scroll vertically -> must be ignored & cancelled.
    DKFeedPanReset(&state, 0, 0, 0.0);
    d = DKFeedPanStep(&state, -25.0, -6.0, -30.0, 0.0, 0.0, 0);
    assert(d.action == DKFeedPanActionNone);
    d = DKFeedPanStep(&state, -85.0, -14.0, -40.0, 0.0, 0.0, 1);
    assert(d.action == DKFeedPanActionCancel && d.targetCompact == 0);

    // 6. Capacitive lift-off velocity spike after full upward swipe must NOT falsely reverse back to expanded.
    DKFeedPanReset(&state, 0, 0, 0.0);
    d = DKFeedPanStep(&state, 0.0, -120.0, -900.0, 120.0, 0.0, 0);
    assert(d.action == DKFeedPanActionUpdate && d.targetCompact == 1);
    d = DKFeedPanStep(&state, 0.0, -119.5, 220.0, 119.5, 0.95, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 1);
    DKFeedPanReset(&state, 0, 0, 0.0);
    DKFeedPanStep(&state, 0.0, -90.0, -600.0, 90.0, 0.0, 0);
    d = DKFeedPanStep(&state, 0.0, -90.0, 340.0, 90.0, 0.9, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 1);

    // 7. Genuine mid-drag reversal and intentional reverse flick at release still reverse smoothly.
    DKFeedPanReset(&state, 0, 0, 0.0);
    DKFeedPanStep(&state, 0.0, -40.0, -400.0, 40.0, 0.0, 0);
    d = DKFeedPanStep(&state, 0.0, -36.0, 260.0, 36.0, 0.85, 0);
    assert(d.action == DKFeedPanActionUpdate && d.targetCompact == 0);
    d = DKFeedPanStep(&state, 0.0, -32.0, 300.0, 32.0, 0.65, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 0);

    DKFeedPanReset(&state, 0, 0, 0.0);
    DKFeedPanStep(&state, 0.0, -40.0, -300.0, 40.0, 0.0, 0);
    d = DKFeedPanStep(&state, 0.0, -38.8, 300.0, 38.8, 0.85, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 0);

    DKFeedPanReset(&state, 0, 0, 0.0);
    DKFeedPanStep(&state, 0.0, -40.0, -300.0, 40.0, 0.0, 0);
    d = DKFeedPanStep(&state, 0.0, -40.0, 560.0, 40.0, 0.85, 1);
    assert(d.action == DKFeedPanActionCommit && d.targetCompact == 0);

    // 8. Tiny stationary touch jitter / micro-pull (< 6.5pt) without scrolling cancels cleanly.
    DKFeedPanReset(&state, 0, 0, 0.0);
    DKFeedPanStep(&state, 0.0, -2.0, 0.0, 0.5, 0.0, 0);
    d = DKFeedPanStep(&state, 0.0, -5.0, 0.0, 0.5, 0.04, 1);
    assert(d.action == DKFeedPanActionCancel && d.targetCompact == 0);

    // 9. Non-finite translation on Ended terminates safely instead of leaving state stuck.
    DKFeedPanReset(&state, 0, 0, 0.0);
    DKFeedPanStep(&state, 0.0, -20.0, -300.0, 20.0, 0.0, 0);
    d = DKFeedPanStep(&state, 0.0, 0.0 / 0.0, 0.0, 20.0, 0.5, 1);
    assert(d.action == DKFeedPanActionCancel && d.targetCompact == 0);

    // 10. Cold-start tab-sync policy: late selectedViewController settlement must NEVER cancel an active drag!
    assert(DKFeedResolveTabSyncAction(0, 0, 1) == DKFeedTabSyncKeep);
    assert(DKFeedResolveTabSyncAction(0, 0, 0) == DKFeedTabSyncKeep);
    assert(DKFeedResolveTabSyncAction(1, 0, 1) == DKFeedTabSyncResetSnap);
    assert(DKFeedResolveTabSyncAction(0, 1, 1) == DKFeedTabSyncResetAnimate);
    assert(DKFeedResolveTabSyncAction(1, 1, 1) == DKFeedTabSyncResetSnap);
}

// 2. Honggo TikTok Dock geometry, dynamic gap, vertical drop & detached circular module sync
static void check_tiktok_geometry_and_detached_module(void) {
    double capsuleX = 20.0, capsuleY = 12.0, capsuleW = 282.0, capsuleH = 58.0;
    double cameraD = 56.0, gap = 12.0, cameraMidY = 41.0;
    double expandedGroupW = capsuleW + gap + cameraD; // 350.0
    double expandedGroupMidX = capsuleX + expandedGroupW * 0.5; // 195.0

    DKSiriaiDockGeometry openPose = DKTikTokDockShape(capsuleX, capsuleY, capsuleW, capsuleH,
                                                      cameraMidY, cameraD, gap, 1.0, 3, 0.0);
    assert(fabs(openPose.width - capsuleW) < 1e-9 && fabs(openPose.height - capsuleH) < 1e-9);
    assert(fabs(openPose.glyphScale - 1.0) < 1e-9 && fabs(openPose.captionAmount - 1.0) < 1e-9);
    assert(fabs(openPose.cameraScale - 1.0) < 1e-9);

    DKSiriaiDockGeometry compactPose = DKTikTokDockShape(capsuleX, capsuleY, capsuleW, capsuleH,
                                                         cameraMidY, cameraD, gap, 1.0, 3, 1.0);
    double compactGroupLeft = compactPose.centerX - compactPose.width * 0.5;
    double compactGroupRight = compactPose.cameraX + cameraD * compactPose.cameraScale * 0.5;
    double compactGroupW = compactGroupRight - compactGroupLeft;
    // Group width = 81% of expanded group, height = 80%, glyph = 80% (1:1 with sy), dynamic gap = gap * 0.80, drop = +2.4pt
    assert(fabs(compactGroupW - expandedGroupW * 0.81) < 1e-9);
    assert(fabs((compactGroupLeft + compactGroupRight) * 0.5 - expandedGroupMidX) < 1e-9);
    assert(fabs(compactPose.height - capsuleH * 0.80) < 1e-9);
    assert(fabs(compactPose.glyphScale - 0.80) < 1e-9);
    assert(compactPose.captionAmount == 0.0);
    assert(fabs(compactPose.cameraScale - 0.80) < 1e-9);
    assert(fabs((compactPose.cameraX - cameraD * compactPose.cameraScale * 0.5) -
                (compactPose.centerX + compactPose.width * 0.5) - gap * 0.80) < 1e-9);
    assert(fabs(compactPose.centerY - (capsuleY + capsuleH * 0.5 + 2.4)) < 1e-9);

    // Minimum hit width protection: 4 tabs in a narrow 190pt capsule keeps >= 4 * 44 = 176pt
    double narrowCompact = DKFeedCompactCapsuleWidth(190.0, 0.0, 0.0, 4);
    assert(fabs(narrowCompact - 176.0) < 1e-9);
}

// 3. Full DKFeedSpringState lifecycle: Siri AI whitening/fading/interruption, idle reconciliation & hit-test pass-through
static void check_spring_material_lifecycle_and_hittest(void) {
    DKFeedSpringState s;
    DKFeedSpringInit(&s);
    s.siriai = 1;

    int startLink = 0, scheduleFade = 0, finished = 0, apply = 0;
    double progress = 0.0;

    // Updating hide-line settings while expanded (compact == 0) must keep siriaiMaterialProgress at 1.0
    // (clear glass baseline), never 0.0 (which would delay whitening by ~0.94s on collapse).
    DKFeedSpringUpdateHideLine(&s, 0, 0, &startLink, &scheduleFade);
    assert(!startLink && !scheduleFade && fabs(s.progress) < 1e-9 && fabs(s.siriaiMaterialProgress - 1.0) < 1e-9);
    DKFeedSpringUpdateHideLine(&s, 1, 0, &startLink, &scheduleFade);
    assert(!startLink && !scheduleFade && fabs(s.progress) < 1e-9 && fabs(s.siriaiMaterialProgress - 1.0) < 1e-9);

    // Begin drag, update target upward, release to compact
    assert(!DKFeedSpringBeginDrag(&s, 0));
    assert(DKFeedSpringUpdateDragTarget(&s, 0.55));
    double t = 1.00;
    for (int i = 0; i < 8; i++) {
        double nextT = t + 1.0 / 120.0;
        DKFeedSpringAdvance(&s, t, nextT, 0, &progress, &apply, &scheduleFade);
        t = nextT;
    }
    DKFeedSpringEndDrag(&s, 1, -600.0, 0, 1, 1, 0, &progress, &finished, &startLink, &scheduleFade);
    assert(!finished && startLink);

    // Advance at 120 Hz through single-breath rebound and synchronous whitening (1.0 -> 1.16)
    int sawRebound = 0, sawWhitening = 0;
    for (int frame = 0; frame < 240; frame++) {
        double nextT = t + 1.0 / 120.0;
        DKFeedAdvanceResult r = DKFeedSpringAdvance(&s, t, nextT, 0, &progress, &apply, &scheduleFade);
        t = nextT;
        if (s.overtravel > 0.005) sawRebound = 1;
        if (apply && s.siriaiMaterialProgress > 1.0 && s.siriaiMaterialProgress < DKSiriaiWhiteProgress) sawWhitening = 1;
        if (r == DKFeedAdvanceFinished) {
            finished = 1;
            break;
        }
    }
    assert(finished && sawRebound && sawWhitening);
    assert(fabs(s.progress - 1.0) < 1e-9 && fabs(s.siriaiMaterialProgress - DKSiriaiWhiteProgress) < 1e-9 && scheduleFade);

    // After 1.4s timer fires, line fades 1.16 -> 1.34 over 0.18s
    uint64_t ticket = s.siriaiFadeGeneration;
    assert(DKFeedSpringTriggerSiriaiFade(&s, ticket));
    finished = 0;
    int sawMidFade = 0;
    for (int frame = 0; frame < 60; frame++) {
        double nextT = t + 1.0 / 120.0;
        DKFeedAdvanceResult r = DKFeedSpringAdvance(&s, t, nextT, 0, &progress, &apply, &scheduleFade);
        t = nextT;
        if (apply && s.siriaiMaterialProgress > DKSiriaiWhiteProgress && s.siriaiMaterialProgress < DKSiriaiHiddenProgress) sawMidFade = 1;
        if (r == DKFeedAdvanceFinished) {
            finished = 1;
            break;
        }
    }
    assert(finished && sawMidFade && fabs(s.siriaiMaterialProgress - DKSiriaiHiddenProgress) < 1e-9);

    // Pull-down from completely hidden line (1.34) rapidly restores clear glass (7.5 * travel -> 1.0 below 0.86)
    assert(!DKFeedSpringBeginDrag(&s, 0));
    assert(DKFeedSpringUpdateDragTarget(&s, 0.35));
    for (int frame = 0; frame < 25; frame++) {
        double nextT = t + 1.0 / 120.0;
        DKFeedSpringAdvance(&s, t, nextT, 0, &progress, &apply, &scheduleFade);
        t = nextT;
    }
    assert(s.progress < 0.86 && fabs(s.siriaiMaterialProgress - 1.0) < 1e-9);

    // Mid-motion catch keeps live velocity and reports caughtMotion == 1
    assert(DKFeedSpringBeginDrag(&s, 1) == 1);
    assert(DKFeedSpringReconcileIdle(&s, 0, &progress, &scheduleFade) == 1);
    assert(!s.following && fabs(s.progress - 1.0) < 1e-9);

    // Hit-test pass-through checks (including DYe's -8/-10 capsule and -6/-8 camera hit margins)
    assert(!DKFeedAllowsHit(1.0, 1, 1, 195.0, 40.0, 160.0, 38.0, 70.0, 4.0, 0, 0, 0, 0, 0));
    assert(DKFeedAllowsHit(1.0, 0, 0, 120.0, 40.0, 60.0, 18.0, 220.0, 46.0, 1, 292.0, 18.0, 45.0, 45.0));
    assert(DKFeedAllowsHit(1.0, 0, 0, 310.0, 40.0, 60.0, 18.0, 220.0, 46.0, 1, 292.0, 18.0, 45.0, 45.0));
    assert(!DKFeedAllowsHit(1.0, 0, 0, 30.0, 40.0, 60.0, 18.0, 220.0, 46.0, 1, 292.0, 18.0, 45.0, 45.0));
    assert(!DKFeedAllowsHit(1.0, 0, 0, 360.0, 40.0, 60.0, 18.0, 220.0, 46.0, 1, 292.0, 18.0, 45.0, 45.0));
}

static void check_scroll_geometry_eligibility(void) {
    assert(DKFeedScrollGeometryEligible(393.0, 852.0, 0.0, 393.0, 852.0, 393.0, 852.0, 393.0, 2556.0, 0.0, 0.0, 0, 0.0, 393.0) == 1);
    assert(DKFeedScrollGeometryEligible(393.0, 852.0, 0.0, 393.0, 640.0, 393.0, 640.0, 393.0, 1600.0, 0.0, 84.0, 0, 0.0, 393.0) == 1);
    assert(DKFeedScrollGeometryEligible(393.0, 852.0, 0.0, 393.0, 640.0, 393.0, 640.0, 1572.0, 640.0, 0.0, 0.0, 0, 0.0, 393.0) == 0);
    assert(DKFeedScrollGeometryEligible(393.0, 852.0, 12.0, 369.0, 180.0, 369.0, 180.0, 1100.0, 180.0, 0.0, 0.0, 0, 0.0, 393.0) == 0);
    assert(DKFeedScrollGeometryEligible(852.0, 393.0, 0.0, 852.0, 393.0, 852.0, 393.0, 852.0, 1200.0, 0.0, 0.0, 1, 0.0, 852.0) == 1);
    assert(DKFeedScrollGeometryEligible(1180.0, 820.0, 0.0, 1180.0, 766.0, 1180.0, 766.0, 1180.0, 2298.0, 0.0, 0.0, 1, 0.0, 1180.0) == 1);
    assert(DKFeedScrollGeometryEligible(1180.0, 820.0, 0.0, 1180.0, 820.0, 1180.0, 820.0, 3540.0, 820.0, 0.0, 0.0, 0, 0.0, 1180.0) == 0);
    assert(DKFeedScrollGeometryEligible(393.0, 852.0, 0.0, 393.0, 640.0, 393.0, 640.0, 393.0, 1600.0, 0.0, 0.0, 1, 240.0, 393.0) == 0);
}

static void check_wakeup_zero_dt_and_follow_responsiveness(void) {
    DKFeedSpringState s;
    DKFeedSpringInit(&s);
    assert(!DKFeedSpringBeginDrag(&s, 0));
    assert(DKFeedSpringUpdateDragTarget(&s, 0.60));
    double progress = 0.0;
    int apply = 0, scheduleFade = 0;
    // First wakeup frame with targetTimestamp == timestamp must still step forward on frame 1.
    DKFeedAdvanceResult r = DKFeedSpringAdvance(&s, 10.0, 10.0, 0, &progress, &apply, &scheduleFade);
    assert(r == DKFeedAdvanceKeepRunning && apply == 1 && progress > 0.005);
}

int main(void) {
    check_centered_dock(440.0, 324.0, 62.0, 0.0, 83.0);
    check_centered_dock(375.0, 254.0, 62.0, 52.0, 80.0);
    check_centered_dock(440.0, 300.0, 56.0, 76.0, 83.0);
    check_tiktok_synchronous_scale_curve();
    check_spring_invariance_and_single_rebound(0);
    check_spring_invariance_and_single_rebound(1);
    check_velocity_preserving_reversals();
    check_continuous_drag_and_rapid_reversals();
    check_feed_pan_first_swipe_and_edge_cases();
    check_rebound_shape(324.0, 0.0, 83.0);
    check_rebound_shape(254.0, 52.0, 80.0);
    check_rebound_shape(300.0, 76.0, 76.0);
    check_tiktok_geometry_and_detached_module();
    check_spring_material_lifecycle_and_hittest();
    check_scroll_geometry_eligibility();
    check_wakeup_zero_dt_and_follow_responsiveness();
    puts("PASS: DYe unified harmonic spring, C1 drag coupling, sparse/diagonal swipe recovery, and Siri AI / TikTok Dock geometry");
    return 0;
}
