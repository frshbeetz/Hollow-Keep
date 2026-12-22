#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <iostream>
int main(){
 fsReady=true; SD.available=true; sdReady=true;
 resetRuntime(); game.g.won=1; game.g.gold=1234; game.g.town=1; assert(saveState());
 returnTitle(); auto original=LittleFS.files; assert(exportExpedition(1,false)); assert(LittleFS.files==original);
 assert(loadCardSlot(1)); assert(game.g.won&&game.g.gold==1234); game.g.gold=4321; assert(saveState()); assert(LittleFS.files==original);
 scanSaves(); assert(activeSD==1&&ui.mainSaved); modeMarker(); assert(LittleFS.files==original);
 expeditionAction(1); assert(activeSD==1&&game.g.gold==4321);
 SD.available=false; assert(!saveState()); assert(LittleFS.files==original); returnTitle(); assert(gameLoaded&&activeSD==1);
 SD.available=true; returnTitle(); assert(!gameLoaded&&!activeSD); expeditionAction(1); assert(game.g.gold==1234&&game.g.won);
 std::cout<<"Campaign export, independent SD mutation, scan isolation, failed save and title retention passed.\n";
}
