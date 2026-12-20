// Set true only on a PCF8523 board wired for standard battery switchover.
// false preserves the current mode. It does not disable an existing backup.
constexpr bool ENABLE_PCF8523_BACKUP = false;
#include <PCF8523Trim.h>
#include <PCF8523TrimTime.h>
PCF8523Trim device;

#include "BackupCheck.h"
void setup() {
  Serial.begin(115200);
  Wire.begin();
  pcf8523trim_time::I2cClock batteryClock;
  checkBackup(batteryClock);
  Wire.setClock(100000);
}

// Simulated value for illustration. Replace with a multi-day measured drift.
constexpr double observedPpm = 10.0;
void loop() {
  using Mode = PCF8523Trim::Mode;
  PCF8523Trim::Setting current;
  PCF8523Trim::Proposal p;
  if (device.read(current)) {
    const Mode modes[] = {Mode::TwoHours, Mode::OneMinute};
    for (Mode mode : modes) {
      if (device.suggest(observedPpm, current, mode, p)) {
        Serial.printf("%s: steps %d, residual %.3f ppm, limited %d\n",
                      mode == Mode::OneMinute ? "1 min" : "2 h", p.setting.steps,
                      p.residualPpm, p.clipped);
      }
    }
  } else Serial.println("Offset read failed");
  delay(10000);
}
