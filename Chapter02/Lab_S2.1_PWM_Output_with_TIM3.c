/* --- Listing 1 --- */
/* USER CODE BEGIN 2 */
HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
/* USER CODE END 2 */
/* Add to HAL_GPIO_EXTI_Rising_Callback (button ISR from Lab 1.2): */
static uint32_t duty = 500;
duty = (duty + 100) % 1000;
__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, duty);
printf("PWM duty: %lu/1000 = %lu%%\r\n", duty, duty / 10);
