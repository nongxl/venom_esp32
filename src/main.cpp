#include <M5Unified.h>
#include <Preferences.h>
#include "config.h"
#include "PhysiologySystem.h"
#include "RelationshipSystem.h"
#include "FluidSymbolSystem.h"
#include "RhythmDetector.h"
#include "LLMClient.h"
#include "ExpressionLayer.h"
#include "VoronoiSurface.h"
#include "SkeletonSystem.h"
#include "MetaballSystem.h"
#include "EyeSystem.h"
#include "TentacleRenderer.h"
#include "CreatureAI.h"
#include "Renderer.h"
#include "ConfigManager.h"
#include "WebConfigPortal.h"
#include "PreyBugSystem.h"
#include "PredatorSystem.h"
#include "ImpactPhysics.h"
#include "CrackSystem.h"
#include "DisplayGlitch.h"
#include "GlassBreach.h"
#include "TendrilBreakthrough.h"
#include "BreachBehavior.h"

// ─────────────────────────────────────────────────────────────
//  系统全局实例
// ─────────────────────────────────────────────────────────────
static M5Canvas           canvas(&M5.Display);
static PhysiologySystem   physiology;
static RelationshipSystem relationship;
static FluidSymbolSystem  fluid_symbols;
static RhythmDetector     rhythm;
static LLMClient          llm;
static ExpressionLayer    expression;
static VoronoiSurface     voronoi;
static SkeletonSystem     skeleton;
static MetaballSystem     metaballs;
static EyeSystem          eye;
static TentacleRenderer   tentacles;
static CreatureAI         ai;
static Renderer           renderer;
static WebConfigPortal    portal;
static PreyBugSystem      prey_bugs;
static PredatorSystem     predator;
static ImpactPhysics      impact_physics;
static CrackSystem        crack_system;
static DisplayGlitch      display_glitch;
static GlassBreach        glass_breach;
static TendrilBreakthrough tendril_breakthrough;
static BreachBehavior     breach_behavior;

// IMU 低通滤波值
static float imu_lpf_x = 0.0f;
static float imu_lpf_y = DEFAULT_GRAVITY_Y;
static float imu_lpf_z = 0.0f;

// 时间与帧率诊断
static unsigned long prev_micros = 0;
static float current_fps = 30.0f;
static float fps_calc_accumulator = 0.0f;
static int   fps_calc_frames = 0;
static unsigned long last_fps_update_ms = 0;
static bool btn_b_hold_handled = false;

// ==========================================
// 【多模式高质感仿生触觉震动引擎 (Soft Haptic Engine)】
// ==========================================
enum HapticPattern {
    HAPTIC_NONE = 0,
    HAPTIC_TICK,         // 1. 超轻按键微触点 (12ms, PWM 55) - 短按 HUD / 退出
    HAPTIC_SLING,        // 2. 挥甩离手轻风 (18ms, PWM 70) - 甩掷起飞
    HAPTIC_SPLAT,        // 3. 软泥啪嗒拍扁吸附 (28ms, PWM 100 渐弱) - 撞墙黏住
    HAPTIC_JOLT_DOUBLE,  // 4. 生物受惊双连微颤 (15ms+20ms停+15ms, PWM 80) - 戳弄受惊
    HAPTIC_SWALLOW,      // 5. 吞噬咽下满足微震 (32ms, PWM 75) - 捕食吞噬
    HAPTIC_LONG_PULSE    // 6. 长按配网温和长震 (85ms, PWM 115) - 开启 AP 热点
};

static inline void vibrWrite(uint32_t duty) {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    ledcWrite(VIBR_PIN, duty);
#else
    ledcWrite(VIBR_PWM_CHANNEL, duty);
#endif
}

struct HapticController {
    HapticPattern pattern = HAPTIC_NONE;
    unsigned long start_ms = 0;

    void trigger(HapticPattern p) {
        pattern = p;
        start_ms = millis();
        update();
    }

    void update() {
        if (pattern == HAPTIC_NONE) return;
        unsigned long elapsed = millis() - start_ms;

        switch (pattern) {
            case HAPTIC_TICK:
                if (elapsed < 12) {
                    vibrWrite(55); // 细腻温和微触
                } else {
                    vibrWrite(0);
                    pattern = HAPTIC_NONE;
                }
                break;

            case HAPTIC_SLING:
                if (elapsed < 18) {
                    vibrWrite(70); // 挥甩起飞
                } else {
                    vibrWrite(0);
                    pattern = HAPTIC_NONE;
                }
                break;

            case HAPTIC_SPLAT:
                if (elapsed < 28) {
                    // 软泥拍扁渐弱触感 (100 -> 40)
                    uint8_t p = 100 - (elapsed * 60 / 28);
                    vibrWrite(p);
                } else {
                    vibrWrite(0);
                    pattern = HAPTIC_NONE;
                }
                break;

            case HAPTIC_JOLT_DOUBLE:
                // 双脉冲生物心跳微颤 (0~14ms 震, 14~32ms 停, 32~48ms 震)
                if (elapsed < 14) {
                    vibrWrite(80);
                } else if (elapsed < 32) {
                    vibrWrite(0);
                } else if (elapsed < 48) {
                    vibrWrite(65);
                } else {
                    vibrWrite(0);
                    pattern = HAPTIC_NONE;
                }
                break;

            case HAPTIC_SWALLOW:
                if (elapsed < 32) {
                    vibrWrite(75); // 吞咽柔和微震
                } else {
                    vibrWrite(0);
                    pattern = HAPTIC_NONE;
                }
                break;

            case HAPTIC_LONG_PULSE:
                if (elapsed < 85) {
                    vibrWrite(115); // 温和长震，绝不震手手麻
                } else {
                    vibrWrite(0);
                    pattern = HAPTIC_NONE;
                }
                break;

            default:
                vibrWrite(0);
                pattern = HAPTIC_NONE;
                break;
        }
    }
};

static HapticController haptics;

// 毒液养成状态 NVS 持久化 (90s 低频 + 变化阈值保护 Flash)
struct SavedVenomState {
    uint32_t magic = 0x56454E32; // "VEN2"
    float phys_energy, phys_stress, phys_curiosity, phys_comfort, phys_attachment, phys_boredom;
    float drv_threat, drv_arousal, drv_curiosity, drv_comfort, drv_energy, drv_fatigue, drv_attachment, drv_habituation;
    float rel_trust, rel_resentment, rel_openness;
    float mem_gentle_ema, mem_rough_ema, mem_activity_ema;
};

static SavedVenomState last_saved_state;
static bool has_saved_state = false;
static unsigned long last_state_save_ms = 0;

static void loadVenomState() {
    Preferences p;
    if (!p.begin("venom_state", true)) return;
    SavedVenomState s;
    size_t len = p.getBytes("blob", &s, sizeof(s));
    p.end();

    if (len == sizeof(SavedVenomState) && s.magic == 0x56454E32) {
        physiology.setEnergy(s.phys_energy);
        physiology.setStress(s.phys_stress);
        physiology.setCuriosity(s.phys_curiosity);
        physiology.setComfort(s.phys_comfort);
        physiology.setAttachment(s.phys_attachment);
        physiology.setBoredom(s.phys_boredom);
        physiology.forceEmotionUpdate();

        DriveState &dr = ai.getNeuralCore().getMutableDrives();
        dr.threat      = s.drv_threat;
        dr.arousal     = s.drv_arousal;
        dr.curiosity   = s.drv_curiosity;
        dr.comfort     = s.drv_comfort;
        dr.energy      = s.drv_energy;
        dr.fatigue     = s.drv_fatigue;
        dr.attachment  = s.drv_attachment;
        dr.habituation = s.drv_habituation;

        relationship.restoreState(s.rel_trust, s.rel_resentment, s.rel_openness);

        VenomLongTermMemory &mem = ai.getMutableStudentNet().getMutableMemory();
        mem.gentle_ema   = s.mem_gentle_ema;
        mem.rough_ema    = s.mem_rough_ema;
        mem.activity_ema = s.mem_activity_ema;

        last_saved_state = s;
        has_saved_state = true;
        Serial.printf("[NVS] Restored Venom state: energy=%.2f attach=%.2f trust=%.2f\n",
                      s.phys_energy, s.phys_attachment, s.rel_trust);
    }
}

static void saveVenomStateIfNeeded() {
    if (millis() - last_state_save_ms < 90000UL) return;
    last_state_save_ms = millis();

    const DriveState &dr = ai.getNeuralCore().getDrives();
    SavedVenomState cur;
    cur.phys_energy     = physiology.getEnergy();
    cur.phys_stress     = physiology.getStress();
    cur.phys_curiosity  = physiology.getCuriosity();
    cur.phys_comfort    = physiology.getComfort();
    cur.phys_attachment = physiology.getAttachment();
    cur.phys_boredom    = physiology.getBoredom();
    cur.drv_threat      = dr.threat;
    cur.drv_arousal     = dr.arousal;
    cur.drv_curiosity   = dr.curiosity;
    cur.drv_comfort     = dr.comfort;
    cur.drv_energy      = dr.energy;
    cur.drv_fatigue     = dr.fatigue;
    cur.drv_attachment  = dr.attachment;
    cur.drv_habituation = dr.habituation;
    cur.rel_trust       = relationship.getTrust();
    cur.rel_resentment  = relationship.getResentment();
    cur.rel_openness    = relationship.getSocialOpenness();
    const VenomLongTermMemory &mem = ai.getStudentNet().getMemory();
    cur.mem_gentle_ema   = mem.gentle_ema;
    cur.mem_rough_ema    = mem.rough_ema;
    cur.mem_activity_ema = mem.activity_ema;

    if (has_saved_state) {
        float diff = std::fabs(cur.phys_energy - last_saved_state.phys_energy)
                   + std::fabs(cur.phys_attachment - last_saved_state.phys_attachment)
                   + std::fabs(cur.drv_attachment - last_saved_state.drv_attachment)
                   + std::fabs(cur.drv_fatigue - last_saved_state.drv_fatigue)
                   + std::fabs(cur.rel_trust - last_saved_state.rel_trust);
        if (diff < 0.02f) return;
    }

    Preferences p;
    if (p.begin("venom_state", false)) {
        p.putBytes("blob", &cur, sizeof(cur));
        p.end();
        last_saved_state = cur;
        has_saved_state = true;
        Serial.printf("[NVS] Saved Venom state: energy=%.2f attach=%.2f trust=%.2f\n",
                      cur.phys_energy, cur.phys_attachment, cur.rel_trust);
    }
}

// 麦克风三频段音频分析缓存
static int16_t mic_raw_buffer[128];
static unsigned long last_mic_sample_ms = 0;

// LLM 意图请求调度计时
static unsigned long last_llm_request_ms = 0;

static float smoothed_mic_db = 32.0f;
static float adaptive_noise_floor = 0.030f; // 自适应环境本底底噪估计器

static void processAudioBands() {
    if (!M5.Mic.isEnabled()) return;

    if (millis() - last_mic_sample_ms >= 15) {
        last_mic_sample_ms = millis();
        if (M5.Mic.record(mic_raw_buffer, 128, 8000)) {
            int16_t min_v = 32767;
            int16_t max_v = -32768;
            int32_t sum_raw = 0;

            for (int i = 0; i < 128; ++i) {
                int16_t val = mic_raw_buffer[i];
                if (val < min_v) min_v = val;
                if (val > max_v) max_v = val;
                sum_raw += val;
            }

            // 1. 直流偏置消除 (DC Bias Removal)
            float dc_mean = (float)sum_raw / 128.0f;
            float peak_to_peak = (float)(max_v - min_v);

            float ac_sum_sq = 0.0f;
            int zero_crossings = 0;
            float prev_sample = 0.0f;

            for (int i = 0; i < 128; ++i) {
                float ac_sample = ((float)mic_raw_buffer[i] - dc_mean) / 32768.0f;
                ac_sum_sq += ac_sample * ac_sample;

                if ((ac_sample > 0.002f && prev_sample < -0.002f) || (ac_sample < -0.002f && prev_sample > 0.002f)) {
                    zero_crossings++;
                }
                prev_sample = ac_sample;
            }

            // 2. 交流 RMS 均方根与气流冲击能量 (Blast Airflow Detection)
            float ac_rms = std::sqrt(ac_sum_sq / 128.0f);
            float p2p_ratio = peak_to_peak / 32768.0f;

            // 3. 极速/自适应底噪基线跟踪器 (追踪当前环境本底静音电平，消除办公室底噪偏置)
            if (ac_rms < adaptive_noise_floor) {
                adaptive_noise_floor = adaptive_noise_floor * 0.95f + ac_rms * 0.05f; // 快速下探
            } else {
                adaptive_noise_floor = adaptive_noise_floor * 0.998f + ac_rms * 0.002f; // 极慢上升
            }
            if (adaptive_noise_floor < 0.005f) adaptive_noise_floor = 0.005f;
            if (adaptive_noise_floor > 0.080f) adaptive_noise_floor = 0.080f;

            // 4. 计算纯净有效音频信号增量 (Effective Signal Above Floor)
            float net_rms = std::max(0.0f, ac_rms - adaptive_noise_floor * 0.92f);

            // 5. 精密真实物理分贝映射 (校准后: 安静办公室 31~36dB, 说话 48~60dB, 音乐 62~78dB, 吹气 85~95dB)
            float raw_db = 32.0f;
            if (p2p_ratio > 0.35f || net_rms > 0.12f) {
                // 吹气气流或猛烈拍手/大喊冲击 (80 ~ 95dB)
                float blast = std::min(1.0f, (p2p_ratio - 0.35f) / 0.55f + (net_rms / 0.25f));
                raw_db = 80.0f + blast * 15.0f;
            } else if (net_rms > 0.003f) {
                // 正常说话与音乐播放 (40 ~ 78dB 连续对数响应)
                float log_val = 20.0f * std::log10(net_rms / 0.003f); // 每倍增 6dB
                raw_db = 38.0f + std::min(40.0f, log_val * 1.35f);
            } else {
                // 环境底噪轻微自然浮动 (31 ~ 35dB)
                raw_db = 31.0f + (ac_rms / adaptive_noise_floor) * 4.0f;
            }
            raw_db = std::max(30.0f, std::min(96.0f, raw_db));

            // 6. 快攻慢释 (Attack-Release) 包络滤波
            if (raw_db > smoothed_mic_db) {
                smoothed_mic_db = smoothed_mic_db * 0.40f + raw_db * 0.60f; // 快速感知音乐节拍与吹气
            } else {
                smoothed_mic_db = smoothed_mic_db * 0.75f + raw_db * 0.25f; // 平稳迅速回落
            }

            // 7. 5 频段 Goertzel DFT 精密音频频谱分析 (Music Visualizer 5-Band Spectrum EQ)
            // 采样率 8000Hz, N=128 点, 分辨率 62.5Hz
            // Band 0 (Sub-Bass 125Hz, k=2): 鼓点与超低音 (对应 Node 0 头部)
            // Band 1 (Bass 375Hz, k=6): 贝斯与低频律动 (对应 Node 1 颈部)
            // Band 2 (Mid 1125Hz, k=18): 人声与主旋律 (对应 Node 2 中躯)
            // Band 3 (Presence 2250Hz, k=36): 高音旋律与吉他 (对应 Node 3 下躯)
            // Band 4 (Treble 3375Hz, k=54): 镲片与高频打击 (对应 Node 4 尾部)
            static const float GOERTZEL_COEFF[5] = {
                1.990369f, // 2*cos(2*PI*2/128)  k=2
                1.913886f, // 2*cos(2*PI*6/128)  k=6
                1.213360f, // 2*cos(2*PI*18/128) k=18
                -0.382683f, // 2*cos(2*PI*36/128) k=36
                -1.662939f  // 2*cos(2*PI*54/128) k=54
            };

            float bands[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

            if (net_rms > 0.003f) {
                float ac_buf[128];
                for (int i = 0; i < 128; ++i) {
                    ac_buf[i] = ((float)mic_raw_buffer[i] - dc_mean) / 32768.0f;
                }

                for (int b = 0; b < 5; ++b) {
                    float coeff = GOERTZEL_COEFF[b];
                    float q1 = 0.0f, q2 = 0.0f;
                    for (int i = 0; i < 128; ++i) {
                        float q0 = coeff * q1 - q2 + ac_buf[i];
                        q2 = q1;
                        q1 = q0;
                    }
                    float p_sq = q1 * q1 + q2 * q2 - q1 * q2 * coeff;
                    float mag = std::sqrt(std::max(0.0f, p_sq)) / 128.0f;

                    // 均衡频段动态增益
                    static const float BAND_GAIN[5] = {28.0f, 24.0f, 20.0f, 18.0f, 16.0f};
                    float val = std::min(1.0f, mag * BAND_GAIN[b]);
                    val *= (0.35f + (net_rms / (net_rms + 0.025f)) * 0.65f);
                    bands[b] = std::min(1.0f, val);
                }
            }

            if (p2p_ratio > 0.35f) {
                bands[4] = std::min(1.0f, bands[4] + (p2p_ratio - 0.35f) * 2.0f);
            }

            physiology.feedSpectrumBands(bands[0], bands[1], bands[2], bands[3], bands[4]);
            physiology.feedMicDecibels(smoothed_mic_db);

            // 8. 实时将低频重音与声能注入节拍周期追踪器 (Beat Tracker)
            rhythm.feedAudioBeat(bands[0] * 0.70f + bands[1] * 0.30f, bands[2], smoothed_mic_db, millis());
        }
    }
}

void setup() {
    auto cfg = M5.config();
    cfg.serial_baudrate = 115200;
    cfg.internal_imu = true;
    cfg.internal_mic = true;
    cfg.internal_spk = true;
    M5.begin(cfg);

    // ─────────────────────────────────────────────────────────────
    // 【电源与背光抗频闪优化 (针对电池供电模式)】
    // ─────────────────────────────────────────────────────────────
    // 1. 关闭外部 5V 升压输出，杜绝电池供电下的升压空载损耗与开关电源噪声
    M5.Power.setExtOutput(false);

    // 2. 优化背光 PWM 频率：
    // M5GFX 官方库对 M5StickS3 默认背光 PWM 仅 256Hz。
    // 在锂电池供电时，电池内阻大且去耦电容小，256Hz 脉冲大电流会导致 3.3V 供电轨剧烈波动，
    // 并与 ST7789 屏幕 60Hz 内部扫描发生拍频干涉（~16Hz），造成肉眼可见的明暗闪烁；插 USB 则电源平稳无此现象。
    // 将背光 PWM 频率提升至 4000Hz (4kHz)，配合板载去耦电容彻底平滑电流，消除肉眼闪烁。
    int bl_pin = 38;
    auto board = M5.getBoard();
    if (board == m5::board_t::board_M5StickCPlus2) {
        bl_pin = 27;
    } else if (board == m5::board_t::board_M5StickC || board == m5::board_t::board_M5StickCPlus) {
        bl_pin = -1;
    }
    if (bl_pin > 0) {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
        ledcAttach(bl_pin, 4000, 9);
#else
        ledcSetup(7, 4000, 9);
        ledcAttachPin(bl_pin, 7);
#endif
    }

    M5.Display.setRotation(1);
    M5.Display.setBrightness(SYSTEM_BRIGHTNESS);
    canvas.setPsram(false);
    canvas.createSprite(SCREEN_W, SCREEN_H);

    M5.Imu.begin();
    M5.Mic.begin();
    M5.Speaker.setVolume(SYSTEM_VOLUME);

    pinMode(VIBR_PIN, OUTPUT);
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    ledcAttach(VIBR_PIN, VIBR_PWM_FREQ, VIBR_PWM_BITS);
#else
    ledcSetup(VIBR_PWM_CHANNEL, VIBR_PWM_FREQ, VIBR_PWM_BITS);
    ledcAttachPin(VIBR_PIN, VIBR_PWM_CHANNEL);
#endif
    vibrWrite(0);

    ConfigManager::instance().init();

    physiology.init();
    relationship.init();
    fluid_symbols.init();
    rhythm.init();
    llm.init();
    expression.init();
    voronoi.init();
    skeleton.init();
    metaballs.init();
    eye.init();
    tentacles.init();
    ai.init();
    loadVenomState();
    prey_bugs.init();
    predator.init();
    renderer.init(&canvas);

    // 绑定 Web 后台动作拟态测试回调 (自动调谐生理数值并自然过渡)
    portal.setOnDemoAction([](const String &action) {
        ai.requestDemoAction(action, skeleton, tentacles, physiology, expression);
    });
    portal.setNeuralDataSource(&ai, &physiology, &relationship, &expression, &llm);

    prev_micros = micros();
    Serial.println("\n>>> [Venom Symbiote] Neural Core Symbiosis Ready! <<<");
    Serial.println(">>> Commands: 'drive'/'neural', 'stim <touch|shake|sound>', 'bug', 'hud', 'demo <skill>' <<<");
}

void loop() {
    M5.update();
    haptics.update();

    // ─────────────────────────────────────────────────────────────
    // 【统一集中式按键调度中枢】(彻底杜绝逻辑分裂与死锁)
    // ─────────────────────────────────────────────────────────────
    static unsigned long btn_b_press_start_ms = 0;
    bool btn_a_pressed = M5.BtnA.wasPressed();

    if (M5.BtnB.wasPressed()) {
        btn_b_press_start_ms = millis();
        btn_b_hold_handled = false;
    }

    if (M5.BtnB.isPressed()) {
        // 长按判定：按压且持续 >= 950ms，且配网未处于开启状态
        if (!portal.isRunning() && !btn_b_hold_handled && (millis() - btn_b_press_start_ms >= 950)) {
            btn_b_hold_handled = true;
            haptics.trigger(HAPTIC_LONG_PULSE); // 温和长震提示
            portal.start(renderer.getCanvas());
            Serial.println(">>> [BTN] Long Press (>=950ms) detected: Started WebConfigPortal!");
        }
    } else if (M5.BtnB.wasReleased()) {
        unsigned long press_dur = millis() - btn_b_press_start_ms;
        if (!btn_b_hold_handled && press_dur >= 25 && press_dur < 650) {
            if (portal.isRunning()) {
                // 配网运行中：短按在“配网全屏卡片”与“毒液主观察界面”之间自如切换
                portal.setBlockingScreen(!portal.isBlockingScreen());
                Serial.printf(">>> [BTN] Short Click (%lu ms): Toggled Portal Screen to %d\n", press_dur, portal.isBlockingScreen());
            } else {
                // 正常毒液状态下：短按切换数据面板，并修复屏幕裂痕与破洞
                renderer.toggleHUD();
                crack_system.reset();
                glass_breach.reset();
                display_glitch.reset();
                tendril_breakthrough.reset();
                breach_behavior.reset();
                Serial.printf(">>> [BTN] Short Click (%lu ms): Toggled HUD to Mode %d & Repaired Screen!\n", press_dur, renderer.getHUDMode());
            }
            haptics.trigger(HAPTIC_TICK); // 清脆微触感
        }
        btn_b_hold_handled = false;
    }

    if (btn_a_pressed) {
        if (portal.isRunning()) {
            // 配网运行中，按 BtnA 退出配网热点
            haptics.trigger(HAPTIC_TICK);
            portal.stop();
            Serial.println(">>> [Portal] BtnA pressed: Exited WebConfigPortal.");
        } else {
            // 正常状态下按 BtnA，注入高压力/低舒适刺激，并直接触发一次 Impact Physics 撞击测试
            ai.triggerJolt(skeleton, metaballs, 1.2f);
            ai.triggerAgitationStimulus(physiology, skeleton, tentacles);
            haptics.trigger(HAPTIC_JOLT_DOUBLE);

            float cx, cy;
            skeleton.getCenterPos(cx, cy);
            // 测试撞击目标点设为屏幕中上方，确保有足够冲刺与形变空间
            float target_x = 120.0f;
            float target_y = 42.0f;
            float dx = target_x - cx;
            float dy = target_y - cy;
            if (impact_physics.trigger(dx, dy, target_x, target_y, 1.4f)) {
                Serial.printf(">>> [ImpactPhysics] Triggered by BtnA! target=(%.1f, %.1f)\n", target_x, target_y);
            }
        }
    }

    // 0. 配网热点后台服务与全屏引导卡片拦截
    if (portal.isRunning()) {
        portal.update();
        if (portal.isBlockingScreen()) {
            // 全屏配网引导卡片模式：屏幕用于展示热点 SSID 与 IP 地址，跳过下半段毒液渲染
            return;
        }
    }

    unsigned long now_micros = micros();
    float dt = (now_micros - prev_micros) * 0.000001f;
    prev_micros = now_micros;
    if (dt > 0.1f) dt = 0.1f;
    if (dt < 0.001f) dt = 0.001f;

    fps_calc_accumulator += (1.0f / dt);
    fps_calc_frames++;
    if (millis() - last_fps_update_ms >= 500) {
        current_fps = fps_calc_accumulator / (float)fps_calc_frames;
        fps_calc_accumulator = 0.0f;
        fps_calc_frames = 0;
        last_fps_update_ms = millis();
    }

    // 1. 真实物理 IMU 坐标对齐 (M5StickS3 横屏 Rotation 1)
    float raw_ax = 0.0f, raw_ay = 0.0f, raw_az = 0.0f;
    if (M5.Imu.isEnabled()) {
        M5.Imu.getAccel(&raw_ax, &raw_ay, &raw_az);
    }
    // 横屏模式: 屏幕水平 X 对应 -raw_ax * 9.8，垂直 Y 对应 raw_ay * 9.8
    float cur_gx = -raw_ax * 9.8f;
    float cur_gy = raw_ay * 9.8f;

    imu_lpf_x = imu_lpf_x * 0.82f + cur_gx * 0.18f;
    imu_lpf_y = imu_lpf_y * 0.82f + cur_gy * 0.18f;
    imu_lpf_z = imu_lpf_z * 0.82f + raw_az * 0.18f;

    // 传感器静止死区过滤 (平放桌面时自然归零，彻底消灭右下角假引力)
    float gx = (std::abs(imu_lpf_x) > 0.8f) ? (imu_lpf_x * 0.45f) : 0.0f;
    float gy = (std::abs(imu_lpf_y) > 0.8f) ? (imu_lpf_y * 0.45f) : 0.0f;
    bool is_upside_down = (imu_lpf_y < -3.5f);

    // 1.1 甩动抛体与晕眩累积系统 (Dynamic Accel Shake Sling Physics & Dizzy Accumulation)
    static float dizzy_shake_meter = 0.0f;
    static unsigned long last_dizzy_trigger_ms = 0;
    static unsigned long last_sling_time_ms = 0;
    static unsigned long last_tap_pulse_ms = 0; // 提升作用域供甩飞防误触
    static int tap_counter = 0;                 // 敲击计数器提升作用域供甩飞重置

    float acc_mag = std::sqrt(raw_ax * raw_ax + raw_ay * raw_ay + raw_az * raw_az);
    float dynamic_g = std::max(0.0f, acc_mag - 1.0f);

    // 晃动能量自然衰减
    dizzy_shake_meter = std::max(0.0f, dizzy_shake_meter - dt * 0.85f);
    if (dynamic_g > 0.40f) {
        dizzy_shake_meter += dt * (2.0f + dynamic_g * 3.8f);
    }

    // 真实手腕挥甩物理判定 (大幅甩动设备脱离墙面，闪电横跨屏幕)
    if (ai.getState() != STATE_SWING && ai.getState() != STATE_BAT_HANG) {
        if (dynamic_g > 0.70f && (millis() - last_sling_time_ms > 350)) {
            last_sling_time_ms = millis();
            dizzy_shake_meter += 1.35f; // 每次猛烈甩飞累加晕眩值
            tap_counter = 0;            // 挥甩动作立即清空敲击计数器，绝不串扰敲击动作！
            last_tap_pulse_ms = 0;

            float hx, hy;
            skeleton.getHeadPos(hx, hy);
            const SkeletonNode &head_node = skeleton.getNode(0);

            // 检查当前是否紧贴壁面
            bool on_bottom = (hy > (float)SCREEN_H - 26.0f || head_node.contact_bottom > 0.12f);
            bool on_top    = (hy < 26.0f || head_node.contact_top > 0.12f);
            bool on_left   = (hx < 26.0f || head_node.contact_left > 0.12f);
            bool on_right  = (hx > (float)SCREEN_W - 26.0f || head_node.contact_right > 0.12f);

            float dir_x = 0.0f;
            float dir_y = 0.0f;

            if (std::abs(raw_ax) > 0.20f) dir_x = (raw_ax > 0.0f) ? 1.0f : -1.0f;
            if (std::abs(raw_ay) > 0.20f) dir_y = (raw_ay < 0.0f) ? 1.0f : -1.0f;

            // 【关键壁面脱附法线弹离】贴壁时确保速度方向朝向开阔屏幕中心，100% 挣脱贴壁！
            if (on_bottom) {
                dir_y = -1.0f; // 贴在地面，甩动必定向上腾空弹起！
                if (dir_x == 0.0f) dir_x = (hx < SCREEN_W * 0.5f) ? 0.7f : -0.7f;
            } else if (on_top) {
                dir_y = 1.0f;  // 贴在顶棚，必定向下坠落脱离！
                if (dir_x == 0.0f) dir_x = (hx < SCREEN_W * 0.5f) ? 0.7f : -0.7f;
            } else if (on_left) {
                dir_x = 1.0f;  // 贴在左壁，向右弹起！
                if (dir_y == 0.0f) dir_y = -0.6f;
            } else if (on_right) {
                dir_x = -1.0f; // 贴在右壁，向左弹起！
                if (dir_y == 0.0f) dir_y = -0.6f;
            }

            float dir_len = std::sqrt(dir_x * dir_x + dir_y * dir_y);
            if (dir_len > 0.01f) {
                dir_x /= dir_len;
                dir_y /= dir_len;
            }

            float throw_speed = 190.0f + dynamic_g * 45.0f;
            if (throw_speed > 260.0f) throw_speed = 260.0f;

            skeleton.triggerSlingThrow(dir_x, dir_y, throw_speed);
            tentacles.setCreepMode(false);
            tentacles.reset();
            predator.cancelHunt(&skeleton, &prey_bugs);
            ai.triggerStartle(1.5f);
            haptics.trigger(HAPTIC_SLING);
        }
    }

    // 触发头晕吐蚊香符号判定 (摇晃累积达到 3.5 且冷却间隔 > 4.5s)
    if (dizzy_shake_meter >= 3.5f && (millis() - last_dizzy_trigger_ms > 4500)) {
        last_dizzy_trigger_ms = millis();
        dizzy_shake_meter = 0.0f;

        float hx, hy;
        skeleton.getHeadPos(hx, hy);
        float sym_x = std::max(25.0f, std::min((float)SCREEN_W - 35.0f, hx));
        float sym_y = std::max(28.0f, std::min((float)SCREEN_H - 25.0f, hy - 18.0f));

        fluid_symbols.trigger("dizzy", sym_x, sym_y, hx, hy);
        skeleton.triggerLocalBleb(0, 1.6f); // 吐出蚊香圈时头部流体喷吐动效
        ai.triggerStartle(1.2f);
        haptics.trigger(HAPTIC_TICK);
        Serial.println(">>> [SHAKE] Device shaken excessively! Spat out DIZZY (mosquito-coil) symbol! <<<");
    }

    // 1.2 高频瞬态敲击检测器 (High-Pass Jerk & Multi-Tap Detection)
    static float prev_raw_ax = 0.0f, prev_raw_ay = 0.0f, prev_raw_az = 0.0f;

    float d_ax = raw_ax - prev_raw_ax;
    float d_ay = raw_ay - prev_raw_ay;
    float d_az = raw_az - prev_raw_az;
    prev_raw_ax = raw_ax;
    prev_raw_ay = raw_ay;
    prev_raw_az = raw_az;

    float jerk_mag = std::sqrt(d_ax * d_ax + d_ay * d_ay + d_az * d_az);

    // 敲击脉冲判定：必须处于平稳低动态状态 (dynamic_g < 0.45g)，彻底排除用力挥甩设备时的误触发！
    if (dynamic_g < 0.45f && jerk_mag > 0.14f && (millis() - last_tap_pulse_ms > 60)) {
        unsigned long now_ms = millis();
        if (now_ms - last_tap_pulse_ms > 1000) {
            tap_counter = 1;
        } else {
            tap_counter++;
        }
        last_tap_pulse_ms = now_ms;

        Serial.printf("[TAP-PULSE] Triggered! jerk=%.3f -> count=%d\n", jerk_mag, tap_counter);

        // 触觉轻微敲击反响
        haptics.trigger(HAPTIC_TICK);

        if (tap_counter >= 3) {
            // 【3. 连续敲击激惹 (Multi-Tap Irritate)】
            Serial.println("[TAP-ACTION] Multi-Tap Irritate Triggered (Anger & Cyan Glow)!");
            ai.handleMultiTapIrritate(fluid_symbols, expression, physiology, skeleton);
            tap_counter = 0;
        }
    }

    // 敲击窗口结算 (处理单击与双击，520ms 舒适手感窗口)
    if (tap_counter > 0 && (millis() - last_tap_pulse_ms > 520)) {
        if (tap_counter == 2) {
            // 【1. 双击 (Double Tap)】：主动荡秋千(延长至22s) / 喷出爱心 / 问号
            Serial.println("[TAP-ACTION] Double Tap Triggered (Swing 22s / Heart / ?)");
            ai.handleDoubleTap(fluid_symbols, expression, physiology, skeleton, tentacles);
        } else if (tap_counter == 1) {
            // 【2. 单击 (Single Tap)】：睡眠时半睁眼微眯观察 / 醒着时好奇注视
            Serial.printf("[TAP-ACTION] Single Tap Triggered (sleeping=%d)\n", ai.isSleeping() ? 1 : 0);
            ai.handleSingleTap(fluid_symbols, expression, physiology);
        }
        tap_counter = 0;
    }

    // 2. 音频分析与节拍检测
    processAudioBands();
    float total_g_shake = std::max(0.0f, std::abs(raw_ax) + std::abs(raw_ay) + std::abs(raw_az) - 1.0f);
    rhythm.update(dt, total_g_shake, physiology.getAudioHigh());

    // 3. 按键与交互已在 loop() 顶部统一集中调度完毕

    // 4. 串口交互指令
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        if (cmd.startsWith("demo ") || cmd.startsWith("d ")) {
            String act = cmd.substring(cmd.indexOf(' ') + 1);
            act.trim();
            ai.requestDemoAction(act, skeleton, tentacles, physiology, expression);
        } else if (cmd.equalsIgnoreCase("peek")) {
            ai.requestDemoAction("peek", skeleton, tentacles, physiology, expression);
        } else if (cmd.equalsIgnoreCase("screenshot") || cmd.equalsIgnoreCase("s")) {
            renderer.sendScreenshotSerial();
        } else if (cmd.equalsIgnoreCase("hud")) {
            renderer.toggleHUD();
        } else if (cmd.equalsIgnoreCase("leak")) {
            renderer.triggerMindEcho(llm.getLatestNotes());
            Serial.printf(">>> [LEAK] Mind Echo Triggered: \"%s\"\n", llm.getLatestNotes());
        } else if (cmd.startsWith("symbol")) {
            String sym = cmd.substring(6);
            sym.trim();
            fluid_symbols.trigger(sym);
        } else if (cmd.equalsIgnoreCase("bug") || cmd.equalsIgnoreCase("spawn")) {
            prey_bugs.spawnBugImmediate();
            Serial.printf(">>> [BUG] Spawned new bug! Active bugs count: %d\n", prey_bugs.getActiveBugCount());
        } else if (cmd.equalsIgnoreCase("bounce")) {
            float hx, hy; skeleton.getHeadPos(hx, hy);
            ai.triggerActionState(STATE_BOUNCE, &tentacles, &skeleton, hx, hy);
            Serial.println(">>> [ACTION] Trampoline Bounce triggered!");
        } else if (cmd.equalsIgnoreCase("roll")) {
            float hx, hy; skeleton.getHeadPos(hx, hy);
            ai.triggerActionState(STATE_ROLL, &tentacles, &skeleton, hx, hy);
            Serial.println(">>> [ACTION] Sonic Roll triggered!");
        } else if (cmd.equalsIgnoreCase("dust") || cmd.equalsIgnoreCase("catch")) {
            float hx, hy; skeleton.getHeadPos(hx, hy);
            ai.triggerActionState(STATE_CATCH_DUST, &tentacles, &skeleton, hx, hy);
            Serial.println(">>> [ACTION] Glowing Dust Pounce triggered!");
        } else if (cmd.equalsIgnoreCase("ball")) {
            float hx, hy; skeleton.getHeadPos(hx, hy);
            ai.triggerActionState(STATE_BALL_PLAY, &tentacles, &skeleton, hx, hy);
            Serial.println(">>> [ACTION] Ball Juggling triggered!");
        } else if (cmd.equalsIgnoreCase("swing")) {
            float hx, hy; skeleton.getHeadPos(hx, hy);
            ai.triggerActionState(STATE_SWING, &tentacles, &skeleton, hx, hy);
            Serial.println(">>> [ACTION] Ceiling Swing triggered!");
        } else if (cmd.equalsIgnoreCase("drive") || cmd.equalsIgnoreCase("neural") || cmd.equalsIgnoreCase("n")) {
            ai.getNeuralCore().printDebugSummary();
        } else if (cmd.startsWith("stim ") || cmd.startsWith("stim")) {
            String arg = cmd.substring(4);
            arg.trim();
            if (arg.equalsIgnoreCase("shake")) {
                ai.getNeuralCore().triggerSuddenMotion(1.5f);
                Serial.println(">>> [STIM] Injected Violent Shake (threat/sensitization)!");
            } else if (arg.equalsIgnoreCase("sound")) {
                ai.getNeuralCore().triggerLoudSound(1.2f);
                Serial.println(">>> [STIM] Injected Loud Sound!");
            } else {
                ai.getNeuralCore().triggerTouchContact(1.0f);
                Serial.println(">>> [STIM] Injected Touch Contact (habituation test)!");
            }
        } else if (cmd.equalsIgnoreCase("theme")) {
            renderer.nextTheme();
        } else if (cmd.equalsIgnoreCase("crack")) {
            float hx, hy; skeleton.getHeadPos(hx, hy);
            renderer.triggerGlassImpact(hx, hy);
            haptics.trigger(HAPTIC_SPLAT);
            metaballs.triggerSpikeBurst(8, 1.5f);
        }
    }

    // 5. LLM "母星"意识系统极低频异步共鸣 (清醒 30 分钟 / 睡眠 45 分钟，行为与情绪决策已完全交由本地小模型实时处理)
    bool is_sleeping = ai.isSleeping();
    unsigned long llm_interval = is_sleeping ? 2700000UL : 1800000UL; // 睡时 45 分钟，清醒时 30 分钟
    if (millis() - last_llm_request_ms >= llm_interval) {
        last_llm_request_ms = millis();
        const VenomStudentOutput &stu_out = ai.getStudentNet().getLastOutput();
        char local_summary[32];
        if (stu_out.valid) {
            snprintf(local_summary, sizeof(local_summary), "%s/%s",
                     VENOM_EMOTION_NAMES[stu_out.emotion], VENOM_DESIRE_NAMES[stu_out.desire]);
        } else {
            strncpy(local_summary, is_sleeping ? "klyntar_dream" : "calm", sizeof(local_summary) - 1);
            local_summary[sizeof(local_summary) - 1] = '\0';
        }
        llm.requestConsciousnessUpdate(physiology.getEnergy(), physiology.getStress(),
                                       physiology.getCuriosity(), physiology.getComfort(),
                                       physiology.getAttachment(), ai.getStateName(),
                                       local_summary, is_sleeping);
    }

    ConsciousnessStateV3 v3_state = llm.getLatestState();
    if (v3_state.has_new_update) {
        relationship.applyDeltas(v3_state.trust_delta, v3_state.resentment_delta, v3_state.social_openness);
    }
    static char last_student_notes[160] = "";
    int mon_id = -1;
    const char *mon_text = nullptr;
    if (ai.getMutableStudentNet().consumeMonologue(mon_id, mon_text)) {
        strncpy(last_student_notes, mon_text, sizeof(last_student_notes) - 1);
        last_student_notes[sizeof(last_student_notes) - 1] = '\0';
        v3_state.has_new_update = true;
        Serial.printf("[StudentNet Monologue #%d] \"%s\"\n", mon_id, mon_text);
    }
    if (last_student_notes[0] != '\0') {
        strncpy(v3_state.notes, last_student_notes, sizeof(v3_state.notes) - 1);
        v3_state.notes[sizeof(v3_state.notes) - 1] = '\0';
    }

    // 6. 生理与关系系统更新
    physiology.update(dt, total_g_shake, is_upside_down, btn_a_pressed);
    relationship.update(dt, total_g_shake, (physiology.getStress() < 0.2f));

    // 7. 非语言表达层与液态符号系统更新
    expression.update(dt, v3_state, physiology, relationship, rhythm, fluid_symbols, skeleton, is_upside_down);
    fluid_symbols.update(dt);

    // 8. 毒液头部物理坐标与流体墨迹擦除
    float hx, hy;
    skeleton.getHeadPos(hx, hy);
    fluid_symbols.wipePoints(hx, hy, 22.0f);

    // 7.1 音乐规律节拍感知与流体水墨音符喷射 (♪ / ♫)
    if (rhythm.checkAndConsumeMusicNoteEvent() && !fluid_symbols.hasActiveSymbol() && !is_sleeping) {
        float sym_x = (hx < SCREEN_W * 0.5f) ? (hx + 30.0f + (rand() % 20)) : (hx - 30.0f - (rand() % 20));
        sym_x = std::max(25.0f, std::min((float)SCREEN_W - 25.0f, sym_x));
        float sym_y = (hy > 60.0f) ? (hy - 32.0f) : (hy + 28.0f);
        sym_y = std::max(22.0f, std::min((float)SCREEN_H - 22.0f, sym_y));

        const char *note_type = (rand() % 2 == 0) ? "music" : "music_double";
        fluid_symbols.trigger(note_type, sym_x, sym_y, hx, hy);
        skeleton.triggerLocalBleb(0, 1.4f); // 吐出音符时头部微喷动效
        haptics.trigger(HAPTIC_TICK);
    }

    // 8.1 活体小虫子生态与捕食进食系统更新 (睡觉时绝对停止捕食)
    prey_bugs.update(dt, hx, hy);
    predator.update(dt, prey_bugs, skeleton, physiology, metaballs, is_sleeping);

    // 9. AI 行为状态机更新 (注入猎物注视感知与流体墨迹符号系统)
    ai.updateSensors(raw_ax, raw_ay, raw_az, physiology, btn_a_pressed, &skeleton, &tentacles);
    ai.update(dt, skeleton, metaballs, tentacles, physiology, relationship, expression, v3_state, &prey_bugs, &fluid_symbols);

    // 9.1 暴躁撞击屏幕玻璃破裂事件消费 (Stage 1 -> 2 -> 3 破洞 + 触手穿出)
    float glass_hx, glass_hy;
    if (ai.checkAndConsumeGlassImpactEvent(glass_hx, glass_hy)) {
        renderer.triggerGlassImpact(glass_hx, glass_hy);
        haptics.trigger(HAPTIC_SPLAT);
        metaballs.triggerSpikeBurst(8, 1.5f);

        // 同步触发 Impact Physics 物理撞击形变与回弹
        float cx, cy;
        skeleton.getCenterPos(cx, cy);
        float dx = glass_hx - cx;
        float dy = glass_hy - cy;
        if (std::abs(dx) < 1.0f && std::abs(dy) < 1.0f) {
            dx = 0.0f;
            dy = -1.0f;
        }
        impact_physics.trigger(dx, dy, glass_hx, glass_hy, 1.25f);
    }

    // 9.2 更新撞击物理状态机 (PREPARE -> CHARGING -> IMPACT -> COMPRESSION -> REBOUND -> SETTLE)
    impact_physics.update(dt, skeleton, &metaballs);

    // 9.3 消费撞击接触事件，事件驱动生成程序化玻璃裂纹与显示器故障
    ImpactEvent hit_ev;
    if (impact_physics.checkAndConsumeContactEvent(hit_ev)) {
        crack_system.onImpact(hit_ev);
        display_glitch.trigger(hit_ev);
        glass_breach.onImpact(hit_ev, crack_system);
        breach_behavior.notifyImpact();
    }
    crack_system.update(dt);
    display_glitch.update(dt);
    glass_breach.update(dt);
    tendril_breakthrough.update(dt, skeleton, glass_breach, ai.isStartled());
    breach_behavior.update(dt, ai, skeleton, crack_system, glass_breach, impact_physics, tendril_breakthrough);

    // 10. 骨架动力学更新 (注入低频重音脉动、节拍鼓包与音乐听歌点头律动)
    float crawl_bx, crawl_by;
    ai.getCrawlBias(crawl_bx, crawl_by);
    float spec_bands[5];
    for (int b = 0; b < 5; ++b) spec_bands[b] = physiology.getSmoothedSpectrumBand(b);

    float dynamic_resp = ai.getRespiration();
    if (rhythm.isMusicPlaying() && !is_sleeping) {
        // 随音乐节拍相位产生自然弹性的听歌点头律动 (Head-bobbing Groove)
        dynamic_resp += std::sin(rhythm.getBeatPhase() * 6.28318f) * 0.12f;
    }

    skeleton.update(dt, gx, gy, crawl_bx, crawl_by,
                    physiology.getNeuroTension(), physiology.getSpikeIntensity(),
                    dynamic_resp, is_upside_down,
                    spec_bands,
                    &ai.getMotorIntent(),
                    &impact_physics);

    // 10.1 撞击“啪嗒”事件检测与触觉/飞溅联动 (Sticky Splat Feedback)
    float imp_spd, hit_x, hit_y;
    if (skeleton.checkAndConsumeImpactEvent(imp_spd, hit_x, hit_y)) {
        if (ai.getState() != STATE_SWING && ai.getState() != STATE_BAT_HANG) {
            // “啪嗒”拍在玻璃上的黏性软泥微震反馈
            haptics.trigger(HAPTIC_SPLAT);
            // 瞬间向外爆射 6 根应力尖刺
            metaballs.triggerSpikeBurst(6, 1.35f);
            // 飞溅 3 颗微小黏液滴
            for (int k = 0; k < 3; ++k) {
                float sp_vx = ((rand() % 80) - 40) * 0.08f;
                float sp_vy = ((rand() % 80) - 40) * 0.08f;
                metaballs.spawnDroplet(hit_x + sp_vx * 2.0f, hit_y + sp_vy * 2.0f, sp_vx, sp_vy, 2.5f, true);
            }
            // 边缘高速撞击同步触发 Display Glitch（阈值由 config.h 控制）
            if (imp_spd >= GLITCH_EDGE_SPEED_THRESHOLD) {
                ImpactSurface edge = FRONT_SURFACE;
                if (hit_x <= 24.0f) edge = LEFT_EDGE;
                else if (hit_x >= (float)SCREEN_W - 24.0f) edge = RIGHT_EDGE;
                else if (hit_y <= 20.0f) edge = TOP_EDGE;
                else if (hit_y >= (float)SCREEN_H - 20.0f) edge = BOTTOM_EDGE;
                if (edge != FRONT_SURFACE) {
                    float glitch_str = std::max(0.4f, std::min(2.0f, (imp_spd - (GLITCH_EDGE_SPEED_THRESHOLD - 20.0f)) / 70.0f));
                    display_glitch.triggerEdge(edge, (int16_t)hit_x, (int16_t)hit_y, glitch_str);
                }
            }
        }
    }

    // 11. Voronoi 细胞与标量场（含符号粒子融合）更新
    float look_x, look_y;
    ai.getLookTarget(look_x, look_y);
    bool is_stealth = (ai.getState() == STATE_PEEK || ai.getState() == STATE_CREEP);
    voronoi.update(dt, skeleton, physiology, look_x, look_y, is_sleeping, is_stealth);
    metaballs.update(dt, skeleton, gx, gy, physiology);
    float ball_x = -1.0f, ball_y = -1.0f, ball_r = 0.0f;
    if (ai.hasActiveBall()) {
        ai.getBallPos(ball_x, ball_y, ball_r);
    }
    metaballs.computeField(skeleton, physiology, fluid_symbols, gx, gy, ball_x, ball_y, ball_r);

    // 12. 触手与眼睛系统更新
    tentacles.update(dt, skeleton, physiology, is_upside_down, is_sleeping);
    eye.update(dt, skeleton, physiology, look_x, look_y, ai.isSleeping(), ai.isSleepPeeking());

    // 13. 渲染输出 (包含小虫子与捕食进食视觉)
    saveVenomStateIfNeeded();
    renderer.render(skeleton, metaballs, eye, tentacles, ai, physiology,
                    voronoi, fluid_symbols, relationship, expression, v3_state, current_fps,
                    &prey_bugs, &predator);
    crack_system.draw(canvas);
    tendril_breakthrough.drawBackground(canvas);
    glass_breach.draw(canvas);
    tendril_breakthrough.drawForeground(canvas);
    display_glitch.apply(canvas);
    impact_physics.drawDebug(canvas);
    breach_behavior.drawDebug(canvas);
    canvas.pushSprite(0, 0);

    delay(2);
}
