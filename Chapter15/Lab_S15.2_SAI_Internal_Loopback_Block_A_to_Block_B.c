/* --- Listing 1 --- */
/* USER CODE BEGIN PV — globals shared with the SAI callbacks */
#define SINE_POINTS         100
#define SAI_DMA_BUF_STEREO  (SINE_POINTS * 2)   /* 200 halfwords L+R */
static int16_t sai_dma_buf[SAI_DMA_BUF_STEREO];
static int16_t sai_rx_buf[SAI_DMA_BUF_STEREO];

volatile uint32_t sai_tx_cplt_count = 0;
volatile uint32_t sai_rx_cplt_count = 0;
volatile uint32_t sai_tx_err_count  = 0;
volatile uint32_t sai_rx_err_count  = 0;
volatile uint32_t sai_last_err_code = 0;
/* USER CODE END PV */

/* USER CODE BEGIN 2 — Fill TX buffer, patch shared regs, start RX then TX */
for (int i = 0; i < SINE_POINTS; i++) {
    sai_dma_buf[i * 2]     = sine_lut[i];   /* Left  */
    sai_dma_buf[i * 2 + 1] = sine_lut[i];   /* Right */
}

/* Patch 1: Block A → Block B internal sync routing.
 * MX_SAI1_Init leaves SAI1->GCR at zero. Set SYNCOUT = 01 so Block A
 * broadcasts its FS/SCK on the internal sync bus that Block B is listening
 * on. Without this, Block B never sees a frame and OVRs immediately. */
SAI1->GCR = SAI_GCR_SYNCOUT_0;

/* Patch 2: Block B Frame Synchro layout.
 * CubeMX greys Block B's Frame Synchro fields (implies inherit from A) but
 * the IOC stores zero defaults that DON'T match Block A's I2S setup. Patch
 * Block B's FRCR + SLOTR to standard I2S, matching Block A.
 * See Addendum §H5-HAL-5 for the full UX-trap analysis. */
SAI1_Block_B->FRCR = (31U << 0)        /* FRL  = 32 bits per frame */
                   | (15U << 8)        /* FSALL = 16 bits active */
                   | (1U  << 16)       /* FSDEF = Channel ID */
                   | (0U  << 17)       /* FSPOL = Active Low */
                   | (1U  << 18);      /* FSOFF = Before First Bit (I2S standard) */
SAI1_Block_B->SLOTR = (1U     << 8)    /* NBSLOT = 2 (stereo) */
                    | (0U     << 6)    /* SLOTSZ = DataSize */
                    | (0xFFFFU << 16); /* SLOTEN = all slots active */

/* Patch 3 (S15.1 carry-over): pre-fill Block A's FIFO with two halfword
 * writes so the HAL's "wait for FIFO not empty" check passes — see
 * Addendum §H5-HAL-3. Use the first two LUT samples (both zero at
 * sine[0], harmless gap-free start). */
SAI1_Block_A->DR = 0x40004000U;        /* +16384 left + right */
SAI1_Block_A->DR = 0xC000C000U;        /* -16384 left + right */

/* Arm Block B (slave RX) FIRST so it's listening before Block A's clocks
 * start. Then start Block A — its clocks begin, Block B locks onto FS. */
HAL_SAI_Receive_DMA(&hsai_BlockB1, (uint8_t *)sai_rx_buf, SAI_DMA_BUF_STEREO);
HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t *)sai_dma_buf, SAI_DMA_BUF_STEREO);

HAL_Delay(100);  /* Let ~22 LUT cycles run, callbacks re-arming each block */

uint32_t nonzero = 0;
int16_t rx_min = 32767, rx_max = -32768;
for (int i = 0; i < SAI_DMA_BUF_STEREO; i++) {
    if (sai_rx_buf[i] != 0) nonzero++;
    if (sai_rx_buf[i] < rx_min) rx_min = sai_rx_buf[i];
    if (sai_rx_buf[i] > rx_max) rx_max = sai_rx_buf[i];
}
printf("S15.2 RX: nonzero=%lu/%d range=[%d,%d] callbacks Tx=%lu Rx=%lu\r\n",
       nonzero, SAI_DMA_BUF_STEREO, rx_min, rx_max,
       sai_tx_cplt_count, sai_rx_cplt_count);
/* USER CODE END 2 */

/* USER CODE BEGIN 4 — DMA-Normal-mode re-arm callbacks (see §H5-HAL-4) */
void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI1_Block_A) {
        sai_tx_cplt_count++;
        HAL_SAI_Transmit_DMA(hsai, (uint8_t *)sai_dma_buf, SAI_DMA_BUF_STEREO);
    }
}
void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI1_Block_B) {
        sai_rx_cplt_count++;
        HAL_SAI_Receive_DMA(hsai, (uint8_t *)sai_rx_buf, SAI_DMA_BUF_STEREO);
    }
}
void HAL_SAI_ErrorCallback(SAI_HandleTypeDef *hsai) {
    sai_last_err_code = hsai->ErrorCode;
    if (hsai->Instance == SAI1_Block_A) sai_tx_err_count++;
    if (hsai->Instance == SAI1_Block_B) sai_rx_err_count++;
}
/* USER CODE END 4 */
