#pragma once
#include "Engine.h"
namespace hk {
// Portable generator and editor data foundation. Game integration is deliberately
// separate from the campaign's fixed-floor save format.
struct DraftFloor{
 char cells[H][W+1];int entranceX=1,entranceY=1,exitX=W-2,exitY=H-2;uint32_t seed=0,depth=1;const char* themeName="Uncharted";
 DraftFloor(){clear();}
 void clear(){for(int y=0;y<H;y++){memset(cells[y],'#',W);cells[y][W]=0;}}
 bool interior(int x,int y)const{return x>0&&x<W-1&&y>0&&y<H-1;}
 bool carve(int x,int y,char value='.'){if(!interior(x,y)||!strchr(".#+?rVSMACEO",value))return false;cells[y][x]=value;return true;}
 bool passable(int x,int y)const{return interior(x,y)&&cells[y][x]!='#';}
 bool validate()const{if(!passable(entranceX,entranceY)||!passable(exitX,exitY)||cells[entranceY][entranceX]!='.'||cells[exitY][exitX]!='.'||(entranceX==exitX&&entranceY==exitY))return false;bool seen[H][W]={};uint16_t q[W*H];int a=0,b=0;q[b++]=entranceY*W+entranceX;seen[entranceY][entranceX]=true;while(a<b){int t=q[a++],x=t%W,y=t/W;for(int d=0;d<4;d++){int u=x+dx[d],v=y+dy[d];if(passable(u,v)&&!seen[v][u]){seen[v][u]=true;q[b++]=v*W+u;}}}if(!seen[exitY][exitX])return false;for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++)if(passable(x,y)&&!seen[y][x])return false;return true;}
};
struct DraftRng{uint32_t state;uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}int choose(int n){return next()%n;}};
inline void connectDraft(DraftFloor& f,int x,int y,int tx,int ty,DraftRng& r){auto leg=[&](int xx,int yy){while(x!=xx){f.carve(x,y);x+=xx>x?1:-1;}while(y!=yy){f.carve(x,y);y+=yy>y?1:-1;}f.carve(x,y);};if(r.choose(2)){int mid=std::min(x,tx)+r.choose(abs(tx-x)+1);leg(mid,y);leg(mid,ty);}else{int mid=std::min(y,ty)+r.choose(abs(ty-y)+1);leg(x,mid);leg(tx,mid);}leg(tx,ty);}
inline void generateDraft(DraftFloor& f,uint32_t seed,uint32_t depth){
 f.clear();f.seed=seed;f.depth=depth;DraftRng r{(seed^(depth*0x9e3779b9u))|1u};
 constexpr int size=sizeof(geomorphs)/sizeof(geomorphs[0]);const char* themeNames[16]={};int themes=0;for(int i=0;i<size;i++){bool exists=false;for(int j=0;j<themes;j++)if(!strcmp(themeNames[j],geomorphs[i].theme))exists=true;if(!exists&&themes<16)themeNames[themes++]=geomorphs[i].theme;}int theme=r.choose(themes);f.themeName=themeNames[theme];
 int ids[size],n=0;for(int i=0;i<size;i++)if(!strcmp(themeNames[theme],geomorphs[i].theme))ids[n++]=i;
 // Loose mosaic: random origins with non-overlapping 9x9 blocks, then connective tissue.
 int rect[6][2],centers[6][2],count=0,target=3+r.choose(4);
 for(int attempt=0;attempt<240&&count<target&&n;attempt++){int ox=1+r.choose(W-10),oy=1+r.choose(H-10);bool overlap=false;for(int j=0;j<count;j++)if(abs(ox-rect[j][0])<9&&abs(oy-rect[j][1])<9)overlap=true;if(overlap)continue;int k=r.choose(n);auto& m=geomorphs[ids[k]];ids[k]=ids[--n];int rot=r.choose(4),flip=r.choose(2);rect[count][0]=ox;rect[count][1]=oy;centers[count][0]=ox+4;centers[count][1]=oy+4;for(int y=0;y<9;y++)for(int x=0;x<9;x++){int a=flip?8-x:x,b=y;for(int j=0;j<rot;j++){int t=a;a=8-b;b=t;}if(m.rows[b][a]!='#'){f.carve(ox+x,oy+y);if(m.rows[b][a]=='@'){centers[count][0]=ox+x;centers[count][1]=oy+y;}}}f.carve(centers[count][0],centers[count][1]);count++;}
 f.entranceX=2;f.entranceY=2;f.exitX=W-3;f.exitY=H-3;f.carve(f.entranceX,f.entranceY);f.carve(f.exitX,f.exitY);
 // Join the nearest disconnected walkable component instead of routing everything to the entrance.
 for(int pass=0;pass<W*H;pass++){bool seen[H][W]={};uint16_t q[W*H];int a=0,b=0;q[b++]=f.entranceY*W+f.entranceX;seen[f.entranceY][f.entranceX]=true;while(a<b){int t=q[a++],x=t%W,y=t/W;for(int d=0;d<4;d++){int u=x+dx[d],v=y+dy[d];if(f.passable(u,v)&&!seen[v][u]){seen[v][u]=true;q[b++]=v*W+u;}}}int best=W+H,ax=-1,ay=0,bx=0,by=0;for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++)if(f.passable(x,y)&&!seen[y][x])for(int j=0;j<b;j++){int u=q[j]%W,v=q[j]/W,dist=abs(x-u)+abs(y-v);if(dist<best){best=dist;ax=x;ay=y;bx=u;by=v;}}if(ax<0)break;connectDraft(f,ax,ay,bx,by,r);}
 if(count>1)for(int i=0;i<2;i++){int a=r.choose(count),b=r.choose(count);if(a!=b)connectDraft(f,centers[a][0],centers[a][1],centers[b][0],centers[b][1],r);}
 for(int i=0;i<5;i++){int x=1+r.choose(W-2),y=1+r.choose(H-2);if(!f.passable(x,y))continue;int d=r.choose(4),len=2+r.choose(4);for(int j=0;j<len;j++){x+=dx[d];y+=dy[d];if(!f.carve(x,y))break;}}
}
}
