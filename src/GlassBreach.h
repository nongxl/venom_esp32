#pragma once
#include <Arduino.h>
#include <M5GFX.h>
#include "config.h"
#include "ImpactPhysics.h"
#include "CrackSystem.h"

#ifndef GLASS_BREACH_DEBUG
#define GLASS_BREACH_DEBUG false
#endif

static constexpr int MAX_GLASS_HOLES  = 3;
static constexpr int HOLE_VERTICES    = 14;
static constexpr int MAX_GLASS_SHARDS = 16;

enum BreachStage {
    BREACH_NONE = 0,
    BREACH_DAMAGED,   // 局部暗化与凹陷感
    BREACH_BREAKING,  // 玻璃开始脱落
    BREACH_BREACHED   // 形成清晰破洞
};

struct GlassHole {
    bool active = false;
    BreachStage stage = BREACH_NONE;
    float cx = 120.0f;
    float cy = 67.5f;
    float radii[HOLE_VERTICES]; // 按角度均匀分布的不规则多边形半径
    float damage_level = 0.0f;
    float anim_timer = 0.0f;
};

struct GlassShard {
    bool active = false;
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float angle = 0.0f;
    float ang_vel = 0.0f;
    float life = 0.0f;
    float max_life = 0.6f;
    float size = 3.0f;
};

class GlassBreach {
public:
    GlassBreach();

    void init();
    void reset();

    void setDebug(bool dbg) { debug_mode = dbg; }
    bool isDebug() const { return debug_mode; }

    // 事件驱动：结合 ImpactEvent 与 CrackSystem 局部损伤决定形成或扩展破洞
    void onImpact(const ImpactEvent &ev, const CrackSystem &cracks);

    void update(float dt);
    void draw(M5Canvas &canvas) const;

    int getHoleCount() const;
    int getActiveShardCount() const;
    float getLastDamageScore() const { return last_damage_score; }

    // 为 Phase 5 TendrilBreakthrough 提供只读洞口查询
    const GlassHole* getHole(int idx) const {
        if (idx < 0 || idx >= MAX_GLASS_HOLES) return nullptr;
        return holes[idx].active ? &holes[idx] : nullptr;
    }
    bool findBestBreachedHole(int &out_idx, float &out_avg_r) const;

private:
    GlassHole holes[MAX_GLASS_HOLES];
    GlassShard shards[MAX_GLASS_SHARDS];
    float last_damage_score = 0.0f;
    bool debug_mode = GLASS_BREACH_DEBUG;

    void spawnShards(float x, float y, float dir_x, float dir_y, int count, float impulse);
    void createHole(float x, float y, float impulse);
    void expandHole(GlassHole &hole, float hit_x, float hit_y, float dir_x, float dir_y, float impulse);
};
