#ifndef HIA_BASE64_H
#define HIA_BASE64_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Base64 编码函数
 * 
 * @param in 输入数据
 * @param inLen 输入数据长度
 * @param out 输出缓冲区
 * @param outLen 输出缓冲区大小
 * @return size_t 编码后的数据长度，如果编码失败则返回0
 */
size_t hia_base64_encode(const uint8_t *in, size_t inLen, char *out, size_t outLen);

/**
 * @brief Base64 解码函数
 * 
 * @param in 输入数据
 * @param inLen 输入数据长度
 * @param out 输出缓冲区
 * @param outLen 输出缓冲区大小
 * @return size_t 解码后的数据长度，如果解码失败则返回0
 */
size_t hia_base64_decode(const char *in, size_t inLen, uint8_t *out, size_t outLen);

#ifdef __cplusplus
}
#endif

#endif // HIA_BASE64_H
