/* --- Listing 1 --- */
#define SINE_POINTS 100
static const int16_t sine_lut[SINE_POINTS] = {
    0, 1543, 3080, 4605, 6112, 7594, 9047, 10464, 11840, 13168, 14445, 15665, 16823, 17915, 18936, 19882, 20750, 21536, 22237, 22850, 23373, 23804, 24141, 24382, 24528, 24576, 24528, 24382, 24141, 23804, 23373, 22850, 22237, 21536, 20750, 19882, 18936, 17915, 16823, 15665, 14445, 13168, 11840, 10464, 9047, 7594, 6112, 4605, 3080, 1543, 0, -1543, -3080, -4605, -6112, -7594, -9047, -10464, -11840, -13168, -14445, -15665, -16823, -17915, -18936, -19882, -20750, -21536, -22237, -22850, -23373, -23804, -24141, -24382, -24528, -24576, -24528, -24382, -24141, -23804, -23373, -22850, -22237, -21536, -20750, -19882, -18936, -17915, -16823, -15665, -14445, -13168, -11840,
    -10464, -9047, -7594, -6112, -4605, -3080, -1543 };
/* Stereo DMA buffer: interleaved L/R, 200 halfwords */
#define SAI_DMA_BUF_STEREO (SINE_POINTS * 2)
static int16_t sai_dma_buf[SAI_DMA_BUF_STEREO];

/* --- Listing 2 --- */
/* USER CODE BEGIN 2 */
{
    /* Fill stereo DMA buffer: same sine on left and right channels. */
    for (int i = 0; i < SINE_POINTS; i++) {
        sai_dma_buf[i * 2]     = sine_lut[i];   /* Left  */
        sai_dma_buf[i * 2 + 1] = sine_lut[i];   /* Right */
    }

    /* H5 SAI HAL workaround: HAL_SAI_Transmit_DMA waits for the FIFO to be
     * non-empty before enabling SAI, but on H5 the DMA peripheral-request
     * line doesn't fire until SAI is actively running. Pre-fill the FIFO
     * with one stereo frame (two halfword writes) so the HAL's wait loop
     * passes immediately, SAI enables, and DMA takes over from there.
     * See Addendum §H5-HAL-3 for the full root-cause analysis. */
    SAI1_Block_A->DR = sai_dma_buf[0];   /* Left  slot 0 */
    SAI1_Block_A->DR = sai_dma_buf[1];   /* Right slot 0 */

    /* Start the continuous circular DMA. Sine plays forever. */
    HAL_SAI_Transmit_DMA(&hsai_BlockA1,
                         (uint8_t *)sai_dma_buf,
                         SAI_DMA_BUF_STEREO);
}
/* USER CODE END 2 */
