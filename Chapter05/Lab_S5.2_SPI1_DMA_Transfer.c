/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
volatile uint8_t spi_dma_done = 0;
uint8_t spi_tx_dma[32];
uint8_t spi_rx_dma[32];
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
for (int i = 0; i < 32; i++)
spi_tx_dma[i] = (uint8_t)(i * 3 + 1);
/* USER CODE END 2 */
/* USER CODE BEGIN 4 */
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    spi_dma_done = 1;
}
/* USER CODE END 4 */
/* In while loop: */
HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
HAL_SPI_TransmitReceive_DMA(&hspi1, spi_tx_dma, spi_rx_dma, 32);
/* Wait for completion */
uint32_t t = HAL_GetTick();
while (!spi_dma_done && (HAL_GetTick() - t < 100));
HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
spi_dma_done = 0;
/* Verify loopback */
uint8_t pass = 1;
for (int i = 0; i < 32; i++)
{
    if (spi_rx_dma[i] != spi_tx_dma[i])
    {
        pass = 0;
        break;
    }
}
printf("SPI DMA loopback: %s\r\n", pass ? "PASS" : "FAIL");
