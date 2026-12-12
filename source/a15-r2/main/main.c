#include <stdint.h>
#include <string.h>
#include "performance.h"
#include "performance_bank.h"
#include "midi_io.h"
#include "esp_system.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "tusb.h"
#include "synido_hw.h"
#include "leds.h"
#include "usb_device_uac.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "jack_route.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#define USB_RING 2048u
static perf_engine controls;
static i2s_chan_handle_t tx;
static portMUX_TYPE audio_mux=portMUX_INITIALIZER_UNLOCKED;
static int16_t ring[USB_RING];
static unsigned head,tail,count;
static void publish(const int16_t *src,unsigned n){
 portENTER_CRITICAL(&audio_mux);
 for(unsigned i=0;i<n;i++){if(count==USB_RING){tail=(tail+1u)%USB_RING;count--;}ring[head]=src[i];head=(head+1u)%USB_RING;count++;}
 portEXIT_CRITICAL(&audio_mux);
}
static esp_err_t input(uint8_t *buf,size_t len,size_t *n,void *ctx){
 (void)ctx;size_t frames=len/4;
 portENTER_CRITICAL(&audio_mux);
 while(count>1440u){tail=(tail+1u)%USB_RING;count--;}
 for(size_t i=0;i<frames;i++){int16_t s=0;if(count){s=ring[tail];tail=(tail+1u)%USB_RING;count--;}uint16_t v=(uint16_t)s;size_t j=4*i;buf[j]=buf[j+2]=(uint8_t)v;buf[j+1]=buf[j+3]=(uint8_t)(v>>8);}
 portEXIT_CRITICAL(&audio_mux);
 *n=frames*4;return ESP_OK;
}
/* Stock GOLD 1.0.9: init 0x4200c310, GPIO descriptor 0x3c048470.
   Only stock-confirmed pins; GPIO4 is kept high as in stock. */
static esp_err_t analog_power_prepare(void){
 gpio_config_t o={.pin_bit_mask=(1ULL<<4)|(1ULL<<38)|(1ULL<<45)|(1ULL<<46),
  .mode=GPIO_MODE_OUTPUT,.pull_up_en=GPIO_PULLUP_DISABLE,.pull_down_en=GPIO_PULLDOWN_DISABLE,.intr_type=GPIO_INTR_DISABLE};
 gpio_config_t i={.pin_bit_mask=1ULL<<36,.mode=GPIO_MODE_INPUT,
  .pull_up_en=GPIO_PULLUP_ENABLE,.pull_down_en=GPIO_PULLDOWN_ENABLE,.intr_type=GPIO_INTR_DISABLE};
 esp_err_t rc=gpio_config(&o);if(rc!=ESP_OK)return rc;
 rc=gpio_set_level(4,1);if(rc!=ESP_OK)return rc;
 gpio_set_level(46,0);gpio_set_level(45,0);gpio_set_level(38,0);
 return gpio_config(&i);
}
static void analog_mute(void){
 gpio_set_level(46,0);gpio_set_level(45,0);gpio_set_level(38,0);
}
/* Reconstructed from stock live jack handler at 0x4200c1d8.
   Called by the I2S owner; nonblocking debounce and break-before-make. */
static jack_route jack;
static void analog_jack_tick(void){
 int action=jack_tick(&jack,gpio_get_level(36)!=0,(uint32_t)(esp_timer_get_time()/1000));
 switch(action){
  case JACK_MUTE: analog_mute();break;
  case JACK_SELECT_45:
  case JACK_SELECT_46:
   analog_mute();gpio_set_level(38,action==JACK_SELECT_46);break;
  case JACK_ENABLE_45: gpio_set_level(46,0);gpio_set_level(45,1);ESP_LOGI("EXS","Jack raw=0; path 45");break;
  case JACK_ENABLE_46: gpio_set_level(45,0);gpio_set_level(46,1);ESP_LOGI("EXS","Jack raw=1; path 46");break;
  default:break;
 }
}
static esp_err_t analog_start(void){
 esp_err_t power=analog_power_prepare();if(power!=ESP_OK)return power;
 /* Stock literal at 0x3c0483cc: 44100, stereo 32-bit Philips,
    MCLK=42, BCLK=40, WS=41, DOUT=39, DIN=-1. */
 i2s_chan_config_t cc=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO,I2S_ROLE_MASTER);
 cc.dma_desc_num=6;cc.dma_frame_num=147;cc.auto_clear=true;
 esp_err_t rc=i2s_new_channel(&cc,&tx,NULL);if(rc!=ESP_OK){tx=NULL;return rc;}
 i2s_std_config_t c={.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(44100),
 .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_STEREO),
 .gpio_cfg={.mclk=42,.bclk=40,.ws=41,.dout=39,.din=I2S_GPIO_UNUSED}};
 rc=i2s_channel_init_std_mode(tx,&c);
 if(rc==ESP_OK){
  static const int32_t silence[294]={0};size_t loaded=0;
  rc=i2s_channel_preload_data(tx,silence,sizeof silence,&loaded);
 }
 if(rc==ESP_OK)rc=i2s_channel_enable(tx);
 if(rc!=ESP_OK){analog_mute();i2s_del_channel(tx);tx=NULL;return rc;}
 jack_init(&jack,(uint32_t)(esp_timer_get_time()/1000));
 return ESP_OK;
}
static void audio_worker(void *arg){
 (void)arg;static int16_t mono[160];static int32_t analog[294];TickType_t wake=xTaskGetTickCount();unsigned led_tick=0;
 uint32_t retry_at=(uint32_t)(esp_timer_get_time()/1000)+2000u;
 unsigned retries=0;uint32_t peak_us=0,overruns=0,blocks=0;
 for(;;){
  exs_hw_apply(&controls);exs_midi_apply(&controls);
  if(controls.update_request){
   exs_midi_send(NULL,0xfc,P_MIDI_BOTH);analog_mute();vTaskDelay(pdMS_TO_TICKS(30));
   tud_disconnect();vTaskDelay(pdMS_TO_TICKS(60));
   REG_SET_BIT(RTC_CNTL_OPTION1_REG,RTC_CNTL_FORCE_DOWNLOAD_BOOT);
   esp_restart();
  }
  int64_t render_at=esp_timer_get_time();
  perf_render(&controls,mono,160);uint32_t elapsed=(uint32_t)(esp_timer_get_time()-render_at);
  if(elapsed>peak_us)peak_us=elapsed;
  if(elapsed>3333u)overruns++;
  publish(mono,160);
  if(++blocks==3000u){ESP_LOGI("EXS","DSP peak=%u us deadline=3333 us overruns=%u steps=%u clock=%u",(unsigned)peak_us,(unsigned)overruns,(unsigned)controls.steps,(unsigned)controls.clock_count);blocks=peak_us=overruns=0;}
  if(++led_tick==12){exs_led_publish(&controls);led_tick=0;}
  if(!tx&&retries<3){
   uint32_t now=(uint32_t)(esp_timer_get_time()/1000);
   if((int32_t)(now-retry_at)>=0){
    ++retries;retry_at=now+2000u;
    esp_err_t rc=analog_start();
    ESP_LOGI("EXS","I2S retry %u: %s",retries,esp_err_to_name(rc));
    if(rc==ESP_OK)wake=xTaskGetTickCount();
   }
  }
  if(tx){
   analog_jack_tick();
   /* 160 frames at 48 kHz -> 147 frames at stock 44.1 kHz.
      Both endpoints consume the same musical engine, never render twice. */
   for(unsigned j=0;j<147;j++){unsigned p=j*160u,i=p/147u,r=p%147u;int32_t a=mono[i],b=mono[i<159?i+1:i];int32_t v=(a+(b-a)*(int32_t)r/147)*65536;analog[j*2]=analog[j*2+1]=v;}
   size_t written=0;esp_err_t rc=i2s_channel_write(tx,analog,sizeof analog,&written,50);
   if(rc!=ESP_OK||written!=sizeof analog){analog_mute();i2s_channel_disable(tx);i2s_del_channel(tx);tx=NULL;wake=xTaskGetTickCount();retry_at=(uint32_t)(esp_timer_get_time()/1000)+2000u;ESP_LOGW("EXS","I2S write failed: %s, bytes=%u; muted, retry scheduled",esp_err_to_name(rc),(unsigned)written);}
  }else{TickType_t now=xTaskGetTickCount();if((int32_t)(now-wake)>20)wake=now;vTaskDelayUntil(&wake,pdMS_TO_TICKS((controls.frames/160u)%3u?3:4));}
 }
}
void app_main(void){
 perf_sample samples[PERF_SAMPLES];
 if(!exs_performance_bank(samples)||!perf_init(&controls,samples,exs_midi_send,NULL)){ESP_LOGE("EXS","Performance sample bank invalid");return;}
 esp_err_t rc=exs_hw_start();if(rc!=ESP_OK)ESP_LOGW("EXS","input init failed %d",(int)rc);
 rc=analog_start();if(rc!=ESP_OK)ESP_LOGW("EXS","I2S init failed %d",(int)rc);
 rc=exs_led_start();if(rc!=ESP_OK)ESP_LOGW("EXS","LED init failed %d",(int)rc);
 uac_device_config_t cfg={.input_cb=input};rc=uac_device_init(&cfg);if(rc!=ESP_OK)ESP_LOGW("EXS","USB audio init failed %d; analog continues",(int)rc);
 rc=exs_midi_start();if(rc!=ESP_OK)ESP_LOGW("EXS","MIDI init failed %d",(int)rc);
 if(xTaskCreatePinnedToCore(audio_worker,"exs_audio",6144,NULL,6,NULL,1)!=pdPASS){ESP_LOGE("EXS","Audio task allocation failed");return;}
 /* Power-on is STOP: only an explicit local or external START sends transport. */
 for(;;)vTaskDelay(pdMS_TO_TICKS(1000));
}
