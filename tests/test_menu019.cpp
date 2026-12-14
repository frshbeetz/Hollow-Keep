#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <cassert>
#include <iostream>
void choose(int i){ui.selected=i;action('a');}
int main(){
 fsReady=sdReady=SD.available=true;ui.go(Title);scanSaves();ui.build();assert(!strcmp(ui.rows[0].label,"New main campaign"));choose(0);assert(gameLoaded&&ui.view==Town);game.g.gold=123;assert(saveState());
 choose(2);assert(ui.view==TempleMenu);choose(0);assert(ui.view==Temple);ui.build();for(int i=0;i<4;i++)assert(!ui.rows[i].enabled);action('b');choose(2);assert(ui.view==IdentifyShop);action('b');action('b');assert(ui.view==Town);
 choose(3);assert(ui.view==ShopMenu);choose(0);assert(ui.view==Buy);action('b');assert(ui.view==ShopMenu);action('b');assert(ui.view==Town);
 choose(0);assert(ui.view==Explore);engine.s.x=1;engine.s.y=8;action('j');assert(ui.view==Journal);choose(6);assert(ui.view==CodexCategory);action('b');assert(ui.view==Journal);choose(1);assert(ui.view==Ledger);action('b');assert(ui.view==Journal);choose(8);assert(ui.view==Title&&!gameLoaded);
 choose(1);assert(ui.view==Expeditions);choose(1);assert(gameLoaded&&engine.depth==1&&ui.view==Town);game.g.gold=77;game.g.town=0;game.g.chest[0]=8;travelAction(1);assert(engine.depth==2);travelAction(-1);assert(game.g.chest[0]==8);game.g.town=1;ui.go(Town);choose(7);choose(1);assert(ui.view==Title&&!gameLoaded);
 choose(0);assert(!engine.depth&&game.g.gold==123&&!game.g.town&&ui.view==Explore);action('j');choose(8);choose(1);assert(engine.depth==1&&game.g.gold==77);choose(7);choose(1);choose(2);assert(ui.view==Workshop);choose(0);assert(game.g.draft.validate());auto seed=game.g.draft.seed;choose(4);choose(9);choose(2);assert(game.g.draft.seed==seed&&game.g.draft.validate());choose(9);
 LittleFS.files["/unrelated.txt"]={42};choose(4);choose(3);assert(ui.view==ResetConfirm);choose(0);assert(ui.view==StorageMenu&&LittleFS.files.count("/hk-native-a.bin"));choose(3);auto preserved=LittleFS.files;choose(1);assert(ui.view==StorageMenu&&LittleFS.files==preserved);assert(resetSaves());assert(ui.view==Title&&!gameLoaded&&LittleFS.files.size()==1&&LittleFS.files.count("/unrelated.txt"));ui.build();assert(!strcmp(ui.rows[0].label,"New main campaign"));choose(0);assert(game.g.gold==60&&game.g.town&&ui.view==Town);choose(7);choose(1);ui.build();assert(strstr(ui.rows[0].label,"Continue Campaign"));scanSaves();assert(ui.mainSaved&&!ui.endlessSaved);choose(0);assert(gameLoaded&&ui.view==Town);
 std::cout<<"Title routes, journal, nested town menus, independent saves, draft storage, confirmed selective reset passed\n";
}
