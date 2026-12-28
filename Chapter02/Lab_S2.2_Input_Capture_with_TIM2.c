/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
volatile uint32_t ic_rising = 0;
volatile uint32_t ic_falling = 0;
volatile uint32_t period_us = 0;
volatile uint32_t high_us = 0;
volatile uint8_t edge_state = 0; /* 0=waiting rising, 1=waiting falling */
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
/* USER CODE END 2 */

/* --- Listing 2 --- */
/* USER CODE BEGIN 4 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2 &&
    htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        if (edge_state == 0) {
            /* Captured rising edge */
            ic_rising = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
            /* Reconfigure to capture falling edge */
            __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1,
            TIM_INPUTCHANNELPOLARITY_FALLING);
            edge_state = 1;
        }
        else {
            /* Captured falling edge */
            ic_falling = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
            high_us = ic_falling - ic_rising; /* HIGH phase duration (us) */
            /* Reconfigure to capture next rising edge */
            __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1,
            TIM_INPUTCHANNELPOLARITY_RISING);
            edge_state = 0;
        }
    }
}
/* USER CODE END 4 */
/* In the while loop: */
printf("High: %lu us Duty: approx %lu%%\r\n", high_us, high_us / 10);
