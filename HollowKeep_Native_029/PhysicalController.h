#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>
namespace hk {
// Lab 005a wiring. A7/B7 must remain physically disconnected.
constexpr uint16_t PhysicalMask=0x077F; // A0..A6, B0..B2
inline char physicalCommand(uint16_t mask,bool explore,bool town,bool busy,bool map=false){
  switch(mask){case 0x01:return 'w';case 0x02:return 's';case 0x04:return 'l';case 0x08:return 'r';default:break;}
  if(busy)return 0; // no unseen actions, even if held through refresh
  switch(mask){case 0x10:return 'a';case 0x20:return 'b';case 0x40:return 'x';case 0x400:return 'm';case 0x100:return !map&&explore?'j':!map&&town?'v':0;case 0x200:return !map&&explore?'u':0;default:return 0;}
}
struct PhysicalGate {
  uint16_t candidate=0,stable=0;uint32_t changed=0;bool armed=false;
  void reset(uint32_t now,uint16_t raw){candidate=stable=raw&PhysicalMask;changed=now;armed=false;}
  // No repeats; require a fully debounced neutral state between actions.
  uint16_t sample(uint32_t now,uint16_t raw){
    raw&=PhysicalMask;
    if(raw!=candidate){candidate=raw;changed=now;}
    if(uint32_t(now-changed)<25)return 0;
    stable=candidate;
    if(!stable){armed=true;return 0;}
    if(!armed)return 0;
    armed=false;return stable;
  }
  void blockHeld(){if(candidate||stable)armed=false;}
};
class PhysicalController {
  static constexpr uint8_t Address=0x20;
  bool wr(uint8_t reg,uint8_t v){Wire.beginTransmission(Address);Wire.write(reg);Wire.write(v);return Wire.endTransmission()==0;}
  bool rd(uint8_t reg,uint8_t& v){Wire.beginTransmission(Address);Wire.write(reg);if(Wire.endTransmission(false)!=0)return false;if(Wire.requestFrom((uint8_t)Address,(uint8_t)1)!=1)return false;v=Wire.read();return true;}
  bool read(uint16_t& raw){uint8_t a,b;if(!rd(0x12,a)||!rd(0x13,b))return false;raw=uint16_t(~(uint16_t(a)|(uint16_t(b)<<8)))&PhysicalMask;return true;}
  bool configure(){
    // Same BANK=0 register map as the validated lab. Power-cycle both boards if a foreign firmware changed BANK.
    if(!wr(0x14,0)||!wr(0x15,0)||!wr(0x00,0x7F)||!wr(0x01,0x7F)||!wr(0x02,0)||!wr(0x03,0)||!wr(0x04,0)||!wr(0x05,0)||!wr(0x0C,0x7F)||!wr(0x0D,0x7F))return false;
    uint8_t v;const uint8_t regs[]={0,1,0x0C,0x0D,0x14,0x15};for(unsigned i=0;i<6;i++)if(!rd(regs[i],v)||v!=(i<4?0x7F:0))return false;
    uint16_t raw;if(!read(raw))return false;gate.reset(millis(),raw);return true;
  }
  uint32_t retry=0,lastPoll=0;bool bus=false;
public:
  bool ready=false;PhysicalGate gate;
  void begin(){bus=Wire.begin(17,18,100000);if(bus)Wire.setTimeOut(10);ready=bus&&configure();retry=lastPoll=millis();Serial.println(ready?"Physical controller READY (0x20; A7/B7 unused)":"Physical controller absent; Bluetooth and serial remain available.");}
  uint16_t poll(bool busy,bool force=false){uint32_t now=millis();if(!ready){if(!busy&&uint32_t(now-retry)>=3000){retry=now;if(!bus){bus=Wire.begin(17,18,100000);if(bus)Wire.setTimeOut(10);}if(bus&&configure()){ready=true;lastPoll=millis();Serial.println("Physical controller READY (reconnected)");}}return 0;}
    if(!force&&uint32_t(now-lastPoll)<5)return 0;lastPoll=now;uint16_t raw;if(!read(raw)){ready=false;retry=millis();gate.reset(retry,0);Serial.println("Physical controller I2C error; input paused, retrying in 3 seconds.");return 0;}return gate.sample(millis(),raw);}
};
}
