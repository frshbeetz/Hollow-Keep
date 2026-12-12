#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <cstdio>
#define OUTPUT 1
#define HIGH 1
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
inline void delay(unsigned long){}
static unsigned long testMillis=0;
inline unsigned long millis(){return testMillis;}
struct SerialStub{void begin(int){} void println(const char*){} template<class... A>void printf(const char*,A...){} int available(){return 0;} int read(){return 0;}};
static SerialStub Serial;
#define LOW 0
#define PROGMEM
#define pgm_read_byte(x) (*(x))
inline unsigned long micros(){return 0;}
inline int digitalRead(int){return HIGH;}
