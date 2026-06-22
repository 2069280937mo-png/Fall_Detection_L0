#include "hia_aes.h"
#include "hia_log.h"

#include <string.h>
#include <stdint.h>
#include <stddef.h>

static void demo_print_kv(const char *k, const char *v)
{
    if (k == NULL) {
        k = "";
    }
    if (v == NULL) {
        v = "";
    }
    HIA_LOG_INFO("%s: %s\n", k, v);
}

static int demo_one_case(const char *label, const char *plaintext)
{
    char ciphertext[256];
    char decrypted[256];
    int ret;

    memset(ciphertext, 0, sizeof(ciphertext));
    memset(decrypted, 0, sizeof(decrypted));

    HIA_LOG_INFO("===== %s =====\n", label);
    demo_print_kv("plaintext", plaintext);

    ret = hia_aes_encrypt_cbc(plaintext, ciphertext, sizeof(ciphertext));
    if (ret != 0) {
        HIA_LOG_ERROR("hia_aes_encrypt_cbc ret=%d\n", ret);
        return ret;
    }
    demo_print_kv("ciphertext_base64", ciphertext);

    ret = hia_aes_decrypt_cbc(ciphertext, decrypted, sizeof(decrypted));
    if (ret != 0) {
        HIA_LOG_ERROR("hia_aes_decrypt_cbc ret=%d\n", ret);
        return ret;
    }
    demo_print_kv("decrypted", decrypted);

    if (strcmp(plaintext, decrypted) != 0) {
        HIA_LOG_ERROR("mismatch\n");
        return -100;
    }

    HIA_LOG_INFO("ok\n");
    return 0;
}

int hia_aes_demo_run(void)
{
    int ret;

    ret = demo_one_case("case1", "mqtt payload demo: hello from cm55");
    if (ret != 0) {
        return ret;
    }

    ret = demo_one_case("case2", "0123456789abcdef-hello-world-xyz");
    if (ret != 0) {
        return ret;
    }

    HIA_LOG_INFO("hia_aes_demo_run done\n");
    return 0;
}
