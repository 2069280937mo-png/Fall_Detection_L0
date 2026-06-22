#include "hia_base64.h"
#include <string.h>
#include <stdint.h>

// Base64 编码表
static const char base64_chars[] = 
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";

// Base64 解码映射表
static const uint8_t base64_chars_decode_map[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x3E, 0xFF, 0xFF, 0xFF, 0x3F,
    0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
    0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12,
    0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24,
    0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30,
    0x31, 0x32, 0x33, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

/**
 * @brief Base64 编码函数
 * 
 * @param in 输入数据
 * @param inLen 输入数据长度
 * @param out 输出缓冲区
 * @param outLen 输出缓冲区大小
 * @return size_t 编码后的数据长度，如果编码失败则返回0
 */
size_t hia_base64_encode(const uint8_t *in, size_t inLen, char *out, size_t outLen)
{
    size_t i = 0, j = 0;
    size_t enc_len = 0;
    unsigned char char_array_3[3];
    unsigned char char_array_4[4];

    if (in == NULL || out == NULL || inLen == 0 || outLen == 0) {
        return 0;
    }

    while (inLen--) {
        char_array_3[i++] = *(in++);
        if (i == 3) {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;

            for (i = 0; (i < 4); i++) {
                if (enc_len < outLen) {
                    out[enc_len++] = base64_chars[char_array_4[i]];
                } else {
                    return 0; // 缓冲区不足
                }
            }
            i = 0;
        }
    }

    if (i) {
        for (j = i; j < 3; j++) {
            char_array_3[j] = '\0';
        }

        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
        char_array_4[3] = char_array_3[2] & 0x3f;

        for (j = 0; (j < i + 1); j++) {
            if (enc_len < outLen) {
                out[enc_len++] = base64_chars[char_array_4[j]];
            } else {
                return 0; // 缓冲区不足
            }
        }

        while ((i++ < 3)) {
            if (enc_len < outLen) {
                out[enc_len++] = '=';
            } else {
                return 0; // 缓冲区不足
            }
        }
    }

    if (enc_len < outLen) {
        out[enc_len] = '\0'; // 添加 null 终止符
    } else {
        return 0; // 缓冲区不足
    }

    return enc_len;
}

/**
 * @brief Base64 解码函数
 * 
 * @param in 输入数据
 * @param inLen 输入数据长度
 * @param out 输出缓冲区
 * @param outLen 输出缓冲区大小
 * @return size_t 解码后的数据长度，如果解码失败则返回0
 */
size_t hia_base64_decode(const char *in, size_t inLen, uint8_t *out, size_t outLen)
{
    size_t i = 0, j = 0;
    size_t dec_len = 0;
    unsigned char char_array_4[4];
    unsigned char char_array_3[3];
    int in_ = 0;

    if (in == NULL || out == NULL || inLen == 0 || outLen == 0) {
        return 0;
    }

    while (inLen-- && ( in[in_] != '=' ) && (dec_len < outLen)) {
        if (base64_chars_decode_map[(unsigned char)in[in_]] != 0xFF) {
            char_array_4[i++] = base64_chars_decode_map[(unsigned char)in[in_]];
            in_++;
            if (i == 4) {
                char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
                char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
                char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

                for (j = 0; (j < 3); j++) {
                    if (dec_len < outLen) {
                        out[dec_len++] = char_array_3[j];
                    } else {
                        return 0; // 缓冲区不足
                    }
                }
                i = 0;
            }
        } else {
            in_++; // Skip invalid characters
        }
    }

    if (i) {
        char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
        char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
        char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

        for (j = 0; (j < i - 1); j++) {
            if (dec_len < outLen) {
                out[dec_len++] = char_array_3[j];
            } else {
                return 0; // 缓冲区不足
            }
        }
    }

    if (dec_len < outLen) {
        out[dec_len] = '\0'; // 添加 null 终止符
    } else {
        return 0; // 缓冲区不足
    }

    return dec_len;
}