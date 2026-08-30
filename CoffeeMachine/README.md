# CoffeeMachine — ESP32 PID Espresso Controller

## Libraries
| Library | Notes |
|---|---|
| `Adafruit MAX31865` | PT100 RTD |
| `PID_v1` | Heater PID |
| `U8g2` | SH1106 OLED |
| `RBDdimmer` | AC dimmer |
| `ESP32_MenuSystem` | Rotary encoder menu (included) |
| `Preferences` | Built-in NVS |
| `HX711` | Load-cell ADC, default (`ENABLE_WEIGHT_SENSOR`) |
| `Adafruit NAU7802` | Load-cell ADC, I2C alt (`WEIGHT_SENSOR_NAU7802`) |

## Files
| File | Role |
|---|---|
| `CoffeeMachine.ino` | Entry point, globals, setup/loop |
| `Config.h` | Structs, defaults, error codes |
| `Sensors.ino` | Probe reads & probe-mode logic |
| `PID.ino` | Background heater control |
| `Running.ino` | Brew state machine |
| `Safety.ino` | Errors, timeouts |
| `Display.ino` | Menu, screens, icons |
| `Storage.ino` | NVS save/load/reset |

## Feature flags
Uncomment in `CoffeeMachine.ino` to enable:
```cpp
#define ENABLE_DUAL_PROBE    // second MAX31865 on CS2 (pin 17)
#define ENABLE_WATER_SENSOR  // float switch on pin 26
#define ENABLE_WEIGHT_SENSOR    // load cell; default = HX711
#define WEIGHT_SENSOR_NAU7802   // swap to NAU7802 (I2C) instead
#define ENABLE_FLOW_SENSOR   // flow meter (wiring TBD)
```

## Probe modes (`safetyCfg.dualMode`, dual probe only)
| Value | Mode | Behaviour |
|---|---|---|
| — | A Single | One probe for brew & steam |
| 1 | B Dual Independent | Probe 1 → brew, Probe 2 → steam |
| 2 | C Dual Safety | Error if gap between probes > diffRange |

## Error codes
| Code | Cause | Clear |
|---|---|---|
| 1 | PID timeout | OK |
| 2 | Not in brew range | auto |
| 3 | Not in steam range | auto |
| 4 | Overheat | OK |
| 5 | Idle hibernate | OK |
| 6 | Water empty | fill + OK |
| 7 | Dual probe diff | fix + OK |
| 8 | Weight sensor missing | OK |
| 9 | Flow sensor error | — |

## GPIO
```
PUMP        : 27    SDA (OLED/NAU7802) : 21
Dimmer OUT  : 32    SCL (OLED/NAU7802) : 22
Dimmer ZC   : 34    Sensor CS1         :  5
Encoder A   : 35    Sensor CS2         : 17
Encoder B   : 33    Water sensor       : 26
Encoder BTN : 13
```
