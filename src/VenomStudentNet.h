#pragma once
#include <Arduino.h>
#include "venom_model_weights.h"
#include "config.h"

struct VenomLongTermMemory {
    float gentle_ema   = 0.0f; // 温柔互动记忆 [0, 1]
    float rough_ema    = 0.0f; // 粗暴刺激记忆 [0, 1]
    float activity_ema = 0.0f; // 近期整体活跃度 [0, 1]
};

struct VenomStudentOutput {
    VenomEmotionalState emotion = VENOM_EMOTION_CALM;
    VenomDesire desire          = VENOM_DESIRE_OBSERVE;
    VenomBehavior behavior      = VENOM_BEHAVIOR_OBSERVE;
    int monologue_id            = 0;
    int monologue_top3[3]       = {0, 1, 2};
    const char* monologue_text  = nullptr;
    bool should_speak           = false;
    float action_params[VENOM_NUM_ACTION_PARAMS] = {
        0.35f, // speed
        0.25f, // tension
        0.60f, // eye_focus
        0.30f, // impulse_strength
        0.05f, // surface_instability
        0.50f, // social_openness
        2.50f  // pause_duration (0..10s)
    };
    bool valid = false;
};

struct VenomStudentInput {
    float energy           = 0.85f;
    float stress           = 0.10f;
    float curiosity        = 0.50f;
    float comfort          = 0.80f;
    float attachment       = 0.25f;
    float fatigue          = 0.10f;
    float boredom          = 0.00f;
    float habituation      = 0.00f;
    float microphone_level = 0.00f;
    float imu_intensity    = 0.00f;
    float device_stability = 1.00f;
    float prey_detected    = 0.00f;
    float music_beat_pulse = 0.00f;
    bool  is_upside_down   = false;
    float time_since_last_action_sec = 0.0f;

    VenomBehavior prev_behavior = VENOM_BEHAVIOR_OBSERVE;
    VenomEmotionalState prev_emotion = VENOM_EMOTION_CALM;
    VenomRecentInteraction recent_interaction = VENOM_INTERACTION_NONE;
};

class VenomStudentNet {
public:
    bool runSelfTest();
    const VenomStudentOutput& infer(const VenomStudentInput &input);
    const VenomStudentOutput& getLastOutput() const { return last_output; }
    bool consumeMonologue(int &out_id, const char* &out_text) {
        if (!last_output.valid || !last_output.should_speak || !last_output.monologue_text) return false;
        last_output.should_speak = false;
        out_id = last_output.monologue_id;
        out_text = last_output.monologue_text;
        return true;
    }

    void updateMemoryDecay(float dt_sec);
    void recordMemoryEvent(VenomRecentInteraction evt);
    const VenomLongTermMemory& getMemory() const { return memory; }
    VenomLongTermMemory& getMutableMemory() { return memory; }

    static VenomBehavior mapStateToBehavior(int creature_state);
    static VenomEmotionalState mapEmotionToModel(EmotionState emo, float attachment);

private:
    VenomStudentOutput last_output;
    VenomLongTermMemory memory;
    unsigned long last_music_mem_ms = 0;
    unsigned long last_spoken_ms = 0;
    bool has_spoken_once = false;
    VenomBehavior last_spoken_behavior = VENOM_BEHAVIOR_OBSERVE;
    VenomEmotionalState last_spoken_emotion = VENOM_EMOTION_CALM;
    static const int RECENT_MON_CAP = 4;
    int recent_monologue_ids[RECENT_MON_CAP] = {-1, -1, -1, -1};
    int recent_mon_head = 0;

    bool isInRecentMonologues(int id) const;
    void pushRecentMonologue(int id);
};
