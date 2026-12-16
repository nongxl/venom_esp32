#pragma once
#include <Arduino.h>
#include <M5GFX.h>
#include "config.h"

class SkeletonSystem;
class MetaballSystem;
class TentacleRenderer;

// 撞击物理系统总开关与调试开关
#ifndef IMPACT_PHYSICS_ENABLED
#define IMPACT_PHYSICS_ENABLED true
#endif

#ifndef IMPACT_DEBUG
#define IMPACT_DEBUG false
#endif

// 撞击状态机：PREPARE -> CHARGING -> IMPACT(STRIKE) -> COMPRESSION -> REBOUND -> SETTLE -> COMPLETE(NONE)
enum ImpactPhase {
    IMPACT_NONE = 0,
    IMPACT_PREPARE,
    IMPACT_CHARGING,
    IMPACT_STRIKE,
    IMPACT_COMPRESSION,
    IMPACT_REBOUND,
    IMPACT_SETTLE
};

// 碰撞表面类型（Phase 3 边缘撞击扩展）
enum ImpactSurface {
    FRONT_SURFACE = 0,
    LEFT_EDGE,
    RIGHT_EDGE,
    TOP_EDGE,
    BOTTOM_EDGE
};

// 虚拟屏幕碰撞事件
struct ImpactEvent {
    float dir_x = 0.0f;
    float dir_y = 0.0f;
    float contact_x = 120.0f;
    float contact_y = 67.5f;

    float impulse = 0.0f;
    float contact_radius = 48.0f;
    float compression = 0.0f;
    ImpactSurface surface = FRONT_SURFACE;

    bool active = false;
};

// 可配置的撞击时间与物理参数
struct ImpactConfig {
    float prepare_dur  = 0.12f;
    float charge_dur   = 0.16f;
    float strike_dur   = 0.10f;
    float compress_dur = 0.18f;
    float rebound_dur  = 0.22f;
    float settle_dur   = 0.38f;
    float cooldown_dur = 1.80f;

    float max_node_speed = 260.0f;   // 防止数值发散的速度上限
    float base_contact_radius = 48.0f;
    float max_compression = 0.42f;   // 最大局部压缩比例
    float lateral_bulge = 0.36f;     // 横向扩张比例（保持体积感）
};

// 单节点局部形变输出（由 SkeletonSystem 读取并叠加）
struct ImpactNodeDeform {
    float scale_x = 1.0f;
    float scale_y = 1.0f;
    float offset_x = 0.0f;
    float offset_y = 0.0f;
    float influence = 0.0f;
};

class ImpactPhysics {
public:
    ImpactPhysics();

    void init();
    void reset();

    // 独立启用/关闭与调试开关
    void setEnabled(bool en) { enabled = en; if (!en) reset(); }
    bool isEnabled() const { return enabled; }
    void setDebug(bool dbg) { debug_mode = dbg; }
    bool isDebug() const { return debug_mode; }

    // 外部行为系统发起撞击
    bool trigger(float dir_x, float dir_y, float contact_x, float contact_y, float impulse_strength = 1.0f);
    bool canTrigger() const { return enabled && phase == IMPACT_NONE && cooldown_timer <= 0.0f; }
    bool isActive() const { return enabled && phase != IMPACT_NONE; }

    // 每帧更新（在 SkeletonSystem::update 之前或内部调用）
    void update(float dt, SkeletonSystem &skeleton, MetaballSystem *metaballs = nullptr);

    // 获取指定节点的局部形变
    const ImpactNodeDeform& getNodeDeform(int idx) const;

    // 获取当前虚拟深度 (1.0 = 正常平面, 0.0 = 紧贴屏幕)
    float getVirtualZ() const { return virtual_z; }
    ImpactPhase getPhase() const { return phase; }
    const char* getPhaseName() const;
    const ImpactEvent& getEvent() const { return current_event; }
    ImpactConfig& getConfig() { return config; }

    // 调试信息绘制（不影响正式模式渲染）
    void drawDebug(M5Canvas &canvas) const;

    // 接触瞬间事件消费接口（供 Phase 2 CrackSystem 订阅）
    bool checkAndConsumeContactEvent(ImpactEvent &out_event) {
        if (!contact_event_pending) return false;
        contact_event_pending = false;
        out_event = current_event;
        return true;
    }

private:
    bool enabled = IMPACT_PHYSICS_ENABLED;
    bool debug_mode = IMPACT_DEBUG;

    ImpactPhase phase = IMPACT_NONE;
    float phase_timer = 0.0f;
    float cooldown_timer = 0.0f;

    float virtual_z = 1.0f;
    float current_compression = 0.0f;
    float current_deform_intensity = 0.0f;
    bool strike_impulse_applied = false;
    bool rebound_impulse_applied = false;
    bool contact_event_pending = false;

    ImpactEvent current_event;
    ImpactConfig config;
    ImpactNodeDeform node_deforms[SKELETON_NODE_COUNT];

    void enterPhase(ImpactPhase next_phase);
    static float smoothFalloff(float dist, float radius);
};
