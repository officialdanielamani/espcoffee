// Running.ino — Brew phase state machine and mode entry points

// ── Brew tick (called every 1s from loop) ──
void brewTick(unsigned long now) {
    if (!isRunning) return;
    if (steamMode) { showSteamScreen(); return; }

    unsigned long elapsed = now - tPhase;

    switch (currentPhase) {
        case 0: // Guard: 1.5s buffer before OK button can stop
            showBrewScreen("Loading...", 0, 0);
            if (elapsed >= 1500UL) { currentPhase = 1; tPhase = now; phaseTimer = 0; }
            break;

        case 1: // Pre-Infuse
            phaseTimer = (int)(elapsed / 1000UL);
            setPump(true);
            showBrewScreen("PreInfuse", phaseTimer, (int)brewCfg.preInfuse);
            if (elapsed >= (unsigned long)(brewCfg.preInfuse * 1000.0f)) {
                setPump(false);
                currentPhase = 2; tPhase = now; phaseTimer = 0;
            }
            break;

        case 2: // Delay
            phaseTimer = (int)(elapsed / 1000UL);
            setPump(false);
            showBrewScreen("Delay", phaseTimer, (int)brewCfg.delayInfuse);
            if (elapsed >= (unsigned long)(brewCfg.delayInfuse * 1000.0f)) {
                setPump(true);
                currentPhase = 3; tPhase = now; phaseTimer = 0;
            }
            break;

        case 3: { // Infuse
            phaseTimer = (int)(elapsed / 1000UL);
            setPump(true);
            float infuseMax = isManual ? 180.0f : brewCfg.infuse;
            showBrewScreen("Infuse", phaseTimer, (int)infuseMax);
            if (elapsed >= (unsigned long)(infuseMax * 1000.0f)) {
                finishBrew();
            }
            break;
        }

        case 4: // Done
            setPump(false);
            showBrewDone();
            isRunning = false;
            isManual  = false;
            currentPhase = 0;
            break;
    }
}

// ── Finalize ──
void finishBrew() {
    setPump(false);
    currentPhase = 4;
    tPhase = millis();
}

// ── Pre-flight checks ──
bool canBrew() {
    if (errCode != ERR_NONE) return false;
    if (steamMode) {
        showMsg("Exit Steam", "Mode First", 1500);
        return false;
    }
    if (!pidEnabled) {
        showMsg("PID stopped", "Reset machine", 1500);
        return false;
    }
    if (!isTempReady() && !brewCfg.manualBypass) {
        showTempNotReady();
        return false;
    }
    return true;
}

// ── Entry points called from menu ──
void startAuto() {
    if (!canBrew()) return;
    isManual = false;
    isRunning = true;
    currentPhase = 0;
    tPhase = millis();
    showMsg("Auto Brew", "Starting...", 1200);
}

void startManual() {
    if (!canBrew()) return;
    isManual = true;
    isRunning = true;
    currentPhase = 0;
    tPhase = millis();
    showMsg("Manual Brew", brewCfg.manualBypass ? "Bypass:ON" : "Bypass:OFF", 1200);
}

void toggleSteam() {
    steamMode = !steamMode;
    if (steamMode) {
        tSteam = millis();
        showSteamActivate(true);
    } else {
        showSteamActivate(false);
    }
}

// ── Button handling (OK = skip/stop/dismiss) ──
void checkButtons(unsigned long now) {
    if (digitalRead(PIN_ENC_BTN) != LOW) return;
    delay(50);  // debounce
    if (digitalRead(PIN_ENC_BTN) != LOW) return;

    if (errCode != ERR_NONE) {
        errCode   = ERR_NONE;
        pidEnabled = true;
        startHeater();
        tIdle = now;
        delay(400);
        return;
    }
    if (isRunning && currentPhase >= 1) {
        // Skip to done
        finishBrew();
        delay(400);
        return;
    }
    tIdle = now; // reset idle timer on any press
    delay(400);
}
