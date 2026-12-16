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
            return id == 6 || id == 7 || id == 17;
        case VENOM_BEHAVIOR_WARNING:
            return id == 2 || id == 3 || id == 6 || id == 7;
        case VENOM_BEHAVIOR_HIDING:
            return id == 17 || id == 6 || id == 7 || id == 4 || id == 5;
        case VENOM_BEHAVIOR_SLEEP:
            return id == 14 || id == 15 || id == 4 || id == 5;
        case VENOM_BEHAVIOR_PROBE_HUNT:
            return id == 9 || id == 10 || id == 12 || id == 13;
        case VENOM_BEHAVIOR_PLAYFUL:
            return id == 8 || id == 11 || id == 0 || id == 1;
        case VENOM_BEHAVIOR_APPROACH:
            return id == 0 || id == 1 || id == 12;
        case VENOM_BEHAVIOR_OBSERVE:
        case VENOM_BEHAVIOR_PEEK:
            return id == 12 || id == 13 || id == 0 || id == 4 || id == 5;
        case VENOM_BEHAVIOR_CRAWL:
            return id == 8 || id == 9 || id == 11 || id == 12 || id == 13 || id == 0 || id == 1;
        case VENOM_BEHAVIOR_IDLE:
        default:
            return id == 4 || id == 5 || id == 14 || id == 15 || id == 16;
    }
}

static int fallbackMonologueForBehavior(VenomBehavior beh) {
    switch (beh) {
        case VENOM_BEHAVIOR_STARTLED:   return 7;  // "突发剧震！进入应急防卫！"
        case VENOM_BEHAVIOR_WARNING:    return 3;  // "警告！耐心值正在快速清零。"
        case VENOM_BEHAVIOR_HIDING:     return 17; // "周围有点不对劲，先缩起来。"
        case VENOM_BEHAVIOR_SLEEP:      return 15; // "能量见底，急需蜷缩充电。"
        case VENOM_BEHAVIOR_PROBE_HUNT: return 9;  // "发现小虫子…捕猎模式启动！"
        case VENOM_BEHAVIOR_PLAYFUL:    return 11; // "这节拍不错，跟着一起摇摆。"
        case VENOM_BEHAVIOR_APPROACH:   return 1;  // "收到信号！想贴近你。"
        case VENOM_BEHAVIOR_PEEK:       return 13; // "盯紧点，这里面肯定有秘密。"
        case VENOM_BEHAVIOR_OBSERVE:    return 13; // "盯紧点，这里面肯定有秘密。"
        case VENOM_BEHAVIOR_CRAWL:      return 12; // "好奇心爆棚，让我凑近看看。"
        case VENOM_BEHAVIOR_IDLE:
        default:                        return 5;  // "嗯，知道了，继续保持安静。"
    }
}

// 18 类意图 × 4 句不同语气台词 = 72 句，保持模型准确率的同时大幅丰富表达
static const char* const MONOLOGUE_VARIANTS[18][4] = {
    /* 0 轻敲回应 */ { "嗯？刚才是你在碰我吗？", "指尖的震动…还算有趣。", "敲玻璃干嘛，我在呢。", "收到轻触，触须微微晃动。" },
    /* 1 亲近撒娇 */ { "收到信号！想贴近你。", "待在你身边，感觉很安心。", "嘿，再多陪我玩一会儿嘛。", "好喜欢这种温暖的互动。" },
    /* 2 连续敲击烦躁 */ { "别再戳了！触须要炸毛了。", "够了，别拿我当鼓敲！", "烦死了，再敲我就咬人了。", "喂！玻璃都要被你敲裂了！" },
    /* 3 警告威慑 */ { "警告！耐心值正在快速清零。", "再惹我，黑泥可要翻脸了！", "危险信号！别再试探底线。", "尖刺已就绪，请保持距离！" },
    /* 4 习惯化冷静 */ { "又是这套动静，早就习惯了。", "同样的刺激，已经激不起波澜。", "习以为常，懒得再给反应。", "这套路我见多了，内心毫无波动。" },
    /* 5 安静待机 */ { "嗯，知道了，继续保持安静。", "静静贴在玻璃内壁放空。", "表面张力平稳，安静待机中。", "呼吸放慢，享受这一刻的宁静。" },
    /* 6 剧烈晃动受惊 */ { "天旋地转！快停下！", "别晃了，核心都要被甩散了！", "好剧烈的震动，要抓稳了！", "晕头转向…世界在疯狂旋转！" },
    /* 7 应急防卫 */ { "突发剧震！进入应急防卫！", "全员戒备！外部冲击来袭！", "收缩伪足！开启高张力防御！", "警报拉响，随时准备弹射闪避！" },
    /* 8 倒置玩耍 */ { "世界倒过来了，还挺好玩！", "倒挂的感觉像在荡秋千。", "重心反转，正好伸个懒腰。", "嘿，倒着看世界别有一番风味。" },
    /* 9 发现猎物 */ { "发现小虫子…捕猎模式启动！", "那个移动的小点，绝对是猎物。", "猎物在眼前晃，爪子痒了。", "锁定目标！高蛋白加餐时间到。" },
    /* 10 准备扑击 */ { "屏住呼吸，准备扑过去！", "蓄力压扁…三、二、一，弹射！", "别让它跑了，长舌准备！", "悄悄靠近，给它来个突然袭击。" },
    /* 11 音乐律动 */ { "这节拍不错，跟着一起摇摆。", "低音震动顺着触须传过来了。", "好听的旋律，身体不自觉踩点。", "声波在共振，心情跟着飞扬！" },
    /* 12 好奇观察 */ { "好奇心爆棚，让我凑近看看。", "人类又在搞什么奇怪动作？", "玻璃外面好像有新东西！", "把眼睛贴近一点，仔细瞧瞧。" },
    /* 13 盯紧探索 */ { "盯紧点，这里面肯定有秘密。", "周围有新动静，悄悄探个头。", "这片区域还没巡逻过，去看看。", "保持警觉，慢慢摸索过去。" },
    /* 14 低能量困倦 */ { "好困…眼皮快黏在一起了。", "意识模糊中…进入低功耗模式。", "打了个大哈欠，好想睡觉。", "黑泥都快流不动了…好困。" },
    /* 15 蜷缩充电 */ { "能量见底，急需蜷缩充电。", "累得不想动，让我睡会儿。", "找个角落缩成一团回血。", "电量告急，准备深度休眠。" },
    /* 16 冷落失落 */ { "好久没理我了，有点孤单。", "被遗忘在角落了吗…好无聊。", "宿主是不是把我忘掉了…", "玻璃外面静悄悄的，好寂寞。" },
    /* 17 戒备躲藏 */ { "周围有点不对劲，先缩起来。", "藏进阴影里，暗中观察局势。", "情况不明，先贴边隐蔽。", "保持低姿态，别轻易暴露。" }
};
#endif

bool VenomStudentNet::isInRecentMonologues(int id) const {
    for (int i = 0; i < RECENT_MON_CAP; ++i) {
        if (recent_monologue_ids[i] == id) return true;
    }
    return false;
}

void VenomStudentNet::pushRecentMonologue(int id) {
    recent_monologue_ids[recent_mon_head] = id;
    recent_mon_head = (recent_mon_head + 1) % RECENT_MON_CAP;
}

void VenomStudentNet::updateMemoryDecay(float dt_sec) {
    if (dt_sec <= 0.0f) return;
    memory.gentle_ema   *= std::exp(-dt_sec / 300.0f);
    memory.rough_ema    *= std::exp(-dt_sec / 120.0f);
    memory.activity_ema *= std::exp(-dt_sec / 180.0f);
}

void VenomStudentNet::recordMemoryEvent(VenomRecentInteraction evt) {
    switch (evt) {
        case VENOM_INTERACTION_VOICE_OR_MUSIC: {
            unsigned long now_ms = millis();
            if (now_ms - last_music_mem_ms < 4000UL) return;
            last_music_mem_ms = now_ms;
            memory.gentle_ema   = std::min(1.0f, memory.gentle_ema + 0.15f);
            memory.activity_ema = std::min(1.0f, memory.activity_ema + 0.12f);
            break;
        }
        case VENOM_INTERACTION_SINGLE_TAP:
        case VENOM_INTERACTION_DOUBLE_TAP:
            memory.gentle_ema   = std::min(1.0f, memory.gentle_ema + 0.15f);
            memory.activity_ema = std::min(1.0f, memory.activity_ema + 0.12f);
            break;
        case VENOM_INTERACTION_MULTI_TAP_IRRITATE:
        case VENOM_INTERACTION_VIOLENT_SHAKE:
            memory.rough_ema    = std::min(1.0f, memory.rough_ema + 0.25f);
            memory.activity_ema = std::min(1.0f, memory.activity_ema + 0.20f);
            break;
        default:
            break;
    }
}

const VenomStudentOutput& VenomStudentNet::infer(const VenomStudentInput &in) {
    float x_raw[VENOM_INPUT_DIM];
    for (int i = 0; i < VENOM_INPUT_DIM; ++i) {
        x_raw[i] = 0.0f;
    }

    // 用长期记忆对慢变量做推理前偏置调制
    float mem_attach_target = std::max(0.0f, std::min(1.0f, 0.3f + 0.6f * memory.gentle_ema - 0.5f * memory.rough_ema));
    float eff_attachment    = in.attachment * 0.6f + mem_attach_target * 0.4f;
    float eff_stress        = std::max(in.stress, 0.35f * memory.rough_ema);
    float eff_habituation   = std::min(1.0f, in.habituation + 0.4f * memory.activity_ema);
    float eff_boredom       = (memory.activity_ema < 0.05f) ? std::min(1.0f, in.boredom + 0.20f) : in.boredom;

    x_raw[0]  = std::max(0.0f, std::min(1.0f, in.energy));
    x_raw[1]  = std::max(0.0f, std::min(1.0f, eff_stress));
    x_raw[2]  = std::max(0.0f, std::min(1.0f, in.curiosity));
    x_raw[3]  = std::max(0.0f, std::min(1.0f, in.comfort));
    x_raw[4]  = std::max(0.0f, std::min(1.0f, eff_attachment));
    x_raw[5]  = std::max(0.0f, std::min(1.0f, in.fatigue));
    x_raw[6]  = std::max(0.0f, std::min(1.0f, eff_boredom));
    x_raw[7]  = std::max(0.0f, std::min(1.0f, eff_habituation));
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
    VenomEmotionalState pred_emo = (VenomEmotionalState)out_emo;
    for (int k = 0; k < 3; ++k) last_output.monologue_top3[k] = out_mon_top3[k];

    bool is_urgent_interaction =
        (in.recent_interaction == VENOM_INTERACTION_SINGLE_TAP ||
         in.recent_interaction == VENOM_INTERACTION_DOUBLE_TAP ||
         in.recent_interaction == VENOM_INTERACTION_MULTI_TAP_IRRITATE ||
         in.recent_interaction == VENOM_INTERACTION_VIOLENT_SHAKE);

    unsigned long now_ms = millis();
    bool cooldown_ok = (!has_spoken_once) || (now_ms - last_spoken_ms >= 40000UL);
    bool state_changed = (!has_spoken_once) || (pred_beh != last_spoken_behavior) || (pred_emo != last_spoken_emotion);

    last_output.should_speak = false;

    // 门控 1 & 2：非突发交互时，必须同时满足冷却结束 (40s) 且行为或情绪发生变化
    if (is_urgent_interaction || (cooldown_ok && state_changed)) {
        int chosen_mon = -1;
        // 门控 3：从 Top-3 中选出既通过行为门控、又不在最近 4 句历史中的独白
        for (int k = 0; k < 3; ++k) {
            int cand = out_mon_top3[k];
            if (cand >= 0 && cand < VENOM_NUM_MONOLOGUES &&
                isMonologueAllowedForBehavior(cand, pred_beh) &&
                !isInRecentMonologues(cand)) {
                chosen_mon = cand;
                break;
            }
        }
        // 突发交互时若 Top-3 均在近期历史中，允许回退到行为专属独白
        if (chosen_mon < 0 && is_urgent_interaction) {
            int fb = fallbackMonologueForBehavior(pred_beh);
            if (!isInRecentMonologues(fb) || !has_spoken_once) {
                chosen_mon = fb;
            }
        }

        if (chosen_mon >= 0 && chosen_mon < VENOM_NUM_MONOLOGUES) {
            last_output.monologue_id = chosen_mon;
            if (chosen_mon < 18) {
                static int last_variant_idx = -1;
                int var_idx = rand() % 4;
                if (var_idx == last_variant_idx) {
                    var_idx = (var_idx + 1 + (rand() % 3)) % 4;
                }
                last_variant_idx = var_idx;
                last_output.monologue_text = MONOLOGUE_VARIANTS[chosen_mon][var_idx];
            } else {
                last_output.monologue_text = VENOM_MONOLOGUE_TEXTS[chosen_mon];
            }
            pushRecentMonologue(chosen_mon);
            last_spoken_ms = now_ms;
            has_spoken_once = true;
            last_spoken_behavior = pred_beh;
            last_spoken_emotion = pred_emo;
            last_output.should_speak = true;
        }
    }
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
