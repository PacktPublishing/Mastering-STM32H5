/* --- Listing 1 --- */
/* Add to app_threadx.c */
/* Shared objects */
static TX_QUEUE
adc_queue;
static TX_MUTEX print_mutex;
static ULONG adc_queue_storage[16]; /* 16 slots x 1 ULONG */
static TX_THREAD producer_tcb;
static TX_THREAD consumer_tcb;
static UCHAR producer_stack[512];
static UCHAR consumer_stack[1024];
/* Producer: sample ADC every 100 ms, post to queue */
static VOID
producer_entry(ULONG arg)
{
    (void)arg;
    while (1)
    {
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 10); /* 100 ms */
        HAL_ADC_Start(&hadc1);
        HAL_ADC_PollForConversion(&hadc1, 10);
        ULONG adc_val = HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);
        /* Post to queue – TX_NO_WAIT: drop if full */
        tx_queue_send(&adc_queue, &adc_val, TX_NO_WAIT);
    }
}
/* Consumer: receive ADC values and print via mutex-protected printf */
static VOID consumer_entry(ULONG arg)
{
    (void)arg;
    while (1)
    {
        ULONG val;
        tx_queue_receive(&adc_queue, &val, TX_WAIT_FOREVER);
        /* Acquire print mutex before calling printf */
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("[ADC] raw=%lu %.3f V\r\n", val, (float)val * 3.3f / 4095.0f);
        tx_mutex_put(&print_mutex);
    }
}
/* In App_ThreadX_Init, add after existing thread creation: */
Create queue (message size = 1 ULONG = 4 bytes) */
tx_queue_create(&adc_queue, "ADC Queue", TX_1_ULONG,
adc_queue_storage, sizeof(adc_queue_storage));
/* Create mutex with priority inheritance */
tx_mutex_create(&print_mutex, "Print Mutex", TX_INHERIT);
/* Create producer (priority 10 – higher than consumer) */
tx_byte_allocate(pool, (VOID **)&ptr, sizeof(producer_stack),
TX_NO_WAIT);
tx_thread_create(&producer_tcb, "ADC Producer", producer_entry, 0,
ptr, sizeof(producer_stack), 10, 10, TX_NO_TIME_SLICE, TX_AUTO_START);
/* Create consumer (priority 11) */
tx_byte_allocate(pool, (VOID
**)&ptr, sizeof(consumer_stack), TX_NO_WAIT);
tx_thread_create(&consumer_tcb, "ADC Consumer", consumer_entry, 0,
ptr, sizeof(consumer_stack), 11, 11, TX_NO_TIME_SLICE, TX_AUTO_START);
