#include "BreachBehavior.h"
#include <cmath>
#include <algorithm>

BreachBehavior::BreachBehavior() {
    init();
}

void BreachBehavior::init() {
    debug_mode = BREACH_BEHAVIOR_DEBUG;
    reset();
}

void BreachBehavior::reset() {
    awareness = ScreenAwareness{};
    current_behavior = BB_NONE;
    behavior_timer = 0.0f;
    behavior_duration = 0.0f;
    awareness_timer = 0.0f;
    cooldown_timer = 1.0f;
    last_visited_hole = -1;
}

const char* BreachBehavior::getBehaviorName(BreachBehaviorType b) const {
    switch (b) {
        case BB_NONE:              return "NONE";
        case BB_CRACK_CURIOSITY:   return "CRACK_CUR";
        case BB_HOLE_INSPECTION:   return "HOLE_INSP";
        case BB_TENTACLE_EXPLORE:  return "TEND_EXP";
        case BB_AGGRESSIVE_BREACH: return "AGGR_BRH";
        case BB_WITHDRAWAL:        return "WITHDRAW";
        default:                   return "UNK";
    }
}

void BreachBehavior::updateAwareness(const CrackSystem &cracks, const GlassBreach &breach, const TendrilBreakthrough &tendril) {
    awareness.damage_level = cracks.getTotalDamage();
    awareness.hole_count = breach.getHoleCount();
    awareness.active_breakthrough = (tendril.getActiveCount() > 0);

    int best_idx = -1;
    float best_r = 0.0f;
    if (breach.findBestBreachedHole(best_idx, best_r)) {
        const GlassHole *h = breach.getHole(best_idx);
        if (h) {
            awareness.best_hole_idx = best_idx;
            awareness.best_hole_x = h->cx;
            awareness.best_hole_y = h->cy;
            awareness.best_hole_r = best_r;
        }
    } else {
        awareness.best_hole_idx = -1;
        awareness.best_hole_r = 0.0f;
    }
}

void BreachBehavior::update(float dt, const CreatureAI &ai, SkeletonSystem &skeleton,
                            const CrackSystem &cracks, const GlassBreach &breach,
                            ImpactPhysics &impact, const TendrilBreakthrough &tendril) {
    awareness.time_since_impact += dt;
    if (cooldown_timer > 0.0f) cooldown_timer = std::max(0.0f, cooldown_timer - dt);

    // 低频更新环境感知 (4Hz)
    awareness_timer += dt;
    if (awareness_timer >= 0.25f) {
        awareness_timer = 0.0f;
        updateAwareness(cracks, breach, tendril);
    }

    // 1. 高优先级行为：Startled / 睡眠时，若正在穿屏则安全收回，不强行截断
    if (ai.isSleeping()) {
        current_behavior = awareness.active_breakthrough ? BB_WITHDRAWAL : BB_NONE;
        return;
    }

    if (ai.isStartled()) {
        if (awareness.best_hole_idx >= 0 && impact.canTrigger() && awareness.time_since_impact > 1.5f) {
            float cx, cy;
            skeleton.getCenterPos(cx, cy);
            impact.trigger(awareness.best_hole_x - cx, awareness.best_hole_y - cy,
                           awareness.best_hole_x, awareness.best_hole_y, 1.35f);
            current_behavior = BB_AGGRESSIVE_BREACH;
            behavior_timer = 0.0f;
            behavior_duration = 1.2f;
            cooldown_timer = 2.5f;
        }
        return;
    }

    // 2. 当前行为执行中
    if (current_behavior != BB_NONE) {
        behavior_timer += dt;
        if (behavior_timer >= behavior_duration) {
            skeleton.clearCreepingTarget();
            current_behavior = BB_NONE;
            cooldown_timer = 2.2f + (float)(esp_random() % 200) * 0.01f;
        }
        return;
    }

    // 3. 冷却中不触发新探索
    if (cooldown_timer > 0.0f || impact.isActive()) return;

    // 4. 根据环境摘要选择自主行为（破洞观察 > 触手探索 > 裂纹好奇）
    if (awareness.best_hole_idx >= 0) {
        if (awareness.active_breakthrough) {
            current_behavior = BB_TENTACLE_EXPLORE;
            behavior_timer = 0.0f;
            behavior_duration = 2.0f;
        } else if (awareness.best_hole_idx != last_visited_hole || (esp_random() % 100) < 45) {
            current_behavior = BB_HOLE_INSPECTION;
            behavior_timer = 0.0f;
            behavior_duration = 1.8f + (float)(esp_random() % 120) * 0.01f;
            last_visited_hole = awareness.best_hole_idx;
            // 缓慢靠近破洞下方观察
            skeleton.setCreepingTarget(awareness.best_hole_x, std::min((float)SCREEN_H - 18.0f, awareness.best_hole_y + 26.0f), 0.75f);
        }
    } else if (awareness.damage_level > 0.08f && (esp_random() % 100) < 35) {
        current_behavior = BB_CRACK_CURIOSITY;
        behavior_timer = 0.0f;
        behavior_duration = 1.6f;
    }
}

void BreachBehavior::drawDebug(M5Canvas &canvas) const {
    if (!debug_mode) return;
    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.setTextSize(1);
    canvas.setCursor(4, 64);
    canvas.printf("BEH:%s H:%d DMG:%.2f", getBehaviorName(current_behavior), awareness.hole_count, awareness.damage_level);
}
