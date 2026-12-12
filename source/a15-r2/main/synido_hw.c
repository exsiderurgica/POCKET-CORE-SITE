#include "synido_hw.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>
/* From stock 1.0.9 literal arrays and matrix scan; see docs/HARDWARE.md. */
static const gpio_num_t rows[8]={5,6,7,8,9,10,11,12};
static const gpio_num_t cols[7]={13,14,15,16,17,18,21};
static const uint8_t note_map[24]={13,15,18,20,22,12,14,16,17,19,21,23,1,3,6,8,10,0,2,4,5,7,9,11};
static const adc_channel_t channels[3]={ADC_CHANNEL_0,ADC_CHANNEL_1,ADC_CHANNEL_2};
static adc_oneshot_unit_handle_t adc;
static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
typedef struct {uint32_t keys;uint16_t fader[3];uint8_t valid,velocity[24];uint32_t order[24];} hw_state;
static hw_state published;
static bool ready;
static uint32_t previous;
static TickType_t repeat_at[2];
static uint16_t last_fader[3];
static uint8_t last_valid;
static bool prior_vol_chord;
static void scanner(void *unused){
 (void)unused;
 uint8_t debounce[30]={0},velocity[24]={0};
 TickType_t contact_at[24]={0};uint32_t contact_order[24]={0},serial=0;bool contact_seen[24]={0},velocity_latched[24]={0};
 uint32_t stable=0;
 uint32_t filtered[3]={0};
 uint8_t valid=0;
 for(;;){
  uint8_t matrix[8]={0};
  for(unsigned r=0;r<8;r++){
   gpio_set_level(rows[r],1);
   esp_rom_delay_us(5);
   for(unsigned k=0;k<7;k++)if(gpio_get_level(cols[k]))matrix[r]|=(uint8_t)(1u<<k);
   gpio_set_level(rows[r],0);
   esp_rom_delay_us(5);
  }
  uint32_t raw=0;TickType_t now=xTaskGetTickCount();
  /* 6 columns x 4 double contacts. First contact then second, like stock.
     Treat both contacts closed as press, and release when both open. */
  for(unsigned k=0;k<6;k++)for(unsigned pair=0;pair<4;pair++){
   unsigned key=note_map[k*4+pair],r=pair*2;
   bool first=(matrix[r]&(1u<<k))!=0,second=(matrix[r+1]&(1u<<k))!=0;
   if(!first&&!second){contact_seen[key]=false;velocity_latched[key]=false;}
   else if(!contact_seen[key]){contact_seen[key]=true;contact_at[key]=now;contact_order[key]=++serial;}
   if(first&&second&&!velocity_latched[key]){
    unsigned ms=(unsigned)(now-contact_at[key])*portTICK_PERIOD_MS;
    velocity[key]=(uint8_t)(ms>=60u?12u:127u-ms*115u/60u);
    velocity_latched[key]=true;
   }
   if((first&&second)||((first||second)&&(stable&(1u<<key))))raw|=1u<<key;
  }
  for(unsigned r=0;r<6;r++)if(matrix[r]&(1u<<6))raw|=1u<<(24+r);
  for(unsigned k=0;k<30;k++){
   uint32_t mask=1u<<k;
   if((raw&mask)==(stable&mask))debounce[k]=0;
   else if(++debounce[k]>=3){stable^=mask;debounce[k]=0;}
  }
  hw_state state={.keys=stable};memcpy(state.velocity,velocity,sizeof velocity);memcpy(state.order,contact_order,sizeof contact_order);
  for(unsigned i=0;i<3;i++){
   int v=0;
   if(adc&&adc_oneshot_read(adc,channels[i],&v)==ESP_OK){
    if(v<0)v=0;
    if(v>4095)v=4095;
    uint32_t sample=(uint32_t)v*16u+(uint32_t)v/256u;
    if(!(valid&(1u<<i)))filtered[i]=sample;
    else filtered[i]=(filtered[i]*3u+sample+2u)/4u;
    valid|=1u<<i;
   }
   state.fader[i]=(uint16_t)filtered[i];
  }
  state.valid=valid;
  portENTER_CRITICAL(&mux);published=state;portEXIT_CRITICAL(&mux);
  vTaskDelay(pdMS_TO_TICKS(3)>0?pdMS_TO_TICKS(3):1);
 }
}
esp_err_t exs_hw_start(void){
 uint64_t rowmask=0,colmask=0;
 for(unsigned i=0;i<8;i++){rowmask|=1ULL<<rows[i];gpio_set_level(rows[i],0);}
 for(unsigned i=0;i<7;i++)colmask|=1ULL<<cols[i];
 gpio_config_t ic={.pin_bit_mask=colmask,.mode=GPIO_MODE_INPUT,.pull_down_en=GPIO_PULLDOWN_ENABLE,.pull_up_en=GPIO_PULLUP_DISABLE,.intr_type=GPIO_INTR_DISABLE};
 esp_err_t err=gpio_config(&ic);if(err!=ESP_OK)return err;
 gpio_config_t oc={.pin_bit_mask=rowmask,.mode=GPIO_MODE_OUTPUT,.pull_down_en=GPIO_PULLDOWN_DISABLE,.pull_up_en=GPIO_PULLUP_DISABLE,.intr_type=GPIO_INTR_DISABLE};
 err=gpio_config(&oc);if(err!=ESP_OK)return err;
 adc_oneshot_unit_init_cfg_t uc={.unit_id=ADC_UNIT_1,.ulp_mode=ADC_ULP_MODE_DISABLE};
 err=adc_oneshot_new_unit(&uc,&adc);
 if(err==ESP_OK){
  adc_oneshot_chan_cfg_t cc={.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_12};
  for(unsigned i=0;i<3;i++)if(adc_oneshot_config_channel(adc,channels[i],&cc)!=ESP_OK){adc_oneshot_del_unit(adc);adc=NULL;break;}
 }else adc=NULL;
 if(!adc)ESP_LOGW("EXS_HW","ADC disabled; key scanner only");
 if(xTaskCreate(scanner,"exs_key_scan",4096,NULL,4,NULL)!=pdPASS)return ESP_ERR_NO_MEM;
 ready=true;
 return ESP_OK;
}
void exs_hw_apply(perf_engine *c){
 if(!ready)return;
 hw_state s;portENTER_CRITICAL(&mux);s=published;portEXIT_CRITICAL(&mux);
 uint32_t changed=s.keys^previous;
 static const int8_t black[12]={-1,0,-1,1,-1,-1,2,-1,3,-1,4,-1};
 static const int8_t color[12]={0,-1,1,-1,2,3,-1,4,-1,5,-1,6};
 for(unsigned k=0;k<24;k++){
  if(!(changed&(1u<<k)))continue;
  bool on=(s.keys&(1u<<k))!=0;unsigned semitone=k%12;
  if(black[semitone]>=0)perf_black(c,(unsigned)black[semitone]+(k<12?5:0),on);
  else if(!on)perf_pad_velocity(c,(unsigned)color[semitone]+(k<12?0:7),false,s.velocity[k]);
 }
 /* New colored presses may appear in the same published snapshot.
    Sort by first-contact chronology, not MIDI key number. */
 uint32_t presses=changed&s.keys&0xffffffu;
 for(;;){
  int best=-1;
  for(unsigned k=0;k<24;k++)if((presses&(1u<<k))&&color[k%12]>=0){
   if(best<0||(int32_t)(s.order[k]-s.order[best])<0)best=(int)k;
  }
  if(best<0)break;
  unsigned k=(unsigned)best;presses&=~(1u<<k);
  perf_pad_velocity(c,(unsigned)color[k%12]+(k<12?0:7),true,s.velocity[k]);
 }
 perf_functions(c,(uint8_t)((s.keys>>24)&15u));
 TickType_t now=xTaskGetTickCount();bool both=(s.keys&(3u<<28))==(3u<<28);
 perf_volume_keys(c,(s.keys&(1u<<28))!=0,(s.keys&(1u<<29))!=0);
 if(!both&&!prior_vol_chord)for(unsigned i=0;i<2;i++){
  uint32_t mask=1u<<(28+i);
  if(s.keys&mask){
   if(changed&mask){perf_volume(c,i==0?1:-1);repeat_at[i]=now+pdMS_TO_TICKS(400);}
   else if((int32_t)(now-repeat_at[i])>=0){perf_volume(c,i==0?1:-1);repeat_at[i]=now+pdMS_TO_TICKS(90);}
  }
 }
 prior_vol_chord=both;
 for(unsigned i=0;i<3;i++)if(s.valid&(1u<<i)){
  int d=(int)s.fader[i]-(int)last_fader[i];
  if(!(last_valid&(1u<<i))||d>=256||d<=-256){perf_fader(c,i,s.fader[i]);last_fader[i]=s.fader[i];last_valid|=1u<<i;}
 }
 previous=s.keys;
}
