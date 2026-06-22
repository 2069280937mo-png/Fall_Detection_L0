/*******************************************************************************
 * File Name        : external_memory.c
 *
 * Description      : Initializes the Serial Memory Interface (SMIF)
 *
 * This function initializes the SMIF core, resets the connected external memory, 
 * configures the memory device (Quad SPI or Octal), and enables the SMIF 
 * in memory mode. It supports both Quad SPI (QSPI) and Octal modes, including 
 * Hyperbus with DQS for DDR memory.
 * 
 * * Parameters:
*   mode    : The desired external memory mode (QSPI or OSPI).
*
* Return:
*   cy_en_smif_status_t : status of SMIF core
*
 *******************************************************************************
 * $ Copyright 2023-YEAR Cypress Semiconductor $
 ******************************************************************************/

#include "external_memory.h"
#include "cy_smif_memslot.h"
#include "cybsp.h"

/**
 * SMIF context structure
 */
static cy_stc_smif_context_t SMIFContext;

/**
 * Initializes the external memory in the specified mode.
 *
 * Parameters 
 * mode: The mode in which the external memory needs to be initialized.
 *             It can be either QSPI or OCTAL.
 *
 * Return: The status of the external memory initialization.
 */
cy_en_smif_status_t external_memory_init(en_ext_mem_t mode)
{
    cy_en_smif_status_t smif_status = CY_SMIF_GENERAL_ERROR;

    do
    {
        /* De-initialize the SMIF core */
        Cy_SMIF_DeInit(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base);

        /* Reset the external memory connected to the SMIF core */
        Cy_SMIF_Reset_Memory(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                             smifBlockConfig.memConfig[0]->slaveSelect);

        /* Initialize the SMIF core with the provided configuration */
        smif_status = Cy_SMIF_Init(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                                   CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.config,
                                   SMIF_INIT_TIMEOUT, &SMIFContext);

        if (CY_SMIF_SUCCESS != smif_status)
        {
            /* Break the loop if initialization fails */
            break;
        }

        /* Set the data select signal for the memory device */
        Cy_SMIF_SetDataSelect(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                              smifBlockConfig.memConfig[0]->slaveSelect,
                              smifBlockConfig.memConfig[0]->dataSelect);

        /* Enable the SMIF core */
        Cy_SMIF_Enable(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base, &SMIFContext);

        /* Initialize the external memory device */
        smif_status = Cy_SMIF_MemInit(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                                      &smifBlockConfig, &SMIFContext);

        if (CY_SMIF_SUCCESS != smif_status)
        {
            /* Break the loop if memory initialization fails */
            break;
        }

        if (mode == QSPI)
        {
            bool qe_status = false;

            /* Check if QUAD Mode is already enabled */
            smif_status = Cy_SMIF_MemIsQuadEnabled(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                                                  smifBlockConfig.memConfig[0], &qe_status, &SMIFContext);

            if (smif_status != CY_SMIF_SUCCESS)
            {
                /* Break the loop if checking QE status fails */
                break;
            }

            /* If QUAD Mode is not enabled, enable it */
            if (!qe_status)
            {
                smif_status = Cy_SMIF_MemQuadEnable(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                                                  smifBlockConfig.memConfig[0], &SMIFContext);

                if (smif_status != CY_SMIF_SUCCESS)
                {
                    /* Break the loop if enabling QE fails */
                    break;
                }
            }
        }
        else
        {
            /* Get the desired data rate for the memory device */
            cy_en_smif_data_rate_t data_rate = smifBlockConfig.memConfig[0]->deviceCfg->readCmd->dataRate;

            /* Enable OCTAL mode for the memory device */
            smif_status = Cy_SMIF_MemOctalEnable(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                                                smifBlockConfig.memConfig[0], data_rate, &SMIFContext);

            if (CY_SMIF_SUCCESS != smif_status)
            {
                /* Break the loop if enabling Octal mode fails */
                break;
            }

            /* If DDR mode is enabled, configure for Hyperbus with DQS */
            if (CY_SMIF_DDR == data_rate)
            {
                Cy_SMIF_Disable(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base);

                smif_status = Cy_SMIF_SetRxCaptureMode(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                                                      CY_SMIF_SEL_XSPI_HYPERBUS_WITH_DQS,
                                                      smifBlockConfig.memConfig[0]->slaveSelect);

                if (CY_SMIF_SUCCESS != smif_status)
                {
                    /* Break the loop if setting RX capture mode fails */
                    break;
                }
            }
        }
        Cy_SMIF_Enable(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base, &SMIFContext);
        /* Set the SMIF core to memory mode */
        Cy_SMIF_SetMode(CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base, CY_SMIF_MEMORY);

    } while (false); // The loop will only iterate once

    /* Assert if any of the initialization steps failed */
    if (CY_SMIF_SUCCESS != smif_status)
    {
        CY_ASSERT(0);
    }

    return smif_status;
}

/* [] END OF FILE */