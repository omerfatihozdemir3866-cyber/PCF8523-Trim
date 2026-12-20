#include <PCF8523Trim.h>
PCF8523Trim device;

void setup() {
  Serial.begin(115200);
  Wire.begin();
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
