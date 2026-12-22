#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <iostream>
#include <fstream>
#include <set>
static void select(int id){ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==id){ui.selected=i;return;}assert(false);}
static void press(int id){select(id);action('a');}
static void reg(int a,unsigned v){Wire.gaugeRegs[a]=v>>8;Wire.gaugeRegs[a+1]=v&255;}
static void batteryCases(){
 Wire.gaugePresent=true;reg(8,0x12);reg(2,51200);reg(4,50*256);reg(0x16,12);
 BatteryMonitor monitor;monitor.poll(0);assert(monitor.valid&&!monitor.charging);monitor.poll(30000);assert(monitor.charging);
 reg(0x16,4);monitor.poll(60000);assert(monitor.charging);
 reg(0x16,0xfff0);monitor.poll(90000);assert(monitor.charging);monitor.poll(120000);assert(!monitor.charging);
 Wire.gaugePresent=false;monitor.poll(150000);assert(!monitor.valid&&!monitor.rateValid&&!monitor.charging);
}
static void generation(){
 Engine e;Game g(e);EndlessWorld a,b;int alt=0,books=0,dark=0,oldCount=0,newCount=0;
 std::set<std::string> lore;
 for(unsigned seed=1;seed<=25;seed++)for(unsigned d=1;d<=40;d++){
  a.prepare(seed,d);oldCount+=a.fn;b.prepare(seed,d,true);a.prepare(seed,d,true);newCount+=a.fn;
  assert(a.floor.validate()&&a.fn==b.fn&&a.cn==b.cn);
  assert(!memcmp(a.floor.cells,b.floor.cells,sizeof(a.floor.cells))&&!memcmp(a.darkMask,b.darkMask,sizeof(a.darkMask)));
  a.freshFloor(g);bool seen[H][W]={};int q[H*W],head=0,tail=0;auto s=e.s;
  q[tail++]=s.y*W+s.x;seen[s.y][s.x]=true;
  while(head<tail){int pos=q[head++],x=pos%W,y=pos/W;for(int k=0;k<4;k++){int xx=x+dx[k],yy=y+dy[k];if(!e.blocked(xx,yy)&&!seen[yy][xx]){seen[yy][xx]=true;q[tail++]=yy*W+xx;}}}
  for(int i=0;i<a.fn;i++){
   auto f=a.fixtures[i];assert(eq(f.at,b.fixtures[i].at)&&!strcmp(f.text,b.fixtures[i].text));assert(seen[f.at.y][f.at.x]);
   for(int j=0;j<i;j++)assert(abs(f.at.x-a.fixtures[j].at.x)>1||abs(f.at.y-a.fixtures[j].at.y)>1);
   alt+=!strcmp(f.kind,"Altar");books+=!strcmp(f.kind,"Bookshelf");
   if(!strcmp(f.kind,"Inscription"))lore.insert(f.text);
  }
  for(int i=0;i<a.en;i++)assert(seen[a.foes[i].at.y][a.foes[i].at.x]);
  for(int i=0;i<a.cn;i++){bool found=false;for(auto f:e.fixtures())found|=!strcmp(f.kind,"Chest")&&eq(f.at,a.loot[i].at);assert(found);}
  if(d%10==0){assert(!a.canLift(g));g.g.defeated[a.en-1]=1;assert(a.canLift(g));}
  bool any=false;int count=0;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(a.darkMask[y][x]){count++;if(!any){e.s.x=x;e.s.y=y;e.s.torch=0;assert(e.dark());e.s.torch=3;assert(!e.dark());any=true;}}
  dark+=any; if(any)assert(count>=1&&count<=22);
 }
 std::cout<<"Revised 1000 floors: "<<alt<<" altars, "<<books<<" bookshelves, "<<dark<<" dark floors, "<<lore.size()<<" inscriptions; old/new fixture totals "<<oldCount<<"/"<<newCount<<"\n";
 assert(alt>=160&&alt<=300&&books>150&&dark>300&&lore.size()==18&&newCount<oldCount);
}
static void migration(){
 fsReady=true;resetRuntime();LittleFS.files.clear();
 for(auto path:{"hk-native-a.bin","hk-native-b.bin","hk-endless-a.bin","hk-f-00003039-1-0.bin"}){
  std::ifstream f(std::string("tests/legacy0281/")+path,std::ios::binary);assert(f);
  LittleFS.files[std::string("/")+path]=std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
 }
 auto old=LittleFS.files;assert(loadState());auto &g=game.g;assert(!strcmp(g.copies[g.party[3].copies[0]-1].name,"Basilisk Bow"));assert(old==LittleFS.files);
 resetRuntime();engine.depth=1;assert(loadState());gameLoaded=true;assert(g.legacyDepthBoundary==3&&endless.depth==2&&g.used[5]&&g.chest[1]==3);
 EndlessWorld legacy;legacy.prepare(12345,2);assert(legacy.fn==endless.fn);for(int i=0;i<legacy.fn;i++)assert(eq(legacy.fixtures[i].at,endless.fixtures[i].at));
 travelAction(-1);assert(endless.depth==1&&g.used[4]&&g.chest[0]==8);travelAction(1);assert(endless.depth==2&&g.used[5]&&g.chest[1]==3);
 travelAction(1);assert(endless.depth==3&&g.legacyDepthBoundary==3);EndlessWorld revised;revised.prepare(12345,3,true);assert(endless.fn==revised.fn);
 auto n=endless.fn;g.used[2]=1;assert(saveState());returnTitle();resetRuntime();engine.depth=1;assert(loadState()&&endless.depth==3&&endless.fn==n&&g.used[2]&&g.legacyDepthBoundary==3);
 gameLoaded=true;travelAction(-1);assert(endless.depth==2&&g.used[5]);travelAction(1);assert(endless.depth==3&&g.used[2]);
 returnTitle(); assert(copyManaged(0,1,-1));assert(loadManaged(-1,1)&&g.legacyDepthBoundary==3&&endless.depth==3);returnTitle();sdReady=SD.available=true;assert(copyManaged(0,1,1));assert(loadManaged(1,1)&&g.legacyDepthBoundary==3&&endless.depth==3);returnTitle();
 std::cout<<"Real 0281 records, legacy depth revisits, revised depth persistence and managed copy passed.\n";
}
static void interactions(){
 resetRuntime();auto &g=game.g;
 ui.go(Sell);int id=itemId("Bandage");select(id);auto cash=g.gold,n=g.inventory[id];assert(strstr(ui.rows[ui.selected].label," G"));action('a');assert(ui.view==SellConfirm&&g.gold==cash&&g.inventory[id]==n);action('b');assert(ui.view==Sell&&g.inventory[id]==n);
 press(id);press(0);assert(g.gold==cash&&g.inventory[id]==n);press(id);press(1);assert(g.gold==cash+items[id].price/2&&g.inventory[id]==n-1);
 // Named copy sale uses the exact chosen identity.
 int sword=itemId("Sword");if(sword<0)sword=4;assert(game.add(sword)&&game.add(sword));int first=-1,last=-1;for(int k=0;k<g.copies.size;k++)if(g.copies[k].where==1&&g.copies[k].type==sword){if(first<0)first=k;last=k;}assert(first>=0&&last!=first);
 strcpy(g.copies[last].name,"Chosen Blade");ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].copy==last){ui.selected=i;break;}action('a');assert(ui.view==SellConfirm);press(1);assert(g.copies[last].where==2&&g.copies[first].where==1);
 // Known mana potion across diagonal grid.
 int mana=itemId("Mana potion");assert(game.add(mana));game.identify(mana);g.party[2].mp=0;g.party[1].mp=0;
 g.town=0;game.nfoes=1;game.foes[0]={0,100,100,0};game.actor=2;ui.source=mana;ui.operation=1;ui.go(Targets);ui.selected=1;ui.build();assert(ui.rows[0].enabled&&ui.rows[3].enabled);
 ui.action('l');assert(ui.selected==0);auto qty=g.inventory[mana];ui.action('a');assert(g.inventory[mana]==qty&&game.actor==2&&strstr(game.msg,"no MP pool"));ui.action('s');assert(ui.selected==2);ui.action('a');assert(g.inventory[mana]==qty-1&&g.party[2].mp>0);
 game.nfoes=0;g.town=0; int shrine=-1;for(int i=0;i<engine.featureCount;i++)if(!strcmp(engine.featureData[i].kind,"Shrine")){shrine=i;break;}assert(shrine>=0);
 g.party[0].blind=g.party[0].poison=g.party[0].paralyzed=g.party[0].curse=1;g.party[3].hp=0;g.party[3].blind=1;game.fixture(shrine);assert(!g.party[0].blind&&!g.party[0].poison&&!g.party[0].paralyzed&&g.party[0].curse&&g.party[3].blind);
 int restore=spellId("Restore");game.learn(g.party[1],restore);g.party[1].mp=g.party[1].maxmp=30;g.party[0].hp=1;g.party[0].blind=1;assert(game.cast(1,restore,0));assert(strstr(game.msg,"Aldric")&&strstr(game.msg,"Heals")&&strstr(game.msg,"Sight restored"));
 // Four spent art states are driven by saved flags.
 Feature f[4]={{{0,1,8},-1,"Mushroom patch","",{}},{{0,2,8},-1,"Crystal formation","",{}},{{0,3,8},-1,"Alchemy table","",{}},{{0,4,8},-1,"Bookshelf","", {}}};
 engine.featureData=f;engine.featureCount=4;
 const char* expected[]={"Mushroom picked","Crystal broken","Alchemy empty","Bookshelf empty"};
 for(int i=0;i<4;i++){g.used[i]=0;assert(!strcmp(engine.featureArt(f[i]),f[i].kind));g.used[i]=1;assert(!strcmp(engine.featureArt(f[i]),expected[i]));assert(findArt(artTable,sizeof(artTable)/sizeof(Art),expected[i]));}
 engine.featureData=features;engine.featureCount=FeatureCount;
 // Slot animation must resolve one wager, including inadequate funds.
 g.gold=4;ui.go(Slots);press(0);assert(g.gold==4&&strstr(game.msg,"5 gold"));g.gold=5;display.captureText=true;display.printed.clear();press(0);assert(ui.view==Slots);bool spun=false;for(auto &t:display.printed)spun|=t=="Spinning...";assert(spun&&(g.gold==0||g.gold==5||g.gold==10||g.gold==15||g.gold==100));
 std::cout<<"Sale confirmation/cancel/identity, mana targeting, shrine, spell feedback, four art states and slot reveal passed.\n";
}
static void shutdownCases(){
 resetRuntime();fsReady=true;gameLoaded=true;assert(saveState());ui.go(Title);press(6);assert(ui.view==ShutdownConfirm);press(0);assert(ui.view==Title&&!shutDown);
 press(6);LittleFS.writeBudget=0;press(1);assert(!shutDown&&fsReady&&gameLoaded);LittleFS.writeBudget=-1;
 press(1);assert(shutDown&&!fsReady&&!gameLoaded&&ui.view==Farewell&&LittleFS.endCalls>0);action('a');assert(ui.view==Farewell);
 shutDown=false;resetRuntime();fsReady=sdReady=SD.available=true;ui.go(Title);unsigned ends=SD.endCalls;press(6);press(1);assert(shutDown&&SD.endCalls==ends+1&&!sdReady);
 std::cout<<"Shutdown cancel, failed-save guard, successful farewell and input lock passed.\n";
}
int main(){batteryCases();generation();migration();interactions();shutdownCases();}
