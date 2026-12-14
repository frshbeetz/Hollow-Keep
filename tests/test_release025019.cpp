#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
static void choose(int id){ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==id&&ui.rows[i].enabled){ui.selected=i;action('a');return;}assert(false);}
static void partitionCheck(){
 std::ifstream f("HollowKeep_Native_0281/partitions.csv");assert(f);std::string line;unsigned long end=0x9000;int count=0,apps=0,filesystems=0,boot=0;
 while(std::getline(f,line)){if(line.empty()||line[0]=='#')continue;std::stringstream ss(line);std::string name,type,sub,offset,size;assert(std::getline(ss,name,','));assert(std::getline(ss,type,','));assert(std::getline(ss,sub,','));assert(std::getline(ss,offset,','));assert(std::getline(ss,size,','));auto at=std::stoul(offset,nullptr,0),n=std::stoul(size,nullptr,0);assert(at>=end&&n&&at%4096==0&&n%4096==0&&at+n<=0x800000);end=at+n;count++;if(type=="app"){apps++;assert(name=="app0"&&sub=="ota_0"&&at==0x10000&&n==0x760000);}if(name=="otadata"){boot++;assert(at==0xe000&&n==0x2000&&sub=="ota");}if(name=="spiffs"){filesystems++;assert(type=="data"&&sub=="spiffs"&&at==0x770000&&n==0x80000);}}
 assert(count==5&&apps==1&&filesystems==1&&boot==1&&end==0x800000);
}
int main(){
 partitionCheck();fsReady=sdReady=SD.available=true;resetRuntime();gameLoaded=true;ui.go(Town);ui.build();assert(ui.n==8&&ui.rows[4].id==4&&ui.rows[6].id==8&&ui.rows[7].id==6);choose(4);choose(0);assert(ui.view==Party);action('b');assert(ui.view==LodgingsVisit);choose(1);assert(ui.view==Inventory);action('b');assert(ui.view==LodgingsVisit);action('b');assert(ui.view==Town);choose(8);assert(ui.view==Guild);action('b');assert(ui.view==Town);
 game.g.gold=1234;game.g.won=1;assert(game.recruitReserve(1,"Reserve"));assert(saveState());returnTitle();assert(copyManaged(0,0,1));assert(createManaged(true,1,"Existing Endless"));game.g.town=0;game.g.chest[0]=8;travelAction(1);assert(endless.depth==2);assert(saveState());returnTitle();
 // Simulated destructive internal upgrade. SD directories and bytes stay intact.
 auto sdBefore=SD.files;auto dirs=SD.dirs;LittleFS.files.clear();fsReady=false;resetRuntime();ui.go(Title);scanSaves();assert(!ui.mainSaved&&!ui.endlessSaved);assert(SD.files==sdBefore&&SD.dirs==dirs);assert(loadManaged(1,0)&&game.g.won&&game.g.gold==1234&&!strcmp(game.g.reserve[0].name,"Reserve"));returnTitle();assert(loadManaged(2,1)&&endless.depth==2);travelAction(-1);assert(endless.depth==1&&game.g.chest[0]==8);returnTitle();
 sdBefore=SD.files;storageAction(3);assert(fsReady&&SD.files==sdBefore);auto flash=LittleFS.files;
 ui.resetDraftBook();ui.go(Workshop);choose(0);auto seed=game.g.draft.seed;assert(ui.validDraftBook());assert(!writeDraft("/hk-workshop.bin",false));assert(!archiveTemplate(false,"No Flash","Test"));assert(LittleFS.files==flash);sdReady=SD.available=false;assert(!writeDraft());assert(!archiveTemplate(true,"No SD","Test"));assert(LittleFS.files==flash&&game.g.draft.seed==seed);ui.go(DraftArchive);templateAction(103);assert(ui.view==DraftArchive);sdReady=SD.available=true;assert(writeDraft());assert(SD.exists("/HollowKeep/Adventures/Working.hkdraft"));auto key=archiveTemplate(true,"SD Only","Author");assert(key&&templateCard(key));assert(LittleFS.files==flash);ui.resetDraftBook();assert(loadDraft()&&game.g.draft.seed==seed);refreshTemplates();templateAction(103);assert(ui.view==SaveName&&ui.templateDestCard);action('b');assert(ui.view==DraftArchive);assert(LittleFS.files==flash);
 std::cout<<"Release 025: 512 KiB aligned partition, single application slot and Arduino boot metadata, direct town menus, SD campaign/Endless reload after simulated flash wipe, confirmed initialization isolation, SD-only working draft and archives, absent-card rejection passed\n";
}
