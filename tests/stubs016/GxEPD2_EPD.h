#pragma once
#include "Arduino.h"
#include "SPI.h"
namespace GxEPD2 {enum Panel{SE0420NQ04};}
struct GxEPD2_EPD{
 GxEPD2_EPD(int16_t,int16_t,int16_t,int16_t,int16_t,uint32_t,uint16_t,uint16_t,GxEPD2::Panel,bool,bool,bool){}
 void selectSPI(SPIStub&,SPISettings){} void setBusyCallback(void(*)(const void*),const void*){}
 protected:
 bool _initial_write=true,_initial_refresh=true,_using_partial_mode=false,_power_is_on=false,_hibernating=false;
 int _rst=47;
 void _reset(){} void _waitWhileBusy(const char*,uint16_t){} void _writeCommand(uint8_t){} void _writeData(uint8_t){} void _writeData(const uint8_t*,uint16_t){} void _writeDataPGM(const uint8_t*,uint16_t,int16_t){} void _startTransfer(){} void _transfer(uint8_t){} void _endTransfer(){}
};
