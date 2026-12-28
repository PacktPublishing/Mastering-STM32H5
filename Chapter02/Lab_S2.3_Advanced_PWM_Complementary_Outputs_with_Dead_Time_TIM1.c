/* --- Listing 1 --- */
/* USER CODE BEGIN 2 */
HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
/* Main output */
HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
/* Complementary */ /* USER CODE END 2 */
