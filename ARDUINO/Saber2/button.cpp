#include "button.h"
#include "config.h"

static bool     stable = false;    // debounced: true = pressed
static bool     lastRaw = false;
static uint32_t rawChanged = 0;
static uint32_t pressedAt = 0;
static bool     longFired = false;
static bool     ignoring = false;

void buttonIgnoreUntilRelease() {
  stable = lastRaw = (digitalRead(PIN_BUTTON) == LOW);
  ignoring = stable;                  // only if the press is still in progress
  rawChanged = millis();
}

bool buttonIsDown() { return stable; }

ButtonEvent buttonUpdate() {
  const uint32_t now = millis();
  const bool raw = (digitalRead(PIN_BUTTON) == LOW);
  if (raw != lastRaw) { lastRaw = raw; rawChanged = now; }
  if (now - rawChanged < DEBOUNCE_MS || raw == stable) {
    // No debounced change; check for long-press while held.
    if (stable && !ignoring && !longFired && now - pressedAt >= LONG_PRESS_MS) {
      longFired = true;
      return BTN_LONG;
    }
    return BTN_NONE;
  }

  stable = raw;
  if (stable) {                       // pressed
    pressedAt = now;
    longFired = false;
    return BTN_NONE;
  }
  // released
  if (ignoring) { ignoring = false; return BTN_NONE; }
  return longFired ? BTN_NONE : BTN_SHORT;
}
