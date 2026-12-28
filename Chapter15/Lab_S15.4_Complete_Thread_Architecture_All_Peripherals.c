/* --- Listing 1 --- */
/* USER CODE BEGIN EC */
#undef TX_APP_MEM_POOL_SIZE
#define TX_APP_MEM_POOL_SIZE 20480 /* 20 KB — capstone thread stacks */
/* USER CODE END EC */

/* --- Listing 2 --- */
/* ================================================================ */
/* SHARED OBJECTS – defined once, used across all threads */
/* ================================================================ */
TX_MUTEX print_mutex; /* Protects printf/USART3 */
TX_QUEUE
gui_adc_queue;
/* ADC Sampler -> GUI Model */
TX_QUEUE
gui_can_queue;
/* CAN Monitor -> GUI Model */
TX_SEMAPHORE adc_sem;
/* TIM6 DMA half -> ADC Sampler */
TX_SEMAPHORE uart_rx_sem;
/* UART idle DMA -> */
/* CAN RX signal -> UART Bridge */
TX_SEMAPHORE can_rx_sem;
/* FDCAN */
ISR -> CAN Monitor */ /*
================================================================ */
/* THREAD CONTROL BLOCKS AND STACKS */ /*
================================================================ */
TX_THREAD heartbeat_tcb;
UCHAR heartbeat_stack[512];
TX_THREAD monitor_tcb;
UCHAR monitor_stack[2048];
TX_THREAD adc_tcb;
UCHAR adc_stack[1024];
TX_THREAD dac_tcb;
UCHAR dac_stack[1024];
TX_THREAD uart_tcb;
UCHAR uart_stack[2048];
TX_THREAD can_tcb;
UCHAR can_stack[1024];
TX_THREAD eth_tcb;
UCHAR eth_stack[4096];
TX_THREAD wdg_tcb;
UCHAR wdg_stack[512];
/* ================================================================ */
/* HEARTBEAT THREAD */ /*
================================================================ */
static VOID heartbeat_entry(ULONG arg)
{
    while (1)
    {
        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
        tx_thread_sleep(500);
    }
}
/* ================================================================ */
/* WATCHDOG THREAD – highest priority, pets IWDG */ /*
================================================================ */
static VOID watchdog_entry(ULONG arg)
{
    HAL_IWDG_Init(&hiwdg);
    /* Start IWDG with 1s timeout */
    while (1)
    {
        HAL_IWDG_Refresh(&hiwdg);
        tx_thread_sleep(500); /* Pet every 500 ms, timeout is 1000 ms */
    }
}
/* ================================================================ */
/* SYSTEM MONITOR – prints all thread and queue stats */ /*
================================================================ */
static VOID monitor_entry(ULONG arg)
{
    ULONG uptime = 0;
    while (1)
    {
        tx_thread_sleep(1000);
        uptime++;
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("\r\n=== System Status: %lu s ===\r\n", uptime);
        /* Print thread states */
        TX_THREAD *t = tx_thread_identify();
        printf("Running: %s\r\n", t ? t->tx_thread_name : "none");
        /* ADC queue depth */
        ULONG enq, deq;
        tx_queue_info_get(&gui_adc_queue, TX_NULL, &enq, TX_NULL, TX_NULL,
        TX_NULL, TX_NULL);
        printf("ADC queue: %lu messages pending\r\n", enq);
        /* CAN queue depth */
        tx_queue_info_get(&gui_can_queue, TX_NULL,
        &
        enq, TX_NULL, TX_NULL, TX_NULL, TX_NULL);
        printf("CAN queue: %lu messages pending\r\n", enq);
        tx_mutex_put(&print_mutex);
    }
}
/* ================================================================ */
/* ADC SAMPLER THREAD */ /*
================================================================ */
typedef struct { uint16_t raw;
    uint16_t mv;
} adc_msg_t;
static ULONG adc_queue_buf[32 * (sizeof(adc_msg_t)/4 + 1)];
static VOID adc_entry(ULONG arg)
{
    /* Configure ADC1 for single conversion, interrupt-triggered */
    HAL_ADC_Start_IT(&hadc1);
    while (1)
    {
        tx_semaphore_get(&adc_sem, TX_WAIT_FOREVER);
        uint32_t raw = HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Start_IT(&hadc1);
        /* Re-arm for next sample */ adc_msg_t msg
        = {
            .raw = (uint16_t)raw, .mv = (uint16_t)(raw * 3300UL / 4095UL) };
        tx_queue_send(&gui_adc_queue, &msg, TX_NO_WAIT);
    }
}
/* ADC conversion complete callback – post semaphore */
void
HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *h)
{
    if (h->Instance == ADC1)
    tx_semaphore_put(&adc_sem);
}
/* ================================================================ */
/* CAN MONITOR THREAD */ /*
================================================================ */
typedef struct {
    uint32_t id;
    uint8_t len;
    uint8_t data[8];
} can_frame_t;
static ULONG can_queue_buf[8 * (sizeof(can_frame_t)/4 + 1)];
static VOID can_entry(ULONG arg)
{
    /* Start FDCAN1 (already configured in main) */
    HAL_FDCAN_ActivateNotification(&hfdcan1,
    FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);
    HAL_FDCAN_Start(&hfdcan1);
    while (1)
    {
        tx_semaphore_get(&can_rx_sem, TX_WAIT_FOREVER);
        FDCAN_RxHeaderTypeDef hdr;
        can_frame_t frame;
        HAL_FDCAN_GetRxMessage(&hfdcan1, FDCAN_RX_FIFO0, &hdr, frame.data);
        frame.id = hdr.Identifier;
        frame.len = (uint8_t)HAL_GetDLCByteCount(hdr.DataLength);
        tx_queue_send(&gui_can_queue, &frame, TX_NO_WAIT);
    }
}
/* FDCAN RX callback – post semaphore */
void
HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *h, uint32_t its)
{
    if (its & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)
    tx_semaphore_put(&can_rx_sem);
}
/* ================================================================ */
/* ================================================================ */
/* NETWORKING: no user thread required — NetX Duo creates */
/* its IP task internally via nx_ip_create (see S12.1). */
/* ================================================================ */
App_ThreadX_Init
UINT App_ThreadX_Init(VOID *memory_ptr)
{
    TX_BYTE_POOL *pool = (TX_BYTE_POOL *)memory_ptr;
    /* -– Enable TraceX FIRST, before creating any objects -– */
#ifdef TX_ENABLE_EVENT_TRACE
    static UCHAR trace_buf[131072]; /* 128 KB trace buffer */
    tx_trace_enable(trace_buf, sizeof(trace_buf), 64);
#endif
    /* -– Create synchronisation objects -– */
    tx_mutex_create(&print_mutex, "Print", TX_INHERIT);
    tx_semaphore_create(&adc_sem, "ADC Sem", 0);
    tx_semaphore_create(&uart_rx_sem, "UART Sem", 0);
    tx_semaphore_create(&can_rx_sem, "CAN Sem", 0);
    /* -– Create queues -– */
    tx_queue_create(&gui_adc_queue, "GUI ADC Q", sizeof(adc_msg_t)/4,
    adc_queue_buf, sizeof(adc_queue_buf));
    tx_queue_create(&gui_can_queue, "GUI CAN Q", sizeof(can_frame_t)/4,
    can_queue_buf, sizeof(can_queue_buf));
    /* -– Create threads (macro to reduce repetition) -– */
#define CREATE_THREAD(tcb, name, entry, stack, pri) \
    do { \
        CHAR *_ptr; \
        UINT _rc = tx_byte_allocate(pool, (VOID **)&_ptr, \
        sizeof(stack), TX_NO_WAIT); \
        if (_rc != TX_SUCCESS) return _rc; \
        _rc = tx_thread_create((tcb), (name), (entry), 0, \
        _ptr, sizeof(stack), \
        (pri), (pri), \
        TX_NO_TIME_SLICE, TX_AUTO_START); \
        if (_rc != TX_SUCCESS) return _rc; \
    } while (0)
    CREATE_THREAD(&wdg_tcb, "Watchdog", watchdog_entry, wdg_stack, 2);
    CREATE_THREAD(&uart_tcb, "UART", uart_rx_entry, uart_stack, 8);
    CREATE_THREAD(&can_tcb, "CAN", can_entry, can_stack, 9);
    CREATE_THREAD(&adc_tcb, "ADC", adc_entry, adc_stack, 10);
    CREATE_THREAD(&dac_tcb, "SAI DAC", dac_entry, dac_stack, 12);
    CREATE_THREAD(&eth_tcb, "Ethernet", eth_entry, eth_stack, 14);
    CREATE_THREAD(&monitor_tcb, "Monitor", monitor_entry, monitor_stack,
    22);
    CREATE_THREAD(&heartbeat_tcb, "Heartbeat", heartbeat_entry,
    heartbeat_stack, 24);
    return TX_SUCCESS;
}
