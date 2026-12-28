/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
#define SLAVE_ADDR (0x50 << 1) /* 7-bit 0x50, HAL needs 8-bit */
#define XFER_SIZE 4
uint8_t master_tx[XFER_SIZE] = {0xAB, 0xCD, 0xEF, 0x01};
uint8_t master_rx[XFER_SIZE] = {0};
uint8_t slave_rx[XFER_SIZE] = {0};
uint8_t slave_tx[XFER_SIZE] = {0xDE, 0xAD, 0xBE, 0xEF};
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
/* Enable internal pull-ups (CubeMX locks this on I2C pins) */
GPIO_InitTypeDef gpio = {0};
gpio.Mode = GPIO_MODE_AF_OD;
gpio.Pull = GPIO_PULLUP;
gpio.Speed = GPIO_SPEED_FREQ_LOW;
gpio.Pin = GPIO_PIN_8 | GPIO_PIN_9;
gpio.Alternate = GPIO_AF4_I2C1;
HAL_GPIO_Init(GPIOB, &gpio);
gpio.Pin = GPIO_PIN_10 | GPIO_PIN_3;
gpio.Alternate = GPIO_AF4_I2C2;
HAL_GPIO_Init(GPIOB, &gpio); /* I2C2 on PB10/PB3 */
/* Arm slave receive via interrupt (must be ready before master) */
HAL_I2C_Slave_Receive_IT(&hi2c2, slave_rx, XFER_SIZE);
/* USER CODE END 2 */
/* In while loop: */
/* Test 1: Master WRITE to Slave */
HAL_I2C_Slave_Receive_IT(&hi2c2, slave_rx, XFER_SIZE);
HAL_I2C_Master_Transmit(&hi2c1, SLAVE_ADDR, master_tx,
XFER_SIZE, 100);
HAL_Delay(10);
uint8_t write_pass = 1;
for (int i = 0; i < XFER_SIZE; i++)
if (slave_rx[i] != master_tx[i]) { write_pass = 0; break; }
printf("I2C Write: %s\r\n", write_pass ? "PASS" : "FAIL");
/* Test 2: Master READ from Slave */
HAL_I2C_Slave_Transmit_IT(&hi2c2, slave_tx, XFER_SIZE);
HAL_I2C_Master_Receive(&hi2c1, SLAVE_ADDR, master_rx,
XFER_SIZE, 100);
uint8_t read_pass = 1;
for (int i = 0; i < XFER_SIZE; i++)
if (master_rx[i] != slave_tx[i]) { read_pass = 0; break; }
printf("I2C Read: %s\r\n", read_pass ? "PASS" : "FAIL");
HAL_Delay(500);
