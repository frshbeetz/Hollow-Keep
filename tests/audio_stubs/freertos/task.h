#pragma once
using TaskHandle_t=void*;
static bool failTask=false;
inline int xTaskCreatePinnedToCore(void(*)(void*),const char*,unsigned,void*,unsigned,TaskHandle_t* h,int){if(failTask)return 0;*h=reinterpret_cast<void*>(1);return pdPASS;}
inline void vTaskDelete(void*){}
