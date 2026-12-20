// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

namespace pcf8523trim_time {

// All register calendars represent UTC. Weekday is computed on write.
struct DateTime {
  uint16_t year;
  uint8_t month, day, hour, minute, second;
  bool valid() const;
  int64_t epoch() const; // Unix seconds, -1 on error
  static bool fromEpoch(int64_t seconds, DateTime &out);
  uint8_t weekday() const; // Sunday = 0
};

class I2cClock {
 public:
  bool begin(); // Call Wire.begin() first. ACK cannot identify the chip.
  bool read(DateTime &utc);
  bool write(const DateTime &utc);
  explicit I2cClock(TwoWire &bus = Wire) : bus_(bus) {}
  // PM[2:0] in Control_3. A mode read cannot verify the battery itself.
  bool readPowerMode(uint8_t &mode) {
    uint8_t v;
    if (!fetch(2, &v, 1)) return false;
    mode = v >> 5;
    return true;
  }
  bool enableStandardBackup() {
    uint8_t mode;
    return update(2, 0xE0) && readPowerMode(mode) && mode == 0;
  }
 private:
  bool update(uint8_t reg, uint8_t clearBits, uint8_t setBits = 0);
  TwoWire &bus_;
  enum class Model { DS_3231, DS_1307, PCF_8563, PCF_8523 };
  static constexpr Model model_ = Model::PCF_8523;
  uint8_t address() const;
  uint8_t base() const;
  bool fetch(uint8_t reg, uint8_t *bytes, size_t count);
  bool store(uint8_t reg, const uint8_t *bytes, size_t count);
};

struct Sample {
  int64_t offsetMs; // positive = RTC ahead of ESP32
  double hours;
  bool hasDrift;
  double ppm, secondsPerDay;
  double projectedSeconds(double days) const;
  double resyncHours(double toleranceSeconds) const;
};

// One independent baseline per module. Keep the reference clock stable.
class Tracker {
 public:
  void reset() { started_ = false; }
  Sample observe(int64_t offsetMs, int64_t monotonicUs);
 private:
  bool started_ = false;
  int64_t firstUs_ = 0, firstOffset_ = 0;
};

class Sync {
 public:
  explicit Sync(I2cClock &rtc) : rtc_(rtc) {}
  bool sync(); // write existing system UTC at the next second and check readback
  bool measure(Sample &out); // wait for a tick, up to 1.5 s plus bus latency
  bool restoreSystemTime(); // offline, no Wi-Fi needed
  void reset() { tracker_.reset(); }
 private:
  I2cClock &rtc_;
  Tracker tracker_;
  bool tick(int64_t &epochSeconds, int64_t &edgeUs);
};

// One shared ESP32 SNTP service, started after Wi-Fi connects.
bool syncNetwork(uint32_t timeoutMs = 30000, const char *server = "pool.ntp.org");
// One owner per ESP32. Call poll repeatedly from a single task.
class AutoClock {
 public:
  enum class Event { Idle, Synced, Restored, Unavailable, RtcError };
  explicit AutoClock(TwoWire &bus = Wire) : rtc_(bus), sync_(rtc_) {}
  AutoClock(const AutoClock &) = delete;
  AutoClock &operator=(const AutoClock &) = delete;
  bool read(DateTime &utc) { return rtc_.read(utc); }
  bool restore() { return sync_.restoreSystemTime(); }
  Event poll(bool wifiConnected, uint32_t timeoutMs = 8000);
  // Sample from BEFORE the most recent attempted adjustment.
  bool lastSample(Sample &out) const {
    if (!sampled_) return false;
    out = last_;
    return true;
  }
 private:
  I2cClock rtc_;
  Sync sync_;
  Sample last_ = {};
  bool sampled_ = false, initialized_ = false;
  int64_t due_ = 0, offlineDue_ = 0;
};
} // namespace pcf8523trim_time
