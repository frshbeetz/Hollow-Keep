#pragma once
#include <stdint.h>
#include <stddef.h>
#include <cstdio>
#include <cstdarg>
#include <string>
#include <deque>
struct MockSerial {
  std::deque<char> input;
  std::string out;
  unsigned baud=0;
  void begin(unsigned b){baud=b;}
  int available(){return int(input.size());}
  int read(){char c=input.front();input.pop_front();return c;}
  void println(const char* s){out+=s;out+='\n';}
  void printf(const char* fmt,...){char b[512];va_list a;va_start(a,fmt);vsnprintf(b,sizeof b,fmt,a);va_end(a);out+=b;}
  void send(const char* s){while(*s)input.push_back(*s++);}
};
static MockSerial Serial;
inline void delay(unsigned){}
#define pdMS_TO_TICKS(ms) (ms)
inline uint32_t micros(){static uint32_t us=0;return us+=25;}
struct MockESP {uint32_t getSketchSize(){return 1234567;}};
static MockESP ESP;
