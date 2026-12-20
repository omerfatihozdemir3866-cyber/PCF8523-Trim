// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
class PCF8523Trim {
 public:
  explicit PCF8523Trim(TwoWire &bus = Wire) : bus_(bus) {}
  enum class Mode { TwoHours, OneMinute };
  struct Setting { Mode mode; int steps; };
  struct Proposal { Setting setting; double residualPpm; bool clipped; };

  bool read(Setting &out) {
    uint8_t value;
    if (!fetch(0x0E, &value, 1)) return false;
    out = {(value & 128) ? Mode::OneMinute : Mode::TwoHours,
           int(value & 127) - ((value & 64) ? 128 : 0)};
    return true;
  }
  // Positive observed ppm means a fast clock. Positive register steps
  // increase period and compensate for a fast clock (NXP table 29).
  static bool suggest(double observed, Setting current, Mode target, Proposal &out) {
    if (!valid(current) || !isfinite(observed) ||
        (target != Mode::TwoHours && target != Mode::OneMinute)) return false;
    const double correction = observed + current.steps * unit(current.mode);
    double steps = round(correction / unit(target));
    const bool clipped = steps > 63 || steps < -64;
    if (steps > 63) steps = 63;
    if (steps < -64) steps = -64;
    out = {{target, int(steps)}, correction - steps * unit(target), clipped};
    return true;
  }
  bool apply(Setting desired) {
    if (!valid(desired)) return false;
    const uint8_t value = (desired.mode == Mode::OneMinute ? 128 : 0) |
                          (uint8_t(desired.steps) & 127);
    Setting verify;
    return store(0x0E, &value, 1) && read(verify) &&
           verify.steps == desired.steps && verify.mode == desired.mode;
  }

 private:
  static double unit(Mode mode) { return mode == Mode::OneMinute ? 4.069 : 4.340; }
  static bool valid(Setting s) {
    return (s.mode == Mode::TwoHours || s.mode == Mode::OneMinute) &&
           s.steps >= -64 && s.steps <= 63;
  }
  TwoWire &bus_;
  static constexpr uint8_t address = 0x68;
  bool fetch(uint8_t reg, uint8_t *dst, size_t n) {
    bus_.beginTransmission(address);
    const bool queued = bus_.write(reg) == 1;
    if (bus_.endTransmission(!queued) || !queued) return false;
    if (bus_.requestFrom(address, n, true) != n) return false;
    for (size_t i=0; i<n; ++i) {
      const int v = bus_.read();
      if (v < 0) return false;
      dst[i] = uint8_t(v);
    }
    return true;
  }
  bool store(uint8_t reg, const uint8_t *data, size_t n) {
    bus_.beginTransmission(address);
    const bool queued = bus_.write(reg)==1 && bus_.write(data,n)==n;
    return bus_.endTransmission()==0 && queued;
  }
};
