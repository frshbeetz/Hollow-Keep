#pragma once
#include <Arduino.h>
#include <Wire.h>
namespace hk {
// Read-only MAX17048 on the existing controller bus. Never reset its model.
class BatteryMonitor {
  bool attempted=false; uint32_t last=0;
  bool read16(uint8_t reg,uint16_t& v){Wire.beginTransmission(0x36);Wire.write(reg);if(Wire.endTransmission(false)!=0)return false;if(Wire.requestFrom((uint8_t)0x36,(uint8_t)2)!=2)return false;int a=Wire.read(),b=Wire.read();if(a<0||b<0)return false;v=(uint16_t(a)<<8)|uint16_t(b);return true;}
public:
  bool valid=false; unsigned percent=0,millivolts=0;
  unsigned bars() const {return !percent?0:(percent+24)/25;}
  void poll(uint32_t now){if(attempted&&uint32_t(now-last)<(valid?30000u:5000u))return;attempted=true;last=now;uint16_t version,v,s;bool was=valid;
    valid=read16(8,version)&&(version&0xfff0)==0x0010&&read16(2,v)&&read16(4,s);
    if(valid){unsigned mv=(uint64_t(v)*78125u/1000000u);valid=mv>=2500&&mv<=4350&&s<=120*256;if(valid){millivolts=mv;percent=(s+128u)/256u;if(percent>100)percent=100;Serial.printf("Battery: %u mV, %u%%\n",millivolts,percent);}}
    if(was&&!valid)Serial.println("Battery gauge unavailable; indicator hidden on next full-scene refresh.");
  }
};
}
