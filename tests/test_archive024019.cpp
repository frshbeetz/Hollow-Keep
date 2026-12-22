#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <iostream>
int main(){
 fsReady=sdReady=SD.available=true; resetRuntime();
 endless.prepare(12345,1);endless.furthest=endless.unlocked=1;endless.freshFloor(game);game.g.town=0;gameLoaded=true;
 game.g.chest[0]=8;assert(snapshotFloor());
 char path[64];archivePath(path,12345,1,0);auto originalFloor=LittleFS.files.at(path);
 endless.prepare(12345,2);endless.furthest=2;endless.freshFloor(game);game.g.gold=777;assert(saveState());returnTitle();
 auto original=LittleFS.files;
 LittleFS.files.erase(path);assert(!exportExpedition(1,true));assert(!SD.exists("/HollowKeep/Saves/1"));
 LittleFS.files[path]=originalFloor;LittleFS.files[path][20]^=1;assert(!exportExpedition(1,true));
 LittleFS.files[path]=originalFloor;assert(LittleFS.files==original);
 // A failed copy must not publish a ready marker or mutate the original.
 SD.writeBudget=100;assert(!exportExpedition(1,true));assert(cardSlotMode(1)<0);assert(LittleFS.files==original);
 SD.writeBudget=-1;assert(exportExpedition(2,true));assert(LittleFS.files==original);assert(loadCardSlot(2));
 assert(endless.depth==2&&endless.seed==12345&&endless.furthest==2&&game.g.gold==777);
 char dest[100];cardSlotPath(dest,sizeof(dest),2,path);assert(SD.files.at(dest)==originalFloor);
 SD.files[dest][20]^=1;travelAction(-1);assert(endless.depth==2);SD.files[dest]=originalFloor;
 travelAction(-1);assert(endless.depth==1&&game.g.chest[0]==8);assert(LittleFS.files==original);
 returnTitle();SD.files[dest][20]^=1; // depth 1 is now current, but its existing invalid archive must not be silently accepted
 assert(!loadCardSlot(2));assert(!activeSD&&!gameLoaded);
 std::cout<<"Endless missing/corrupt archive refusal, interrupted export, verified copy, revisit persistence and isolation passed.\n";
}
