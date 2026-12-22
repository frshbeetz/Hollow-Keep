#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <fstream>
#include <iterator>
#include <cassert>
#include <iostream>
int main(){
 const char* paths[]={"hk-native-a.bin","hk-native-b.bin","hk-endless-a.bin","hk-endless-b.bin","hk-f-00003039-1-0.bin"};
 for(auto name:paths){std::ifstream in(std::string("tests/legacy023/")+name,std::ios::binary);assert(in);LittleFS.files[std::string("/")+name]=std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});}
 fsReady=sdReady=SD.available=true;scanSaves();assert(ui.mainSaved&&ui.endlessSaved);auto original=LittleFS.files;
 assert(exportExpedition(1,false));assert(exportExpedition(2,true));assert(LittleFS.files==original);
 assert(loadCardSlot(1));assert(game.g.won&&game.g.gold==2468);returnTitle();
 assert(loadCardSlot(2));assert(endless.depth==2&&game.g.gold==1357);travelAction(-1);assert(endless.depth==1&&game.g.chest[0]==8);returnTitle();assert(LittleFS.files==original);
 expeditionAction(1);assert(game.g.won&&game.g.gold==2468);returnTitle();expeditionAction(2);assert(endless.depth==2&&game.g.gold==1357);travelAction(-1);assert(endless.depth==1&&game.g.chest[0]==8);
 std::cout<<"Actual v0.2.3-generated synthetic campaign victory and two-depth Endless fixtures loaded internally and copied to SD; chest persistence and original isolation passed.\n";
}
