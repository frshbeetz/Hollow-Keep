#include "../HollowKeep_Native_0281/UI.h"
#include "../HollowKeep_Native_0281/GameStorage.h"
#include <cassert>
#include <iostream>
using namespace hk;
int main(){
 Engine e;Game g(e);UI ui(g);
 for(auto& p:g.g.party){assert(p.weapon==NoGear&&p.armor==NoGear);}
 for(int i=0;i<ItemCount;i++)if(items[i].kind==1||items[i].kind==2)assert(!g.g.inventory[i]);
 assert(g.fightOK(0)&&!g.fightOK(3));
 auto plate=plates[0];e.s.l=plate.from.l;e.s.x=plate.from.x;e.s.y=plate.from.y;
 assert(e.opened(plate.to.x,plate.to.y));int ring=itemId("Ring of iron");g.add(ring);assert(g.putWeight(ring));assert(!g.g.inventory[ring]);e.s.x++;assert(e.opened(plate.to.x,plate.to.y));e.s.x--;
 int f=-1;for(int i=0;i<FeatureCount;i++)if(!strcmp(features[i].kind,"Vending Machine"))f=i;assert(f>=0);g.stock(f);for(auto id:g.g.vendor[f])assert(id>0&&id<=ItemCount);g.g.gold=1000;assert(g.vend(f,0));assert(g.g.vendor[f][0]==255&&!g.vend(f,0));
 static uint8_t b[MaxRecord];size_t actual=encodeGame(e,g,3,b);State state;GameData restored;uint32_t seq;assert(decodeGame(b,actual,state,restored,seq));assert(restored.plateWeights[0]==uint32_t(ring+1)&&restored.vendor[f][0]==255);assert(g.g.assign(restored));assert(g.retrieveWeight());assert(g.g.inventory[ring]);e.s.x++;assert(!e.opened(plate.to.x,plate.to.y));
 int potion=itemId("Mana potion");g.add(potion);g.identify(potion);assert(!g.supply(potion,0));g.g.party[1].mp=0;assert(g.supply(potion,1));assert(g.g.party[1].mp==3);
 int book=itemId("Arc lightning book");char label[80];g.displayLabel(book,label,sizeof(label));assert(strstr(label,"AL"));g.add(book);assert(!g.study(book,0)&&strstr(g.msg,"Mage"));assert(!g.study(book,2)&&strstr(g.msg,"level"));g.describeItem(itemId("Healing potion"),label,sizeof(label));assert(strstr(label,"10 HP"));
 g.g.gold=4;assert(!g.gamble());g.g.gold=5;assert(g.gamble());assert(g.g.gold==0||g.g.gold==5||g.g.gold==10||g.g.gold==15||g.g.gold==100);
 DraftFloor d;generateDraft(d,42,1);bool placed=false;for(int y=1;y<H-1&&!placed;y++)for(int x=1;x<W-1;x++)if(d.cells[y][x]=='.'&&(x!=d.entranceX||y!=d.entranceY)&&(x!=d.exitX||y!=d.exitY)){assert(d.carve(x,y,'V')&&d.validate());placed=true;break;}assert(placed);
 std::cout<<"0.2.0 bare equipment, momentary plates and item persistence, vending, gambling, mana and spell labels, Codex descriptions and draft brushes passed\n";
}
