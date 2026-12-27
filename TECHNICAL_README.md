# MAX2871 PLL Synthesizer Library

Detailed reference for the driver. Install steps and a first sketch are in [README.md](README.md).

Driver for the MAX2871 wideband PLL/VCO. Output frequencies are integer kilohertz, from 23500 kHz (23.5 MHz) through 6000000 kHz (6000 MHz).

The driver calculates the fractional divider and writes registers 0 through 5. It does not own board pins. The caller supplies a transport that clocks a 32-bit word into the chip and a delay used by the startup sequence.

## Frequency units

Pass the reference and the requested output in kilohertz.

| Call | Example | Meaning |
| --- | --- | --- |
| `MAX2871(60000, transport, timing)` | 60 MHz reference | 60000 kHz |
| `setFrequency(42000)` | 42 MHz output | 42000 kHz |
| `fmn2freq()` | return value | kilohertz |

A megahertz value has to be converted before the call. Truncating `mhz * 1000` is one kilohertz low for some three-decimal inputs (`32.001` MHz becomes `32000.999999999996`). Round to the nearest kilohertz:

```cpp
uint32_t khz = static_cast<uint32_t>(lround(mhz * 1000.0));
```

`setFrequency()` rejects a target below 23500 kHz or above 6000000 kHz. On rejection it clears `Fpfd`, `Frac`, `M`, `N`, and `DIVA`, leaves the shadow registers unchanged, and does not write the chip. `fmn2freq()` then returns 0.

## Hardware contract

Construct the driver with one object that implements both of these interfaces, or with two objects:

- `I_MAX2871Transport::spiWriteRegister(uint32_t)` shifts 32 bits, MSB first, and latches LE. The driver does not pulse LE itself.
- `I_MAX2871Transport::readMuxout()` returns the MUXOUT pin. `isLocked()` returns that value directly.
- `IDelayProvider::delayMs(uint32_t)` provides the 20 ms pause in the power-up write sequence.

`ArduinoHAL` is a hardware-SPI implementation of those two interfaces. Only the third constructor argument is stored, and that argument is the MUXOUT pin. `spiWriteRegister()` sends the payload with two `SPI.transfer16()` calls. It does not call `SPI.begin()`, it does not open an SPI transaction, and it does not pulse LE. `begin()` is empty. A board that latches on LE needs that edge inside `spiWriteRegister()`.

## Quick start

This programs a 42 MHz carrier from a 60 MHz reference. The transport bit-bangs CLK, DATA, and LE, which is the sequence `spiWriteRegister()` is required to finish.

```cpp
#include <Arduino.h>
#include <math.h>
#include <max2871.h>

static constexpr uint8_t PIN_CLK  = A1;
static constexpr uint8_t PIN_DATA = A2;
static constexpr uint8_t PIN_LE   = A3;
static constexpr uint8_t PIN_MUX  = 3;
static constexpr uint32_t REF_KHZ = 60000;   // 60 MHz
static constexpr double   RF_MHZ  = 42.0;

class BitBangTransport : public I_MAX2871Transport, public IDelayProvider {
public:
    BitBangTransport(uint8_t clk, uint8_t data, uint8_t le, uint8_t mux)
        : _clk(clk), _data(data), _le(le), _mux(mux) {}

    void begin() {
        pinMode(_clk, OUTPUT);
        pinMode(_data, OUTPUT);
        pinMode(_le, OUTPUT);
        pinMode(_mux, INPUT);
        digitalWrite(_clk, LOW);
        digitalWrite(_data, LOW);
        digitalWrite(_le, LOW);
    }

    void delayMs(uint32_t ms) override { delay(ms); }

    void spiWriteRegister(uint32_t value) override {
        digitalWrite(_le, LOW);
        shiftOut(_data, _clk, MSBFIRST, static_cast<uint8_t>(value >> 24));
        shiftOut(_data, _clk, MSBFIRST, static_cast<uint8_t>(value >> 16));
        shiftOut(_data, _clk, MSBFIRST, static_cast<uint8_t>(value >> 8));
        shiftOut(_data, _clk, MSBFIRST, static_cast<uint8_t>(value));
        digitalWrite(_le, HIGH);
        delayMicroseconds(10);
        digitalWrite(_le, LOW);
    }

    bool readMuxout() override { return digitalRead(_mux) == HIGH; }

private:
    uint8_t _clk, _data, _le, _mux;
};

BitBangTransport io(PIN_CLK, PIN_DATA, PIN_LE, PIN_MUX);
MAX2871 lo(REF_KHZ, io, io);

void setup() {
    io.begin();
    lo.begin();                              // program the startup register image
    lo.outputSelect(RF_ALL);
    lo.outputPower(+5, RF_ALL);
    lo.setFrequency(static_cast<uint32_t>(lround(RF_MHZ * 1000.0)));
}

void loop() {}
```

`begin()` loads the built-in startup image and writes it twice. The first pass writes register 5, waits 20 ms, writes register 4 with both RF outputs disabled, then writes registers 3, 2, 1, and 0. The second pass writes registers 5 through 0 from the shadow copy. The image currently in `defaultRegisters` is the 60 MHz output / 66 MHz reference set. Pass a `max2871Registers` to the second constructor to start from a different image.

## API

```cpp
explicit MAX2871(uint32_t refKHz, I_MAX2871Transport& transport, IDelayProvider& timing);
MAX2871(uint32_t refKHz, I_MAX2871Transport& transport, IDelayProvider& timing,
        const max2871Registers& startupRegisters);

void begin();
void reset();
void setReferenceKHz(uint32_t refKHz);          // used by the next calculation
void setFrequency(uint32_t freqKHz);            // 23500 .. 6000000
bool setFrequency(uint16_t frac, uint16_t modulus, uint16_t n, uint8_t diva);
uint32_t fmn2freq();                            // kilohertz, or 0 when M is 0
void outputSelect(RFOutPort port = RF_ALL);
void outputPower(int dBm, RFOutPort port = RF_ALL);
bool isLocked();
```

`setReferenceKHz()` stores the reference. The next `setFrequency()` or `freq2FMN()` uses it. The reference divider `R` is set to 1, so the phase-detector frequency is `refKHz`.

`setFrequency(frac, modulus, n, diva)` writes an explicit divider tuple. It returns false, and leaves the chip alone, when the reference is outside 10000–125000 kHz (140000 kHz for an integer-N startup image), `modulus` is outside 2–4095, `frac >= modulus`, `diva > 7`, or `n` is outside the mode's legal range.

`outputSelect()` uses the shared port enum:

| Value | RF outputs |
| --- | --- |
| `RFNONE` (0) | both off |
| `RF_A` (1) | A on, B off |
| `RF_B` (2) | A off, B on |
| `RF_ALL` (0xFF) | both on |

Any other value, including 3, turns both outputs off. `RF_C` and `RF_D` exist for other synthesizers and do not address a MAX2871 port.

`outputPower()` accepts −4, −1, +2, and +5 dBm. Any other level returns without changing the stored power.

After a successful tune, `Frac`, `M`, `N`, `DIVA`, `Fpfd`, and `R` hold the values written into the shadow registers. `Curr.Reg` is the writable copy. `defaultRegisters` is the read-only startup image.

## Building

PlatformIO project. The default environment is `feather`.

```bash
pio run -e uno
pio run -e mega
pio run -e feather
```

Upload with `pio run -e uno -t upload` (port `/dev/ttyUSB0`), `pio run -e mega -t upload` (port `/dev/ttyACM0`), or `pio run -e feather -t upload`.

Register-field helpers come from `bitfield.h`. `platformio.ini` and `library.json` add `-I/home/mark/projects/embedded-libs/include`. Move that path if the header lives somewhere else.

`examples/ci_smoke` still includes `smoke_hal.h` and passes a megahertz reference into the constructor. That sketch does not match this driver.

## Tests

`test/test_pc` checks the kilohertz frequency math with Unity. It includes `mock_hal.h`, which is not in this tree. `test/test_feather` is the hardware test and runs on the `feather` environment.

## License

Source headers say GPL-3.0-or-later, copyright (c) 2025 Mark Stanley. `library.json` says `GPL-2.0-only`. This repository has no `LICENSE` file.

## References

- [MAX2871 product page](https://www.analog.com/en/products/max2871.html)
- [PlatformIO](https://docs.platformio.org/)
