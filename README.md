# iRacing Pedals

Arduino Leonardo firmware and browser-based checker tool for a 3-pedal sim racing setup used with iRacing.

## Hardware

| Pedal | Pin | Signal |
|-------|-----|--------|
| Clutch | A0 | 0–5V analog |
| Accelerator | A1 | 0–5V analog |
| Brake (AIM load cell sensor) | A2 | 0.5–4.5V analog |

- **Board:** Arduino Leonardo (appears as a USB HID joystick)
- **AIM sensor:** Requires an external 8–16V power supply. Outputs 0.5V at zero pressure and 4.5V at full pressure.

## Files

| File | Description |
|------|-------------|
| `iracing_pedals/iracing_pedals.ino` | Arduino sketch — reads pedals, applies smoothing and dead zone, outputs as USB joystick |
| `pedal_checker.html` | Browser tool to verify pedal operation (no install required) |

## Sketch features

- 100Hz update rate
- 5-sample moving average smoothing per pedal
- Configurable dead zone per pedal
- AIM sensor ADC range calibration constants
- `#define DEBUG 1` mode: prints raw and mapped ADC values to Serial Monitor at 115200 baud

## Setup

### Dependencies

Install the **Joystick** library in the Arduino IDE:

> Tools → Manage Libraries → search `Joystick` → install **ArduinoJoystickLibrary** by Matthew Heironimus

### Upload

1. Open `iracing_pedals/iracing_pedals.ino` in the Arduino IDE
2. Select **Board:** Arduino Leonardo
3. Select the correct **Port**
4. Click **Upload**

### iRacing calibration

> Options → Controls → Calibrate Controllers

### AIM sensor calibration

If your brake feels off at the extremes, enable debug mode to verify the ADC values:

1. Set `#define DEBUG 1` in the sketch and upload
2. Open **Serial Monitor** at **115200 baud**
3. Press the brake to the floor and release fully — note the min and max ADC values printed
4. Update `AIM_MIN_ADC` and `AIM_MAX_ADC` in the sketch to match
5. Set `#define DEBUG 0` and re-upload

## Pedal Checker

A zero-install browser tool for quickly verifying the pedals are working correctly.

**How to use:**
1. Plug in the Arduino
2. Open `pedal_checker.html` in Chrome or Edge
3. Press any pedal once to wake the Gamepad API
4. The status bar turns green when connected

**Features:**
- Live bar graph for each pedal
- Min / Max tracking per session
- Warning if a pedal is stuck at 0% or 100% (useful for detecting a disconnected AIM sensor)
- 5-second noise test — leave pedals untouched to measure signal stability at rest

## Configuration

All tunable parameters are at the top of the sketch under `// CONFIGURATION`:

```cpp
// Dead zone (0–1023) — increase if pedals don't return to zero
const int CLUTCH_DEADZONE = 2;
const int ACCEL_DEADZONE  = 2;
const int BRAKE_DEADZONE  = 2;

// Smoothing samples — higher = smoother but slower response
const int SMOOTHING_SAMPLES = 5;

// Update rate in milliseconds (10 = 100Hz)
const int UPDATE_INTERVAL = 10;

// AIM sensor ADC range
const int AIM_MIN_ADC = 102;  // 0.5V
const int AIM_MAX_ADC = 921;  // 4.5V
```

## License

MIT
