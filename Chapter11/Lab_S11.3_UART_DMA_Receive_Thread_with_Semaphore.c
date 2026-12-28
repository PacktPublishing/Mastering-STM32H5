/* --- Listing 1 --- */
/* Add to app_threadx.c */
#define UART_RX_STACK_SIZE 1024
#define UART_DMA_BUF_SIZE  256
static TX_THREAD         uart_rx_tcb;
static TX_SEMAPHORE      uart_rx_sem;
static uint8_t           uart_dma_buf[UART_DMA_BUF_SIZE];
static uint8_t           frame_copy[UART_DMA_BUF_SIZE];
static volatile uint16_t frame_len = 0;
/* UART RX thread – blocks until semaphore posted by idle-line callback */
static VOID uart_rx_entry(ULONG arg)
{
    (void)arg;
    HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_dma_buf, UART_DMA_BUF_SIZE);
    __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);
    while (1)
    {
        tx_semaphore_get(&uart_rx_sem, TX_WAIT_FOREVER);
        uint16_t len = frame_len;
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("[UART RX] %u bytes: %.*s\r\n", len, len, (char *)frame_copy);
        tx_mutex_put(&print_mutex);
        HAL_UART_Transmit_DMA(&huart2, frame_copy, len);
    }
}
/* Idle-line DMA callback – ISR context. Place in main.c USER CODE BEGIN 4. */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART2 && Size > 0 && Size <= UART_DMA_BUF_SIZE)
    {
        frame_len = Size;
        memcpy(frame_copy, uart_dma_buf, Size);
        tx_semaphore_put(&uart_rx_sem);
        /* Re-arm DMA from ISR — safe and idiomatic. */
        HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_dma_buf, UART_DMA_BUF_SIZE);
        __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);
    }
}
/* In App_ThreadX_Init: */
tx_semaphore_create(&uart_rx_sem, "UART RX Sem", 0);
tx_byte_allocate(pool, (VOID **)&ptr, UART_RX_STACK_SIZE, TX_NO_WAIT);
tx_thread_create(&uart_rx_tcb, "UART RX", uart_rx_entry, 0,
                 ptr, UART_RX_STACK_SIZE, 8, 8,
                 TX_NO_TIME_SLICE, TX_AUTO_START);
