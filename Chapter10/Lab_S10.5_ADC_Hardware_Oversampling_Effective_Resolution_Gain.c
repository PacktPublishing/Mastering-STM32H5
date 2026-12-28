/* --- Listing 1 --- */
/* Sample N times into an array; return the min-to-max range as a noise
 * proxy. Smaller range = quieter (more effective bits). */
static uint32_t sample_range(int N)
{
    uint32_t mn = 0xFFFFu, mx = 0;
    for (int i = 0; i < N; i++) {
        HAL_ADC_Start(&hadc2);
        HAL_ADC_PollForConversion(&hadc2, 20);
        uint32_t v = HAL_ADC_GetValue(&hadc2);
        HAL_ADC_Stop(&hadc2);
        if (v < mn) mn = v;
        if (v > mx) mx = v;
    }
    return mx - mn;
}

/* In USER CODE BEGIN 2: hold the DAC at a steady voltage and
 * compare ADC noise with and without oversampling. */
HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 2048);
HAL_Delay(5);

ADC2->CFGR2 &= ~ADC_CFGR2_ROVSE;             /* OVS off — single sample */
uint32_t raw_range = sample_range(100);

ADC2->CFGR2 |= ADC_CFGR2_ROVSE;              /* OVS on — 16x averaged */
uint32_t ovs_range = sample_range(100);

ADC2->CFGR2 &= ~ADC_CFGR2_ROVSE;             /* leave OVS off after the test */
printf("ADC noise: raw range = %lu LSB, OVS@16x range = %lu LSB\r\n",
       raw_range, ovs_range);
