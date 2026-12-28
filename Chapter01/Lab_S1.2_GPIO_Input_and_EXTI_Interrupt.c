/* --- Listing 1 --- */
/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_13) {
        HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_4);
    }
}
/* USER CODE END 4 */
