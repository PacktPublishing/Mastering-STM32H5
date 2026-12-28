/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    Secure_nsclib/secure_nsc.h
  * @author  MCD Application Team
  * @brief   Header for secure non-secure callable APIs list
  ******************************************************************************
    * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* USER CODE BEGIN Non_Secure_CallLib_h */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef SECURE_NSC_H
#define SECURE_NSC_H

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>

/* Exported types ------------------------------------------------------------*/
/**
  * @brief  non-secure callback ID enumeration definition
  */
typedef enum
{
SECURE_FAULT_CB_ID     = 0x00U, /*!< System secure fault callback ID */
  GTZC_ERROR_CB_ID       = 0x01U  /*!< GTZC secure error callback ID */
} SECURE_CallbackIDTypeDef;
/* Exported constants --------------------------------------------------------*/
/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
void SECURE_RegisterCallback(SECURE_CallbackIDTypeDef CallbackId, void *func);

/* S14.1 — TRNG NSC veneer. Returns one 32-bit random value generated on the
 * Secure side via the TRNG peripheral, which stays Secure-attributed. */
uint32_t SECURE_RNG_Generate(void);

/* S14.2 — HASH SHA-256 NSC veneer. Hashes `len` bytes at `data`, writes the
 * 32-byte digest to `digest`. Both pointers are NS-side; production code
 * must validate via cmse_check_address_range. Returns 0 on success. */
uint32_t SECURE_HASH_SHA256(const uint8_t *data, uint32_t len, uint8_t *digest);

/* S14.3 — PKA ECDSA P-256 verify NSC veneer. The NIST prime256v1 curve
 * parameters live on the Secure side (vendored prime256v1.h). NS supplies
 * the public key (Qx,Qy), signature (R,S), and message hash, packed into
 * a single struct so the call passes one pointer (CMSE_NS_ENTRY requires
 * all args fit in registers; 5 pointer args wouldn't). Returns 1 if the
 * signature is valid, 0 otherwise. */
typedef struct {
    const uint8_t *qx;
    const uint8_t *qy;
    const uint8_t *r;
    const uint8_t *s;
    const uint8_t *hash;
} SECURE_ECDSA_VerifyInputs_t;

uint32_t SECURE_ECDSA_VerifyP256(const SECURE_ECDSA_VerifyInputs_t *in);

#endif /* SECURE_NSC_H */
/* USER CODE END Non_Secure_CallLib_h */

