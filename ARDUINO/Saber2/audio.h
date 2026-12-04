#pragma once
#include <Arduino.h>

// DAC audio on A0, fed by DMA from TC5 at AUDIO_SAMPLE_RATE, so NeoPixel.show()
// (interrupts off) can't glitch the sound.
//
// Voices mixed in the DMA callback:
//   FX     — one-shot WAV (ignite / retract)
//   HUM    — looping hum WAV, pitch + gain set from swing
//   SWING  — second copy of the hum, pitched up, faded in by swing intensity
//   CLASH  — synthesised noise burst + pitch kick, scaled by hit strength
//
// Sounds are V1's 8-bit WAVs embedded as C arrays (sounds/*.h). The RIFF
// header is parsed at start-up, so any 8-bit mono WAV converted the same way
// can be dropped in.

enum SoundFx : uint8_t { FX_IGNITE, FX_RETRACT };

void     audioInit();                 // once, in setup()
void     audioBegin();                // DAC up, DMA running, amp on
void     audioEnd();                  // amp off, DMA stopped, DAC off, A0 → 0 V

void     audioPlay(SoundFx fx);
bool     audioFxPlaying();
uint32_t audioFxMs(SoundFx fx);       // length of an FX sound in ms

// gain 0..1, pitch 1.0 = original
void     audioSetHum(float gain, float pitch);
void     audioSetSwing(float gain, float pitch);
void     audioClash(float strength);  // strength 0..1
