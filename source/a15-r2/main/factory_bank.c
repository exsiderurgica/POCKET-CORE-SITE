#include "factory_bank.h"
#include "factory.h"
#include "spi_flash_mmap.h"
#include "esp_log.h"
#include "mbedtls/sha256.h"
#include <string.h>
extern const uint8_t amen_start[] asm("_binary_factory_amen_adpcm_start");
extern const uint8_t amen_end[] asm("_binary_factory_amen_adpcm_end");
static const uint8_t *mapped;
static spi_flash_mmap_handle_t mapping;
bool exs_factory_full(void){return mapped!=NULL;}
bool exs_factory_select(amen_engine *e,unsigned index){
 if(index>=FACTORY_COUNT)return false;
 if(!mapped){
  if(index!=FACTORY_DEFAULT)return false;
  return amen_set_sample(e,(amen_sample){amen_start,(size_t)(amen_end-amen_start),FACTORY_AMEN_FRAMES},FACTORY_RATE,FACTORY_AMEN_BEATS);
 }
 const factory_entry *s=&factory_entries[index];
 if(s->offset>FACTORY_BYTES||s->bytes>FACTORY_BYTES-s->offset)return false;
 return amen_set_sample(e,(amen_sample){mapped+s->offset,s->bytes,s->frames},FACTORY_RATE,s->beats);
}
bool exs_factory_start(amen_engine *e){
 const void *p=NULL;
 if(spi_flash_mmap(FACTORY_BASE,FACTORY_BYTES,SPI_FLASH_MMAP_DATA,&p,&mapping)==ESP_OK){
  uint8_t digest[32];
  if(p&&memcmp(p,factory_id,sizeof factory_id)==0&&
     mbedtls_sha256((const uint8_t *)p+64,FACTORY_BYTES-64,digest,0)==0&&
     memcmp(digest,factory_id+8,32)==0){
   mapped=p;ESP_LOGI("EXS","Full factory bank SHA256 verified");
  }else{spi_flash_munmap(mapping);ESP_LOGW("EXS","Factory bank missing or failed decrypted integrity check");}
 }
 if(!mapped)ESP_LOGW("EXS","Full bank absent; embedded original factory Amen only");
 amen_sample s={amen_start,(size_t)(amen_end-amen_start),FACTORY_AMEN_FRAMES};
 if(!amen_init(e,s,741))return false;
 return exs_factory_select(e,FACTORY_DEFAULT);
}
