// Safety.ino — Error detection, idle timeout, water sensor

// Called every 1s from loop
void checkErrors(unsigned long now) {
    // Overheat: any probe above max
    float maxRead = dispA;
#ifdef ENABLE_DUAL_PROBE
    if (dispB > maxRead) maxRead = dispB;
#endif
    if (maxRead >= safetyCfg.maxTemp) {
        triggerError(ERR_OVERHEAT);
        return;
    }

    // PID timeout: can't reach temperature within pidTimeout minutes
    if (pidEnabled && tPIDStart > 0) {
        if (isTempReady()) {
            tPIDStart = now;  // reset timer while in range
        } else {
            unsigned long elapsed = (now - tPIDStart) / 60000UL;
            if (elapsed >= (unsigned long)safetyCfg.pidTimeout) {
                triggerError(ERR_PID_TIMEOUT);
                return;
            }
        }
    }

    // Idle timeout: no button press in idleTimeout minutes
    if (!isRunning && !steamMode) {
        unsigned long idleMin = (now - tIdle) / 60000UL;
        if (idleMin >= (unsigned long)safetyCfg.idleTimeout) {
            dimmer.setPower(0);
            setPump(false);
            errCode = ERR_HIBERNATE;
            return;
        }
    }

    // Steam timeout
    if (steamMode && tSteam > 0) {
        unsigned long steamMin = (now - tSteam) / 60000UL;
        if (steamMin >= (unsigned long)safetyCfg.steamTimeout) {
            steamMode = false;
            tSteam = 0;
        }
    }

#ifdef ENABLE_WATER_SENSOR
    checkWater();
#endif
#ifdef ENABLE_WEIGHT_SENSOR
    checkWeightSensor();
#endif

#ifdef ENABLE_DUAL_PROBE
    if (dualDiffErr && safetyCfg.dualMode == PROBE_MODE_C) {
        triggerError(ERR_DUAL_DIFF);
        return;
    }
#endif

    // Clear info-only errors if conditions resolved
    if (errCode == ERR_BREW_RANGE && isTempReady()) errCode = ERR_NONE;
    if (errCode == ERR_STEAM_RANGE && isTempReady()) errCode = ERR_NONE;
}

void triggerError(int code) {
    isRunning = false;
    setPump(false);
    stopHeater();
    errCode = code;
}

#ifdef ENABLE_WEIGHT_SENSOR
void checkWeightSensor() {
    // HX711 DATA pin goes LOW when a reading is ready; stays HIGH if absent
    bool ok = scale.is_ready();
    if (!ok) {
        weightSensorOK = false;
        triggerError(ERR_WEIGHT_SENSOR);
    } else if (errCode == ERR_WEIGHT_SENSOR) {
        weightSensorOK = true;
        errCode = ERR_NONE;
    }
}
#endif

#ifdef ENABLE_WATER_SENSOR
void checkWater() {
    if (safetyCfg.waterBypass) return;
    bool waterOk = (digitalRead(PIN_WATER) == LOW);
    if (!waterOk) {
        triggerError(ERR_WATER);
    } else if (errCode == ERR_WATER) {
        errCode = ERR_NONE;
    }
}
#endif
