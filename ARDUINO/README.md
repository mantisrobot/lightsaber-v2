# Saber V2 firmware

Arduino firmware for the Saber V2 PCB with a Seeed Studio XIAO SAMD21. It uses the V1 sounds, colours and mirrored blade. V2 adds a LIS3DH accelerometer, so the saber now reacts to movement:

- **Swing:** the hum rises in pitch, a second, higher hum layer fades in, and the blade shimmer speeds up. This works at any hilt angle.
- **Tap / clash:** a noise burst, a pitch kick and a white blade flash, scaled by how hard the hit was.
- **Auto-off:** if the saber is lit but hasn't moved for 60 s, it retracts and goes to sleep.

| Folder | Contents |
|--------|----------|
| `Saber2/` | The saber firmware. Open `Saber2/Saber2.ino` in the Arduino IDE. |
| `HwDiag/` | Hardware test sketch. It checks the I2C scan, LIS3DH WHO_AM_I and INT1, and streams the accelerometer and button over serial. Send `d` to re-run the checks. |
| `audio/` | Source WAVs (16 kHz, 8-bit mono). The firmware uses `ON_1S`, `OFF_06S` and `hum_3sm`, embedded as C arrays in `Saber2/sounds/`. |

## Controls

| Action | Result |
|--------|--------|
| Press (asleep) | Ignite. The blade grows in step with the ignition sound. |
| Short press (lit) | Retract, save the colour, deep sleep. |
| Long press (lit, 1 s) | Next colour (red, yellow, green, blue, purple, white). It's saved when the saber retracts. |
| No movement for 60 s | Retract and sleep, the same as a short press. |

## Setup

1. **Board:** add the Seeed boards URL in *File → Preferences → Additional boards manager URLs*:
   `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
   Then install **Seeed SAMD Boards** and select **Seeeduino XIAO**. Tested with 1.8.5.
2. **Libraries:** install these from the Library Manager. The tested versions are shown.

   | Library | Tested | Used for |
   |---------|--------|----------|
   | Adafruit LIS3DH | 1.2.4 | Accelerometer. It also installs Adafruit Unified Sensor and Adafruit BusIO. |
   | Adafruit NeoPixel | 1.10.6 | Blade |
   | Adafruit Zero DMA Library | 1.1.0 | Audio: DMA feeds the DAC, so sound doesn't glitch while the blade updates |
   | FlashStorage | 1.0.0 | Saves the chosen colour. A copy is in `../LIBS`. |
   | Arduino Low Power | 1.2.2 | Deep sleep and button wake. It also installs RTCZero. A copy is in `../LIBS`. |

   The V2 firmware has its own audio engine, so it **doesn't need** the modified SAMD21 Audio Player library in `../LIBS`.
3. Open `Saber2/Saber2.ino`, then compile and upload.

## Uploading

After reset the saber stays awake for 8 s, so USB serial and uploads work. Then it sleeps and drops off USB. To upload while it's asleep, **double-tap the XIAO's reset pads**. The orange LED breathes while the bootloader waits. Then click Upload.

## Tuning

All settings are in `Saber2/config.h`. Set `MOTION_TELEMETRY` to `true` to print swing (`sw`), deviation from 1 g (`raw`) and jerk every 100 ms while the saber is lit (115200 baud). Then adjust these settings:

| Setting | Effect |
|---------|--------|
| `PIXELS_PER_SIDE`, `BLADE_MIRRORED` | Blade length and layout (V1: 42 per side, folded and mirrored) |
| `TAP_THRESHOLD`, `TAP_MIN_JERK` | Tap sensitivity. Lower values catch lighter taps. Raise `TAP_MIN_JERK` if stopping a swing registers as a hit. |
| `CLASH_THRESHOLD` | A jolt this big counts as a hit even if the tap detector misses it |
| `SWING_THRESHOLD`, `SWING_FULL_SCALE` | How hard a swing must be before the sound starts to change, and how hard it must be for the full effect |
| `SWING_ATTACK`, `SWING_RELEASE` | How fast the swing sound rises and falls |
| `HUM_PITCH_SWING`, `SWING_LAYER_*` | How much the hum bends, and how loud and high the swing layer is |
| `AUTO_OFF_MS` | Idle time before auto-off. 0 disables it. |
| `STILL_MAX_DEV`, `STILL_MAX_JERK` | What counts as still. Raise these if vibration keeps the saber lit. |
| `AUDIO_SAMPLE_RATE` | 16000 plays V1's sounds 1:1 |

Volume is set with the trimmer on the PCB.

## Replacing sounds

Sounds must be 8-bit unsigned mono WAVs. 16 kHz matches the playback rate. Each header in `Saber2/sounds/` holds a whole `.wav` file, header included, as `const signed char saberOn[]` (or `saberOff` / `saberHum`), followed by its `…Size` line. The firmware parses the WAV header and removes any DC offset itself. To swap a sound, convert the new file to a byte array (for example with `xxd -i`), then paste the bytes into the existing array and keep the names.
