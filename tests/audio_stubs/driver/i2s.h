#pragma once
#include <stdint.h>
#include <stddef.h>
#include <vector>
#include <cstring>
using esp_err_t=int;
enum i2s_port_t { I2S_NUM_0 };
enum i2s_mode_t { I2S_MODE_MASTER=1, I2S_MODE_TX=2 };
enum {ESP_OK=0,I2S_BITS_PER_SAMPLE_16BIT=16,I2S_CHANNEL_FMT_RIGHT_LEFT=0,I2S_COMM_FORMAT_STAND_I2S=1,I2S_PIN_NO_CHANGE=-1};
struct i2s_config_t {i2s_mode_t mode;uint32_t sample_rate;int bits_per_sample,channel_format,communication_format,intr_alloc_flags,dma_buf_count,dma_buf_len;bool use_apll,tx_desc_auto_clear;int fixed_mclk;};
struct i2s_pin_config_t {int mck_io_num,bck_io_num,ws_io_num,data_out_num,data_in_num;};
static i2s_config_t config;
static i2s_pin_config_t pinConfig;
static bool installed=false,failInstall=false,failPin=false,failWrite=false,shortWrite=false,failMute=false;
static unsigned zeroCalls=0;
static std::vector<int16_t> last;
inline esp_err_t i2s_driver_install(i2s_port_t,const i2s_config_t* c,int,void*){if(failInstall)return -1;config=*c;installed=true;return ESP_OK;}
inline esp_err_t i2s_set_pin(i2s_port_t,const i2s_pin_config_t* p){pinConfig=*p;return failPin?-1:ESP_OK;}
inline esp_err_t i2s_zero_dma_buffer(i2s_port_t){++zeroCalls;last.assign(256,0);return failMute?-1:ESP_OK;}
inline esp_err_t i2s_driver_uninstall(i2s_port_t){installed=false;return ESP_OK;}
inline esp_err_t i2s_write(i2s_port_t,const void* data,size_t sz,size_t* n,unsigned){last.resize(sz/2);memcpy(last.data(),data,sz);*n=shortWrite?sz-4:sz;return failWrite?-1:ESP_OK;}
