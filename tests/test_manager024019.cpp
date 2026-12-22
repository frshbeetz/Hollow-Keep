#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <iostream>
static void chooseID(int id){ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==id){assert(ui.rows[i].enabled);ui.selected=i;action('a');return;}assert(false);}
static void chooseLoc(int loc,int mode){ui.managedAnchor=0;refreshManager();while(true){for(int i=0;i<ui.managedCount;i++)if(ui.managedLocations[i]==loc&&ui.managedModes[i]==mode){chooseID(60+i);return;}assert(ui.managedNext);pageManager(true);}}
int main(){
 fsReady=sdReady=SD.available=true;resetRuntime();game.g.won=1;game.g.gold=1234;game.g.party[0].level=4;assert(saveState());returnTitle();
 resetRuntime();endless.prepare(12345,1);endless.furthest=endless.unlocked=1;endless.freshFloor(game);game.g.town=0;gameLoaded=true;game.g.chest[0]=8;assert(snapshotFloor());endless.prepare(12345,2);endless.furthest=2;endless.freshFloor(game);game.g.gold=777;assert(saveState());returnTitle();
 auto legacy=LittleFS.files;assert(exportExpedition(1,false));assert(exportExpedition(2,true));assert(LittleFS.files==legacy);
 ui.go(StorageMenu);ui.build();assert(!strcmp(ui.rows[ui.n-1].label,"Main Menu"));assert(ui.rows[ui.n-1].id==4);chooseID(4);assert(ui.view==Title);chooseID(4);assert(ui.view==SaveManager);assert(ui.managedValid[0]&&ui.managedValid[1]&&ui.managedValid[2]&&ui.managedValid[3]);
 chooseLoc(1,0);assert(ui.view==SaveDetail&&strstr(ui.managedInfo,"L4")&&strstr(ui.managedInfo,"Won"));chooseID(83);assert(ui.view==SaveName);strcpy(ui.name,"A");ui.cursor=0;action('x');assert(!ui.name[0]);action('a');assert(!strcmp(ui.name,"Q"));strcpy(ui.name,"MEL PARTY");action('k');assert(ui.view==SaveDetail&&strstr(ui.managedRows[ui.managedIndex],"MEL PARTY"));
 SD.writeBudget=2;assert(!renameManaged(1,0,"BROKEN"));SD.writeBudget=-1;char name[33];uint32_t q;managedName(1,0,name,q);assert(!strcmp(name,"MEL PARTY"));
 chooseID(81);assert(managerMode(-1)==0&&ui.managedValid[2]);assert(LittleFS.files.at("/hk-native-a.bin")==legacy.at("/hk-native-a.bin"));managedName(-1,0,name,q);assert(!strcmp(name,"MEL PARTY"));
 ManagedID sdID,internalID;assert(readManagedID(1,0,sdID)&&readManagedID(-1,0,internalID));assert(memcmp(sdID.word,internalID.word,sizeof(sdID.word)));
 assert(loadManaged(-1,0));assert(activeSD==-1&&game.g.gold==1234);game.g.gold=9999;assert(saveState());returnTitle();assert(LittleFS.files.at("/hk-native-a.bin")==legacy.at("/hk-native-a.bin"));assert(loadManaged(1,0));assert(game.g.gold==1234);returnTitle();
 assert(copyManaged(2,1,-2));assert(loadManaged(-2,1));assert(endless.depth==2&&game.g.gold==777);travelAction(-1);assert(endless.depth==1&&game.g.chest[0]==8);returnTitle();assert(copyManaged(-2,1,3));assert(loadManaged(3,1));assert(endless.depth==1&&game.g.chest[0]==8);returnTitle();
 for(auto& f:legacy)assert(LittleFS.files.at(f.first)==f.second);
 // Interrupted copy is unpublished and source remains intact.
 auto originalSD=SD.files;LittleFS.writeBudget=100;assert(!copyManaged(2,1,-3));LittleFS.writeBudget=-1;assert(managerMode(-3)<0&&!managedFree(-3)&&SD.files==originalSD);
 // Confirmed move of a managed copy, preserving all legacy files.
 refreshManager();ui.go(SaveManager);chooseLoc(-1,0);chooseID(86);assert(ui.view==SaveConfirm);chooseID(0);assert(managerMode(-1)==0);chooseID(86);SD.writeBudget=100;chooseID(1);SD.writeBudget=-1;assert(managerMode(-1)==0&&managerMode(4)<0); // failed copy, no source retirement
 // Simulate administrator removing the unpublished staging directory to retry.
 for(auto it=SD.files.begin();it!=SD.files.end();){if(it->first.find("/HollowKeep/Saves/4/")==0)it=SD.files.erase(it);else ++it;}assert(SD.rmdir("/HollowKeep/Saves/4"));
 chooseID(86);chooseID(1);assert(managerMode(-1)<0&&managedFree(-1)&&managerMode(4)==0);ManagedID movedID;assert(readManagedID(4,0,movedID)&&!memcmp(internalID.word,movedID.word,sizeof(movedID.word)));assert(loadManaged(4,0)&&game.g.gold==9999);returnTitle();
 refreshManager();ui.go(SaveManager);chooseLoc(4,0);chooseID(87);chooseID(0);assert(managerMode(4)==0);chooseID(87);chooseID(1);assert(managerMode(4)<0&&managedFree(4));for(auto& f:legacy)assert(LittleFS.files.at(f.first)==f.second);assert(retireManaged(0,0));assert(!ui.mainSaved&&ui.endlessSaved);assert(!LittleFS.exists("/hk-native-a.bin"));assert(loadManaged(1,0));returnTitle();
 std::cout<<"Save Manager menu/order, legacy preservation, names, stable copy/move IDs and failed rename, bidirectional campaign/Endless copies, independent progress, interrupted copy, confirmed move/delete passed.\n";
}
