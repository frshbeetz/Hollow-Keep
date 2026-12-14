#include "../HollowKeep_Native_0281/UI.h"
#include "../HollowKeep_Native_0281/GameStorage.h"
#include <cassert>
#include <iostream>
using namespace hk;
static Engine e;static Game g(e);static UI ui(g);
int main(){
 int wand=itemId("Wand of Ember"),ring=itemId("Ring of iron"),cursed=itemId("Ring of frailty");
 g.add(wand,2);int a=-1,b=-1;for(int i=0;i<g.g.copies.size;i++)if(g.g.copies[i].where==1&&g.g.copies[i].type==wand){if(a<0)a=i;else b=i;}
 assert(a>=0&&b>=0&&a!=b&&g.g.inventory[wand]==2);assert(g.g.copies[a].charge>=2&&g.g.copies[a].charge<=6);assert(g.g.copies[b].charge>=2&&g.g.copies[b].charge<=6);
 g.selectCopy(a);assert(g.unknown(wand));assert(g.identify(wand));int chargeA=g.charge(wand);g.chargeBy(wand,-1);assert(g.charge(wand)==chargeA-1);g.selectCopy(b);assert(g.unknown(wand));int chargeB=g.charge(wand);assert(g.identify(wand));g.chargeBy(wand,2);assert(g.charge(wand)==std::min(6,chargeB+2));
 g.selectCopy(a);assert(g.charge(wand)==chargeA-1);g.g.gold=1000;assert(g.sell(wand));assert(g.g.copies[a].where==2&&g.g.inventory[wand]==1);g.selectCopy(a);assert(g.buy(wand));assert(g.g.copies[a].where==1&&g.charge(wand)==chargeA-1&&g.g.inventory[wand]==2);
 g.add(ring,2);int r1=g.copyIndex(ring);g.selectCopy(r1);assert(g.equip(ring,0,0));assert(g.g.party[0].copies[2]==unsigned(r1+1));int r2=g.copyIndex(ring);assert(r2>=0&&r2!=r1&&g.unknown(ring));assert(g.equip(ring,0,1));assert(g.g.party[0].copies[3]==unsigned(r2+1));assert(g.removeJewel(0,0));assert(g.g.copies[r1].where==1&&g.g.copies[r1].known);assert(g.g.copies[r2].where==3);
 g.add(cursed);assert(g.equip(cursed,0,0));assert(!g.removeJewel(0,0));g.temple(0);assert(g.g.party[0].ring[0]==0&&g.g.party[0].copies[2]==0);
 ui.go(Inventory);ui.build();int rows=0;for(int i=0;i<ui.n;i++)if(ui.rows[i].id==wand){assert(ui.rows[i].copy>=0);rows++;}assert(rows==2);
 static uint8_t bytes[MaxRecord];size_t actual=encodeGame(e,g,22,bytes);static State state;static GameData restored;uint32_t seq=0;assert(decodeGame(bytes,actual,state,restored,seq));assert(seq==22&&restored.copies[a].charge==chargeA-1&&restored.copies[b].charge==std::min(6,chargeB+2)&&restored.party[0].copies[3]==unsigned(r2+1));
 bytes[actual-1]^=1;assert(!decodeGame(bytes,actual,state,restored,seq));
 std::cout<<"Independent copy identity, charge, identification, pawn buyback, equip/unequip, curse purification, menu rows and save checks passed\n";
}
