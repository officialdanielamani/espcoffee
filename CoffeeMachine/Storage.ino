// Storage.ino — Load and save config using ESP32 Preferences (NVS)

// ── Load ──
void loadSettings() {
    prefs.begin("coffee", false);

    // Brew
    brewCfg.tempBrew    = prefs.getFloat("bTmp",  brewCfg.tempBrew);
    brewCfg.tempSteam   = prefs.getFloat("sTmp",  brewCfg.tempSteam);
    brewCfg.rangeOK     = prefs.getFloat("range", brewCfg.rangeOK);
    brewCfg.preInfuse   = prefs.getFloat("pre",   brewCfg.preInfuse);
    brewCfg.delayInfuse = prefs.getFloat("dly",   brewCfg.delayInfuse);
    brewCfg.infuse      = prefs.getFloat("inf",   brewCfg.infuse);
    brewCfg.manualBypass= prefs.getBool ("mByp",  brewCfg.manualBypass);

    // PID
    pidCfg.P = prefs.getFloat("pidP", pidCfg.P);
    pidCfg.I = prefs.getFloat("pidI", pidCfg.I);
    pidCfg.D = prefs.getFloat("pidD", pidCfg.D);

    // Auto
    autoCfg.mode     = prefs.getInt  ("aMode",  autoCfg.mode);
    autoCfg.targetML = prefs.getFloat("aML",    autoCfg.targetML);
    autoCfg.targetWt = prefs.getFloat("aWt",    autoCfg.targetWt);

    // Safety
    safetyCfg.idleTimeout  = prefs.getInt  ("idleT",  safetyCfg.idleTimeout);
    safetyCfg.pidTimeout   = prefs.getInt  ("pidT",   safetyCfg.pidTimeout);
    safetyCfg.maxTemp      = prefs.getFloat("maxT",   safetyCfg.maxTemp);
    safetyCfg.steamTimeout = prefs.getInt  ("stmT",   safetyCfg.steamTimeout);
    safetyCfg.waterBypass  = prefs.getBool ("wByp",   safetyCfg.waterBypass);
    safetyCfg.dualMode     = prefs.getInt  ("dMode",  safetyCfg.dualMode);
    safetyCfg.offsetP1     = prefs.getFloat("off1",   safetyCfg.offsetP1);
    safetyCfg.offsetP2     = prefs.getFloat("off2",   safetyCfg.offsetP2);
    safetyCfg.diffRange    = prefs.getFloat("diff",   safetyCfg.diffRange);

#ifdef ENABLE_WEIGHT_SENSOR
    weightCfg.targetWeight = prefs.getFloat("wTgt", weightCfg.targetWeight);
    weightCfg.calibFactor  = prefs.getFloat("wCal", weightCfg.calibFactor);
#endif
#ifdef ENABLE_FLOW_SENSOR
    flowCfg.targetML    = prefs.getFloat("fTgt", flowCfg.targetML);
    flowCfg.calibFactor = prefs.getFloat("fCal", flowCfg.calibFactor);
#endif

    prefs.end();
#ifdef ENABLE_DEBUG
    Serial.println("Settings loaded");
#endif
}

// ── Save ──
void saveAllSettings() {
    prefs.begin("coffee", false);

    prefs.putFloat("bTmp",  brewCfg.tempBrew);
    prefs.putFloat("sTmp",  brewCfg.tempSteam);
    prefs.putFloat("range", brewCfg.rangeOK);
    prefs.putFloat("pre",   brewCfg.preInfuse);
    prefs.putFloat("dly",   brewCfg.delayInfuse);
    prefs.putFloat("inf",   brewCfg.infuse);
    prefs.putBool ("mByp",  brewCfg.manualBypass);

    prefs.putFloat("pidP",  pidCfg.P);
    prefs.putFloat("pidI",  pidCfg.I);
    prefs.putFloat("pidD",  pidCfg.D);

    prefs.putInt  ("aMode", autoCfg.mode);
    prefs.putFloat("aML",   autoCfg.targetML);
    prefs.putFloat("aWt",   autoCfg.targetWt);

    prefs.putInt  ("idleT", safetyCfg.idleTimeout);
    prefs.putInt  ("pidT",  safetyCfg.pidTimeout);
    prefs.putFloat("maxT",  safetyCfg.maxTemp);
    prefs.putInt  ("stmT",  safetyCfg.steamTimeout);
    prefs.putBool ("wByp",  safetyCfg.waterBypass);
    prefs.putInt  ("dMode", safetyCfg.dualMode);
    prefs.putFloat("off1",  safetyCfg.offsetP1);
    prefs.putFloat("off2",  safetyCfg.offsetP2);
    prefs.putFloat("diff",  safetyCfg.diffRange);

#ifdef ENABLE_WEIGHT_SENSOR
    prefs.putFloat("wTgt",  weightCfg.targetWeight);
    prefs.putFloat("wCal",  weightCfg.calibFactor);
#endif
#ifdef ENABLE_FLOW_SENSOR
    prefs.putFloat("fTgt",  flowCfg.targetML);
    prefs.putFloat("fCal",  flowCfg.calibFactor);
#endif

    prefs.end();
    showSaved();
}

// ── Reset sections ──
void resetTemp() {
    brewCfg = BrewConfig();  // restore defaults
    // keep manualBypass
    saveAllSettings();
}

void resetBrew() {
    BrewConfig def;
    brewCfg.preInfuse    = def.preInfuse;
    brewCfg.delayInfuse  = def.delayInfuse;
    brewCfg.infuse       = def.infuse;
    brewCfg.manualBypass = def.manualBypass;
    saveAllSettings();
}

void resetAuto() {
    autoCfg = AutoConfig();
    saveAllSettings();
}

void resetPID() {
    pidCfg = PIDConfig();
    saveAllSettings();
}

void resetSafety() {
    safetyCfg = SafetyConfig();
    saveAllSettings();
}

#ifdef ENABLE_WEIGHT_SENSOR
void resetWeight() {
    weightCfg = WeightConfig();
    saveAllSettings();
}
#endif

#ifdef ENABLE_FLOW_SENSOR
void resetFlow() {
    flowCfg = FlowConfig();
    saveAllSettings();
}
#endif

void resetAll() {
    prefs.begin("coffee", false);
    prefs.clear();
    prefs.end();
    brewCfg    = BrewConfig();
    pidCfg     = PIDConfig();
    autoCfg    = AutoConfig();
    safetyCfg  = SafetyConfig();
#ifdef ENABLE_WEIGHT_SENSOR
    weightCfg  = WeightConfig();
#endif
#ifdef ENABLE_FLOW_SENSOR
    flowCfg    = FlowConfig();
#endif
    showSaved();
}
