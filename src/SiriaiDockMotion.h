#ifndef HGSiriaiDockMotion_h
#define HGSiriaiDockMotion_h

#include <math.h>
#include <stddef.h>
#include <stdint.h>

// 先完成胶囊几何并在收拢缓冲段同步叠入白色，最后按设置淡出短线。
static const double DKSiriaiWhiteProgress = 1.16;
static const double DKSiriaiHiddenProgress = 1.34;
static const double DKSiriaiLineWidthRatio = 0.141;
static const double DKSiriaiOpenElasticScale = 0.56;
static const double DKSiriaiCompactElasticScale = 1.25;

// 手势耦合参数：1.2pt 滤除触控静止微噪，24pt 双端 C1 柔顺跟手映射，2.2pt 灵敏保速换向，6.5pt 优雅提交。
static const double DKFeedDeadZone = 1.2;
static const double DKFeedCommitDistance = 6.5;
static const double DKFeedReversalDistance = 2.2;
static const double DKFeedDragStroke = 24.0;
static const double DKFeedVerticalRatio = 1.2;
static const double DKFeedFlickProjection = 0.08;
static const double DKFeedReverseFlickProjection = 0.045;
static const double DKFeedScrollLockThreshold = 2.0;

static const double DKFeedCompactWidthRatio = 0.81;
static const double DKFeedCompactHeightRatio = 0.80;
static const double DKSiriaiWhiteningDuration = 0.13;
static const double DKSiriaiFadeDuration = 0.18;
static const double DKSiriaiFadeDelay = 1.4;

typedef struct {
    int direction;          // -1 = 上滑收起, +1 = 下拉展开, 0 = 未定方向
    int reversed;           // 拖动中途是否发生换向
    int caughtMotion;       // 是否在起手时接手了正在运行的弹簧
    int startedCompact;     // 起手时底栏是否处于收起态
    int targetCompact;      // 当前意图终点（1 = 收起, 0 = 展开）
    double anchorY;
    double anchorProgress;
    double lastY;
    double extremeY;
} DKFeedPanState;

typedef enum {
    DKFeedPanActionNone = 0,
    DKFeedPanActionUpdate = 1,
    DKFeedPanActionCommit = 2,
    DKFeedPanActionCancel = 3,
} DKFeedPanAction;

typedef struct {
    DKFeedPanAction action;
    int targetCompact;
    double dragTarget;
    double releaseVelocityY;
} DKFeedPanDecision;

typedef enum {
    DKFeedTabSyncKeep = 0,
    DKFeedTabSyncResetSnap = 1,
    DKFeedTabSyncResetAnimate = 2,
} DKFeedTabSyncAction;

static inline DKFeedTabSyncAction DKFeedResolveTabSyncAction(int barReplaced, int tabChanged, int following) {
    if (barReplaced) return DKFeedTabSyncResetSnap;
    if (tabChanged) return DKFeedTabSyncResetAnimate;
    (void)following;
    return DKFeedTabSyncKeep;
}

typedef struct {
    double omega0;
    double zeta;
} DKFeedSpringConfig;

typedef struct {
    double width, height, centerX, centerY;
    double cameraScale, cameraX, cameraY;
    double glyphScale, captionAmount, contentAlpha, surfaceAlpha, whiteAmount;
} DKSiriaiDockGeometry;

static inline double DKSiriaiSmoothstep(double from, double to, double value) {
    if (!isfinite(value) || from == to) return 0.0;
    double t = fmax(0.0, fmin(1.0, (value - from) / (to - from)));
    return t * t * (3.0 - 2.0 * t);
}

// 锚定当前实时姿态的双端 C1 连续跟手目标：起手/换向 (stroke=0) 与落点 (stroke=DKFeedDragStroke) 斜率均为 0，彻底消除固定档位与换向折角。
static inline double DKFeedContinuousDragTarget(double anchorProgress, int direction, double stroke) {
    double base = isfinite(anchorProgress) ? fmax(0.0, fmin(1.0, anchorProgress)) : 0.0;
    if (direction == 0 || !isfinite(stroke) || stroke <= 0.0) return base;
    double endpoint = direction < 0 ? 1.0 : 0.0;
    double blend = DKSiriaiSmoothstep(0.0, DKFeedDragStroke, stroke);
    return base + (endpoint - base) * blend;
}

static inline void DKFeedPanReset(DKFeedPanState *state, int startedCompact, int caughtMotion, double currentShown) {
    state->direction = 0;
    state->reversed = 0;
    state->caughtMotion = caughtMotion ? 1 : 0;
    state->startedCompact = startedCompact ? 1 : 0;
    state->targetCompact = state->startedCompact;
    state->anchorY = 0.0;
    state->anchorProgress = state->caughtMotion
        ? (isfinite(currentShown) ? fmax(0.0, fmin(1.0, currentShown)) : 0.0)
        : (state->startedCompact ? 1.0 : 0.0);
    state->lastY = 0.0;
    state->extremeY = 0.0;
}

// 统一视频流原生拖动手势状态机：
// 1. 末帧松手完整采纳最终位移，避免冷启动或久未滑动（低帧率唤醒）稀疏帧丢弃真实滑动距离；
// 2. 当视频/列表本身已产生纵向滚动位移时不再被横向比误拒，兼顾单手微斜刷视频与真横滑防误触；
// 3. 过滤手指离屏瞬间的小幅电容反向速度毛刺，避免完整上滑后被误翻回展开态。
static inline DKFeedPanDecision DKFeedPanStep(DKFeedPanState *state, double dx, double y,
                                              double velocityY, double scrollDeltaY,
                                              double currentShown, int ended) {
    DKFeedPanDecision out = { DKFeedPanActionNone, state->startedCompact, state->anchorProgress, 0.0 };
    if (!isfinite(dx) || !isfinite(y)) {
        if (ended) {
            out.action = DKFeedPanActionCancel;
            out.targetCompact = state->startedCompact;
        }
        return out;
    }
    double velY = isfinite(velocityY) ? velocityY : 0.0;
    double scrollY = isfinite(scrollDeltaY) ? scrollDeltaY : 0.0;
    // scrollView.contentOffset.y 增加表示手指上滑（y < 0），故 -scrollY 与手指位移 y 同号。
    int tableScrolled = fabs(scrollY) >= DKFeedScrollLockThreshold;

    if (state->direction == 0) {
        if (!tableScrolled && fabs(dx) > 1.0 && fabs(y) <= DKFeedVerticalRatio * fabs(dx)) {
            if (ended) {
                out.action = DKFeedPanActionCancel;
                out.targetCompact = state->startedCompact;
            }
            return out;
        }
        double effectiveY = y;
        if (fabs(effectiveY) <= DKFeedDeadZone && tableScrolled && fabs(scrollY) > DKFeedDeadZone) {
            effectiveY = -scrollY;
        }
        if (fabs(effectiveY) <= DKFeedDeadZone) {
            if (ended) {
                out.action = DKFeedPanActionCancel;
                out.targetCompact = state->startedCompact;
            }
            return out;
        }
        state->direction = effectiveY < 0.0 ? -1 : 1;
        state->anchorY = state->direction * DKFeedDeadZone;
        state->anchorProgress = state->caughtMotion
            ? (isfinite(currentShown) ? fmax(0.0, fmin(1.0, currentShown)) : 0.0)
            : (state->startedCompact ? 1.0 : 0.0);
        state->lastY = effectiveY;
        state->extremeY = effectiveY;
        state->targetCompact = (state->direction < 0) ? 1 : 0;
        if (!ended) {
            double stroke = (effectiveY - state->anchorY) * state->direction;
            out.action = DKFeedPanActionUpdate;
            out.targetCompact = state->targetCompact;
            out.dragTarget = DKFeedContinuousDragTarget(state->anchorProgress, state->direction, stroke);
            return out;
        }
        y = effectiveY;
    } else {
        state->lastY = y;
        double movement = (y - state->extremeY) * state->direction;
        if (movement <= -DKFeedReversalDistance) {
            state->direction = -state->direction;
            state->reversed = 1;
            state->anchorY = state->extremeY;
            state->anchorProgress = isfinite(currentShown) ? fmax(0.0, fmin(1.0, currentShown)) : 0.0;
            state->extremeY = y;
            state->targetCompact = (state->direction < 0) ? 1 : 0;
        } else if (movement > 0.0) {
            state->extremeY = y;
        }
        if (!ended) {
            double stroke = (y - state->anchorY) * state->direction;
            out.action = DKFeedPanActionUpdate;
            out.targetCompact = state->targetCompact;
            out.dragTarget = DKFeedContinuousDragTarget(state->anchorProgress, state->direction, stroke);
            return out;
        }
    }

    double reversePull = (state->extremeY - y) * state->direction;
    double reverseVel = -velY * state->direction;
    if (reverseVel > 480.0
        || (reverseVel > 240.0 && reversePull >= 0.8
            && (reversePull + reverseVel * DKFeedReverseFlickProjection) >= DKFeedReversalDistance)) {
        state->targetCompact = (velY < 0.0) ? 1 : 0;
        out.action = DKFeedPanActionCommit;
        out.targetCompact = state->targetCompact;
        out.releaseVelocityY = velY;
        return out;
    }

    if (!state->reversed && !state->caughtMotion) {
        double stroke = (y - state->anchorY) * state->direction;
        double peakStroke = (state->extremeY - state->anchorY) * state->direction;
        double scrollStroke = (-scrollY) * state->direction - DKFeedDeadZone;
        double bestStroke = fmax(stroke, fmax(peakStroke, scrollStroke));
        double projected = bestStroke + fmax(0.0, velY * state->direction * DKFeedFlickProjection);
        if (projected < (DKFeedCommitDistance - DKFeedDeadZone)) {
            out.action = DKFeedPanActionCancel;
            out.targetCompact = state->startedCompact;
            return out;
        }
    }

    out.action = DKFeedPanActionCommit;
    out.targetCompact = state->targetCompact;
    out.releaseVelocityY = velY;
    return out;
}

// 按跟手态 / 轻拉取消回浮 / 低速优雅滑落 / 高速灵动快拨自适应匹配弹簧参数。
static inline DKFeedSpringConfig DKFeedResolveSpringConfig(int following, int cancelReturn,
                                                           double releaseSpeed, int siriai) {
    DKFeedSpringConfig cfg;
    if (following) {
        cfg.omega0 = siriai ? 21.6 : 22.4;
        cfg.zeta = 0.89;
        return cfg;
    }
    if (cancelReturn) {
        cfg.omega0 = 13.0;
        cfg.zeta = 0.90;
        return cfg;
    }
    double speed = isfinite(releaseSpeed) ? fabs(releaseSpeed) : 0.0;
    double energy = DKSiriaiSmoothstep(120.0, 950.0, speed);
    double slowOmega = siriai ? 13.0 : 13.4;
    double fastOmega = siriai ? 18.4 : 18.8;
    double slowZeta  = siriai ? 0.79 : 0.77;
    double fastZeta  = siriai ? 0.71 : 0.70;
    cfg.omega0 = slowOmega + (fastOmega - slowOmega) * energy;
    cfg.zeta = slowZeta + (fastZeta - slowZeta) * energy;
    return cfg;
}

// 松手快拨顺向初速耦合：仅在离手瞬间对中高速度补充顺向能量，轻柔放手绝不强行推高初速以免生硬窜动。
static inline void DKFeedApplySwipeImpulse(double shown, double goal, double *velocity, double panVelocityY) {
    if (!isfinite(shown) || !isfinite(goal) || !isfinite(panVelocityY) || !velocity) return;
    if (!isfinite(*velocity)) *velocity = 0.0;
    double gap = goal - shown;
    if (fabs(gap) <= 0.22) return;
    double toward = gap > 0.0 ? 1.0 : -1.0;
    double alignedPtsPerSec = (-panVelocityY) * toward;
    if (alignedPtsPerSec <= 240.0) return;
    double currentAligned = (*velocity) * toward;
    if (currentAligned < -0.15) return;
    double boost = fmin(2.8, ((alignedPtsPerSec - 240.0) / 260.0) * 0.42);
    if (boost > currentAligned) *velocity = toward * boost;
}

// 二阶连续弹簧（支持自适应刚度与阻尼）：去程欠阻尼单次呼吸，越顶回程无缝切换同频临界阻尼（C2 连续、零二次抖动）。
static inline double DKFeedSpringStepConfigured(double shown, double target, double *velocity,
                                                double dt, DKFeedSpringConfig cfg) {
    if (!isfinite(target)) target = 0.0;
    if (!isfinite(shown) || !velocity || !isfinite(*velocity)) {
        if (velocity) *velocity = 0.0;
        return target;
    }
    if (!isfinite(dt) || dt <= 0.0) return shown;
    double err = shown - target;
    double v = *velocity;
    double omega0 = (isfinite(cfg.omega0) && cfg.omega0 > 1.0) ? cfg.omega0 : 16.0;
    double zeta = isfinite(cfg.zeta) ? fmax(0.55, fmin(0.98, cfg.zeta)) : 0.74;

    int endpointReturn = (target == 0.0 && err < 0.0 && v >= 0.0)
                      || (target == 1.0 && err > 0.0 && v <= 0.0);
    double newErr, newVel;
    if (endpointReturn) {
        double decay = exp(-omega0 * dt);
        double c2 = v + omega0 * err;
        newErr = (err + c2 * dt) * decay;
        newVel = (v - omega0 * c2 * dt) * decay;
        if (newErr * err <= 0.0) {
            *velocity = 0.0;
            return target;
        }
    } else {
        double wd = omega0 * sqrt(1.0 - zeta * zeta);
        double alpha = zeta * omega0;
        double decay = exp(-alpha * dt);
        double cosT = cos(wd * dt);
        double sinT = sin(wd * dt);
        newErr = decay * (err * cosT + ((v + alpha * err) / wd) * sinT);
        newVel = decay * (v * cosT - ((alpha * v + omega0 * omega0 * err) / wd) * sinT);
    }

    if (!isfinite(newErr) || !isfinite(newVel) || (fabs(newErr) <= 0.0003 && fabs(newVel) <= 0.005)) {
        *velocity = 0.0;
        return target;
    }
    *velocity = newVel;
    return target + newErr;
}

static inline double DKFeedSpringStep(double shown, double target, double *velocity, double dt, int siriai) {
    return DKFeedSpringStepConfigured(shown, target, velocity, dt,
                                      DKFeedResolveSpringConfig(0, 0, 1000.0, siriai));
}

// TikTok 统一缩放进度：全程严格单调且斜率均匀（[0.96, 1.38]），两端 C1 连续延展越界呼吸。
static inline double DKTikTokScaleProgress(double shown) {
    if (!isfinite(shown)) return 0.0;
    const double s0 = 1.38;
    const double s1 = 1.32;
    if (shown <= 0.0) return s0 * shown;
    if (shown >= 1.0) return 1.0 + s1 * (shown - 1.0);
    const double b = 3.0 - 2.0 * s0 - s1;
    const double c = s0 + s1 - 2.0;
    return shown * (s0 + shown * (b + shown * c));
}

// 图标纵向让位系数：前中段柔和托举为下方文字保留充足间距，待文字就地淡出后顺滑落入胶囊正中（u=0 处 C1 连续）。
static inline double DKFeedItemLift(double collapseProgress) {
    if (!isfinite(collapseProgress)) return 1.0;
    if (collapseProgress <= 0.0) return 1.0 - 0.55 * collapseProgress;
    if (collapseProgress >= 1.0) return 0.0;
    return 1.0 - collapseProgress * (0.55 + 0.45 * collapseProgress);
}

// 标题相对图标的连续就地缩放因子：与 glyphScale 相乘后在原槽位从 >1.0 弹性舒展连续无级缩至 ~0.58。
static inline double DKFeedCaptionScaleFactor(double collapseProgress) {
    if (!isfinite(collapseProgress)) return 1.0;
    if (collapseProgress >= 1.0) return 0.72;
    return 1.0 - 0.28 * collapseProgress;
}

// 标题连续透明度：与原位缩放同步在 3%~80% 行程内丝滑显隐，展开时先开空间再显字、收缩时先隐字再居中，全程零重叠。
static inline double DKFeedCaptionAlpha(double collapseProgress) {
    if (!isfinite(collapseProgress)) return 1.0;
    double clamped = fmax(0.0, fmin(1.0, collapseProgress));
    return 1.0 - DKSiriaiSmoothstep(0.03, 0.80, clamped);
}

// 图标与标题在按钮基准坐标下的纵向中心偏移：标题始终留在下方原位缩放，绝不上移叠压图标。
static inline double DKFeedIconBaseOffsetY(double collapseProgress) {
    return -6.8 * DKFeedItemLift(collapseProgress);
}

static inline double DKFeedCaptionBaseOffsetY(double collapseProgress) {
    double clampedLift = fmax(0.0, fmin(1.0, DKFeedItemLift(collapseProgress)));
    return 13.2 + 0.8 * (1.0 - clampedLift);
}

// 单段三次 Hermite 几何映射：全程严格单调平滑，两端斜率精确衔接越界弹性缩放（C1 连续）。
static inline double DKSiriaiGeometryProgress(double progress) {
    if (!isfinite(progress)) return 0.0;
    double p = fmax(0.0, fmin(1.0, progress));
    const double spanRatio = 1.0 - DKSiriaiLineWidthRatio;
    const double s0 = DKSiriaiOpenElasticScale / (spanRatio * 1.18);
    const double s1 = (DKSiriaiLineWidthRatio * DKSiriaiCompactElasticScale) / (spanRatio * 0.82);
    const double b = 3.0 - 2.0 * s0 - s1;
    const double c = s0 + s1 - 2.0;
    return p * (s0 + p * (b + p * c));
}

static inline double DKSiriaiItemCollapseProgress(double progress, double overtravel) {
    double p = DKSiriaiGeometryProgress(progress);
    double q = p * (1.18 - 0.18 * p);
    double u = q / 0.76;
    if (isfinite(overtravel) && overtravel < 0.0) u += DKSiriaiOpenElasticScale * overtravel;
    return u;
}

// 白色随实际的尺寸变化迅速退回清透玻璃；反向重压时不会凭空增加白色。
static inline double DKSiriaiMaterialAfterTravel(double material, double from, double to) {
    double travel = fabs(DKSiriaiGeometryProgress(to) - DKSiriaiGeometryProgress(from));
    return fmax(1.0, material - 7.5 * travel);
}

static inline void DKSiriaiSetDockMaterial(DKSiriaiDockGeometry *shape, double progress) {
    shape->whiteAmount = DKSiriaiSmoothstep(1.0, DKSiriaiWhiteProgress, progress);
    shape->surfaceAlpha = 1.0 - DKSiriaiSmoothstep(DKSiriaiWhiteProgress, DKSiriaiHiddenProgress, progress);
}

// 局部原点在展开时玻璃组的左上角，长条和整个 Dock 共用水平中线。
static inline DKSiriaiDockGeometry DKSiriaiDockShape(double capsuleWidth, double capsuleHeight, double camera,
                                                    double gap, double bottomLimit, double progress) {
    double p = DKSiriaiGeometryProgress(progress);
    double q = p * (1.18 - 0.18 * p);
    double width = capsuleWidth + gap + camera;
    double height = fmax(capsuleHeight, camera);
    double thin = fmin(capsuleHeight, fmax(2.0, fmin(4.0, capsuleHeight * 0.037)));
    double endBottom = fmin(height * 1.14 + thin * 0.5, bottomLimit);
    // 胶囊、右侧圆键、图标与文字保持同频同步缩放，顺滑下沉收束为底部居中的短条。
    double heightTravel = q * (0.90 + 0.10 * q);
    double groupHeight = height + (thin - height) * heightTravel;
    double center = height * 0.5 + (endBottom - thin * 0.5 - height * 0.5) * heightTravel * q;
    double bottom = center + groupHeight * 0.5;
    DKSiriaiDockGeometry shape;
    shape.width = capsuleWidth + (width * DKSiriaiLineWidthRatio - capsuleWidth) * q;
    shape.height = capsuleHeight + (thin - capsuleHeight) * heightTravel;
    shape.cameraScale = 1.0 - q;
    shape.centerX = (width - (camera + gap) * shape.cameraScale) * 0.5;
    shape.centerY = bottom - shape.height * 0.5;
    shape.cameraX = shape.centerX + shape.width * 0.5 + (gap + camera * 0.5) * shape.cameraScale;
    shape.cameraY = bottom - camera * shape.cameraScale * 0.5;
    shape.glyphScale = 1.0 - q;
    shape.captionAmount = DKFeedCaptionAlpha(q / 0.76);
    shape.contentAlpha = 1.0 - DKSiriaiSmoothstep(0.34, 0.78, p);
    DKSiriaiSetDockMaterial(&shape, progress);
    return shape;
}

// 回弹沿整组水平中心做液态呼吸缩放，胶囊、按钮、图标与文字全部同步放大/缩小。
static inline void DKSiriaiApplyRebound(DKSiriaiDockGeometry *shape, double overtravel, double groupWidth,
                                        double camera, double bottomLimit) {
    if (overtravel == 0.0) return;
    double sx = 1.0 - (overtravel < 0.0 ? DKSiriaiOpenElasticScale : DKSiriaiCompactElasticScale) * overtravel;
    double cameraRadius = camera * shape->cameraScale * 0.5;
    double top = shape->centerY - shape->height * 0.5;
    double bottom = shape->centerY + shape->height * 0.5;
    if (cameraRadius > 0.0) {
        top = fmin(top, shape->cameraY - cameraRadius);
        bottom = fmax(bottom, shape->cameraY + cameraRadius);
    }
    double height = bottom - top;
    double sy = fmin(sx, bottomLimit / height);
    double newTop = fmax(0.0, fmin(bottomLimit - height * sy, top + height * (1.0 - sy) * 0.5));
    double midX = groupWidth * 0.5;
    shape->centerX = midX + (shape->centerX - midX) * sx;
    shape->cameraX = midX + (shape->cameraX - midX) * sx + cameraRadius * (sx - sy);
    shape->centerY = newTop + (shape->centerY - top) * sy;
    shape->cameraY = newTop + (shape->cameraY - top) * sy;
    shape->width *= sx;
    shape->height *= sy;
    shape->cameraScale *= sy;
    shape->glyphScale *= sy;
}

// MARK: - TikTok Geometry, Unified Spring Driver & Multi-Tab Scroll Eligibility (aligned 1:1 with DYe DKGlassTabBar.xm)

static inline double DKFeedCompactCapsuleWidth(double capsuleWidth, double cameraDiameter,
                                               double gap, unsigned itemCount) {
    int hasCamera = cameraDiameter > 0.0;
    double group = capsuleWidth + (hasCamera ? gap + cameraDiameter : 0.0);
    double accessory = hasCamera ? (gap + cameraDiameter) * DKFeedCompactHeightRatio : 0.0;
    double minWidth = fmin(capsuleWidth, (double)itemCount * 44.0);
    return fmax(minWidth, group * DKFeedCompactWidthRatio - accessory);
}

static inline DKSiriaiDockGeometry DKTikTokDockShape(double capsuleX, double capsuleY,
                                                     double capsuleWidth, double capsuleHeight,
                                                     double cameraMidY, double cameraDiameter,
                                                     double gap, double baseScale, unsigned itemCount,
                                                     double progressWithOvertravel) {
    DKSiriaiDockGeometry shape;
    double scaleProgress = DKTikTokScaleProgress(progressWithOvertravel);
    double compactWidth = DKFeedCompactCapsuleWidth(capsuleWidth, cameraDiameter, gap, itemCount);
    double sx = capsuleWidth > 0.0 ? 1.0 + (compactWidth / capsuleWidth - 1.0) * scaleProgress : 1.0;
    double sy = 1.0 - (1.0 - DKFeedCompactHeightRatio) * scaleProgress;
    int hasCamera = cameraDiameter > 0.0;
    double camera = hasCamera ? cameraDiameter : 0.0;
    double usedGap = hasCamera ? gap : 0.0;
    double dynamicGap = hasCamera ? usedGap * sy : 0.0;
    double groupCenterX = capsuleX + (capsuleWidth + usedGap + camera) * 0.5;
    double left = groupCenterX - (capsuleWidth * sx + dynamicGap + camera * sy) * 0.5;
    double clampedScale = fmax(-0.18, fmin(1.18, scaleProgress));
    double verticalDrop = 2.4 * clampedScale * (baseScale > 0.0 ? baseScale : 1.0);

    shape.width = capsuleWidth * sx;
    shape.height = capsuleHeight * sy;
    shape.centerX = left + shape.width * 0.5;
    shape.centerY = capsuleY + capsuleHeight * 0.5 + verticalDrop;
    shape.cameraScale = sy;
    shape.cameraX = hasCamera ? (left + shape.width + dynamicGap + camera * sy * 0.5) : shape.centerX;
    shape.cameraY = cameraMidY + verticalDrop;
    shape.glyphScale = fmax(0.65, fmin(1.15, sy));
    shape.captionAmount = DKFeedCaptionAlpha(scaleProgress);
    shape.contentAlpha = 1.0;
    shape.surfaceAlpha = 1.0;
    shape.whiteAmount = 0.0;
    return shape;
}

static inline int DKFeedAllowsHit(double feedProgress, int siriai, int controlsHidden,
                                  double pointX, double pointY,
                                  double capX, double capY, double capW, double capH,
                                  int hasCamera, double camX, double camY, double camW, double camH) {
    if (feedProgress <= 0.005) return 1;
    if (siriai && controlsHidden) return 0;
    int inCapsule = pointX >= capX - 8.0 && pointX <= capX + capW + 8.0
                 && pointY >= capY - 10.0 && pointY <= capY + capH + 10.0;
    if (inCapsule) return 1;
    if (hasCamera) {
        return pointX >= camX - 6.0 && pointX <= camX + camW + 6.0
            && pointY >= camY - 8.0 && pointY <= camY + camH + 8.0;
    }
    return 0;
}

static inline int DKFeedScrollGeometryEligible(double winW, double winH,
                                               double scrollMinX, double scrollW, double scrollH,
                                               double boundsW, double boundsH,
                                               double contentW, double contentH,
                                               double insetTop, double insetBottom,
                                               int alwaysBounceVertical,
                                               double barMinX, double barW) {
    if (winW <= 0.0 || winH <= 0.0) return 0;
    if (scrollW < winW * 0.78 || scrollH < winH * 0.38) return 0;
    double scrollMidX = scrollMinX + scrollW * 0.5;
    if (fabs(scrollMidX - winW * 0.5) > winW * 0.25) return 0;
    if (barMinX < -8.0 || barMinX + barW > winW + 8.0) return 0;
    int isHorizontalPager = (contentW > boundsW + 20.0) && (contentH <= boundsH + 2.0);
    if (isHorizontalPager) return 0;
    int canScrollV = (contentH + insetTop + insetBottom > boundsH + 8.0) || alwaysBounceVertical;
    return canScrollV ? 1 : 0;
}

typedef enum {
    DKFeedAdvanceKeepRunning = 0,
    DKFeedAdvancePauseLink = 1,
    DKFeedAdvanceFinished = 2,
} DKFeedAdvanceResult;

typedef struct {
    int siriai;
    int compact;
    int following;
    int siriaiHidesLine;
    int siriaiFadingLine;
    uint64_t siriaiFadeGeneration;
    double progress;               // 0.0..1.0 geometry progress
    double siriaiMaterialProgress; // 1.0..DKSiriaiHiddenProgress material progress
    double dragTarget;             // 0.0..1.0 target while following
    double lastFrame;
    double dragVelocity;
    double overtravel;
    int cancelReturn;
    double releaseSpeed;
} DKFeedSpringState;

static inline void DKFeedSpringInit(DKFeedSpringState *s) {
    s->siriai = 0;
    s->compact = 0;
    s->following = 0;
    s->siriaiHidesLine = 0;
    s->siriaiFadingLine = 0;
    s->siriaiFadeGeneration = 0;
    s->progress = 0.0;
    s->siriaiMaterialProgress = 1.0;
    s->dragTarget = 0.0;
    s->lastFrame = 0.0;
    s->dragVelocity = 0.0;
    s->overtravel = 0.0;
    s->cancelReturn = 0;
    s->releaseSpeed = 420.0;
}

static inline double DKFeedSpringRestTarget(const DKFeedSpringState *s, int compact) {
    if (!compact) return 0.0;
    if (!s->siriai) return 1.0;
    return s->siriaiFadingLine ? DKSiriaiHiddenProgress : DKSiriaiWhiteProgress;
}

static inline double DKFeedSpringDisplayedProgress(const DKFeedSpringState *s) {
    return fmin(1.0, fmax(0.0, s->progress)) + s->overtravel;
}

static inline double DKFeedSpringCurrentShown(const DKFeedSpringState *s) {
    return fmin(1.0, fmax(0.0, DKFeedSpringDisplayedProgress(s)));
}

static inline void DKFeedSpringFinish(DKFeedSpringState *s, double *outApplyProgress, int *outScheduleFade) {
    s->lastFrame = 0.0;
    s->dragVelocity = 0.0;
    s->overtravel = 0.0;
    s->progress = s->compact ? 1.0 : 0.0;
    s->siriaiMaterialProgress = (s->siriai && s->compact) ? DKFeedSpringRestTarget(s, 1) : 1.0;
    if (outApplyProgress) *outApplyProgress = s->progress;
    if (outScheduleFade) {
        *outScheduleFade = (s->siriai && s->siriaiHidesLine && s->compact && !s->siriaiFadingLine) ? 1 : 0;
    }
}

static inline int DKFeedSpringBeginDrag(DKFeedSpringState *s, int displayLinkRunningUnpaused) {
    double restGoal = s->compact ? 1.0 : 0.0;
    int active = (displayLinkRunningUnpaused
                  && (fabs(s->progress - restGoal) > 1e-4
                      || fabs(s->overtravel) > 1e-4
                      || fabs(s->dragVelocity) > 1e-4)) ? 1 : 0;
    s->siriaiFadingLine = 0;
    s->siriaiFadeGeneration++;
    s->following = 1;
    s->cancelReturn = 0;
    // 接手正在运行的弹簧时保留当前目标与实时速度，避免触屏瞬间卡顿冻结。
    s->dragTarget = restGoal;
    return active;
}

static inline int DKFeedSpringUpdateDragTarget(DKFeedSpringState *s, double target) {
    if (!s->following) return 0;
    double clamped = isfinite(target) ? fmin(1.0, fmax(0.0, target)) : 0.0;
    double shown = DKFeedSpringDisplayedProgress(s);
    s->dragTarget = clamped;
    if (clamped < 1.0 && s->siriai) {
        s->siriaiFadingLine = 0;
        s->siriaiFadeGeneration++;
    }
    int needsMotion = (shown != clamped)
                   || (fabs(s->dragVelocity) > 0.0)
                   || (s->siriai && clamped < 1.0 && s->siriaiMaterialProgress > 1.0);
    return needsMotion ? 1 : 0;
}

static inline void DKFeedSpringSetCompact(DKFeedSpringState *s, int compact, int animated,
                                          int displayLinkRunningUnpaused, int canAnimate,
                                          double *outApplyProgress, int *outFinishedImmediately,
                                          int *outStartLink, int *outScheduleFade) {
    if (outFinishedImmediately) *outFinishedImmediately = 0;
    if (outStartLink) *outStartLink = 0;
    if (outScheduleFade) *outScheduleFade = 0;
    compact = compact ? 1 : 0;
    int wasFollowing = s->following;
    if (wasFollowing || !compact) {
        s->siriaiFadingLine = (compact && s->siriai && s->siriaiHidesLine && s->progress >= 0.99
                               && s->siriaiMaterialProgress > DKSiriaiWhiteProgress) ? 1 : 0;
        s->siriaiFadeGeneration++;
    }
    double expectedMat = (s->siriai && compact) ? DKFeedSpringRestTarget(s, 1) : 1.0;
    double goal = compact ? 1.0 : 0.0;
    if (s->compact == compact && !wasFollowing && animated
        && (displayLinkRunningUnpaused
            || (s->progress == goal && s->overtravel == 0.0 && fabs(s->siriaiMaterialProgress - expectedMat) <= 1e-5))) {
        return;
    }
    if (!wasFollowing) {
        // 非拖拽结束触发（例如点击紧凑底栏立即展开）使用柔顺灵动参数。
        s->cancelReturn = 0;
        s->releaseSpeed = 520.0;
    }
    s->compact = compact;
    s->following = 0;

    if (!animated || !canAnimate
        || (s->progress == goal && s->overtravel == 0.0 && fabs(s->dragVelocity) == 0.0
            && fabs(s->siriaiMaterialProgress - expectedMat) <= 1e-5)) {
        DKFeedSpringFinish(s, outApplyProgress, outScheduleFade);
        if (outFinishedImmediately) *outFinishedImmediately = 1;
        return;
    }
    if (outStartLink) *outStartLink = 1;
}

static inline void DKFeedSpringEndDrag(DKFeedSpringState *s, int compact, double velocityY, int cancelReturn,
                                       int displayLinkRunningUnpaused, int canAnimate, int reduceMotion,
                                       double *outApplyProgress, int *outFinishedImmediately,
                                       int *outStartLink, int *outScheduleFade) {
    if (!s->following) return;
    compact = compact ? 1 : 0;
    s->cancelReturn = cancelReturn ? 1 : 0;
    s->releaseSpeed = isfinite(velocityY) ? fabs(velocityY) : 0.0;
    double goal = compact ? 1.0 : 0.0;
    if (!s->cancelReturn && velocityY != 0.0 && !reduceMotion) {
        DKFeedApplySwipeImpulse(DKFeedSpringDisplayedProgress(s), goal, &s->dragVelocity, velocityY);
    }
    DKFeedSpringSetCompact(s, compact, 1, displayLinkRunningUnpaused, canAnimate && !reduceMotion,
                           outApplyProgress, outFinishedImmediately, outStartLink, outScheduleFade);
}

static inline int DKFeedSpringReconcileIdle(DKFeedSpringState *s, int hasActivePan,
                                            double *outApplyProgress, int *outScheduleFade) {
    s->lastFrame = 0.0;
    if (hasActivePan || !s->following) return 0;
    int finished = 0;
    DKFeedSpringSetCompact(s, s->compact, 0, 0, 0, outApplyProgress, &finished, NULL, outScheduleFade);
    return finished;
}

static inline void DKFeedSpringUpdateHideLine(DKFeedSpringState *s, int hideLine, int displayLinkActive,
                                              int *outStartLink, int *outScheduleFade) {
    if (outStartLink) *outStartLink = 0;
    if (outScheduleFade) *outScheduleFade = 0;
    hideLine = hideLine ? 1 : 0;
    if (hideLine != s->siriaiHidesLine) {
        int wasFading = s->siriaiFadingLine || s->siriaiMaterialProgress > DKSiriaiWhiteProgress;
        s->siriaiHidesLine = hideLine;
        s->siriaiFadingLine = 0;
        s->siriaiFadeGeneration++;
        if (wasFading && !hideLine && !s->following && s->compact) {
            if (outStartLink) *outStartLink = 1;
        }
        if (!s->following && !displayLinkActive && (!outStartLink || !*outStartLink) && s->compact && hideLine) {
            if (outScheduleFade) *outScheduleFade = 1;
        }
    }
    if (!s->following && !displayLinkActive && (!outStartLink || !*outStartLink)) {
        s->progress = s->compact ? 1.0 : 0.0;
        if (s->siriai) s->siriaiMaterialProgress = s->compact ? DKFeedSpringRestTarget(s, 1) : 1.0;
    }
}

static inline int DKFeedSpringTriggerSiriaiFade(DKFeedSpringState *s, uint64_t ticket) {
    if (ticket != s->siriaiFadeGeneration || s->following || !s->siriai || !s->siriaiHidesLine || !s->compact) {
        return 0;
    }
    s->siriaiFadingLine = 1;
    return 1;
}

static inline DKFeedAdvanceResult DKFeedSpringAdvance(DKFeedSpringState *s,
                                                      double timestamp,
                                                      double targetTimestamp,
                                                      int reduceMotion,
                                                      double *outApplyProgress,
                                                      int *outShouldApply,
                                                      int *outScheduleFade) {
    if (outShouldApply) *outShouldApply = 0;
    if (outScheduleFade) *outScheduleFade = 0;
    double now = (isfinite(targetTimestamp) && targetTimestamp > 0.0) ? targetTimestamp : timestamp;
    double last = s->lastFrame > 0.0 ? s->lastFrame : timestamp;
    double rawDt = (isfinite(now) && isfinite(last)) ? (now - last) : 0.0;
    double dt = (s->lastFrame <= 0.0 && rawDt <= 1e-4)
        ? (1.0 / 120.0)
        : fmin(1.0 / 30.0, fmax(0.0, rawDt));
    s->lastFrame = isfinite(now) ? now : 0.0;

    int siriai = s->siriai ? 1 : 0;
    double goal = s->following ? s->dragTarget : (s->compact ? 1.0 : 0.0);
    double shown = DKFeedSpringDisplayedProgress(s);
    double prevGeometry = s->progress;

    if (reduceMotion) {
        shown = goal;
        s->dragVelocity = 0.0;
    } else if (shown != goal || fabs(s->dragVelocity) > 0.0) {
        DKFeedSpringConfig cfg = DKFeedResolveSpringConfig(s->following ? 1 : 0,
            s->cancelReturn ? 1 : 0, s->releaseSpeed, siriai);
        shown = DKFeedSpringStepConfigured(shown, goal, &s->dragVelocity, dt, cfg);
    }

    double geometry = fmin(1.0, fmax(0.0, shown));
    s->progress = geometry;
    s->overtravel = shown - geometry;

    double expectedMaterial = 1.0;
    if (siriai) {
        if (!isfinite(s->siriaiMaterialProgress) || s->siriaiMaterialProgress < 1.0) {
            s->siriaiMaterialProgress = 1.0;
        }
        if (goal >= 0.999 && geometry >= 0.985) {
            expectedMaterial = s->siriaiFadingLine ? DKSiriaiHiddenProgress : DKSiriaiWhiteProgress;
            if (reduceMotion) {
                s->siriaiMaterialProgress = expectedMaterial;
            } else if (s->siriaiMaterialProgress != expectedMaterial) {
                int inFadeBand = expectedMaterial > DKSiriaiWhiteProgress || s->siriaiMaterialProgress > DKSiriaiWhiteProgress;
                double rate = inFadeBand
                    ? ((DKSiriaiHiddenProgress - DKSiriaiWhiteProgress) / DKSiriaiFadeDuration)
                    : ((DKSiriaiWhiteProgress - 1.0) / DKSiriaiWhiteningDuration);
                double diff = expectedMaterial - s->siriaiMaterialProgress;
                double step = rate * dt;
                s->siriaiMaterialProgress = fabs(diff) <= step ? expectedMaterial
                    : (s->siriaiMaterialProgress + copysign(step, diff));
            }
        } else {
            expectedMaterial = 1.0;
            if (s->siriaiMaterialProgress > 1.0) {
                s->siriaiMaterialProgress = geometry < 0.86 ? 1.0
                    : DKSiriaiMaterialAfterTravel(s->siriaiMaterialProgress, prevGeometry, geometry);
            }
        }
    } else {
        s->siriaiMaterialProgress = 1.0;
    }

    if (outApplyProgress) *outApplyProgress = geometry;
    if (outShouldApply) *outShouldApply = 1;

    int springSettled = (shown == goal && s->dragVelocity == 0.0);
    int matSettled = !siriai || fabs(s->siriaiMaterialProgress - expectedMaterial) <= 1e-5;
    if (!springSettled || !matSettled) {
        return DKFeedAdvanceKeepRunning;
    }

    if (s->following) {
        s->lastFrame = 0.0;
        return DKFeedAdvancePauseLink;
    }
    DKFeedSpringFinish(s, outApplyProgress, outScheduleFade);
    return DKFeedAdvanceFinished;
}

#endif /* HGSiriaiDockMotion_h */
