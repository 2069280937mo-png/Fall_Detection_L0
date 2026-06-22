/*****************************************************************************
 * File Name        : external_memory.h
 *
 * Description      : External memory interface header file
 *
 * Related Document : See README.md
 *
 *******************************************************************************
 * $ Copyright 2023-YEAR Cypress Semiconductor $
 *******************************************************************************/

#ifndef EXTERNAL_MEM_H
#define EXTERNAL_MEM_H

#include "cybsp.h"

#define SMIF_INIT_TIMEOUT      (10000UL)

typedef enum
{
    QSPI = 0,
    OSPI = 1
}en_ext_mem_t;

cy_en_smif_status_t external_memory_init(en_ext_mem_t interface);

#endif

/* [] END OF FILE */
