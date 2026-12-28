#ifndef W25Q_DRV_H
#define W25Q_DRV_H

#include <stdint.h>
#include "stm32h5xx_hal.h"

#define W25Q_SECTOR_SIZE   4096u
#define W25Q_PAGE_SIZE     256u
#define W25Q_TOTAL_BYTES   (16u * 1024u * 1024u)
#define W25Q_SECTOR_COUNT  (W25Q_TOTAL_BYTES / W25Q_SECTOR_SIZE)

/* Drive XSPI clock at /16 (~15 MHz) and verify JEDEC ID = EF 40 18.
 * Returns HAL_OK on success. */
HAL_StatusTypeDef w25q_init(XSPI_HandleTypeDef *hxspi);

HAL_StatusTypeDef w25q_read_jedec(uint8_t out[3]);

/* Read len bytes from W25Q at addr (24-bit) into buf. Up to 65535 bytes
 * per call (HAL DataLength is 32-bit but we keep it small for sanity). */
HAL_StatusTypeDef w25q_read(uint32_t addr, uint8_t *buf, uint32_t len);

/* Erase a single 4 KB sector at addr (must be sector-aligned). Blocks
 * until WIP clears (typ 50 ms, max 400 ms). */
HAL_StatusTypeDef w25q_sector_erase(uint32_t addr);

/* Program one 256-byte page at addr (must not span a page boundary).
 * Blocks until WIP clears (typ 0.7 ms, max 3 ms). */
HAL_StatusTypeDef w25q_page_program(uint32_t addr, const uint8_t *buf, uint32_t len);

/* Convenience: write len bytes starting at addr, splitting across pages
 * as needed. Caller must have erased the affected sector(s) first. */
HAL_StatusTypeDef w25q_write(uint32_t addr, const uint8_t *buf, uint32_t len);

/* Read SR1 bit 0 (WIP). Polls until clear or timeout_ms expires. */
HAL_StatusTypeDef w25q_wait_wip(uint32_t timeout_ms);

#endif /* W25Q_DRV_H */
