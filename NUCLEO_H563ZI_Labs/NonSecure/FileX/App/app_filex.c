/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    app_filex.c
  * @author  MCD Application Team
  * @brief   FileX applicative file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_filex.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "fx_stm32_custom_driver.h"
#include "w25q_drv.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* Main thread stack size */
#define FX_APP_THREAD_STACK_SIZE         512
/* Main thread priority */
#define FX_APP_THREAD_PRIO               10
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
#undef  FX_APP_THREAD_STACK_SIZE
#define FX_APP_THREAD_STACK_SIZE 4096   /* default 512 too small for newlib printf */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* Main thread global data structures.  */
TX_THREAD       fx_app_thread;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/

/* Main thread entry function.  */
void fx_app_thread_entry(ULONG thread_input);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/**
  * @brief  Application FileX Initialization.
  * @param memory_ptr: memory pointer
  * @retval int
*/
UINT MX_FileX_Init(VOID *memory_ptr)
{
  UINT ret = FX_SUCCESS;
  TX_BYTE_POOL *byte_pool = (TX_BYTE_POOL*)memory_ptr;
  VOID *pointer;

/* USER CODE BEGIN MX_FileX_MEM_POOL */

/* USER CODE END MX_FileX_MEM_POOL */

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*Allocate memory for the main thread's stack*/
  ret = tx_byte_allocate(byte_pool, &pointer, FX_APP_THREAD_STACK_SIZE, TX_NO_WAIT);

/* Check FX_APP_THREAD_STACK_SIZE allocation*/
  if (ret != FX_SUCCESS)
  {
    return TX_POOL_ERROR;
  }

/* Create the main thread.  */
  ret = tx_thread_create(&fx_app_thread, FX_APP_THREAD_NAME, fx_app_thread_entry, 0, pointer, FX_APP_THREAD_STACK_SIZE,
                         FX_APP_THREAD_PRIO, FX_APP_PREEMPTION_THRESHOLD, FX_APP_THREAD_TIME_SLICE, FX_APP_THREAD_AUTO_START);

/* Check main thread creation */
  if (ret != FX_SUCCESS)
  {
    return TX_THREAD_ERROR;
  }

/* USER CODE BEGIN MX_FileX_Init */

/* USER CODE END MX_FileX_Init */

/* Initialize FileX.  */
  fx_system_initialize();

/* USER CODE BEGIN MX_FileX_Init 1*/

/* USER CODE END MX_FileX_Init 1*/

  return ret;
}

/**
 * @brief  Main thread entry.
 * @param thread_input: ULONG user argument used by the thread entry
 * @retval none
*/
 void fx_app_thread_entry(ULONG thread_input)
 {

/* USER CODE BEGIN fx_app_thread_entry 0*/
  (void)thread_input;
  static FX_MEDIA fx_media;
  static FX_FILE  fx_file;
  static UCHAR    media_memory[W25Q_SECTOR_SIZE];      /* one sector scratch */
  static UCHAR    work[W25Q_SECTOR_SIZE];              /* mkfs scratch */
  ULONG  bytes_read;
  UINT   res;

  /* Always reformat on boot — predictable bench-iterate state. */
  res = fx_media_format(&fx_media,
                        fx_stm32_custom_driver,
                        NULL,
                        work, sizeof(work),
                        (CHAR *)"W25Q",
                        1,                             /* number of FATs */
                        64,                            /* directory entries */
                        0,                             /* hidden sectors */
                        W25Q_SECTOR_COUNT,             /* total sectors (4096) */
                        W25Q_SECTOR_SIZE,              /* bytes per sector (4096) */
                        1,                             /* sectors per cluster */
                        1,                             /* heads (dummy) */
                        1);                            /* sectors per track (dummy) */
  printf("S13.3 fx_media_format: %s (res=0x%X)\r\n",
         res == FX_SUCCESS ? "OK" : "FAIL", (unsigned)res);
  if (res != FX_SUCCESS) goto s13_3_idle;

  res = fx_media_open(&fx_media, (CHAR *)"W25Q",
                      fx_stm32_custom_driver, NULL,
                      media_memory, sizeof(media_memory));
  printf("S13.3 fx_media_open: %s (res=0x%X)\r\n",
         res == FX_SUCCESS ? "OK" : "FAIL", (unsigned)res);
  if (res != FX_SUCCESS) goto s13_3_idle;

  /* Write log.txt */
  res = fx_file_create(&fx_media, (CHAR *)"log.txt");
  res = fx_file_open(&fx_media, &fx_file, (CHAR *)"log.txt", FX_OPEN_FOR_WRITE);
  if (res == FX_SUCCESS) {
      char buf[64];
      int n = snprintf(buf, sizeof(buf), "Boot tick=%lu\r\n", (unsigned long)HAL_GetTick());
      res = fx_file_write(&fx_file, buf, (ULONG)n);
      fx_file_close(&fx_file);
      printf("S13.3 log.txt write: %s (n=%d)\r\n",
             res == FX_SUCCESS ? "OK" : "FAIL", n);
  } else {
      printf("S13.3 log.txt open(W): FAIL res=0x%X\r\n", (unsigned)res);
  }

  /* Read it back */
  res = fx_file_open(&fx_media, &fx_file, (CHAR *)"log.txt", FX_OPEN_FOR_READ);
  if (res == FX_SUCCESS) {
      char rbuf[64] = {0};
      res = fx_file_read(&fx_file, rbuf, sizeof(rbuf) - 1, &bytes_read);
      fx_file_close(&fx_file);
      for (int i = (int)bytes_read - 1; i >= 0 && (rbuf[i] == '\r' || rbuf[i] == '\n'); i--) rbuf[i] = 0;
      printf("S13.3 log.txt read:  '%s' (br=%lu)\r\n", rbuf, (unsigned long)bytes_read);
  } else {
      printf("S13.3 log.txt open(R): FAIL res=0x%X\r\n", (unsigned)res);
  }

  /* Throughput: 64 KB write in 4 KB sector chunks. */
  res = fx_file_create(&fx_media, (CHAR *)"bench.bin");
  res = fx_file_open(&fx_media, &fx_file, (CHAR *)"bench.bin", FX_OPEN_FOR_WRITE);
  if (res == FX_SUCCESS) {
      static uint8_t blk[W25Q_SECTOR_SIZE];
      memset(blk, 0xA5, sizeof(blk));
      const uint32_t TARGET = 64u * 1024u;
      const uint32_t ITERS  = TARGET / W25Q_SECTOR_SIZE;
      uint32_t t0 = HAL_GetTick();
      for (uint32_t i = 0; i < ITERS; i++) {
          if (fx_file_write(&fx_file, blk, W25Q_SECTOR_SIZE) != FX_SUCCESS) { res = FX_IO_ERROR; break; }
      }
      fx_file_close(&fx_file);
      uint32_t ms = HAL_GetTick() - t0;
      printf("S13.3 throughput: %s  64 KB in %lu ms (~%lu KB/s)\r\n",
             res == FX_SUCCESS ? "PASS" : "FAIL",
             (unsigned long)ms, (unsigned long)(ms ? (TARGET / ms) : 0));
  }

  fx_media_close(&fx_media);

s13_3_idle:
/* USER CODE END fx_app_thread_entry 0*/

/* USER CODE BEGIN fx_app_thread_entry 1*/
  /* Idle — let the rest of the cumulative threads run. */
  while (1) {
      tx_thread_sleep(100);
  }
/* USER CODE END fx_app_thread_entry 1*/
  }

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
