#include "power.h"
#include "config.h"
#include <ArduinoLowPower.h>

static void onWake() {}

void pinDisconnect(uint8_t pin) {
  const EPortType port = g_APinDescription[pin].ulPort;
  const uint32_t  bit  = g_APinDescription[pin].ulPin;
  PORT->Group[port].DIRCLR.reg = (1u << bit);
  PORT->Group[port].PINCFG[bit].reg = 0;          // INEN=0, PULLEN=0, PMUXEN=0
}

// XIAO on-board LEDs (user L, TX, RX) are active-LOW: drive HIGH = off.
// The USB core lights TX/RX on traffic and only clears them on a later USB
// frame, so after detaching USB one can be left lit for the whole sleep.
static void onboardLedsOff() {
  static const uint8_t leds[] = {LED_BUILTIN, PIN_LED_TXL, PIN_LED_RXL};
  for (uint8_t pin : leds) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
  }
}

void powerSafePins() {
  pinMode(PIN_AMP_SD, OUTPUT);      digitalWrite(PIN_AMP_SD, LOW);       // PAM8302 shutdown (~1 µA)
  pinMode(PIN_PXL_PWR, OUTPUT);     digitalWrite(PIN_PXL_PWR, LOW);      // strip ground open
  pinDisconnect(PIN_PIXEL);                                              // floats with the strip
  pinMode(PIN_STATUS_LED, OUTPUT);  digitalWrite(PIN_STATUS_LED, LOW);
  pinMode(PIN_AUDIO, OUTPUT);       digitalWrite(PIN_AUDIO, LOW);        // 0 V across the volume pot
  pinMode(PIN_BUTTON, INPUT_PULLUP);                                     // no current while released
  pinMode(PIN_ACC_INT, INPUT);                                           // driven by LIS3DH push-pull INT1
  pinMode(PIN_SPARE_1, INPUT_PULLUP);                                    // unconnected: pull-up draws nothing
  pinMode(PIN_SPARE_2, INPUT_PULLUP);
  onboardLedsOff();
}

void powerSleepUntilButton() {
  powerSafePins();

  // ArduinoLowPower clocks the EIC from OSCULP32K so edge wake works in standby.
  LowPower.attachInterruptWakeup(PIN_BUTTON, onWake, FALLING);
  USBDevice.detach();
  onboardLedsOff();                 // after detach: no USB frame left to undo it
  LowPower.deepSleep();

  // --- awake again ---
  detachInterrupt(digitalPinToInterrupt(PIN_BUTTON));
  USBDevice.attach();
}
