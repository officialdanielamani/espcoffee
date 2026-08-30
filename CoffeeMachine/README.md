# CoffeeMachine — ESP32 PID Espresso Controller

## Libraries required
| Library | Notes |
|---|---|
| `Adafruit MAX31865` | PT100 RTD sensor |
| `PID_v1` | Brett Beauregard's PID library |
| `U8g2` | SH1106 128×64 OLED |
| `RBDdimmer` | AC dimmer for heater control |
| `ESP32_MenuSystem` | Rotary encoder menu (included in repo) |
| `Preferences` | Built-in ESP32 NVS (no install needed) |
| `Adafruit NAU7802` | I2C load-cell ADC (`ENABLE_WEIGHT_SENSOR` only) |

## File layout
| File | Responsibility |
|---|---|
| `CoffeeMachine.ino` | Entry point, globals, `setup()`, `loop()` |
| `Config.h` | Config structs, defaults, error codes |
| `Sensors.ino` | Probe reads, probe-mode calculation |
| `PID.ino` | Background heater PID control |
| `Running.ino` | Brew phase state machine, mode entry points |
| `Safety.ino` | Error detection, idle/steam/PID timeouts |
| `Display.ino` | Menu setup, screen callbacks, icons |
| `Storage.ino` | Preferences (NVS) save / load / reset |

## Feature flags (CoffeeMachine.ino)
```cpp
#define ENABLE_DUAL_PROBE      // second MAX31865 on PIN_CS2
#define ENABLE_WATER_SENSOR    // float switch on PIN_WATER
#define ENABLE_WEIGHT_SENSOR   // HX711 (wiring TBD)
#define ENABLE_FLOW_SENSOR     // flow meter (wiring TBD)
```

## Probe modes (`safetyCfg.dualMode`, only when ENABLE_DUAL_PROBE)
| Value | Mode | Behaviour |
|---|---|---|
| — | A – Single | One probe; brew and steam use same reading |
| 1 (B) | Dual Independent | Probe 1 → brew PID, Probe 2 → steam PID |
| 2 (C) | Dual Safety | Both probes; error ERR_DUAL_DIFF if gap > diffRange |

## Error codes
| Code | Meaning | Recoverable |
|---|---|---|
| 1 | PID timeout – couldn't reach setpoint | OK button |
| 2 | Not in brew range (info) | auto-clears |
| 3 | Not in steam range (info) | auto-clears |
| 4 | Overheat – above maxTemp | OK button |
| 5 | Hibernate – idle timeout | OK button |
| 6 | Water tank empty | fill + OK |
| 7 | Dual probe diff too large | fix sensor + OK |
| 8 | Weight sensor error (future) | — |
| 9 | Flow sensor error (future) | — |

## GPIO defaults (edit CoffeeMachine.ino to change)
```
PUMP relay    : 27     SH1106 SDA : 21
Dimmer OUT    : 32     SH1106 SCL : 22
Dimmer ZC     : 34     Sensor CS1 :  5
Encoder A     : 35     Sensor CS2 : 17 (dual probe)
Encoder B     : 33     Water in   : 26 (water sensor)
Encoder BTN   : 13
```
