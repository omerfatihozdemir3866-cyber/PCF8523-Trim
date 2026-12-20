# PCF8523Trim

[![Checks](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/actions/workflows/build.yml/badge.svg)](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/actions) · [Türkçe](README.tr.md) · [PCF8523 datasheet](https://www.nxp.com/docs/en/data-sheet/PCF8523.pdf) · [MIT](LICENSE)

Estimate a PCF8523 offset setting from measured clock drift and the current trim. Compare two correction modes, predict residual error and optionally verify a register write.

**Experimental 0.1.0.** Register simulation only. Physical verification on PCF8523 hardware is pending.

## Quick start

Install [the tagged ZIP](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/archive/refs/tags/v0.1.0.zip) using Arduino IDE → Sketch → Include Library → Add .ZIP Library. Select an ESP32 board with Arduino-ESP32 3.x. Open [QuickStart](examples/QuickStart/QuickStart.ino) and set the serial monitor to 115200 baud.

Use the board's SDA and SCL pins, a common ground and 3.3 V compatible signals. Verify power and pull-ups against the board schematic. Address 0x68 does not establish the identity of the chip. Check the part number before use. Call `Wire.begin()` first. Pass another initialized TwoWire instance to the constructor to use a separate bus.

## Usage

Read the current calibration with `read(setting)`. Pass a multi-day drift in ppm to `suggest(observed, current, targetMode, proposal)` with positive values for a fast clock. For example, use Sample.ppm from Universal RTC NTP Sync. The first-order model includes the existing correction. Mode TwoHours uses 4.340 ppm per step and OneMinute uses 4.069. A positive register offset increases the period. The recommendation rounds to −64…63 and indicates saturation via clipped. Residual error is a prediction. The example never writes. To change the chip, explicitly call `apply(proposal.setting)`, then restart the measurement and compare under similar conditions. Corrections can affect other timer outputs.

This standalone library can share a module with [Universal RTC NTP Sync](https://github.com/omerfatihozdemir3866-cyber/Universal-RTC-NTP-Sync) for timekeeping. No NTP connection or additional library is required here. Serialize bus operations. Always check return values.

## Verification

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Itests -Isrc tests/test.cpp -o /tmp/test
/tmp/test
```

[Tests](tests/test.cpp) use a simulated register bus. CI also compiles the example on ESP32-S3 and Deneyap Kart v2. Hardware reports with chip marking, board, core version and sanitized serial output are welcome.
