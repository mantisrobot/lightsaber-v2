// Saber 2 — board configuration for PCB Saber_V2.4 + Seeed XIAO SAMD21.
// See ../HARDWARE.md for the full schematic mapping.
#pragma once
#include <Arduino.h>

// ---------------- Pins ----------------
constexpr uint8_t PIN_AUDIO      = A0;  // D0 / PA02 — DAC → trimmer → PAM8302 IN+
constexpr uint8_t PIN_AMP_SD     = 1;   // D1 / PA04 — PAM8302 SD, LOW = amp off
constexpr uint8_t PIN_STATUS_LED = 2;   // D2 / PA10 — status LED, HIGH = on
constexpr uint8_t PIN_ACC_INT    = 3;   // D3 / PA11 — LIS3DH INT1 (tap)
//                                         D4 / PA08 — SDA (Wire)
//                                         D5 / PA09 — SCL (Wire)
constexpr uint8_t PIN_BUTTON     = 6;   // D6 / PB08 — button to GND
constexpr uint8_t PIN_PXL_PWR    = 7;   // D7 / PB09 — IRLML0060 gate, HIGH = pixels powered
constexpr uint8_t PIN_PIXEL      = 8;   // D8 / PA07 — NeoPixel data
constexpr uint8_t PIN_SPARE_1    = 9;   // D9  — unused
constexpr uint8_t PIN_SPARE_2    = 10;  // D10 — unused

// ---------------- Blade ----------------
// V1 layout: one strip folded up and back down the blade, mirrored.
constexpr uint16_t PIXELS_PER_SIDE = 42;          // TODO: confirm for V2 blade
constexpr bool     BLADE_MIRRORED  = true;        // false = single strip
constexpr uint16_t NUM_PIXELS      = BLADE_MIRRORED ? PIXELS_PER_SIDE * 2 : PIXELS_PER_SIDE;
constexpr uint16_t FRAME_MS        = 20;          // 50 fps, as V1

// ---------------- Motion (LIS3DH @ 0x18, SA0 → GND, ±8 g) ----------------
constexpr uint8_t  LIS3DH_ADDR      = 0x18;
// Swing = | |a| − 1 g |, in m/s². Smoothing is per 400 Hz sample.
constexpr float    SWING_THRESHOLD  = 0.5f;   // m/s² ignored (still ≈ 0.3)
constexpr float    SWING_FULL_SCALE = 4.0f;   // m/s² above threshold = full swing (measured swings: median 1.5, p90 4.2)
constexpr float    SWING_ATTACK     = 0.2f;   // ~12 ms rise
constexpr float    SWING_RELEASE    = 0.03f;  // ~80 ms fall
constexpr float    CLASH_THRESHOLD  = 20.0f;  // m/s² sample-to-sample jump = hard clash
constexpr float    CLASH_FULL_SCALE = 60.0f;  // jump that gives a full-strength clash
constexpr uint16_t CLASH_HOLDOFF_MS = 500;    // a single tap rings for ~250–600 ms; one hit per tap
constexpr bool     MOTION_TELEMETRY = true;   // print swing/jerk every 100 ms while lit

// Auto-off: retract and sleep if lit but not moved for this long.
// "Still" = every reading inside the at-rest noise band (measured at rest:
// |a|−g ≈ 0.2–0.8 m/s², jerk ≈ 0.4–1.1 m/s²).
constexpr uint32_t AUTO_OFF_MS      = 60000;
constexpr float    STILL_MAX_DEV    = 1.0f;   // m/s²
constexpr float    STILL_MAX_JERK   = 2.0f;   // m/s²
// LIS3DH click detector (±8 g: 1 LSB = 62.5 mg; 400 Hz: 1 LSB = 2.5 ms)
constexpr uint8_t  TAP_THRESHOLD    = 24;     // ~1.5 g
constexpr float    TAP_MIN_JERK     = 8.0f;   // m/s² jolt needed to accept a click (tuned in the hilt; raise if swing stops false-trigger)
constexpr uint8_t  TAP_TIME_LIMIT   = 10;     // 25 ms
constexpr uint8_t  TAP_LATENCY     = 20;      // 50 ms

// ---------------- Audio ----------------
// DAC update rate (TC5 → DMA). 16000 = V1's native rate: at pitch 1.0 samples
// play 1:1 with no interpolation. 22050 resamples (slightly softer top end).
constexpr uint32_t AUDIO_SAMPLE_RATE = 16000;
constexpr uint16_t DAC_MID           = 512;    // 10-bit DAC midpoint
constexpr int32_t  AUDIO_MASTER_GAIN = 4;      // 8-bit mix → 10-bit DAC (4 = full scale, as V1)

// Swing → sound mapping. At rest the hum plays exactly as V1 (full level, original pitch).
constexpr float SWING_DEADZONE    = 0.15f;     // swing below this leaves the hum untouched
constexpr float HUM_GAIN_IDLE     = 1.0f;
constexpr float HUM_DUCK_SWING    = 0.25f;     // hum dips this much at full swing to make room for the layer
constexpr float HUM_PITCH_SWING   = 0.12f;     // +12 % pitch at full swing
constexpr float SWING_LAYER_GAIN  = 0.6f;      // second (higher) hum layer at full swing
constexpr float SWING_LAYER_PITCH = 1.33f;     // ~a fourth above the hum
constexpr float SWING_LAYER_BEND  = 0.25f;     // extra pitch bend at full swing

// ---------------- Button / power ----------------
constexpr uint16_t DEBOUNCE_MS   = 25;
constexpr uint16_t LONG_PRESS_MS = 1000;
