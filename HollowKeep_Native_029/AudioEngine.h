#pragma once
#include <stdint.h>
#include <stddef.h>

namespace lab {
constexpr int BCLK=15, LRC=16, DIN=21;
constexpr uint32_t Rate=16000;
constexpr size_t BlockFrames=128, CodecFrames=256, CodecBytes=132;
constexpr unsigned SampleVoices=4, SynthVoices=4;
constexpr uint8_t DefaultVolume=2, MaxVolume=100, VolumeStep=5;
enum Bus : uint8_t { Effects, Ambience, Music };
struct Clip { const char* name; const uint8_t* data; size_t bytes,frames; Bus bus; const int16_t* pcm; };
inline int32_t clamp(int32_t x,int32_t lo,int32_t hi){return x<lo?lo:x>hi?hi:x;}
inline uint32_t randomWord(uint32_t& x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
inline uint8_t adjust(uint8_t v,int d){return uint8_t(clamp(int(v)+d,0,100));}
struct Decoder {
  const Clip* clip=nullptr;
  size_t cursor=0;
  int32_t pred=0,index=0;
  bool start(const Clip& c){
    clip=nullptr;cursor=0;
    if(!c.frames)return false;
    if(c.pcm){if(c.bytes%2||c.bytes/2!=c.frames)return false;}
    else if(!c.data||c.bytes%CodecBytes||c.frames/CodecFrames+(c.frames%CodecFrames!=0)!=c.bytes/CodecBytes)return false;
    clip=&c;return true;
  }
  bool read(int16_t& out){
    if(!clip||cursor>=clip->frames)return false;
    if(clip->pcm){out=clip->pcm[cursor++];return true;}
    const uint8_t* b=clip->data+(cursor/CodecFrames)*CodecBytes;
    size_t off=cursor%CodecFrames;
    if(!off){
      pred=int32_t(b[0])+(int32_t(b[1])<<8);if(pred>=32768)pred-=65536;
      if(b[2]>88||b[3]){clip=nullptr;return false;}
      index=b[2];
    }else{
      static constexpr int steps[]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
      static constexpr int adj[]={-1,-1,-1,-1,2,4,6,8};
      unsigned n=(b[4+(off-1)/2]>>(((off-1)%2)*4))&15;
      int step=steps[index],diff=step>>3;
      if(n&4)diff+=step;
      if(n&2)diff+=step>>1;
      if(n&1)diff+=step>>2;
      pred=clamp(pred+((n&8)?-diff:diff),-32768,32767);
      index=clamp(index+adj[n&7],0,88);
    }
    out=int16_t(pred);++cursor;return true;
  }
};
struct SampleVoice {
  Decoder decoder;
  bool active=false;
  size_t pos=0;
  uint32_t frac=0,step=256;
  uint8_t gain=100,priority=0;int release=-1;
  int16_t current=0,next=0;
  bool start(const Clip& c,uint32_t speed,uint8_t g=100,uint8_t pri=0){
    active=false;pos=0;frac=0;step=speed;gain=g;priority=pri;release=-1;
    if(!decoder.start(c)||!decoder.read(current))return false;
    if(!decoder.read(next))next=current;
    active=true;return true;
  }
  int32_t tick(){
    if(!active)return 0;
    const size_t count=decoder.clip->frames;
    int32_t value=int32_t(current)+(int32_t(next)-current)*int32_t(frac)/256;
    size_t fade=pos<80?pos:80,tail=count-1-pos;
    if(tail<fade)fade=tail;
    value=value*int32_t(fade)/80;
    frac+=step;
    while(frac>=256&&active){
      frac-=256;++pos;
      if(pos>=count){active=false;break;}
      current=next;
      if(!decoder.read(next)){
        if(!decoder.clip){active=false;break;}
        next=current;
      }
    }
    if(release>=0){value=value*release/80;if(--release<0)active=false;}
    return value*gain/100;
  }
};
// Non-musical transient and noise effects; no tune or music sequencing.
// First three presets preserve the exact Lab 005 DSP, for comparison.
enum SynthKind : unsigned {
  LegacyClick, Impact, LegacySweep, SharpClick, DoubleSnap, WoodClick,
  ArcaneShimmer, DivineWash, CurseRasp, EmberRush, AltarResonance, SynthCount
};
static constexpr const char* synthNames[]={
  "Legacy click","Impact (005 unchanged)","Legacy pitch sweep",
  "Sharp mechanical click","Double contact snap","Dry wooden click",
  "Arcane shimmer","Divine wash","Curse rasp","Ember rush","Altar resonance"
};
static constexpr uint32_t synthLengths[]={960,4800,12000,160,240,416,20000,24000,19200,14400,32000};
static_assert(sizeof(synthNames)/sizeof(*synthNames)==SynthCount,"Names");
static_assert(sizeof(synthLengths)/sizeof(*synthLengths)==SynthCount,"Lengths");
// A bounded two-integrator filter. Frequency and damping coefficients are Q12.
// It is driven by noise, not a sequence of pitched notes.
struct NoiseBand {
  int32_t low=0,band=0;
  int32_t tick(int32_t input,int32_t f,int32_t damp){
    low=clamp(low+f*band/4096,-65536,65536);
    int32_t high=clamp(input-low-damp*band/4096,-65536,65536);
    band=clamp(band+f*high/4096,-65536,65536);
    return band;
  }
};
inline int32_t fall(int32_t x,uint32_t age,uint32_t end){
  if(age>=end)return 0;
  return x*int32_t(end-age)/int32_t(end);
}
struct SynthVoice {
  bool active=false;
  unsigned kind=0;
  uint8_t gain=100;
  uint32_t age=0,total=0,phase=0,rng=1;
  int32_t filter=0,slow=0;
  NoiseBand a,b,c;
  bool start(unsigned k,uint32_t seed,uint8_t g=100){
    active=false;if(k>=SynthCount)return false;
    kind=k;age=0;phase=0;rng=seed?seed:1;filter=slow=0;
    a=NoiseBand{};b=NoiseBand{};c=NoiseBand{};
    gain=g>100?100:g;total=synthLengths[k];active=true;return true;
  }
  int32_t legacy(int32_t noise){
    filter+=(noise-filter)/(kind==1?6:3);
    uint32_t hz=kind==0?1450-age*800/total:kind==1?170-age*100/total:240+age*1100/total;
    phase+=hz*268435u;
    int32_t triangle=phase&0x80000000u?32767-int32_t((phase&0x7fffffffu)>>15):int32_t(phase>>15)-32768;
    int32_t value=kind==0?(triangle+noise)/3:kind==1?(filter*2+triangle/3)/3:(filter+triangle/2)/2;
    uint32_t attack=age<64?age:64;
    value=value*int32_t(attack)/64;
    return value*int32_t(total-age)/int32_t(total);
  }
  int32_t click(int32_t noise){
    filter+=(noise-filter)/3;
    int32_t hp=noise-filter;
    int32_t v=0;
    // A tiny bipolar switch contact and a decaying broadband transient.
    if(kind==SharpClick){
      int32_t impulse=age==1?24000:age==2?-18500:age==3?6000:0;
      v=impulse+fall(hp,age,95)*2/3;
    }else if(kind==DoubleSnap){
      uint32_t t=age<76?age:age-76;
      int32_t impulse=t==1?19000:t==2?-13000:0;
      v=impulse+fall(hp,t,age<76?62:85)/2;
      if(age>=76)v=v*3/4;
    }else{
      int32_t body=a.tick(noise/2,990,1400);
      int32_t impulse=age==1?12000:age==2?-8500:0;
      v=impulse+fall(body,age,300)+fall(hp,age,90)/3;
    }
    if(age==0||age+1==total)v=0;
    return clamp(v,-30000,30000);
  }
  int32_t texture(int32_t noise){
    // Short, noisy excitations with static resonances and evolving amplitude.
    // The new magical textures deliberately avoid frequency glides.
    filter+=(noise-filter)/5;
    slow+=(noise-slow)/32;
    int32_t hp=noise-filter;
    int32_t v=0;
    switch(kind){
      case ArcaneShimmer:{
        int32_t spark=(randomWord(rng)&255)<10?hp:hp/24;
        v=(a.tick(spark,2520,130)+b.tick(spark,3300,180)+c.tick(spark,1610,240))/2+hp/15;
        break;
      }
      case DivineWash:
        v=(a.tick(filter,790,850)+b.tick(hp/4,1860,480)+c.tick(hp/5,2810,600))/2+slow/2;
        break;
      case CurseRasp:{
        int32_t grit=(randomWord(rng)&127)<19?hp:hp/7;
        v=a.tick(filter,380,650)+b.tick(grit,1320,1000)/2+slow/2;
        break;
      }
      case EmberRush:{
        int32_t crackle=(randomWord(rng)&255)<23?hp:hp/12;
        v=filter/2+slow+a.tick(crackle,1800,1600)+crackle/3;
        break;
      }
      case AltarResonance:{
        // A slowly decaying low resonance behind a faint crystalline wash.
        int32_t hit=age<480?noise/2:noise/64;
        v=(a.tick(hit,540,160)+b.tick(hit,1170,210)+c.tick(hp/20,2530,330))/2+slow/3;
        break;
      }
      default:break;
    }
    v=clamp(v,-30000,30000);
    uint32_t attack=kind==DivineWash?2200:kind==AltarResonance?480:kind==EmberRush?120:320;
    if(age<attack)v=v*int32_t(age)/int32_t(attack);
    v=fall(v,age,total);
    // Ensure exact silence at the boundary as the noise tail disappears.
    if(age+1==total)v=0;
    return v;
  }
  int32_t tick(){
    if(!active)return 0;
    int32_t noise=int32_t(randomWord(rng)>>16)-32768;
    int32_t value=kind<=LegacySweep?legacy(noise):kind<=WoodClick?click(noise):texture(noise);
    ++age;if(age>=total)active=false;
    return value*gain/100;
  }
};
struct Mixer {
  SampleVoice sample[SampleVoices];
  SynthVoice synth[SynthVoices];
  uint8_t master=DefaultVolume,bus[3]={100,45,80};
  bool vary=false;
  uint32_t rng=0x8b319fc5u, dropped=0, limited=0, peak=0;
  uint32_t limiter=32768;int32_t duck=10000;
  unsigned activeSamples() const{unsigned n=0;for(auto& v:sample)n+=v.active;return n;}
  unsigned activeSynths() const{unsigned n=0;for(auto& v:synth)n+=v.active;return n;}
  void stop(){for(auto& v:sample)v.active=false;for(auto& v:synth)v.active=false;limiter=32768;duck=10000;}
  void releaseBus(Bus b){for(auto& v:sample)if(v.active&&v.decoder.clip->bus==b&&v.release<0)v.release=80;}
  bool playingBus(Bus b)const{for(auto& v:sample)if(v.active&&v.decoder.clip->bus==b)return true;return false;}
  bool play(const Clip& c,uint8_t gain=100,uint8_t priority=0){
    if(!master)return false;
    if(c.bus!=Effects)for(auto& v:sample)if(v.active&&v.decoder.clip->bus==c.bus)v.active=false;
    SampleVoice* chosen=nullptr;
    for(auto& v:sample)if(!v.active){chosen=&v;break;}
    if(!chosen&&c.bus==Effects)for(auto& v:sample)
      if(v.active&&v.decoder.clip->bus==Effects&&v.priority<priority&&(!chosen||v.priority<chosen->priority))chosen=&v;
    if(chosen){
      uint32_t rate=vary&&c.bus==Effects?236+randomWord(rng)%41:256;
      if(chosen->start(c,rate,gain,priority))return true;
    }
    ++dropped;return false;
  }
  bool effect(unsigned k,uint8_t gain=100){
    if(!master||k>=SynthCount)return false;
    for(auto& v:synth)if(!v.active){return v.start(k,randomWord(rng),gain);}
    ++dropped;return false;
  }
  void render(int16_t* stereo,size_t frames){
    // Block peak limiter: instant attack, gradual release over successive blocks.
    // Process at most one fixed-size block to keep stack usage bounded.
    while(frames){
      size_t n=frames<BlockFrames?frames:BlockFrames;
      int32_t mix[BlockFrames],max=0;
      for(size_t i=0;i<n;++i){
        int32_t x=0;
        bool major=false;for(auto& v:sample)if(v.active&&v.priority>=3)major=true;
        int32_t target=major?3800:10000;
        if(duck<target)duck+=duck+4<target?4:target-duck;
        else if(duck>target)duck-=duck-20>target?20:duck-target;
        for(auto& v:sample)if(v.active){Bus b=v.decoder.clip->bus;int32_t y=v.tick()*bus[b]/100;if(b!=Effects)y=y*duck/10000;x+=y;}
        for(auto& v:synth)if(v.active)x+=v.tick()*bus[Effects]/100;
        mix[i]=x;
        int32_t a=x<0?-x:x;if(a>max)max=a;
      }
      if(uint32_t(max)>peak)peak=uint32_t(max);
      uint32_t target=max>32767?uint32_t(32767*32768u)/uint32_t(max):32768;
      if(target<limiter)limiter=target;
      else if(limiter<target){uint32_t d=(target-limiter+7)/8;limiter+=d;}
      if(limiter<32768)++limited;
      for(size_t i=0;i<n;++i){
        int32_t x=int32_t(int64_t(mix[i])*limiter/32768);
        x=x*master/100;
        stereo[2*i]=stereo[2*i+1]=int16_t(clamp(x,-32768,32767));
      }
      stereo+=2*n;frames-=n;
    }
  }
};
}
