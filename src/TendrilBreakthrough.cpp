#include "TendrilBreakthrough.h"
#include <cmath>
#include <algorithm>

TendrilBreakthrough::TendrilBreakthrough() {
    init();
}

void TendrilBreakthrough::init() {
    debug_mode = TENDRIL_BREAKTHROUGH_DEBUG;
    reset();
}

void TendrilBreakthrough::reset() {
    for (int i = 0; i < MAX_BREAKTHROUGH_TENDRILS; ++i) {
        tendrils[i].active = false;
        tendrils[i].state = TB_IDLE;
        tendrils[i].hole_idx = -1;
    }
    trigger_cooldown = 0.0f;
}

const char* TendrilBreakthrough::getStateName(BreakthroughState st) const {
    switch (st) {
        case TB_IDLE:        return "IDLE";
        case TB_APPROACHING: return "APPROACH";
        case TB_CONTACTING:  return "CONTACT";
        case TB_ENTERING:    return "ENTER";
        case TB_EMERGING:    return "EMERGE";
        case TB_EXTENDING:   return "EXTEND";
        case TB_WITHDRAWING: return "WITHDRAW";
        case TB_RETURNING:   return "RETURN";
        default:             return "NONE";
    }
}

int TendrilBreakthrough::getActiveCount() const {
    int c = 0;
    for (int i = 0; i < MAX_BREAKTHROUGH_TENDRILS; ++i) {
        if (tendrils[i].active) c++;
    }
    return c;
}

void TendrilBreakthrough::update(float dt, const SkeletonSystem &skeleton, const GlassBreach &breach, bool is_agitated) {
    if (trigger_cooldown > 0.0f) {
        trigger_cooldown = std::max(0.0f, trigger_cooldown - dt);
    }

    int best_hole = -1;
    float avg_r = 0.0f;
    bool has_hole = breach.findBestBreachedHole(best_hole, avg_r);

    // 若存在有效破洞且冷却结束，启动第一根触手穿出
    if (has_hole && trigger_cooldown <= 0.0f && getActiveCount() == 0) {
        BreakthroughTendril &tb = tendrils[0];
        tb.active = true;
        tb.state = TB_APPROACHING;
        tb.hole_idx = best_hole;
        tb.state_timer = 0.0f;
        tb.reach_progress = 0.0f;
        tb.wave_phase = 0.0f;
        tb.target_offset_x = 18.0f;
        tb.target_offset_y = 14.0f;
        trigger_cooldown = is_agitated ? 1.5f : 3.2f;
    }

    float cx, cy;
    skeleton.getCenterPos(cx, cy);
    // 从身体侧肩部伸出，避免从眼睛/头部正中长出
    float root_x = cx - 12.0f;
    float root_y = cy + 4.0f;

    for (int i = 0; i < MAX_BREAKTHROUGH_TENDRILS; ++i) {
        BreakthroughTendril &tb = tendrils[i];
        if (!tb.active) continue;

        const GlassHole *hole = breach.getHole(tb.hole_idx);
        if (!hole || hole->stage != BREACH_BREACHED) {
            tb.active = false;
            tb.state = TB_IDLE;
            continue;
        }

        tb.state_timer += dt;
        tb.wave_phase += dt * (is_agitated ? 5.2f : 3.4f);

        switch (tb.state) {
            case TB_APPROACHING:
                tb.reach_progress = std::min(0.25f, tb.state_timer / 0.35f * 0.25f);
                if (tb.state_timer >= 0.35f) { tb.state = TB_CONTACTING; tb.state_timer = 0.0f; }
                break;
            case TB_CONTACTING:
                tb.reach_progress = 0.28f;
                if (tb.state_timer >= 0.18f) { tb.state = TB_ENTERING; tb.state_timer = 0.0f; }
                break;
            case TB_ENTERING:
                tb.reach_progress = 0.28f + std::min(1.0f, tb.state_timer / 0.30f) * 0.24f;
                if (tb.state_timer >= 0.30f) { tb.state = TB_EMERGING; tb.state_timer = 0.0f; }
                break;
            case TB_EMERGING:
                tb.reach_progress = 0.52f + std::min(1.0f, tb.state_timer / 0.35f) * 0.28f;
                if (tb.state_timer >= 0.35f) { tb.state = TB_EXTENDING; tb.state_timer = 0.0f; }
                break;
            case TB_EXTENDING:
                tb.reach_progress = 0.80f + std::min(1.0f, tb.state_timer / 1.10f) * 0.20f;
                if (tb.state_timer >= 1.10f) { tb.state = TB_WITHDRAWING; tb.state_timer = 0.0f; }
                break;
            case TB_WITHDRAWING:
                tb.reach_progress = std::max(0.25f, 1.0f - (tb.state_timer / 0.65f) * 0.75f);
                if (tb.state_timer >= 0.65f) { tb.state = TB_RETURNING; tb.state_timer = 0.0f; }
                break;
            case TB_RETURNING:
                tb.reach_progress = std::max(0.0f, 0.25f - (tb.state_timer / 0.25f) * 0.25f);
                if (tb.state_timer >= 0.25f) {
                    tb.active = false;
                    tb.state = TB_IDLE;
                }
                break;
            default:
                tb.active = false;
                break;
        }

        // 计算各节点坐标与虚拟深度 Z（根部在 Venom，中段穿过洞口 Z=0，末端伸向屏幕前方 Z>0）
        float tip_x = hole->cx + tb.target_offset_x * tb.reach_progress + std::sin(tb.wave_phase) * 9.0f * tb.reach_progress;
        float tip_y = hole->cy + tb.target_offset_y * tb.reach_progress + std::cos(tb.wave_phase * 0.8f) * 7.0f * tb.reach_progress;

        for (int s = 0; s < TENDRIL_SEGMENTS; ++s) {
            float u = (float)s / (float)(TENDRIL_SEGMENTS - 1);
            // 前半段从 Venom 头部连向洞口，后半段从洞口伸向屏幕前方
            float x, y;
            if (u < 0.45f) {
                float k = u / 0.45f;
                x = root_x + (hole->cx - root_x) * k;
                y = root_y + (hole->cy - root_y) * k;
            } else {
                float k = (u - 0.45f) / 0.55f;
                float sway = std::sin(tb.wave_phase - u * 2.5f) * 4.5f * k * tb.reach_progress;
                x = hole->cx + (tip_x - hole->cx) * k + sway;
                y = hole->cy + (tip_y - hole->cy) * k + sway * 0.5f;
            }

            // 虚拟深度：根部 -0.8，穿过洞口处随 reach_progress 越过 0.0，末端最高 +1.25
            float z = -0.8f + (u * 1.45f + tb.reach_progress * 1.25f - 0.65f);
            z = std::max(-1.0f, std::min(1.25f, z));

            tb.nodes[s].x = x;
            tb.nodes[s].y = y;
            tb.nodes[s].z = z;
        }
    }
}

void TendrilBreakthrough::drawSegment(M5Canvas &canvas, float x0, float y0, float z0,
                                      float x1, float y1, float z1, float base_r, bool is_fg) const {
    float scale0 = (z0 > 0.0f) ? std::min(1.65f, 1.0f + z0 * 0.45f) : 1.0f;
    float scale1 = (z1 > 0.0f) ? std::min(1.65f, 1.0f + z1 * 0.45f) : 1.0f;

    // 伪 3D 视差微移
    float px0 = x0 + (z0 > 0.0f ? (x0 - 120.0f) * z0 * 0.06f : 0.0f);
    float py0 = y0 + (z0 > 0.0f ? (y0 - 67.5f) * z0 * 0.06f : 0.0f);
    float px1 = x1 + (z1 > 0.0f ? (x1 - 120.0f) * z1 * 0.06f : 0.0f);
    float py1 = y1 + (z1 > 0.0f ? (y1 - 67.5f) * z1 * 0.06f : 0.0f);

    int thickness = std::max(3, (int)std::lround(base_r * 2.2f * (scale0 + scale1) * 0.5f));

    // 前景部分绘制偏移投影以强化屏幕前方空间感
    if (is_fg) {
        int off_s = (int)(2.0f + std::max(0.0f, z1) * 3.0f);
        uint16_t shadow_col = canvas.color565(12, 14, 18);
        for (int off = -thickness / 2; off <= thickness / 2; ++off) {
            canvas.drawLine((int)px0 + off + off_s, (int)py0 + off_s, (int)px1 + off + off_s, (int)py1 + off_s, shadow_col);
        }
    }

    // 与爬行大手完全一致的纯黑共生体核心色与粗壮绘制方式
    for (int off = -thickness / 2; off <= thickness / 2; ++off) {
        canvas.drawLine((int)px0 + off, (int)py0, (int)px1 + off, (int)py1, COLOR_VENOM_CORE);
        canvas.drawLine((int)px0, (int)py0 + off, (int)px1, (int)py1 + off, COLOR_VENOM_CORE);
    }
}

void TendrilBreakthrough::drawBackground(M5Canvas &canvas) const {
    for (int i = 0; i < MAX_BREAKTHROUGH_TENDRILS; ++i) {
        const BreakthroughTendril &tb = tendrils[i];
        if (!tb.active) continue;

        for (int s = 0; s < TENDRIL_SEGMENTS - 1; ++s) {
            const BreakthroughNode &a = tb.nodes[s];
            const BreakthroughNode &b = tb.nodes[s + 1];
            float base_r = std::max(1.2f, 4.2f - (float)s * 0.38f);

            if (a.z <= 0.0f && b.z <= 0.0f) {
                drawSegment(canvas, a.x, a.y, a.z, b.x, b.y, b.z, base_r, false);
            } else if (a.z <= 0.0f && b.z > 0.0f) {
                // 跨越 Z=0：绘制后景前半段
                float t = (-a.z) / (b.z - a.z);
                float ix = a.x + (b.x - a.x) * t;
                float iy = a.y + (b.y - a.y) * t;
                drawSegment(canvas, a.x, a.y, a.z, ix, iy, 0.0f, base_r, false);
            }
        }
    }
}

void TendrilBreakthrough::drawForeground(M5Canvas &canvas) const {
    for (int i = 0; i < MAX_BREAKTHROUGH_TENDRILS; ++i) {
        const BreakthroughTendril &tb = tendrils[i];
        if (!tb.active) continue;

        for (int s = 0; s < TENDRIL_SEGMENTS - 1; ++s) {
            const BreakthroughNode &a = tb.nodes[s];
            const BreakthroughNode &b = tb.nodes[s + 1];
            float base_r = std::max(1.2f, 4.2f - (float)s * 0.38f);

            if (a.z > 0.0f && b.z > 0.0f) {
                drawSegment(canvas, a.x, a.y, a.z, b.x, b.y, b.z, base_r, true);
            } else if (a.z <= 0.0f && b.z > 0.0f) {
                // 跨越 Z=0：绘制前景后半段
                float t = (-a.z) / (b.z - a.z);
                float ix = a.x + (b.x - a.x) * t;
                float iy = a.y + (b.y - a.y) * t;
                drawSegment(canvas, ix, iy, 0.0f, b.x, b.y, b.z, base_r, true);
            }
        }

        // 在末端绘制与爬行大手完全一致的掌心肉垫与 3 根张开利爪
        const BreakthroughNode &tip = tb.nodes[TENDRIL_SEGMENTS - 1];
        const BreakthroughNode &prev = tb.nodes[TENDRIL_SEGMENTS - 2];
        if (tip.z > 0.0f) {
            float sc = std::min(1.65f, 1.0f + tip.z * 0.45f);
            float tx = tip.x + (tip.x - 120.0f) * tip.z * 0.06f;
            float ty = tip.y + (tip.y - 67.5f) * tip.z * 0.06f;
            float spread = std::min(1.0f, tb.reach_progress * 1.2f);

            int palm_r = (int)std::round((6.0f + spread * 2.5f) * sc);
            canvas.fillCircle((int)tx, (int)ty, palm_r, COLOR_VENOM_CORE);

            float base_ang = std::atan2(tip.y - prev.y, tip.x - prev.x);
            float finger_len = (9.5f + spread * 7.5f) * sc;
            for (int f = -1; f <= 1; ++f) {
                float f_angle = base_ang + (float)f * (0.45f + 0.08f * std::sin(tb.wave_phase));
                float fx = tx + std::cos(f_angle) * finger_len;
                float fy = ty + std::sin(f_angle) * finger_len;
                for (int off = -1; off <= 1; ++off) {
                    canvas.drawLine((int)tx + off, (int)ty, (int)fx + off, (int)fy, COLOR_VENOM_CORE);
                    canvas.drawLine((int)tx, (int)ty + off, (int)fx, (int)fy + off, COLOR_VENOM_CORE);
                }
            }
        }
    }

    if (debug_mode) {
        canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
        canvas.setTextSize(1);
        canvas.setCursor(4, 54);
        const char *st = tendrils[0].active ? getStateName(tendrils[0].state) : "IDLE";
        canvas.printf("TB:%s ACT:%d", st, getActiveCount());
    }
}
