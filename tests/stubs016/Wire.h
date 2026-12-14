#pragma once
#include <cstdint>
#include <cstring>
struct WireStub {
  bool present=false,busOK=true,gaugePresent=false;uint8_t gaugeRegs[32]={};uint8_t readIndex=0;uint8_t regs[32]={};uint8_t address=0,reg=0,data=0,count=0;int sda=-1,scl=-1,frequency=0,timeout=0;
  bool begin(int a,int b,uint32_t f){sda=a;scl=b;frequency=f;return busOK;}
  void setTimeOut(uint16_t t){timeout=t;}
  void beginTransmission(uint8_t a){address=a;count=0;}
  size_t write(uint8_t v){if(!count)reg=v;else data=v;++count;return 1;}
  uint8_t endTransmission(bool=true){if(address==0x36)return gaugePresent?0:2;if(!present||address!=0x20)return 2;if(count==2&&reg<32)regs[reg]=data;return 0;}
  uint8_t requestFrom(uint8_t a,uint8_t n){readIndex=0;if(a==0x36)return gaugePresent&&reg+n<=32?n:0;return present&&a==0x20&&reg<32?n:0;}
  int read(){return address==0x36?gaugeRegs[reg+readIndex++]:regs[reg];}
  void buttons(uint16_t mask){regs[0x12]=uint8_t(~mask)&0x7F;regs[0x13]=uint8_t(~(mask>>8))&0x7F;}
};
static WireStub Wire;
