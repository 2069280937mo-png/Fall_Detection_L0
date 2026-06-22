#include "hia_aes.h"

#include "mbedtls/aes.h"
#include "mbedtls/base64.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include "wifi_service.h"
#include "hia_log.h"

static char hia_mac[18] = {0};

static uint32_t hia_aes_fnv1a32(const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *) data;
    uint32_t h = 2166136261UL;
    size_t i;
    for (i = 0; i < len; i++) {
        h ^= (uint32_t) p[i];
        h *= 16777619UL;
    }
    return h;
}

static int hia_aes_hex_value(char c)
{
    if (c >= '0' && c <= '9') {
        return (int) (c - '0');
    }
    if (c >= 'a' && c <= 'f') {
        return (int) (c - 'a' + 10);
    }
    if (c >= 'A' && c <= 'F') {
        return (int) (c - 'A' + 10);
    }
    return -1;
}

static size_t hia_aes_pkcs7_padded_len(size_t n)
{
    return ((n / 16U) + 1U) * 16U;
}

static size_t hia_aes_base64_encoded_len(size_t bin_len)
{
    return ((bin_len + 2U) / 3U) * 4U;
}

static int hia_aes_extract_mac_hex12(const char *mac, char out12[12])
{
    int nibbles[12];
    size_t count = 0;
    size_t i;
    if (mac == NULL) {
        return -1;
    }
    for (i = 0; mac[i] != '\0' && count < 12; i++) {
        int v = hia_aes_hex_value(mac[i]);
        if (v >= 0) {
            nibbles[count++] = v;
        }
    }
    if (count != 12) {
        return -2;
    }
    for (i = 0; i < 12; i++) {
        static const char hex[] = "0123456789ABCDEF";
        out12[i] = hex[(size_t) nibbles[i]];
    }
    return 0;
}

static int hia_aes_derive_ascii16_from_mac(const char *mac, uint8_t out16[16])
{
    char mac_hex12[12];
    int ok = hia_aes_extract_mac_hex12(mac, mac_hex12);
    if (ok != 0) {
        memset(out16, 0, 16U);
        return ok;
    }

    memset(out16, '0', 4U);
    memcpy(out16 + 4U, mac_hex12, 12U);
    return 0;
}

static void hia_aes_fill_key_iv(uint8_t key16[16], uint8_t iv16[16])
{
    if (hia_mac[0] == '\0') {
        hia_service_get_mac(hia_mac);
    }
    if (hia_aes_derive_ascii16_from_mac(hia_mac, key16) != 0) {
        memset(key16, 0, 16U);
    }
    memcpy(iv16, key16, 16U);
}

static int hia_aes_encrypt_ecb_pkcs7_base64(const char *plaintext, char *ciphertext_b64, size_t ciphertext_size)
{
    mbedtls_aes_context aes;
    uint8_t key[16];
    uint8_t iv_unused[16];
    size_t plaintext_len;
    size_t padded_len;
    uint8_t *cipher_bytes;
    size_t offset;
    size_t out_len = 0;
    int ret;

    if (plaintext == NULL || ciphertext_b64 == NULL || ciphertext_size == 0U) {
        return -1;
    }

    hia_aes_fill_key_iv(key, iv_unused);
    plaintext_len = strlen(plaintext);
    padded_len = hia_aes_pkcs7_padded_len(plaintext_len);
    if (ciphertext_size < (hia_aes_base64_encoded_len(padded_len) + 1U)) {
        return -4;
    }

    cipher_bytes = (uint8_t *)malloc(padded_len);
    if (cipher_bytes == NULL) {
        return -5;
    }
    memset(cipher_bytes, 0, padded_len);

    mbedtls_aes_init(&aes);
    ret = mbedtls_aes_setkey_enc(&aes, key, 128U);
    if (ret != 0) {
        mbedtls_aes_free(&aes);
        free(cipher_bytes);
        return ret;
    }

    offset = 0;
    while ((plaintext_len - offset) >= 16U) {
        ret = mbedtls_aes_crypt_ecb(&aes,
                                    MBEDTLS_AES_ENCRYPT,
                                    (const uint8_t *)plaintext + offset,
                                    cipher_bytes + offset);
        if (ret != 0) {
            mbedtls_aes_free(&aes);
            free(cipher_bytes);
            return ret;
        }
        offset += 16U;
    }

    {
        uint8_t last_block[16];
        size_t rem = plaintext_len - offset;
        uint8_t pad = (uint8_t) (16U - rem);

        if (rem > 0U) {
            memcpy(last_block, (const uint8_t *) plaintext + offset, rem);
        }
        memset(last_block + rem, (int) pad, (size_t) (16U - rem));

        ret = mbedtls_aes_crypt_ecb(&aes, MBEDTLS_AES_ENCRYPT, last_block, cipher_bytes + offset);
        if (ret != 0) {
            mbedtls_aes_free(&aes);
            free(cipher_bytes);
            return ret;
        }
        offset += 16U;
    }

    mbedtls_aes_free(&aes);

    ret = mbedtls_base64_encode((unsigned char *)ciphertext_b64,
                               ciphertext_size,
                               &out_len,
                               (const unsigned char *)cipher_bytes,
                               padded_len);
    free(cipher_bytes);
    if (ret != 0) {
        return ret;
    }
    if (out_len >= ciphertext_size) {
        return -4;
    }
    ciphertext_b64[out_len] = '\0';
    return 0;
}

static int hia_aes_decrypt_ecb_pkcs7_base64(const char *ciphertext_b64, char *plaintext, size_t plaintext_size)
{
    mbedtls_aes_context aes;
    uint8_t key[16];
    uint8_t iv_unused[16];
    size_t b64_len;
    size_t cipher_max;
    size_t cipher_len = 0;
    uint8_t *cipher_bytes;
    size_t blocks;
    size_t i;
    int ret;

    if (ciphertext_b64 == NULL || plaintext == NULL || plaintext_size == 0U) {
        return -1;
    }

    b64_len = strlen(ciphertext_b64);
    if (b64_len == 0U || (b64_len % 4U) != 0U) {
        return -2;
    }

    cipher_max = (b64_len / 4U) * 3U + 3U;
    cipher_bytes = (uint8_t *)malloc(cipher_max);
    if (cipher_bytes == NULL) {
        return -5;
    }
    memset(cipher_bytes, 0, cipher_max);

    ret = mbedtls_base64_decode(cipher_bytes,
                               cipher_max,
                               &cipher_len,
                               (const unsigned char *)ciphertext_b64,
                               b64_len);
    if (ret != 0) {
        free(cipher_bytes);
        return -2;
    }

    if (cipher_len == 0U || (cipher_len % 16U) != 0U) {
        free(cipher_bytes);
        return -2;
    }
    if (plaintext_size < (cipher_len + 1U)) {
        free(cipher_bytes);
        return -4;
    }

    blocks = cipher_len / 16U;

    hia_aes_fill_key_iv(key, iv_unused);

    mbedtls_aes_init(&aes);
    ret = mbedtls_aes_setkey_dec(&aes, key, 128U);
    if (ret != 0) {
        mbedtls_aes_free(&aes);
        free(cipher_bytes);
        return ret;
    }

    for (i = 0; i < blocks; i++) {
        ret = mbedtls_aes_crypt_ecb(&aes,
                                    MBEDTLS_AES_DECRYPT,
                                    cipher_bytes + (i * 16U),
                                    (uint8_t *)plaintext + (i * 16U));
        if (ret != 0) {
            mbedtls_aes_free(&aes);
            free(cipher_bytes);
            return ret;
        }
    }

    mbedtls_aes_free(&aes);
    free(cipher_bytes);

    {
        size_t out_total = blocks * 16U;
        uint8_t pad = (uint8_t) plaintext[out_total - 1U];
        size_t k;
        size_t out_len;

        if (pad == 0U || pad > 16U) {
            return -3;
        }
        for (k = 0; k < (size_t) pad; k++) {
            if (((uint8_t *) plaintext)[out_total - 1U - k] != pad) {
                return -3;
            }
        }
        out_len = out_total - (size_t) pad;
        if (out_len >= plaintext_size) {
            return -4;
        }
        plaintext[out_len] = '\0';
    }

    return 0;
}

static int hia_aes_encrypt_cbc_pkcs7_base64(const char *plaintext, char *ciphertext_b64, size_t ciphertext_size)
{
    mbedtls_aes_context aes;
    uint8_t key[16];
    uint8_t iv[16];
    uint8_t iv_work[16];
    size_t plaintext_len;
    size_t padded_len;
    uint8_t *cipher_bytes;
    size_t offset;
    size_t out_len = 0;
    int ret;

    if (plaintext == NULL || ciphertext_b64 == NULL || ciphertext_size == 0U) {
        return -1;
    }

    plaintext_len = strlen(plaintext);
    padded_len = hia_aes_pkcs7_padded_len(plaintext_len);
    if (ciphertext_size < (hia_aes_base64_encoded_len(padded_len) + 1U)) {
        return -4;
    }

    cipher_bytes = (uint8_t *)malloc(padded_len);
    if (cipher_bytes == NULL) {
        return -5;
    }
    memset(cipher_bytes, 0, padded_len);

    hia_aes_fill_key_iv(key, iv);
    memcpy(iv_work, iv, sizeof(iv_work));

    mbedtls_aes_init(&aes);
    ret = mbedtls_aes_setkey_enc(&aes, key, 128U);
    if (ret != 0) {
        mbedtls_aes_free(&aes);
        free(cipher_bytes);
        return ret;
    }

    offset = 0;
    while ((plaintext_len - offset) >= 16U) {
        ret = mbedtls_aes_crypt_cbc(&aes,
                                    MBEDTLS_AES_ENCRYPT,
                                    16U,
                                    iv_work,
                                    (const uint8_t *)plaintext + offset,
                                    cipher_bytes + offset);
        if (ret != 0) {
            mbedtls_aes_free(&aes);
            free(cipher_bytes);
            return ret;
        }
        offset += 16U;
    }

    {
        uint8_t last_block[16];
        size_t rem = plaintext_len - offset;
        uint8_t pad = (uint8_t)(16U - rem);

        if (rem > 0U) {
            memcpy(last_block, (const uint8_t *)plaintext + offset, rem);
        }
        memset(last_block + rem, (int)pad, (size_t)(16U - rem));

        ret = mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_ENCRYPT, 16U, iv_work, last_block, cipher_bytes + offset);
        if (ret != 0) {
            mbedtls_aes_free(&aes);
            free(cipher_bytes);
            return ret;
        }
        offset += 16U;
    }

    mbedtls_aes_free(&aes);

    ret = mbedtls_base64_encode((unsigned char *)ciphertext_b64,
                               ciphertext_size,
                               &out_len,
                               (const unsigned char *)cipher_bytes,
                               padded_len);
    free(cipher_bytes);
    if (ret != 0) {
        return ret;
    }
    if (out_len >= ciphertext_size) {
        return -4;
    }
    ciphertext_b64[out_len] = '\0';
    return 0;
}

static int hia_aes_decrypt_cbc_pkcs7_base64(const char *ciphertext_b64, char *plaintext, size_t plaintext_size)
{
    mbedtls_aes_context aes;
    uint8_t key[16];
    uint8_t iv[16];
    uint8_t iv_work[16];
    size_t b64_len;
    size_t cipher_max;
    size_t cipher_len = 0;
    uint8_t *cipher_bytes;
    size_t blocks;
    size_t i;
    int ret;

    if (ciphertext_b64 == NULL || plaintext == NULL || plaintext_size == 0U) {
        return -1;
    }

    b64_len = strlen(ciphertext_b64);
    if (b64_len == 0U || (b64_len % 4U) != 0U) {
        return -2;
    }

    cipher_max = (b64_len / 4U) * 3U + 3U;
    cipher_bytes = (uint8_t *)malloc(cipher_max);
    if (cipher_bytes == NULL) {
        return -5;
    }
    memset(cipher_bytes, 0, cipher_max);

    ret = mbedtls_base64_decode(cipher_bytes,
                               cipher_max,
                               &cipher_len,
                               (const unsigned char *)ciphertext_b64,
                               b64_len);
    if (ret != 0) {
        free(cipher_bytes);
        return -2;
    }

    if (cipher_len == 0U || (cipher_len % 16U) != 0U) {
        free(cipher_bytes);
        return -2;
    }
    if (plaintext_size < (cipher_len + 1U)) {
        free(cipher_bytes);
        return -4;
    }

    blocks = cipher_len / 16U;

    hia_aes_fill_key_iv(key, iv);
    memcpy(iv_work, iv, sizeof(iv_work));

    mbedtls_aes_init(&aes);
    ret = mbedtls_aes_setkey_dec(&aes, key, 128U);
    if (ret != 0) {
        mbedtls_aes_free(&aes);
        free(cipher_bytes);
        return ret;
    }

    for (i = 0; i < blocks; i++) {
        ret = mbedtls_aes_crypt_cbc(&aes,
                                    MBEDTLS_AES_DECRYPT,
                                    16U,
                                    iv_work,
                                    cipher_bytes + (i * 16U),
                                    (uint8_t *)plaintext + (i * 16U));
        if (ret != 0) {
            mbedtls_aes_free(&aes);
            free(cipher_bytes);
            return ret;
        }
    }

    mbedtls_aes_free(&aes);
    free(cipher_bytes);

    {
        size_t out_total = blocks * 16U;
        uint8_t pad = (uint8_t) plaintext[out_total - 1U];
        size_t k;
        size_t out_len;

        if (pad == 0U || pad > 16U) {
            return -3;
        }
        for (k = 0; k < (size_t) pad; k++) {
            if (((uint8_t *) plaintext)[out_total - 1U - k] != pad) {
                return -3;
            }
        }
        out_len = out_total - (size_t) pad;
        if (out_len >= plaintext_size) {
            return -4;
        }
        plaintext[out_len] = '\0';
    }

    return 0;
}

int hia_aes_encrypt_ecb(const char *plaintext, char *ciphertext, size_t ciphertext_size)
{
    return hia_aes_encrypt_ecb_pkcs7_base64(plaintext, ciphertext, ciphertext_size);
}
int hia_aes_decrypt_ecb(const char *ciphertext, char *plaintext, size_t plaintext_size)
{
    return hia_aes_decrypt_ecb_pkcs7_base64(ciphertext, plaintext, plaintext_size);
}
int hia_aes_encrypt_cbc(const char *plaintext, char *ciphertext, size_t ciphertext_size)
{
    return hia_aes_encrypt_cbc_pkcs7_base64(plaintext, ciphertext, ciphertext_size);
}
int hia_aes_decrypt_cbc(const char *ciphertext, char *plaintext, size_t plaintext_size)
{
    return hia_aes_decrypt_cbc_pkcs7_base64(ciphertext, plaintext, plaintext_size);
}

void hia_aes_init(void)
{
    HIA_LOG_INFO("hia_aes_init\n");

    hia_service_get_mac(hia_mac);

    {
        uint8_t key16[16];
        uint8_t iv16[16];
        char key_str[17];
        char iv_str[17];
        uint32_t key_fp;

        hia_aes_fill_key_iv(key16, iv16);

        memcpy(key_str, key16, 16U);
        key_str[16] = '\0';
        memcpy(iv_str, iv16, 16U);
        iv_str[16] = '\0';

        key_fp = hia_aes_fnv1a32(key16, 16U);

        HIA_LOG_DEBUG("aes mac=%s", hia_mac);
        HIA_LOG_DEBUG("aes key=%s", key_str);
        HIA_LOG_DEBUG("aes iv=%s", iv_str);
        HIA_LOG_DEBUG("aes key_fp=0x%08lX", (unsigned long) key_fp);
    }

#ifdef HIA_AES_PRINT_KEY
    {
        uint8_t key16[16];
        uint8_t iv16[16];
        hia_aes_fill_key_iv(key16, iv16);
        HIA_LOG_DEBUG("aes key=%.*s", 16, (const char *) key16);
    }
#endif
}
