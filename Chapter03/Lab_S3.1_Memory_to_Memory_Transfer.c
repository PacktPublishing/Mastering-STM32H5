/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
#define DMA_BUF_SIZE 256
uint32_t src_buf[DMA_BUF_SIZE];
uint32_t dst_buf[DMA_BUF_SIZE];
volatile uint8_t dma_complete = 0;
/* USER CODE END PV */
/* USER CODE BEGIN PFP */
void HAL_DMA_XferCpltCallback(DMA_HandleTypeDef *hdma);
/* USER CODE END PFP */
/* USER CODE BEGIN 2 */
/* Fill source buffer with a known pattern */
for (uint32_t i = 0; i < DMA_BUF_SIZE; i++)
src_buf[i] = 0xA5000000 | i;
/* Clear destination */
memset(dst_buf, 0, sizeof(dst_buf));
/* Register the transfer-complete callback (required for HAL_DMA_Start_IT) */
HAL_DMA_RegisterCallback(&handle_GPDMA1_Channel0,
HAL_DMA_XFER_CPLT_CB_ID, HAL_DMA_XferCpltCallback);
/* Start DMA transfer -- non-blocking */
HAL_DMA_Start_IT(&handle_GPDMA1_Channel0, (uint32_t)src_buf,
(uint32_t)dst_buf, DMA_BUF_SIZE * sizeof(uint32_t));
/* USER CODE END 2 */

/* --- Listing 2 --- */
/* USER CODE BEGIN 4 */
void HAL_DMA_XferCpltCallback(DMA_HandleTypeDef *hdma)
{
    if (hdma->Instance == GPDMA1_Channel0)
    {
        dma_complete = 1;
    }
}
/* USER CODE END 4 */
/* In while loop -- wait for completion, then verify: */
if (dma_complete)
{
    dma_complete = 0;
    uint8_t pass = 1;
    for (uint32_t i = 0; i < DMA_BUF_SIZE; i++)
    {
        if (dst_buf[i] != src_buf[i]) {
            pass = 0;
            break;
        }
    }
    printf("DMA M2M transfer: %s\r\n", pass ? "PASS" : "FAIL");
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0); /* Blink green */
}
