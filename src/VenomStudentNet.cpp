#include "VenomStudentNet.h"
#include "venom_model_test_vectors.h"
#include <cmath>
#include <algorithm>

bool VenomStudentNet::runSelfTest() {
    int passed = 0;
    float max_err = 0.0f;

    for (int i = 0; i < VENOM_NUM_TEST_VECTORS; ++i) {
        const VenomGoldenVector &gv = VENOM_GOLDEN_VECTORS[i];
        int emo = -1, des = -1, beh = -1;
        float params[VENOM_NUM_ACTION_PARAMS] = {0};

        venom_student_infer(gv.x_raw, &emo, &des, &beh, params);

        bool cls_ok = (emo == gv.expected_emotion &&
                       des == gv.expected_desire &&
                       beh == gv.expected_behavior);

        float vec_err = 0.0f;
        for (int p = 0; p < VENOM_NUM_ACTION_PARAMS; ++p) {
            float err = std::fabs(params[p] - gv.expected_action_params[p]);
            if (err > vec_err) vec_err = err;
            if (err > max_err) max_err = err;
        }

        if (cls_ok && vec_err < 1e-4f) {
            passed++;
        } else {
            Serial.printf("[StudentNet] SelfTest #%d MISMATCH: emo=%d(%d) des=%d(%d) beh=%d(%d) max_err=%.6f\n",
                          i, emo, gv.expected_emotion, des, gv.expected_desire, beh, gv.expected_behavior, vec_err);
        }
    }

    Serial.printf("[StudentNet] Boot SelfTest: %d/%d passed (max_err=%.6f)\n",
                  passed, VENOM_NUM_TEST_VECTORS, max_err);
    return (passed == VENOM_NUM_TEST_VECTORS);
}

#ifdef VENOM_NUM_MONOLOGUES
static bool isMonologueAllowedForBehavior(int id, VenomBehavior beh) {
    switch (beh) {
        case VENOM_BEHAVIOR_STARTLED:
            return (id >= 12 && id <= 15) || id == 39;
        case VENOM_BEHAVIOR_WARNING:
            return (id >= 4 && id <= 7) || (id >= 12 && id <= 15);
        case VENOM_BEHAVIOR_HIDING:
            return id == 39 || (id >= 12 && id <= 15) || (id >= 8 && id <= 11);
        case VENOM_BEHAVIOR_SLEEP:
            return (id >= 32 && id <= 35) || (id >= 8 && id <= 11);
        case VENOM_BEHAVIOR_PROBE_HUNT:
            return (id >= 20 && id <= 23) || (id >= 28 && id <= 31);
        case VENOM_BEHAVIOR_PLAYFUL:
            return (id >= 16 && id <= 19) || (id >= 24 && id <= 27) || (id >= 0 && id <= 3);
        case VENOM_BEHAVIOR_APPROACH:
            return id == 38 || (id >= 0 && id <= 3) || (id >= 28 && id <= 31);
        case VENOM_BEHAVIOR_OBSERVE:
        case VENOM_BEHAVIOR_PEEK:
            return (id >= 28 && id <= 31) || (id >= 0 && id <= 3) || (id >= 8 && id <= 11);
        case VENOM_BEHAVIOR_CRAWL:
            return (id >= 28 && id <= 31) || (id >= 16 && id <= 27) || (id >= 0 && id <= 3);
        case VENOM_BEHAVIOR_IDLE:
        default:
            return (id >= 8 && id <= 11) || (id >= 36 && id <= 38) || (id >= 32 && id <= 35);
    }
}

static int fallbackMonologueForBehavior(VenomBehavior beh) {
    switch (beh) {
        case VENOM_BEHAVIOR_STARTLED:   return 15; // "突发剧震！进入应急防卫！"
        case VENOM_BEHAVIOR_WARNING:    return 6;  // "警告！耐心值正在快速清零。"
        case VENOM_BEHAVIOR_HIDING:     return 39; // "周围有点不对劲，先缩起来。"
        case VENOM_BEHAVIOR_SLEEP:      return 33; // "能量见底，急需蜷缩充电。"
        case VENOM_BEHAVIOR_PROBE_HUNT: return 20; // "发现小虫子…捕猎模式启动！"
        case VENOM_BEHAVIOR_PLAYFUL:    return 24; // "这节拍不错，跟着一起摇摆。"
        case VENOM_BEHAVIOR_APPROACH:   return 38; // "待在你身边，感觉很安心。"
        case VENOM_BEHAVIOR_PEEK:       return 31; // "周围有新动静，悄悄探个头。"
        case VENOM_BEHAVIOR_OBSERVE:    return 29; // "盯紧点，这里面肯定有秘密。"
        case VENOM_BEHAVIOR_CRAWL:      return 30; // "好奇心爆棚，让我凑近看看。"
        case VENOM_BEHAVIOR_IDLE:
        default:                        return 10; // "嗯，知道了，继续保持安静。"
    }
}
#endif

const VenomStudentOutput& VenomStudentNet::infer(const VenomStudentInput &in) {
    float x_raw[VENOM_INPUT_DIM];
    for (int i = 0; i < VENOM_INPUT_DIM; ++i) {
        x_raw[i] = 0.0f;
    }

    x_raw[0]  = std::max(0.0f, std::min(1.0f, in.energy));
    x_raw[1]  = std::max(0.0f, std::min(1.0f, in.stress));
    x_raw[2]  = std::max(0.0f, std::min(1.0f, in.curiosity));
    x_raw[3]  = std::max(0.0f, std::min(1.0f, in.comfort));
    x_raw[4]  = std::max(0.0f, std::min(1.0f, in.attachment));
    x_raw[5]  = std::max(0.0f, std::min(1.0f, in.fatigue));
    x_raw[6]  = std::max(0.0f, std::min(1.0f, in.boredom));
    x_raw[7]  = std::max(0.0f, std::min(1.0f, in.habituation));
    x_raw[8]  = std::max(0.0f, std::min(1.0f, in.microphone_level));
    x_raw[9]  = std::max(0.0f, std::min(1.0f, in.imu_intensity));
    x_raw[10] = std::max(0.0f, std::min(1.0f, in.device_stability));
    x_raw[11] = std::max(0.0f, std::min(1.0f, in.prey_detected));
    x_raw[12] = std::max(0.0f, std::min(1.0f, in.music_beat_pulse));
    x_raw[13] = in.is_upside_down ? 1.0f : 0.0f;

    float clamped_t = std::max(0.0f, std::min(600.0f, in.time_since_last_action_sec));
    x_raw[14] = std::log1p(clamped_t) / std::log1p(600.0f);

    int beh_idx = (int)in.prev_behavior;
    if (beh_idx >= 0 && beh_idx < VENOM_NUM_BEHAVIORS) {
        x_raw[15 + beh_idx] = 1.0f;
    }

    int emo_idx = (int)in.prev_emotion;
    if (emo_idx >= 0 && emo_idx < VENOM_NUM_EMOTIONS) {
        x_raw[26 + emo_idx] = 1.0f;
    }

    int int_idx = (int)in.recent_interaction;
    if (int_idx >= 0 && int_idx < VENOM_NUM_INTERACTIONS) {
        x_raw[33 + int_idx] = 1.0f;
    }

    int out_emo = 0, out_des = 0, out_beh = 0;
    int out_mon_top3[3] = {0, 1, 2};
#ifdef VENOM_NUM_MONOLOGUES
    venom_student_infer_with_monologue(x_raw, &out_emo, &out_des, &out_beh, last_output.action_params, out_mon_top3);
    VenomBehavior pred_beh = (VenomBehavior)out_beh;
    int chosen_mon = -1;
    // 1. 优先从 Top-3 中选出既通过行为门控、又与上一句不重复的独白
    for (int k = 0; k < 3; ++k) {
        int cand = out_mon_top3[k];
        if (cand >= 0 && cand < VENOM_NUM_MONOLOGUES && isMonologueAllowedForBehavior(cand, pred_beh)) {
            if (!last_output.valid || cand != last_output.monologue_id) {
                chosen_mon = cand;
                break;
            }
            if (chosen_mon == -1) chosen_mon = cand;
        }
    }
    // 2. 若 Top-3 均不匹配当前行为，则回退到该行为专属的安全独白
    if (chosen_mon < 0 || chosen_mon >= VENOM_NUM_MONOLOGUES) {
        chosen_mon = fallbackMonologueForBehavior(pred_beh);
    }
    last_output.monologue_id = chosen_mon;
    for (int k = 0; k < 3; ++k) last_output.monologue_top3[k] = out_mon_top3[k];
    last_output.monologue_text = VENOM_MONOLOGUE_TEXTS[chosen_mon];
#else
    venom_student_infer(x_raw, &out_emo, &out_des, &out_beh, last_output.action_params);
#endif

    last_output.emotion  = (VenomEmotionalState)out_emo;
    last_output.desire   = (VenomDesire)out_des;
    last_output.behavior = (VenomBehavior)out_beh;
    last_output.valid    = true;

    return last_output;
}

VenomBehavior VenomStudentNet::mapStateToBehavior(int creature_state) {
    // 0:IDLE, 1:CRAWL, 2:CREEP, 3:OBSERVE, 4:SLEEP, 5:STARTLED, 6:HESITATING,
    // 7:JOLTING, 8:EXPRESSING, 9:SWING, 10:CATCH_DUST, 11:ROLL, 12:BOUNCE,
    // 13:BAT_HANG, 14:BALL_PLAY, 15:PEEK
    switch (creature_state) {
        case 0:  return VENOM_BEHAVIOR_IDLE;
        case 1:
        case 2:  return VENOM_BEHAVIOR_CRAWL;
        case 3:  return VENOM_BEHAVIOR_OBSERVE;
        case 4:
        case 13: return VENOM_BEHAVIOR_SLEEP;
        case 5:
        case 7:  return VENOM_BEHAVIOR_STARTLED;
        case 6:  return VENOM_BEHAVIOR_HIDING;
        case 9:
        case 11:
        case 12:
        case 14: return VENOM_BEHAVIOR_PLAYFUL;
        case 10: return VENOM_BEHAVIOR_PROBE_HUNT;
        case 15: return VENOM_BEHAVIOR_PEEK;
        default: return VENOM_BEHAVIOR_OBSERVE;
    }
}

VenomEmotionalState VenomStudentNet::mapEmotionToModel(EmotionState emo, float attachment) {
    switch (emo) {
        case EMOTION_CALM:
            return (attachment > 0.65f) ? VENOM_EMOTION_TRUSTING : VENOM_EMOTION_CALM;
        case EMOTION_CURIOSITY:
            return VENOM_EMOTION_CURIOUS;
        case EMOTION_STRESS:
            return VENOM_EMOTION_ANXIOUS;
        case EMOTION_FEAR:
            return VENOM_EMOTION_ALERT;
        case EMOTION_ANGER:
            return VENOM_EMOTION_AGITATED;
        case EMOTION_EXHAUSTED:
            return VENOM_EMOTION_EXHAUSTED;
        default:
            return VENOM_EMOTION_CALM;
    }
}
