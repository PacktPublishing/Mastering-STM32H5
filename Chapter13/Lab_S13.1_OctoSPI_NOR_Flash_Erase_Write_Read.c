/* --- Listing 1 --- */
/* Read JEDEC ID */
void W25Q_ReadID(uint8_t *id)
{
    OSPI_RegularCmdTypeDef cmd = {0};
    cmd.Instruction = 0x9F;
    cmd.InstructionMode = HAL_OSPI_INSTRUCTION_1_LINE;
    cmd.InstructionSize = HAL_OSPI_INSTRUCTION_8_BITS;
    cmd.AddressMode = HAL_OSPI_ADDRESS_NONE;
    cmd.DataMode = HAL_OSPI_DATA_1_LINE;
    cmd.NbData = 3;
    cmd.DummyCycles = 0;
    HAL_OSPI_Command(&hospi1, &cmd, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
    HAL_OSPI_Receive(&hospi1, id, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
}
/* Write Enable (must precede erase/program) */
void W25Q_WriteEnable(void)
{
    OSPI_RegularCmdTypeDef cmd = {0};
    cmd.Instruction = 0x06;
    cmd.InstructionMode = HAL_OSPI_INSTRUCTION_1_LINE;
    cmd.InstructionSize = HAL_OSPI_INSTRUCTION_8_BITS;
    cmd.AddressMode = HAL_OSPI_ADDRESS_NONE;
    cmd.DataMode = HAL_OSPI_DATA_NONE;
    HAL_OSPI_Command(&hospi1, &cmd, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
}
/* Sector Erase (4 KB) */
void W25Q_SectorErase(uint32_t addr)
{
    W25Q_WriteEnable();
    OSPI_RegularCmdTypeDef cmd = {0};
    cmd.Instruction = 0x20;
    cmd.InstructionMode = HAL_OSPI_INSTRUCTION_1_LINE;
    cmd.InstructionSize = HAL_OSPI_INSTRUCTION_8_BITS;
    cmd.AddressMode = HAL_OSPI_ADDRESS_1_LINE;
    cmd.AddressSize = HAL_OSPI_ADDRESS_24_BITS;
    cmd.Address = addr;
    cmd.DataMode = HAL_OSPI_DATA_NONE;
    HAL_OSPI_Command(&hospi1, &cmd, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
    HAL_Delay(500);
}
/* Page Program (max 256 bytes) */
void W25Q_PageProgram(uint32_t addr, uint8_t *data, uint32_t len)
{
    W25Q_WriteEnable();
    OSPI_RegularCmdTypeDef cmd = {0};
    cmd.Instruction = 0x02;
    cmd.InstructionMode = HAL_OSPI_INSTRUCTION_1_LINE;
    cmd.InstructionSize = HAL_OSPI_INSTRUCTION_8_BITS;
    cmd.AddressMode = HAL_OSPI_ADDRESS_1_LINE;
    cmd.AddressSize = HAL_OSPI_ADDRESS_24_BITS;
    cmd.Address = addr;
    cmd.DataMode = HAL_OSPI_DATA_1_LINE;
    cmd.NbData = len;
    HAL_OSPI_Command(&hospi1, &cmd, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
    HAL_OSPI_Transmit(&hospi1, data, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
    HAL_Delay(5);
}
/* Fast Read Quad Output */
void W25Q_QuadRead(uint32_t addr,
uint8_t *buf, uint32_t len)
{
    OSPI_RegularCmdTypeDef cmd = {0};
    cmd.Instruction = 0x6B;
    cmd.InstructionMode = HAL_OSPI_INSTRUCTION_1_LINE;
    cmd.InstructionSize = HAL_OSPI_INSTRUCTION_8_BITS;
    cmd.AddressMode = HAL_OSPI_ADDRESS_1_LINE;
    cmd.AddressSize = HAL_OSPI_ADDRESS_24_BITS;
    cmd.Address = addr;
    cmd.DataMode = HAL_OSPI_DATA_4_LINES;
    cmd.NbData = len;
    cmd.DummyCycles = 8;
    HAL_OSPI_Command(&hospi1, &cmd, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
    HAL_OSPI_Receive(&hospi1, buf, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
}
#### Exercises
uint8_t jedec[3];
W25Q_ReadID(jedec);
printf("JEDEC: %02X %02X %02X (W25Q128 = EF 40 18)\r\n",
jedec[0], jedec[1], jedec[2]);
W25Q_SectorErase(0x000000);
uint8_t wr[256], rd[256];
for (int i = 0; i < 256; i++) wr[i] = (uint8_t)i;
W25Q_PageProgram(0x000000, wr, 256);
W25Q_QuadRead(0x000000, rd, 256);
uint8_t ok = 1;
for (int i = 0; i < 256; i++) if (rd[i] != wr[i]) { ok = 0;
    break;
}
printf("Flash R/W: %s\r\n", ok ? "PASS" : "FAIL");
