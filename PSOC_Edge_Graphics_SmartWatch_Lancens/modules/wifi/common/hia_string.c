#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "hia_string.h"

/**
 * @brief 将整数转换为字符串
 * @param num 要转换的整数值
 * @param str 存储转换结果的字符串缓冲区（需要足够大）
 * @note 调用者需要确保str缓冲区有足够的空间存储转换后的字符串
 * @example Int_to_String(123, buffer) -> buffer包含"123"
 */
void hia_int_to_String(int num, char* str)
{
    //printf("[hia_int_to_String] num = %d\n", num);
    sprintf(str, "%d", num);
    //printf("[hia_int_to_String] conversion: %d -> \"%s\"\n", num, str);
}

/**
 * @brief 将无符号32位整数转换为字符串
 * @param num 要转换的无符号32位整数值
 * @param str 存储转换结果的字符串缓冲区（需要足够大）
 * @note 调用者需要确保str缓冲区有足够的空间存储转换后的字符串
 * @example Uint32_to_String(1234567890, buffer) -> buffer包含"1234567890"
 */
void hia_uint32_to_String(uint32_t num, char* str)
{
    //printf("[hia_uint32_to_String] num = %ld\n", num);
    sprintf(str, "%ld", num);
    //printf("[hia_uint32_to_String] conversion: %ld -> \"%s\"\n", num, str);
}

/**
 * @brief 将字符串转换为整数
 * @param str 要转换的字符串
 * @param num 指向存储转换结果的整数变量的指针
 * @note 如果字符串不是有效的数字格式，atoi会返回0
 * @example String_to_Int(&value, "123") -> value变为123
 */
void hia_string_to_Int(char* str, int *num)
{
    if (str == NULL)
    {
        //printf("[hia_string_to_Int][error]: str is null\n");
        return;
    }
    //printf("[hia_string_to_Int] str = %s\n", str);
    *num = atoi(str);
    int num_int = *num;
    //printf("[hia_string_to_Int] conversion: \"%s\" -> %d\n", str, num_int);
}

/**
 * @brief 将字符串转换为无符号32位整数
 * @param str 要转换的字符串
 * @param num 指向存储转换结果的无符号32位整数变量的指针
 * @note 如果字符串不是有效的数字格式，atoi会返回0
 * @example hia_string_to_uint32(&value, "1234567890") -> value变为1234567890
 */
void hia_string_to_uint32(char* str, uint32_t *num)
{
    if (str == NULL)
    {
        //printf("[hia_string_to_uint32][error]: str is null\n");
        return;
    }
    //printf("[hia_string_to_uint32] str = %s\n", str);
    *num = atoi(str);
    uint32_t num_uint32 = *num;
    //printf("[hia_string_to_uint32] conversion: \"%s\" -> %ld\n", str, num_uint32);
}
