#include "DisplayGlitch.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace {
static inline uint32_t fastRand() {
    return esp_random();
}
} // namespace

DisplayGlitch::DisplayGlitch() {
    init();
}

void DisplayGlitch::init() {
    debug_mode = DISPLAY_GLITCH_DEBUG;
    reset();
}

void DisplayGlitch::reset() {
    for (int i = 0; i < MAX_GLITCH_EVENTS; ++i) {
        events[i].active = false;
        events[i].phase = GLITCH_IDLE;
    }
    cumulative_intensity = 0.0f;
}

const char* DisplayGlitch::getEdgeName(ImpactSurface edge) const {
    switch (edge) {
        case LEFT_EDGE:     return "LEFT";
        case RIGHT_EDGE:    return "RIGHT";
        case TOP_EDGE:      return "TOP";
        case BOTTOM_EDGE:   return "BOTTOM";
        case FRONT_SURFACE: return "FRONT";
        default:            return "NONE";
    }
}

void DisplayGlitch::trigger(const ImpactEvent &ev) {
    if (!ev.active) return;
    // 正面轻度撞击不触发花屏，阈值由 config.h 控制
    if (ev.surface == FRONT_SURFACE && ev.impulse < GLITCH_FRONT_IMPULSE_MIN) return;
    triggerEdge(ev.surface, (int16_t)ev.contact_x, (int16_t)ev.contact_y, ev.impulse);
}

void DisplayGlitch::triggerEdge(ImpactSurface edge, int16_t x, int16_t y, float impulse) {
    float strength = std::max(0.35f, std::min(2.0f, impulse));

    // 查找空闲槽位；若已满则覆盖剩余时间最短的事件
    int slot = -1;
    float min_rem = 999.0f;
    for (int i = 0; i < MAX_GLITCH_EVENTS; ++i) {
        if (!events[i].active) {
            slot = i;
            break;
        }
        float rem = events[i].duration - events[i].elapsed;
        if (rem < min_rem) {
            min_rem = rem;
            slot = i;
        }
    }
    if (slot < 0) slot = 0;

    GlitchEvent &ev = events[slot];
    ev.active = true;
    ev.edge = edge;
    ev.phase = GLITCH_TRIGGERED;
    ev.intensity = strength;
    ev.elapsed = 0.0f;
    // 连续碰撞时略微延长恢复时间
    ev.duration = config.base_duration * (0.75f + 0.35f * strength) + cumulative_intensity * 0.08f;
    ev.impact_x = std::max((int16_t)0, std::min((int16_t)(SCREEN_W - 1), x));
    ev.impact_y = std::max((int16_t)0, std::min((int16_t)(SCREEN_H - 1), y));
    ev.max_displacement = (int16_t)std::min((float)config.max_shift_px, 4.0f + strength * 7.5f);

    cumulative_intensity = std::min(2.5f, cumulative_intensity + strength * 0.55f);
}

void DisplayGlitch::update(float dt) {
    cumulative_intensity = std::max(0.0f, cumulative_intensity - dt * 1.15f);

    for (int i = 0; i < MAX_GLITCH_EVENTS; ++i) {
        GlitchEvent &ev = events[i];
        if (!ev.active) continue;

        ev.elapsed += dt;
        float t = ev.elapsed / ev.duration;
        if (t >= 1.0f) {
            ev.active = false;
            ev.phase = GLITCH_IDLE;
        } else if (t < 0.12f) {
            ev.phase = GLITCH_TRIGGERED;
        } else if (t < 0.35f) {
            ev.phase = GLITCH_PROPAGATING;
        } else if (t < 0.55f) {
            ev.phase = GLITCH_PEAK;
        } else {
            ev.phase = GLITCH_RECOVERING;
        }
    }
}

float DisplayGlitch::calculatePropagation(const GlitchEvent &ev, int16_t y) const {
    float t = ev.elapsed / ev.duration;
    // 生命周期包络：快速上升，缓慢恢复
    float env = (t < 0.3f) ? (t / 0.3f) : (1.0f - (t - 0.3f) / 0.7f);
    env = std::max(0.0f, std::min(1.0f, env));

    if (ev.edge == TOP_EDGE) {
        float reach = t * (float)SCREEN_H * 1.4f;
        if ((float)y > reach) return 0.0f;
        return env * std::max(0.15f, 1.0f - (float)y / (float)SCREEN_H);
    } else if (ev.edge == BOTTOM_EDGE) {
        float dist_from_bottom = (float)(SCREEN_H - 1 - y);
        float reach = t * (float)SCREEN_H * 1.4f;
        if (dist_from_bottom > reach) return 0.0f;
        return env * std::max(0.15f, 1.0f - dist_from_bottom / (float)SCREEN_H);
    } else {
        // LEFT / RIGHT / FRONT：以撞击 Y 为中心向两端衰减
        float dy = std::abs((float)(y - ev.impact_y));
        float span = 28.0f + ev.intensity * 45.0f;
        if (dy > span) return 0.0f;
        return env * (1.0f - dy / span);
    }
}

int DisplayGlitch::getActiveCount() const {
    int c = 0;
    for (int i = 0; i < MAX_GLITCH_EVENTS; ++i) {
        if (events[i].active) c++;
    }
    return c;
}

void DisplayGlitch::apply(M5Canvas &canvas) const {
    int active_cnt = getActiveCount();
    if (active_cnt == 0 && !debug_mode) return;

    uint16_t *buf = (uint16_t *)canvas.getBuffer();
    if (!buf) return;

    // 480 字节行缓冲，用于原地水平条带错位与 RGB565 通道分离
    uint16_t line_buf[SCREEN_W];

    for (int e = 0; e < MAX_GLITCH_EVENTS; ++e) {
        const GlitchEvent &ev = events[e];
        if (!ev.active) continue;

        float t = ev.elapsed / ev.duration;
        float env = (t < 0.25f) ? (t / 0.25f) : (1.0f - (t - 0.25f) / 0.75f);
        env = std::max(0.0f, std::min(1.0f, env));

        // 1. Horizontal Tearing + Scanline Interference + RGB Separation
        for (int16_t y = 0; y < SCREEN_H; ++y) {
            float prop = calculatePropagation(ev, y);
            if (prop <= 0.05f) continue;

            uint16_t *row = buf + y * SCREEN_W;
            uint32_t rnd = fastRand();

            // 扫描线亮暗条纹（隔行轻微调制）
            if ((y & 1) == 0 && (rnd & 3) == 0) {
                for (int x = 0; x < SCREEN_W; ++x) {
                    uint16_t px = row[x];
                    // RGB565 降亮约 25%
                    row[x] = (px >> 1) & 0x7BEF;
                }
            }

            // 水平条带错位（按条带概率触发）
            if ((rnd % 100) < (uint32_t)(28.0f * prop * ev.intensity)) {
                int shift = (int)((int)(rnd % (uint32_t)(ev.max_displacement * 2 + 1)) - ev.max_displacement);
                if (ev.edge == LEFT_EDGE) shift = std::abs(shift);
                else if (ev.edge == RIGHT_EDGE) shift = -std::abs(shift);

                if (shift != 0) {
                    std::memcpy(line_buf, row, SCREEN_W * sizeof(uint16_t));
                    for (int x = 0; x < SCREEN_W; ++x) {
                        int sx = x - shift;
                        if (sx < 0) sx = 0;
                        if (sx >= SCREEN_W) sx = SCREEN_W - 1;
                        row[x] = line_buf[sx];
                    }
                }

                // 局部 RGB565 色彩分离（中等以上碰撞）
                if (ev.intensity >= config.medium_threshold && (rnd & 7) == 0) {
                    int rgb_off = (shift >= 0) ? 2 : -2;
                    std::memcpy(line_buf, row, SCREEN_W * sizeof(uint16_t));
                    for (int x = 2; x < SCREEN_W - 2; ++x) {
                        uint16_t r_px = line_buf[x - rgb_off] & 0xF800; // R
                        uint16_t g_px = line_buf[x]           & 0x07E0; // G
                        uint16_t b_px = line_buf[x + rgb_off] & 0x001F; // B
                        row[x] = r_px | g_px | b_px;
                    }
                }
            }
        }

        // 2. Pixel Corruption（局部水平拉伸异常像素块）
        if (ev.intensity >= config.mild_threshold) {
            int block_count = (int)(3 + ev.intensity * 5.0f * env);
            for (int b = 0; b < block_count; ++b) {
                uint32_t r = fastRand();
                int16_t bx = ev.impact_x + (int16_t)((int)(r % 64) - 32);
                int16_t by = ev.impact_y + (int16_t)((int)((r >> 8) % 48) - 24);
                int16_t bw = 4 + (int16_t)((r >> 16) % 14);
                int16_t bh = 1 + (int16_t)((r >> 20) % 3);

                if (bx < 0) bx = 0;
                if (by < 0) by = 0;
                if (bx + bw >= SCREEN_W) bw = SCREEN_W - 1 - bx;
                if (by + bh >= SCREEN_H) bh = SCREEN_H - 1 - by;
                if (bw <= 0 || bh <= 0) continue;

                static const uint16_t glitch_colors[4] = {
                    0xF800, // 红
                    0x001F, // 蓝
                    0x07FF, // 青
                    0xF81F  // 紫
                };
                uint16_t col = glitch_colors[(r >> 24) & 3];
                canvas.fillRect(bx, by, bw, bh, col);
            }
        }
    }

    if (debug_mode) {
        canvas.setTextColor(TFT_MAGENTA, TFT_BLACK);
        canvas.setTextSize(1);
        canvas.setCursor(4, 34);
        const char *edge_str = (active_cnt > 0) ? getEdgeName(events[0].edge) : "IDLE";
        canvas.printf("GLT:%s ACT:%d CUM:%.2f", edge_str, active_cnt, cumulative_intensity);
    }
}
