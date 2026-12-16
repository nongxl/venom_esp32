#include "ImpactPhysics.h"
#include "SkeletonSystem.h"
#include "MetaballSystem.h"
#include <cmath>
#include <algorithm>

ImpactPhysics::ImpactPhysics() {
    init();
}

void ImpactPhysics::init() {
    enabled = IMPACT_PHYSICS_ENABLED;
    debug_mode = IMPACT_DEBUG;
    reset();
}

void ImpactPhysics::reset() {
    phase = IMPACT_NONE;
    phase_timer = 0.0f;
    cooldown_timer = 0.0f;
    virtual_z = 1.0f;
    current_compression = 0.0f;
    current_deform_intensity = 0.0f;
    strike_impulse_applied = false;
    rebound_impulse_applied = false;
    contact_event_pending = false;
    current_event.active = false;
    for (int i = 0; i < SKELETON_NODE_COUNT; ++i) {
        node_deforms[i] = ImpactNodeDeform{};
    }
}

const char* ImpactPhysics::getPhaseName() const {
    switch (phase) {
        case IMPACT_NONE:        return "COMPLETE";
        case IMPACT_PREPARE:     return "PREPARE";
        case IMPACT_CHARGING:    return "CHARGING";
        case IMPACT_STRIKE:      return "IMPACT";
        case IMPACT_COMPRESSION: return "COMPRESSION";
        case IMPACT_REBOUND:     return "REBOUND";
        case IMPACT_SETTLE:      return "SETTLE";
        default:                 return "UNKNOWN";
    }
}

float ImpactPhysics::smoothFalloff(float dist, float radius) {
    if (radius <= 0.001f || dist >= radius) return 0.0f;
    float t = 1.0f - (dist / radius);
    // 三次平滑衰减 (3t^2 - 2t^3)，保证节点形变连续无跳变
    return t * t * (3.0f - 2.0f * t);
}

bool ImpactPhysics::trigger(float dir_x, float dir_y, float contact_x, float contact_y, float impulse_strength) {
    if (!canTrigger()) return false;

    float len = std::sqrt(dir_x * dir_x + dir_y * dir_y);
    if (len < 0.001f) {
        dir_x = 0.0f;
        dir_y = -1.0f;
    } else {
        dir_x /= len;
        dir_y /= len;
    }

    current_event.dir_x = dir_x;
    current_event.dir_y = dir_y;
    current_event.contact_x = std::max(12.0f, std::min((float)SCREEN_W - 12.0f, contact_x));
    current_event.contact_y = std::max(12.0f, std::min((float)SCREEN_H - 12.0f, contact_y));
    current_event.impulse = std::max(0.4f, std::min(2.0f, impulse_strength));
    current_event.contact_radius = config.base_contact_radius * (0.85f + 0.30f * current_event.impulse);
    current_event.compression = 0.0f;

    // 判定碰撞表面类型
    if (current_event.contact_x <= 24.0f) current_event.surface = LEFT_EDGE;
    else if (current_event.contact_x >= (float)SCREEN_W - 24.0f) current_event.surface = RIGHT_EDGE;
    else if (current_event.contact_y <= 20.0f) current_event.surface = TOP_EDGE;
    else if (current_event.contact_y >= (float)SCREEN_H - 20.0f) current_event.surface = BOTTOM_EDGE;
    else current_event.surface = FRONT_SURFACE;

    current_event.active = true;

    strike_impulse_applied = false;
    rebound_impulse_applied = false;
    contact_event_pending = false;
    virtual_z = 1.0f;
    enterPhase(IMPACT_PREPARE);
    return true;
}

void ImpactPhysics::enterPhase(ImpactPhase next_phase) {
    phase = next_phase;
    phase_timer = 0.0f;
    if (next_phase == IMPACT_NONE) {
        current_event.active = false;
        current_compression = 0.0f;
        current_deform_intensity = 0.0f;
        virtual_z = 1.0f;
        cooldown_timer = config.cooldown_dur;
        for (int i = 0; i < SKELETON_NODE_COUNT; ++i) {
            node_deforms[i] = ImpactNodeDeform{};
        }
    }
}

const ImpactNodeDeform& ImpactPhysics::getNodeDeform(int idx) const {
    static const ImpactNodeDeform identity;
    if (idx < 0 || idx >= SKELETON_NODE_COUNT) return identity;
    return node_deforms[idx];
}

void ImpactPhysics::update(float dt, SkeletonSystem &skeleton, MetaballSystem *metaballs) {
    if (!enabled) return;

    if (cooldown_timer > 0.0f) {
        cooldown_timer = std::max(0.0f, cooldown_timer - dt);
    }

    if (phase == IMPACT_NONE) return;

    phase_timer += dt;

    // 计算碰撞方向的正交轴（用于横向扩张）
    float perp_x = -current_event.dir_y;
    float perp_y =  current_event.dir_x;
    float abs_dx = std::abs(current_event.dir_x);
    float abs_dy = std::abs(current_event.dir_y);

    switch (phase) {
        case IMPACT_PREPARE: {
            // 短暂聚拢蓄势
            float t = std::min(1.0f, phase_timer / config.prepare_dur);
            current_compression = 0.08f * t;
            current_deform_intensity = 0.15f * t;
            virtual_z = 1.0f - 0.05f * t;
            for (int i = 0; i < SKELETON_NODE_COUNT; ++i) {
                node_deforms[i].scale_x = 1.0f - 0.06f * t;
                node_deforms[i].scale_y = 1.0f - 0.06f * t;
                node_deforms[i].offset_x = 0.0f;
                node_deforms[i].offset_y = 0.0f;
                node_deforms[i].influence = 0.2f * t;
            }
            if (phase_timer >= config.prepare_dur) {
                enterPhase(IMPACT_CHARGING);
            }
            break;
        }

        case IMPACT_CHARGING: {
            // 向反方向轻微退缩蓄力
            float t = std::min(1.0f, phase_timer / config.charge_dur);
            float pull_back = std::sin(t * 3.14159f * 0.5f);
            current_compression = 0.14f * pull_back;
            current_deform_intensity = 0.25f * pull_back;
            virtual_z = 0.95f + 0.15f * pull_back;

            // 轻微向后拉扯，制造蓄力张力
            skeleton.applyImpulse(-current_event.dir_x * 18.0f * dt * current_event.impulse,
                                  -current_event.dir_y * 18.0f * dt * current_event.impulse);

            for (int i = 0; i < SKELETON_NODE_COUNT; ++i) {
                float seg = 1.0f - (float)i * 0.12f;
                node_deforms[i].scale_x = 1.0f - 0.10f * pull_back * seg;
                node_deforms[i].scale_y = 1.0f - 0.10f * pull_back * seg;
                node_deforms[i].influence = 0.35f * pull_back * seg;
            }
            if (phase_timer >= config.charge_dur) {
                enterPhase(IMPACT_STRIKE);
            }
            break;
        }

        case IMPACT_STRIKE: {
            // 猛烈冲向虚拟屏幕
            float t = std::min(1.0f, phase_timer / config.strike_dur);
            virtual_z = std::max(0.0f, 1.10f * (1.0f - t));

            if (!strike_impulse_applied) {
                strike_impulse_applied = true;
                float speed = 155.0f * current_event.impulse;
                speed = std::min(config.max_node_speed, speed);
                // 复用现有 pounce/impulse 机制，前端节点先受冲击，后端通过弹簧惯性跟随
                skeleton.triggerPounce(current_event.dir_x, current_event.dir_y, speed);
            }

            // 冲刺拉伸感
            float stretch = 0.22f * std::sin(t * 3.14159f);
            current_compression = 0.0f;
            current_deform_intensity = 0.45f;
            for (int i = 0; i < SKELETON_NODE_COUNT; ++i) {
                float dir_stretch = 1.0f + stretch;
                float lat_narrow  = 1.0f / std::sqrt(dir_stretch);
                node_deforms[i].scale_x = dir_stretch * abs_dx + lat_narrow * abs_dy;
                node_deforms[i].scale_y = dir_stretch * abs_dy + lat_narrow * abs_dx;
                node_deforms[i].influence = 0.5f;
            }

            if (phase_timer >= config.strike_dur) {
                virtual_z = 0.0f;
                // 接触瞬间将碰撞点同步为毒液头部实际位置，确保裂纹与破洞精准出现在撞击点
                float hx, hy;
                skeleton.getHeadPos(hx, hy);
                current_event.contact_x = std::max(12.0f, std::min((float)SCREEN_W - 12.0f, hx));
                current_event.contact_y = std::max(12.0f, std::min((float)SCREEN_H - 12.0f, hy));
                contact_event_pending = true;
                if (metaballs) {
                    metaballs->triggerJoltSpurt(skeleton, 0.9f * current_event.impulse);
                }
                enterPhase(IMPACT_COMPRESSION);
            }
            break;
        }

        case IMPACT_COMPRESSION: {
            // 接触瞬间：局部压缩 + 横向扩张 + 后端惯性波
            float t = std::min(1.0f, phase_timer / config.compress_dur);
            // 快速达到峰值后略微维持
            float env = std::sin(std::min(1.0f, t * 1.35f) * 3.14159f * 0.5f);
            float peak_comp = config.max_compression * current_event.impulse * env;
            current_compression = peak_comp;
            current_event.compression = peak_comp;
            current_deform_intensity = env;
            virtual_z = 0.0f;

            for (int i = 0; i < SKELETON_NODE_COUNT; ++i) {
                const SkeletonNode &n = skeleton.getNode(i);
                float dx = n.x - current_event.contact_x;
                float dy = n.y - current_event.contact_y;
                float dist = std::sqrt(dx * dx + dy * dy);

                // 基于距离的平滑衰减，绝不整体统一缩放
                float inf = smoothFalloff(dist, current_event.contact_radius);
                // 前端节点先压缩，后端节点延迟惯性跟随
                float wave_delay = std::max(0.0f, std::min(1.0f, (t * 1.4f) - (float)i * 0.08f));
                float local_comp = peak_comp * inf * wave_delay;

                // 沿碰撞方向压缩，垂直方向鼓起（保持液体体积感）
                float dir_scale = std::max(0.52f, 1.0f - local_comp);
                float lat_scale = 1.0f + local_comp * (config.lateral_bulge / config.max_compression) * 0.85f;

                node_deforms[i].scale_x = dir_scale * abs_dx + lat_scale * abs_dy;
                node_deforms[i].scale_y = dir_scale * abs_dy + lat_scale * abs_dx;

                // 接触区域向身体内部微压，两侧微微外推
                float push_in = -local_comp * 5.0f;
                float lat_sign = (dx * perp_x + dy * perp_y) >= 0.0f ? 1.0f : -1.0f;
                float bulge_out = local_comp * 3.5f * lat_sign;
                node_deforms[i].offset_x = current_event.dir_x * push_in + perp_x * bulge_out;
                node_deforms[i].offset_y = current_event.dir_y * push_in + perp_y * bulge_out;
                node_deforms[i].influence = inf;
            }

            if (phase_timer >= config.compress_dur) {
                enterPhase(IMPACT_REBOUND);
            }
            break;
        }

        case IMPACT_REBOUND: {
            // 从屏幕平面反弹，接触区域逐渐恢复
            float t = std::min(1.0f, phase_timer / config.rebound_dur);
            virtual_z = t * 0.85f;

            if (!rebound_impulse_applied) {
                rebound_impulse_applied = true;
                float rebound_spd = 75.0f * current_event.impulse;
                skeleton.applyImpulse(-current_event.dir_x * rebound_spd,
                                      -current_event.dir_y * rebound_spd);
            }

            float recover = 1.0f - t;
            current_compression = config.max_compression * current_event.impulse * recover * 0.6f;
            current_deform_intensity = recover * 0.7f;

            for (int i = 0; i < SKELETON_NODE_COUNT; ++i) {
                const SkeletonNode &n = skeleton.getNode(i);
                float dx = n.x - current_event.contact_x;
                float dy = n.y - current_event.contact_y;
                float dist = std::sqrt(dx * dx + dy * dy);
                float inf = smoothFalloff(dist, current_event.contact_radius) * recover;

                float dir_scale = 1.0f - current_compression * inf;
                float lat_scale = 1.0f + current_compression * inf * 0.75f;
                node_deforms[i].scale_x = dir_scale * abs_dx + lat_scale * abs_dy;
                node_deforms[i].scale_y = dir_scale * abs_dy + lat_scale * abs_dx;
                node_deforms[i].offset_x *= 0.82f;
                node_deforms[i].offset_y *= 0.82f;
                node_deforms[i].influence = inf;
            }

            if (phase_timer >= config.rebound_dur) {
                enterPhase(IMPACT_SETTLE);
            }
            break;
        }

        case IMPACT_SETTLE: {
            // 逐渐衰减的液体震荡
            float t = std::min(1.0f, phase_timer / config.settle_dur);
            float decay = (1.0f - t) * (1.0f - t);
            float osc = std::sin(phase_timer * 24.0f) * decay * 0.14f * current_event.impulse;
            virtual_z = 0.85f + 0.15f * t;
            current_compression = std::abs(osc);
            current_deform_intensity = decay * 0.4f;

            for (int i = 0; i < SKELETON_NODE_COUNT; ++i) {
                float seg_osc = osc * ((i % 2 == 0) ? 1.0f : -0.7f);
                node_deforms[i].scale_x = 1.0f + seg_osc;
                node_deforms[i].scale_y = 1.0f - seg_osc * 0.85f;
                node_deforms[i].offset_x = 0.0f;
                node_deforms[i].offset_y = 0.0f;
                node_deforms[i].influence = decay * 0.3f;
            }

            if (phase_timer >= config.settle_dur) {
                enterPhase(IMPACT_NONE);
            }
            break;
        }

        default:
            enterPhase(IMPACT_NONE);
            break;
    }
}

void ImpactPhysics::drawDebug(M5Canvas &canvas) const {
    if (!debug_mode || !enabled) return;

    // 绘制碰撞点与影响半径
    if (phase != IMPACT_NONE) {
        int cx = (int)current_event.contact_x;
        int cy = (int)current_event.contact_y;
        int r  = (int)current_event.contact_radius;
        canvas.drawCircle(cx, cy, r, TFT_YELLOW);
        canvas.fillCircle(cx, cy, 3, TFT_RED);

        // 绘制撞击方向箭头
        int ax = cx - (int)(current_event.dir_x * 24.0f);
        int ay = cy - (int)(current_event.dir_y * 24.0f);
        canvas.drawLine(ax, ay, cx, cy, TFT_CYAN);
    }

    // 左上角显示紧凑调试信息
    canvas.setTextColor(TFT_GREEN, TFT_BLACK);
    canvas.setTextSize(1);
    canvas.setCursor(4, 4);
    canvas.printf("IMP:%s Z:%.2f", getPhaseName(), virtual_z);
    canvas.setCursor(4, 14);
    canvas.printf("I:%.2f C:%.2f D:%.2f", current_event.impulse, current_compression, current_deform_intensity);
}
