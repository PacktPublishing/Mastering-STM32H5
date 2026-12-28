/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
#define ADC_BUF_SIZE 1000  /* Total buffer — two halves of 500 */
uint16_t adc_buf[ADC_BUF_SIZE];
volatile uint8_t half_ready = 0;
volatile uint8_t full_ready = 0;
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buf, ADC_BUF_SIZE);
HAL_TIM_Base_Start(&htim15);  /* Start trigger source last */
/* USER CODE END 2 */
/* USER CODE BEGIN 4 */
/* Half-complete: first 500 samples are ready, DMA is filling second 500 */
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
        half_ready = 1;
}
/* Full-complete: second 500 samples are ready, DMA is filling first 500 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    full_ready = 1;
}
/* USER CODE END 4 */
/* Processing helper */
static void process_block(const uint16_t *block, uint16_t len, const char *label)
{
    uint32_t sum = 0, mn = 4095, mx = 0;
    for (int i = 0; i < len; i++)
    {
        sum += block[i];
        if (block[i] < mn) mn = block[i];
        if (block[i] > mx) mx = block[i];
    }
    uint32_t avg = sum / len;
    printf("%s: avg=%lu (%lu mV) min=%lu max=%lu\r\n", label, avg, avg
    * 3300UL / 4095UL, mn, mx);
}
/* In while loop – non-blocking processing */
if (half_ready)
{
    half_ready = 0;
    process_block(&adc_buf[0], ADC_BUF_SIZE/2, "HALF");
}
if (full_ready)
{
    full_ready = 0;
    process_block(&adc_buf[ADC_BUF_SIZE/2], ADC_BUF_SIZE/2, "FULL");
}
