#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <cassert>
#include <iostream>
void choose(int i){ui.selected=i;action('a');}
int main(){
 fsReady=true;ui.go(Town);choose(4);choose(1);assert(ui.view==Inventory);action('b');assert(ui.view==LodgingsVisit);choose(0);assert(ui.view==Party);action('b');assert(ui.view==LodgingsVisit);action('b');assert(ui.view==Town);
 choose(5);assert(ui.view==CodexCategory);choose(1);assert(ui.view==Codex);ui.build();assert(ui.n>1);choose(0);assert(ui.view==CodexDetail);int first=ui.detailID;action('r');assert(ui.detailID!=first&&ui.detailIndex==1);action('l');assert(ui.detailID==first);action('l');assert(ui.detailIndex==ui.detailCount-1);action('b');assert(ui.view==Codex&&ui.selected==ui.detailCount-1);
 game.g.town=0;game.start(0,{0,1,8});game.actor=0;game.g.party[0].hp=20;game.g.party[0].paralyzed=0;ui.go(Combat);choose(0);assert(ui.view==Targets&&ui.combatPanel()&&ui.columns()==2);action('b');assert(ui.view==Combat);game.actor=2;choose(2);assert(ui.view==Spells&&ui.combatPanel());ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==spellId("Ember")){choose(i);break;}assert(ui.view==Targets&&ui.combatPanel());action('b');assert(ui.view==Spells);action('b');assert(ui.view==Combat);choose(3);assert(ui.view==Inventory&&ui.combatPanel());ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==itemId("Healing potion")){choose(i);break;}assert(ui.view==PotionMode);choose(0);assert(ui.view==Targets&&ui.combatPanel());action('b');assert(ui.view==PotionMode);action('b');assert(ui.view==Inventory);action('b');assert(ui.view==Combat);game.actor=0;game.foes[0].hp=1;choose(0);assert(ui.view==Targets);choose(0);assert(ui.view==Combat||ui.view==Explore);
 std::cout<<"Company context, Codex paging and encounter panel navigation passed\n";
}
