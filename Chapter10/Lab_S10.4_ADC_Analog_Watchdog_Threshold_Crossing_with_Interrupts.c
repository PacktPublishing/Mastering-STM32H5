/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
volatile uint32_t awd_count = 0;
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
/* Clear stale flag, then sweep the DAC across full range and count
 * AWD1 events. ADC2 must be polling continuously for the watchdog to
 * fire — here we sample once per DAC step. */
ADC2->ISR = ADC_ISR_AWD1;
const uint16_t step = 256;
uint32_t crossings = 0;
for (uint32_t dac = 0; dac <= 4095u; dac += step) {
    HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, (uint16_t)dac);
    HAL_Delay(2);
    HAL_ADC_Start(&hadc2);
    HAL_ADC_PollForConversion(&hadc2, 10);
    (void)HAL_ADC_GetValue(&hadc2);
    HAL_ADC_Stop(&hadc2);
    if (ADC2->ISR & ADC_ISR_AWD1) {
        crossings++;
        ADC2->ISR = ADC_ISR_AWD1;       /* clear and re-arm for next sample */
    }
}
printf("ADC AWD threshold crossings (HT=2048): %lu\r\n", crossings);
/* USER CODE END 2 */

/* USER CODE BEGIN 4 */
/* IRQ-driven variant — uncomment to drive an LED instead of polling. */
void HAL_ADC_LevelOutOfWindowCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC2) {
        awd_count++;
        HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_4);   /* LD2 yellow */
    }
}
/* USER CODE END 4 */
