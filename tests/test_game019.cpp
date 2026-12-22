#include "../HollowKeep_Native_0283/UI.h"
#include "../HollowKeep_Native_0283/GameStorage.h"
#include <cassert>
#include <iostream>
using namespace hk;
static Engine e;
static Game game(e);
static UI ui(game);
int main(){
 assert(game.g.town&&game.g.gold==60&&game.g.party[0].hp==20);
 assert(game.knows(game.g.party[1],spellId("Mend")));
 ui.action('a');assert(ui.view==Explore&&!game.g.town);
 ui.action('a');ui.build();assert(ui.n>=3);
 ui.back();
 e.s.x=2;e.s.y=8;
 int c=game.chestHere();assert(c>=0);assert(game.chestAction(c,0));assert(game.chestAction(c,4));assert(game.g.treasure==8&&game.chestHere()==-1);
 ui.sync();assert(e.removed[0][8][2]);
 assert(game.g.inventory[itemId("Frost book")]);
 assert(game.study(itemId("Frost book"),2));assert(game.knows(game.g.party[2],spellId("Frost")));
 game.g.party[0].hp=8;assert(game.cast(1,spellId("Mend"),0));assert(game.g.party[0].hp>8);
 game.g.party[0].xp=100;game.inn();assert(game.g.party[0].level==2);
 game.g.party[0].hp=0;game.g.gold=60;game.inn();assert(!game.g.party[0].hp);game.g.gold=100;game.temple(0);assert(game.g.party[0].hp>0&&game.g.gold==0);
 game.g.gold=100;assert(!game.buy(itemId("Smite book")));assert(game.sell(itemId("Smite book")));assert(game.g.pawn[itemId("Smite book")]==1);assert(game.buy(itemId("Smite book")));
 game.add(itemId("Dagger"));assert(game.equip(itemId("Dagger"),3));assert(!game.fightOK(3));game.add(itemId("Ash bow"));assert(game.equip(itemId("Ash bow"),3));assert(game.fightOK(3));
 game.start(0,{0,1,8});assert(game.combat());game.actor=0;game.foes[0].hp=1;game.g.party[2].mp=3;game.actor=2;assert(game.cast(2,spellId("Ember"),0));assert(!game.combat()&&game.g.defeated[0]);
 game.g.town=0;ui.go(Explore);game.surface();assert(game.g.treasure==0&&game.g.town);
 e.s.x=1;e.s.y=8;static uint8_t bytes[MaxRecord];size_t actual=encodeGame(e,game,42,bytes);State state;GameData restored;uint32_t seq=0;assert(decodeGame(bytes,actual,state,restored,seq));assert(seq==42&&restored.party[0].level==2&&restored.chest[c]==8&&restored.defeated[0]);bytes[actual-1]^=1;assert(!decodeGame(bytes,actual,state,restored,seq));
 uint8_t legacy[SaveSize];encode(e.s,1,legacy);assert(restored.assign(game.g));assert(!decodeGame(legacy,sizeof(legacy),state,restored,seq));
 game.g.party[0].hp=0;game.g.town=1;ui.go(Party);ui.build();ui.action('a');assert(ui.view==CreateRole);ui.action('a');assert(ui.view==CreateName);ui.action('k');assert(ui.view==PortraitPick);ui.action('a');assert(game.g.party[0].hp&&game.g.party[0].role==0);
 std::cout<<"Campaign rules, UI interaction, obsolete-save rejection, checksum and party recruitment passed. Save bytes: "<<actual<<"\n";
}
