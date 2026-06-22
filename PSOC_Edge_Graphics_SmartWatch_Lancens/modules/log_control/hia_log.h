#ifndef __HIA_LOG_NEW_H__
#define __HIA_LOG_NEW_H__
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

static inline void hia_u64_to_dec(char *buf, size_t buf_size, uint64_t val)
{
    char tmp[32];
    int i = 0;

    if (buf_size == 0) {
        return;
    }

    if (val == 0) {
        if (buf_size >= 2) {
            buf[0] = '0';
            buf[1] = '\0';
        } else {
            buf[0] = '\0';
        }
        return;
    }

    while (val > 0 && i < (int)sizeof(tmp)) {
        uint64_t q = val / 10;
        uint32_t r = (uint32_t)(val - q * 10);
        tmp[i++] = (char)('0' + r);
        val = q;
    }

    int j = 0;
    while (i > 0 && j + 1 < (int)buf_size) {
        buf[j++] = tmp[--i];
    }
    buf[j] = '\0';
}

static inline void hia_i64_to_dec(char *buf, size_t buf_size, long long val)
{
    if (buf_size == 0) {
        return;
    }

    if (val < 0) {
        if (buf_size < 2) {
            buf[0] = '\0';
            return;
        }
        buf[0] = '-';
        uint64_t mag = (uint64_t)(-(val + 1)) + 1ULL;
        hia_u64_to_dec(buf + 1, buf_size - 1, mag);
        return;
    }

    hia_u64_to_dec(buf, buf_size, (uint64_t)val);
}

#define HIA_LOG_EN             0     //总开关

#define HIA_LOG_ERROR_EN       0      
#define HIA_LOG_WARNING_EN     0       
#define HIA_LOG_INFO_EN        0       
#define HIA_LOG_DEBUG_EN       0     

#if (HIA_LOG_EN == 1) && (HIA_LOG_ERROR_EN == 1)
#define HIA_LOG_ERROR(...) do { \
    printf("[ERROR][%s:%d] ", __func__, __LINE__); \
    printf(__VA_ARGS__); \
} while(0)
#else
#define HIA_LOG_ERROR(...) ((void)0)
#endif

#if (HIA_LOG_EN == 1) && (HIA_LOG_WARNING_EN == 1)
#define HIA_LOG_WARNING(...) do { \
    printf("[WARN][%s:%d] ", __func__, __LINE__); \
    printf(__VA_ARGS__); \
} while(0)
#else
#define HIA_LOG_WARNING(...) ((void)0)
#endif

#if (HIA_LOG_EN == 1) && (HIA_LOG_INFO_EN == 1)
#define HIA_LOG_INFO(...) do { \
    printf("[INFO][%s:%d] ", __func__, __LINE__); \
    printf(__VA_ARGS__); \
} while(0)
#else
#define HIA_LOG_INFO(...) ((void)0)
#endif

#if (HIA_LOG_EN == 1) && (HIA_LOG_DEBUG_EN == 1)
#define HIA_LOG_DEBUG(...) do { \
    printf("[DEBUG][%s:%d] ", __func__, __LINE__); \
    printf(__VA_ARGS__); \
} while(0)
#else
#define HIA_LOG_DEBUG(...) ((void)0)
#endif

#endif /* __HIA_LOG_NEW_H__ */
