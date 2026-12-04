#pragma once
#include <Arduino.h>

void bladeInit();                    // load saved colour
void bladePowerOn();                 // MOSFET on, data pin driven
void bladePowerOff();                // all dark, MOSFET off, data pin high-Z

// Draw the blade lit to `length` (0..1) with V1's travelling-wave shimmer.
// `swing` (0..1) livens the shimmer; `flash` (0..1) mixes toward white.
void bladeDraw(float length, float swing, float flash);

void bladeNextColour();
void bladeSaveColour();              // write to flash only if it changed
