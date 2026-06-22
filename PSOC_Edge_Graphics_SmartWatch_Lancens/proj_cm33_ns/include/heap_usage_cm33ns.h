/******************************************************************************
* File Name:   heap_usage_cm33ns.h
*
* Description: Header for heap and task memory usage statistics.
*
*******************************************************************************/

#ifndef HEAP_USAGE_CM33NS_H
#define HEAP_USAGE_CM33NS_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Prints heap usage (Standard C heap for heap_3) and FreeRTOS task statistics.
 * 
 * @param msg A custom message to include in the report header.
 */
void print_heap_usage(char *msg);

#ifdef __cplusplus
}
#endif

#endif /* HEAP_USAGE_CM33NS_H */