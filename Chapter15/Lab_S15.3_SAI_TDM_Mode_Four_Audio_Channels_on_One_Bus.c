/* --- Listing 1 --- */
/* 4-channel TDM DMA buffer: CH0, CH1, CH2, CH3 interleaved */
/* Each ‘frame’ = 4 samples, one per slot */
#define TDM_FRAMES 48 /* ~1.09 ms at 44.1 kHz */
#define TDM_SLOTS 4
static int16_t tdm_buf[TDM_FRAMES * TDM_SLOTS];
/* Fill: CH0=sine 440Hz, CH1=sine 880Hz, CH2=silence, CH3=test tone */
static const int16_t ch0_amp = 0x4000; /* 50% amplitude */
for
(int f = 0; f < TDM_FRAMES; f++)
{
    float t = (float)f / 44100.0f;
    tdm_buf[f*4 + 0] = (int16_t)(ch0_amp *
    sinf(2*3.14159f*440.0f*t));
    tdm_buf[f*4 + 1] = (int16_t)(ch0_amp *
    sinf(2*3.14159f*880.0f*t));
    tdm_buf[f*4 + 2] = 0;
    tdm_buf[f*4 + 3] = (f % 8 < 4) ? 0x7FFF : 0; /* ~5.5 kHz square at 44.1 kHz */
}
HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t *)tdm_buf, TDM_FRAMES *
TDM_SLOTS);
