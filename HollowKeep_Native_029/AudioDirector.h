#pragma once
#include "AudioEvents.h"
#include "GameAudioBank.h"
namespace hk {
class AudioDirector {
public:
  lab::Mixer mixer;
  AudioPrefs prefs;
  AudioPlace place=AudioPlace::Silent;
  uint32_t now=0,nextBg=0,random=0x8c831b71u;
  uint32_t lastUI=0;bool haveUI=false,playedTitle=false;
  uint32_t events=0,backgrounds=0;
  void apply(const AudioPrefs& p){
    if(!p.valid())return;
    prefs=p;mixer.master=p.master;mixer.bus[lab::Music]=p.music;mixer.bus[lab::Effects]=p.effects;mixer.bus[lab::Ambience]=p.ambience;
    if(!p.master)mixer.stop();
    if(!p.music)mixer.releaseBus(lab::Music);
    if(!p.ambience)mixer.releaseBus(lab::Ambience);
  }
  uint32_t interval(uint32_t min,uint32_t span){return min+lab::randomWord(random)%span;}
  void changePlace(AudioPlace p){
    if(p==place)return;
    mixer.releaseBus(lab::Music);mixer.releaseBus(lab::Ambience);
    place=p;
    if(p==AudioPlace::Title&&!playedTitle){nextBg=now+400;playedTitle=true;titlePending=true;}
    else {titlePending=false;nextBg=now+(p==AudioPlace::Town?3500:interval(9000,15000));}
  }
  bool titlePending=false;
  bool sample(const lab::Clip& c,uint8_t gain=100,uint8_t pri=1,bool vary=false){
    mixer.vary=vary;bool ok=mixer.play(c,gain,pri);mixer.vary=false;return ok;
  }
  bool hybrid(unsigned spell,unsigned synth,uint8_t pri=2){
    bool ok=sample(spellClips[spell],100,pri);
    if(ok)mixer.effect(synth,28);
    return ok;
  }
  void event(SoundEvent e){
    ++events;
    if(!prefs.master||!prefs.effects)return;
    using E=SoundEvent;
    switch(e){
      case E::Navigate:case E::Confirm:
        if(prefs.interfaceSounds&&(!haveUI||uint32_t(now-lastUI)>=55)){
          mixer.effect(e==E::Navigate?lab::SharpClick:lab::WoodClick,e==E::Navigate?52:70);
          lastUI=now;haveUI=true;
        }break;
      case E::Shop:sample(gameClips[ShopClip],100,2);break;
      case E::Inn:sample(gameClips[InnClip],100,2);break;
      case E::Temple:sample(gameClips[TempleClip],80,2);break;
      case E::Guild:sample(gameClips[GuildClip],100,2);break;
      case E::Lodgings:sample(gameClips[HearthClip],92,2);break;
      case E::Gate:sample(gameClips[StoneClip],85,2,true);break;
      case E::Keep:sample(clips[0],75,2,true);break;
      case E::Door:sample(clips[0],85,1,true);break;
      case E::Secret:sample(gameClips[StoneClip],90,2,true);break;
      case E::Lever:sample(gameClips[LeverClip],100,2,true);break;
      case E::Stairs:sample(gameClips[StairsClip],85,2,true);break;
      case E::Lift:sample(gameClips[LiftClip],95,2);break;
      case E::Encounter:sample(gameClips[EncounterClip],84,3,true);break;
      case E::GreaterEncounter:sample(gameClips[EncounterClip],100,4);mixer.effect(lab::CurseRasp,45);break;
      case E::Hit:sample(clips[1],76,1,true);break;
      case E::Miss:sample(gameClips[MissClip],72,1,true);break;
      case E::Ranged:sample(gameClips[ArrowClip],80,1,true);break;
      case E::Hurt:mixer.effect(lab::Impact,62);break;
      case E::Death:sample(spellClips[2],100,4);break;
      case E::Curse:hybrid(2,lab::CurseRasp);break;
      case E::Divine:hybrid(0,lab::DivineWash);break;
      case E::Arcane:hybrid(1,lab::ArcaneShimmer);break;
      case E::Elemental:hybrid(3,lab::EmberRush);break;
      case E::Consecrate:hybrid(4,lab::AltarResonance,4);break;
      case E::Trap:sample(gameClips[TrapClip],100,3,true);break;
      case E::Chest:sample(gameClips[ChestClip],100,2,true);break;
      case E::Fountain:sample(gameClips[FountainClip],90,1);break;
      case E::Crystal:sample(gameClips[CrystalClip],95,2);break;
      case E::Harvest:mixer.effect(lab::WoodClick,50);break;
      case E::Rest:sample(gameClips[HearthClip],80,1);break;
      case E::Victory:sample(gameClips[VictoryClip],96,3);break;
      case E::Level:sample(spellClips[4],100,4);break;
      case E::Treasure:sample(gameClips[ChestClip],75,2);break;
      case E::Spin:sample(gameClips[SlotClip],95,3);break;
      case E::SpinWin:for(auto& v:mixer.sample)if(v.active&&v.decoder.clip==&gameClips[SlotClip])v.release=80;sample(gameClips[VictoryClip],92,3);break;
      case E::SpinLoss:for(auto& v:mixer.sample)if(v.active&&v.decoder.clip==&gameClips[SlotClip])v.release=80;mixer.effect(lab::WoodClick,65);break;
      case E::Dig:sample(gameClips[StoneClip],85,2,true);mixer.effect(lab::Impact,55);break;
      case E::Potion:sample(gameClips[PotionClip],90,1);break;
      default:break;
    }
  }
  void background(){
    if(!prefs.master||int32_t(now-nextBg)<0)return;
    if(place==AudioPlace::Title&&titlePending){
      titlePending=false;
      if(prefs.music&&sample(clips[5],75,0))++backgrounds;
    }else if(place==AudioPlace::Town){
      if(mixer.playingBus(lab::Music)){nextBg=now+1000;return;}
      if(prefs.music&&sample(gameClips[TownMusicClip],75,0))++backgrounds;
      nextBg=now+42000+interval(35000,55001);
    }else if(place==AudioPlace::Dungeon){
      if(mixer.playingBus(lab::Ambience)){nextBg=now+1000;return;}
      const auto& c=(lab::randomWord(random)%3)?gameClips[DungeonClip]:clips[3];
      if(prefs.ambience&&sample(c,82,0))++backgrounds;
      nextBg=now+uint32_t(c.frames*1000/lab::Rate)+interval(14000,36001);
    }
  }
  void render(int16_t* out){
    background();mixer.render(out,lab::BlockFrames);now+=uint32_t(lab::BlockFrames*1000/lab::Rate);
  }
};
}
