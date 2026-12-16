#pragma once
#include <Arduino.h>
#include <M5GFX.h>
#include "config.h"
#include "ImpactPhysics.h"

#ifndef DISPLAY_GLITCH_DEBUG
#define DISPLAY_GLITCH_DEBUG false
#endif

static constexpr int MAX_GLITCH_EVENTS = 4;

enum GlitchPhase {
    GLITCH_IDLE = 0,
    GLITCH_TRIGGERED,
    GLITCH_PROPAGATING,
    GLITCH_PEAK,
    GLITCH_RECOVERING
};

struct GlitchEvent {
    bool active = false;
    ImpactSurface edge = FRONT_SURFACE;
    GlitchPhase phase = GLITCH_IDLE;

    float intensity = 0.0f;
    float elapsed = 0.0f;
    float duration = 0.35f;

    int16_t impact_x = 120;
    int16_t impact_y = 67;
    int16_t max_displacement = 12;
};

struct GlitchConfig {
    float mild_threshold   = 0.65f;
    float medium_threshold = 1.05f;
    float severe_threshold = 1.45f;
    float base_duration    = 0.34f;
    int16_t max_shift_px   = 18;
};

class DisplayGlitch {
public:
    DisplayGlitch();

    void init();
    void reset();

    void setDebug(bool dbg) { debug_mode = dbg; }
    bool isDebug() const { return debug_mode; }

    // 由 ImpactEvent 或边缘碰撞直接触发
    void trigger(const ImpactEvent &ev);
    void triggerEdge(ImpactSurface edge, int16_t x, int16_t y, float impulse);

    void update(float dt);

    // 直接在现有 M5Canvas RGB565 缓冲上应用四种故障效果（零额外全屏显存）
    void apply(M5Canvas &canvas) const;

    int getActiveCount() const;
    float getCumulativeIntensity() const { return cumulative_intensity; }
    GlitchConfig& getConfig() { return config; }

private:
    GlitchEvent events[MAX_GLITCH_EVENTS];
    GlitchConfig config;
    float cumulative_intensity = 0.0f;
    bool debug_mode = DISPLAY_GLITCH_DEBUG;

    float calculatePropagation(const GlitchEvent &ev, int16_t y) const;
    const char* getEdgeName(ImpactSurface edge) const;
};
