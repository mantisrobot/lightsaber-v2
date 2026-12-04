#pragma once
#include <Arduino.h>

bool  motionBegin();     // returns false if the LIS3DH isn't found
void  motionWake();      // 400 Hz, tap detection armed
void  motionSleep();     // power-down mode (~0.5 µA)

// Call every loop. Returns a hit strength 0..1 when a tap/clash is detected,
// otherwise 0. Hits come from the LIS3DH's hardware click detector on INT1
// (catches light taps) or from a large sample-to-sample jump (hard clashes).
float motionUpdate();

float motionSwing();     // 0..1, smoothed swing intensity
uint32_t motionStillMs(); // ms since the saber last moved (0 if no sensor)
float motionRaw();       // telemetry: latest deviation from gravity, m/s²
float motionJerk();      // telemetry: recent peak sample-to-sample jump, m/s²
