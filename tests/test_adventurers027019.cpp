#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>
#include <vector>
struct ArtSink{std::vector<int> segments;void line(int a,int b,int c,int d){assert(a>=0&&c>=0&&a<=100&&c<=100&&b>=0&&d>=0&&b<=120&&d<=120);segments.insert(segments.end(),{a,b,c,d});}};
static void choose(int id){ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==id&&ui.rows[i].enabled){ui.selected=i;action('a');return;}assert(false);}
static bool printed(const char* s){return std::find(display.printed.begin(),display.printed.end(),s)!=display.printed.end();}
int main(){
 std::set<std::vector<int>> designs;for(int i=1;i<=32;i++){ArtSink a;adventurerPortrait(a,0,0,100,120,i);assert(a.segments.size()>60&&designs.insert(a.segments).second);}assert(designs.size()==32);
 fsReady=sdReady=SD.available=true;resetRuntime();gameLoaded=true;assert(portraitId(game.g.party[0])==1&&portraitId(game.g.party[1])==9&&portraitId(game.g.party[2])==17&&portraitId(game.g.party[3])==29);
 ui.go(Town);choose(8);choose(20);choose(2);strcpy(ui.name,"Selene");action('k');assert(ui.view==PortraitPick&&ui.portraitChoice==17);action('m');action('r');int pick=ui.portraitChoice;action('b');assert(ui.view==CreateName&&!game.g.reserve[0].name[0]);action('k');assert(ui.view==PortraitPick);ui.portraitChoice=pick;action('a');assert(ui.view==Guild&&game.g.reserve[0].portrait==unsigned(pick)&&game.g.reserve[0].role==2&&game.g.reserve[0].level==1);
 choose(4);choose(4);ui.portraitChoice=32;action('a');assert(game.g.reserve[0].portrait==32);choose(1);choose(2);assert(game.g.party[2].portrait==32&&game.g.reserve[0].portrait==17);assert(!strcmp(game.g.reserve[0].name,"Morwen"));
 ui.go(Party);choose(1);assert(ui.view==Ledger);auto& p=game.g.party[1];p.level=2;p.xp=135;p.hp=12;p.mp=2;assert(p.maxmp==3);display.captureText=true;
 for(int tab=0;tab<3;tab++){display.printed.clear();scene();assert(printed("HP 12/16")&&printed("MP 2/3")&&printed("XP 135 / 180")&&printed("45 XP to next level"));assert(display.pixels[130][130]==GxEPD_BLACK&&display.pixels[130][350]==GxEPD_WHITE);assert(ui.ledgerTab==tab);action('r');}display.captureText=false;
 action('x');assert(ui.view==PortraitPick);ui.portraitChoice=12;action('b');assert(ui.view==Ledger&&p.portrait==9);action('x');ui.portraitChoice=12;action('a');assert(ui.view==Ledger&&p.portrait==12);action('s');assert(ui.focus==2);assert(saveState());returnTitle();assert(copyManaged(0,0,1)&&loadManaged(1,0));assert(game.g.party[1].portrait==12&&game.g.party[2].portrait==32&&game.g.reserve[0].portrait==17);returnTitle();
 // Actual v0.2.6.2 generated roster fixture, not a synthetic truncated new envelope.
 std::ifstream f("tests/legacy0262/hk-native-b.bin",std::ios::binary);assert(f);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});assert(bytes.size()==RosterTotal);uint32_t q;State s;GameData old;assert(decodeGame(bytes.data(),bytes.size(),s,old,q));assert(old.gold==2468&&old.won&&portraitId(old.party[3])==29&&old.reserve[0].portrait==1&&old.reserve[0].level==4&&old.reserve[0].copies[2]&&old.recency==0);for(auto& m:old.reserve)assert(m.name[0]);
 // Check that malformed portrait IDs in a checksum-correct envelope are refused.
 static uint8_t record[MaxRecord];size_t actual=encodeGame(engine,game,9,record);uint8_t* at=record+actual-96;put32(at,33);at=record+SaveSize+8;put32(at,crc32(record+SaveSize+12,actual-SaveSize-12)^crc32(record,SaveSize));assert(!decodeGame(record,actual,s,old,q));
 std::cout<<"32 distinct bounded outline portraits; default Elara; creation/cancel/edit; active/reserve swap; HP/MP/XP bars and text on every tab; copy/persistence; real 0262 roster fixture; invalid portrait rejection passed. Save bytes "<<actual<<"\n";
}
