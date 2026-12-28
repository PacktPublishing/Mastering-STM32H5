/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    app_threadx.c
  * @author  MCD Application Team
  * @brief   ThreadX applicative file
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
#include "app_threadx.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "main.h"
#include <stdio.h>
#include <string.h>

extern UART_HandleTypeDef huart2;
extern ADC_HandleTypeDef  hadc2;
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define HEARTBEAT_STACK_SIZE    1024
#define MONITOR_STACK_SIZE      2048
#define PRODUCER_STACK_SIZE     512
#define CONSUMER_STACK_SIZE     1024
#define UART_RX_STACK_SIZE      1024
#define UART_DMA_BUF_SIZE       256
#define TRACE_BUF_SIZE          16384
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
static TX_THREAD  heartbeat_tcb;
static TX_THREAD  monitor_tcb;
static TX_THREAD  producer_tcb;
static TX_THREAD  consumer_tcb;
static TX_THREAD  uart_rx_tcb;
TX_MUTEX          print_mutex;
static TX_QUEUE   adc_queue;
static ULONG      adc_queue_storage[16];

/* S11.3 — non-static so HAL_UARTEx_RxEventCallback in main.c can access */
TX_SEMAPHORE      uart_rx_sem;
uint8_t           uart_dma_buf[UART_DMA_BUF_SIZE];
uint8_t           frame_copy[UART_DMA_BUF_SIZE];
volatile uint16_t frame_len = 0;

/* Set to 1 once the S11.3 UART RX thread arms the DMA; tells the
 * callback to use the S11.3 path instead of the S4.3 path. */
volatile uint8_t  g_s11_uart_active = 0;

/* S11.4 — TraceX circular buffer (64 KB). */
static UCHAR trace_buffer[TRACE_BUF_SIZE];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
static VOID heartbeat_entry(ULONG arg);
static VOID monitor_entry(ULONG arg);
static VOID producer_entry(ULONG arg);
static VOID consumer_entry(ULONG arg);
static VOID uart_rx_entry(ULONG arg);
/* USER CODE END PFP */

/**
  * @brief  Application ThreadX Initialization.
  * @param memory_ptr: memory pointer
  * @retval int
  */
UINT App_ThreadX_Init(VOID *memory_ptr)
{
  UINT ret = TX_SUCCESS;
  /* USER CODE BEGIN App_ThreadX_MEM_POOL */
  TX_BYTE_POOL *pool = (TX_BYTE_POOL *)memory_ptr;
  CHAR *stack_ptr = NULL;
  /* USER CODE END App_ThreadX_MEM_POOL */
  /* USER CODE BEGIN App_ThreadX_Init */

  /* S11.4 — enable TraceX before creating any objects. */
  {
      UINT tstat = tx_trace_enable(trace_buffer, TRACE_BUF_SIZE, 32);
      printf("[S11.4] tx_trace_enable status=%u%s\r\n",
             (unsigned)tstat,
             tstat == TX_SUCCESS ? " OK" : " FAIL (TX_ENABLE_EVENT_TRACE not compiled in?)");
  }

  /* Shared print mutex — TX_INHERIT prevents priority inversion. */
  ret = tx_mutex_create(&print_mutex, "Print", TX_INHERIT);
  if (ret != TX_SUCCESS) return ret;

  /* ADC queue — 16 slots, one ULONG per message. */
  ret = tx_queue_create(&adc_queue, "ADC Queue", TX_1_ULONG,
                        adc_queue_storage, sizeof(adc_queue_storage));
  if (ret != TX_SUCCESS) return ret;

  /* UART RX semaphore — initially 0, posted from DMA callback. */
  ret = tx_semaphore_create(&uart_rx_sem, "UART RX Sem", 0);
  if (ret != TX_SUCCESS) return ret;

  /* Heartbeat — toggle LD1 (PB0) at 1 Hz. */
  ret = tx_byte_allocate(pool, (VOID **)&stack_ptr,
                         HEARTBEAT_STACK_SIZE, TX_NO_WAIT);
  if (ret != TX_SUCCESS) return ret;
  ret = tx_thread_create(&heartbeat_tcb,
                         "Heartbeat",
                         heartbeat_entry, 0,
                         stack_ptr, HEARTBEAT_STACK_SIZE,
                         15, 15,
                         TX_NO_TIME_SLICE, TX_AUTO_START);
  if (ret != TX_SUCCESS) return ret;

  /* Monitor — print uptime on VCP every second. */
  ret = tx_byte_allocate(pool, (VOID **)&stack_ptr,
                         MONITOR_STACK_SIZE, TX_NO_WAIT);
  if (ret != TX_SUCCESS) return ret;
  ret = tx_thread_create(&monitor_tcb,
                         "Monitor",
                         monitor_entry, 0,
                         stack_ptr, MONITOR_STACK_SIZE,
                         16, 16,
                         TX_NO_TIME_SLICE, TX_AUTO_START);
  if (ret != TX_SUCCESS) return ret;

  /* ADC Producer — sample every 100 ms, post to queue. */
  ret = tx_byte_allocate(pool, (VOID **)&stack_ptr,
                         PRODUCER_STACK_SIZE, TX_NO_WAIT);
  if (ret != TX_SUCCESS) return ret;
  ret = tx_thread_create(&producer_tcb,
                         "ADC Producer",
                         producer_entry, 0,
                         stack_ptr, PRODUCER_STACK_SIZE,
                         10, 10,
                         TX_NO_TIME_SLICE, TX_AUTO_START);
  if (ret != TX_SUCCESS) return ret;

  /* ADC Consumer — receive from queue, print with voltage. */
  ret = tx_byte_allocate(pool, (VOID **)&stack_ptr,
                         CONSUMER_STACK_SIZE, TX_NO_WAIT);
  if (ret != TX_SUCCESS) return ret;
  ret = tx_thread_create(&consumer_tcb,
                         "ADC Consumer",
                         consumer_entry, 0,
                         stack_ptr, CONSUMER_STACK_SIZE,
                         11, 11,
                         TX_NO_TIME_SLICE, TX_AUTO_START);
  if (ret != TX_SUCCESS) return ret;

  /* UART RX — prio 8 (higher than ADC threads, ISR-driven). */
  ret = tx_byte_allocate(pool, (VOID **)&stack_ptr,
                         UART_RX_STACK_SIZE, TX_NO_WAIT);
  if (ret != TX_SUCCESS) return ret;
  ret = tx_thread_create(&uart_rx_tcb,
                         "UART RX",
                         uart_rx_entry, 0,
                         stack_ptr, UART_RX_STACK_SIZE,
                         8, 8,
                         TX_NO_TIME_SLICE, TX_AUTO_START);
  if (ret != TX_SUCCESS) return ret;

  /* USER CODE END App_ThreadX_Init */

  return ret;
}

  /**
  * @brief  Function that implements the kernel's initialization.
  * @param  None
  * @retval None
  */
void MX_ThreadX_Init(void)
{
  /* USER CODE BEGIN Before_Kernel_Start */
  /* USER CODE END Before_Kernel_Start */

  tx_kernel_enter();

  /* USER CODE BEGIN Kernel_Start_Error */

  /* USER CODE END Kernel_Start_Error */
}

/* USER CODE BEGIN 1 */

static VOID heartbeat_entry(ULONG arg)
{
    (void)arg;
    while (1) {
        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 2);  /* 500 ms */
    }
}

static VOID monitor_entry(ULONG arg)
{
    (void)arg;
    ULONG tick_prev = 0;
    ULONG uptime_s  = 0;
    while (1) {
        ULONG tick_now = tx_time_get();
        ULONG elapsed  = tick_now - tick_prev;
        if (elapsed < (ULONG)TX_TIMER_TICKS_PER_SECOND)
            tx_thread_sleep((ULONG)TX_TIMER_TICKS_PER_SECOND - elapsed);
        tick_prev = tx_time_get();
        uptime_s++;
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("[S11] uptime=%lu s tick=%lu\r\n",
               (unsigned long)uptime_s,
               (unsigned long)tx_time_get());
        tx_mutex_put(&print_mutex);
    }
}

static VOID producer_entry(ULONG arg)
{
    (void)arg;
    HAL_ADC_Stop(&hadc2);   /* ensure clean state after S10.x tests */
    while (1) {
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 10);  /* 100 ms */
        HAL_ADC_Start(&hadc2);
        if (HAL_ADC_PollForConversion(&hadc2, 50) == HAL_OK) {
            ULONG adc_val = HAL_ADC_GetValue(&hadc2);
            tx_queue_send(&adc_queue, &adc_val, TX_NO_WAIT);
        }
        HAL_ADC_Stop(&hadc2);
    }
}

static VOID consumer_entry(ULONG arg)
{
    (void)arg;
    while (1) {
        ULONG val;
        tx_queue_receive(&adc_queue, &val, TX_WAIT_FOREVER);
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("[ADC] raw=%4lu  %.3f V\r\n",
               (unsigned long)val, (float)val * 3.3f / 4095.0f);
        tx_mutex_put(&print_mutex);
    }
}

static VOID uart_rx_entry(ULONG arg)
{
    (void)arg;
    /* Arm idle-line DMA receive, then signal mode to the callback. */
    HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_dma_buf, UART_DMA_BUF_SIZE);
    __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);
    g_s11_uart_active = 1;  /* callback now takes the S11.3 path */

    /* Inject the first frame via loopback (PD5↔PD6) to start the chain. */
    static const uint8_t init_msg[] = "S11.3 loopback\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)init_msg, sizeof(init_msg) - 1, 10);

    while (1) {
        /* Block until callback posts the semaphore. */
        tx_semaphore_get(&uart_rx_sem, TX_WAIT_FOREVER);
        uint16_t len = frame_len;
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("[UART RX] %u bytes: %.*s", (unsigned)len, (int)len, (char *)frame_copy);
        tx_mutex_put(&print_mutex);
        /* Echo back via loopback to continue the test. */
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 2);  /* 500 ms cadence */
        HAL_UART_Transmit_DMA(&huart2, frame_copy, len);
    }
}

/* USER CODE END 1 */
