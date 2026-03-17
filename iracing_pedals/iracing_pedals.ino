/*
 * iRacing Sim Racing Pedals - Arduino Leonardo
 *
 * Hardware:
 * - Clutch: 0-5V analog input on pin A0
 * - Accelerator: 0-5V analog input on pin A1
 * - Brake (AIM sensor): 0.5-4.5V analog input on pin A2
 * - AIM sensor requires external 8-16V power supply
 *
 * The Arduino appears as a USB joystick with 3 axes
 * Calibrate in iRacing: Options > Controls > Calibrate Controllers
 *
 * Debug mode: set DEBUG to 1 and open Serial Monitor at 115200 baud
 * to view raw ADC values for calibration.
 */

#include <Joystick.h>

// ========== CONFIGURATION ==========

// Set to 1 to print raw ADC values over Serial (for calibration)
// Set to 0 for normal operation
#define DEBUG 0

// Pin assignments
const int CLUTCH_PIN = A0;
const int ACCEL_PIN  = A1;
const int BRAKE_PIN  = A2;

// AIM sensor voltage range (in ADC values)
// AIM sensor: 0.5V = 0 pressure, 4.5V = max pressure
// With 5V reference: 0.5V = 102 ADC, 4.5V = 921 ADC
// Tip: enable DEBUG mode and watch Serial Monitor to verify these values
const int AIM_MIN_ADC = 102;   // 0.5V
const int AIM_MAX_ADC = 921;   // 4.5V

// Dead zone at beginning of pedal travel (0-1023)
// Adjust if pedals don't return to zero fully
const int CLUTCH_DEADZONE = 2;
const int ACCEL_DEADZONE  = 2;
const int BRAKE_DEADZONE  = 2;

// Smoothing - higher = smoother but slower response (2-10 recommended)
const int SMOOTHING_SAMPLES = 5;

// Update rate (milliseconds between readings)
const int UPDATE_INTERVAL = 10;  // 100Hz update rate

// ========== GLOBAL VARIABLES ==========

// Create joystick object
// 3 axes (X, Y, Z), no buttons, no hat switch
Joystick_ Joystick(JOYSTICK_DEFAULT_REPORT_ID,
                   JOYSTICK_TYPE_JOYSTICK,
                   0,     // Button count
                   0,     // Hat switch count
                   true,  // X axis (clutch)
                   true,  // Y axis (accelerator)
                   true,  // Z axis (brake)
                   false, false, false, false, false, false, false, false);

// Smoothing buffers (circular, indexed by readIndex)
uint16_t clutchReadings[SMOOTHING_SAMPLES];
uint16_t accelReadings[SMOOTHING_SAMPLES];
uint16_t brakeReadings[SMOOTHING_SAMPLES];
int readIndex = 0;

unsigned long lastUpdate = 0;

// ========== SETUP ==========

void setup() {
#if DEBUG
  Serial.begin(115200);
#endif

  // Initialize smoothing arrays to zero
  for (int i = 0; i < SMOOTHING_SAMPLES; i++) {
    clutchReadings[i] = 0;
    accelReadings[i]  = 0;
    brakeReadings[i]  = 0;
  }

  // Initialize joystick
  Joystick.begin(false);  // false = don't send automatic updates

  // Set axis ranges to 0-1023 (10-bit resolution)
  Joystick.setXAxisRange(0, 1023);
  Joystick.setYAxisRange(0, 1023);
  Joystick.setZAxisRange(0, 1023);
}

// ========== MAIN LOOP ==========

void loop() {
  unsigned long currentTime = millis();

  // Update at fixed interval
  if (currentTime - lastUpdate >= UPDATE_INTERVAL) {
    lastUpdate = currentTime;

    // Read and process all pedals
    int clutchValue = readAndSmoothPedal(CLUTCH_PIN, clutchReadings, 0,           1023,        CLUTCH_DEADZONE);
    int accelValue  = readAndSmoothPedal(ACCEL_PIN,  accelReadings,  0,           1023,        ACCEL_DEADZONE);
    int brakeValue  = readAndSmoothPedal(BRAKE_PIN,  brakeReadings,  AIM_MIN_ADC, AIM_MAX_ADC, BRAKE_DEADZONE);

    // Advance circular buffer index (must happen after all three reads)
    readIndex = (readIndex + 1) % SMOOTHING_SAMPLES;

    // Update joystick axes
    Joystick.setXAxis(clutchValue);
    Joystick.setYAxis(accelValue);
    Joystick.setZAxis(brakeValue);

    // Send update to PC
    Joystick.sendState();

#if DEBUG
    Serial.print("C:");   Serial.print(analogRead(CLUTCH_PIN));
    Serial.print(" A:");  Serial.print(analogRead(ACCEL_PIN));
    Serial.print(" B:");  Serial.print(analogRead(BRAKE_PIN));
    Serial.print("  ->  C:");  Serial.print(clutchValue);
    Serial.print(" A:");  Serial.print(accelValue);
    Serial.print(" B:");  Serial.println(brakeValue);
#endif
  }
}

// ========== HELPER FUNCTIONS ==========

/*
 * Read analog input, apply smoothing and dead zone.
 * Returns value mapped to 0-1023 range.
 */
int readAndSmoothPedal(int pin, uint16_t readings[], int minADC, int maxADC, int deadzone) {
  // Read raw ADC value (0-1023) and constrain to expected range
  int rawValue = constrain(analogRead(pin), minADC, maxADC);

  // Map to 0-1023
  uint16_t mappedValue = map(rawValue, minADC, maxADC, 0, 1023);

  // Store in circular buffer and compute moving average
  readings[readIndex] = mappedValue;

  uint32_t total = 0;
  for (int i = 0; i < SMOOTHING_SAMPLES; i++) {
    total += readings[i];
  }
  int smoothedValue = total / SMOOTHING_SAMPLES;

  // Apply dead zone at start of travel, then remap to maintain full 0-1023 range
  if (smoothedValue < deadzone) {
    return 0;
  }
  return constrain(map(smoothedValue, deadzone, 1023, 0, 1023), 0, 1023);
}
