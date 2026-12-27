# MAX2871 library for Arduino

This library tunes a MAX2871 frequency synthesizer from an Arduino sketch. You give it the reference clock and the frequency you want. It programs the chip.

The part covers **23.5 MHz to 6000 MHz**.

A complete program is in the Tune Output example under `examples/`. Start there. Change the pin numbers, the reference clock, and the output frequency to match your board. Register maps and other detail are in [TECHNICAL_README.md](TECHNICAL_README.md).

## Install

1. Download this repository and put the folder in your Arduino `libraries` directory, or use **Sketch → Include Library → Add .ZIP Library**.
2. Copy `bitfield.h` into that library's `src` folder. The library needs this one extra header, and it is not included here. On this machine it is `~/projects/embedded-libs/include/bitfield.h`.
3. Restart the Arduino IDE if it was already open.

The example sketch includes `max2871.h`.

## Wiring

The library does not choose the pins. Connect the Arduino to the MAX2871 and set those pin numbers in the example sketch.

| Signal | What it does |
| --- | --- |
| CLK | Clock |
| DATA | Data into the chip |
| LE | Latch. Pulse this high after each word sent to the chip. |
| MUX | Lock detect, if you want to read it |
| Reference clock | A clock source wired to the chip, such as a 60 MHz oscillator |

## What you can ask it to do

The library counts frequency in kilohertz. 42 MHz is 42000. The example sketch turns a megahertz number into that count. Use the same conversion for every frequency you pass in.

`setFrequency()` tunes the output. A request below 23.5 MHz or above 6000 MHz is ignored, and the output stays where it was.

`outputSelect()` turns the outputs on or off. You can enable both, only A, only B, or neither.

`outputPower()` sets the level on the output you choose. The chip accepts four levels: −4, −1, +2, and +5 dBm.

`fmn2freq()` reads the frequency back, in kilohertz. Divide by 1000 to show it in megahertz.

`isLocked()` reads the MUX pin. The built-in startup settings use that pin as lock detect.

## License

Copyright (c) 2025 Mark Stanley. Source headers say GPL-3.0-or-later.

## More detail

[TECHNICAL_README.md](TECHNICAL_README.md) is the programming reference.

The chip itself is described on the [MAX2871 product page](https://www.analog.com/en/products/max2871.html).
