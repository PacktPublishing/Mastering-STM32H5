/* --- Listing 1 --- */
#undef  FX_APP_MEM_POOL_SIZE
#define FX_APP_MEM_POOL_SIZE 16384

/* --- Listing 2 --- */
#undef  FX_APP_THREAD_STACK_SIZE
#define FX_APP_THREAD_STACK_SIZE 4096

/* --- Listing 3 --- */
HAL_StatusTypeDef w25q_init(XSPI_HandleTypeDef *hxspi);
HAL_StatusTypeDef w25q_read(uint32_t addr, uint8_t *buf, uint32_t len);
HAL_StatusTypeDef w25q_sector_erase(uint32_t addr);
HAL_StatusTypeDef w25q_page_program(uint32_t addr,
    const uint8_t *buf, uint32_t len);
HAL_StatusTypeDef w25q_write(uint32_t addr,
    const uint8_t *buf, uint32_t len);
HAL_StatusTypeDef w25q_wait_wip(uint32_t timeout_ms);

/* --- Listing 4 --- */
/* USER CODE BEGIN Includes */
#include "w25q_drv.h"
extern XSPI_HandleTypeDef hxspi1;
/* USER CODE END Includes */

/* USER CODE BEGIN DRIVER_INIT */
if (w25q_init(&hxspi1) != HAL_OK) {
    media_ptr->fx_media_driver_status = FX_IO_ERROR;
    return;
}
/* USER CODE END DRIVER_INIT */

/* USER CODE BEGIN DRIVER_READ */
{
    uint32_t addr = (uint32_t)media_ptr->fx_media_driver_logical_sector
                  * W25Q_SECTOR_SIZE;
    UCHAR *buffer = media_ptr->fx_media_driver_buffer;
    for (ULONG i = 0; i < media_ptr->fx_media_driver_sectors; i++) {
        if (w25q_read(addr, buffer, W25Q_SECTOR_SIZE) != HAL_OK) {
            media_ptr->fx_media_driver_status = FX_IO_ERROR;
            return;
        }
        addr   += W25Q_SECTOR_SIZE;
        buffer += W25Q_SECTOR_SIZE;
    }
}
/* USER CODE END DRIVER_READ */

/* USER CODE BEGIN DRIVER_WRITE */
{
    uint32_t addr = (uint32_t)media_ptr->fx_media_driver_logical_sector
                  * W25Q_SECTOR_SIZE;
    UCHAR *buffer = media_ptr->fx_media_driver_buffer;
    for (ULONG i = 0; i < media_ptr->fx_media_driver_sectors; i++) {
        if (w25q_sector_erase(addr) != HAL_OK
            || w25q_write(addr, buffer, W25Q_SECTOR_SIZE) != HAL_OK) {
            media_ptr->fx_media_driver_status = FX_IO_ERROR;
            return;
        }
        addr   += W25Q_SECTOR_SIZE;
        buffer += W25Q_SECTOR_SIZE;
    }
}
/* USER CODE END DRIVER_WRITE */

/* --- Listing 5 --- */
static FX_MEDIA fx_media;
static FX_FILE  fx_file;
static UCHAR    media_memory[W25Q_SECTOR_SIZE];
static UCHAR    work[W25Q_SECTOR_SIZE];
ULONG bytes_read;
UINT  res;

/* If §S13.2 left the chip in memory-mapped mode, drop out before
 * any indirect commands run. */
HAL_XSPI_Abort(&hxspi1);

res = fx_media_format(&fx_media,
    fx_stm32_custom_driver, NULL,
    work, sizeof(work),
    (CHAR *)"W25Q",
    1,                          /* number of FATs */
    64,                         /* directory entries */
    0,                          /* hidden sectors */
    W25Q_SECTOR_COUNT,          /* total sectors (4096) */
    W25Q_SECTOR_SIZE,           /* bytes per sector (4096) */
    1,                          /* sectors per cluster */
    1, 1);                      /* heads, sectors per track (dummy) */
printf("S13.3 fx_media_format: %s\r\n",
       res == FX_SUCCESS ? "OK" : "FAIL");

res = fx_media_open(&fx_media, (CHAR *)"W25Q",
    fx_stm32_custom_driver, NULL,
    media_memory, sizeof(media_memory));

fx_file_create(&fx_media, (CHAR *)"log.txt");
fx_file_open(&fx_media, &fx_file, (CHAR *)"log.txt", FX_OPEN_FOR_WRITE);
char buf[64];
int n = snprintf(buf, sizeof(buf), "Boot tick=%lu\r\n",
                 (unsigned long)HAL_GetTick());
fx_file_write(&fx_file, buf, (ULONG)n);
fx_file_close(&fx_file);

fx_file_open(&fx_media, &fx_file, (CHAR *)"log.txt", FX_OPEN_FOR_READ);
char rbuf[64] = {0};
fx_file_read(&fx_file, rbuf, sizeof(rbuf) - 1, &bytes_read);
fx_file_close(&fx_file);
printf("S13.3 log.txt read: '%s'\r\n", rbuf);

/* 64 KB throughput */
static uint8_t blk[W25Q_SECTOR_SIZE];
memset(blk, 0xA5, sizeof(blk));
fx_file_create(&fx_media, (CHAR *)"bench.bin");
fx_file_open(&fx_media, &fx_file, (CHAR *)"bench.bin", FX_OPEN_FOR_WRITE);
uint32_t t0 = HAL_GetTick();
for (uint32_t i = 0; i < 16; i++) {
    fx_file_write(&fx_file, blk, W25Q_SECTOR_SIZE);
}
fx_file_close(&fx_file);
uint32_t ms = HAL_GetTick() - t0;
printf("S13.3 throughput: 64 KB in %lu ms (~%lu KB/s)\r\n",
       (unsigned long)ms,
       (unsigned long)(ms ? (65536u / ms) : 0));

fx_media_close(&fx_media);
