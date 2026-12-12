#include "midi_io.h"
#include "driver/uart.h"
#include "tusb.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
typedef struct {uint8_t b,port;} message;
static QueueHandle_t rx,tx;
static bool uart_ready;
static bool realtime(uint8_t b){return b==0xf8||b==0xfa||b==0xfb||b==0xfc;}
static void receive(uint8_t b,uint8_t port){if(realtime(b)){message m={b,port};xQueueSend(rx,&m,0);}}
void exs_midi_send(void *ctx,uint8_t b,uint8_t dest){(void)ctx;if(tx){message m={b,dest};xQueueSend(tx,&m,0);}}
void exs_midi_apply(perf_engine *p){if(!rx)return;message m;for(unsigned i=0;i<32&&xQueueReceive(rx,&m,0)==pdTRUE;i++)perf_midi_in(p,m.port,m.b);}
static void worker(void *arg){
 (void)arg;message m;uint8_t b[64];
 for(;;){
  if(uart_ready){int n=uart_read_bytes(UART_NUM_1,b,sizeof b,0);for(int i=0;i<n;i++)receive(b[i],P_MIDI_TRS);}
  if(tud_midi_mounted()){while(tud_midi_available()){uint8_t packet[4];if(!tud_midi_packet_read(packet))break;if((packet[0]&15u)==15u)receive(packet[1],P_MIDI_USB);}}
  for(unsigned i=0;i<32&&xQueueReceive(tx,&m,0)==pdTRUE;i++){
   if(uart_ready&&(m.port&P_MIDI_TRS))uart_write_bytes(UART_NUM_1,&m.b,1);
   if((m.port&P_MIDI_USB)&&tud_midi_mounted()){uint8_t packet[4]={0x0f,m.b,0,0};tud_midi_packet_write(packet);}
  }
  vTaskDelay(1);
 }
}
esp_err_t exs_midi_start(void){
 rx=xQueueCreate(128,sizeof(message));tx=xQueueCreate(128,sizeof(message));if(!rx||!tx)return ESP_ERR_NO_MEM;
 /* Stock 1.0.9 config at 0x3c048658: UART1, 31250, TX35, RX34. */
 uart_config_t c={.baud_rate=31250,.data_bits=UART_DATA_8_BITS,.parity=UART_PARITY_DISABLE,.stop_bits=UART_STOP_BITS_1,.flow_ctrl=UART_HW_FLOWCTRL_DISABLE,.source_clk=UART_SCLK_DEFAULT};
 esp_err_t rc=uart_param_config(UART_NUM_1,&c);
 if(rc==ESP_OK)rc=uart_set_pin(UART_NUM_1,35,34,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE);
 if(rc==ESP_OK)rc=uart_driver_install(UART_NUM_1,512,512,0,NULL,0);
 uart_ready=rc==ESP_OK;if(!uart_ready)ESP_LOGW("EXS","TRS MIDI init failed: %s",esp_err_to_name(rc));
 if(xTaskCreate(worker,"exs_midi",4096,NULL,5,NULL)!=pdPASS)return ESP_ERR_NO_MEM;
 return ESP_OK;
}
