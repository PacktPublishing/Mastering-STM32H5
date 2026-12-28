/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* USER CODE BEGIN VTOR_TABLE */

/* Non-secure Vector table to jump to (internal Flash Bank2 here)             */
/* Caution: address must correspond to non-secure internal Flash where is     */
/*          mapped in the non-secure vector table                             */
#define VTOR_TABLE_NS_START_ADDR  0x08100000U

/* USER CODE END VTOR_TABLE*/

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

HASH_HandleTypeDef hhash;

PKA_HandleTypeDef hpka;

RNG_HandleTypeDef hrng;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static void NonSecure_Init(void);
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_GTZC_S_Init(void);
static void MX_HASH_Init(void);
static void MX_RNG_Init(void);
static void MX_PKA_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* Grant Non-Secure access to the FPU coprocessors (CP10/CP11).
   * NSACR is Secure-only writable; CPACR_NS must be written from NS state
   * (Secure writes to CPACR_NS are architecturally ignored on ARMv8-M).
   * The matching CPACR_NS write is in the Non-Secure project's main(). */
  SCB->NSACR |= (1U << 10) | (1U << 11);

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();
  /* GTZC initialisation */
  MX_GTZC_S_Init();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_HASH_Init();
  MX_RNG_Init();
  MX_PKA_Init();
  /* USER CODE BEGIN 2 */

  /* TrustZone bring-up the IOC-generated MX_GTZC_S_Init doesn't cover.
   * Pattern lifted from STM32CubeH5 Templates/TrustZoneEnabled/Secure/main.c. */

  /* (a) SRAM3 (0x20050000, NS RAM region) defaults to Secure-attributed on
   *     H5. Configure MPCBB to release all 20 blocks of SRAM3 to NS-NPRIV
   *     so NS code can use its own stack/heap/.bss AND so GPDMA channels
   *     (which default to NPRIV transactions) can read/write SRAM3 buffers.
   *     If SRAM3 stayed PRIV-attributed, NPRIV DMA writes would be dropped
   *     silently while the channel still reported transfer-complete. */
  __HAL_RCC_GTZC1_CLK_ENABLE();
  {
    MPCBB_ConfigTypeDef MPCBB_desc = {0};
    uint32_t i;
    MPCBB_desc.SecureRWIllegalMode = GTZC_MPCBB_SRWILADIS_ENABLE;
    MPCBB_desc.InvertSecureState   = GTZC_MPCBB_INVSECSTATE_NOT_INVERTED;
    MPCBB_desc.AttributeConfig.MPCBB_LockConfig_array[0] = 0x00000000U;
    for (i = 0; i < 20; i++) {
      MPCBB_desc.AttributeConfig.MPCBB_SecConfig_array[i]  = 0x00000000U; /* NS */
      MPCBB_desc.AttributeConfig.MPCBB_PrivConfig_array[i] = 0x00000000U; /* NPRIV — match GPDMA channel default privilege */
    }
    if (HAL_GTZC_MPCBB_ConfigMem(SRAM3_BASE, &MPCBB_desc) != HAL_OK) {
      Error_Handler();
    }
  }

  /* (b) Release every NS-owned GPIO pin to Non-Secure attribution.
   *     GPIOs default to Secure on H5; setting Security=NS in CubeMX only
   *     toggles the per-pin GTZC SECCFGR bit at IOC-load time, but at
   *     runtime the Secure boot still owns them until we explicitly
   *     hand them to NS via HAL_GPIO_ConfigPinAttributes(...NSEC). */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_0, GPIO_PIN_NSEC);   /* S1.1 LD1_GREEN */
  HAL_GPIO_ConfigPinAttributes(GPIOF, GPIO_PIN_4, GPIO_PIN_NSEC);   /* S1.1 LD2_YELLOW */
  HAL_GPIO_ConfigPinAttributes(GPIOC, GPIO_PIN_13, GPIO_PIN_NSEC);  /* S1.2 USER button */
  HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_NSEC); /* S1.3 USART3 TX/RX */
  HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_5 | GPIO_PIN_6, GPIO_PIN_NSEC); /* S4.x USART2 TX/RX */
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_4, GPIO_PIN_NSEC);   /* S2.1 TIM3_CH1 PWM */
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_0, GPIO_PIN_NSEC);   /* S2.2 TIM2_CH1 input capture */
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_NSEC); /* S2.3 TIM1 CH1/CH1N */
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_5, GPIO_PIN_NSEC);   /* S5.x SPI1_SCK */
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_5, GPIO_PIN_NSEC);   /* S5.x SPI1_MOSI (D11 via SB41) */
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_9, GPIO_PIN_NSEC);   /* S5.x SPI1_MISO */
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_6 | GPIO_PIN_7, GPIO_PIN_NSEC);  /* S6.x I2C1 SCL/SDA */
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_10, GPIO_PIN_NSEC);  /* S6.x I2C2_SCL */
  HAL_GPIO_ConfigPinAttributes(GPIOF, GPIO_PIN_0, GPIO_PIN_NSEC);   /* S6.x I2C2_SDA */
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_NSEC);  /* S7.x I3C1 SCL/SDA */
  HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_0 | GPIO_PIN_1, GPIO_PIN_NSEC);  /* S8.x FDCAN1 RX/TX */
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_4 | GPIO_PIN_6, GPIO_PIN_NSEC);  /* S10.x DAC1_OUT1 (PA4) + ADC2_IN3 (PA6) */
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_2 | GPIO_PIN_12, GPIO_PIN_NSEC); /* S13.1 OCTOSPI1_CLK + S13.4 23LC512 software CS */
  HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_11 | GPIO_PIN_12, GPIO_PIN_NSEC); /* S13.1 OCTOSPI1_IO0/IO1 */
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_6, GPIO_PIN_NSEC);                /* S13.1 OCTOSPI1_NCS */
  HAL_GPIO_ConfigPinAttributes(GPIOC, GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12, GPIO_PIN_NSEC); /* S13.4 SPI3_SCK/MISO/MOSI */
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6, GPIO_PIN_NSEC); /* S15 SAI1 MCLK/SD_B/FS/SCK/SD_A */

  /* USART3 (the VCP) needs GTZC peripheral attribution release too;
   * MX_GTZC_S_Init only attributed RNG/HASH/PKA/TIM6 explicitly, leaving
   * USART3 at default Secure on H5. Without this, NS printf transmits
   * silently fail. */
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_USART3,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_USART2,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_SPI1,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_I2C1,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_I2C2,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_I3C1,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_FDCAN1,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_ADC12,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_DAC1,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_OCTOSPI1,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  /* GTZC_PERIPH_OCTOSPI1_MEM is defined unconditionally in stm32h5xx_hal_gtzc.h
   * but only valid on H573 (TZSC peripheral count is larger when USB_OTG_HS is
   * present). On H563ZI the array index (146) exceeds GTZC_TZSC_PERIPH_NUMBER
   * (123), so HAL_GTZC_TZSC_ConfigPeriphAttributes rejects it with HAL_ERROR
   * and we hang here. Use the MPCWM (Memory Protection Controller —
   * Watermark) API instead — that's the correct API for memory regions on H5,
   * regardless of die variant. Without this, NS reads of 0x90000000 return 0
   * even when OCTOSPI1 has memory-mapped mode enabled and the W25Q is
   * programmed (S13.2 XIP path). Granularity = 128 KB; release the full 16 MB
   * (W25Q128 capacity). */
  {
    MPCWM_ConfigTypeDef mpcwm = {0};
    mpcwm.AreaId     = GTZC_TZSC_MPCWM_ID1;
    mpcwm.Length     = 0x01000000;   /* 16 MB = W25Q128 */
    mpcwm.Offset     = 0;
    mpcwm.Attribute  = GTZC_TZSC_MPCWM_REGION_NSEC;
    mpcwm.Lock       = GTZC_TZSC_MPCWM_LOCK_OFF;
    mpcwm.AreaStatus = ENABLE;       /* without this, SREN=0 and the
                                        subregion is configured but inactive,
                                        so the OCTOSPI memory region falls
                                        back to its default Secure attribute
                                        and NS reads of 0x90000000 silently
                                        return zero. */
    if (HAL_GTZC_TZSC_MPCWM_ConfigMemAttributes(OCTOSPI1_BASE, &mpcwm) != HAL_OK) {
      Error_Handler();
    }
  }

  /* S13.5 — Backup SRAM (4 KB battery-domain SRAM at 0x40036400). Enable
   * the AHB1 BKPSRAM clock + release the BKPSRAM region to NS via MPCWM so
   * the cumulative project's NS code can read/write a boot-count value that
   * survives reset (and survives power-off if VBAT is connected). Same
   * MPCWM API + AreaStatus=ENABLE pattern as the OCTOSPI release above —
   * `GTZC_PERIPH_BKPSRAM` exists in stm32h5xx_hal_gtzc.h but its array
   * index (REG4) exceeds the H563 GTZC_TZSC_PERIPH_NUMBER, so the simpler
   * TZSC peripheral release would HAL_ERROR (same trap as OCTOSPI1_MEM). */
  __HAL_RCC_BKPRAM_CLK_ENABLE();
  {
    MPCWM_ConfigTypeDef mpcwm = {0};
    mpcwm.AreaId     = GTZC_TZSC_MPCWM_ID1;
    mpcwm.Length     = 0x00001000;   /* 4 KB BKPSRAM */
    mpcwm.Offset     = 0;
    mpcwm.Attribute  = GTZC_TZSC_MPCWM_REGION_NSEC;
    mpcwm.Lock       = GTZC_TZSC_MPCWM_LOCK_OFF;
    mpcwm.AreaStatus = ENABLE;
    if (HAL_GTZC_TZSC_MPCWM_ConfigMemAttributes(BKPSRAM_BASE, &mpcwm) != HAL_OK) {
      Error_Handler();
    }
  }

  /* S13.5 — Read 16 bytes of user-OTP from Secure (NS reads of FLASH_OTP_BASE
   * = 0x08FFF000 hardfault on the v3 partition layout — flash is Secure-only
   * for high addresses). Stash the bytes at a reserved offset in BKPSRAM so
   * NS code can display them without needing flash-region attribution work
   * or an NSC veneer.  BKPSRAM layout used by S13.5:
   *   [0..3]   uint32_t boot_count
   *   [4..7]   uint32_t magic (0xC0DEC0DE)
   *   [16..31] 16 bytes copied from FLASH_OTP_BASE (Secure-side read result) */
  /* OTP read from Secure deferred — initial Secure-side dereference of
   * FLASH_OTP_BASE caused a silent boot hang on this v3 partition; the
   * 0x08FFF000 OTP region appears not to be mapped through to the Secure
   * AHB matrix at this stage of boot. Customer can still read OTP via
   * STM32CubeProgrammer (Option Bytes → User OTP) per the lab text. */

  /* S14.5 — FLASH option bytes (OPTSR_CUR, WRP1R_CUR, WRP2R_CUR) are
   * NS-readable directly on H5 (option-byte status carries no secrets,
   * the architecture exposes them); no Secure-side stash needed.
   * NS code reads them via FLASH_NS-> and prints. */

  /* S14.4 stash moved below — must run AFTER SECUREFAULTENA is set in
   * step (d), otherwise NS sees SHCSR with the bit still clear and S14.4
   * reports the boundary as unarmed when it actually IS armed. */
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_SPI3,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_SAI1,
                                            GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
  }

  /* S15 — route GPDMA2 channels 4 (SAI1_A TX) and 5 (SAI1_B RX) IRQs to
   * Non-Secure. CubeMX's IOC has these channels in NVIC2 (NS) only by
   * IPParameters, but the partition_stm32h563xx.h NVIC_INIT_ITNS2_VAL
   * doesn't set bits 30/31 — the channels were added in user code (via
   * SAI MspInit), not the IOC, so the partition file's static ITNS bits
   * miss them. Without ITNS=1, GPDMA channel completion IRQs are routed
   * to Secure and never reach the NS HAL_DMA_IRQHandler — DMA finishes
   * but TxCpltCallback never fires. */
  NVIC_SetTargetState(GPDMA2_Channel4_IRQn);
  NVIC_SetTargetState(GPDMA2_Channel5_IRQn);

  /* (c) Release every GPDMA1 + GPDMA2 channel to Non-Secure, NPRIV.
   *     The parent peripherals are NS at the GTZC TZSC level (default on
   *     H5), but each GPDMA peripheral has its OWN per-channel SECCFGR
   *     and PRIVCFGR registers inside its register block — and those
   *     default every channel to Secure + Privileged on a TZ-enabled
   *     chip. Without clearing them, NS-side HAL_DMA_Init writes fall
   *     on the floor and HAL_DMA_PollForTransfer can still return
   *     HAL_OK with no data moved. We also need to match the channel
   *     privilege to the MPCBB attribution of the target memory: SRAM3
   *     is NPRIV (step (a)), so the channels are NPRIV here too. If you
   *     ever tighten SRAM3 to PRIV, set PRIVCFGR=0xFF in step (b) too
   *     or DMA writes will be silently dropped at the bus matrix. */
  __HAL_RCC_GPDMA1_CLK_ENABLE();
  __HAL_RCC_GPDMA2_CLK_ENABLE();
  {
    static DMA_HandleTypeDef tmp;
    DMA_Channel_TypeDef *gpdma1_ch[] = {
      GPDMA1_Channel0, GPDMA1_Channel1, GPDMA1_Channel2, GPDMA1_Channel3,
      GPDMA1_Channel4, GPDMA1_Channel5, GPDMA1_Channel6, GPDMA1_Channel7
    };
    DMA_Channel_TypeDef *gpdma2_ch[] = {
      GPDMA2_Channel0, GPDMA2_Channel1, GPDMA2_Channel2, GPDMA2_Channel3,
      GPDMA2_Channel4, GPDMA2_Channel5, GPDMA2_Channel6, GPDMA2_Channel7
    };
    /* Three things must flip per channel: the channel-level SECCFGR bit
     * (controls who may program the channel registers) AND the CTR1 SSEC
     * and DSEC bits (control whether each transaction issues Secure or
     * Non-Secure on the bus master). MPCBB attributes SRAM3 as NS, so a
     * Secure DMA transaction would be blocked at the bus matrix even if
     * the channel itself is NS-programmable.
     *
     * Order matters: clear CTR1.SSEC/DSEC FIRST (while channel is still
     * Secure-attributed and Secure-state writes to CTR1 are accepted),
     * THEN flip SECCFGR/PRIVCFGR to release the channel to NS. After
     * SECCFGR is cleared, only NS code can write CTR1 — and the HAL's
     * MODIFY_REG mask in HAL_DMA_Init explicitly preserves SSEC/DSEC so
     * NS code never tries to clear them. */
    for (uint32_t i = 0; i < 8; i++) {
      gpdma1_ch[i]->CTR1 &= ~(DMA_CTR1_SSEC | DMA_CTR1_DSEC);
      gpdma2_ch[i]->CTR1 &= ~(DMA_CTR1_SSEC | DMA_CTR1_DSEC);
    }
    GPDMA1->SECCFGR  = 0U;  /* all 8 channels NS */
    GPDMA1->PRIVCFGR = 0U;  /* all 8 channels NPRIV — matches the NPRIV
                             * MPCBB attribution on SRAM3 (see (a) above).
                             * If you tighten SRAM3 to PRIV later, switch
                             * this to 0xFF as well or DMA writes will be
                             * silently dropped at the bus matrix. */
    GPDMA2->SECCFGR  = 0U;
    GPDMA2->PRIVCFGR = 0U;
    (void)tmp; (void)gpdma1_ch; (void)gpdma2_ch;  /* keep the HAL handle ref alive for the future case */
  }

  /* (d) Enable the SecureFault handler explicitly. Without SECUREFAULTENA,
   *     SecureFaults escalate silently to HardFault and we lose all
   *     SFSR/SFAR diagnostic info. */
  SCB->SHCSR |= SCB_SHCSR_SECUREFAULTENA_Msk;

  /* S14.4 — Now that SECUREFAULTENA is set and the rest of TZ bring-up
   * is complete, snapshot the partition data structures into BKPSRAM at
   * offset 64. NS reads them and prints. SAU + SCB->SHCSR are Secure-only
   * — this is the read-only equivalent of the SecureFault demo (no fault,
   * no reset). Writing through the NS alias (BKPSRAM_BASE_NS = 0x40036400)
   * — Secure code can access NS-aliased addresses freely, and NS reads
   * the same physical memory there. */
  {
    volatile uint32_t *bkp_tz = (volatile uint32_t *)(BKPSRAM_BASE_NS + 64);
    bkp_tz[0] = SAU->CTRL;
    bkp_tz[1] = SAU->TYPE;
    SAU->RNR = 0u; bkp_tz[2] = SAU->RBAR; bkp_tz[3] = SAU->RLAR;
    SAU->RNR = 1u; bkp_tz[4] = SAU->RBAR; bkp_tz[5] = SAU->RLAR;
    bkp_tz[6] = SCB->SHCSR;
    bkp_tz[7] = 0xFEEDFACEu;
  }

  /* (e) Suspend the Secure SysTick so it does not preempt the NS reset
   *     handler. Secure SysTick is resumed inside NSC veneers if needed. */
  HAL_SuspendTick();

  /* USER CODE END 2 */

  /*************** Setup and jump to non-secure *******************************/

  NonSecure_Init();

  /* Non-secure software does not return, this code is not executed */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief  Non-secure call function
  *         This function is responsible for Non-secure initialization and switch
  *         to non-secure state
  * @retval None
  */
static void NonSecure_Init(void)
{
  funcptr_NS NonSecure_ResetHandler;

  SCB_NS->VTOR = VTOR_TABLE_NS_START_ADDR;

  /* Set non-secure main stack (MSP_NS) */
  __TZ_set_MSP_NS((*(uint32_t *)VTOR_TABLE_NS_START_ADDR));

  /* Get non-secure reset handler */
  NonSecure_ResetHandler = (funcptr_NS)(*((uint32_t *)((VTOR_TABLE_NS_START_ADDR) + 4U)));

  /* Start non-secure state software application */
  NonSecure_ResetHandler();
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Configure LSE Drive Capability
  *  Warning : Only applied when the LSE is disabled.
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48|RCC_OSCILLATORTYPE_LSI
                              |RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLL1_SOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 62;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 3;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1_VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1_VCORANGE_WIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 4096;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_PCLK3;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the programming delay
  */
  __HAL_FLASH_SET_PROGRAM_DELAY(FLASH_PROGRAMMING_DELAY_2);
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_CKPER|RCC_PERIPHCLK_SAI1;
  PeriphClkInitStruct.PLL2.PLL2Source = RCC_PLL2_SOURCE_HSE;
  PeriphClkInitStruct.PLL2.PLL2M = 1;
  PeriphClkInitStruct.PLL2.PLL2N = 56;
  PeriphClkInitStruct.PLL2.PLL2P = 40;
  PeriphClkInitStruct.PLL2.PLL2Q = 40;
  PeriphClkInitStruct.PLL2.PLL2R = 40;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2_VCIRANGE_3;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2_VCORANGE_WIDE;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 3670;
  PeriphClkInitStruct.PLL2.PLL2ClockOut = RCC_PLL2_DIVP;
  PeriphClkInitStruct.CkperClockSelection = RCC_CLKPSOURCE_HSI;
  PeriphClkInitStruct.Sai1ClockSelection = RCC_SAI1CLKSOURCE_PLL2P;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GTZC_S Initialization Function
  * @param None
  * @retval None
  */
static void MX_GTZC_S_Init(void)
{

  /* USER CODE BEGIN GTZC_S_Init 0 */

  /* USER CODE END GTZC_S_Init 0 */

  MPCBB_ConfigTypeDef MPCBB_Area_Desc = {0};

  /* USER CODE BEGIN GTZC_S_Init 1 */

  /* USER CODE END GTZC_S_Init 1 */
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_TIM6, GTZC_TZSC_PERIPH_SEC|GTZC_TZSC_PERIPH_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_HASH, GTZC_TZSC_PERIPH_SEC|GTZC_TZSC_PERIPH_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_RNG, GTZC_TZSC_PERIPH_SEC|GTZC_TZSC_PERIPH_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_PKA, GTZC_TZSC_PERIPH_SEC|GTZC_TZSC_PERIPH_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  MPCBB_Area_Desc.SecureRWIllegalMode = GTZC_MPCBB_SRWILADIS_ENABLE;
  MPCBB_Area_Desc.InvertSecureState = GTZC_MPCBB_INVSECSTATE_NOT_INVERTED;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[0] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[1] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[2] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[3] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[4] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[5] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[6] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[7] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[8] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[9] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[10] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[11] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[12] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[13] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[14] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[15] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[16] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[17] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[18] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_SecConfig_array[19] =   0x00000000;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[0] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[1] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[2] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[3] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[4] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[5] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[6] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[7] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[8] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[9] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[10] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[11] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[12] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[13] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[14] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[15] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[16] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[17] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[18] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_PrivConfig_array[19] =   0xFFFFFFFF;
  MPCBB_Area_Desc.AttributeConfig.MPCBB_LockConfig_array[0] =   0x00000000;
  if (HAL_GTZC_MPCBB_ConfigMem(SRAM3_BASE, &MPCBB_Area_Desc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN GTZC_S_Init 2 */

  /* USER CODE END GTZC_S_Init 2 */

}

/**
  * @brief HASH Initialization Function
  * @param None
  * @retval None
  */
static void MX_HASH_Init(void)
{

  /* USER CODE BEGIN HASH_Init 0 */

  /* USER CODE END HASH_Init 0 */

  /* USER CODE BEGIN HASH_Init 1 */

  /* USER CODE END HASH_Init 1 */
  hhash.Instance = HASH;
  hhash.Init.DataType = HASH_NO_SWAP;
  hhash.Init.Algorithm = HASH_ALGOSELECTION_SHA1;
  if (HAL_HASH_Init(&hhash) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN HASH_Init 2 */
  /* Override CubeMX defaults: SHA-256 (not SHA-1) and BYTE_SWAP DataType.
   * The HASH_NO_SWAP default produces wrong digests on H5 because the
   * peripheral expects MSB-first bytes within each 32-bit register write,
   * and newlib writes LSB-first by default — see §H5-HAL-2 in the V1
   * addendum. Re-init with the right values. */
  hhash.Init.DataType  = HASH_BYTE_SWAP;
  hhash.Init.Algorithm = HASH_ALGOSELECTION_SHA256;
  if (HAL_HASH_Init(&hhash) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE END HASH_Init 2 */

}

/**
  * @brief PKA Initialization Function
  * @param None
  * @retval None
  */
static void MX_PKA_Init(void)
{

  /* USER CODE BEGIN PKA_Init 0 */

  /* USER CODE END PKA_Init 0 */

  /* USER CODE BEGIN PKA_Init 1 */

  /* USER CODE END PKA_Init 1 */
  hpka.Instance = PKA;
  if (HAL_PKA_Init(&hpka) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN PKA_Init 2 */

  /* USER CODE END PKA_Init 2 */

}

/**
  * @brief RNG Initialization Function
  * @param None
  * @retval None
  */
static void MX_RNG_Init(void)
{

  /* USER CODE BEGIN RNG_Init 0 */

  /* USER CODE END RNG_Init 0 */

  /* USER CODE BEGIN RNG_Init 1 */

  /* USER CODE END RNG_Init 1 */
  hrng.Instance = RNG;
  hrng.Init.ClockErrorDetection = RNG_CED_ENABLE;
  if (HAL_RNG_Init(&hrng) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RNG_Init 2 */

  /* USER CODE END RNG_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  /*IO attributes management functions */
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_6|GPIO_PIN_8|GPIO_PIN_9, GPIO_PIN_NSEC);

  /*IO attributes management functions */
  HAL_GPIO_ConfigPinAttributes(GPIOC, GPIO_PIN_13|GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12, GPIO_PIN_NSEC);

  /*IO attributes management functions */
  HAL_GPIO_ConfigPinAttributes(GPIOF, GPIO_PIN_0|GPIO_PIN_4, GPIO_PIN_NSEC);

  /*IO attributes management functions */
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_4
                          |GPIO_PIN_5|GPIO_PIN_7|GPIO_PIN_11|GPIO_PIN_12, GPIO_PIN_NSEC);

  /*IO attributes management functions */
  HAL_GPIO_ConfigPinAttributes(GPIOB, LD1_GREEN_Pin|GPIO_PIN_2|GPIO_PIN_10|GPIO_PIN_15
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7
                          |GPIO_PIN_8|GPIO_PIN_9, GPIO_PIN_NSEC);

  /*IO attributes management functions */
  HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_11|GPIO_PIN_12
                          |GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_5|GPIO_PIN_6, GPIO_PIN_NSEC);

  /*IO attributes management functions */
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_6|GPIO_PIN_9|GPIO_PIN_11|GPIO_PIN_12
                          |GPIO_PIN_13, GPIO_PIN_NSEC);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};
  MPU_Attributes_InitTypeDef MPU_AttributesInit = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region 0 and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x08FFF000;
  MPU_InitStruct.LimitAddress = 0x08FFFFFF;
  MPU_InitStruct.AttributesIndex = MPU_ATTRIBUTES_NUMBER0;
  MPU_InitStruct.AccessPermission = MPU_REGION_ALL_RO;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Attribute 0 and the memory to be protected
  */
  MPU_AttributesInit.Number = MPU_ATTRIBUTES_NUMBER0;
  MPU_AttributesInit.Attributes = INNER_OUTER(MPU_NOT_CACHEABLE);

  HAL_MPU_ConfigMemoryAttributes(&MPU_AttributesInit);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
