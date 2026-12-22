#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <cstring>
#include <algorithm>
#include <memory>
using MockFiles=std::map<std::string,std::vector<uint8_t>>;
struct File{std::vector<uint8_t>* v=nullptr;size_t pos=0;long* budget=nullptr;MockFiles* root=nullptr;MockFiles::iterator it;std::string label;std::shared_ptr<std::vector<std::string>> entries;size_t entryPos=0;bool directoryEntry=false;File(){}File(std::vector<uint8_t>* p,const char* n,long* b=nullptr):v(p),budget(b),label(n){}File(MockFiles* r):root(r),it(r->begin()){}operator bool(){return v||root||entries||directoryEntry;}const char* name(){return label.c_str();}File openNextFile(){if(entries){if(entryPos>=entries->size())return File();File f;f.directoryEntry=true;f.label=(*entries)[entryPos++];return f;}if(!root||it==root->end())return File();auto cur=it++;return File(&cur->second,cur->first.c_str());}size_t size(){return v?v->size():0;}size_t read(uint8_t* b,size_t n){if(!v)return 0;n=std::min(n,v->size()-pos);memcpy(b,v->data()+pos,n);pos+=n;return n;}size_t write(uint8_t* b,size_t n){if(!v)return 0;if(budget&&*budget>=0){n=std::min(n,size_t(*budget));*budget-=n;}v->insert(v->end(),b,b+n);return n;}void flush(){}void close(){}};
struct FS{MockFiles files;long writeBudget=-1;bool begin(bool){return true;}unsigned endCalls=0;void end(){endCalls++;}File open(const char* p,const char* m){if(!strcmp(p,"/"))return File(&files);if(*m=='w'){files[p].clear();return File(&files[p],p,&writeBudget);}auto i=files.find(p);return i==files.end()?File():File(&i->second,p);}bool exists(const char* p){return files.count(p); }bool remove(const char* p){return files.erase(p)>0;}size_t totalBytes(){return 2000000;}size_t usedBytes(){return 0;}};
static FS LittleFS;
