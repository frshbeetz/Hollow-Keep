#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <iostream>
int main(){
 fsReady=sdReady=SD.available=true;
 ui.go(Title);ui.build();assert(!strcmp(ui.rows[3].label,"Save Manager"));assert(!strcmp(ui.rows[4].label,"System"));
 ui.selected=4;action('a');assert(ui.view==StorageMenu);ui.build();assert(!strcmp(ui.rows[ui.n-1].label,"Main Menu"));for(int i=0;i<ui.n;i++)assert(strcmp(ui.rows[i].label,"SD expeditions"));action('b');assert(ui.view==Title);
 resetRuntime();assert(saveState());returnTitle();assert(copyManaged(0,0,-1));assert(copyManaged(0,0,1));
 ui.go(Title);ui.selected=3;action('a');assert(ui.view==SaveManager);assert(ui.columns()==2);ui.build();assert(ui.managedValid[0]&&ui.managedValid[2]&&ui.managedValid[3]);
 action('s');assert(ui.selected==2);action('r');assert(ui.selected==3);scene();action('a');assert(ui.view==SaveDetail);ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==83){ui.selected=i;break;}action('a');assert(ui.view==SaveName);
 ui.name[0]=0;action('a');assert(!strcmp(ui.name,"Q"));action('r');action('a');assert(!strcmp(ui.name,"QW"));action('x');assert(!strcmp(ui.name,"Q"));action('m');assert(!strcmp(ui.name,"Q "));action('w');assert(ui.keyRow==4);ui.keyCol=0;action('a');assert(ui.lowerKeys);action('s');action('a');assert(!strcmp(ui.name,"Q q"));
 // Bound appends and ensure a NUL terminator remains at capacity.
 for(int i=0;i<40;i++)action('a');assert(strlen(ui.name)==32);action('b');assert(ui.view==SaveDetail);char name[33];uint32_t q;managedName(1,0,name,q);assert(!strcmp(name,"Campaign"));
 ui.go(SaveName);strcpy(ui.name,"New name");ui.keyRow=4;ui.keyCol=4;action('a');assert(ui.view==SaveDetail);managedName(1,0,name,q);assert(!strcmp(name,"New name"));
 action('b');assert(ui.view==SaveManager);action('b');assert(ui.view==Title);
 for(int i=2;i<=8;i++){assert(copyManaged(0,0,i));assert(copyManaged(0,0,-i));}assert(freeManagedDestination(true)==9&&freeManagedDestination(false)==-9);assert(copyManaged(0,0,100));
 // Read a p3-style 24-byte name record, then upgrade it without touching game data.
 uint8_t old[24]={};uint8_t* out=old;put32(out,100);memcpy(old+4,"Old p3 name",11);out=old+20;put32(out,crc32(old,20));SD.files["/HollowKeep/Saves/100/name-c-b"]={old,old+24};managedName(100,0,name,q);assert(!strcmp(name,"Old p3 name")&&q==100);
 assert(renameManaged(100,0,"12345678901234567890123456789012"));managedName(100,0,name,q);assert(strlen(name)==32);
 managerAction(51);int seen=0;bool found=false;while(true){for(int i=0;i<ui.managedCount;i++)if(ui.managedValid[i]){seen++;found|=ui.managedLocations[i]==100;}if(!ui.managedNext)break;action('m');}assert(seen==18&&found);assert(selectManagedRoute(100,0)&&ui.managedLocations[ui.managedIndex]==100);action('x');assert(ui.managedPrev&&ui.managedNext);assert(loadManaged(100,0));returnTitle();

 std::cout<<"Interface 0.2.5: direct manager/system routing, tile navigation across pages, keyboard selection, case, space, backspace, 32-character name, p3 name compatibility, cancellation, 18 saves, sparse discovery, previous/next page, and Done persistence passed.\n";
}
