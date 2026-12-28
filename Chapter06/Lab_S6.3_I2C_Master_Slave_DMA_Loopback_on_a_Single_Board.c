/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
#define SLAVE_ADDR 0x50 /* 7-bit slave address */
#define XFER_SIZE 8
uint8_t master_tx[XFER_SIZE] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60,
    0x70, 0x80};
uint8_t master_rx[XFER_SIZE];
uint8_t slave_rx[XFER_SIZE];
uint8_t slave_tx[XFER_SIZE] = {0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0,
    0x00, 0x11};
volatile uint8_t master_tx_done = 0;
volatile uint8_t master_rx_done = 0;
volatile uint8_t slave_rx_done = 0;
volatile uint8_t slave_tx_done = 0;
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
/* ARM SLAVE FIRST — slave must be listening before master transmits */
HAL_I2C_Slave_Receive_DMA(&hi2c2, slave_rx, XFER_SIZE);
/* USER CODE END 2 */
/* USER CODE BEGIN 4 */
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C1) master_tx_done = 1;
}
void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C1) master_rx_done = 1;
}
void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C2)
    {
        slave_rx_done = 1;
        /* Re-arm slave transmit so it can respond to a read */
        HAL_I2C_Slave_Transmit_DMA(&hi2c2, slave_tx, XFER_SIZE);
    }
}
void HAL_I2C_SlaveTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C2) slave_tx_done = 1;
}
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    printf("I2C Error on %s: 0x%08lX\r\n", hi2c->Instance == I2C1 ? "I2C1" : "I2C2", HAL_I2C_GetError(hi2c));
}
/* USER CODE END 4 */
/* In while loop –- Test 1: Master WRITE to Slave */
master_tx_done = 0;
slave_rx_done = 0;
HAL_I2C_Slave_Receive_DMA(&hi2c2, slave_rx, XFER_SIZE);
HAL_I2C_Master_Transmit_DMA(&hi2c1, (SLAVE_ADDR << 1), master_tx,
XFER_SIZE);
uint32_t t = HAL_GetTick();
while ((!master_tx_done || !slave_rx_done) && (HAL_GetTick()-t
<
200));
uint8_t write_pass = 1;
for (int i = 0; i < XFER_SIZE; i++)
if (slave_rx[i] != master_tx[i]) { write_pass = 0;
    break;
}
printf("I2C Write: %s\r\n", write_pass ? "PASS" : "FAIL");
HAL_Delay(10);
/* Test 2: Master READ from Slave */
master_rx_done = 0;
slave_tx_done = 0;
HAL_I2C_Slave_Transmit_DMA(&hi2c2, slave_tx, XFER_SIZE);
HAL_I2C_Master_Receive_DMA(&hi2c1, (SLAVE_ADDR << 1), master_rx,
XFER_SIZE);
t = HAL_GetTick();
while ((!master_rx_done || !slave_tx_done) && (HAL_GetTick()-t < 200));
uint8_t read_pass = 1;
for (int i = 0; i < XFER_SIZE; i++)
if (master_rx[i] != slave_tx[i]) { read_pass = 0;
    break;
}
printf("I2C Read: %s\r\n", read_pass ? "PASS" : "FAIL");
HAL_Delay(500);
