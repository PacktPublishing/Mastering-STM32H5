/* --- Listing 1 --- */
/* secure_services.h — Secure project, exposed to Non-Secure via NSC */
#ifndef SECURE_SERVICES_H
#define SECURE_SERVICES_H
#include <stdint.h>

/* Generate one 32-bit random word from the Secure-world TRNG.
 * Returns 0 if the TRNG reports an error; the caller can poll
 * Secure_GetRngLastError() to distinguish a genuine zero (which
 * is statistically possible) from a fault. */
uint32_t Secure_GetRandom(void);
uint32_t Secure_GetRngLastError(void);

#endif /* SECURE_SERVICES_H */

/* --- Listing 2 --- */
/* secure_services.c — Secure project */
#include "secure_services.h"
#include "main.h"
#include <arm_cmse.h>

extern RNG_HandleTypeDef hrng;
static volatile uint32_t s_rng_last_error = 0;

uint32_t __attribute__((cmse_nonsecure_entry))
Secure_GetRandom(void)
{
    uint32_t r = 0;
    if (HAL_RNG_GenerateRandomNumber(&hrng, &r) != HAL_OK) {
        s_rng_last_error = HAL_RNG_GetError(&hrng);
        return 0;
    }
    s_rng_last_error = 0;
    return r;
}

uint32_t __attribute__((cmse_nonsecure_entry))
Secure_GetRngLastError(void)
{
    return s_rng_last_error;
}

/* The HAL RNG error callback runs in the Secure world because the RNG
 * peripheral is Secure. The callback latches the failure code; the
 * Non-Secure application discovers it via Secure_GetRngLastError(). */
void HAL_RNG_ErrorCallback(RNG_HandleTypeDef *h)
{
    s_rng_last_error = HAL_RNG_GetError(h);
}

/* --- Listing 3 --- */
/* USER CODE BEGIN Includes */
#include "secure_services.h"   /* NSC veneer declarations */
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
#define N 1000
static uint32_t buf[N];   /* .bss — 4 KB, too big for the stack */
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
{
    uint32_t mn = 0xFFFFFFFF, mx = 0;
    uint64_t sum = 0;
    /* Discard one sample first — the H5 TRNG sometimes flags a
     * transient seed error on the very first read after reset. */
    (void)Secure_GetRandom();
    for (int i = 0; i < N; i++) {
        buf[i] = Secure_GetRandom();
        if (Secure_GetRngLastError() != 0) {
            printf("TRNG HEALTH FAILURE on sample %d - halt!\r\n", i);
            Error_Handler();
        }
        if (buf[i] < mn) mn = buf[i];
        if (buf[i] > mx) mx = buf[i];
        sum += buf[i];
    }
    printf("RNG %d samples:\r\n", N);
    printf(" Min  = 0x%08lX\r\n", mn);
    printf(" Max  = 0x%08lX\r\n", mx);
    printf(" Mean = 0x%08lX (ideal 0x7FFFFFFF)\r\n", (uint32_t)(sum / N));
}
/* USER CODE END 2 */

/* --- Listing 4 --- */
RNG 1000 samples:
Min = 0x005A3F7B
Max = 0xFE92A14C
Mean = 0x7FE031AB (ideal 0x7FFFFFFF)
