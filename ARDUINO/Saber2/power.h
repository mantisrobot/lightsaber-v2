#pragma once
#include <Arduino.h>

// Put every pin in its lowest-current, safe state (amp off, pixels unpowered,
// pixel data fully disconnected, on-board LEDs off, unused pins pulled up).
// Call first thing in setup().
void powerSafePins();

// Fully disconnect a pin: output driver off, input buffer off, no pull.
// Lower leakage than INPUT for a line that may float (INPUT enables the
// input buffer, which draws current at mid-rail).
void pinDisconnect(uint8_t pin);

// Shut everything down and enter SAMD21 standby. Returns after the button
// wakes the chip. Caller is responsible for stopping audio/blade/motion first.
void powerSleepUntilButton();
