#include "motion.h"
#include "config.h"
#include <Wire.h>
#include <Adafruit_LIS3DH.h>

static Adafruit_LIS3DH lis;
static bool  present = false;
static bool  primed = false;
static float restMag = 9.81f;              // measured |a| at rest (sensor's own 1 g)
static float px = 0, py = 0, pz = 0;       // previous sample
static float swing = 0;
static float peakJerk = 0;                 // decaying recent max, used for hit strength
static float lastHp = 0;                   // latest swing reading (m/s² from gravity), telemetry
static uint32_t lastHit = 0;
static uint32_t lastMove = 0;              // millis() of the last sample above the stillness band

bool motionBegin() {
  present = lis.begin(LIS3DH_ADDR);
  if (present) {
    lis.setRange(LIS3DH_RANGE_8_G);
    motionSleep();
  }
  return present;
}

void motionWake() {
  if (!present) return;
  lis.setDataRate(LIS3DH_DATARATE_400_HZ);
  // Single-click detection on all axes, routed to INT1 (→ D3), latched.
  lis.setClick(1, TAP_THRESHOLD, TAP_TIME_LIMIT, TAP_LATENCY, 0);
  lis.getClick();                          // clear any stale latch
  primed = false;
  swing = 0;
  peakJerk = 0;
  lastMove = millis();
}

void motionSleep() {
  if (!present) return;
  lis.setClick(0, 0);
  lis.setDataRate(LIS3DH_DATARATE_POWERDOWN);
}

float motionUpdate() {
  if (!present) return 0;
  float hit = 0;
  const uint32_t now = millis();

  if (lis.haveNewData()) {
    sensors_event_t e;
    lis.getEvent(&e);
    const float x = e.acceleration.x, y = e.acceleration.y, z = e.acceleration.z;

    if (!primed) {
      px = x; py = y; pz = z;
      primed = true;
      return 0;
    }

    const float dx = x - px, dy = y - py, dz = z - pz;
    const float jerk = sqrtf(dx * dx + dy * dy + dz * dz);
    px = x; py = y; pz = z;
    // Hold the peak long enough (~50 ms) to still be there when the LIS3DH
    // click detector reports, which lags the impact by its time window.
    peakJerk = max(peakJerk * 0.95f, jerk);

    // Swing: how far the total acceleration is from 1 g. At rest |a| = g whatever
    // the hilt's angle, so this needs no gravity tracking and drops back the
    // instant a swing stops. Swinging adds centripetal/tangential acceleration.
    const float mag = sqrtf(x * x + y * y + z * z);
    restMag += (mag - restMag) * 0.0005f;               // self-calibrates the sensor's 1 g (~5 s)
    const float dev = fabsf(mag - restMag);
    lastHp = dev;
    float target = (dev - SWING_THRESHOLD) / SWING_FULL_SCALE;
    target = constrain(target, 0.0f, 1.0f);
    swing += (target - swing) * (target > swing ? SWING_ATTACK : SWING_RELEASE);

    // Any reading outside the at-rest noise band counts as movement.
    if (dev > STILL_MAX_DEV || jerk > STILL_MAX_JERK) lastMove = now;

    if (jerk > CLASH_THRESHOLD) hit = jerk;
  }

  // Hardware tap detector (INT1 is latched high until CLICK_SRC is read).
  if (digitalRead(PIN_ACC_INT) == HIGH) {
    const uint8_t src = lis.getClick();
    // Only trust a click if a real jolt backs it up; the end of a swing can
    // trip the click detector on its own.
    if ((src & 0x40) && peakJerk >= TAP_MIN_JERK) hit = max(hit, peakJerk);
  }

  if (hit > 0 && now - lastHit > CLASH_HOLDOFF_MS) {
    lastHit = now;
    return constrain(hit / CLASH_FULL_SCALE, 0.0f, 1.0f);
  }
  return 0;
}

float motionSwing() { return swing; }

// No sensor → never report stillness, so auto-off can't trigger blind.
uint32_t motionStillMs() { return present ? millis() - lastMove : 0; }
float motionRaw()   { return lastHp; }
float motionJerk()  { return peakJerk; }
