#ifndef HIA_AES_H
#define HIA_AES_H

//填充模式,目前为无
//#define HIA_MQTT_AES_PADDING AES_PADDING_PKCS7

#include "stdio.h"
#include <stddef.h>


int hia_aes_encrypt_ecb(const char *plaintext, char *ciphertext, size_t ciphertext_size);
int hia_aes_decrypt_ecb(const char *ciphertext, char *plaintext, size_t plaintext_size);
int hia_aes_encrypt_cbc(const char *plaintext, char *ciphertext, size_t ciphertext_size);
int hia_aes_decrypt_cbc(const char *ciphertext, char *plaintext, size_t plaintext_size);
void hia_aes_init(void);
int hia_aes_demo_run(void);

#endif // HIA_AES_H
