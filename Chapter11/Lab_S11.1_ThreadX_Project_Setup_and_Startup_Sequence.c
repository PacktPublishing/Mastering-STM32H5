/* --- Listing 1 --- */
tx_kernel_enter() never returns.

/* --- Listing 2 --- */
/* USER CODE BEGIN EC */
#undef TX_APP_MEM_POOL_SIZE
#define TX_APP_MEM_POOL_SIZE 8192
/* USER CODE END EC */

/* --- Listing 3 --- */
#include "app_threadx.h"
#include "main.h"
#include <stdio.h>
/* Stack sizes */
#define HEARTBEAT_STACK_SIZE  512
#define MONITOR_STACK_SIZE    1024
/* Thread control blocks */
static TX_THREAD heartbeat_tcb;
static TX_THREAD monitor_tcb;
/* Heartbeat thread: toggle green LED at 1 Hz */
static VOID heartbeat_entry(ULONG arg)
{
    (void)arg;
    while (1)
    {
        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0); /* LD1 green */
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 2); /* 500 ms */
    }
}
/* Monitor thread: print uptime every second */
static VOID monitor_entry(ULONG arg)
{
    (void)arg;
    ULONG tick_prev = 0;
    ULONG uptime_s  = 0;
    while (1)
    {
        ULONG now     = tx_time_get();
        ULONG elapsed = now - tick_prev;
        if (elapsed < (ULONG)TX_TIMER_TICKS_PER_SECOND)
            tx_thread_sleep((ULONG)TX_TIMER_TICKS_PER_SECOND - elapsed);
        tick_prev = tx_time_get();
        uptime_s++;
        printf("[MONITOR] Uptime: %lu s Tick: %lu\r\n",
               (unsigned long)uptime_s, (unsigned long)tx_time_get());
    }
}
/* Called from tx_application_define() */
UINT App_ThreadX_Init(VOID *memory_ptr)
{
    UINT ret;
    TX_BYTE_POOL *pool = (TX_BYTE_POOL *)memory_ptr;
    CHAR *ptr;
    ret = tx_byte_allocate(pool, (VOID **)&ptr,
                           HEARTBEAT_STACK_SIZE, TX_NO_WAIT);
    if (ret != TX_SUCCESS) return ret;
    ret = tx_thread_create(&heartbeat_tcb, "Heartbeat", heartbeat_entry,
                           0, ptr, HEARTBEAT_STACK_SIZE,
                           15, 15, TX_NO_TIME_SLICE, TX_AUTO_START);
    if (ret != TX_SUCCESS) return ret;
    ret = tx_byte_allocate(pool, (VOID **)&ptr,
                           MONITOR_STACK_SIZE, TX_NO_WAIT);
    if (ret != TX_SUCCESS) return ret;
    ret = tx_thread_create(&monitor_tcb, "Monitor", monitor_entry,
                           0, ptr, MONITOR_STACK_SIZE,
                           16, 16, TX_NO_TIME_SLICE, TX_AUTO_START);
    return ret;
}
