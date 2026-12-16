#include "CrackSystem.h"
#include <cmath>
#include <algorithm>

namespace {
struct BranchTask {
    float x;
    float y;
    float angle;
    float energy;
    uint8_t layer;
    float appear_t;
};

static inline float randRange(float lo, float hi) {
    float r = (float)(esp_random() & 0xFFFF) / 65535.0f;
    return lo + r * (hi - lo);
}

static inline int16_t clampX(float x) {
    if (x < 0.0f) return 0;
    if (x >= (float)SCREEN_W) return (int16_t)(SCREEN_W - 1);
    return (int16_t)std::lround(x);
}

static inline int16_t clampY(float y) {
    if (y < 0.0f) return 0;
    if (y >= (float)SCREEN_H) return (int16_t)(SCREEN_H - 1);
    return (int16_t)std::lround(y);
}
} // namespace

CrackSystem::CrackSystem() {
    init();
}

void CrackSystem::init() {
    debug_mode = CRACK_DEBUG;
    reset();
}

void CrackSystem::reset() {
    segment_count = 0;
    network_count = 0;
    total_damage = 0.0f;
}

bool CrackSystem::isNearExistingSegment(int16_t x0, int16_t y0, int16_t x1, int16_t y1, float min_dist) const {
    float mx = 0.5f * (float)(x0 + x1);
    float my = 0.5f * (float)(y0 + y1);
    float min_d2 = min_dist * min_dist;
    for (uint16_t i = 0; i < segment_count; ++i) {
        float ex = 0.5f * (float)(segments[i].start.x + segments[i].end.x);
        float ey = 0.5f * (float)(segments[i].start.y + segments[i].end.y);
        float dx = mx - ex;
        float dy = my - ey;
        if (dx * dx + dy * dy < min_d2) {
            return true;
        }
    }
    return false;
}

bool CrackSystem::addSegment(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                             uint8_t width, uint8_t layer, uint8_t intensity,
                             uint8_t net_id, float appear_t) {
    if (segment_count >= MAX_CRACK_SEGMENTS) return false;
    if (x0 == x1 && y0 == y1) return false;

    // 接近容量上限时，优先保留主裂纹，限制次级/三级分支
    if (segment_count > (MAX_CRACK_SEGMENTS * 85) / 100 && layer >= 2) {
        return false;
    }

    CrackSegment &seg = segments[segment_count++];
    seg.start.x = x0;
    seg.start.y = y0;
    seg.end.x = x1;
    seg.end.y = y1;
    seg.width = width;
    seg.layer = layer;
    seg.intensity = intensity;
    seg.network_id = net_id;
    seg.appear_t = std::max(0.0f, std::min(1.0f, appear_t));
    return true;
}

void CrackSystem::tryConnectNearbyNetworks(int16_t ox, int16_t oy, uint8_t net_id, float energy) {
    if (segment_count >= MAX_CRACK_SEGMENTS - 4) return;

    // 寻找距离当前撞击点 18~65 像素内的旧裂纹端点进行有限连接
    int connections = 0;
    for (uint16_t i = 0; i < segment_count && connections < 2; i += 3) {
        if (segments[i].network_id == net_id) continue;
        float dx = (float)(segments[i].end.x - ox);
        float dy = (float)(segments[i].end.y - oy);
        float d2 = dx * dx + dy * dy;
        if (d2 > 18.0f * 18.0f && d2 < 65.0f * 65.0f) {
            if (!isNearExistingSegment(ox, oy, segments[i].end.x, segments[i].end.y, 6.0f)) {
                addSegment(ox, oy, segments[i].end.x, segments[i].end.y,
                           1, 2, (uint8_t)std::min(210.0f, 130.0f + energy * 40.0f),
                           net_id, 0.65f);
                connections++;
            }
        }
    }
}

void CrackSystem::onImpact(const ImpactEvent &ev) {
    if (!ev.active) return;

    int16_t ox = clampX(ev.contact_x);
    int16_t oy = clampY(ev.contact_y);
    float energy = std::max(0.4f, std::min(2.0f, ev.impulse));

    // 若网络数组已满，复用最旧网络槽位或直接附加到最后一个网络
    uint8_t net_id = 0;
    if (network_count < MAX_CRACK_NETWORKS) {
        net_id = network_count++;
    } else {
        net_id = MAX_CRACK_NETWORKS - 1;
    }

    CrackNetwork &net = networks[net_id];
    net.origin.x = ox;
    net.origin.y = oy;
    net.energy = energy;
    net.first_segment = segment_count;
    net.segment_count = 0;
    net.anim_progress = 0.0f;
    net.anim_duration = std::max(0.10f, 0.24f - energy * 0.05f);

    // 1. 撞击中心：少量短小放射裂纹与微弧（避免形成白色圆点）
    int center_rays = 3 + (int)(energy * 2.0f);
    for (int i = 0; i < center_rays; ++i) {
        float ang = randRange(0.0f, 6.28318f);
        float len = randRange(4.0f, 8.0f + energy * 3.0f);
        int16_t ex = clampX((float)ox + std::cos(ang) * len);
        int16_t ey = clampY((float)oy + std::sin(ang) * len);
        if (addSegment(ox, oy, ex, ey, 1, 0, 210, net_id, 0.05f)) {
            net.segment_count++;
        }
    }

    // 2. 使用固定容量迭代队列生成主裂纹 (Layer 1) 与次级/三级分支 (Layer 2/3)
    static constexpr int MAX_QUEUE = 48;
    BranchTask queue[MAX_QUEUE];
    int q_head = 0;
    int q_tail = 0;

    int main_rays = 4 + (int)(energy * 2.5f);
    float base_ang = std::atan2(ev.dir_y, ev.dir_x);
    for (int i = 0; i < main_rays && q_tail < MAX_QUEUE; ++i) {
        float sector = (6.28318f / (float)main_rays) * (float)i;
        float jitter = randRange(-0.38f, 0.38f);
        queue[q_tail++] = BranchTask{
            (float)ox, (float)oy,
            base_ang + sector + jitter,
            energy * randRange(0.75f, 1.15f),
            1,
            0.12f
        };
    }

    while (q_head < q_tail && segment_count < MAX_CRACK_SEGMENTS) {
        BranchTask task = queue[q_head++];
        float cx = task.x;
        float cy = task.y;
        float ang = task.angle;
        float e = task.energy;
        float t_app = task.appear_t;

        int max_steps = (task.layer == 1) ? 7 : ((task.layer == 2) ? 4 : 2);
        for (int s = 0; s < max_steps && e > 0.15f; ++s) {
            float step_len = (task.layer == 1) ? randRange(7.0f, 13.0f) :
                             ((task.layer == 2) ? randRange(5.0f, 9.0f) : randRange(3.5f, 6.0f));
            ang += randRange(-0.26f, 0.26f);

            float nx = cx + std::cos(ang) * step_len;
            float ny = cy + std::sin(ang) * step_len;

            int16_t ix0 = clampX(cx);
            int16_t iy0 = clampY(cy);
            int16_t ix1 = clampX(nx);
            int16_t iy1 = clampY(ny);

            uint8_t w = (task.layer == 1 && s < 2 && energy > 1.0f) ? 2 : 1;
            uint8_t bright = (task.layer == 1) ? (uint8_t)std::max(130.0f, 225.0f - s * 14.0f) :
                             ((task.layer == 2) ? (uint8_t)std::max(95.0f, 175.0f - s * 18.0f) : 115);

            if (addSegment(ix0, iy0, ix1, iy1, w, task.layer, bright, net_id, t_app)) {
                net.segment_count++;
            }

            // 按概率生成次级/三级分支
            if (task.layer < 3 && q_tail < MAX_QUEUE && s >= 1) {
                float branch_prob = (task.layer == 1) ? (0.32f * energy) : 0.22f;
                if (randRange(0.0f, 1.0f) < branch_prob) {
                    float sign = (randRange(0.0f, 1.0f) < 0.5f) ? 1.0f : -1.0f;
                    queue[q_tail++] = BranchTask{
                        nx, ny,
                        ang + sign * randRange(0.45f, 0.95f),
                        e * 0.62f,
                        (uint8_t)(task.layer + 1),
                        std::min(0.95f, t_app + 0.18f)
                    };
                }
            }

            cx = nx;
            cy = ny;
            e *= 0.80f;
            t_app = std::min(0.95f, t_app + 0.11f);

            // 触及屏幕边界则停止延伸
            if (nx <= 0.0f || nx >= (float)(SCREEN_W - 1) || ny <= 0.0f || ny >= (float)(SCREEN_H - 1)) {
                break;
            }
        }
    }

    // 3. 尝试与附近已有裂纹网络连接
    tryConnectNearbyNetworks(ox, oy, net_id, energy);

    total_damage = std::min(1.0f, total_damage + 0.12f * energy);
}

void CrackSystem::update(float dt) {
    for (uint8_t i = 0; i < network_count; ++i) {
        if (networks[i].anim_progress < 1.0f) {
            networks[i].anim_progress = std::min(1.0f, networks[i].anim_progress + dt / networks[i].anim_duration);
        }
    }
}

void CrackSystem::draw(M5Canvas &canvas) const {
    for (uint16_t i = 0; i < segment_count; ++i) {
        const CrackSegment &seg = segments[i];
        float prog = (seg.network_id < network_count) ? networks[seg.network_id].anim_progress : 1.0f;
        if (prog < seg.appear_t) continue;

        // 偏冷低饱和灰白色玻璃反光
        uint8_t c = seg.intensity;
        uint8_t r = (uint8_t)(c * 0.88f);
        uint8_t g = (uint8_t)(c * 0.94f);
        uint8_t b = c;
        uint16_t color = canvas.color565(r, g, b);

        canvas.drawLine(seg.start.x, seg.start.y, seg.end.x, seg.end.y, color);
        if (seg.width >= 2) {
            canvas.drawLine(seg.start.x + 1, seg.start.y, seg.end.x + 1, seg.end.y, color);
        }
    }

    if (debug_mode) {
        canvas.setTextColor(TFT_CYAN, TFT_BLACK);
        canvas.setTextSize(1);
        canvas.setCursor(4, 24);
        canvas.printf("CRK N:%u S:%u DMG:%.2f", network_count, segment_count, total_damage);
    }
}

float CrackSystem::getDamageAt(float x, float y) const {
    return getLocalCrackDensity(x, y, 32.0f);
}

float CrackSystem::getLocalCrackDensity(float x, float y, float radius) const {
    if (segment_count == 0) return 0.0f;
    float r2 = radius * radius;
    int hits = 0;
    for (uint16_t i = 0; i < segment_count; ++i) {
        float mx = 0.5f * (float)(segments[i].start.x + segments[i].end.x);
        float my = 0.5f * (float)(segments[i].start.y + segments[i].end.y);
        float dx = mx - x;
        float dy = my - y;
        if (dx * dx + dy * dy <= r2) {
            hits++;
        }
    }
    return std::min(1.0f, (float)hits / 18.0f);
}

bool CrackSystem::hasCrackNear(float x, float y, float radius) const {
    float r2 = radius * radius;
    for (uint16_t i = 0; i < segment_count; ++i) {
        float mx = 0.5f * (float)(segments[i].start.x + segments[i].end.x);
        float my = 0.5f * (float)(segments[i].start.y + segments[i].end.y);
        float dx = mx - x;
        float dy = my - y;
        if (dx * dx + dy * dy <= r2) return true;
    }
    return false;
}
