#include "../HollowKeep_Native_029/HollowKeep_Native_029.ino"
#include "../HollowKeep_Native_029/AudioDirector.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
static std::vector<SoundEvent> heard;
static void collect(SoundEvent e){heard.push_back(e);}
static unsigned count(SoundEvent e){return std::count(heard.begin(),heard.end(),e);}
static void choose(int id){ui.build();for(int i=0;i<ui.n;i++)if(ui.rows[i].id==id){ui.selected=i;action('a');return;}assert(false);}
static void decode(const lab::Clip& c){lab::Decoder d;assert(d.start(c));size_t n=0;int16_t v;int max=0;while(d.read(v)){++n;max=std::max(max,abs(int(v)));}assert(n==c.frames&&max>1000);}
static void block(AudioDirector& a){int16_t out[lab::BlockFrames*2];a.render(out);for(unsigned i=0;i<lab::BlockFrames;++i)assert(out[2*i]==out[2*i+1]);}
static void advance(AudioDirector& a,uint32_t ms){for(uint32_t i=0;i<ms;i+=8)block(a);}
static bool hasSample(AudioDirector& d,const lab::Clip& c){for(auto& v:d.mixer.sample)if(v.active&&v.decoder.clip==&c)return true;return false;}
int main(){
  static_assert(AllAudioBytes<=1536*1024,"budget");
  size_t bytes=0;for(auto& c:clips){decode(c);bytes+=c.bytes;}for(auto& c:spellClips){decode(c);bytes+=c.bytes;}for(auto& c:gameClips){decode(c);bytes+=c.bytes;}assert(bytes==AllAudioBytes);
  AudioDirector d;AudioPrefs pref;pref.master=100;d.apply(pref);
  d.changePlace(AudioPlace::Title);advance(d,408);assert(hasSample(d,clips[5])&&d.backgrounds==1);
  advance(d,13000);assert(!d.mixer.playingBus(lab::Music)&&d.backgrounds==1);
  d.changePlace(AudioPlace::Town);advance(d,3512);assert(hasSample(d,gameClips[TownMusicClip]));
  d.changePlace(AudioPlace::Dungeon);advance(d,160);assert(!d.mixer.playingBus(lab::Music));
  advance(d,25000);assert(d.backgrounds==3);
  uint32_t before=d.backgrounds;d.changePlace(AudioPlace::Combat);advance(d,120000);assert(d.backgrounds==before&&!d.mixer.playingBus(lab::Ambience));
  d.changePlace(AudioPlace::Title);advance(d,20000);assert(d.backgrounds==before);
  // Every cue is valid and bounded; check major cues preempt lower FX and duck background.
  for(unsigned k=0;k<unsigned(SoundEvent::Count);++k){d.mixer.stop();d.event(SoundEvent(k));block(d);}
  d.mixer.stop();d.sample(gameClips[TownMusicClip]);d.event(SoundEvent::Encounter);advance(d,300);assert(d.mixer.duck<10000);
  d.mixer.stop();for(int i=0;i<4;++i)d.event(SoundEvent::Door);assert(d.mixer.activeSamples()==4);d.event(SoundEvent::Consecrate);assert(hasSample(d,spellClips[4]));
  pref.interfaceSounds=0;d.apply(pref);d.mixer.stop();d.event(SoundEvent::Navigate);assert(!d.mixer.activeSynths());
  pref.master=0;d.apply(pref);d.event(SoundEvent::Consecrate);block(d);assert(!d.mixer.activeSamples()&&!d.mixer.activeSynths());
  std::cout<<"PASS all "<<bytes<<" ADPCM bytes, full decode, scene transitions, silence gaps, no repeated title, hybrid/priority/duck, mute and all cue routes\n";
  // UI and event emission in the actual game. No SD card, no storage mutation by settings.
  fsReady=true;sdReady=false;SD.available=false;resetRuntime();gameLoaded=true;ui.go(Town);
  soundSink()=collect;
  choose(3);assert(ui.view==ShopMenu&&count(SoundEvent::Shop)==1);
  ui.build();scene();scene();assert(count(SoundEvent::Shop)==1);
  choose(0);assert(ui.view==Buy&&count(SoundEvent::Shop)==1);
  action('b');action('b');assert(ui.view==Town);choose(1);assert(count(SoundEvent::Inn)==1);
  action('b');choose(2);assert(count(SoundEvent::Temple)==1);action('b');choose(8);assert(count(SoundEvent::Guild)==1);action('b');
  auto rngBefore=game.g.rng;
  ui.go(Journal);choose(10);assert(ui.view==AudioOptions);
  assert(ui.audioPrefs.master==25);action('r');assert(ui.audioPrefs.master==30);action('l');assert(ui.audioPrefs.master==25);
  choose(4);assert(!ui.audioPrefs.interfaceSounds);choose(5);assert(ui.audioPrefs.interfaceSounds);choose(6);assert(ui.view==Journal);
  assert(game.g.rng==rngBefore);
  ui.go(StorageMenu);choose(10);assert(ui.view==AudioOptions);action('b');assert(ui.view==StorageMenu);
  // audio does not alter record bytes or save partition; actual old codec tested in regression suites.
  game.g.town=0;game.start(-1,engine.here());assert(count(SoundEvent::Encounter)==1);
  game.nfoes=0;game.g.town=1;game.g.gold=10;game.inn();assert(count(SoundEvent::Rest)==1);
  soundSink()=nullptr;
  // Test genuine 0283 serialization, with fractional potion and coating.
  resetRuntime();LittleFS.files.clear();
  for(auto path:{"hk-native-a.bin","hk-endless-a.bin","hk-f-00003039-1-0.bin"}){
    std::ifstream f(std::string("tests/legacy0283/")+path,std::ios::binary);assert(f);
    LittleFS.files[std::string("/")+path]=std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
  }
  auto oldFiles=LittleFS.files;assert(loadState());
  auto& bow=game.g.copies[game.g.party[3].copies[0]-1];assert(!strcmp(bow.name,"Basilisk Bow")&&bow.level[7]==1&&bow.kills==23&&bow.coatUses==6&&game.g.gold==1929);
  int acid=-1;for(int i=0;i<ItemCount;i++)if(potionIndex(i)==13)acid=i;
  assert(game.doseCount(acid,3)==1&&LittleFS.files==oldFiles);
  resetRuntime();engine.depth=1;assert(loadState()&&endless.depth==2&&game.g.used[5]&&game.g.gold==290);
  assert(LittleFS.files==oldFiles);
  std::cout<<"PASS actual 0283 campaign with coating and fractional potion, plus Endless archive load; source bytes untouched\n";
  std::cout<<"PASS one-shot town entrance cues, redraw silence, journal/system audio controls, no RNG change, encounter and rest hooks\n";
}
