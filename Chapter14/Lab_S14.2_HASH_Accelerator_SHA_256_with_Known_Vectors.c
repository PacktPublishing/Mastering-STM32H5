/* --- Listing 1 --- */
/* secure_services.h — append */
int Secure_SHA256_Once(const uint8_t *data, uint32_t len, uint8_t *digest_out);

/* --- Listing 2 --- */
/* secure_services.c — append */
extern HASH_HandleTypeDef hhash;

int __attribute__((cmse_nonsecure_entry))
Secure_SHA256_Once(const uint8_t *data, uint32_t len, uint8_t *digest_out)
{
    /* Validate that both buffers live entirely in Non-Secure memory
     * before dereferencing them. cmse_check_address_range returns
     * NULL if any byte falls outside the requested attribute set. */
    const void *data_check =
        cmse_check_address_range((void *)data, len, CMSE_NONSECURE);
    void *digest_check =
        cmse_check_address_range(digest_out, 32U, CMSE_NONSECURE | CMSE_MPU_READWRITE);
    if (data_check == NULL || digest_check == NULL) {
        return -1;
    }

    if (HAL_HASH_Start(&hhash, (uint8_t *)data, len,
                       digest_out, HAL_MAX_DELAY) != HAL_OK) {
        return -2;
    }
    return 0;
}

/* --- Listing 3 --- */
/* USER CODE BEGIN Includes */
#include "secure_services.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
static uint8_t hash_data[4096]   __attribute__((aligned(4))); /* .bss — 4 KB benchmark input */
static uint8_t hash_digest[32]   __attribute__((aligned(4))); /* SHA-256 output, word-aligned */
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
{
    /* Enable DWT cycle counter for the throughput benchmark. */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL        |= DWT_CTRL_CYCCNTENA_Msk;
    DWT->CYCCNT       = 0;

    int rc;

    /* Test vector 1: SHA-256 of empty string.
     * Expected: e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 */
    memset(hash_digest, 0, sizeof(hash_digest));
    rc = Secure_SHA256_Once((const uint8_t *)"", 0U, hash_digest);
    printf("SHA256(\"\")    rc=%d : ", rc);
    for (int i = 0; i < 32; i++) printf("%02X", hash_digest[i]);
    printf("\r\n");

    /* Test vector 2: SHA-256 of "abc" (FIPS 180-4 §B.1, exactly 3 bytes —
     *  NOT sizeof("abc") which would include the null terminator).
     * Expected: ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad */
    memset(hash_digest, 0, sizeof(hash_digest));
    rc = Secure_SHA256_Once((const uint8_t *)"abc", 3U, hash_digest);
    printf("SHA256(\"abc\") rc=%d : ", rc);
    for (int i = 0; i < 32; i++) printf("%02X", hash_digest[i]);
    printf("\r\n");

    /* Benchmark: hash 4 KB, report integer MB/s (avoid newlib-nano %f). */
    memset(hash_data, 0x42, sizeof(hash_data));
    uint32_t t  = DWT->CYCCNT;
    rc = Secure_SHA256_Once(hash_data, sizeof(hash_data), hash_digest);
    uint32_t cy = DWT->CYCCNT - t;
    /* CPU = 250 MHz, so MB/s = bytes * 250 / cycles. */
    uint32_t mbps = (cy != 0U) ? (uint32_t)(((uint64_t)4096U * 250U) / (uint64_t)cy) : 0U;
    printf("Hash 4 KB    rc=%d : %lu cycles  ~%lu MB/s\r\n",
           rc, (unsigned long)cy, (unsigned long)mbps);
}
/* USER CODE END 2 */

/* --- Listing 4 --- */
SHA256(""):    E3B0C44298FC1C149AFBF4C8996FB92427AE41E4649B934CA495991B7852B855
SHA256("abc"): BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD
Hash 4 KB:     34559 cycles  ~29 MB/s
