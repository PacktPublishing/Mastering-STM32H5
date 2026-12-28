#include "w25q_drv.h"
#include <string.h>

extern XSPI_HandleTypeDef hxspi1;

static XSPI_HandleTypeDef *s_hxspi;

static void short_cmd(uint8_t opcode)
{
    XSPI_RegularCmdTypeDef cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
    cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
    cmd.Instruction      = opcode;
    cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
    cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
    cmd.AddressMode      = HAL_XSPI_ADDRESS_NONE;
    cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
    cmd.DataMode         = HAL_XSPI_DATA_NONE;
    cmd.DummyCycles      = 0;
    cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
    cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
    HAL_XSPI_Command(s_hxspi, &cmd, 1000);
}

HAL_StatusTypeDef w25q_wait_wip(uint32_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();
    XSPI_RegularCmdTypeDef cmd;
    while (1) {
        memset(&cmd, 0, sizeof(cmd));
        cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
        cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
        cmd.Instruction      = 0x05;       /* Read Status Register-1 */
        cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
        cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
        cmd.AddressMode      = HAL_XSPI_ADDRESS_NONE;
        cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
        cmd.DataMode         = HAL_XSPI_DATA_1_LINE;
        cmd.DataLength       = 1;
        cmd.DummyCycles      = 0;
        cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
        cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
        if (HAL_XSPI_Command(s_hxspi, &cmd, 100) != HAL_OK) return HAL_ERROR;
        uint8_t sr = 0xFF;
        if (HAL_XSPI_Receive(s_hxspi, &sr, 100) != HAL_OK) return HAL_ERROR;
        if ((sr & 0x01u) == 0) return HAL_OK;       /* WIP cleared */
        if ((HAL_GetTick() - t0) > timeout_ms) return HAL_TIMEOUT;
    }
}

HAL_StatusTypeDef w25q_read_jedec(uint8_t out[3])
{
    XSPI_RegularCmdTypeDef cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
    cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
    cmd.Instruction      = 0x9F;
    cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
    cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
    cmd.AddressMode      = HAL_XSPI_ADDRESS_NONE;
    cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
    cmd.DataMode         = HAL_XSPI_DATA_1_LINE;
    cmd.DataLength       = 3;
    cmd.DummyCycles      = 0;
    cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
    cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
    if (HAL_XSPI_Command(s_hxspi, &cmd, 1000) != HAL_OK) return HAL_ERROR;
    return HAL_XSPI_Receive(s_hxspi, out, 1000);
}

HAL_StatusTypeDef w25q_init(XSPI_HandleTypeDef *hxspi)
{
    s_hxspi = hxspi;
    /* Slow the OCTOSPI clock to /16 (~15 MHz) — CubeMX default Prescaler=0
     * runs at the full peripheral rate, way over W25Q's 50 MHz standard-SPI
     * max. Same prescaler the §S13.1 lab uses. */
    if (HAL_XSPI_DeInit(hxspi) != HAL_OK) return HAL_ERROR;
    hxspi->Init.ClockPrescaler = 15;
    if (HAL_XSPI_Init(hxspi) != HAL_OK) return HAL_ERROR;

    uint8_t jedec[3] = {0};
    if (w25q_read_jedec(jedec) != HAL_OK) return HAL_ERROR;
    if (jedec[0] != 0xEFu) return HAL_ERROR;       /* Winbond manufacturer */
    return HAL_OK;
}

HAL_StatusTypeDef w25q_read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    XSPI_RegularCmdTypeDef cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
    cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
    cmd.Instruction      = 0x03;        /* standard read, no dummy */
    cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
    cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
    cmd.Address          = addr;
    cmd.AddressMode      = HAL_XSPI_ADDRESS_1_LINE;
    cmd.AddressWidth     = HAL_XSPI_ADDRESS_24_BITS;
    cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
    cmd.DataMode         = HAL_XSPI_DATA_1_LINE;
    cmd.DataLength       = len;
    cmd.DummyCycles      = 0;
    cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
    cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
    if (HAL_XSPI_Command(s_hxspi, &cmd, 1000) != HAL_OK) return HAL_ERROR;
    return HAL_XSPI_Receive(s_hxspi, buf, 1000);
}

HAL_StatusTypeDef w25q_sector_erase(uint32_t addr)
{
    short_cmd(0x06);                    /* Write Enable */
    XSPI_RegularCmdTypeDef cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
    cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
    cmd.Instruction      = 0x20;        /* Sector Erase 4 KB */
    cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
    cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
    cmd.Address          = addr;
    cmd.AddressMode      = HAL_XSPI_ADDRESS_1_LINE;
    cmd.AddressWidth     = HAL_XSPI_ADDRESS_24_BITS;
    cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
    cmd.DataMode         = HAL_XSPI_DATA_NONE;
    cmd.DummyCycles      = 0;
    cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
    cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
    if (HAL_XSPI_Command(s_hxspi, &cmd, 1000) != HAL_OK) return HAL_ERROR;
    return w25q_wait_wip(500);
}

HAL_StatusTypeDef w25q_page_program(uint32_t addr, const uint8_t *buf, uint32_t len)
{
    if (len == 0 || len > W25Q_PAGE_SIZE) return HAL_ERROR;
    short_cmd(0x06);                    /* Write Enable */
    XSPI_RegularCmdTypeDef cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
    cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
    cmd.Instruction      = 0x02;        /* Page Program */
    cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
    cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
    cmd.Address          = addr;
    cmd.AddressMode      = HAL_XSPI_ADDRESS_1_LINE;
    cmd.AddressWidth     = HAL_XSPI_ADDRESS_24_BITS;
    cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
    cmd.DataMode         = HAL_XSPI_DATA_1_LINE;
    cmd.DataLength       = len;
    cmd.DummyCycles      = 0;
    cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
    cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
    if (HAL_XSPI_Command(s_hxspi, &cmd, 1000) != HAL_OK) return HAL_ERROR;
    if (HAL_XSPI_Transmit(s_hxspi, (uint8_t *)buf, 1000) != HAL_OK) return HAL_ERROR;
    return w25q_wait_wip(50);
}

HAL_StatusTypeDef w25q_write(uint32_t addr, const uint8_t *buf, uint32_t len)
{
    /* Split across page boundaries: each page is 256 B aligned. */
    while (len > 0) {
        uint32_t page_off = addr & (W25Q_PAGE_SIZE - 1u);
        uint32_t chunk = W25Q_PAGE_SIZE - page_off;
        if (chunk > len) chunk = len;
        if (w25q_page_program(addr, buf, chunk) != HAL_OK) return HAL_ERROR;
        addr += chunk;
        buf  += chunk;
        len  -= chunk;
    }
    return HAL_OK;
}
