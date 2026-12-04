#include "audio.h"
#include "config.h"
#include <Adafruit_ZeroDMA.h>

// V1 sound files (8-bit unsigned PCM WAV stored as signed char arrays).
#include "sounds/ON_1S.h"
#include "sounds/OFF_06S.h"
#include "sounds/HUM_3SM.h"

// ---------------------------------------------------------------------------
// Sample bank
// ---------------------------------------------------------------------------
struct Sample {
  const uint8_t *data = nullptr;
  uint32_t len = 0;        // samples
  uint32_t rate = 16000;   // Hz
  int16_t  dc = 128;       // mean value, subtracted so gain changes don't thump
};

static Sample sIgnite, sRetract, sHum;

static uint32_t rd32(const uint8_t *p) {
  return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

// Find the fmt and data chunks in a RIFF/WAVE image.
static void loadWav(Sample &s, const signed char *raw, uint32_t size, bool measureDc) {
  const uint8_t *f = (const uint8_t *)raw;
  s.data = f; s.len = size;                                // fallback: raw bytes
  if (size >= 12 && !memcmp(f, "RIFF", 4) && !memcmp(f + 8, "WAVE", 4)) {
    uint32_t p = 12;
    while (p + 8 <= size) {
      const uint32_t sz = rd32(f + p + 4);
      if (!memcmp(f + p, "fmt ", 4) && sz >= 16) s.rate = rd32(f + p + 12);
      if (!memcmp(f + p, "data", 4)) {
        s.data = f + p + 8;
        s.len = min(sz, size - p - 8);
        break;
      }
      p += 8 + sz + (sz & 1);
    }
  }
  if (measureDc && s.len) {
    uint32_t sum = 0;
    for (uint32_t i = 0; i < s.len; i++) sum += s.data[i];
    s.dc = sum / s.len;
  }
}

// ---------------------------------------------------------------------------
// Voices
// ---------------------------------------------------------------------------
struct Voice {
  const Sample *smp = nullptr;
  uint32_t idx = 0;
  uint16_t frac = 0;
  uint32_t baseStep = 0;   // 16.16 step for pitch 1.0 (sample rate → output rate)
  bool loop = false;
  bool active = false;
  int32_t gainNow = 0;     // 0..256 (ramped per buffer, callback-owned)

  void start(const Sample *s, bool looping) {
    smp = s; idx = 0; frac = 0; loop = looping; active = (s && s->len > 1);
    baseStep = (uint32_t)(((uint64_t)s->rate << 16) / AUDIO_SAMPLE_RATE);
  }

  // Returns the next interpolated sample, centred on 0 (about ±128).
  inline int32_t next(uint32_t step) {
    const uint8_t *d = smp->data;
    const uint32_t n = smp->len;
    uint32_t i1 = idx + 1;
    if (i1 >= n) i1 = loop ? 0 : idx;
    const int32_t a = d[idx], b = d[i1];
    const int32_t v = a + (((b - a) * frac) >> 16) - smp->dc;
    const uint32_t f = frac + step;
    idx += f >> 16;
    frac = f & 0xFFFF;
    if (idx >= n) {
      if (loop) idx %= n;
      else { active = false; idx = n - 1; }
    }
    return v;
  }
};

static Voice vFx, vHum, vSwing;

// Parameters written by the main loop (0..256 gain, 16.16 pitch multiplier).
static volatile int32_t  pHumGain = 0,   pSwingGain = 0;
static volatile uint32_t pHumPitch = 65536, pSwingPitch = 65536;
static volatile uint16_t pClashEnv = 0;
static volatile bool     pFxStart = false;
static const Sample *volatile pFxSample = nullptr;

// Callback-only state
static uint16_t lfsr = 0xACE1;
static uint16_t clashEnv = 0;

// ---------------------------------------------------------------------------
// DMA double buffer
// ---------------------------------------------------------------------------
static constexpr uint16_t BUF_LEN = 256;   // ~11.6 ms per half at 22.05 kHz
static uint16_t buf[2][BUF_LEN];
static Adafruit_ZeroDMA dma;
static volatile uint8_t nextFill = 0;

static inline uint32_t mulStep(uint32_t base, uint32_t pitch) {
  return (uint32_t)(((uint64_t)base * pitch) >> 16);
}

static void fillBuffer(uint16_t *out) {
  if (pFxStart) { vFx.start(pFxSample, false); pFxStart = false; }
  if (pClashEnv) { if (pClashEnv > clashEnv) clashEnv = pClashEnv; pClashEnv = 0; }

  // Clash kicks the hum pitch briefly for a "zap" on impact.
  const uint32_t kick = 65536 + ((uint32_t)clashEnv >> 3);
  const uint32_t humStep   = mulStep(mulStep(vHum.baseStep, pHumPitch), kick);
  const uint32_t swingStep = mulStep(vSwing.baseStep, pSwingPitch);

  // Ramp gains linearly across the buffer to avoid zipper noise.
  const int32_t humG0 = vHum.gainNow,   humG1 = pHumGain;
  const int32_t swG0  = vSwing.gainNow, swG1  = pSwingGain;

  for (uint16_t i = 0; i < BUF_LEN; i++) {
    int32_t mix = 0;

    if (vFx.active) mix += vFx.next(vFx.baseStep) * 256;

    const int32_t hg = humG0 + (humG1 - humG0) * i / BUF_LEN;
    mix += vHum.next(humStep) * hg;

    const int32_t sg = swG0 + (swG1 - swG0) * i / BUF_LEN;
    if (sg) mix += vSwing.next(swingStep) * sg;
    else    vSwing.next(swingStep);                     // keep phase moving

    mix >>= 8;                                          // back to ±128-ish units

    lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u);      // 16-bit Galois LFSR
    if (clashEnv) {
      mix += ((int32_t)(int16_t)lfsr >> 8) * (clashEnv >> 8) >> 8;
      clashEnv -= (clashEnv >> 11) + 1;                 // ~90 ms decay
    }

    int32_t s = mix * AUDIO_MASTER_GAIN;                // unfiltered, as V1
    if (s > 511) s = 511; else if (s < -512) s = -512;
    out[i] = (uint16_t)(s + DAC_MID);
  }
  vHum.gainNow = humG1;
  vSwing.gainNow = swG1;
}

static void dmaDone(Adafruit_ZeroDMA *) {
  fillBuffer(buf[nextFill]);
  nextFill ^= 1;
}

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
static void dacWrite(uint16_t v) {
  DAC->DATA.reg = v;
  while (DAC->STATUS.bit.SYNCBUSY) {}
}

static void tc5Start() {
  GCLK->CLKCTRL.reg = GCLK_CLKCTRL_CLKEN | GCLK_CLKCTRL_GEN_GCLK0 | GCLK_CLKCTRL_ID_TC4_TC5;
  while (GCLK->STATUS.bit.SYNCBUSY) {}
  TC5->COUNT16.CTRLA.reg = TC_CTRLA_SWRST;
  while (TC5->COUNT16.CTRLA.bit.SWRST) {}
  TC5->COUNT16.CTRLA.reg = TC_CTRLA_MODE_COUNT16 | TC_CTRLA_WAVEGEN_MFRQ | TC_CTRLA_PRESCALER_DIV1;
  TC5->COUNT16.CC[0].reg = (uint16_t)(F_CPU / AUDIO_SAMPLE_RATE - 1);
  while (TC5->COUNT16.STATUS.bit.SYNCBUSY) {}
  TC5->COUNT16.CTRLA.bit.ENABLE = 1;
  while (TC5->COUNT16.STATUS.bit.SYNCBUSY) {}
}

static void tc5Stop() {
  TC5->COUNT16.CTRLA.bit.ENABLE = 0;
  while (TC5->COUNT16.STATUS.bit.SYNCBUSY) {}
}

// ---------------------------------------------------------------------------
// API
// ---------------------------------------------------------------------------
void audioInit() {
  loadWav(sIgnite,  saberOn,  saberOnSize,  true);
  loadWav(sRetract, saberOff, saberOffSize, true);
  loadWav(sHum,     saberHum, saberHumSize, true);

  dma.setTrigger(TC5_DMAC_ID_OVF);
  dma.setAction(DMA_TRIGGER_ACTON_BEAT);
  dma.allocate();
  for (uint8_t i = 0; i < 2; i++) {
    DmacDescriptor *d = dma.addDescriptor(buf[i], (void *)&DAC->DATA.reg, BUF_LEN,
                                          DMA_BEAT_SIZE_HWORD, true, false);
    d->BTCTRL.bit.BLOCKACT = DMA_BLOCK_ACTION_INT;   // interrupt after each half
  }
  dma.loop(true);
  dma.setCallback(dmaDone);
}

void audioBegin() {
  analogWriteResolution(10);
  analogWrite(PIN_AUDIO, 0);                         // core enables the DAC
  for (uint16_t v = 0; v <= DAC_MID; v += 4) { dacWrite(v); delayMicroseconds(40); }

  vFx.active = false;
  vHum.start(&sHum, true);
  vSwing.start(&sHum, true);
  vSwing.idx = sHum.len / 2;                         // decorrelate from main hum
  vHum.gainNow = vSwing.gainNow = 0;
  pHumGain = pSwingGain = 0;
  clashEnv = 0;

  for (uint16_t i = 0; i < BUF_LEN; i++) buf[0][i] = buf[1][i] = DAC_MID;
  nextFill = 0;
  tc5Start();
  dma.startJob();

  delay(5);
  digitalWrite(PIN_AMP_SD, HIGH);
}

void audioEnd() {
  digitalWrite(PIN_AMP_SD, LOW);
  dma.abort();
  tc5Stop();
  for (int16_t v = DAC_MID; v >= 0; v -= 4) { dacWrite(v); delayMicroseconds(40); }
  DAC->CTRLA.bit.ENABLE = 0;
  while (DAC->STATUS.bit.SYNCBUSY) {}
  pinMode(PIN_AUDIO, OUTPUT);
  digitalWrite(PIN_AUDIO, LOW);
}

void audioPlay(SoundFx fx) {
  pFxSample = (fx == FX_IGNITE) ? &sIgnite : &sRetract;
  pFxStart = true;
}

bool audioFxPlaying() { return pFxStart || vFx.active; }

uint32_t audioFxMs(SoundFx fx) {
  const Sample &s = (fx == FX_IGNITE) ? sIgnite : sRetract;
  return s.rate ? (s.len * 1000UL) / s.rate : 0;
}

static int32_t toGain(float g) {
  if (g < 0) g = 0; else if (g > 1) g = 1;
  return (int32_t)(g * 256);
}

void audioSetHum(float gain, float pitch) {
  pHumGain = toGain(gain);
  pHumPitch = (uint32_t)(pitch * 65536.0f);
}

void audioSetSwing(float gain, float pitch) {
  pSwingGain = toGain(gain);
  pSwingPitch = (uint32_t)(pitch * 65536.0f);
}

void audioClash(float strength) {
  if (strength < 0.15f) strength = 0.15f; else if (strength > 1) strength = 1;
  pClashEnv = (uint16_t)(strength * 65535);
}
