# Saber V2 — hardware map and build notes

The PCB carries a Seeed Studio **XIAO SAMD21** (ATSAMD21G18, 3.3 V logic) on the through-hole footprint U2. The firmware runs on both PCB V2.4 and V2.5. The only difference is the battery feed diode (see below).

## XIAO pin map

| XIAO pin | SAMD21 | Net | Connects to | Notes |
|----------|--------|-----|-------------|-------|
| D0 / A0 | PA02 | A0 | R13 10k trimmer → C6 1 µF → R8 100R → PAM8302 IN+ | 10-bit DAC audio; trimmer = volume |
| D1 | PA04 | SHDWN | PAM8302 SD | LOW = amp off |
| D2 | PA10 | LED | LED2 → R4 1k → GND | Status LED, HIGH = on |
| D3 | PA11 | IRQ | LIS3DH INT1 | Tap detector interrupt |
| D4 | PA08 | SDA | LIS3DH, 10k pull-up | I2C |
| D5 | PA09 | SCL | LIS3DH, 10k pull-up | I2C |
| D6 | PB08 | BTN | P1 pin 5, button to GND | INPUT_PULLUP; wakes from deep sleep |
| D7 | PB09 | PXL_PWR | R5 330R → Q1 IRLML0060 gate | HIGH = NeoPixels powered |
| D8 | PA07 | PIXEL | P1 pin 3 | NeoPixel data |
| D9, D10 | PA05, PA06 | — | unused | |

**Blade/hilt connector P1** (5-pin PicoBlade): 1 SWGND · 2 VBAT · 3 PIXEL · 4 GND · 5 BTN

## Subsystems

- **Accelerometer — LIS3DH (U4):** I2C address 0x18 (SA0 to GND). INT1 goes to D3. The firmware runs it at ±8 g and 400 Hz while lit, and powers it down in sleep.
- **Audio — PAM8302 (U1):** class-D, powered from VBAT. The speaker connects to P3 (2-pin PicoBlade). SD is on D1.
- **NeoPixels:** powered from VBAT and switched on the low side by Q1 (IRLML0060).
- **Charger — MCP73831 (U$1):** charges from the XIAO's USB 5 V. R2 2k2 sets about 455 mA. LED1 is on while charging.
- **Battery feed:** the XIAO SAMD21 has no battery input, so a Schottky diode (1N5817) feeds VBAT into the XIAO's 5V pin. The anode goes to VBAT and the cathode to 5V. On USB, the diode blocks 5 V from reaching the cell. V2.5 has the diode on the board as D1. On V2.4, fit a through-hole 1N5817 as a bodge: anode to the battery + (CN1), banded end to the XIAO's 5V pin. Never wire VBAT straight to 5V.

## Build notes

- **Remove the XIAO's green power LED.** It's on whenever the board has power, and it's the largest drain in sleep. Flick it off with a small screwdriver. Nothing else depends on it.
- **Sleep current:** 160 µA measured with the green LED removed. That's about 650 days of standby on a 2,500 mAh cell.
  - If you keep the LED (an estimate, not measured): it's fed from 3V3 through 1k, which adds about 0.4–1.2 mA. That gives roughly 2.5–6 months of standby.
  - For comparison, V1 was ~400 µA modified and ~2.5 mA unmodified.
- **Uploading:** after reset the saber sleeps within 8 s and drops off USB. Double-tap the XIAO's reset pads to enter the bootloader, then upload.
- **Volume:** set it with the trimmer. About three-quarters of the way up is typical.
- **NeoPixel data:** the pixels run at VBAT (up to 4.2 V) with 3.3 V data. That's normally fine, though slightly marginal on a full battery.
- **Battery level:** there's no divider from the battery to an ADC pin, so the firmware can't read battery voltage.

## Firmware power details

- When the saber sleeps, the amp (D1) and pixel power (D7) are driven LOW.
- **D8 (pixel data) is fully disconnected in sleep** (PINCFG = 0), not driven LOW. With the low-side switch open, the strip's ground floats, and a LOW data pin would phantom-power the first pixel through its clamp diode.
- The XIAO's user, TX and RX LEDs are active-LOW. They're driven HIGH (off) after USB detaches.
- The spare pins have pull-ups enabled, so they can't float.
