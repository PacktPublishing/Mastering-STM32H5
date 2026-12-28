/* --- Listing 1 --- */
/* 64-point sine LUT: 12-bit unsigned, centered at 2048, amplitude */
2000 */
static const uint16_t sine_lut[64] = {
    2048,2244,2438,2629,2813,2991,3159,3317,3462,3594,3711,3812,3896, 3962,4010,4038,4048,4038,4010,3962,3896,3812,3711,3594,3462,3317, 3159,2991,2813,2629,2438,2244,2048,1852,1658,1467,1283,1105, 937, 779, 634, 502, 385, 284, 200, 134, 86, 58, 48, 58, 86, 134, 200, 284, 385,
    502, 634, 779, 937,1105,1283,1467,1658,1852 };
/* ADC capture buffer */
#define CAP_SIZE 128
uint16_t adc_cap[CAP_SIZE];
volatile uint8_t cap_done = 0;
/* USER CODE BEGIN 2 */
/* Start DAC DMA — outputs sine continuously */
HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_1,
(uint32_t*)sine_lut, 64, DAC_ALIGN_12B_R);
/* Start ADC DMA – captures into adc_cap */
HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_cap, CAP_SIZE);
/* Start TIM15 – triggers both DAC and ADC on each overflow */
HAL_TIM_Base_Start(&htim15);
/* USER CODE END 2 */
/* In HAL_ADC_ConvCpltCallback: signal capture complete then stop */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *h)
{
    HAL_TIM_Base_Stop(&htim15);
    HAL_ADC_Stop_DMA(&hadc1);
    cap_done = 1;
}
/* In while loop: after capture, print first 64 samples */
if (cap_done)
{
    cap_done = 0;
    printf("DAC->ADC round-trip (first 32 samples):\r\n");
    for (int i = 0; i < 32; i++)
    printf(" LUT[%2d]=%4u ADC[%2d]=%4u\r\n", i, sine_lut[i %
    64], i, adc_cap[i]);
}
