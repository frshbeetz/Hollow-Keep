#pragma once
// Device-local logical clock. NVS is independent of LittleFS and removable SD.
// Reservation before save can leave gaps, but cannot publish a failed save.
#ifdef ARDUINO_ARCH_ESP32
#include <Preferences.h>
#include <esp_system.h>
#endif
struct RecencyClock {uint64_t domain=0, high=0;};
static RecencyClock recencyClock;
static bool recencyInitialized=false;
#ifndef ARDUINO_ARCH_ESP32
static RecencyClock mockRecencyClock;
static bool mockRecencyFailure=false;
#endif
static bool persistRecency(const RecencyClock& c){
#ifdef ARDUINO_ARCH_ESP32
 Preferences nvs;if(!nvs.begin("hk-recency",false))return false;bool ok=nvs.putBytes("clock",&c,sizeof(c))==sizeof(c);nvs.end();return ok;
#else
 if(mockRecencyFailure)return false;mockRecencyClock=c;return true;
#endif
}
static bool initRecency(){if(recencyInitialized)return recencyClock.domain!=0;recencyInitialized=true;RecencyClock c;
#ifdef ARDUINO_ARCH_ESP32
 Preferences nvs;if(nvs.begin("hk-recency",true)){if(nvs.getBytesLength("clock")==sizeof(c)&&nvs.getBytes("clock",&c,sizeof(c))!=sizeof(c))c=RecencyClock{};nvs.end();}
#else
 c=mockRecencyClock;
#endif
 if(!c.domain){
#ifdef ARDUINO_ARCH_ESP32
 c.domain=(uint64_t(esp_random())<<32)|esp_random();if(!c.domain)c.domain=1;
#else
 c.domain=0x484b323700000001ULL;
#endif
 c.high=0;if(!persistRecency(c))return false;}
 recencyClock=c;return true;
}
static bool reserveRecency(uint64_t& domain,uint64_t& stamp){domain=stamp=0;if(!initRecency()||recencyClock.high==UINT64_MAX)return false;RecencyClock c=recencyClock;++c.high;if(!persistRecency(c))return false;recencyClock=c;domain=c.domain;stamp=c.high;return true;}
