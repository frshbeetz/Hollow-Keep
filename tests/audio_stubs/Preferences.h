#pragma once
#include <vector>
#include <cstring>
#include <cassert>
static std::vector<uint8_t> mockSettings;
static bool nvsFail=false;
struct Preferences {
  bool begin(const char* name,bool){assert(!strcmp(name,"hk-audio"));return !nvsFail;}
  size_t getBytesLength(const char* key){assert(!strcmp(key,"settings"));return mockSettings.size();}
  size_t getBytes(const char*,void* dest,size_t n){if(n!=mockSettings.size())return 0;memcpy(dest,mockSettings.data(),n);return n;}
  size_t putBytes(const char*,const void* src,size_t n){auto p=static_cast<const uint8_t*>(src);mockSettings.assign(p,p+n);return n;}
  void end(){}
};
