#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "mtb_hal_nvm.h"
#include "log_control_cm33ns.h"

void nvm_demo(void)
{
    mtb_hal_nvm_t nvm;
    mtb_hal_nvm_info_t info;
    mtb_hal_nvm_get_info(&nvm, &info);

    if (info.region_count == 0 || info.regions == NULL)
    {
        LOG_ERROR_CM33NS("nvm_demo: no nvm region\n");
        return;
    }

    const mtb_hal_nvm_region_info_t *region = &info.regions[0];
    uint32_t address = region->start_address;
    uint32_t block_size = region->block_size;

    if (block_size == 0)
    {
        LOG_ERROR_CM33NS("nvm_demo: invalid block_size\n");
        return;
    }

    uint8_t *write_buf = (uint8_t *)malloc(block_size);
    uint8_t *read_buf = (uint8_t *)malloc(block_size);
    if (write_buf == NULL || read_buf == NULL)
    {
        LOG_ERROR_CM33NS("nvm_demo: alloc fail\n");
        free(write_buf);
        free(read_buf);
        return;
    }

    for (uint32_t i = 0; i < block_size; ++i)
    {
        write_buf[i] = (uint8_t)(i & 0xFF);
        read_buf[i] = 0;
    }

    if (region->is_erase_required)
    {
        cy_rslt_t er = mtb_hal_nvm_erase(&nvm, address);
        if (er != 0)
        {
            LOG_ERROR_CM33NS("nvm_demo: erase err=%u\n", (unsigned int)er);
            free(write_buf);
            free(read_buf);
            return;
        }
    }

    cy_rslt_t wr = mtb_hal_nvm_write(&nvm, address, (const uint32_t *)write_buf);
    if (wr != 0)
    {
        LOG_ERROR_CM33NS("nvm_demo: write err=%u\n", (unsigned int)wr);
        free(write_buf);
        free(read_buf);
        return;
    }

    cy_rslt_t rd = mtb_hal_nvm_read(&nvm, address, read_buf, block_size);
    if (rd != 0)
    {
        LOG_ERROR_CM33NS("nvm_demo: read err=%u\n", (unsigned int)rd);
        free(write_buf);
        free(read_buf);
        return;
    }

    int cmp = memcmp(write_buf, read_buf, block_size);
    LOG_INFO_CM33NS("nvm_demo: verify=%s, addr=0x%08lX, size=%lu\n", (cmp == 0) ? "ok" : "fail", (unsigned long)address, (unsigned long)block_size);

    free(write_buf);
    free(read_buf);
}

