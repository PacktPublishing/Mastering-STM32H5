/* --- Listing 1 --- */
OSPI_RegularCmdTypeDef sCmd = {0};
OSPI_MemoryMappedTypeDef sMM = {0};
sCmd.OperationType = HAL_OSPI_OPTYPE_READ_CFG;
sCmd.FlashId = HAL_OSPI_FLASH_ID_1;
sCmd.Instruction = 0x6B;
sCmd.InstructionMode = HAL_OSPI_INSTRUCTION_1_LINE;
sCmd.InstructionSize = HAL_OSPI_INSTRUCTION_8_BITS;
sCmd.AddressMode = HAL_OSPI_ADDRESS_1_LINE;
sCmd.AddressSize = HAL_OSPI_ADDRESS_24_BITS;
sCmd.DataMode = HAL_OSPI_DATA_4_LINES;
sCmd.DummyCycles = 8;
sCmd.SIOOMode = HAL_OSPI_SIOO_INST_EVERY_CMD;
HAL_OSPI_Command(&hospi1, &sCmd, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
sMM.TimeOutActivation = HAL_OSPI_TIMEOUT_COUNTER_DISABLE;
HAL_OSPI_MemoryMapped(&hospi1, &sMM);
/* XIP read – transparent pointer access */
const uint8_t *xip
= (const uint8_t *)0x90000000;
printf("XIP[0]=%02X [1]=%02X [255]=%02X\r\n", xip[0],
xip[1], xip[255]);
/* Measure access time with DWT */
DWT->CYCCNT = 0;
volatile uint8_t b = xip[0];
uint32_t lat = DWT->CYCCNT;
printf("XIP single-byte latency: %lu cycles\r\n", lat);
