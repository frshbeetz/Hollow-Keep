#pragma once
#include "SPI.h"
#define GxEPD_BLACK 0
#define GxEPD_WHITE 1
struct GxEPD2_420_SE0420NQ04{static constexpr int HEIGHT=300;bool hasPartialUpdate=true;GxEPD2_420_SE0420NQ04(int,int,int,int){}void selectSPI(SPIStub&,SPISettings){}};
template<class T,int H>struct GxEPD2_BW{T epd2;GxEPD2_BW(T t):epd2(t){}void drawLine(int,int,int,int,int){}void fillRect(int,int,int,int,int){}void drawRect(int,int,int,int,int){}void setFont(const void*){}void setCursor(int,int){}void print(const char*){}void fillScreen(int){}void setTextColor(int){}void setTextSize(int){}void setTextWrap(bool){}void setFullWindow(){}void setPartialWindow(int,int,int,int){}void firstPage(){}bool nextPage(){return false;}void init(int,bool,int,bool){}void setRotation(int){}void powerOff(){}};
