#ifndef HIA_STRING_H
#define HIA_STRING_H

#include <stdint.h>

void hia_int_to_String(int num, char* str);
void hia_uint32_to_String(uint32_t num, char* str);

void hia_string_to_Int(char* str, int *num);
void hia_string_to_uint32(char* str, uint32_t *num);


#endif // HIA_STRING_H
