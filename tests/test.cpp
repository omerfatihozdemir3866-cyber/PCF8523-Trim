#include <PCF8523Trim.h>
#include <assert.h>
#include <stdio.h>
TwoWire Wire;
int main() {
  Wire.address=0x68;
  PCF8523Trim device;
  auto r=Wire.regs;
  using Mode = PCF8523Trim::Mode;
  PCF8523Trim::Setting s;
  PCF8523Trim::Proposal p;
  for (int i=0;i<256;++i) {
    r[14]=uint8_t(i); assert(device.read(s));
    assert(s.steps>=-64 && s.steps<=63);
    r[14]=0;
    assert(device.apply(s) && r[14]==i);
  }
  assert(!device.apply({Mode::OneMinute,64}));
  assert(!device.suggest(NAN,s,Mode::OneMinute,p));
  assert(device.suggest(10,{Mode::TwoHours,0},Mode::TwoHours,p));
  assert(p.setting.steps==2 && !p.clipped && fabs(p.residualPpm-1.32)<1e-6);
  assert(device.suggest(-8.138,{Mode::OneMinute,0},Mode::OneMinute,p));
  assert(p.setting.steps==-2 && fabs(p.residualPpm)<1e-6);
  assert(device.suggest(0,{Mode::TwoHours,10},Mode::OneMinute,p) && p.setting.steps==11);
  assert(device.suggest(500,s,Mode::OneMinute,p) && p.clipped && p.setting.steps==63);
  assert(device.suggest(-500,s,Mode::OneMinute,p) && p.clipped && p.setting.steps==-64);
  Wire.shortRead=true; assert(!device.read(s));
  Wire.nack=true; assert(!device.apply(s));
  puts("PCF8523Trim simulation passed");
}
