# nixie_volume
code for a nixie volume display using arduino nano 

## Building

Board: Arduino Nano, Processor: ATmega328P (Old Bootloader)

| Library | Version | Source |
|---|---|---|
| Oversample | 0.4.0 | vendored in `src/Oversample/` (no install needed) |
| IRremote | 4.7.1 | Library Manager |
| RTClib | 2.1.4 | Library Manager (requires Adafruit BusIO 1.17.4) |

Oversample library is from: https://github.com/stylesuxx/oversample

Arduino AVR Boards core: 1.8.8

With arduino-cli, `sketch.yaml` installs and uses exactly these versions:

```
arduino-cli compile --profile nano
arduino-cli upload --profile nano -p COM3
```

## Driver

This driver may be required to communicate with the old bootloader version of the Arduino Nano: https://github.com/wemos/ch340_driver/tree/master
