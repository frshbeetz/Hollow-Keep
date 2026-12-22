#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <new>
#if defined(ARDUINO_ARCH_ESP32)
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#endif
namespace hk {
struct MemoryCounters { size_t bytes=0; unsigned blocks=0, failures=0; };
inline MemoryCounters& memoryCounters(){static MemoryCounters c;return c;}
#ifndef ARDUINO_ARCH_ESP32
inline bool& testAllocationFailure(){static bool fail=false;return fail;}
#endif
inline void* allocateGameMemory(size_t n){
#if defined(ARDUINO_ARCH_ESP32)
 void* p=heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
 void* p=testAllocationFailure()?nullptr:malloc(n);
#endif
 auto& c=memoryCounters();if(p){c.bytes+=n;c.blocks++;}else c.failures++;return p;
}
inline void releaseGameMemory(void* p,size_t n){if(!p)return;free(p);auto& c=memoryCounters();c.bytes-=n;c.blocks--;}
// Long-lived, explicitly allocated objects. No internal-RAM fallback on ESP32.
template<class T> class MemoryOwner {
 T* ptr=nullptr;
 public:
 MemoryOwner()=default;MemoryOwner(const MemoryOwner&)=delete;MemoryOwner& operator=(const MemoryOwner&)=delete;
 ~MemoryOwner(){reset();}
 bool init(){if(ptr)return true;void* p=allocateGameMemory(sizeof(T));if(!p)return false;ptr=new(p) T();return true;}
 void reset(){if(ptr){ptr->~T();releaseGameMemory(ptr,sizeof(T));ptr=nullptr;}}
 bool ready()const{return ptr!=nullptr;}
 T& get(){
#ifndef ARDUINO_ARCH_ESP32
 if(!ptr&&!init())abort();
#endif
 if(!ptr)abort();return *ptr;
 }
};
struct MemoryReport {size_t internalTotal=0,internalFree=0,internalMinimum=0,internalLargest=0,psramTotal=0,psramFree=0,psramLargest=0,appUsed=0,appCapacity=0,gameBytes=0;unsigned blocks=0,failures=0;bool hardware=false;};
inline MemoryReport memoryReport(){MemoryReport r;auto& c=memoryCounters();r.gameBytes=c.bytes;r.blocks=c.blocks;r.failures=c.failures;
#if defined(ARDUINO_ARCH_ESP32)
 const uint32_t in=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT, ex=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
 r.internalTotal=heap_caps_get_total_size(in);r.internalFree=heap_caps_get_free_size(in);r.internalMinimum=heap_caps_get_minimum_free_size(in);r.internalLargest=heap_caps_get_largest_free_block(in);
 r.psramTotal=heap_caps_get_total_size(ex);r.psramFree=heap_caps_get_free_size(ex);r.psramLargest=heap_caps_get_largest_free_block(ex);
 r.appUsed=ESP.getSketchSize();const esp_partition_t* p=esp_ota_get_running_partition();if(p)r.appCapacity=p->size;r.hardware=true;
#endif
 return r;}
}
