/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
uint8_t spi_tx[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
uint8_t spi_rx[8] = {0};
/* USER CODE END PV */
/* In while loop: */
HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET); /* NSS low */
HAL_StatusTypeDef spi_status = HAL_SPI_TransmitReceive(
&hspi1, spi_tx, spi_rx, 8, 100);
HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET); /* NSS high */
if (spi_status == HAL_OK)
{
    uint8_t pass = 1;
    for (int i = 0; i < 8; i++)
    {
        if (spi_rx[i] != spi_tx[i])
        {
            pass = 0;
            break;
        }
    }
    printf("SPI loopback: %s RX: %02X %02X %02X %02X\r\n",
    pass ? "PASS" : "FAIL",
    spi_rx[0], spi_rx[1], spi_rx[2], spi_rx[3]);
}
else
{
    printf("SPI error: %lu\r\n", HAL_SPI_GetError(&hspi1));
}
