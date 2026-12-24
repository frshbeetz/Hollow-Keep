#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <algorithm>
namespace hk {
// Read-only MAX17048 on the existing controller bus. Never reset its model.
class BatteryMonitor {
  int positive=0, nonpositive=0;
  bool attempted=false; uint32_t last=0;
  bool read16(uint8_t reg,uint16_t& v){Wire.beginTransmission(0x36);Wire.write(reg);if(Wire.endTransmission(false)!=0)return false;if(Wire.requestFrom((uint8_t)0x36,(uint8_t)2)!=2)return false;int a=Wire.read(),b=Wire.read();if(a<0||b<0)return false;v=(uint16_t(a)<<8)|uint16_t(b);return true;}
public:
  bool valid=false, charging=false, rateValid=false; int rateRaw=0; unsigned percent=0,millivolts=0;
  unsigned bars() const {return !percent?0:(percent+24)/25;}
  void poll(uint32_t now){if(attempted&&uint32_t(now-last)<(valid?30000u:5000u))return;attempted=true;last=now;uint16_t version,v,s;bool was=valid;
    valid=read16(8,version)&&(version&0xfff0)==0x0010&&read16(2,v)&&read16(4,s);
    if(valid){unsigned mv=(uint64_t(v)*78125u/1000000u);valid=mv>=2500&&mv<=4350&&s<=120*256;if(valid){millivolts=mv;percent=(s+128u)/256u;if(percent>100)percent=100;Serial.printf("Battery: %u mV, %u%%\n",millivolts,percent);}}
    uint16_t rate; rateValid=valid&&read16(0x16,rate);
    if(rateValid){rateRaw=int16_t(rate); if(rateRaw>=8){positive=std::min(2,positive+1);nonpositive=0;if(positive>=2)charging=true;}else if(rateRaw<=2){nonpositive=std::min(2,nonpositive+1);positive=0;if(nonpositive>=2)charging=false;}else{positive=nonpositive=0;}}else{positive=nonpositive=0;charging=false;}
    if(was&&!valid)Serial.println("Battery gauge unavailable; indicator hidden on next full-scene refresh.");
  }
};
}
