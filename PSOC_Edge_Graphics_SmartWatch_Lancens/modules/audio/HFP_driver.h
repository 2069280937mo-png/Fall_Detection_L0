/*
 * HFP_driver.h
 *
 *  Created on: 2025年8月5日
 */

#ifndef SOURCE_HFP_DRIVER_H_
#define SOURCE_HFP_DRIVER_H_

#include "cybsp.h"

#define HFP_AUDIO_DATA_RATE_8K    0
#define HFP_AUDIO_DATA_RATE_16K   1

void HFP_driver_init();
void HFP_driver_start(uint8_t data_rate);
void HFP_driver_stop();

#endif /* SOURCE_HFP_DRIVER_H_ */
