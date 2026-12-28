/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
uint8_t rx_it_buf[32];
volatile uint8_t rx_it_done = 0;
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
/* Arm the interrupt receive -- returns immediately */
/* 14 = length of "Hello USART2\r\n" */
HAL_UART_Receive_IT(&huart2, rx_it_buf, 14);
/* USER CODE END 2 */
/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2)
    {
        rx_it_done = 1;
        /* Re-arm for next reception */
        HAL_UART_Receive_IT(&huart2, rx_it_buf, 14);
    }
}
/* USER CODE END 4 */
/* In while loop (replaces the S4.1 polling code): */
HAL_UART_Transmit(&huart2, tx_msg, sizeof(tx_msg) - 1, 100);
if (rx_it_done)
{
    rx_it_done = 0;
    printf("IT RX: %.*s\r\n", 14, rx_it_buf);
}
