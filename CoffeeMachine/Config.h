#pragma once
#include <Arduino.h>

// ── Probe modes (used by safetyCfg.dualMode) ──
#define PROBE_MODE_B  1   // Dual Independent: probe1=brew, probe2=steam
#define PROBE_MODE_C  2   // Dual Safety: diff check, shutdown on big gap

// ── Error codes ──
#define ERR_NONE           0
#define ERR_PID_TIMEOUT    1
#define ERR_BREW_RANGE     2   // info: not in brew range
#define ERR_STEAM_RANGE    3   // info: not in steam range
#define ERR_OVERHEAT       4
#define ERR_HIBERNATE      5   // idle timeout
#define ERR_WATER          6
#define ERR_DUAL_DIFF      7
#define ERR_WEIGHT_SENSOR  8
#define ERR_FLOW_SENSOR    9

// ── Config structs with defaults ──
struct BrewConfig {
    float tempBrew    = 96.0f;
    float tempSteam   = 138.0f;
    float rangeOK     = 3.0f;
    float preInfuse   = 3.0f;
    float delayInfuse = 3.0f;
    float infuse      = 20.0f;
    bool  manualBypass = false;
};

struct PIDConfig {
    float P = 2.5f;
    float I = 5.0f;
    float D = 1.2f;
};

struct AutoConfig {
    int   mode      = 0;      // 0=time, future: 1=ml, 2=weight
    float targetML  = 30.0f;  // requires ENABLE_FLOW_SENSOR
    float targetWt  = 36.0f;  // requires ENABLE_WEIGHT_SENSOR
};

struct SafetyConfig {
    int   idleTimeout  = 10;    // minutes (1-15)
    int   pidTimeout   = 3;     // minutes (1-5)
    float maxTemp      = 155.0f;// (140-170)
    int   steamTimeout = 3;     // minutes (1-8)
    bool  waterBypass  = true;
    int   dualMode     = PROBE_MODE_B;
    float offsetP1     = 0.0f;  // probe1 offset -10..+10
    float offsetP2     = 0.0f;  // probe2 offset -10..+10
    float diffRange    = 12.0f; // max diff before error (1-30)
};

#ifdef ENABLE_WEIGHT_SENSOR
struct WeightConfig {
    float targetWeight = 36.0f;
    float calibFactor  = 1.0f;
};
#endif

#ifdef ENABLE_FLOW_SENSOR
struct FlowConfig {
    float targetML    = 30.0f;
    float calibFactor = 1.0f;
};
#endif
