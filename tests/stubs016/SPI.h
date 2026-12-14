#pragma once
#define MSBFIRST 1
#define SPI_MODE0 0
#define FSPI 1
#define HSPI 2
struct SPISettings{SPISettings(int,int,int){}};
struct SPIStub{int bus;int sck=-1,miso=-1,mosi=-1,cs=-1;SPIStub(int b=FSPI):bus(b){}void begin(int a,int b,int c,int d){sck=a;miso=b;mosi=c;cs=d;}};
static SPIStub SPI;
struct SPIClass:SPIStub{SPIClass(int b):SPIStub(b){}};
