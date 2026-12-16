#include "GlassBreach.h"
#include <cmath>
#include <algorithm>

namespace {
static inline float randF(float lo, float hi) {
    float r = (float)(esp_random() & 0xFFFF) / 65535.0f;
    return lo + r * (hi - lo);
}
} // namespace

GlassBreach::GlassBreach() {
    init();
}

void GlassBreach::init() {
    debug_mode = GLASS_BREACH_DEBUG;
    reset();
}

void GlassBreach::reset() {
    for (int i = 0; i < MAX_GLASS_HOLES; ++i) {
        holes[i].active = false;
        holes[i].stage = BREACH_NONE;
        holes[i].damage_level = 0.0f;
    }
    for (int i = 0; i < MAX_GLASS_SHARDS; ++i) {
        shards[i].active = false;
    }
    last_damage_score = 0.0f;
}

void GlassBreach::spawnShards(float x, float y, float dir_x, float dir_y, int count, float impulse) {
    int spawned = 0;
    for (int i = 0; i < MAX_GLASS_SHARDS && spawned < count; ++i) {
        if (shards[i].active) continue;
        GlassShard &s = shards[i];
        s.active = true;
        s.x = x + randF(-6.0f, 6.0f);
        s.y = y + randF(-6.0f, 6.0f);
        float ang = randF(0.0f, 6.28318f);
        float spd = randF(24.0f, 68.0f) * (0.7f + 0.4f * impulse);
        s.vx = std::cos(ang) * spd + dir_x * 15.0f;
        s.vy = std::sin(ang) * spd * 0.7f - 18.0f;
        s.angle = randF(0.0f, 6.28318f);
        s.ang_vel = randF(-9.0f, 9.0f);
        s.max_life = randF(0.35f, 0.75f);
        s.life = s.max_life;
        s.size = randF(2.2f, 4.5f);
        spawned++;
    }
}

void GlassBreach::createHole(float x, float y, float impulse) {
    int slot = -1;
    float min_dmg = 999.0f;
    for (int i = 0; i < MAX_GLASS_HOLES; ++i) {
        if (!holes[i].active) {
            slot = i;
            break;
        }
        if (holes[i].damage_level < min_dmg) {
            min_dmg = holes[i].damage_level;
            slot = i;
        }
    }
    if (slot < 0) slot = 0;

    GlassHole &h = holes[slot];
    h.active = true;
    h.cx = std::max(18.0f, std::min((float)SCREEN_W - 18.0f, x));
    h.cy = std::max(16.0f, std::min((float)SCREEN_H - 16.0f, y));
    h.damage_level = 0.55f + impulse * 0.25f;
    h.stage = (h.damage_level >= 0.95f) ? BREACH_BREACHED : BREACH_BREAKING;
    h.anim_timer = 0.0f;

    float base_r = 8.0f + impulse * 4.5f;
    for (int v = 0; v < HOLE_VERTICES; ++v) {
        h.radii[v] = base_r * randF(0.68f, 1.32f);
    }
}

void GlassBreach::expandHole(GlassHole &hole, float hit_x, float hit_y, float dir_x, float dir_y, float impulse) {
    hole.damage_level = std::min(2.5f, hole.damage_level + 0.32f * impulse);
    if (hole.damage_level >= 0.85f) {
        hole.stage = BREACH_BREACHED;
    } else if (hole.damage_level >= 0.45f) {
        hole.stage = BREACH_BREAKING;
    }

    float hit_ang = std::atan2(hit_y - hole.cy, hit_x - hole.cx);
    for (int v = 0; v < HOLE_VERTICES; ++v) {
        float vang = (6.28318f / (float)HOLE_VERTICES) * (float)v;
        float diff = std::cos(vang - hit_ang);
        // 朝向撞击点一侧扩展更明显，形成不对称破洞
        float gain = (diff > 0.0f) ? (1.5f + diff * 3.2f) : 0.6f;
        hole.radii[v] = std::min(38.0f, hole.radii[v] + gain * impulse * randF(0.75f, 1.25f));
    }
}

void GlassBreach::onImpact(const ImpactEvent &ev, const CrackSystem &cracks) {
    if (!ev.active) return;

    float density = cracks.getLocalCrackDensity(ev.contact_x, ev.contact_y, 34.0f);
    float dmg_at  = cracks.getDamageAt(ev.contact_x, ev.contact_y);
    float score   = ev.impulse * 0.45f + density * 0.45f + dmg_at * 0.35f;
    last_damage_score = score;

    // 1. 优先检查附近是否已有破洞（48px 内）
    int nearest_idx = -1;
    float best_d2 = 48.0f * 48.0f;
    for (int i = 0; i < MAX_GLASS_HOLES; ++i) {
        if (!holes[i].active) continue;
        float dx = holes[i].cx - ev.contact_x;
        float dy = holes[i].cy - ev.contact_y;
        float d2 = dx * dx + dy * dy;
        if (d2 < best_d2) {
            best_d2 = d2;
            nearest_idx = i;
        }
    }

    if (nearest_idx >= 0) {
        expandHole(holes[nearest_idx], ev.contact_x, ev.contact_y, ev.dir_x, ev.dir_y, ev.impulse);
        spawnShards(ev.contact_x, ev.contact_y, ev.dir_x, ev.dir_y, 5, ev.impulse);
        return;
    }

    // 2. 损伤评分达到阈值才形成新破洞（阈值由 config.h 控制）
    if (score >= BREACH_DAMAGE_THRESHOLD) {
        createHole(ev.contact_x, ev.contact_y, ev.impulse);
        spawnShards(ev.contact_x, ev.contact_y, ev.dir_x, ev.dir_y, 6, ev.impulse);
    }
}

void GlassBreach::update(float dt) {
    for (int i = 0; i < MAX_GLASS_HOLES; ++i) {
        if (holes[i].active) {
            holes[i].anim_timer += dt;
        }
    }

    for (int i = 0; i < MAX_GLASS_SHARDS; ++i) {
        GlassShard &s = shards[i];
        if (!s.active) continue;
        s.life -= dt;
        if (s.life <= 0.0f) {
            s.active = false;
            continue;
        }
        s.vy += 110.0f * dt; // 轻量重力下落
        s.x += s.vx * dt;
        s.y += s.vy * dt;
        s.angle += s.ang_vel * dt;

        if (s.x < -10.0f || s.x > (float)SCREEN_W + 10.0f || s.y > (float)SCREEN_H + 10.0f) {
            s.active = false;
        }
    }
}

void GlassBreach::draw(M5Canvas &canvas) const {
    // 1. 绘制破洞内部暗部与多层玻璃断面
    for (int i = 0; i < MAX_GLASS_HOLES; ++i) {
        const GlassHole &h = holes[i];
        if (!h.active) continue;

        int16_t px[HOLE_VERTICES];
        int16_t py[HOLE_VERTICES];
        for (int v = 0; v < HOLE_VERTICES; ++v) {
            float ang = (6.28318f / (float)HOLE_VERTICES) * (float)v;
            px[v] = (int16_t)std::lround(h.cx + std::cos(ang) * h.radii[v]);
            py[v] = (int16_t)std::lround(h.cy + std::sin(ang) * h.radii[v]);
        }

        // 洞口内部空间：深色暗部（受多边形轮廓严格约束）
        uint16_t inner_dark = (h.stage == BREACH_BREACHED) ? canvas.color565(8, 10, 14) : canvas.color565(20, 24, 30);
        uint16_t mid_dark   = canvas.color565(26, 30, 38);
        for (int v = 0; v < HOLE_VERTICES; ++v) {
            int nv = (v + 1) % HOLE_VERTICES;
            canvas.fillTriangle((int16_t)h.cx, (int16_t)h.cy, px[v], py[v], px[nv], py[nv], inner_dark);
        }
        // 内层微弱空间过渡
        for (int v = 0; v < HOLE_VERTICES; v += 2) {
            int nv = (v + 1) % HOLE_VERTICES;
            int16_t mx0 = (int16_t)((h.cx + px[v]) * 0.5f);
            int16_t my0 = (int16_t)((h.cy + py[v]) * 0.5f);
            canvas.drawLine(mx0, my0, px[nv], py[nv], mid_dark);
        }

        // 玻璃断面多层边缘：外侧暗阴影 + 灰白断裂面 + 断续局部高光
        uint16_t outer_shadow = canvas.color565(18, 20, 26);
        uint16_t edge_gray    = canvas.color565(120, 130, 145);
        uint16_t edge_bright  = canvas.color565(205, 220, 235);

        for (int v = 0; v < HOLE_VERTICES; ++v) {
            int nv = (v + 1) % HOLE_VERTICES;
            canvas.drawLine(px[v] + 1, py[v] + 1, px[nv] + 1, py[nv] + 1, outer_shadow);
            canvas.drawLine(px[v], py[v], px[nv], py[nv], (v % 3 == 0) ? edge_bright : edge_gray);
        }
    }

    // 2. 绘制玻璃碎片
    for (int i = 0; i < MAX_GLASS_SHARDS; ++i) {
        const GlassShard &s = shards[i];
        if (!s.active) continue;
        float ratio = std::max(0.0f, std::min(1.0f, s.life / s.max_life));
        uint8_t c = (uint8_t)(210.0f * ratio);
        uint16_t col = canvas.color565((uint8_t)(c * 0.85f), (uint8_t)(c * 0.92f), c);

        int16_t x0 = (int16_t)(s.x + std::cos(s.angle) * s.size);
        int16_t y0 = (int16_t)(s.y + std::sin(s.angle) * s.size);
        int16_t x1 = (int16_t)(s.x - std::cos(s.angle) * s.size);
        int16_t y1 = (int16_t)(s.y - std::sin(s.angle) * s.size);
        canvas.drawLine(x0, y0, x1, y1, col);
    }

    if (debug_mode) {
        canvas.setTextColor(TFT_ORANGE, TFT_BLACK);
        canvas.setTextSize(1);
        canvas.setCursor(4, 44);
        canvas.printf("BRH H:%d S:%d SCR:%.2f", getHoleCount(), getActiveShardCount(), last_damage_score);
    }
}

int GlassBreach::getHoleCount() const {
    int c = 0;
    for (int i = 0; i < MAX_GLASS_HOLES; ++i) {
        if (holes[i].active) c++;
    }
    return c;
}

int GlassBreach::getActiveShardCount() const {
    int c = 0;
    for (int i = 0; i < MAX_GLASS_SHARDS; ++i) {
        if (shards[i].active) c++;
    }
    return c;
}

bool GlassBreach::findBestBreachedHole(int &out_idx, float &out_avg_r) const {
    int best = -1;
    float best_r = 0.0f;
    for (int i = 0; i < MAX_GLASS_HOLES; ++i) {
        if (!holes[i].active || holes[i].stage != BREACH_BREACHED) continue;
        float sum = 0.0f;
        for (int v = 0; v < HOLE_VERTICES; ++v) sum += holes[i].radii[v];
        float avg = sum / (float)HOLE_VERTICES;
        if (avg >= 10.0f && avg > best_r) {
            best_r = avg;
            best = i;
        }
    }
    if (best < 0) return false;
    out_idx = best;
    out_avg_r = best_r;
    return true;
}
