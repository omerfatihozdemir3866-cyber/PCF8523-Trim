# PCF8523Trim

[![Checks](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/actions/workflows/build.yml/badge.svg)](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/actions) Â· [TÃ¼rkÃ§e](README.tr.md) Â· [PCF8523 datasheet](https://www.nxp.com/docs/en/data-sheet/PCF8523.pdf) Â· [MIT](LICENSE)

Estimate a PCF8523 offset setting from measured clock drift and the current trim. Compare two correction modes, predict residual error and optionally verify a register write.

**Experimental 0.2.0.** Register simulation only. Physical verification on PCF8523 hardware is pending.

## Quick start

Install [the tagged ZIP](https://github.com/omerfatihozdemir3866-cyber/PCF8523-Trim/archive/refs/tags/v0.2.0.zip) using Arduino IDE â†’ Sketch â†’ Include Library â†’ Add .ZIP Library. Select an ESP32 board with Arduino-ESP32 3.x. Open [QuickStart](examples/QuickStart/QuickStart.ino) and set the serial monitor to 115200 baud.

Use the board's SDA and SCL pins, a common ground and 3.3 V compatible signals. Verify power and pull-ups against the board schematic. Address 0x68 does not establish the identity of the chip. Check the part number before use. Call `Wire.begin()` first. Pass another initialized TwoWire instance to the constructor to use a separate bus.

## Usage

Read the current calibration with `read(setting)`. Pass a multi-day drift in ppm to `suggest(observed, current, targetMode, proposal)` with positive values for a fast clock. For example, use Sample.ppm from Universal RTC NTP Sync. The first-order model includes the existing correction. Mode TwoHours uses 4.340 ppm per step and OneMinute uses 4.069. A positive register offset increases the period. The recommendation rounds to âˆ’64â€¦63 and indicates saturation via clipped. Residual error is a prediction. The example never writes. To change the chip, explicitly call `apply(proposal.setting)`, then restart the measurement and compare under similar conditions. Corrections can affect other timer outputs.

## Automatic timekeeping (0.2.0)

[AutoSync](examples/AutoSync/AutoSync.ino) works without another RTC library. QuickStart retains its original behavior. Set Wi-Fi credentials in your local copy only, or leave the SSID empty for RTC-only use. Check the chip before enabling writes.

- Include `<PCF8523TrimTime.h>`, create `pcf8523trim_time::AutoClock clockService;` and call `clockService.poll(WiFi.status() == WL_CONNECTED)` in the loop after `Wire.begin()`. The application manages Wi-Fi.
- At offline startup, a valid ticking RTC restores ESP32 time. `read(t)` always reads the chip. Retention needs backup power and a valid calendar. An invalid or stopped clock cannot restore time.
- A fresh NTP fix sets the RTC in UTC (2000–2099, 24-hour format) and verifies readback. Updates run every six hours. A network timeout leaves the RTC untouched and schedules a retry in five minutes. Invalid offline starts retry after 30 seconds.
- After a sync, `lastSample(s)` returns the pre-adjustment measurement if available. Check `s.hasDrift` before using `s.ppm` and `s.secondsPerDay`. Positive means fast. Each successful correction starts a new baseline in RAM. A reboot loses it. Network jitter affects accuracy.
- Use one task and one owner of ESP32 SNTP. A due poll can block for the network timeout (default 8 seconds) plus several seconds for RTC edges. Hardware and live network validation are pending.

Backup switching is opt-in. Use `I2cClock::enableStandardBackup()` only with a suitable backup supply.

## Verification

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Itests -Isrc tests/test.cpp -o /tmp/test
/tmp/test
```

[Tests](tests/test.cpp) use a simulated register bus. CI also compiles the example on ESP32-S3 and Deneyap Kart v2. Hardware reports with chip marking, board, core version and sanitized serial output are welcome.
