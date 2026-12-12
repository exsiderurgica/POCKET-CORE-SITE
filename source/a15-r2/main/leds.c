#include "leds.h"
#include "driver/rmt_tx.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
/* Stock 1.0.9: 0x3c048580 = GPIO37, 60 LEDs, 30 logical pairs.
   At 0x3c0485e0: key-to-pair permutation, still needs physical validation. */
static const uint8_t map[24]={23,12,22,13,21,20,14,19,15,18,16,17,11,0,10,1,9,8,2,7,3,6,4,5};
static rmt_channel_handle_t tx;
static rmt_encoder_handle_t encoder;
static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static uint8_t shared[180];
static bool ready;
static void color(uint8_t *b,unsigned pair,uint8_t r,uint8_t g,uint8_t blue){
 if(pair>=30)return;
 for(unsigned i=0;i<2;i++){unsigned k=(pair*2+i)*3;b[k]=g;b[k+1]=r;b[k+2]=blue;}
}
static void worker(void *arg){
 (void)arg;uint8_t pixels[180];
 rmt_transmit_config_t cfg={.loop_count=0};
 for(;;){
  portENTER_CRITICAL(&mux);memcpy(pixels,shared,sizeof pixels);portEXIT_CRITICAL(&mux);
  if(rmt_transmit(tx,encoder,pixels,sizeof pixels,&cfg)==ESP_OK)rmt_tx_wait_all_done(tx,30);
  vTaskDelay(pdMS_TO_TICKS(40));
 }
}
esp_err_t exs_led_start(void){
 rmt_tx_channel_config_t c={.gpio_num=37,.clk_src=RMT_CLK_SRC_DEFAULT,.resolution_hz=10000000,.mem_block_symbols=64,.trans_queue_depth=1};
 esp_err_t e=rmt_new_tx_channel(&c,&tx);if(e!=ESP_OK)return e;
 rmt_bytes_encoder_config_t b={.bit0={.level0=1,.duration0=4,.level1=0,.duration1=8},.bit1={.level0=1,.duration0=8,.level1=0,.duration1=4},.flags.msb_first=1};
 e=rmt_new_bytes_encoder(&b,&encoder);if(e!=ESP_OK)return e;
 e=rmt_enable(tx);if(e!=ESP_OK)return e;
 if(xTaskCreate(worker,"exs_led",3072,NULL,2,NULL)!=pdPASS)return ESP_ERR_NO_MEM;
 ready=true;return ESP_OK;
}
void exs_led_publish(const perf_engine *c){
 if(!ready)return;
 uint8_t p[180]={0};
 static const uint8_t notes[7]={0,2,4,5,7,9,11};
 for(unsigned k=0;k<14;k++)color(p,map[notes[k%7]+(k>=7?12:0)],k>=7?0:4,k>=7?4:2,k>=7?2:0);
 unsigned n=c->bank[c->current.sample].beats*4u;
 unsigned slice=n?(unsigned)c->current.slice*16u/n:0;
 if(c->playing&&c->started&&slice<14)color(p,map[notes[slice%7]+(slice>=7?12:0)],8,8,8);
 if(c->rec_state==P_ARMED)color(p,map[22],8,4,0);
 if(c->rec_state==P_RECORDING||c->rec_state==P_CLOSING)color(p,map[22],12,0,0);
 if(c->rec_state==P_REPLAY){if(c->rec_overdub)color(p,map[22],12,4,0);else color(p,map[22],0,10,3);}
 if(c->playing)color(p,map[1],0,8,0);
 static const uint8_t black[10]={13,15,18,20,22,1,3,6,8,10};
 for(unsigned k=0;k<10;k++)if(k!=P_REC&&(c->down&(1u<<k)))color(p,map[black[k]],8,4,0);
 if(c->vol_chord){color(p,28,12,0,0);color(p,29,12,0,0);}
 portENTER_CRITICAL(&mux);memcpy(shared,p,sizeof p);portEXIT_CRITICAL(&mux);
}
