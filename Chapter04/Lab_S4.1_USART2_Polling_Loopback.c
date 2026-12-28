/* --- Listing 1 --- */
/* USER CODE BEGIN 2 */
uint8_t tx_msg[] = "Hello USART2\r\n";
uint8_t rx_buf[16];
/* USER CODE END 2 */
/* In while loop: */
/* Lab S4.1: USART2 polling loopback -- byte by byte */
uint8_t rx_ok = 1;
for (int i = 0; i < (int)(sizeof(tx_msg) - 1); i++)
{
    HAL_UART_Transmit(&huart2, &tx_msg[i], 1, 10);
    if (HAL_UART_Receive(&huart2, &rx_buf[i], 1, 10) != HAL_OK)
    {
        rx_ok = 0;
        break;
    }
}
if (rx_ok)
printf("RX OK: %.*s\r\n", (int)(sizeof(tx_msg) - 1), rx_buf);
else
printf("RX timeout\r\n");
