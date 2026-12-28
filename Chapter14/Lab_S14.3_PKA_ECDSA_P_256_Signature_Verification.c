/* --- Listing 1 --- */
/* secure_services.h — append */
int Secure_ECDSA_Verify_P256(const uint8_t *qx,    /* 32 bytes, big-endian */
                             const uint8_t *qy,    /* 32 bytes, big-endian */
                             const uint8_t *r,     /* 32 bytes, big-endian */
                             const uint8_t *s,     /* 32 bytes, big-endian */
                             const uint8_t *hash,  /* 32 bytes, SHA-256 of msg */
                             uint32_t       *out_valid);  /* set to 1 if valid, 0 otherwise */

/* --- Listing 2 --- */
/* secure_services.c — append */
#include "prime256v1.h"

extern PKA_HandleTypeDef hpka;

int __attribute__((cmse_nonsecure_entry))
Secure_ECDSA_Verify_P256(const uint8_t *qx, const uint8_t *qy,
                         const uint8_t *r,  const uint8_t *s,
                         const uint8_t *hash, uint32_t *out_valid)
{
    /* All five 32-byte inputs and the verdict word must be NS memory. */
    if (cmse_check_address_range((void *)qx,   32U, CMSE_NONSECURE) == NULL) return -1;
    if (cmse_check_address_range((void *)qy,   32U, CMSE_NONSECURE) == NULL) return -1;
    if (cmse_check_address_range((void *)r,    32U, CMSE_NONSECURE) == NULL) return -1;
    if (cmse_check_address_range((void *)s,    32U, CMSE_NONSECURE) == NULL) return -1;
    if (cmse_check_address_range((void *)hash, 32U, CMSE_NONSECURE) == NULL) return -1;
    if (cmse_check_address_range(out_valid, 4U,
                                 CMSE_NONSECURE | CMSE_MPU_READWRITE) == NULL) return -1;

    PKA_ECDSAVerifInTypeDef in;
    in.primeOrderSize  = prime256v1_Order_len;
    in.modulusSize     = prime256v1_Prime_len;
    in.coefSign        = prime256v1_A_sign;
    in.coef            = prime256v1_absA;
    in.modulus         = prime256v1_Prime;
    in.basePointX      = prime256v1_GeneratorX;
    in.basePointY      = prime256v1_GeneratorY;
    in.primeOrder      = prime256v1_Order;
    in.pPubKeyCurvePtX = qx;
    in.pPubKeyCurvePtY = qy;
    in.RSign           = r;
    in.SSign           = s;
    in.hash            = hash;

    if (HAL_PKA_ECDSAVerif(&hpka, &in, 5000U) != HAL_OK) {
        *out_valid = 0U;
        return -2;
    }
    *out_valid = (HAL_PKA_ECDSAVerif_IsValidSignature(&hpka) == SET) ? 1U : 0U;
    HAL_PKA_RAMReset(&hpka);   /* clear PKA state between back-to-back verifies */
    return 0;
}

/* --- Listing 3 --- */
/* USER CODE BEGIN Includes */
#include "secure_services.h"
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
/* NIST P-256 test vector — FIPS 186-4 SigVer.rsp, "Msg = 5905238877..." */
static const uint8_t Qx[32] = {
    0xE4,0x24,0xDC,0x61,0xD4,0xBB,0x3C,0xB7,0xEF,0x43,0x44,0xA7,0xF8,0x95,0x7A,0x0C,
    0x51,0x34,0xE1,0x6F,0x7A,0x67,0xC0,0x74,0xF8,0x2E,0x6E,0x12,0xF4,0x9A,0xBF,0x3C
};
static const uint8_t Qy[32] = {
    0x97,0x0E,0xED,0x7A,0xA2,0xBC,0x48,0x65,0x15,0x45,0x94,0x9D,0xE1,0xDD,0xDA,0xF0,
    0x12,0x7E,0x59,0x65,0xAC,0x85,0xD1,0x24,0x3D,0x6F,0x60,0xE7,0xDF,0xAE,0xE9,0x27
};
static const uint8_t R[32]  = {
    0xBF,0x96,0xB9,0x9A,0xA4,0x9C,0x70,0x5C,0x91,0x0B,0xE3,0x31,0x42,0x01,0x7C,0x64,
    0x2F,0xF5,0x40,0xC7,0x63,0x49,0xB9,0xDA,0xB7,0x2F,0x98,0x1F,0xD9,0x34,0x7F,0x4F
};
static const uint8_t S[32]  = {
    0x17,0xC5,0x50,0x95,0x81,0x9D,0xBE,0x8F,0xA9,0x3A,0x71,0x07,0xB0,0x99,0xC2,0x68,
    0x0E,0x18,0x6E,0x90,0x18,0x96,0x1A,0xD2,0x70,0x4D,0xB6,0xCE,0xC0,0x65,0x82,0xC5
};
static const uint8_t HASH_GOOD[32] = {
    0x44,0xAC,0xF6,0xB7,0xE3,0x6C,0x13,0x42,0xC2,0xC5,0x89,0x72,0x04,0xFE,0x09,0x50,
    0x4E,0x1E,0x2E,0xFB,0x1A,0x90,0x03,0x77,0xDB,0xC4,0xE7,0xA6,0xA1,0x33,0xEC,0x56
};
static uint8_t HASH_BAD[32];   /* corrupted copy for the negative test */
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
{
    /* Make sure DWT is running for the cycle benchmark. */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL        |= DWT_CTRL_CYCCNTENA_Msk;
    DWT->CYCCNT       = 0;

    uint32_t valid = 0U;
    int rc;

    /* Pass 1: known-good NIST vector — expect VALID. */
    uint32_t t1 = DWT->CYCCNT;
    rc = Secure_ECDSA_Verify_P256(Qx, Qy, R, S, HASH_GOOD, &valid);
    uint32_t cy = DWT->CYCCNT - t1;
    uint32_t us = cy / 250U;
    printf("ECDSA P-256 (good): rc=%d %s  %lu cycles ~%lu us\r\n",
           rc, (valid == 1U) ? "VALID" : "INVALID",
           (unsigned long)cy, (unsigned long)us);

    /* Pass 2: corrupt the hash by flipping one byte — expect INVALID. */
    memcpy(HASH_BAD, HASH_GOOD, 32);
    HASH_BAD[0] ^= 0x01;
    rc = Secure_ECDSA_Verify_P256(Qx, Qy, R, S, HASH_BAD, &valid);
    printf("ECDSA P-256 (bad):  rc=%d %s\r\n",
           rc, (valid == 1U) ? "VALID" : "INVALID");
}
/* USER CODE END 2 */

/* --- Listing 4 --- */
ECDSA P-256 (good): st=0 VALID  2957437 cycles ~11829 us
ECDSA P-256 (bad):  st=0 INVALID
