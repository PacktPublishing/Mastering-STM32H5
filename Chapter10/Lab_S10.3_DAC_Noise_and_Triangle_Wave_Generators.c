/* --- Listing 1 --- */
/* Start TIM15 and DAC – triangle wave appears on PA4 with no */
DMA/CPU */
HAL_TIM_Base_Start(&htim15);
HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
/* Switch to triangle wave – must stop DAC first */
HAL_DAC_Stop(&hdac1, DAC_CHANNEL_1);
HAL_DACEx_TriangleWaveGenerate(&hdac1, DAC_CHANNEL_1,
DAC_TRIANGLEAMPLITUDE_4095);
HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
/* Switch to pseudo-random noise */
HAL_DAC_Stop(&hdac1,
DAC_CHANNEL_1);
HAL_DACEx_NoiseWaveGenerate(&hdac1, DAC_CHANNEL_1,
DAC_LFSRUNMASK_BITS10_0);
HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
/* Return to normal (software-controlled) output */
HAL_DAC_Stop(&hdac1, DAC_CHANNEL_1);
HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 2048);
HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
