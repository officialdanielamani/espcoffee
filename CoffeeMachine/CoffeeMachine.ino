// CoffeeMachine.ino — ESP32 espresso machine controller
// Entry point: hardware init, global state, setup, loop.

#include <Arduino.h>
#include <Preferences.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_MAX31865.h>
#include <PID_v1.h>
#include <RBDdimmer.h>
#include "ESP32_MenuSystem.h"
#include "Config.h"
#ifdef ENABLE_WEIGHT_SENSOR
#  ifdef WEIGHT_SENSOR_NAU7802
#    include <Adafruit_NAU7802.h>  // I2C, shares SDA/SCL with OLED
#  else
#    include <HX711.h>             // default: bogde/HX711
#  endif
#endif

// ── Feature flags ──
// Uncomment to enable optional hardware
//#define ENABLE_DUAL_PROBE
//#define ENABLE_WATER_SENSOR
//#define ENABLE_WEIGHT_SENSOR    // load cell ADC; default = HX711
//#define WEIGHT_SENSOR_NAU7802   // uncomment to use NAU7802 (I2C) instead of HX711
//#define ENABLE_FLOW_SENSOR
#define ENABLE_DEBUG

// ── GPIO ──
#define PIN_PUMP     27
#define PIN_DIM_OUT  32
#define PIN_DIM_ZC   34
#define PIN_ENC_A    35
#define PIN_ENC_B    33
#define PIN_ENC_BTN  13
#define PIN_CS1       5
#define I2C_SDA      21
#define I2C_SCL      22
#ifdef ENABLE_DUAL_PROBE
#  define PIN_CS2    17
#endif
#ifdef ENABLE_WATER_SENSOR
#  define PIN_WATER       26
#endif
#ifdef ENABLE_WEIGHT_SENSOR
#  ifndef WEIGHT_SENSOR_NAU7802
#    define PIN_SCALE_DATA  25   // HX711 DATA
#    define PIN_SCALE_CLK   14   // HX711 CLK
#  endif
// NAU7802: I2C only — uses I2C_SDA/I2C_SCL above, no extra pins
#endif

// ── Sensor constants ──
#define RTD_NOMINAL  100.0f
#define RTD_RREF     430.0f
#define PUMP_ON      LOW
#define PUMP_OFF     HIGH

// ── Hardware objects ──
dimmerLamp             dimmer(PIN_DIM_OUT, PIN_DIM_ZC);
Adafruit_MAX31865      sensor1(PIN_CS1, &SPI);
#ifdef ENABLE_DUAL_PROBE
Adafruit_MAX31865      sensor2(PIN_CS2, &SPI);
#endif
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, I2C_SCL, I2C_SDA);
ESP32_MenuSystem       menuSystem(&u8g2, PIN_ENC_A, PIN_ENC_B, PIN_ENC_BTN, true, 2);
Preferences            prefs;

// ── Optional hardware objects ──
#ifdef ENABLE_WEIGHT_SENSOR
bool weightSensorOK = false;
#  ifdef WEIGHT_SENSOR_NAU7802
Adafruit_NAU7802 nau;
#  else
HX711 scale;
#  endif
#endif

// ── Config instances ──
BrewConfig   brewCfg;
PIDConfig    pidCfg;
AutoConfig   autoCfg;
SafetyConfig safetyCfg;
#ifdef ENABLE_WEIGHT_SENSOR
WeightConfig weightCfg;
#endif
#ifdef ENABLE_FLOW_SENSOR
FlowConfig   flowCfg;
#endif

// ── Sensor readings ──
float rawA = 0.0f, rawB = 0.0f;   // raw probe readings
float tempBrew  = 0.0f;            // value fed to brew PID
float tempSteam = 0.0f;            // value fed to steam PID
float dispA = 0.0f, dispB = 0.0f; // display (offset-applied, 1 decimal)
bool  dualDiffErr = false;

// ── PID ──
double pidIn  = 0.0;
double pidOut = 0.0;
double pidSet = 0.0;
float  pidPower = 0.0f;
PID    heaterPID(&pidIn, &pidOut, &pidSet, 2.5, 5.0, 1.2, DIRECT);

// ── Running state ──
int   errCode      = ERR_NONE;
int   currentPhase = 0;     // 0=idle,1=preinfuse,2=delay,3=infuse,4=done
int   phaseTimer   = 0;     // seconds counted in current phase
bool  isRunning    = false;
bool  pidEnabled   = true;
bool  steamMode    = false;
bool  isManual     = false; // true when running in manual mode
int   menuId       = 0;

// ── Timing ──
unsigned long tSensor   = 0;
unsigned long tPID      = 0;
unsigned long tTick     = 0;
unsigned long tPhase    = 0;
unsigned long tIdle     = 0;
unsigned long tSteam    = 0;
unsigned long tPIDStart = 0;  // when PID started tracking to reach setpoint

// ─────────────────────────────────────────────────────────────────
// setup / loop
// ─────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    loadSettings();
    initHardware();
    menuSetup();
    tIdle = millis();
}

void loop() {
    unsigned long now = millis();

    readSensors(now);
    runPID(now);

    if (now - tTick >= 1000UL) {
        tTick = now;
        applyConfig();
        brewTick(now);
        checkErrors(now);
        showError();
        menuId = menuSystem.getCurrentMenuId();
    }

    if (!isRunning && errCode == ERR_NONE) {
        menuSystem.update();
    }
    checkButtons(now);
    yield();
}

// ─────────────────────────────────────────────────────────────────
// Hardware init
// ─────────────────────────────────────────────────────────────────
void initHardware() {
    delay(2000);
    Wire.begin(I2C_SDA, I2C_SCL);
    if (!u8g2.begin()) Serial.println("OLED fail");
    showSplash();

    dimmer.begin(NORMAL_MODE, ON);
    dimmer.setPower(0);

    pinMode(PIN_PUMP, OUTPUT);
    digitalWrite(PIN_PUMP, PUMP_OFF);
    pinMode(PIN_ENC_BTN, INPUT_PULLUP);

#ifdef ENABLE_WATER_SENSOR
    pinMode(PIN_WATER, INPUT_PULLUP);
#endif

    pinMode(PIN_CS1, OUTPUT);
    digitalWrite(PIN_CS1, HIGH);
#ifdef ENABLE_DUAL_PROBE
    pinMode(PIN_CS2, OUTPUT);
    digitalWrite(PIN_CS2, HIGH);
#endif

    SPI.begin();
    delay(100);
    sensor1.begin(MAX31865_3WIRE);
#ifdef ENABLE_DUAL_PROBE
    sensor2.begin(MAX31865_3WIRE);
#endif
    delay(100);

    heaterPID.SetMode(AUTOMATIC);
    heaterPID.SetOutputLimits(0, 100);
    tPIDStart = millis();  // start tracking PID timeout from boot

#ifdef ENABLE_WEIGHT_SENSOR
#  ifdef WEIGHT_SENSOR_NAU7802
    weightSensorOK = nau.begin();  // false if not found on I2C bus
    if (weightSensorOK) {
        nau.setLDO(NAU7802_3V3);
        nau.setGain(NAU7802_GAIN_128);
        nau.setRate(NAU7802_RATE_10SPS);
        nau.calibrate(NAU7802_CALMOD_INTERNAL);
    }
#  else
    scale.begin(PIN_SCALE_DATA, PIN_SCALE_CLK);
    { unsigned long t = millis(); while (!scale.is_ready() && millis()-t < 500) {} }
    weightSensorOK = scale.is_ready();
#  endif
    if (!weightSensorOK) errCode = ERR_WEIGHT_SENSOR;
#endif
}

// ── Weight sensor helpers ──
#ifdef ENABLE_WEIGHT_SENSOR
bool scaleIsReady() {
#  ifdef WEIGHT_SENSOR_NAU7802
    return nau.available();
#  else
    return scale.is_ready();
#  endif
}
int32_t scaleRead() { return (int32_t)
#  ifdef WEIGHT_SENSOR_NAU7802
    nau.read();
#  else
    scale.read();
#  endif
}
#endif

// Sync live config → PID parameters each tick
void applyConfig() {
    pidSet = steamMode ? (double)brewCfg.tempSteam : (double)brewCfg.tempBrew;
    heaterPID.SetTunings(pidCfg.P, pidCfg.I, pidCfg.D);
}

bool isTempReady() {
    float cur = steamMode ? tempSteam : tempBrew;
    float sp  = steamMode ? brewCfg.tempSteam : brewCfg.tempBrew;
    return fabsf(cur - sp) <= brewCfg.rangeOK;
}

void setPump(bool on) {
    digitalWrite(PIN_PUMP, on ? PUMP_ON : PUMP_OFF);
}
