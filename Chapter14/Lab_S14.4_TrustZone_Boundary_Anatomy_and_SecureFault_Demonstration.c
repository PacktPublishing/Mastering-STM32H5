/* --- Listing 1 --- */
/* secure_services.c — append */

typedef struct {
    uint32_t sfsr;        /* SCB->SFSR — Secure Fault Status Register */
    uint32_t sfar;        /* SCB->SFAR — Secure Fault Address Register */
    uint32_t pc_at_fault; /* PC pushed by exception entry */
    uint32_t lr_at_fault; /* LR pushed by exception entry */
} SecureFault_Snapshot_t;

static volatile SecureFault_Snapshot_t s_secfault;

/* The vector table in startup_stm32h563xx_s.s routes SecureFault
 * (vector offset 0x1C) here. CubeMX emits a default empty body
 * when it generates the Secure project — replace it with this. */
void SecureFault_Handler(void)
{
    s_secfault.sfsr = SCB->SFSR;
    s_secfault.sfar = (SCB->SFSR & SCB_SFSR_SFARVALID_Msk)
                          ? SCB->SFAR
                          : 0xDEADBEEFU;

    /* The faulting LR/PC sit on the Secure stack frame the hardware
     * pushed on exception entry. MSP points at it for a Handler-mode
     * fault from Thread mode. */
    uint32_t *frame;
    __asm__ volatile ("mrs %0, MSP" : "=r"(frame));
    s_secfault.pc_at_fault = frame[6];
    s_secfault.lr_at_fault = frame[5];

    __BKPT(0);          /* halt for debugger inspection */
    while (1) { }       /* never resume from a SecureFault */
}

/* --- Listing 2 --- */
/* secure_services.h — append */
void Secure_GetLastFault(uint32_t *out_sfsr,
                         uint32_t *out_sfar,
                         uint32_t *out_pc,
                         uint32_t *out_lr);

/* secure_services.c — append */
void __attribute__((cmse_nonsecure_entry))
Secure_GetLastFault(uint32_t *out_sfsr, uint32_t *out_sfar,
                    uint32_t *out_pc,   uint32_t *out_lr)
{
    if (cmse_check_address_range(out_sfsr, 4U, CMSE_NONSECURE | CMSE_MPU_READWRITE) == NULL) return;
    if (cmse_check_address_range(out_sfar, 4U, CMSE_NONSECURE | CMSE_MPU_READWRITE) == NULL) return;
    if (cmse_check_address_range(out_pc,   4U, CMSE_NONSECURE | CMSE_MPU_READWRITE) == NULL) return;
    if (cmse_check_address_range(out_lr,   4U, CMSE_NONSECURE | CMSE_MPU_READWRITE) == NULL) return;
    *out_sfsr = s_secfault.sfsr;
    *out_sfar = s_secfault.sfar;
    *out_pc   = s_secfault.pc_at_fault;
    *out_lr   = s_secfault.lr_at_fault;
}

/* --- Listing 3 --- */
/* USER CODE BEGIN PV */
/* RNG_DR at the Secure-aliased peripheral address. The RNG was marked
 * Secure in S14.1, so this is exactly the load NS code must not perform. */
#define RNG_DR_SECURE_ALIAS  ((volatile uint32_t *)0x520C0808UL)
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
{
    /* Legal path: NS calls the NSC veneer, which crosses the boundary
     * cleanly and returns one TRNG sample. */
    uint32_t legal = Secure_GetRandom();
    printf("Legal random via veneer:  0x%08lX\r\n", legal);

    printf("About to read RNG_DR directly from Non-Secure...\r\n");
    /* Flush the UART so the message lands before the chip halts. */
    HAL_Delay(50);

    /* Illegal path: NS load instruction targeting a Secure-attributed
     * address. The MOV is fetched and decoded fine — it is the bus
     * transaction that the SAU+GTZC veto, raising SecureFault on the
     * very next cycle. We do not return from the next line. */
    uint32_t leaked = *RNG_DR_SECURE_ALIAS;

    /* If you ever read this print line, the SAU is misconfigured. */
    printf("Boundary breached: 0x%08lX (this should not happen)\r\n",
           leaked);
}
/* USER CODE END 2 */
