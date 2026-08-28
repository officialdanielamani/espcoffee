// Sensors.ino — Temperature sensor reads and probe mode calculations

void readSensors(unsigned long now) {
    if (now - tSensor < 500UL) return;
    tSensor = now;

    readProbe1();
#ifdef ENABLE_DUAL_PROBE
    readProbe2();
#endif
    calcProbeValues();
}

// ── Probe reads ──
void readProbe1() {
    float t = sensor1.temperature(RTD_NOMINAL, RTD_RREF);
    uint8_t fault = sensor1.readFault();
    if (fault == 0) {
        rawA = t;
    } else {
        sensor1.clearFault();
#ifdef ENABLE_DEBUG
        Serial.printf("Probe1 fault: 0x%02X\n", fault);
#endif
    }
}

#ifdef ENABLE_DUAL_PROBE
void readProbe2() {
    float t = sensor2.temperature(RTD_NOMINAL, RTD_RREF);
    uint8_t fault = sensor2.readFault();
    if (fault == 0) {
        rawB = t;
    } else {
        sensor2.clearFault();
#ifdef ENABLE_DEBUG
        Serial.printf("Probe2 fault: 0x%02X\n", fault);
#endif
    }
}
#endif

// ── Probe mode calculation ──
void calcProbeValues() {
    float a = rawA + safetyCfg.offsetP1;

#ifdef ENABLE_DUAL_PROBE
    float b = rawB + safetyCfg.offsetP2;
    float diff = fabsf(a - b);

    if (safetyCfg.dualMode == PROBE_MODE_B) {
        // B: Independent — probe1=brew, probe2=steam
        tempBrew  = a;
        tempSteam = b;
        dualDiffErr = false;
    } else {
        // C: Safety — both read; error if diff too large
        if (diff > safetyCfg.diffRange) {
            dualDiffErr = true;
        } else {
            dualDiffErr = false;
            tempBrew  = a;
            tempSteam = a;  // single boiler, same temp for both
        }
    }
    dispA = roundf(a * 10.0f) / 10.0f;
    dispB = roundf(b * 10.0f) / 10.0f;
#else
    // A: Single probe
    tempBrew  = a;
    tempSteam = a;
    dualDiffErr = false;
    dispA = roundf(a * 10.0f) / 10.0f;
    dispB = 0.0f;
#endif

    pidIn = steamMode ? (double)tempSteam : (double)tempBrew;
}
