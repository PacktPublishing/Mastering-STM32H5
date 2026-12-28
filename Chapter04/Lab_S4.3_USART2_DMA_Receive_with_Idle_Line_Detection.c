/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
#define DMA_RX_BUF_SIZE 128
uint8_t dma_rx_buf[DMA_RX_BUF_SIZE];
uint8_t frame_buf[DMA_RX_BUF_SIZE];
volatile uint16_t frame_len = 0;
volatile uint8_t frame_ready = 0;
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
/* Start DMA receive with idle-line detection */
HAL_UARTEx_ReceiveToIdle_DMA(&huart2, dma_rx_buf, DMA_RX_BUF_SIZE);
/* Disable DMA half-transfer interrupt */
__HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);
/* USER CODE END 2 */
/* USER CODE BEGIN 4 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart,
uint16_t Size)
{
    if (huart->Instance == USART2)
    {
        /* Size = total bytes received into dma_rx_buf */
        if (Size > 0 && Size < DMA_RX_BUF_SIZE)
        {
            for (uint16_t i = 0; i < Size; i++)
            frame_buf[i] = dma_rx_buf[i];
            frame_len = Size;
            frame_ready = 1;
        }
    }
}
/* USER CODE END 4 */
/* In while loop (replaces the S4.2 interrupt code): */
static const char *test_frames[] = {
    "SHORT\r\n",
    "MEDIUM MESSAGE\r\n",
    "A LONGER FRAME HERE\r\n"
};
static uint8_t fi = 0;
if (frame_ready)
{
    frame_ready = 0;
    printf("DMA RX [%u]: %.*s\r\n", frame_len, frame_len, frame_buf);
}
/* Re-arm if previous session ended, then transmit */
if (huart2.RxState == HAL_UART_STATE_READY)
{
    __HAL_UART_CLEAR_FLAG(&huart2, UART_CLEAR_IDLEF);
    HAL_UARTEx_ReceiveToIdle_DMA(&huart2, dma_rx_buf, DMA_RX_BUF_SIZE);
    __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);
}
HAL_UART_Transmit(&huart2, (uint8_t *)test_frames[fi],
strlen(test_frames[fi]), 100);
fi = (fi + 1) % 3;
