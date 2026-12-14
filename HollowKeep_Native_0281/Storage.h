#pragma once
#include "Engine.h"
#include "Memory.h"
namespace hk {
// Explicit format, length, checksum, and sequence. Never write raw compiler structs.
constexpr size_t Payload=4*4+4+2+3*Floors*H*W;
constexpr size_t SaveSize=20+Payload;
inline void put32(uint8_t*& p,uint32_t v){for(int i=0;i<4;i++)*p++=(v>>(8*i))&255;}
inline uint32_t get32(const uint8_t*& p){uint32_t v=0;for(int i=0;i<4;i++)v|=uint32_t(*p++)<<(8*i);return v;}
inline uint32_t crc32(const uint8_t* p,size_t n){uint32_t c=~uint32_t(0);while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320:0);}return ~c;}
inline void encode(const State& s,uint32_t seq,uint8_t* bytes){uint8_t* p=bytes;put32(p,0x4b484e31);put32(p,1);put32(p,seq);put32(p,Payload);put32(p,0);put32(p,s.l);put32(p,s.x);put32(p,s.y);put32(p,s.facing);put32(p,s.steps);*p++=s.torch;*p++=s.torches;for(auto a:{&s.opened[0][0][0],&s.discovered[0][0][0],&s.seen[0][0][0]}){memcpy(p,a,Floors*H*W);p+=Floors*H*W;}p=bytes+16;put32(p,crc32(bytes+20,Payload)^crc32(bytes,16));}
inline MemoryOwner<State>& decodeWorkspace(){static MemoryOwner<State> owner;return owner;}
inline bool decode(const uint8_t* bytes,size_t n,State& s,uint32_t& seq,bool procedural=false){if(n!=SaveSize)return false;const uint8_t* p=bytes;if(get32(p)!=0x4b484e31||get32(p)!=1)return false;uint32_t q=get32(p);if(get32(p)!=Payload)return false;uint32_t crc=get32(p);if(crc!=(crc32(bytes+20,Payload)^crc32(bytes,16)))return false;State& t=decodeWorkspace().get();t.l=get32(p);t.x=get32(p);t.y=get32(p);t.facing=get32(p);t.steps=get32(p);t.torch=*p++;t.torches=*p++;if(!valid({t.l,t.x,t.y})||t.facing<0||t.facing>3||t.torch>24)return false;for(auto a:{&t.opened[0][0][0],&t.discovered[0][0][0],&t.seen[0][0][0]}){memcpy(a,p,Floors*H*W);p+=Floors*H*W;for(size_t i=0;i<Floors*H*W;i++)if(a[i]>1)return false;}bool plateGate=false;for(auto& plate:plates)if(eq(plate.to,{t.l,t.x,t.y}))plateGate=true;char c=maps[t.l][t.y][t.x];if(!procedural&&((c=='#'&&(!t.opened[t.l][t.y][t.x]||t.x==0||t.x==W-1||t.y==0||t.y==H-1))||(strchr("+|?r",c)&&!t.opened[t.l][t.y][t.x]&&!plateGate)))return false;s=t;seq=q;return true;}
}
