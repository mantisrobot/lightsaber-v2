// Saber 2 — firmware for PCB Saber_V2.4 + Seeed XIAO SAMD21
// Builds on V1 (github.com/mantisrobot/lightsaber): same sounds, colours,
// mirrored blade and shimmer, plus LIS3DH motion for swing and clash.
//
// Behaviour:
//   asleep --press--> ignite (V1 ON sound, blade grows in step with it)
//   on:  swing  → hum rises in pitch/volume, a higher hum layer fades in,
//                 shimmer speeds up
//        tap/clash → noise burst + pitch kick + blade flash, scaled by hit
//        short press → retract (V1 OFF sound), save colour, deep sleep
//        long press  → next colour
//        no movement for AUTO_OFF_MS (60 s) → retract and sleep, as a short press
//   After reset it stays awake for BOOT_IDLE_MS so USB serial / upload works,
//   then sleeps. To upload while asleep: double-tap reset.

#include <Wire.h>
#include "config.h"
#include "power.h"
#include "button.h"
#include "blade.h"
#include "motion.h"
#include "audio.h"

constexpr uint32_t BOOT_IDLE_MS = 8000;

enum State : uint8_t { OFF, IGNITING, ON, RETRACTING };
static State    state = OFF;
static uint32_t stateAt = 0;
static uint32_t stateLen = 0;     // duration of ignite/retract (from sound length)
static uint32_t lastFrame = 0;
static float    flash = 0;

static void enter(State s, uint32_t len = 0) { state = s; stateAt = millis(); stateLen = len ? len : 1; }

static void setSound(float humLevel, float swing) {
  swing = swing > SWING_DEADZONE ? (swing - SWING_DEADZONE) / (1 - SWING_DEADZONE) : 0;
  audioSetHum(humLevel * (HUM_GAIN_IDLE - HUM_DUCK_SWING * swing),
              1.0f + HUM_PITCH_SWING * swing);
  audioSetSwing(humLevel * SWING_LAYER_GAIN * swing,
                SWING_LAYER_PITCH + SWING_LAYER_BEND * swing);
}

static void ignite() {
  digitalWrite(PIN_STATUS_LED, HIGH);
  bladePowerOn();
  motionWake();
  audioBegin();
  setSound(0, 0);
  audioPlay(FX_IGNITE);
  flash = 0;
  enter(IGNITING, audioFxMs(FX_IGNITE));
}

static void goToSleep() {
  bladePowerOff();
  motionSleep();
  digitalWrite(PIN_STATUS_LED, LOW);
  Serial.println("Sleep");

  for (;;) {
    powerSleepUntilButton();
    delay(40);                                   // reject glitches: must still be held
    if (digitalRead(PIN_BUTTON) == LOW) break;
  }
  buttonIgnoreUntilRelease();
  ignite();
}

static void blinkError(uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    digitalWrite(PIN_STATUS_LED, HIGH); delay(120);
    digitalWrite(PIN_STATUS_LED, LOW);  delay(180);
  }
}

void setup() {
  powerSafePins();
  Serial.begin(115200);
  Wire.begin();
  audioInit();
  bladeInit();
  if (!motionBegin()) {
    Serial.println("LIS3DH not found at 0x18");
    blinkError(3);
  }
  Serial.print("Saber 2 ready. Ignite ");
  Serial.print(audioFxMs(FX_IGNITE));
  Serial.print(" ms, retract ");
  Serial.print(audioFxMs(FX_RETRACT));
  Serial.println(" ms");
  enter(OFF);
}

void loop() {
  const uint32_t now = millis();
  const ButtonEvent ev = buttonUpdate();
  float p = (float)(now - stateAt) / stateLen;
  if (p > 1) p = 1;

  switch (state) {
    case OFF:
      if (ev == BTN_SHORT) ignite();
      else if (now - stateAt > BOOT_IDLE_MS) goToSleep();
      return;

    case IGNITING:
      // Hum fades in over the second half of the ignite sound.
      setSound(constrain((p - 0.5f) * 2, 0.0f, 1.0f), 0);
      if (now - lastFrame >= FRAME_MS) { lastFrame = now; bladeDraw(p, 0, 0); }
      if (p >= 1) enter(ON);
      return;

    case ON: {
      const float hit = motionUpdate();
      if (hit > 0) {
        audioClash(hit);
        flash = max(flash, 0.4f + 0.6f * hit);
        Serial.print("Hit "); Serial.println(hit, 2);
      }
      const float sw = motionSwing();
      setSound(1, sw);

      static uint32_t lastTel = 0;
      if (MOTION_TELEMETRY && now - lastTel >= 100) {
        lastTel = now;
        Serial.print("sw="); Serial.print(sw, 2);
        Serial.print(" raw="); Serial.print(motionRaw(), 1);
        Serial.print(" jerk="); Serial.println(motionJerk(), 1);
      }

      const bool idle = AUTO_OFF_MS && motionStillMs() > AUTO_OFF_MS;
      if (idle) Serial.println("Auto-off: no movement");
      if (ev == BTN_SHORT || idle) {
        audioPlay(FX_RETRACT);
        enter(RETRACTING, audioFxMs(FX_RETRACT));
        return;
      }
      if (ev == BTN_LONG) { bladeNextColour(); flash = 0.3f; }

      if (now - lastFrame >= FRAME_MS) {
        lastFrame = now;
        bladeDraw(1, sw, flash);
        flash *= 0.75f;
      }
      return;
    }

    case RETRACTING:
      setSound(1 - constrain(p * 3, 0.0f, 1.0f), 0);   // hum out over the first third
      if (now - lastFrame >= FRAME_MS) { lastFrame = now; bladeDraw(1 - p, 0, 0); }
      if (p >= 1 && !audioFxPlaying()) {
        audioEnd();
        bladeSaveColour();
        goToSleep();
      }
      return;
  }
}
