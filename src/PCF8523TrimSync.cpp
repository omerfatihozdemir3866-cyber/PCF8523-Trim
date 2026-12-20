// SPDX-License-Identifier: MIT
#include "PCF8523TrimTime.h"
#include "PCF8523TrimPlatform.h"

namespace pcf8523trim_time {
using namespace platform;

bool Sync::sync() {
  const int64_t target = wallUs() / 1000000 + 1;
  DateTime utc;
  if (!DateTime::fromEpoch(target, utc)) return false;
  const int64_t deadline = uptimeUs() + 1200000;
  for (;;) {
    const int64_t remaining = target * 1000000 - wallUs();
    if (remaining < -20000 || uptimeUs() > deadline) return false;
    if (remaining <= 0) break;
    if (remaining > 3000) pauseMs(1);
  }
  tracker_.reset();
  return rtc_.write(utc);
}

bool Sync::tick(int64_t &seconds, int64_t &edgeUs) {
  DateTime t;
  const int64_t start = uptimeUs();
  if (!rtc_.read(t) || !t.valid()) return false;
  const int64_t initial = t.epoch();
  int64_t last = start + (uptimeUs() - start) / 2;
  while (uptimeUs() - start < 1500000) {
    pauseMs(1);
    const int64_t before = uptimeUs();
    if (!rtc_.read(t) || !t.valid()) return false;
    const int64_t after = uptimeUs();
    const int64_t mid = before + (after - before) / 2;
    const int64_t now = t.epoch();
    if (now != initial) {
      if (now != initial + 1 || mid - last > 50000 || after - start > 1500000) return false;
      seconds = now;
      edgeUs = last + (mid - last) / 2;
      return true;
    }
    last = mid;
  }
  return false;
}

bool Sync::measure(Sample &out) {
  int64_t seconds, edge;
  int64_t ref = wallUs() - uptimeUs();
  if (!tick(seconds, edge)) return false;
  const int64_t endRef = wallUs() - uptimeUs();
  if (endRef - ref > 20000 || endRef - ref < -20000) {
    reset();
    return false;
  }
  const int64_t atEdge = endRef + edge;
  DateTime check;
  if (!DateTime::fromEpoch(atEdge / 1000000, check)) return false;
  out = tracker_.observe((seconds * 1000000 - atEdge) / 1000, edge);
  return true;
}

bool Sync::restoreSystemTime() {
  int64_t seconds, edge;
  if (!tick(seconds, edge) || !setWall(seconds * 1000000 + (uptimeUs() - edge))) return false;
  reset();
  return true;
}
} // namespace pcf8523trim_time

namespace pcf8523trim_time {
AutoClock::Event AutoClock::poll(bool wifiConnected, uint32_t timeoutMs) {
  if (!wifiConnected) {
    if (initialized_) return Event::Idle;
    if (platform::uptimeUs() < offlineDue_) return Event::Idle;
    if (restore()) {
      initialized_ = true;
      due_ = 0;
      return Event::Restored;
    }
    offlineDue_ = platform::uptimeUs() + 30000000LL;
    return Event::Unavailable;
  }
  if (platform::uptimeUs() < due_) return Event::Idle;
  due_ = platform::uptimeUs() + 300000000LL;
  if (!syncNetwork(timeoutMs)) {
    if (!initialized_ && restore()) {
      initialized_ = true;
      return Event::Restored;
    }
    return Event::Unavailable;
  }
  initialized_ = true;
  sampled_ = sync_.measure(last_);
  // An invalid or stopped RTC can be initialized on the first network fix.
  if (!sync_.sync()) return Event::RtcError;
  Sample baseline;
  if (!sync_.measure(baseline)) return Event::RtcError;
  due_ = platform::uptimeUs() + 21600000000LL;
  return Event::Synced;
}
} // namespace pcf8523trim_time
