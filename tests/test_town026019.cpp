#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <cassert>
#include <iostream>
static void choose(int id){ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==id){ui.selected=i;action('a');return;}assert(false);}
struct BoundsSink { int lines=0; bool mapOnly=false; void line(int x,int y,int a,int b){assert(x>=0&&x<400&&a>=0&&a<400&&y>=32&&y<300&&b>=32&&b<300);++lines;
 if(mapOnly){int dx=abs(a-x),dy=-abs(b-y),sx=x<a?1:-1,sy=y<b?1:-1,err=dx+dy;for(;;){for(auto& spot:townSpots){int w=int(strlen(spot.label))*6+14;assert(!(x>=spot.x-w/2-2&&x<=spot.x-w/2+w+2&&y>=spot.y-4&&y<=spot.y+13));}if(x==a&&y==b)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}}
 } };
int main(){
 fsReady=sdReady=SD.available=true;resetRuntime();gameLoaded=true;ui.go(Town);ui.build();assert(ui.n==8);
 // Every enabled location reachable by D-pad from every other one.
 for(int alive=0;alive<2;alive++)for(int start=alive?0:1;start<8;start++){bool seen[8]={};seen[start]=true;for(int pass=0;pass<8;pass++)for(int i=0;i<8;i++)if(seen[i])for(char c: {'w','s','l','r'})seen[townNeighbor(i,c,alive)]=true;for(int i=alive?0:1;i<8;i++)assert(seen[i]);if(!alive)assert(!seen[0]);}
 BoundsSink s;s.mapOnly=true;townLandscape(s);for(int i=0;i<8;i++)townHouse(s,townSpots[i].x,townSpots[i].y-6,i);s.mapOnly=false;for(int i: {1,2,3,6,7})townPortrait(s,8,43,i);assert(s.lines>100);ui.go(Town);ui.build();auto fills=display.fillCalls;townScene();assert(display.fillCalls==fills+1);
 game.g.gold=60;game.g.party[0].hp=1;game.g.party[0].xp=100;auto before=game.g.party[0];choose(1);assert(ui.view==InnVisit&&game.g.gold==60&&game.g.party[0].hp==1);action('b');assert(ui.view==Town&&game.g.gold==60&&game.g.party[0].hp==1);choose(1);choose(0);assert(ui.view==Town&&game.g.gold==60);choose(1);choose(1);assert(ui.view==Town&&game.g.gold==55&&game.g.party[0].hp==game.g.party[0].maxhp&&game.g.party[0].level>before.level);
 choose(1);auto gold=game.g.gold;static uint8_t stateBytes[MaxRecord],after[MaxRecord];size_t size=encodeGame(engine,game,0,stateBytes);for(int k=0;k<25;k++){choose(2);assert(ui.view==InnVisit&&ui.rumorIndex==k%12&&game.g.gold==gold&&strlen(townGreeting(InnVisit))>0);assert(encodeGame(engine,game,0,after)==size&&!memcmp(stateBytes,after,size));}action('b');
 game.g.gold=4;choose(1);choose(1);assert(game.g.gold==4&&ui.view==Town); // disabled confirm resets selection to cancel
 game.g.gold=60;game.g.party[1].hp=0;choose(2);assert(ui.view==TempleMenu&&strstr(townGreeting(TempleMenu),"fallen"));action('b');choose(3);assert(ui.view==ShopMenu);action('b');choose(8);assert(ui.view==Guild);scene();action('b');choose(5);assert(ui.view==CodexCategory);scene();action('b');choose(4);choose(0);assert(ui.view==Party);action('b');choose(1);assert(ui.view==Inventory);action('b');action('b');
 choose(6);assert(ui.view==GateVisit);auto previousSequence=seq;choose(0);assert(seq==previousSequence+1&&ui.view==GateVisit);scene();choose(1);assert(ui.view==Title);assert(loadState());assert(game.g.gold==60);ui.go(Town);choose(0);assert(ui.view==Explore&&!game.g.town);
 std::cout<<"Eight-location reachability (including no living party), vector bounds, label exclusion, one inverted label fill, outline-only map art, 25 free rumor selections, free inn entry/cancel, confirmed rest, insufficient gold, contextual temple greeting, Lodgings and Gate routes, save/reload passed\n";
}
