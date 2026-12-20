// Set true only on a PCF8523 board wired for standard battery switchover.
// false preserves the current mode. It does not disable an existing backup.
constexpr bool ENABLE_PCF8523_BACKUP = false;
#include <WiFi.h>
#include <PCF8523TrimTime.h>

using namespace pcf8523trim_time;
AutoClock clockService;
const char *ssid = "";      // Leave blank for RTC-only operation
const char *password = "";  // Keep credentials out of version control

#include "BackupCheck.h"
void setup() {
  Serial.begin(115200);
  Wire.begin();
  pcf8523trim_time::I2cClock batteryClock;
  checkBackup(batteryClock);
  if (*ssid) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid, password);
  }
}

void loop() {
  const auto event = clockService.poll(WiFi.status() == WL_CONNECTED);
  if (event == AutoClock::Event::Synced) {
    Serial.println("NTP synchronized and RTC verified");
    Sample s;
    if (clockService.lastSample(s) && s.hasDrift)
      Serial.printf("Before sync: %lld ms, %.3f ppm, %.3f s/day\n",
                    (long long)s.offsetMs, s.ppm, s.secondsPerDay);
  } else if (event == AutoClock::Event::Restored) {
    Serial.println("Restored ESP32 time from RTC");
  } else if (event != AutoClock::Event::Idle) {
    Serial.println("Check network, RTC validity and wiring");
  }
  DateTime t;
  if (clockService.read(t))
    Serial.printf("%04u-%02u-%02u %02u:%02u:%02u UTC\n",
                  unsigned(t.year), unsigned(t.month), unsigned(t.day),
                  unsigned(t.hour), unsigned(t.minute), unsigned(t.second));
  else Serial.println("No valid RTC time");
  delay(1000);
}
