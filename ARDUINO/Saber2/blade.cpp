#include "blade.h"
#include "config.h"
#include "power.h"
#include <Adafruit_NeoPixel.h>
#include <FlashStorage.h>

static Adafruit_NeoPixel strip(NUM_PIXELS, PIN_PIXEL, NEO_GRB + NEO_KHZ800);

// V1 colours, tuned to keep total draw under ~650 mA (PicoBlade wire limit).
static const uint32_t COLOURS[] = {
  0xA00000,  // red
  0x784200,  // yellow
  0x007200,  // green
  0x0000B0,  // blue
  0x600060,  // purple
  0x402855,  // white
};
static constexpr uint8_t NUM_COLOURS = sizeof(COLOURS) / sizeof(COLOURS[0]);
static constexpr int32_t FLASH_WHITE = 64;   // clash flash target per channel (current budget)

FlashStorage(colourStore, uint8_t);
static uint8_t colourIdx = 0;
static uint8_t savedIdx = 0xFF;

// 256-entry sine table, ±127, for the shimmer wave.
static int8_t sine[256];
static uint16_t wavePhase = 0;

void bladeInit() {
  for (uint16_t i = 0; i < 256; i++) sine[i] = (int8_t)(127.0f * sinf(i * 6.2831853f / 256));
  savedIdx = colourStore.read();           // erased flash reads 0xFF
  colourIdx = (savedIdx < NUM_COLOURS) ? savedIdx : 0;
}

void bladePowerOn() {
  pinMode(PIN_PIXEL, OUTPUT);
  digitalWrite(PIN_PIXEL, LOW);
  digitalWrite(PIN_PXL_PWR, HIGH);         // low-side switch closes the strip's ground
  delay(2);
  strip.begin();
  strip.clear();
  strip.show();
}

void bladePowerOff() {
  strip.clear();
  strip.show();
  delay(1);
  digitalWrite(PIN_PXL_PWR, LOW);
  pinDisconnect(PIN_PIXEL);                // no driver, buffer or pull: unpowered strip can't draw through it
}

static inline void setMirrored(uint16_t i, uint8_t r, uint8_t g, uint8_t b) {
  strip.setPixelColor(i, r, g, b);
  if (BLADE_MIRRORED) strip.setPixelColor(NUM_PIXELS - 1 - i, r, g, b);
}

void bladeDraw(float length, float swing, float flash) {
  const uint32_t c = COLOURS[colourIdx];
  const int32_t cr = (c >> 16) & 0xFF, cg = (c >> 8) & 0xFF, cb = c & 0xFF;

  // Travelling wave as V1: random spatial frequency + phase step each frame.
  const uint8_t spatial = 14 + random(18);                  // table steps per pixel
  wavePhase -= 2 + random(8) + (uint16_t)(swing * 12);       // swing makes it race
  const int32_t amp = 70 + (int32_t)(swing * 60);            // /256 shimmer depth
  const int32_t fl = (int32_t)(flash * 256);

  const float lit = length * PIXELS_PER_SIDE;
  for (uint16_t i = 0; i < PIXELS_PER_SIDE; i++) {
    float f = lit - i;                                       // partial pixel at the tip
    if (f <= 0) { setMirrored(i, 0, 0, 0); continue; }
    const int32_t tip = f >= 1 ? 256 : (int32_t)(f * 256);

    const int32_t w = 256 + ((sine[(uint8_t)(wavePhase + i * spatial)] * amp) >> 7);
    int32_t r = (cr * w) >> 8, g = (cg * w) >> 8, b = (cb * w) >> 8;
    // Flash toward a dim white (64,64,64 ≈ V1's white power budget), not 255.
    r += ((FLASH_WHITE - r) * fl) >> 8;  g += ((FLASH_WHITE - g) * fl) >> 8;  b += ((FLASH_WHITE - b) * fl) >> 8;
    r = (r * tip) >> 8;          g = (g * tip) >> 8;          b = (b * tip) >> 8;
    setMirrored(i, constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255));
  }
  strip.show();
}

void bladeNextColour() { colourIdx = (colourIdx + 1) % NUM_COLOURS; }

void bladeSaveColour() {
  if (colourIdx != savedIdx) {
    colourStore.write(colourIdx);
    savedIdx = colourIdx;
  }
}
