#pragma once
#include "Content.h"
#include <cmath>
#include <cstring>
#include <algorithm>
#include <cstdint>
#include <cstdio>
namespace hk {
constexpr int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
constexpr int Width=400, Height=300, Left=6, Right=286, Top=6, Bottom=198;
constexpr double Scale=1.25, CX=117*Scale,CY=82*Scale,FX=64*Scale,FY=52*Scale,Near=.01;
inline bool eq(Coord a,Coord b){return a.l==b.l&&a.x==b.x&&a.y==b.y;}
inline bool valid(Coord a){return a.l>=0&&a.l<Floors&&a.x>=0&&a.x<W&&a.y>=0&&a.y<H;}
struct State {
 uint32_t steps=0; int32_t l=0,x=1,y=8,facing=1;
 uint8_t opened[Floors][H][W]={},discovered[Floors][H][W]={},seen[Floors][H][W]={};
 uint8_t torch=0,torches=2;
};
struct Vec {double u,z;};
struct Face {Vec p,q;char kind;int direction;const Feature* feature;double x1,x2;};
struct Column {double depth;int owner;};
template<class T> struct Span {const T* p;int n;const T* begin()const{return p;}const T* end()const{return p+n;}};
class Engine {
public:
 State s; const uint32_t* usedFeatures=nullptr; const bool (*darkTiles)[W]=nullptr; const uint32_t* weights=nullptr; uint32_t depth=0; const char (*generated)[W+1]=nullptr; const Feature* featureData=features; int featureCount=sizeof(features)/sizeof(Feature); bool removed[Floors][H][W]={}; const char* message="The descent begins.";
 Face faces[Width]; int count=0; Column columns[Width];
 Span<Feature> fixtures()const{return {featureData,featureCount};}
 Coord here()const{return {s.l,s.x,s.y};}
 char tile(int x,int y)const{if(!valid({s.l,x,y}))return '#';char t=generated?generated[y][x]:maps[s.l][y][x];if(t=='#'&&x>0&&x<W-1&&y>0&&y<H-1&&s.opened[s.l][y][x])return '.';return t;}
 bool leverSwitched(const Feature& f)const{return valid(f.target)&&s.opened[f.target.l][f.target.y][f.target.x];}
 const char* featureArt(const Feature& f)const{
  if(!strcmp(f.kind,"Lever")&&leverSwitched(f))return "Lever down";
  if(usedFeatures)for(int i=0;i<featureCount;i++)if(&f==featureData+i&&usedFeatures[i]){
    if(!strcmp(f.kind,"Bookshelf"))return "Bookshelf empty";
    if(!strcmp(f.kind,"Mushroom patch"))return "Mushroom picked";
    if(!strcmp(f.kind,"Crystal formation"))return "Crystal broken";
    if(!strcmp(f.kind,"Alchemy table"))return "Alchemy empty";
  }return f.kind;
 }
 bool opened(int x,int y)const{if(!valid({s.l,x,y}))return false;if(!generated)for(unsigned i=0;i<sizeof(plates)/sizeof(*plates);i++)if(eq(plates[i].to,{s.l,x,y}))return eq(plates[i].from,here())||eq(plates[i].to,here())||(weights&&weights[i]);return s.opened[s.l][y][x];}
 bool blocked(int x,int y)const{char t=tile(x,y);return t=='#'||(strchr("+|?r",t)&&!opened(x,y));}
 char wall(int x,int y)const{char t=tile(x,y);if(t=='}'&&(x!=s.x||y!=s.y))return t;if(!blocked(x,y))return 0;return t=='?'&&!s.discovered[s.l][y][x]?'#':t;}
 bool dark()const{if(s.torch)return false;if(generated)return darkTiles&&darkTiles[s.y][s.x];for(auto p:dark_regions)if(p.l==s.l&&s.x>=p.x&&s.y>=p.y)return true;return false;}
 const Feature* fixture(int x,int y,int dir)const{for(const auto& f:fixtures())if(eq(f.at,{s.l,x,y})&&f.face==dir){if(!strcmp(f.kind,"Switch")&&!s.discovered[s.l][f.target.y][f.target.x])continue;return &f;}return nullptr;}
 Vec camera(double x,double y)const{double u=x-s.x,v=y-s.y;return {u*(-dy[s.facing])+v*dx[s.facing],u*dx[s.facing]+v*dy[s.facing]};}
 double ray(double slope)const{
  double vx=dx[s.facing]-dy[s.facing]*slope,vy=dy[s.facing]+dx[s.facing]*slope;
  int x=s.x,y=s.y,sx=vx>0?1:-1,sy=vy>0?1:-1;
  double ix=vx?1/std::abs(vx):INFINITY,iy=vy?1/std::abs(vy):INFINITY,tx=ix*.5,ty=iy*.5;
  for(int i=0;i<2*(W+H);i++){double t;if(std::abs(tx-ty)<1e-10){if(wall(x+sx,y)||wall(x,y+sy))return tx;x+=sx;y+=sy;t=tx;tx+=ix;ty+=iy;}else if(tx<ty){x+=sx;t=tx;tx+=ix;}else{y+=sy;t=ty;ty+=iy;}if(wall(x,y))return t;}return INFINITY;
 }
 bool visible(int x,int y)const{Vec p=camera(x,y);if(blocked(x,y)||(tile(x,y)=='}'&&(x!=s.x||y!=s.y))||p.z<0||p.z>8||(p.z==0&&p.u!=0)||std::abs(p.u)>p.z*1.35)return false;return p.z==0||ray(p.u/p.z)>=p.z-1e-8;}
 void observe(){if(dark())return;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(visible(x,y))s.seen[s.l][y][x]=1;}
 void reveal(Coord c){if(valid(c)){s.opened[c.l][c.y][c.x]=1;s.discovered[c.l][c.y][c.x]=1;}}
 bool move(int d){int x=s.x+dx[d],y=s.y+dy[d];if(!generated)for(auto o:oneWays)if((eq(o.from,here())||eq(o.from,{s.l,x,y}))&&d!=o.facing){message="The door only swings one way.";return false;}if(blocked(x,y)){message=tile(x,y)=='+'||tile(x,y)=='|'?"A closed door bars the way.":"Solid stone bars the way.";return false;}s.x=x;s.y=y;s.steps++;if(s.torch)s.torch--;message="You tread carefully.";if(!generated)for(auto o:plates)if(eq(o.from,here())){message="A pressure plate clicks. Iron rises.";}if(!generated)for(auto o:teleports)if(eq(o.from,here())){s.x=o.to.x;s.y=o.to.y;message="Space twists around you!";break;}if(!generated)for(auto o:cross_teleports)if(eq(o.from,here())){s.l=o.to.l;s.x=o.to.x;s.y=o.to.y;message="Space twists around you!";break;}observe();return true;}
 void turn(int d){s.facing=(s.facing+d+4)%4;message="You turn.";observe();}
 void search(){int x=s.x+dx[s.facing],y=s.y+dy[s.facing];if(dark()){message="Too dark to search.";return;}if(tile(x,y)=='?'&&!opened(x,y)){s.discovered[s.l][y][x]=1;message="A faint seam reveals a secret door.";return;}for(auto f:fixtures())if(eq(f.at,here())&&f.face==s.facing&&!strcmp(f.kind,"Switch")){s.discovered[s.l][f.target.y][f.target.x]=1;message="A concealed switch is revealed.";return;}message="You find nothing unusual.";}
 void light(){if(!s.torches){message="No torches remain.";return;}s.torches--;s.torch=24;message="Torch lit (24 steps).";observe();}
 void interact(){int x=s.x+dx[s.facing],y=s.y+dy[s.facing];char t=tile(x,y);if(t=='?'&&s.discovered[s.l][y][x]){reveal({s.l,x,y});message="The secret door opens.";}
 else if(auto f=fixture(s.x,s.y,s.facing)){if(!strcmp(f->kind,"Lever")||!strcmp(f->kind,"Switch")){if(leverSwitched(*f))message="The lever has already been switched.";else{reveal(f->target);message=!strcmp(f->kind,"Lever")?"The lever raises the iron portcullis.":"A hidden passage opens.";}}else message=f->text[0]&&f->text[0]!='{'?f->text:f->kind;}
 else if(t=='|'&&!opened(x,y))message="An iron portcullis. Find its lever.";
 else if((t=='+'||t=='r')&&!opened(x,y)){reveal({s.l,x,y});message="The door creaks open.";}
 else {if(!generated)for(auto o:links)if(eq(o.from,here())){s.l=o.to.l;s.x=o.to.x;s.y=o.to.y;s.facing=o.facing;message="You travel the stairs.";observe();return;}message="Nothing to open here.";for(auto f:fixtures())if(eq(f.at,here())&&f.face==-1){message=!strcmp(f.kind,"Surface")?"Surface: town not yet ported.":f.kind;break;}}
 observe();}
 void project(){count=0;for(auto& c:columns)c={INFINITY,-1};if(dark())return;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   if(blocked(x,y)||(tile(x,y)=='}'&&(x!=s.x||y!=s.y)))continue;
   for(int d=0;d<4;d++){int a=dx[d],b=dy[d];char k=wall(x+a,y+b);if(!k)continue;double mx=x+a*.5,my=y+b*.5;if((mx-s.x)*a+(my-s.y)*b<=0)continue;
    Vec p=camera(mx+b*.5,my-a*.5),q=camera(mx-b*.5,my+a*.5);if(std::max(p.z,q.z)<=Near)continue;
    if(p.z<Near){double t=(Near-p.z)/(q.z-p.z);p={p.u+t*(q.u-p.u),Near};}if(q.z<Near){double t=(Near-q.z)/(p.z-q.z);q={q.u+t*(p.u-q.u),Near};}
    double x1=CX+FX*p.u/p.z,x2=CX+FX*q.u/q.z;if(std::abs(x2-x1)<1e-9)continue;
    int i=count++;Face candidate={p,q,k,d,fixture(x,y,d),x1,x2};
    int start=std::max(Left,(int)std::ceil(std::min(x1,x2)-.5)),end=std::min(Right,(int)std::floor(std::max(x1,x2)-.5)+1);
    for(int c=start;c<end;c++){double t=(c+.5-x1)/(x2-x1),z=1/((1-t)/p.z+t/q.z);if(z<columns[c].depth-1e-8){columns[c]={z,i};faces[c]=candidate;}}
   }
  }
 }
 double faceDepth(const Face& f,double x)const{double t=(x-f.x1)/(f.x2-f.x1),inv=(1-t)/f.p.z+t/f.q.z;return inv>0?1/inv:INFINITY;}
};
inline const Art* findArt(const Art* table,int n,const char* name){for(int i=0;i<n;i++)if(!strcmp(table[i].name,name))return table+i;return nullptr;}
// Clip each line to the exact owner run; unlike drawing over a wall this preserves occlusion.
template<class Sink> void clipped(Sink& sink,double x,double y,double u,double v,int l,int r,int t,int b){double a=0,z=1,dx=u-x,dy=v-y;double p[]={-dx,dx,-dy,dy},q[]={x-l,r-x,y-t,b-y};for(int i=0;i<4;i++){if(p[i]==0){if(q[i]<0)return;}else{double n=q[i]/p[i];if(p[i]<0)a=std::max(a,n);else z=std::min(z,n);if(a>z)return;}}sink.line((int)std::round(x+a*dx),(int)std::round(y+a*dy),(int)std::round(x+z*dx),(int)std::round(y+z*dy));}
template<class Sink> void art(Sink& sink,const char* name,double x,double y,double w,double h,int l,int r,int t,int b,bool map=false){const Art* a=map?findArt(mapartTable,sizeof(mapartTable)/sizeof(Art),name):findArt(artTable,sizeof(artTable)/sizeof(Art),name);if(!a)return;for(int i=0;i<a->n;i++){auto s=a->seg[i];clipped(sink,x+w*s.x/100,y+h*s.y/100,x+w*s.u/100,y+h*s.v/100,l,r,t,b);}}
template<class Sink> void render(Engine& e,Sink& sink){e.project();if(e.dark())return;
 for(int x=Left;x<Right;){int id=e.columns[x].owner,end=x+1;while(end<Right&&e.columns[end].owner==id)end++;if(id>=0){auto& f=e.faces[x];double za=e.columns[x].depth,zb=e.columns[end-1].depth;
  clipped(sink,x,CY-FY*.5/za,end-1,CY-FY*.5/zb,x,end-1,Top,Bottom);clipped(sink,x,CY+FY*.5/za,end-1,CY+FY*.5/zb,x,end-1,Top,Bottom);
  double l=std::min(f.x1,f.x2),r=std::max(f.x1,f.x2),t=std::max(CY-FY*.5/f.p.z,CY-FY*.5/f.q.z),b=std::min(CY+FY*.5/f.p.z,CY+FY*.5/f.q.z),w=r-l,h=b-t;
  if(w>5&&h>6.25){const char* k=f.kind=='+'?"Door":f.kind=='|'?"Gate":f.kind=='?'?"Secret":f.kind=='}'?"One-way":nullptr;
   if(k){if(f.kind=='}'&&f.direction!=oneWays[0].facing){art(sink,"Door",l+w*.18,t+h*.12,w*.64,h*.88,x,end-1,Top,Bottom);clipped(sink,l+w*.35,t+h*.32,l+w*.65,t+h*.68,x,end-1,Top,Bottom);clipped(sink,l+w*.65,t+h*.32,l+w*.35,t+h*.68,x,end-1,Top,Bottom);}else art(sink,k,l+w*.18,t+h*.12,w*.64,h*.88,x,end-1,Top,Bottom);}
   else if(f.kind=='r')art(sink,"Rubble",l,t+h*.4,w,h*.6,x,end-1,Top,Bottom);
   else if(f.feature)art(sink,e.featureArt(*f.feature),l+w*.175,t+h*.2,w*.65,h*.6,x,end-1,Top,Bottom);
  }
 }if(end<Right&&id>=0&&e.columns[end].owner>=0){auto& a=e.faces[x];auto& b=e.faces[end];double za=e.faceDepth(a,end),zb=e.faceDepth(b,end);if(a.direction!=b.direction||a.kind!=b.kind||std::abs(za-zb)>1e-6){double z=std::min(za,zb);clipped(sink,end,CY-FY*.5/z,end,CY+FY*.5/z,Left,Right-1,Top,Bottom);}}x=end;}
 // Floor symbols ordered back-to-front, clipped against the exact wall depth.
 for(int z=8;z>=0;z--)for(int y=0;y<H;y++)for(int x=0;x<W;x++){Vec p=e.camera(x,y);if(p.z!=z||!e.visible(x,y))continue;const Feature* list[12];int n=0;const char* marks="VSMACEO";const char* kinds[]={"Vending Machine","Slot Machine","Mushroom patch","Alchemy table","Crystal formation","Enchanted mirror","Offering bowl"};
 auto mark=strchr(marks,e.tile(x,y));Feature preview{{e.s.l,x,y},-1,mark?kinds[mark-marks]:"","",{-1,-1,-1}};if(mark)list[n++]=&preview;for(auto& f:e.fixtures())if(eq(f.at,{e.s.l,x,y})&&!(e.removed[e.s.l][y][x]&&(!strcmp(f.kind,"Chest")||!strcmp(f.kind,"Sarcophagus")))&&(f.face<0||(!e.wall(x+dx[f.face],y+dy[f.face])&&strcmp(f.kind,"Switch")))){if(n<12)list[n++]=&f;}double zz=std::max(.42,p.z),cx=CX+FX*p.u/zz,base=std::min(157*Scale,CY+FY*.5/zz-2*Scale),scale=std::min(54.0,26/zz)*Scale;
  for(int j=0;j<n;j++){const char* k=e.featureArt(*list[j]);double h=scale*((!strcmp(k,"Chest")||!strcmp(k,"Sarcophagus")||!strcmp(k,"Well")||!strcmp(k,"Skeleton")||!strcmp(k,"Rubble"))?.65:(!strcmp(k,"Up")||!strcmp(k,"Down")||!strcmp(k,"Surface")||!strcmp(k,"Plate"))?.4:.9);double xx=cx+(j-(n-1)/2.0)*scale*.9;int l=std::max(Left,(int)std::round(xx-scale/2)),r=std::min(Right,(int)std::round(xx+scale/2)+1);for(int a=l;a<r;){if(e.columns[a].depth<p.z-1e-8){a++;continue;}int b=a+1;while(b<r&&e.columns[b].depth>=p.z-1e-8)b++;sink.clear(a,std::max(Top,(int)std::round(base-h)),b-1,std::min(Bottom,(int)std::round(base)));art(sink,k,xx-scale/2,base-h,scale,h,a,b-1,Top,Bottom);a=b;}}
 }
}
}
