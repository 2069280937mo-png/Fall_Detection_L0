/*
 * ADC_handler.h
 *
 *  Created on: 2025年7月24日
 *      Author: WangYun
 */

#ifndef ADC_HANDLER_H_
#define ADC_HANDLER_H_

#include "cybsp.h"
#include "cycfg_peripherals.h"




void analog_init(void);
void analog_start();
void analog_stop(void);

#endif /* ADC_HANDLER_H_ */
