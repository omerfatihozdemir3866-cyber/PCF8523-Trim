// Set true only on a PCF8523 board wired for standard battery switchover.
// false preserves the current mode. It does not disable an existing backup.
constexpr bool ENABLE_PCF8523_BACKUP = false;
// Optional example. Install WiFiManager by tzapu (2.0.17).
// Use a trusted serial console at 115200 to see the temporary setup key.
#include <WiFi.h>
#include <WiFiManager.h>
#include <esp_system.h>
#include "ClockPortal.h"
#include "Retry.h"

#include <PCF8523TrimTime.h>
pcf8523trim_time::AutoClock service;

#include "BackupCheck.h"
void startClock() {
  Wire.begin();
  pcf8523trim_time::I2cClock batteryClock;
  checkBackup(batteryClock);
  service.poll(false);  // restore ESP32 time from a ticking RTC if available
}

void printClock() {
  pcf8523trim_time::DateTime t;
  if (service.read(t))
    Serial.printf("%04u-%02u-%02u %02u:%02u:%02u UTC\n", unsigned(t.year),
                  unsigned(t.month), unsigned(t.day), unsigned(t.hour),
                  unsigned(t.minute), unsigned(t.second));
  else Serial.println("RTC unavailable");
}

void handleTime(bool online) {
  using namespace pcf8523trim_time;
  const auto event = service.poll(online);
  if (event == AutoClock::Event::Synced) {
    Serial.println("NTP synchronized");
    Sample s;
    if (service.lastSample(s) && s.hasDrift)
      Serial.printf("%.3f ppm, %.3f seconds/day\n", s.ppm, s.secondsPerDay);
  } else if (event == AutoClock::Event::RtcError || event == AutoClock::Event::Unavailable) {
    Serial.println("Check NTP and RTC");
  }
}

WiFiManager manager;
char setupName[24];
char setupKey[17];

void announcePortal() {
  Serial.printf("Setup Wi-Fi: %s  Temporary key: %s\n", setupName, setupKey);
  Serial.println("Open http://192.168.4.1/ if the setup page does not appear.");
}

void setup() {
  Serial.begin(115200);
  startClock();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  snprintf(setupName, sizeof setupName, "RTC-Clock-Setup-%06X",
           unsigned(ESP.getEfuseMac() & 0xffffffULL));
  snprintf(setupKey, sizeof setupKey, "%08X%08X",
           unsigned(esp_random()), unsigned(esp_random()));
  manager.setDebugOutput(false);
  manager.setConnectTimeout(12);
  manager.setConfigPortalBlocking(false);
  manager.setConfigPortalTimeout(180);
  installClockPortal(manager, setupName);
  manager.autoConnect(setupName, setupKey);
  if (manager.getConfigPortalActive()) announcePortal();
}

void loop() {
  manager.process();
  static uint32_t report = 0;
  if (millis() - report >= 1000UL) {
    report = millis();
    static SavedNetworkRetry retry;
    const bool portal = manager.getConfigPortalActive();
    const bool online = WiFi.status() == WL_CONNECTED;
    if (retry.due(report, portal, online) && manager.getWiFiIsSaved()) {
      WiFi.begin();  // saved station credentials, no new portal or blocking wait
    }
    if (portal) {
      static uint32_t reminder = 0;
      if (millis() - reminder >= 15000UL) {
        reminder = millis();
        announcePortal();
      }
    } else {
      handleTime(online);
    }
    printClock();
  }
  delay(5);
}
