#pragma once
#include <stdint.h>
namespace hk {
// Presentation-only event channel. No game RNG, storage, delays, or state in the sink.
enum class SoundEvent : uint8_t {
  Navigate, Confirm, Shop, Inn, Temple, Guild, Lodgings, Gate, Keep, Door, Secret, Lever, Stairs, Lift,
  Encounter, GreaterEncounter, Hit, Miss, Ranged, Hurt, Death, Curse, Divine, Arcane, Elemental, Consecrate,
  Trap, Chest, Fountain, Crystal, Harvest, Rest, Victory, Level, Treasure, Spin, SpinWin, SpinLoss, Dig, Potion, Count
};
using SoundSink=void(*)(SoundEvent);
inline SoundSink& soundSink(){static SoundSink sink=nullptr;return sink;}
inline void sound(SoundEvent e){if(soundSink())soundSink()(e);}
struct AudioPrefs {
  uint8_t master=25,music=60,effects=90,ambience=40,interfaceSounds=1;
  bool valid() const{return master<=100&&music<=100&&effects<=100&&ambience<=100&&interfaceSounds<=1;}
  bool equals(const AudioPrefs& p) const{return master==p.master&&music==p.music&&effects==p.effects&&ambience==p.ambience&&interfaceSounds==p.interfaceSounds;}
};
enum class AudioPlace : uint8_t { Silent, Title, Town, Dungeon, Combat };
}
