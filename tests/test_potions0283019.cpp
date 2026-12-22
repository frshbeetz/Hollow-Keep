#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <fstream>
#include <iostream>
static int potion(int a){for(int i=0;i<ItemCount;i++)if(potionIndex(i)==a)return i;assert(false);return -1;}
static void press(int id){ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==id){ui.selected=i;action('a');return;}assert(false);}
static void migration(){
 fsReady=true;resetRuntime();LittleFS.files.clear();
 for(auto path:{"hk-native-a.bin","hk-endless-a.bin","hk-f-00003039-1-0.bin"}){
  std::ifstream f(std::string("tests/legacy0282/")+path,std::ios::binary);assert(f);
  LittleFS.files[std::string("/")+path]=std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
 }
 auto before=LittleFS.files;assert(loadState());auto &g=game.g;
 auto &c=g.copies[g.party[3].copies[0]-1];assert(!strcmp(c.name,"Basilisk Bow")&&c.level[7]==1&&c.kills==17&&!c.coatUses);
 assert(game.doseCount(potion(0))==g.inventory[potion(0)]&&!g.inventory[itemId("Empty flask")]);
 assert(before==LittleFS.files);
 resetRuntime();engine.depth=1;assert(loadState()&&endless.depth==2&&g.legacyDepthBoundary==1&&g.used[5]);
 gameLoaded=true;travelAction(-1);assert(endless.depth==1&&g.used[4]);travelAction(1);assert(endless.depth==2&&g.used[5]);
 returnTitle();std::cout<<"Unmodified 0282 records: campaign identity, full potions, floor archives and revised depth boundary preserved.\n";
}
static void doses(){
 resetRuntime();auto &g=game.g;int flask=itemId("Empty flask"),acid=potion(13);
 assert(game.add(0)&&game.equip(0,0)&&game.add(4)&&game.equip(4,3));int k=g.party[0].copies[0]-1;assert(k>=0);auto &c=g.copies[k];
 assert(game.add(acid,2));assert(!game.coatWeapon(acid,k,4));game.identify(acid);
 assert(game.coatWeapon(acid,k,4)&&c.coatUses==6&&c.coating==14&&game.doseCount(acid,3)==1&&game.doseCount(acid,4)==1);
 assert(game.coatWeapon(acid,k,3)&&game.doseCount(acid,2)==1);
 assert(game.coatWeapon(acid,k,2)&&game.doseCount(acid,1)==1);
 assert(game.coatWeapon(acid,k,1)&&g.inventory[flask]==1&&g.inventory[acid]==1);
 assert(game.coatWeapon(acid,k,4)&&game.doseCount(acid,3)==1&&!game.doseCount(acid,4));
 assert(!game.sell(acid)&&!game.take(acid));
 ui.go(Inventory);ui.build();bool row=false;for(int i=0;i<ui.n;i++)if(ui.rows[i].id==acid){assert(ui.rows[i].dose==3&&strstr(ui.rows[i].label,"3/4"));row=true;}assert(row);
 // Explicit fractional cure/heal test data for generic fractions, though only hostile potions may be coated.
 int heal=potion(0);g.party[0].hp=1;g.party[0].maxhp=100;g.partial[0][0]=1;assert(game.supply(heal,0,1)&&g.party[0].hp==4);
 int cure=potion(7);assert(game.add(cure));g.partial[7][0]=1;g.party[0].poison=g.party[0].blind=g.party[0].paralyzed=g.party[0].curse=2;
 assert(game.supply(cure,0,1)&&!g.party[0].poison&&!g.party[0].blind&&!g.party[0].paralyzed&&!g.party[0].curse);
 auto count=g.inventory[flask];g.inventory[flask]=999;assert(!game.supply(acid,0,3)&&game.doseCount(acid,3)==1);g.inventory[flask]=count;
 assert(saveState()&&loadState());assert(game.doseCount(acid,3)==1&&g.copies[k].coatUses==6&&g.copies[k].coating==14);
 // Encoder may write malformed synthetic state; decoder must reject it even with a valid checksum.
 { std::vector<uint8_t> bytes(recordSize(g));State state;GameData check;uint32_t seq;
   g.partial[13][0]=999;assert(encodeGame(engine,game,3,bytes.data())==bytes.size());assert(!decodeGame(bytes.data(),bytes.size(),state,check,seq));g.partial[13][0]=0;
   g.copies[k].coatUses=7;assert(encodeGame(engine,game,3,bytes.data())==bytes.size());assert(!decodeGame(bytes.data(),bytes.size(),state,check,seq));g.copies[k].coatUses=6;
 }
 assert(game.add(acid));ui.go(Inventory);ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==acid&&ui.rows[i].dose==4){ui.selected=i;break;}action('a');assert(ui.view==PotionMode);press(2);assert(ui.view==CoatWeapon);press(k);assert(ui.view==CoatConfirm);press(0);assert(game.doseCount(acid,4)==1);press(k);press(1);assert(game.doseCount(acid,3)==2);
 // Test individual weapon uses: force hit or miss using extreme AC; natural rolls can override.
 auto &p=g.party[0]; auto &bow=g.party[3];int b=bow.copies[0]-1;assert(b>=0&&items[bow.weapon].reach==2);
 assert(game.coatWeapon(acid,b,3));
 Foe foe={0,100000,100000,0};foe.ac=10000;
 int misses=0;while(g.copies[b].coatUses){int prior=g.copies[b].coatUses;int d=game.strike(bow,foe);misses+=!d;assert(g.copies[b].coatUses==prior-1);}assert(misses>0&&!g.copies[b].coating);
 for(int i=0;i<30&&g.copies[k].coatUses;i++){int prior=g.copies[k].coatUses;int d=game.strike(p,foe);assert(g.copies[k].coatUses==prior-(d>0));}
 foe.ac=-10000;for(int i=0;i<100&&g.copies[k].coatUses;i++){int prior=g.copies[k].coatUses;int d=game.strike(p,foe);assert(g.copies[k].coatUses==prior-(d>0));}assert(!g.copies[k].coatUses&&!g.copies[k].coating);
 int qty=g.inventory[flask];assert(game.add(acid));g.town=0;game.actor=0;game.nfoes=1;game.foes[0]={0,1000,1000,0};
 assert(!game.coatWeapon(acid,b,4));assert(game.coatWeapon(acid,k,4)&&game.actor==1);auto partial=game.doseCount(acid,3);
 assert(game.toss(acid,0,3)&&g.inventory[flask]==qty&&game.doseCount(acid,3)==partial-1);
 std::cout<<"Quarter inventory, exact selection/cancel, cure, capacity, save/load, ranged and melee expenditure and thrown flask passed.\n";
}
static void fountains(){
 resetRuntime();auto &g=game.g;int flask=itemId("Empty flask"),id=-1;
 for(int i=0;i<engine.featureCount;i++)if(!strcmp(engine.featureData[i].kind,"Fountain")){id=i;break;}assert(id>=0);
 auto f=engine.featureData[id];engine.s.l=f.at.l;engine.s.x=f.at.x;engine.s.y=f.at.y;g.town=0;
 int liquid=game.fountainPotion(id);assert(liquid>=0);
 ui.go(Interact);press(id);assert(ui.view==FountainConfirm&&!g.used[id]);press(0);assert(ui.view==Interact&&!g.used[id]);press(id);press(1);assert(ui.view==Targets);action('b');assert(ui.view==FountainConfirm&&!g.used[id]);action('b');
 assert(game.add(flask,2));auto count=g.inventory[liquid];g.inventory[liquid]=999;assert(!game.bottleFountain(id)&&g.inventory[flask]==2&&!g.used[id]);g.inventory[liquid]=count;
 assert(saveState()&&loadState()&&game.fountainPotion(id)==liquid);ui.go(Interact);press(id);assert(g.used[id]&&g.inventory[flask]==1&&g.inventory[liquid]==count+1);assert(!game.bottleFountain(id));
 assert(saveState()&&loadState()&&g.used[id]&&!game.bottleFountain(id));
 // Direct drinking has no flask and identifies the fixed liquid.
 g.used[id]=0;g.inventory[flask]=0;ui.go(Interact);press(id);press(1);press(0);assert(g.used[id]&&!game.unknown(liquid)&&!g.inventory[flask]);
 std::cout<<"Fountain stable liquid, two-stage cancellation, capacity, bottling, identification and saved depletion passed.\n";
}
static void art(){
 resetRuntime();display.fillScreen(GxEPD_WHITE);display.captureText=true;display.printed.clear();farewellScene();
 int black=0;for(int y=0;y<300;y++)for(int x=0;x<400;x++)if(display.pixels[y][x]==GxEPD_BLACK){assert(y>=34&&y<258);black++;}
 assert(black>10000&&black<60000);bool safe=false;for(auto &s:display.printed)safe|=s=="Safe to power off.";assert(safe);
 ui.go(MemoryStatus);assert(!strcmp(screenTitle(),"System Status"));
 std::cout<<"Native 400x224 bitmap rendered inside panel, safe-off text and System Status heading passed.\n";
}
int main(){migration();doses();fountains();art();}
