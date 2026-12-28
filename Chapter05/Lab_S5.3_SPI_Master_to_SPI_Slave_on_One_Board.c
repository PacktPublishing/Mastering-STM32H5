/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
#define SPI_XFER_SIZE 16
uint8_t master_tx[SPI_XFER_SIZE] = {
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
    0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00
};
uint8_t master_rx[SPI_XFER_SIZE];
uint8_t slave_rx[SPI_XFER_SIZE];
uint8_t slave_tx[SPI_XFER_SIZE] = {
    0xA1, 0xB2, 0xC3, 0xD4, 0xE5, 0xF6, 0x07, 0x18,
    0x29, 0x3A, 0x4B, 0x5C, 0x6D, 0x7E, 0x8F, 0x90
};
volatile uint8_t slave_done = 0;
volatile uint8_t master_done = 0;
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
/* Force SPI5 slave select active (PF6 not on connector) */
MODIFY_REG(hspi5.Instance->CR1, SPI_CR1_SSI, 0);
/* USER CODE END 2 */
/* USER CODE BEGIN 4 */
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    master_done = 1;
    if (hspi->Instance == SPI5)
    slave_done = 1;
}
/* USER CODE END 4 */
/* In while loop: */
master_done = 0;
slave_done = 0;
/* Arm slave first */
HAL_SPI_TransmitReceive_DMA(&hspi5, slave_tx,
slave_rx, SPI_XFER_SIZE);
/* Assert NSS and trigger master */
HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
HAL_SPI_TransmitReceive_DMA(&hspi1, master_tx, master_rx,
SPI_XFER_SIZE);
/* Wait for both to complete */
uint32_t t = HAL_GetTick();
while ((!master_done || !slave_done) &&
(HAL_GetTick() - t < 100));
HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
/* Cross-verify both directions */
uint8_t pass = 1;
for (int i = 0; i < SPI_XFER_SIZE; i++)
{
    if (master_rx[i] != slave_tx[i]) pass = 0;
    if (slave_rx[i] != master_tx[i]) pass = 0;
}
printf("SPI M/S DMA: %s\r\n", pass ? "PASS" : "FAIL");
