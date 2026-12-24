#pragma once
#include "AudioEvents.h"
#include <Arduino.h>
#ifdef ARDUINO_ARCH_ESP32
#include <Preferences.h>
#include <driver/i2s.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <atomic>
#include "AudioDirector.h"
#endif
namespace hk {
inline bool readAudioPrefs(AudioPrefs& p){
#ifdef ARDUINO_ARCH_ESP32
  Preferences nvs;
  if(!nvs.begin("hk-audio",true))return false;
  uint8_t data[6]={};
  bool ok=nvs.getBytesLength("settings")==sizeof(data)&&nvs.getBytes("settings",data,sizeof(data))==sizeof(data);
  nvs.end();
  if(!ok||data[0]!=1)return false;
  AudioPrefs v;v.master=data[1];v.music=data[2];v.effects=data[3];v.ambience=data[4];v.interfaceSounds=data[5];
  if(!v.valid())return false;
  p=v;return true;
#else
  (void)p;return false;
#endif
}
inline bool writeAudioPrefs(const AudioPrefs& p){
  if(!p.valid())return false;
#ifdef ARDUINO_ARCH_ESP32
  Preferences nvs;if(!nvs.begin("hk-audio",false))return false;
  uint8_t data[]={1,p.master,p.music,p.effects,p.ambience,p.interfaceSounds};
  bool ok=nvs.putBytes("settings",data,sizeof(data))==sizeof(data);nvs.end();return ok;
#else
  return true;
#endif
}
class AudioRuntime {
public:
#ifdef ARDUINO_ARCH_ESP32
  struct Control {AudioPrefs prefs;AudioPlace place;};
  AudioDirector director;
  QueueHandle_t commands=nullptr,control=nullptr;
  TaskHandle_t task=nullptr;
  std::atomic<bool> running{false},stopRequested{false},stopped{true},initDone{false};
  std::atomic<uint32_t> errors{0},queueDrops{0},activeBlocks{0},renderTotal{0},renderMax{0},renderLate{0},voiceDrops{0},limited{0};
  int16_t stereo[lab::BlockFrames*2];
  static constexpr i2s_port_t Port=I2S_NUM_0;
  static void entry(void* self){static_cast<AudioRuntime*>(self)->run();}
  bool begin(const AudioPrefs& p,AudioPlace place){
    director.apply(p);director.changePlace(place);
    commands=xQueueCreate(32,sizeof(SoundEvent));control=xQueueCreate(1,sizeof(Control));
    if(!commands||!control){cleanupQueues();return false;}
    stopRequested=false;stopped=false;running=false;initDone=false;
    if(xTaskCreatePinnedToCore(entry,"HK audio",6144,this,3,&task,0)!=pdPASS){
      stopped=true;cleanupQueues();++errors;return false;
    }
    // The owner task allocates and frees the I2S interrupt on the same core.
    for(unsigned i=0;i<50&&!initDone;++i)delay(10);
    if(!initDone){stopRequested=true;++errors;return false;}
    if(!running&&stopped)cleanupQueues();
    return running.load();
  }
  bool initDriver(){
    i2s_config_t cfg={};cfg.mode=i2s_mode_t(I2S_MODE_MASTER|I2S_MODE_TX);
    cfg.sample_rate=lab::Rate;cfg.bits_per_sample=I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format=I2S_CHANNEL_FMT_RIGHT_LEFT;cfg.communication_format=I2S_COMM_FORMAT_STAND_I2S;
    cfg.dma_buf_count=4;cfg.dma_buf_len=lab::BlockFrames;cfg.tx_desc_auto_clear=true;
    if(i2s_driver_install(Port,&cfg,0,nullptr)!=ESP_OK)return false;
    i2s_pin_config_t pins={};pins.mck_io_num=I2S_PIN_NO_CHANGE;pins.bck_io_num=lab::BCLK;pins.ws_io_num=lab::LRC;pins.data_out_num=lab::DIN;pins.data_in_num=I2S_PIN_NO_CHANGE;
    if(i2s_set_pin(Port,&pins)!=ESP_OK||i2s_zero_dma_buffer(Port)!=ESP_OK){i2s_driver_uninstall(Port);return false;}
    return true;
  }
  void cleanupQueues(){if(commands)vQueueDelete(commands);if(control)vQueueDelete(control);commands=control=nullptr;}
  void post(SoundEvent e){if(running&&xQueueSend(commands,&e,0)!=pdTRUE)++queueDrops;}
  void update(const AudioPrefs& p,AudioPlace place){if(running){Control c{p,place};xQueueOverwrite(control,&c);}}
  void run(){
    // This is the sole mixer/DMA owner, including I2S setup and teardown.
    if(!initDriver()){++errors;running=false;stopped=true;initDone=true;vTaskDelete(nullptr);return;}
    running=true;initDone=true;
    while(!stopRequested){
      Control c;
      if(xQueueReceive(control,&c,0)==pdTRUE){
        bool wasMuted=!director.prefs.master;director.apply(c.prefs);director.changePlace(c.place);
        if(!c.prefs.master&&!wasMuted)i2s_zero_dma_buffer(Port);
      }
      SoundEvent e;for(int i=0;i<8&&xQueueReceive(commands,&e,0)==pdTRUE;++i)director.event(e);
      bool active=director.mixer.activeSamples()||director.mixer.activeSynths();
      uint32_t start=micros();director.render(stereo);uint32_t us=micros()-start;
      if(active){++activeBlocks;renderTotal.fetch_add(us);if(us>renderMax)renderMax=us;}
      if(us>8000)++renderLate;
      voiceDrops=director.mixer.dropped;limited=director.mixer.limited;
      size_t bytes=0;
      if(i2s_write(Port,stereo,sizeof(stereo),&bytes,pdMS_TO_TICKS(40))!=ESP_OK||bytes!=sizeof(stereo)){++errors;break;}
    }
    director.mixer.stop();i2s_zero_dma_buffer(Port);i2s_driver_uninstall(Port);
    running=false;stopped=true;vTaskDelete(nullptr);
  }
  void shutdown(){
    stopRequested=true;
    for(unsigned i=0;i<25&&!stopped;++i)delay(10);
    // Queue storage stays valid if a blocked worker has not acknowledged. Never delete a live worker.
    if(stopped)cleanupQueues();
  }
  void report(){
    uint32_t n=activeBlocks.load();Serial.printf("Audio: %s assets=%lu B active blocks=%lu render avg=%lu max=%lu us over-budget=%lu I2S errors=%lu queue drops=%lu voice drops=%lu limiter=%lu\n",running?"ready":"silent",(unsigned long)AllAudioBytes,(unsigned long)n,(unsigned long)(n?renderTotal.load()/n:0),(unsigned long)renderMax.load(),(unsigned long)renderLate.load(),(unsigned long)errors.load(),(unsigned long)queueDrops.load(),(unsigned long)voiceDrops.load(),(unsigned long)limited.load());
  }
#else
  bool begin(const AudioPrefs&,AudioPlace){return true;}
  void post(SoundEvent){}
  void update(const AudioPrefs&,AudioPlace){}
  void shutdown(){}
  void report(){}
#endif
};
}
