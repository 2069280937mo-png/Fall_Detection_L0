#include "mtb_kvstore.h"
#include "hia_nv.h"
#include "partition_edge.h"
#include "cybsp.h"
#include "cy_retarget_io.h"
#include <FreeRTOS.h>
#include <string.h>
#include "hia_log.h"
#include "log_control.h"
/********************************************************************************
 * Macros
 *******************************************************************************/
#define NUM_KEYS                (12U)
#define MIN_PROGRAM_SIZE        (0x200U)
#define RESET_VAL               (0U)
#define MEMCPY_SUCCESS          (0U)
#define NVM_REGION_ZERO         (0U)

/*#ifdef CY_DEVICE_IFX_SECURITY_EPC2
#define RRAM_NVM_DATA_NS_OFFSET (CYMEM_CM33_0_user_nvm_OFFSET)
#else
#define RRAM_NVM_DATA_NS_OFFSET (CYMEM_CM33_0_user_nvm_OFFSET)*/
#define RRAM_NVM_DATA_NS_OFFSET (CYMEM_CM33_0_user_nvm_OFFSET)

// 定义KV存储实例和对象
mtb_kvstore_t kvstore_obj;
static mtb_block_storage_t* bsd;
static mtb_block_storage_t nvm_bsd;
static mtb_hal_nvm_t nvm_obj;
static mtb_hal_nvm_region_info_t region_info;

 static void get_kvstore_init_params(uint32_t *length, uint32_t *start_addr)
{
    uint32_t program_size = bsd->get_program_size(bsd->context,
            region_info.start_address);
    program_size = (program_size > MIN_PROGRAM_SIZE) ? program_size :
            MIN_PROGRAM_SIZE;
    uint32_t area_size = (NUM_KEYS * program_size * 2);
    *start_addr = region_info.start_address + RRAM_NVM_DATA_NS_OFFSET;
    *length = area_size;
}

static void app_kvstore_bd_init(void)
{
    mtb_hal_nvm_info_t nvm_info;
    mtb_hal_nvm_setup(&nvm_obj,NULL);
    mtb_hal_nvm_get_info(&nvm_obj, &nvm_info);
    mtb_block_storage_create_hal_nvm(&nvm_bsd, &nvm_obj);
    bsd = &nvm_bsd;
    region_info = nvm_info.regions[NVM_REGION_ZERO];
}

void app_kv_store_init(void)
{
   cy_rslt_t rslt;
   uint32_t  start_addr, length;
   app_kvstore_bd_init();
   get_kvstore_init_params(&length, &start_addr);
   ////printf("[kv] start=0x%08lx len=0x%08lx\n", (unsigned long)start_addr, (unsigned long)length);

   /*Initialize kv-store library*/
   rslt = mtb_kvstore_init(&kvstore_obj, start_addr, length, bsd, NULL, NULL);
   /*Check if the kv-store initialization was successful*/
   if (CY_RSLT_SUCCESS != rslt)
   {
       //printf("Failed to initialize kv-store \n");
       CY_ASSERT(0);
   }
}

bool hia_nv_set_config(const char *key, const void *data, uint32_t size)
{
    cy_rslt_t res;
    res = mtb_kvstore_write(&kvstore_obj, key, (const uint8_t *)data, size);
    ////printf("[hia_nv_set_config]kvstore_write res: %d\n", res);
    if(CY_RSLT_SUCCESS == res)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool hia_nv_get_config(const char *key, void *buf, uint32_t *size)
{
    cy_rslt_t res;
    res = mtb_kvstore_read(&kvstore_obj, key, (uint8_t *)buf, size);
    ////printf("[hia_nv_get_config] key=%s, read res=0x%08lx, size_in=%lu\n", key, (unsigned long)res, (unsigned long)(size ? *size : 0));
    if(CY_RSLT_SUCCESS == res)
    {
        return true;
    }
    else
    {
        return false;
    }
}

static void hia_nv_demo_string(void)
{
    const char *key = "uid";
    const char *value = "ABC123";
    hia_nv_set_config(key, value, (uint32_t)strlen(value));

    uint8_t buf[64];
    uint32_t cap = sizeof(buf) - 1;
    if (hia_nv_get_config(key, buf, &cap))
    {
        buf[cap] = '\0';
        //printf("KV string read: key=%s, value=%s, size=%lu\n", key, (char *)buf, (unsigned long)cap);
    }
    else
    {
        //printf("KV string read failed: key=%s\n", key);
    }
}

static void hia_nv_demo_int(void)
{
    const char *key = "counter";
    uint32_t counter = 42;
    hia_nv_set_config(key, &counter, (uint32_t)sizeof(counter));

    uint32_t out = 0;
    uint32_t sz = (uint32_t)sizeof(out);
    if (hia_nv_get_config(key, &out, &sz) && sz == sizeof(out))
    {
        //printf("KV int read: key=%s, value=%lu\n", key, (unsigned long)out);
    }
    else
    {
        //printf("KV int read failed: key=%s\n", key);
    }
}
