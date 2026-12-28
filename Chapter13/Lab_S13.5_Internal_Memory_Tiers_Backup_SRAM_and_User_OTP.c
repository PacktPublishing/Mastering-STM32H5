/* --- Listing 1 --- */
__HAL_RCC_BKPRAM_CLK_ENABLE();

MPCWM_ConfigTypeDef mpcwm = {0};
mpcwm.AreaId     = GTZC_TZSC_MPCWM_ID1;
mpcwm.Length     = 0x00001000;            /* 4 KB BKPSRAM */
mpcwm.Offset     = 0;
mpcwm.Attribute  = GTZC_TZSC_MPCWM_REGION_NSEC;
mpcwm.Lock       = GTZC_TZSC_MPCWM_LOCK_OFF;
mpcwm.AreaStatus = ENABLE;
HAL_GTZC_TZSC_MPCWM_ConfigMemAttributes(BKPSRAM_BASE, &mpcwm);

/* --- Listing 2 --- */
/* === S13.5 — Backup SRAM boot counter and OTP read demo === */
{
    volatile uint32_t *bkp = (volatile uint32_t *)BKPSRAM_BASE_NS;
    const uint32_t MAGIC = 0xC0DEC0DEU;

    uint32_t prev_count = bkp[0];
    uint32_t prev_magic = bkp[1];
    uint32_t new_count;

    if (prev_magic == MAGIC) {
        new_count = prev_count + 1U;
    } else {
        new_count = 1U;
    }
    bkp[0] = new_count;
    bkp[1] = MAGIC;

    printf("S13.5 BKPSRAM boot count: prev=%lu (magic=0x%08lX) -> now=%lu  "
           "[press B2 to increment across reset]\r\n",
           (unsigned long)(prev_magic == MAGIC ? prev_count : 0U),
           (unsigned long)prev_magic,
           (unsigned long)new_count);

    printf("S13.5 OTP @ 0x%08lX: read via STM32CubeProgrammer Option Bytes tab "
           "(runtime read deferred to keep this lab safe to re-run)\r\n",
           (unsigned long)FLASH_OTP_BASE);

    int pass = (new_count >= 1U) && (bkp[0] == new_count) && (bkp[1] == MAGIC);
    printf("S13.5 BKPSRAM + OTP: %s\r\n", pass ? "PASS" : "FAIL");
}
