/*******************************************************************************
 * @file        pah831x_interrupt.h
 * @brief       PAH831X PPG传感器共享中断支持头文件
 ******************************************************************************/

#ifndef PAH831X_INTERRUPT_H
#define PAH831X_INTERRUPT_H

#include "cy_pdl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Function prototypes */
cy_rslt_t pah831x_interrupt_init(void);
cy_rslt_t pah831x_interrupt_deinit(void);
cy_rslt_t pah831x_interrupt_enable(void);
cy_rslt_t pah831x_interrupt_disable(void);

#ifdef __cplusplus
}
#endif

#endif /* PAH831X_INTERRUPT_H */
