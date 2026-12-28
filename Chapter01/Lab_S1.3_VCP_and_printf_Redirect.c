/* --- Listing 1 --- */
/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */
/* USER CODE BEGIN 0 */
/* Retarget printf to USART3 */
int __io_putchar(int ch)
{
    HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}
/* USER CODE END 0 */
/* Add below the S1.1 blink code in the while loop: */
static uint32_t count = 0;
printf("Heartbeat: %lu Tick: %lu ms\r\n", count++, HAL_GetTick());
