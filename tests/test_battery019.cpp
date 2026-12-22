#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <iostream>
static void reg(int a,unsigned v){Wire.gaugeRegs[a]=v>>8;Wire.gaugeRegs[a+1]=v&255;}
int main(){
 Wire.gaugePresent=false;battery.poll(0);assert(!battery.valid);unsigned n=display.rectCalls;batteryIcon();assert(display.rectCalls==n);
 Wire.gaugePresent=true;reg(8,0x12);reg(2,51200);reg(4,50*256);battery.poll(4999);assert(!battery.valid);battery.poll(5000);assert(battery.valid&&battery.millivolts==4000&&battery.percent==50&&battery.bars()==2);batteryIcon();assert(display.rectCalls==n+1);assert(display.pixels[288][368]==GxEPD_BLACK);
 reg(4,105*256);battery.poll(34999);assert(battery.percent==50);battery.poll(35000);assert(battery.percent==100&&battery.bars()==4);
 Wire.gaugePresent=false;battery.poll(65000);assert(!battery.valid);n=display.rectCalls;batteryIcon();assert(display.rectCalls==n);
 Wire.gaugePresent=true;reg(8,0xffff);battery.poll(70000);assert(!battery.valid);reg(8,0x11);reg(2,0);battery.poll(75000);assert(!battery.valid);reg(2,48000);reg(4,0);battery.poll(80000);assert(battery.valid&&battery.percent==0&&battery.bars()==0);
 // Isolate a single seen tile; 18 px cell, radius 7. Verify white tip and black opposite edge in all directions.
 engine.s.x=1;engine.s.y=8;engine.s.l=0;memset(engine.s.seen,0,sizeof(engine.s.seen));engine.s.seen[0][8][1]=1;
 for(int d=0;d<4;d++){engine.s.facing=d;display.fillScreen(GxEPD_WHITE);drawMap(0,0,100,100);assert(display.pixels[50+dy[d]*4][50+dx[d]*4]==GxEPD_WHITE);assert(display.pixels[50-dy[d]*7][50-dx[d]*7]==GxEPD_BLACK);assert(display.pixels[50+dx[d]*7][50-dy[d]*7]==GxEPD_BLACK);}
 // Occupied tile suppresses its feature; moving away restores it.
 Feature f={{0,1,8},-1,"Chest","",{-1,-1,-1}};engine.featureData=&f;engine.featureCount=1;engine.s.seen[0][8][2]=1;display.lineCalls=0;drawMap(0,0,100,100);unsigned occupied=display.lineCalls;engine.featureCount=0;display.lineCalls=0;drawMap(0,0,100,100);assert(display.lineCalls==occupied);engine.s.x=2;display.lineCalls=0;drawMap(0,0,100,100);unsigned empty=display.lineCalls;engine.featureCount=1;display.lineCalls=0;drawMap(0,0,100,100);assert(display.lineCalls>empty);
 std::cout<<"Optional fuel gauge: detection, conversion, retry, absent/invalid data, clamp, icon visibility and four map directions passed.\n";
}
