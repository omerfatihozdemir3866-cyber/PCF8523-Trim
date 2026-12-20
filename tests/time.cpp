#include "PCF8523TrimTime.h"
#include "PCF8523TrimPlatform.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>
TwoWire Wire;
using namespace pcf8523trim_time;
static int64_t nowUs = 0, epochUs = 1704067200000000LL;
static bool network = false;
static int attempts = 0;
namespace pcf8523trim_time {
namespace platform {
int64_t wallUs() { nowUs += 10; return epochUs + nowUs; }
int64_t uptimeUs() { return nowUs; }
void pauseMs(uint32_t ms) { nowUs += ms * 1000LL; }
bool setWall(int64_t us) { epochUs = us - nowUs; return true; }
}
bool syncNetwork(uint32_t, const char *) {
  ++attempts;
  if (network) epochUs = 1704067200000000LL;
  return network;
}
}
static const int base = 3;
static int64_t origin = 0;
static int bonus = 0;
static uint8_t bcd(int v) { return (v/10)*16 + v%10; }
static void ticking(uint8_t reg) {
  if (reg != base) return;
  int64_t t = nowUs/1000000 + origin + bonus;
  Wire.regs[base] = bcd(t%60);
  Wire.regs[base+1] = bcd((t/60)%60);
  Wire.regs[base+2] = bcd((t/3600)%24);
}
int main() {
  Wire.address = 0x68;
  I2cClock rtc;
  assert(rtc.begin());
  uint8_t mode = 0;
  Wire.regs[2] = 0xEB;
  assert(rtc.readPowerMode(mode) && mode == 7);
  Wire.failWrite = true;
  assert(!rtc.enableStandardBackup());
  Wire.failWrite = false;
  assert(rtc.enableStandardBackup() && Wire.regs[2] == 0x0B);
  assert(rtc.readPowerMode(mode) && mode == 0);
  Wire.shortRead = true;
  assert(!rtc.readPowerMode(mode));
  Wire.shortRead = false;
  DateTime t = {2024,2,29,23,59,59}, out;
  assert(rtc.write(t) && rtc.read(out) && out.epoch()==t.epoch());
  t.year = 2023;
  assert(!rtc.write(t));
  Wire.regs[base] |= 128;
  AutoClock ctl;
  using E = AutoClock::Event;
  assert(!ctl.read(out) && ctl.poll(false)==E::Unavailable);
  assert(!attempts);
  const int writes = Wire.writes;
  assert(ctl.poll(true)==E::Unavailable && Wire.writes==writes);
  assert(ctl.poll(true)==E::Idle && attempts==1);
  nowUs += 301000000;
  network = true;
  Wire.onRead = ticking;
  Wire.onWrite = [](uint8_t reg) { if (reg==base) bonus=0; };
  assert(ctl.poll(true)==E::Synced);
  assert(ctl.read(out) && out.year==2024 && out.month==1 && out.day==1);
  assert(ctl.poll(true)==E::Idle);
  const int saved = Wire.writes;
  nowUs += 21601000000LL;
  bonus = 2;
  assert(ctl.poll(false)==E::Idle && ctl.read(out) && out.hour==6);
  network = false;
  assert(ctl.poll(true)==E::Unavailable && Wire.writes==saved);
  nowUs += 301000000;
  network = true;
  // Return the oscillator to the corrected value at the next write.
  assert(ctl.poll(true)==E::Synced);
  Sample sample;
  assert(ctl.lastSample(sample) && sample.hasDrift && abs(sample.offsetMs-2000)<=1);
  assert(fabs(sample.ppm - double(sample.offsetMs) / (sample.hours*3.6)) < 0.001);
  assert(fabs(sample.secondsPerDay - sample.ppm*0.0864)<0.00001);
  AutoClock reboot;
  epochUs = 0;
  assert(reboot.poll(false)==E::Restored);
  assert(reboot.read(out) && out.epoch()==platform::wallUs()/1000000);
  Wire.nack=true;
  assert(!reboot.read(out) && reboot.poll(true)==E::RtcError);
  Wire.nack=false;
  Wire.onRead=nullptr;
  assert(!reboot.restore()); // frozen RTC
  Tracker drift;
  assert(!drift.observe(100,0).hasDrift);
  assert(!drift.observe(99,899999999).hasDrift);
  assert(drift.observe(-260,3600000000LL).ppm == -100);
  puts("PCF8523Trim automatic clock tests passed");
}
