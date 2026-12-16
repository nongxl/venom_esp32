#pragma once
#include <Arduino.h>
#include <M5GFX.h>
#include "config.h"
#include "CrackSystem.h"
#include "GlassBreach.h"
#include "TendrilBreakthrough.h"
#include "ImpactPhysics.h"
#include "SkeletonSystem.h"
#include "CreatureAI.h"

#ifndef BREACH_BEHAVIOR_DEBUG
#define BREACH_BEHAVIOR_DEBUG false
#endif

enum BreachBehaviorType {
    BB_NONE = 0,
    BB_CRACK_CURIOSITY,
    BB_HOLE_INSPECTION,
    BB_TENTACLE_EXPLORE,
    BB_AGGRESSIVE_BREACH,
    BB_WITHDRAWAL
};

struct ScreenAwareness {
    float damage_level = 0.0f;
    int hole_count = 0;
    int best_hole_idx = -1;
    float best_hole_x = 120.0f;
    float best_hole_y = 67.5f;
    float best_hole_r = 0.0f;
    float time_since_impact = 99.0f;
    bool active_breakthrough = false;
};

class BreachBehavior {
public:
    BreachBehavior();

    void init();
    void reset();

    void setDebug(bool dbg) { debug_mode = dbg; }
    bool isDebug() const { return debug_mode; }

    void notifyImpact() { awareness.time_since_impact = 0.0f; }

    void update(float dt, const CreatureAI &ai, SkeletonSystem &skeleton,
                const CrackSystem &cracks, const GlassBreach &breach,
                ImpactPhysics &impact, const TendrilBreakthrough &tendril);

    void drawDebug(M5Canvas &canvas) const;

    BreachBehaviorType getCurrentBehavior() const { return current_behavior; }
    const ScreenAwareness& getAwareness() const { return awareness; }

private:
    ScreenAwareness awareness;
    BreachBehaviorType current_behavior = BB_NONE;
    float behavior_timer = 0.0f;
    float behavior_duration = 0.0f;
    float awareness_timer = 0.0f;
    float cooldown_timer = 0.0f;
    int last_visited_hole = -1;
    bool debug_mode = BREACH_BEHAVIOR_DEBUG;

    void updateAwareness(const CrackSystem &cracks, const GlassBreach &breach, const TendrilBreakthrough &tendril);
    const char* getBehaviorName(BreachBehaviorType b) const;
};
