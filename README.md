# minifig_lightsaber
Giant Scale Minifig Lightsaber V2 Source

This source includes two libraries that have not been written by me. The FlashStorage library and the samd21 audio library. However, I have made changes to tbe audio library to include a loop sample function.

![Lightsaber](IMAGES/IMG_9562.jpg "Minifig Lightsaber V2")

Check out the origonal build video here:
[![Watch the video](https://github.com/mantisrobot/lightsaber-v2/blob/main/Giant%20Minifig%20Lightsaber%20Thumbnail.png)](https://youtu.be/vEG3ZCfwG9I)

Suport my channel by purchaseing the STL files here:
https://www.threeding.com/category/all?keyword=mantisrobot

## PCB & Schematic
Eagle & Gerber files avaialble in EAGLE folder
![schematic](https://github.com/mantisrobot/lightsaber-v2/blob/main/PCB/saber_schematic_V2.png?raw=true "Schematic")
![PCB](https://github.com/mantisrobot/lightsaber-v2/blob/main/PCB/PCB.jpg?raw=true "PCB") 

## Arduino Project
The firmware is in the [ARDUINO](ARDUINO) folder. Open `ARDUINO/Saber2/Saber2.ino` in the Arduino IDE. V2 adds motion: swinging changes the hum, taps and clashes give a hit sound and a blade flash, and the saber switches itself off after a minute without movement.

- [Firmware setup, libraries, uploading and tuning](ARDUINO/README.md)
- [Pin map and build notes](ARDUINO/HARDWARE.md). This covers removing the XIAO's green power LED (sleep current drops to 160 µA, about 650 days of standby) and the battery-feed diode needed on V2.4 boards.

The V2 firmware has its own audio engine, so it doesn't need the modified audio library in LIBS. That library is kept for the V1 code.

## Parts List
Reference links provided in the [Parts List](https://github.com/mantisrobot/lightsaber-v2/blob/main/Denton%20Saber%20V2%20Parts.xls)

## Amazon US Links:
XAIO Samd21: https://link.amazon/B08Z0KgHp
1W Oval Speaker: https://link.amazon/A03Al3ymo
Neopixel Strip: https://link.amazon/B0aUFBCfG
PLA-CF: https://link.amazon/B00OhJldQ 

## Amazon UK Links:
XAIO Samd21: https://link.amazon/B0bqC1Ujs
1W Oval Speaker: https://link.amazon/B0879tcsC
Neopixel Strip: https://amzn.to/3VzjxaM
3.7V 18650 LiPo Battery: https://link.amazon/B04XHIo7r
PLA-CF: https://link.amazon/B01vOPMli
Polycarbonate Tube (30x27x300): https://www.ebay.co.uk/itm/276693351932

## Build Images

![Two finished sabers](IMAGES/IMG_9560.jpg "Two finished sabers")
*Two finished sabers: a grey hilt, and a clear hilt showing the battery and wiring inside.*

![Display stand](IMAGES/IMG_9561.jpg "Display stand")
*The display stand, with a minifig hand to hold the saber.*

![Printed hilt halves](IMAGES/IMG_9563.jpg "Printed hilt halves")
*Printed hilt halves.*

![Saber PCB](IMAGES/IMG_9564.jpg "Saber PCB")
*The Saber PCB, with the accelerometer, amp, charger, volume trimmer and the blade and speaker connectors. The XIAO SAMD21 mounts on the through-hole pads.*


