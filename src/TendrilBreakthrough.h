#pragma once
#include <Arduino.h>
#include <M5GFX.h>
#include "config.h"
#include "SkeletonSystem.h"
#include "GlassBreach.h"

#ifndef TENDRIL_BREAKTHROUGH_DEBUG
#define TENDRIL_BREAKTHROUGH_DEBUG false
#endif

static constexpr int MAX_BREAKTHROUGH_TENDRILS = 2;
static constexpr int TENDRIL_SEGMENTS = 8;

enum BreakthroughState {
    TB_IDLE = 0,
    TB_APPROACHING,
    TB_CONTACTING,
    TB_ENTERING,
    TB_EMERGING,
    TB_EXTENDING,
    TB_WITHDRAWING,
    TB_RETURNING
};

struct BreakthroughNode {
    float x = 120.0f;
    float y = 67.5f;
    float z = -1.0f; // <0: 屏幕后方, 0: 屏幕表面, >0: 屏幕前方
};

struct BreakthroughTendril {
    bool active = false;
    BreakthroughState state = TB_IDLE;
    int hole_idx = -1;
    float state_timer = 0.0f;
    float wave_phase = 0.0f;
    float reach_progress = 0.0f; // 0.0 ~ 1.0
    float target_offset_x = 0.0f;
    float target_offset_y = 0.0f;
    BreakthroughNode nodes[TENDRIL_SEGMENTS];
};

class TendrilBreakthrough {
public:
    TendrilBreakthrough();

    void init();
    void reset();

    void setDebug(bool dbg) { debug_mode = dbg; }
    bool isDebug() const { return debug_mode; }

    // 自动检测有效破洞并驱动穿屏状态机
    void update(float dt, const SkeletonSystem &skeleton, const GlassBreach &breach, bool is_agitated = false);

    // 分段渲染：先绘制 Z <= 0 的后景部分，在 GlassBreach 之后再绘制 Z > 0 的前景部分
    void drawBackground(M5Canvas &canvas) const;
    void drawForeground(M5Canvas &canvas) const;

    int getActiveCount() const;

private:
    BreakthroughTendril tendrils[MAX_BREAKTHROUGH_TENDRILS];
    float trigger_cooldown = 0.0f;
    bool debug_mode = TENDRIL_BREAKTHROUGH_DEBUG;

    const char* getStateName(BreakthroughState st) const;
    void drawSegment(M5Canvas &canvas, float x0, float y0, float z0, float x1, float y1, float z1, float base_r, bool is_fg) const;
};
