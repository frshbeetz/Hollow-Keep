#include "../HollowKeep_Native_0283/EndlessNative.h"
#include <cassert>
#include <iostream>
using namespace hk;
int main(){Engine e;Game g(e);EndlessWorld a,b;
for(unsigned seed=1;seed<=25;seed++)for(unsigned d=1;d<=40;d++){a.prepare(seed,d);b.prepare(seed,d);assert(!memcmp(a.floor.cells,b.floor.cells,sizeof(a.floor.cells)));assert(a.floor.validate());a.freshFloor(g);assert(!e.blocked(e.s.x,e.s.y));bool seen[H][W]={};int q[H*W],i=0,n=0;q[n++]=e.s.y*W+e.s.x;seen[e.s.y][e.s.x]=true;while(i<n){int k=q[i++],x=k%W,y=k/W;for(int z=0;z<4;z++){int xx=x+dx[z],yy=y+dy[z];if(!e.blocked(xx,yy)&&!seen[yy][xx]){seen[yy][xx]=true;q[n++]=yy*W+xx;}}}assert(seen[a.floor.exitY][a.floor.exitX]);for(auto& f:e.fixtures())assert(seen[f.at.y][f.at.x]);for(int k=0;k<a.en;k++)assert(seen[a.foes[k].at.y][a.foes[k].at.x]);if(d%10==0){assert(!a.canLift(g));g.g.defeated[a.en-1]=1;assert(a.canLift(g));}}
a.prepare(42,2);a.freshFloor(g);g.g.town=0;static uint8_t bytes[MaxRecord];size_t actual=encodeGame(e,g,7,bytes);State s;GameData gd;uint32_t seq;assert(decodeGame(bytes,actual,s,gd,seq,true));assert(s.x==e.s.x&&seq==7);std::cout<<"1000 deterministic generated floors, reachable encounters/fixtures, elevators and save codec passed\n";}
