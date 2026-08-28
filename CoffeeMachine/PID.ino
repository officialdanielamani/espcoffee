// PID.ino — Background heater PID control (always runs unless disabled)

void runPID(unsigned long now) {
    if (!pidEnabled) {
        dimmer.setPower(0);
        return;
    }
    if (now - tPID < 1000UL) return;
    tPID = now;

    heaterPID.Compute();
    int power = constrain((int)pidOut, 0, 100);
    pidPower = power;
    dimmer.setPower(power);
}

void stopHeater() {
    pidEnabled = false;
    pidOut = 0;
    dimmer.setPower(0);
}

void startHeater() {
    pidEnabled = true;
    tPIDStart  = millis();
    heaterPID.SetMode(AUTOMATIC);
}
