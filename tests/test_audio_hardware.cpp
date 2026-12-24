#define ARDUINO_ARCH_ESP32
#include "../HollowKeep_Native_029/AudioRuntime.h"
#include <cassert>
#include <iostream>
int main(){
  hk::AudioPrefs p,q;assert(!hk::readAudioPrefs(p));assert(p.master==25);
  p.master=60;p.interfaceSounds=0;assert(hk::writeAudioPrefs(p)&&hk::readAudioPrefs(q)&&p.equals(q));
  mockSettings[1]=255;assert(!hk::readAudioPrefs(q)&&q.master==60);
  nvsFail=true;assert(!hk::writeAudioPrefs(p)&&!hk::readAudioPrefs(q));nvsFail=false;
  hk::AudioRuntime a;
  failTask=true;assert(!a.begin(p,hk::AudioPlace::Title)&&a.stopped&&!a.commands&&!a.control);failTask=false;
  // Actual owner-task branch, no scheduling in mock; inject I2S setup and write failures.
  failInstall=true;a.run();assert(a.stopped&&!installed&&a.errors==2);failInstall=false;
  failPin=true;a.run();assert(a.stopped&&!installed&&a.errors==3);failPin=false;
  a.commands=xQueueCreate(32,sizeof(hk::SoundEvent));a.control=xQueueCreate(1,sizeof(hk::AudioRuntime::Control));
  a.running=true;a.update(p,hk::AudioPlace::Dungeon);a.post(hk::SoundEvent::Shop);
  failWrite=true;a.run();assert(a.stopped&&!a.running&&!installed&&a.errors==4);
  assert(pinConfig.bck_io_num==15&&pinConfig.ws_io_num==16&&pinConfig.data_out_num==21&&config.sample_rate==16000);
  assert(a.activeBlocks==1&&a.renderLate==0);a.report();assert(Serial.out.find("assets=1241196")!=std::string::npos);
  a.shutdown();assert(!a.commands&&!a.control);
  std::cout<<"PASS target audio-owner code against I2S/FreeRTOS/NVS mocks: preference record validation, setup failures, GPIO, queue control, render/write failure and teardown\n";
}
