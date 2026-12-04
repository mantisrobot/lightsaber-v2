#pragma once
#include <Arduino.h>

enum ButtonEvent : uint8_t { BTN_NONE, BTN_SHORT, BTN_LONG };

// Ignore the current press until it's released (used after waking from sleep,
// since the waking press is already in progress).
void buttonIgnoreUntilRelease();

ButtonEvent buttonUpdate();   // call every loop
bool buttonIsDown();          // debounced state
