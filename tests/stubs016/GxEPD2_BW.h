#pragma once
#include "SPI.h"
#include <string>
#include <vector>
#define GxEPD_BLACK 0
#define GxEPD_WHITE 1
struct GxEPD2_420_SE0420NQ04{static constexpr int HEIGHT=300;bool hasPartialUpdate=true;GxEPD2_420_SE0420NQ04(int,int,int,int){}void selectSPI(SPIStub&,SPISettings){}};
template<class T,int H>struct GxEPD2_BW{T epd2;unsigned rectCalls=0,fillCalls=0,lineCalls=0;bool captureText=false;std::vector<std::string> printed;int pixels[300][400]={};GxEPD2_BW(T t):epd2(t){}void drawLine(int,int,int,int,int){++lineCalls;}void fillRect(int x,int y,int w,int h,int c){++fillCalls;for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(i>=0&&i<400&&j>=0&&j<300)pixels[j][i]=c;}void drawRect(int,int,int,int,int){++rectCalls;}void setFont(const void*){}void setCursor(int,int){}void print(const char* s){if(captureText)printed.emplace_back(s);}void fillScreen(int c){fillRect(0,0,400,300,c);}void setTextColor(int){}void setTextSize(int){}void setTextWrap(bool){}void setFullWindow(){}int lastY=0,lastH=0;void setPartialWindow(int,int y,int,int h){lastY=y;lastH=h;}void firstPage(){}bool nextPage(){return false;}void init(int,bool,int,bool){}void setRotation(int){}void powerOff(){}};
