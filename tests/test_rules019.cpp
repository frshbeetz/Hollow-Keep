#include "../HollowKeep_Native_0281/GameStorage.h"
#include <cassert>
#include <iostream>
using namespace hk;
static Engine e;static Game g(e);
int main(){g.g.town=0;auto& cleric=g.g.party[1];auto& mage=g.g.party[2];cleric.mp=cleric.maxmp=100;mage.mp=mage.maxmp=100;
 for(int i=0;i<SpellCount;i++){g.learn(cleric,i);g.learn(mage,i);}assert(g.cast(1,spellId("Prayer"),1));for(auto& p:g.g.party)assert(p.prayer==5);assert(g.cast(2,spellId("Ward"),0));assert(g.g.party[0].ward==6);assert(g.cast(1,spellId("Protection"),0));assert(g.g.party[0].protection==5);g.g.party[0].blind=1;g.g.party[0].curse=1;g.g.party[0].paralyzed=1;assert(g.cast(1,spellId("Restore"),0));assert(!g.g.party[0].blind&&!g.g.party[0].curse&&!g.g.party[0].paralyzed);
 g.g.party[0].hp=0;assert(!g.front(2));g.g.party[1].hp=0;assert(g.front(2)&&g.front(3));g.g.party[0].hp=10;g.g.party[1].hp=10;
 g.g.treasure=28;uint32_t xp=g.g.party[0].xp;g.surface();assert(g.g.party[0].xp==xp+7&&g.g.treasure==0&&e.s.torch==0);
 g.g.town=0;g.nfoes=1;g.actor=1;g.foes[0]=g.makeFoe(0,20);int mp=cleric.mp;assert(!g.cast(1,spellId("Hold Person"),0)&&cleric.mp==unsigned(mp));g.nfoes=0;
 g.nfoes=1;g.actor=2;g.foes[0]=g.makeFoe(10,34);int hp=g.foes[0].hp;assert(g.cast(2,spellId("Polymorph"),0));assert(g.foes[0].hp==hp&&!g.foes[0].polymorphed);g.nfoes=0;
 e.depth=30;mage.level=6;assert(g.threshold(mage)==120*(8+10+8));
 std::cout<<"Prayer, Ward, Protection, Restore, formation, treasure XP, humanoid restriction, boss resistance and endless XP curve passed\n";}
