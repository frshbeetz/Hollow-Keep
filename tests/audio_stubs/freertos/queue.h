#pragma once
#include <deque>
#include <vector>
#include <cstring>
struct MockQueue {std::deque<std::vector<char>> q;size_t capacity,item;};
using QueueHandle_t=MockQueue*;
inline QueueHandle_t xQueueCreate(size_t n,size_t sz){return new MockQueue{{},n,sz};}
inline int xQueueReceive(QueueHandle_t h,void* c,unsigned){if(h->q.empty())return 0;memcpy(c,h->q.front().data(),h->item);h->q.pop_front();return pdTRUE;}
inline int xQueueSend(QueueHandle_t h,const void* c,unsigned){if(h->q.size()>=h->capacity)return 0;const char* p=static_cast<const char*>(c);h->q.emplace_back(p,p+h->item);return pdTRUE;}
inline void vQueueDelete(QueueHandle_t h){delete h;}
inline int xQueueOverwrite(QueueHandle_t h,const void* c){h->q.clear();return xQueueSend(h,c,0);}
