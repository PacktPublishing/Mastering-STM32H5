/* --- Listing 1 --- */
/* USER CODE BEGIN 2 */
__HAL_RCC_GPIOB_CLK_ENABLE();
GPIO_InitTypeDef bl = {0};
bl.Pin   = GPIO_PIN_8;
bl.Mode  = GPIO_MODE_OUTPUT_PP;
bl.Speed = GPIO_SPEED_FREQ_LOW;
HAL_GPIO_Init(GPIOB, &bl);
HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);
/* USER CODE END 2 */
