#pragma once
#include <Arduino.h>
#include <M5GFX.h>
#include "config.h"
#include "ImpactPhysics.h"

#ifndef CRACK_DEBUG
#define CRACK_DEBUG false
#endif

static constexpr int MAX_CRACK_SEGMENTS = 320;
static constexpr int MAX_CRACK_NETWORKS = 16;

struct CrackPoint {
    int16_t x = 0;
    int16_t y = 0;
};

struct CrackSegment {
    CrackPoint start;
    CrackPoint end;
    uint8_t width = 1;      // 1 或 2 像素
    uint8_t layer = 1;      // 0: 中心短裂纹, 1: 主裂纹, 2: 次级分支, 3: 三级短分支
    uint8_t intensity = 180;// 亮度 0..255
    uint8_t network_id = 0; // 所属裂纹网络
    float appear_t = 0.0f;  // 0.0~1.0 生长动画出现时机
};

struct CrackNetwork {
    CrackPoint origin;
    float energy = 0.0f;
    uint16_t first_segment = 0;
    uint16_t segment_count = 0;
    float anim_progress = 0.0f;
    float anim_duration = 0.18f;
};

class CrackSystem {
public:
    CrackSystem();

    void init();
    void reset();

    void setDebug(bool dbg) { debug_mode = dbg; }
    bool isDebug() const { return debug_mode; }

    // 事件驱动：仅在 ImpactEvent 接触瞬间调用
    void onImpact(const ImpactEvent &ev);

    // 仅推进生长动画进度，不重算几何
    void update(float dt);

    // 绘制已生成的稳定裂纹
    void draw(M5Canvas &canvas) const;

    // 为后续 Phase 3 / Phase 4 预留的查询接口
    uint16_t getSegmentCount() const { return segment_count; }
    uint8_t  getNetworkCount() const { return network_count; }
    float    getTotalDamage() const { return total_damage; }
    float    getDamageAt(float x, float y) const;
    float    getLocalCrackDensity(float x, float y, float radius = 36.0f) const;
    bool     hasCrackNear(float x, float y, float radius = 24.0f) const;

private:
    CrackSegment segments[MAX_CRACK_SEGMENTS];
    CrackNetwork networks[MAX_CRACK_NETWORKS];

    uint16_t segment_count = 0;
    uint8_t  network_count = 0;
    float    total_damage = 0.0f;
    bool     debug_mode = CRACK_DEBUG;

    bool addSegment(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                    uint8_t width, uint8_t layer, uint8_t intensity,
                    uint8_t net_id, float appear_t);
    bool isNearExistingSegment(int16_t x0, int16_t y0, int16_t x1, int16_t y1, float min_dist) const;
    void tryConnectNearbyNetworks(int16_t ox, int16_t oy, uint8_t net_id, float energy);
};
