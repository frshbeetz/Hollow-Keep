// Run against the exact 0.2.8.3 release (not v0.2.9), with its host stubs.
#include "HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <fstream>
int main(){
 fsReady=true;resetRuntime();gameLoaded=true;
 assert(game.add(4)&&game.equip(4,3));
 auto& bow=game.g.copies[game.g.party[3].copies[0]-1];strcpy(bow.name,"Basilisk Bow");bow.total=bow.level[7]=1;bow.kills=23;
 int acid=-1;for(int i=0;i<ItemCount;i++)if(potionIndex(i)==13)acid=i;
 assert(acid>=0&&game.add(acid));game.identify(acid);assert(game.coatWeapon(acid,game.g.party[3].copies[0]-1,4));game.g.gold=1929;assert(saveState());
 resetRuntime();gameLoaded=true;endless.prepare(12345,1);endless.furthest=endless.unlocked=1;endless.freshFloor(game);
 game.g.town=0;game.g.used[4]=1;assert(snapshotFloor());endless.prepare(12345,2);endless.furthest=2;endless.freshFloor(game);game.g.used[5]=1;game.g.gold=290;assert(saveState());
 for(auto& f:LittleFS.files)if(f.first.find(".bin")!=std::string::npos){std::ofstream o("."+f.first,std::ios::binary);o.write((char*)f.second.data(),f.second.size());assert(o);}
}
