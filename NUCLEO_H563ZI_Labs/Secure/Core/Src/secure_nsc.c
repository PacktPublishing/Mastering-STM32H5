/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    Secure/Src/secure_nsc.c
  * @author  MCD Application Team
  * @brief   This file contains the non-secure callable APIs (secure world)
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

/* USER CODE BEGIN Non_Secure_CallLib */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "secure_nsc.h"
#include "prime256v1.h"
#include "SigVer.h"
#include <string.h>

extern RNG_HandleTypeDef hrng;
extern HASH_HandleTypeDef hhash;
extern PKA_HandleTypeDef hpka;
/** @addtogroup STM32H5xx_HAL_Examples

  * @{
  */

/** @addtogroup Templates
  * @{
  */

/* Global variables ----------------------------------------------------------*/
void *pSecureFaultCallback = NULL;   /* Pointer to secure fault callback in Non-secure */
void *pSecureErrorCallback = NULL;   /* Pointer to secure error callback in Non-secure */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Secure registration of non-secure callback.
  * @param  CallbackId  callback identifier
  * @param  func        pointer to non-secure function
  * @retval None
  */
    CMSE_NS_ENTRY void SECURE_RegisterCallback(SECURE_CallbackIDTypeDef CallbackId, void *func)
    {
      if(func != NULL)
      {
        switch(CallbackId)
        {
          case SECURE_FAULT_CB_ID:           /* SecureFault Interrupt occurred */
          pSecureFaultCallback = func;
          break;
          case GTZC_ERROR_CB_ID:             /* GTZC Interrupt occurred */
          pSecureErrorCallback = func;
          break;
          default:
          /* unknown */
          break;
        }
      }
    }

/**
  * @}
  */

/**
  * @brief  S14.1 — Generate one 32-bit random value via the Secure TRNG.
  *         NS code calls through this veneer; the TRNG peripheral itself
  *         stays Secure-attributed.
  */
CMSE_NS_ENTRY uint32_t SECURE_RNG_Generate(void)
{
    uint32_t val = 0U;
    if (HAL_RNG_GenerateRandomNumber(&hrng, &val) != HAL_OK) {
        return 0U;
    }
    return val;
}

/**
  * @brief  S14.2 — SHA-256 hash via the Secure HASH peripheral.
  *         `data` and `digest` are NS-side pointers. For production code,
  *         validate the ranges with cmse_check_address_range to defend
  *         against confused-deputy attacks. Returns 0 on success, 1 on
  *         HAL error.
  */
CMSE_NS_ENTRY uint32_t SECURE_HASH_SHA256(const uint8_t *data, uint32_t len, uint8_t *digest)
{
    /* HAL_HASH_Start expects a non-const buffer pointer even though it
     * doesn't write to it; cast away const for the call. */
    HAL_StatusTypeDef st = HAL_HASH_Start(&hhash, (uint8_t *)data, len, digest, HAL_MAX_DELAY);
    return (st == HAL_OK) ? 0U : 1U;
}

/**
  * @brief  S14.3 — ECDSA P-256 signature verify via the Secure PKA.
  *         The NIST prime256v1 curve parameters are compiled into the
  *         Secure firmware (vendored prime256v1.h); NS only supplies the
  *         dynamic per-verify inputs. Returns 1 if signature is valid.
  */
CMSE_NS_ENTRY uint32_t SECURE_ECDSA_VerifyP256(const SECURE_ECDSA_VerifyInputs_t *in_ns)
{
    if (in_ns == NULL) return 0U;

    PKA_ECDSAVerifInTypeDef in;
    in.primeOrderSize  = prime256v1_Order_len;
    in.modulusSize     = prime256v1_Prime_len;
    in.coefSign        = prime256v1_A_sign;
    in.coef            = prime256v1_absA;
    in.modulus         = prime256v1_Prime;
    in.basePointX      = prime256v1_GeneratorX;
    in.basePointY      = prime256v1_GeneratorY;
    in.primeOrder      = prime256v1_Order;
    in.pPubKeyCurvePtX = (uint8_t *)in_ns->qx;
    in.pPubKeyCurvePtY = (uint8_t *)in_ns->qy;
    in.RSign           = (uint8_t *)in_ns->r;
    in.SSign           = (uint8_t *)in_ns->s;
    in.hash            = (uint8_t *)in_ns->hash;

    if (HAL_PKA_ECDSAVerif(&hpka, &in, 5000U) != HAL_OK) {
        return 0U;
    }
    return (HAL_PKA_ECDSAVerif_IsValidSignature(&hpka) == SigVer_Result) ? 1U : 0U;
}

/**
  * @}
  */
/* USER CODE END Non_Secure_CallLib */

