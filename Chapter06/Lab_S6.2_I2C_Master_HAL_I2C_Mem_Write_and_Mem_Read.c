/* --- Listing 1 --- */
/* Slave callback: after receiving reg_addr, arm transmit */
void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C2)
    HAL_I2C_Slave_Transmit_IT(&hi2c2, slave_tx, XFER_SIZE);
}
/* In while loop: */
uint8_t write_data[4] = {0xAA, 0xBB, 0xCC, 0xDD};
uint8_t read_data[4] = {0};
/* Mem_Write: master sends [reg_addr, data...] */
/* Slave receives (1 + 4) = 5 bytes total */
uint8_t slave_mem_rx[5] = {0};
HAL_I2C_Slave_Receive_IT(&hi2c2, slave_mem_rx, 5);
HAL_I2C_Mem_Write(&hi2c1, SLAVE_ADDR, 0x10,
I2C_MEMADD_SIZE_8BIT, write_data, 4, 100);
HAL_Delay(10);
printf("Mem_Write: reg=0x%02X data=%02X %02X %02X %02X\r\n",
slave_mem_rx[0], slave_mem_rx[1], slave_mem_rx[2],
slave_mem_rx[3], slave_mem_rx[4]);
/* Mem_Read: master writes reg_addr, repeated-start, reads */
/* Slave receives 1 byte (reg_addr), then transmits 4 bytes */
uint8_t reg_rx[1] = {0};
HAL_I2C_Slave_Receive_IT(&hi2c2, reg_rx, 1);
HAL_I2C_Mem_Read(&hi2c1, SLAVE_ADDR, 0x10,
I2C_MEMADD_SIZE_8BIT, read_data, 4, 100);
printf("Mem_Read: %02X %02X %02X %02X\r\n",
read_data[0], read_data[1], read_data[2], read_data[3]);
