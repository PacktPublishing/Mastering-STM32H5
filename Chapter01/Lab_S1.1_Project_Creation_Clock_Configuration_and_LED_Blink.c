/* --- Listing 1 --- */
/* USER CODE BEGIN 1 */
/* Grant Non-Secure access to the FPU coprocessors (CP10/CP11).
 * NSACR is Secure-writable only; the matching CPACR_NS write must come
 * from NS state because Secure writes to CPACR_NS are architecturally
 * ignored on ARMv8-M. The NS write lives in the Non-Secure main below. */
SCB->NSACR |= (1U << 10) | (1U << 11);
/* USER CODE END 1 */

/* --- Listing 2 --- */
/* USER CODE BEGIN 2 */

/* (a) SRAM3 (0x20050000, the Non-Secure RAM region) defaults to
 *     Secure-attributed on H5. Configure MPCBB to release all 20
 *     16-KB blocks of SRAM3 to Non-Secure, Non-Privileged so NS
 *     code can use its own stack, heap, and .bss — and so that
 *     GPDMA channels (which boot NPRIV by default; see step (c))
 *     can read and write the same SRAM3 buffers without their
 *     transactions being silently rejected by the bus matrix.
 *     Without this, NS data writes raise attribution faults and
 *     NS-issued DMA writes vanish into the bit bucket. */
__HAL_RCC_GTZC1_CLK_ENABLE();
{
    MPCBB_ConfigTypeDef MPCBB_desc = {0};
    uint32_t i;
    MPCBB_desc.SecureRWIllegalMode = GTZC_MPCBB_SRWILADIS_ENABLE;
    MPCBB_desc.InvertSecureState   = GTZC_MPCBB_INVSECSTATE_NOT_INVERTED;
    MPCBB_desc.AttributeConfig.MPCBB_LockConfig_array[0] = 0x00000000U;
    for (i = 0; i < 20; i++) {
        MPCBB_desc.AttributeConfig.MPCBB_SecConfig_array[i]  = 0x00000000U; /* NS */
        MPCBB_desc.AttributeConfig.MPCBB_PrivConfig_array[i] = 0x00000000U; /* NPRIV */
    }
    if (HAL_GTZC_MPCBB_ConfigMem(SRAM3_BASE, &MPCBB_desc) != HAL_OK) {
        Error_Handler();
    }
}

/* (b) Release every NS-owned GPIO pin and the USART3 peripheral to
 *     Non-Secure attribution. GPIOs default Secure on H5 even after
 *     Security=NS is set per-pin in CubeMX (the IOC field only writes
 *     the boot-time SECCFGR; runtime ownership still has to be handed
 *     over). USART3 likewise stays Secure unless GTZC TZSC says NS. */
__HAL_RCC_GPIOA_CLK_ENABLE();
__HAL_RCC_GPIOB_CLK_ENABLE();
__HAL_RCC_GPIOC_CLK_ENABLE();
__HAL_RCC_GPIOD_CLK_ENABLE();
__HAL_RCC_GPIOE_CLK_ENABLE();
__HAL_RCC_GPIOF_CLK_ENABLE();
__HAL_RCC_GPIOG_CLK_ENABLE();
HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_0,  GPIO_PIN_NSEC);   /* LD1_GREEN */
HAL_GPIO_ConfigPinAttributes(GPIOF, GPIO_PIN_4,  GPIO_PIN_NSEC);   /* LD2_YELLOW */
HAL_GPIO_ConfigPinAttributes(GPIOC, GPIO_PIN_13, GPIO_PIN_NSEC);   /* USER button */
HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_8 | GPIO_PIN_9, GPIO_PIN_NSEC); /* USART3 TX/RX */

if (HAL_GTZC_TZSC_ConfigPeriphAttributes(GTZC_PERIPH_USART3,
                                          GTZC_TZSC_PERIPH_NSEC) != HAL_OK) {
    Error_Handler();
}

/* (c) Release every GPDMA channel to Non-Secure, Non-Privileged. Each
 *     GPDMA controller carries its own per-channel SECCFGR and PRIVCFGR
 *     registers — separate from the GTZC TZSC peripheral attribution
 *     above — and on a TZ-enabled chip every channel boots Secure +
 *     Privileged. Two consequences if you forget this step. (1) NS code
 *     can't program a Secure-attributed channel, so HAL_DMA_Init writes
 *     silently fall on the floor. (2) The privilege bit must MATCH the
 *     MPCBB privilege of the destination memory; we set SRAM3 to NS-
 *     NPRIV in step (a), so the channels need NPRIV too. If they don't
 *     match, the bus matrix drops the writes silently while the channel
 *     still reports transfer-complete and decrements its byte counter —
 *     a particularly nasty failure mode because every HAL call returns
 *     HAL_OK. */
__HAL_RCC_GPDMA1_CLK_ENABLE();
__HAL_RCC_GPDMA2_CLK_ENABLE();
GPDMA1->SECCFGR  = 0U;  /* all 8 channels NS */
GPDMA1->PRIVCFGR = 0U;  /* all 8 channels NPRIV */
GPDMA2->SECCFGR  = 0U;
GPDMA2->PRIVCFGR = 0U;

/* (d) Enable the SecureFault handler explicitly. The hardware default
 *     escalates SecureFault to HardFault and discards the SFSR/SFAR
 *     diagnostic info, which makes any later partition violation
 *     painful to debug. Lab S14.4 builds on this hook to inspect the
 *     fault state when NS code deliberately violates the boundary. */
SCB->SHCSR |= SCB_SHCSR_SECUREFAULTENA_Msk;

/* (e) Suspend the Secure SysTick before transferring to Non-Secure.
 *     Otherwise the Secure timer interrupt can preempt the NS reset
 *     handler at unpredictable points during NS startup. */
HAL_SuspendTick();

/* USER CODE END 2 */

/* --- Listing 3 --- */
/* USER CODE BEGIN 1 */
/* Enable FPU access for Non-Secure state. Required from NS code itself
 * because writes to CPACR_NS from Secure are architecturally ignored
 * on ARMv8-M; the matching NSACR enable was set in the Secure main. */
SCB->CPACR |= (3UL << 20) | (3UL << 22);
__DSB();
__ISB();
/* USER CODE END 1 */

/* --- Listing 4 --- */
/* USER CODE BEGIN WHILE */
while (1)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_Delay(500);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
    HAL_Delay(500);
    /* USER CODE END WHILE */
}
