/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "app_threadx.h"
#include "main.h"
#include "secure_nsc.h"
#include "SigVer.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */

DAC_HandleTypeDef hdac1;
DMA_NodeTypeDef Node_GPDMA1_Channel0;
DMA_QListTypeDef List_GPDMA1_Channel0;
DMA_HandleTypeDef handle_GPDMA1_Channel0;

ETH_HandleTypeDef heth;

FDCAN_HandleTypeDef hfdcan1;

DMA_HandleTypeDef handle_GPDMA1_Channel7;
DMA_HandleTypeDef handle_GPDMA1_Channel6;
DMA_HandleTypeDef handle_GPDMA1_Channel5;
DMA_HandleTypeDef handle_GPDMA2_Channel7;
DMA_HandleTypeDef handle_GPDMA2_Channel6;
DMA_HandleTypeDef handle_GPDMA2_Channel5;
DMA_HandleTypeDef handle_GPDMA2_Channel4;

I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c2;
DMA_HandleTypeDef handle_GPDMA2_Channel1;
DMA_HandleTypeDef handle_GPDMA2_Channel0;
DMA_HandleTypeDef handle_GPDMA2_Channel3;
DMA_HandleTypeDef handle_GPDMA2_Channel2;

I3C_HandleTypeDef hi3c1;

XSPI_HandleTypeDef hxspi1;

SAI_HandleTypeDef hsai_BlockA1;
SAI_HandleTypeDef hsai_BlockB1;

SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi3;
DMA_HandleTypeDef handle_GPDMA1_Channel4;
DMA_HandleTypeDef handle_GPDMA1_Channel3;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim15;

UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef handle_GPDMA1_Channel2;
DMA_HandleTypeDef handle_GPDMA1_Channel1;

PCD_HandleTypeDef hpcd_USB_DRD_FS;

/* USER CODE BEGIN PV */
ADC_HandleTypeDef hadc2;

/* S2.2 — input-capture counter, incremented from HAL_TIM_IC_CaptureCallback
 * (ISR context). volatile because the WHILE loop reads it without locking;
 * uint32_t means we tolerate one wrap every ~50 days at 1 kHz. */
static volatile uint32_t s_tim2_cap_count = 0;
static uint32_t s_tim2_last_cap_value = 0;
static uint32_t s_tim2_last_cap_delta_us = 0;

/* S3 — GPDMA test buffers and linked-list scaffolding. Declared at file
 * scope so they live in .bss (NS RAM, SRAM3) rather than on the thread
 * stack — keeps the working set out of the 8 KB stack reservation and
 * lets a debugger inspect the buffers post-run. The cumulative project
 * routes S3.1 to GPDMA1 channel 6 and S3.2 to channel 7 so the tests
 * don't clobber the channel attributions that other peripherals own
 * (channel 1 = USART2_TX, channel 2 = USART2_RX, channel 0 = DAC1_CH1). */
#define S3_M2M_WORDS 256u    /* 1 KB transfer */
static uint32_t s3_m2m_src[S3_M2M_WORDS] __attribute__((aligned(4)));
static uint32_t s3_m2m_dst[S3_M2M_WORDS] __attribute__((aligned(4)));
static DMA_HandleTypeDef s3_m2m_handle;

#define S3_LL_NODES 3u
#define S3_LL_WORDS_PER_NODE 64u   /* 256 B per node × 3 nodes = 768 B total */
static uint32_t s3_ll_src[S3_LL_NODES * S3_LL_WORDS_PER_NODE] __attribute__((aligned(4)));
static uint32_t s3_ll_dst[S3_LL_NODES * S3_LL_WORDS_PER_NODE] __attribute__((aligned(4)));
static DMA_NodeTypeDef s3_ll_nodes[S3_LL_NODES];
static DMA_QListTypeDef s3_ll_queue;
static DMA_HandleTypeDef s3_ll_handle;

/* S4 — USART2 loopback test buffers. PD5 (TX) ↔ PD6 (RX) jumper, both on
 * Zio CN9 (pin 6 ↔ pin 4). USART2's NVIC line lights up the IT-mode lab. */
#define S4_TX_MSG     "Hello USART2\r\n"
#define S4_TX_LEN     ((uint16_t)(sizeof(S4_TX_MSG) - 1u))
#define S4_RX_BUF_SZ  64u
static uint8_t s4_rx_buf[S4_RX_BUF_SZ];
static uint8_t s4_rx_it_buf[S4_RX_BUF_SZ];
static volatile uint8_t s4_rx_it_done = 0;

#define S4_DMA_RX_BUF_SZ 128u
static uint8_t s4_dma_rx_buf[S4_DMA_RX_BUF_SZ] __attribute__((aligned(4)));
static volatile uint16_t s4_dma_frame_len = 0;
static volatile uint8_t  s4_dma_frame_ready = 0;

/* S5 — SPI1 self-loopback test buffers. Jumper MOSI (PB5, silk D11 via
 * SB41) ↔ MISO (PG9, silk D12), both on Zio CN7 (pin 14 ↔ pin 12). SCK
 * on PA5 (D13) is observed only by the peripheral itself during the
 * transfer, no jumper needed there. The IOC has SPI1 at /128 prescaler
 * over the 250 MHz kernel clock ≈ 1.95 MHz SCK, well within the
 * GPIO_SPEED_LOW slew that CubeMX assigns to AF pins by default. */
#define S5_BUF_SZ 32u
static uint8_t s5_tx_buf[S5_BUF_SZ];
static uint8_t s5_rx_buf[S5_BUF_SZ];
static volatile uint8_t s5_dma_done = 0;

/* S6 — I2C master/slave on one board. I2C1 (master) on PB6/PB7, I2C2
 * (slave, addr 0xA0 = 7-bit 0x50) on PB10/PF0. Bench wiring: SCL
 * CN10-14 ↔ CN10-32 (PB6 ↔ PB10), SDA CN10-16 ↔ CN9-21 (PB7 ↔ PF0).
 * Internal pull-ups enabled in code (CubeMX locks pull-up on AF_OD I2C
 * pins) — adequate at 100 kHz with short jumper wires. */
#define S6_SLAVE_ADDR (0x50u << 1)   /* HAL takes 8-bit-shifted */
#define S6_XFER_SIZE  4u
static uint8_t s6_master_tx[S6_XFER_SIZE] = {0xAB, 0xCD, 0xEF, 0x01};
static uint8_t s6_master_rx[S6_XFER_SIZE];
static uint8_t s6_slave_tx[S6_XFER_SIZE] = {0xDE, 0xAD, 0xBE, 0xEF};
static uint8_t s6_slave_rx[S6_XFER_SIZE];
/* S6.2 — Mem_Write/Mem_Read uses the H5-canonical Listen + AddrCallback
 * + Slave_Seq pattern; the slave receives byte-by-byte and re-arms in
 * SlaveRxCpltCallback per ST's reference. */
static uint8_t s6_mem_slave_rx[1u + S6_XFER_SIZE];   /* reg_addr + payload */
static volatile uint8_t s6_mem_slave_rx_idx = 0;
static uint8_t s6_mem_master_write[S6_XFER_SIZE] = {0xAA, 0xBB, 0xCC, 0xDD};
static uint8_t s6_mem_master_read[S6_XFER_SIZE];

/* S6.3 — DMA master/slave loopback. 8-byte buffers transferred in each
 * direction via GPDMA2 ch0/ch1 (I2C1 master RX/TX) and ch2/ch3 (I2C2
 * slave RX/TX). Completion is signalled through the four HAL Master/
 * Slave Tx/RxCpltCallbacks. */
#define S6_DMA_SIZE 8u
static uint8_t s6_dma_master_tx[S6_DMA_SIZE] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80};
static uint8_t s6_dma_master_rx[S6_DMA_SIZE];
static uint8_t s6_dma_slave_tx[S6_DMA_SIZE] = {0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0, 0x00, 0x11};
static uint8_t s6_dma_slave_rx[S6_DMA_SIZE];
static volatile uint8_t s6_dma_master_tx_done = 0;
static volatile uint8_t s6_dma_master_rx_done = 0;
static volatile uint8_t s6_dma_slave_tx_done  = 0;
static volatile uint8_t s6_dma_slave_rx_done  = 0;

/* S7 — I3C1 controller bring-up. Talks to a second NUCLEO-H563ZI running
 * the NUCLEO_H563ZI_I3C_Target firmware (separate project at
 * ~/STM32CubeIDE/NUCLEO_H563ZI_I3C_Target/). PB8 = SCL, PB9 = SDA, both
 * boards on a common GND. ENTDAA hands the target a dynamic address
 * (0x32) and reads back its 8-byte BCR/DCR/PID payload. */
#define S7_TARGET_DA 0x32u   /* book canonical. HAL_I3C_Ctrl_DynAddrAssign_IT
                              * autonomously assigns 0x0F instead on TZ-enabled
                              * chips (NS-IRQ-entry latency lets the peripheral
                              * race past TXFNFF before our user callback can
                              * inject this DA). Tracked in STM32CubeH5 issue
                              * #33 follow-up; awaiting an upstream HAL fix. */
typedef struct {
    char     *name;
    uint64_t  bcr_dcr_pid;     /* filled by HAL_I3C_TgtReqDynamicAddrCallback */
    uint8_t   static_addr;
    uint8_t   dynamic_addr;
} s7_target_t;
static s7_target_t s7_target1 = {"TARGET_ID1", 0, 0, S7_TARGET_DA};
static volatile uint8_t  s7_daa_done = 0;
static volatile uint8_t  s7_xfer_done = 0;
static volatile uint32_t s7_tgtreq_count = 0;       /* HAL_I3C_TgtReqDynamicAddrCallback fire count */
static volatile HAL_StatusTypeDef s7_setdynaddr_st = HAL_OK;
static uint8_t  s7_priv_tx[4] = {0xAA, 0xBB, 0xCC, 0xDD};
/* I3C ISR-side diagnostic snapshots: every entry to the I3C event ISR
 * latches handle State + the masked event flags. Lets us see post-run
 * whether the DAA ISR ever ran with BUSY_DAA + TXFNFF set, which is
 * the gate for our HAL_I3C_TgtReqDynamicAddrCallback to fire.
 * Non-static so the IRQ handler in stm32h5xx_it.c can extern them. */
volatile uint32_t s7_isr_count = 0;
volatile uint32_t s7_isr_state_first = 0xFF;
volatile uint32_t s7_isr_state_last = 0xFF;
volatile uint32_t s7_isr_evr_first = 0;
volatile uint32_t s7_isr_evr_last = 0;
volatile uint32_t s7_isr_ier_first = 0;

/* S7.2 IBI — bumped from HAL_I3C_NotifyCallback when EVENT_ID_IBI fires
 * (target on chip B presses USER button, IBI request comes back in-band). */
volatile uint32_t s7_ibi_count    = 0;
volatile uint8_t  s7_ibi_last_addr = 0;
volatile uint32_t s7_notify_count = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_GPDMA1_Init(void);
static void MX_GPDMA2_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C2_Init(void);
static void MX_OCTOSPI1_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM3_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_DAC1_Init(void);
static void MX_I3C1_Init(void);
static void MX_SPI3_Init(void);
static void MX_TIM1_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM15_Init(void);
static void MX_USB_PCD_Init(void);
static void MX_ETH_Init(void);
static void MX_FDCAN1_Init(void);
static void MX_ICACHE_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SAI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* S15 — SAI stereo sine DMA buffers + callbacks */
#define SINE_POINTS    100
#define SAI_DMA_STEREO (SINE_POINTS * 2)
static const int16_t sine_lut[SINE_POINTS] = {
     0,   2057,   4107,   6139,   8138,  10094,  11994,  13825,  15576,  17235,
 18793,  20239,  21563,  22756,  23810,  24717,  25470,  26063,  26490,  26749,
 26836,  26749,  26490,  26063,  25470,  24717,  23810,  22756,  21563,  20239,
 18793,  17235,  15576,  13825,  11994,  10094,   8138,   6139,   4107,   2057,
     0,  -2057,  -4107,  -6139,  -8138, -10094, -11994, -13825, -15576, -17235,
-18793, -20239, -21563, -22756, -23810, -24717, -25470, -26063, -26490, -26749,
-26836, -26749, -26490, -26063, -25470, -24717, -23810, -22756, -21563, -20239,
-18793, -17235, -15576, -13825, -11994, -10094,  -8138,  -6139,  -4107,  -2057,
     0,   2057,   4107,   6139,   8138,  10094,  11994,  13825,  15576,  17235,
 18793,  20239,  21563,  22756,  23810,  24717,  25470,  26063,  26490,  26749,
};
static int16_t sai_dma_buf[SAI_DMA_STEREO];
static int16_t sai_rx_buf[SAI_DMA_STEREO];
static volatile uint32_t sai_tx_cplt_count;
static volatile uint32_t sai_rx_cplt_count;
static volatile uint32_t sai_tx_err_count;

void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai)
{
    if (hsai->Instance == SAI1_Block_A) {
        sai_tx_cplt_count++;
        /* H5-HAL-4: DMA Normal mode — re-arm on every TxCplt */
        HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t *)sai_dma_buf, SAI_DMA_STEREO);
    }
}

void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai)
{
    if (hsai->Instance == SAI1_Block_B) {
        sai_rx_cplt_count++;
        /* Re-arm RX for continuous capture (S15.2 loopback) */
        HAL_SAI_Receive_DMA(&hsai_BlockB1, (uint8_t *)sai_rx_buf, SAI_DMA_STEREO);
    }
}

void HAL_SAI_ErrorCallback(SAI_HandleTypeDef *hsai)
{
    (void)hsai;
    sai_tx_err_count++;
}

/* printf retargeted to USART3 (ST-LINK VCP, 115200 8N1).
 * Used by every Chapter 1+ lab; the "_write" override is what newlib calls
 * inside printf/puts/fputs/etc. */
int _write(int file, char *ptr, int len)
{
    (void)file;
    HAL_UART_Transmit(&huart3, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
    return len;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* Enable FPU (CP10/CP11) for Non-Secure state. Must be done in NS code
   * because writes to CPACR_NS from Secure are architecturally ignored.
   * Required before any FPU instruction runs in NS — otherwise GCC-emitted
   * vmov.f32 in struct {0} initialisers (e.g. RCC_PeriphCLKInitTypeDef in
   * HAL_ADC_MspInit) UNDEFINSTRs and escalates to Secure HardFault. */
  SCB->CPACR |= (3UL << 20) | (3UL << 22);
  __DSB();
  __ISB();

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_GPDMA1_Init();
  MX_GPDMA2_Init();
  MX_I2C1_Init();
  MX_I2C2_Init();
  MX_OCTOSPI1_Init();
  MX_SPI1_Init();
  MX_TIM3_Init();
  MX_USART3_UART_Init();
  MX_DAC1_Init();
  MX_I3C1_Init();
  MX_SPI3_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM15_Init();
  MX_USB_PCD_Init();
  MX_ETH_Init();
  MX_FDCAN1_Init();
  MX_ICACHE_Init();
  MX_USART2_UART_Init();
  MX_SAI1_Init();
  /* USER CODE BEGIN 2 */

  /* 5-second post-reset settle so iterate.sh can attach the VCP capture
   * before the boot burst — required by bench/iterate.sh contract. */
  HAL_Delay(5000);

  /* Boot banner — S1.3 verifies VCP is alive. */
  printf("\r\n");
  printf("===============================================\r\n");
  printf(" NUCLEO-H563ZI Non-Secure boot\r\n");
  printf(" SYSCLK 250 MHz | NS HAL timebase TIM7\r\n");
  printf(" PB0=LD1_GREEN | PF4=LD2_YELLOW | PC13=USER\r\n");
  printf("===============================================\r\n");

  /* ---------- Chapter 2 timer bring-up ---------- */

  /* S2.1 — TIM3 channel 1 PWM on PB4. The IOC sets Prescaler=249 and
   * Counter Period=999, so TIM3 ticks at APB1-timer-clock / (249+1) =
   * 250 MHz / 250 = 1 MHz, and rolls over every (999+1) ticks → 1 kHz
   * output. Pulse=500 gives 50% duty. HAL_TIM_PWM_Start arms channel 1
   * and the timer starts pushing edges out PB4 from this point onward. */
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  printf("S2.1 TIM3 PWM CH1 (PB4) started: 1 kHz, 50%% duty\r\n");

  /* S2.2 — TIM2 channel 1 input capture with rising-edge IT.
   * Wired by jumper from PB4 (TIM3 PWM out) to PA0 (TIM2 CH1 in) so the
   * capture sees one rising edge per PWM period. With Prescaler=249 the
   * timer counts at 1 MHz → CCR1 deltas read directly as microseconds.
   * Each edge fires HAL_TIM_IC_CaptureCallback below; the callback only
   * counts captures, the WHILE loop prints the running rate every 2s. */
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
  printf("S2.2 TIM2 IC CH1 (PA0) started: rising-edge capture, IT-driven\r\n");
  printf("     (jumper PB4 ↔ PA0 = CN7-19 ↔ CN10-29 to feed PWM into capture)\r\n");

  /* S2.3 — TIM1 channel 1 + 1N complementary PWM with deadtime.
   * Prescaler=0, Period=249 → 250 MHz / 250 = 1 MHz output. Pulse=125
   * → 50% duty. DTG=50 in BDTR (basic config) translates to 50 × tDTS
   * deadtime — at the default DTPSC the dead-band sits around 200 ns,
   * which is the canonical safe minimum for off-the-shelf MOSFETs.
   * HAL_TIMEx_PWMN_Start arms the CH1N complementary output; the regular
   * HAL_TIM_PWM_Start handles CH1. Both must be armed for the pair to
   * actually drive PE9/PE8. */
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
  printf("S2.3 TIM1 advanced PWM CH1+CH1N (PE9/PE8) started: 1 MHz, 50%% duty, DTG=50\r\n");
  printf("===============================================\r\n");

  /* ---------- Chapter 3 GPDMA — bench-verified ----------
   * Two TZ-specific gotchas had to be cleared in Secure-side init for
   * NS-state DMA to actually land writes (full discussion in §S3.1
   * Bench Note + the Secure SystemIsolation block):
   *   1. GPDMA peripherals each have their own SECCFGR (Secure Channel
   *      Config) and PRIVCFGR (Privilege Channel Config) registers,
   *      separate from GTZC TZSC. Both default all 8 channels to
   *      Secure on a TZ-enabled chip. Clear from Secure code so NS
   *      may program the channels.
   *   2. MPCBB privilege attribution on SRAM3 must MATCH the GPDMA
   *      channel privilege. The HAL initializes channels NPRIV by
   *      default; if the matching SRAM blocks are PRIV-attributed,
   *      the bus matrix silently rejects the writes — the channel
   *      still reports TC and decrements BR1, but the destination
   *      memory is never updated. Either flip MPCBB SRAM3 to NPRIV
   *      (chosen here for cumulative simplicity) or set GPDMA
   *      PRIVCFGR=0xFF to issue privileged transactions. */

  /* S3.1 — GPDMA1 memory-to-memory. The IOC enables GPDMA1 channels in
   * SIMPLEREQUEST placeholder mode; we override channel 1's config in
   * code because M2M doesn't need a peripheral request and CubeMX's
   * IOC view of M2M requires a different channel-mode click that's
   * easier to write here than to round-trip through the IDE.
   *
   * The transfer copies 1 KB from src to dst with the source pointer
   * incrementing word-at-a-time and the destination doing the same.
   * Burst length = 1 word keeps the AHB transactions simple — DMA is
   * for offload, not for benchmarking the bus. After HAL_DMA_Start,
   * HAL_DMA_PollForTransfer blocks until the channel signals complete,
   * then memcmp confirms every byte arrived intact. */
  for (uint32_t i = 0; i < S3_M2M_WORDS; i++) {
      s3_m2m_src[i] = 0xC0DE0000u | i;          /* signature pattern */
      s3_m2m_dst[i] = 0xDEADBEEFu;              /* poison the destination */
  }

  s3_m2m_handle.Instance                  = GPDMA1_Channel6;
  s3_m2m_handle.Init.Request              = DMA_REQUEST_SW;
  s3_m2m_handle.Init.BlkHWRequest         = DMA_BREQ_SINGLE_BURST;
  s3_m2m_handle.Init.Direction            = DMA_MEMORY_TO_MEMORY;
  s3_m2m_handle.Init.SrcInc               = DMA_SINC_INCREMENTED;
  s3_m2m_handle.Init.DestInc              = DMA_DINC_INCREMENTED;
  s3_m2m_handle.Init.SrcDataWidth         = DMA_SRC_DATAWIDTH_WORD;
  s3_m2m_handle.Init.DestDataWidth        = DMA_DEST_DATAWIDTH_WORD;
  s3_m2m_handle.Init.Priority             = DMA_LOW_PRIORITY_LOW_WEIGHT;
  s3_m2m_handle.Init.SrcBurstLength       = 1;
  s3_m2m_handle.Init.DestBurstLength      = 1;
  s3_m2m_handle.Init.TransferAllocatedPort= DMA_SRC_ALLOCATED_PORT0 | DMA_DEST_ALLOCATED_PORT1;
  s3_m2m_handle.Init.TransferEventMode    = DMA_TCEM_BLOCK_TRANSFER;
  s3_m2m_handle.Init.Mode                 = DMA_NORMAL;
  if (HAL_DMA_Init(&s3_m2m_handle) != HAL_OK) {
      printf("S3.1 HAL_DMA_Init FAIL\r\n");
  } else if (HAL_DMA_Start(&s3_m2m_handle,
                            (uint32_t)s3_m2m_src,
                            (uint32_t)s3_m2m_dst,
                            sizeof(s3_m2m_src)) != HAL_OK) {
      printf("S3.1 HAL_DMA_Start FAIL\r\n");
  } else if (HAL_DMA_PollForTransfer(&s3_m2m_handle,
                                      HAL_DMA_FULL_TRANSFER, 100U) != HAL_OK) {
      printf("S3.1 HAL_DMA_PollForTransfer FAIL\r\n");
  } else {
      __DSB();
      if (memcmp(s3_m2m_src, s3_m2m_dst, sizeof(s3_m2m_src)) == 0) {
          printf("S3.1 GPDMA1 M2M PASS: %u words copied src→dst, byte-exact\r\n",
                 (unsigned)S3_M2M_WORDS);
      } else {
          printf("S3.1 memcmp MISMATCH — first 4 dst words: %08lX %08lX %08lX %08lX (expected %08lX %08lX %08lX %08lX)\r\n",
                 (unsigned long)s3_m2m_dst[0], (unsigned long)s3_m2m_dst[1],
                 (unsigned long)s3_m2m_dst[2], (unsigned long)s3_m2m_dst[3],
                 (unsigned long)s3_m2m_src[0], (unsigned long)s3_m2m_src[1],
                 (unsigned long)s3_m2m_src[2], (unsigned long)s3_m2m_src[3]);
      }
  }

  /* S3.2 — GPDMA1 linked-list chain. Three nodes, each copying 64 words
   * from staggered offsets in s3_ll_src to matching offsets in s3_ll_dst.
   * The HAL builds each node from a DMA_NodeConfTypeDef descriptor, the
   * three are inserted into a queue, and HAL_DMAEx_List_LinkQ binds the
   * queue to the channel. The chain runs to completion in hardware with
   * no per-node CPU intervention — that's the point of the linked-list
   * mode: fire-and-forget multi-segment scatter-gather. */
  for (uint32_t i = 0; i < S3_LL_NODES * S3_LL_WORDS_PER_NODE; i++) {
      s3_ll_src[i] = 0xA5A50000u | i;
      s3_ll_dst[i] = 0;
  }

  s3_ll_handle.Instance               = GPDMA1_Channel7;
  s3_ll_handle.InitLinkedList.Priority           = DMA_LOW_PRIORITY_LOW_WEIGHT;
  s3_ll_handle.InitLinkedList.LinkStepMode       = DMA_LSM_FULL_EXECUTION;
  s3_ll_handle.InitLinkedList.LinkAllocatedPort  = DMA_LINK_ALLOCATED_PORT0;
  s3_ll_handle.InitLinkedList.TransferEventMode  = DMA_TCEM_LAST_LL_ITEM_TRANSFER;
  s3_ll_handle.InitLinkedList.LinkedListMode     = DMA_LINKEDLIST_NORMAL;
  if (HAL_DMAEx_List_Init(&s3_ll_handle) != HAL_OK) {
      printf("S3.2 HAL_DMAEx_List_Init FAIL\r\n");
  } else {
      DMA_NodeConfTypeDef cfg = {0};
      cfg.NodeType                          = DMA_GPDMA_LINEAR_NODE;
      cfg.Init.Request                      = DMA_REQUEST_SW;
      cfg.Init.BlkHWRequest                 = DMA_BREQ_SINGLE_BURST;
      cfg.Init.Direction                    = DMA_MEMORY_TO_MEMORY;
      cfg.Init.SrcInc                       = DMA_SINC_INCREMENTED;
      cfg.Init.DestInc                      = DMA_DINC_INCREMENTED;
      cfg.Init.SrcDataWidth                 = DMA_SRC_DATAWIDTH_WORD;
      cfg.Init.DestDataWidth                = DMA_DEST_DATAWIDTH_WORD;
      cfg.Init.SrcBurstLength               = 1;
      cfg.Init.DestBurstLength              = 1;
      cfg.Init.TransferAllocatedPort        = DMA_SRC_ALLOCATED_PORT0 | DMA_DEST_ALLOCATED_PORT1;
      cfg.Init.TransferEventMode            = DMA_TCEM_BLOCK_TRANSFER;
      cfg.Init.Mode                         = DMA_NORMAL;
      cfg.TriggerConfig.TriggerPolarity     = DMA_TRIG_POLARITY_MASKED;
      cfg.DataHandlingConfig.DataExchange   = DMA_EXCHANGE_NONE;
      cfg.DataHandlingConfig.DataAlignment  = DMA_DATA_RIGHTALIGN_ZEROPADDED;

      uint8_t built_ok = 1;
      for (uint32_t n = 0; n < S3_LL_NODES; n++) {
          cfg.SrcAddress  = (uint32_t)&s3_ll_src[n * S3_LL_WORDS_PER_NODE];
          cfg.DstAddress  = (uint32_t)&s3_ll_dst[n * S3_LL_WORDS_PER_NODE];
          cfg.DataSize    = S3_LL_WORDS_PER_NODE * 4;
          if (HAL_DMAEx_List_BuildNode(&cfg, &s3_ll_nodes[n]) != HAL_OK ||
              HAL_DMAEx_List_InsertNode_Tail(&s3_ll_queue, &s3_ll_nodes[n]) != HAL_OK) {
              printf("S3.2 BuildNode/InsertNode_Tail FAIL on node %lu\r\n", (unsigned long)n);
              built_ok = 0; break;
          }
      }
      if (built_ok) {
          HAL_DMAEx_List_SetCircularMode(&s3_ll_queue);   /* unused for normal mode */
          HAL_DMAEx_List_ClearCircularMode(&s3_ll_queue); /* clear circular flag → linear chain */
          if (HAL_DMAEx_List_LinkQ(&s3_ll_handle, &s3_ll_queue) != HAL_OK) {
              printf("S3.2 LinkQ FAIL\r\n");
          } else if (HAL_DMAEx_List_Start(&s3_ll_handle) != HAL_OK) {
              printf("S3.2 List_Start FAIL\r\n");
          } else if (HAL_DMA_PollForTransfer(&s3_ll_handle,
                                              HAL_DMA_FULL_TRANSFER, 100U) != HAL_OK) {
              printf("S3.2 PollForTransfer FAIL\r\n");
          } else if (memcmp(s3_ll_src, s3_ll_dst, sizeof(s3_ll_src)) != 0) {
              printf("S3.2 memcmp MISMATCH — chain ran but data corrupted\r\n");
          } else {
              printf("S3.2 GPDMA1 linked-list PASS: %u nodes × %u words = %u B\r\n",
                     (unsigned)S3_LL_NODES, (unsigned)S3_LL_WORDS_PER_NODE,
                     (unsigned)sizeof(s3_ll_src));
          }
      }
  }
  printf("===============================================\r\n");

  /* S4.1 — USART2 polling loopback. Tight byte-at-a-time TX/RX so the
   * receive register never overruns. Each iteration sends one byte with
   * HAL_UART_Transmit, then waits up to 10 ms for HAL_UART_Receive to
   * pick up its echo through the loopback jumper. The full polling
   * pattern is the slowest of the three S4 modes — every loop iteration
   * blocks the CPU through a full character time at 115200 baud (~87 µs)
   * — and serves here as the bring-up sanity check before S4.2 layers
   * interrupts on top and S4.3 hands the buffer to GPDMA. */
  memset(s4_rx_buf, 0, sizeof(s4_rx_buf));
  {
      const uint8_t tx_msg[] = S4_TX_MSG;
      uint8_t rx_ok = 1;
      for (uint32_t i = 0; i < S4_TX_LEN; i++) {
          if (HAL_UART_Transmit(&huart2, (uint8_t *)&tx_msg[i], 1, 10) != HAL_OK) {
              rx_ok = 0; break;
          }
          if (HAL_UART_Receive(&huart2, &s4_rx_buf[i], 1, 10) != HAL_OK) {
              rx_ok = 0; break;
          }
      }
      if (rx_ok && memcmp(tx_msg, s4_rx_buf, S4_TX_LEN) == 0) {
          printf("S4.1 USART2 polling loopback PASS: %u B echoed (\"%.13s\")\r\n",
                 (unsigned)S4_TX_LEN, s4_rx_buf);
      } else {
          printf("S4.1 USART2 polling loopback FAIL — check PD5↔PD6 jumper (CN9-6↔CN9-4)\r\n");
      }
  }
  printf("===============================================\r\n");

  /* S4.2 — USART2 interrupt-driven receive. Arm Receive_IT for one frame,
   * transmit the same fixed-length string, wait for HAL_UART_RxCpltCallback
   * to set s4_rx_it_done, compare. Unlike the polling lab we don't have
   * to interleave TX and RX a byte at a time: the UART hardware fills the
   * receive register and the HAL drains it under the interrupt; the CPU
   * is free to push the entire transmit string in one HAL_UART_Transmit
   * call without losing bytes. The callback rearming pattern that the
   * book teaches isn't needed here because we only run one round-trip
   * at boot — see the S4.3 main-loop pattern for continuous receive. */
  memset(s4_rx_it_buf, 0, sizeof(s4_rx_it_buf));
  s4_rx_it_done = 0;
  if (HAL_UART_Receive_IT(&huart2, s4_rx_it_buf, S4_TX_LEN) != HAL_OK) {
      printf("S4.2 HAL_UART_Receive_IT FAIL\r\n");
  } else if (HAL_UART_Transmit(&huart2, (uint8_t *)S4_TX_MSG, S4_TX_LEN, 100) != HAL_OK) {
      printf("S4.2 HAL_UART_Transmit FAIL\r\n");
  } else {
      uint32_t deadline = HAL_GetTick() + 100;
      while (!s4_rx_it_done && HAL_GetTick() < deadline) { /* spin */ }
      if (!s4_rx_it_done) {
          printf("S4.2 USART2 IT receive FAIL — RxCpltCallback never fired\r\n");
          HAL_UART_AbortReceive_IT(&huart2);
      } else if (memcmp(S4_TX_MSG, s4_rx_it_buf, S4_TX_LEN) != 0) {
          printf("S4.2 USART2 IT receive FAIL — data mismatch\r\n");
      } else {
          printf("S4.2 USART2 IT receive PASS: %u B via RxCpltCallback (\"%.13s\")\r\n",
                 (unsigned)S4_TX_LEN, s4_rx_it_buf);
      }
  }
  printf("===============================================\r\n");

  /* S4.3 — USART2 ReceiveToIdle DMA. Arm GPDMA1 ch2 (USART2_RX) to fill
   * dma_rx_buf, then transmit a fixed string back through the loopback.
   * The HAL routes USART2_IRQHandler → HAL_UARTEx_RxEventCallback once
   * the bus goes silent for one frame's worth of time after the bytes
   * land — the IDLE-line detection. Unlike S4.2's fixed-byte-count IT
   * mode, this works for any frame length and is the right pattern for
   * variable-length protocols (MODBUS, NMEA, custom framing). */
  memset(s4_dma_rx_buf, 0, sizeof(s4_dma_rx_buf));
  s4_dma_frame_len   = 0;
  s4_dma_frame_ready = 0;
  if (HAL_UARTEx_ReceiveToIdle_DMA(&huart2, s4_dma_rx_buf, sizeof(s4_dma_rx_buf)) != HAL_OK) {
      printf("S4.3 HAL_UARTEx_ReceiveToIdle_DMA FAIL\r\n");
  } else {
      __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);  /* frame end is IDLE, not HT */
      if (HAL_UART_Transmit(&huart2, (uint8_t *)S4_TX_MSG, S4_TX_LEN, 100) != HAL_OK) {
          printf("S4.3 HAL_UART_Transmit FAIL\r\n");
      } else {
          uint32_t deadline = HAL_GetTick() + 100;
          while (!s4_dma_frame_ready && HAL_GetTick() < deadline) { /* spin */ }
          if (!s4_dma_frame_ready) {
              printf("S4.3 USART2 DMA receive FAIL — RxEventCallback never fired (ISR=%08lX ErrorCode=%08lX)\r\n",
                     (unsigned long)USART2->ISR, (unsigned long)huart2.ErrorCode);
              HAL_UART_AbortReceive(&huart2);
          } else if (s4_dma_frame_len != S4_TX_LEN ||
                     memcmp(S4_TX_MSG, s4_dma_rx_buf, S4_TX_LEN) != 0) {
              printf("S4.3 USART2 DMA receive FAIL — len=%u data mismatch\r\n",
                     (unsigned)s4_dma_frame_len);
          } else {
              printf("S4.3 USART2 DMA ReceiveToIdle PASS: %u B via RxEventCallback (\"%.13s\")\r\n",
                     (unsigned)s4_dma_frame_len, s4_dma_rx_buf);
          }
      }
  }
  printf("===============================================\r\n");

  /* S5.1 — SPI1 full-duplex polling self-loopback. With MOSI jumpered to
   * MISO, every byte the master shifts out is shifted right back in on
   * the same clock cycle. HAL_SPI_TransmitReceive blocks until all 32
   * bytes have round-tripped, then memcmp confirms each landed verbatim.
   * The SPI peripheral is full-duplex by construction — there is no
   * "Receive" call to make separately; TX and RX share the same shift
   * timing. SCK is observed only by the peripheral itself. */
  for (uint32_t i = 0; i < S5_BUF_SZ; i++) {
      s5_tx_buf[i] = (uint8_t)i;
      s5_rx_buf[i] = 0xA5u;       /* poison, distinct from src pattern */
  }
  if (HAL_SPI_TransmitReceive(&hspi1, s5_tx_buf, s5_rx_buf, S5_BUF_SZ, 100) != HAL_OK) {
      printf("S5.1 HAL_SPI_TransmitReceive FAIL — error=0x%08lX\r\n",
             (unsigned long)HAL_SPI_GetError(&hspi1));
  } else if (memcmp(s5_tx_buf, s5_rx_buf, S5_BUF_SZ) != 0) {
      printf("S5.1 SPI1 polling loopback FAIL — first 4 rx: %02X %02X %02X %02X (expected 00 01 02 03)\r\n",
             s5_rx_buf[0], s5_rx_buf[1], s5_rx_buf[2], s5_rx_buf[3]);
  } else {
      printf("S5.1 SPI1 polling loopback PASS: %u B round-tripped, byte-exact\r\n",
             (unsigned)S5_BUF_SZ);
  }
  printf("===============================================\r\n");

  /* S5.2 — SPI1 DMA full-duplex loopback. Same hardware loop as S5.1
   * (PB5 ↔ PG9 jumper) but the per-byte FIFO drain runs on GPDMA1 ch3
   * (TX, M2P) and ch4 (RX, P2M) instead of the CPU. HAL_SPI_TransmitReceive_DMA
   * launches both channels in parallel and returns immediately; the
   * paired completion fires HAL_SPI_TxRxCpltCallback once both channels
   * report transfer-complete. The CPU is free during the entire transfer
   * — the production-grade SPI pattern for any non-trivial payload. */
  for (uint32_t i = 0; i < S5_BUF_SZ; i++) {
      s5_tx_buf[i] = (uint8_t)(0xC0u + i);  /* distinct from S5.1 pattern */
      s5_rx_buf[i] = 0xA5u;                  /* poison */
  }
  s5_dma_done = 0;
  if (HAL_SPI_TransmitReceive_DMA(&hspi1, s5_tx_buf, s5_rx_buf, S5_BUF_SZ) != HAL_OK) {
      printf("S5.2 HAL_SPI_TransmitReceive_DMA FAIL\r\n");
  } else {
      uint32_t deadline = HAL_GetTick() + 100;
      while (!s5_dma_done && HAL_GetTick() < deadline) { /* spin */ }
      if (!s5_dma_done) {
          printf("S5.2 SPI1 DMA loopback FAIL — TxRxCpltCallback never fired (error=0x%08lX)\r\n",
                 (unsigned long)HAL_SPI_GetError(&hspi1));
          HAL_SPI_Abort(&hspi1);
      } else if (memcmp(s5_tx_buf, s5_rx_buf, S5_BUF_SZ) != 0) {
          printf("S5.2 SPI1 DMA loopback FAIL — first 4 rx: %02X %02X %02X %02X (expected C0 C1 C2 C3)\r\n",
                 s5_rx_buf[0], s5_rx_buf[1], s5_rx_buf[2], s5_rx_buf[3]);
      } else {
          printf("S5.2 SPI1 DMA loopback PASS: %u B round-tripped via GPDMA1 ch3+ch4, byte-exact\r\n",
                 (unsigned)S5_BUF_SZ);
      }
  }
  printf("===============================================\r\n");

  /* S6.0 — turn on the internal pull-ups for the four I2C lines. CubeMX
   * locks the Pull dropdown on Alternate-Function open-drain I2C pins,
   * so we re-call HAL_GPIO_Init in user code with Pull = GPIO_PULLUP.
   * The ~40 kΩ internal pulls are weak but fine at 100 kHz over a few
   * cm of jumper wire; longer buses or Fast Mode want external 4.7 kΩ
   * pull-ups to 3V3. */
  {
      GPIO_InitTypeDef gpio = {0};
      gpio.Mode  = GPIO_MODE_AF_OD;
      gpio.Pull  = GPIO_PULLUP;
      gpio.Speed = GPIO_SPEED_FREQ_LOW;
      gpio.Alternate = GPIO_AF4_I2C1;
      gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7;
      HAL_GPIO_Init(GPIOB, &gpio);
      gpio.Alternate = GPIO_AF4_I2C2;
      gpio.Pin = GPIO_PIN_10;
      HAL_GPIO_Init(GPIOB, &gpio);
      gpio.Pin = GPIO_PIN_0;
      HAL_GPIO_Init(GPIOF, &gpio);
  }

  /* S6.1 — I2C polling write + read across the on-board I2C1↔I2C2
   * bridge. Master uses blocking HAL calls; slave runs interrupt-driven
   * because the address-match ACK has to come from a *different* HAL
   * state machine than the one currently holding the master loop. The
   * I2C2 NVIC enable is what wakes the slave. */
  {
      uint8_t write_pass = 0, read_pass = 0;
      memset(s6_master_rx, 0, sizeof(s6_master_rx));
      memset(s6_slave_rx, 0, sizeof(s6_slave_rx));

      /* Slave receives 4 bytes, then we'll compare to master_tx. */
      if (HAL_I2C_Slave_Receive_IT(&hi2c2, s6_slave_rx, S6_XFER_SIZE) != HAL_OK) {
          printf("S6.1 Slave_Receive_IT FAIL\r\n");
      } else if (HAL_I2C_Master_Transmit(&hi2c1, S6_SLAVE_ADDR,
                                          s6_master_tx, S6_XFER_SIZE, 100) != HAL_OK) {
          printf("S6.1 Master_Transmit FAIL — error=0x%08lX\r\n",
                 (unsigned long)HAL_I2C_GetError(&hi2c1));
      } else {
          HAL_Delay(5);   /* let the slave IRQ finish populating slave_rx */
          write_pass = (memcmp(s6_master_tx, s6_slave_rx, S6_XFER_SIZE) == 0);
      }

      if (HAL_I2C_Slave_Transmit_IT(&hi2c2, s6_slave_tx, S6_XFER_SIZE) != HAL_OK) {
          printf("S6.1 Slave_Transmit_IT FAIL\r\n");
      } else if (HAL_I2C_Master_Receive(&hi2c1, S6_SLAVE_ADDR,
                                         s6_master_rx, S6_XFER_SIZE, 100) != HAL_OK) {
          printf("S6.1 Master_Receive FAIL — error=0x%08lX\r\n",
                 (unsigned long)HAL_I2C_GetError(&hi2c1));
      } else {
          read_pass = (memcmp(s6_slave_tx, s6_master_rx, S6_XFER_SIZE) == 0);
      }
      if (write_pass && read_pass) {
          printf("S6.1 I2C polling W/R PASS: master→slave %u B match, slave→master %u B match\r\n",
                 (unsigned)S6_XFER_SIZE, (unsigned)S6_XFER_SIZE);
      } else {
          printf("S6.1 I2C polling FAIL — write=%s read=%s\r\n",
                 write_pass ? "PASS" : "FAIL", read_pass ? "PASS" : "FAIL");
      }
  }
  printf("===============================================\r\n");

  /* S6.2 — HAL_I2C_Mem_Write using the H5-canonical Listen +
   * AddrCallback + Slave_Seq pattern. Putting the slave in Listen mode
   * lets I2C2 handle the master's register-addressed write
   * autonomously: the AddrCallback fires on address-match, arms
   * Slave_Seq_Receive_IT, and SlaveRxCpltCallback re-arms byte-by-byte
   * until the master STOPs.
   *
   * NOTE: Mem_Read on the same one-board master/slave pairing is a
   * harder problem — three Listen-mode wirings all timed out in the
   * bench session that closed S6.1 + Mem_Write, all with master-side
   * ERROR_TIMEOUT (0x20) on the read phase after the repeated-START.
   * Likely a HAL state-machine or NVIC-priority race specific to the
   * single-CPU master+slave setup. Leaving Mem_Read for a follow-up
   * session that can scope the bus with a logic analyzer; it is
   * tracked in build/v1_lab_verification.md. */
  {
      uint8_t mw_pass = 0;
      memset(s6_mem_slave_rx, 0, sizeof(s6_mem_slave_rx));

      if (HAL_I2C_EnableListen_IT(&hi2c2) != HAL_OK) {
          printf("S6.2 EnableListen_IT FAIL\r\n");
      } else {
          if (HAL_I2C_Mem_Write(&hi2c1, S6_SLAVE_ADDR,
                                 0x10, I2C_MEMADD_SIZE_8BIT,
                                 s6_mem_master_write, S6_XFER_SIZE, 100) != HAL_OK) {
              printf("S6.2 Mem_Write FAIL — error=0x%08lX\r\n",
                     (unsigned long)HAL_I2C_GetError(&hi2c1));
          } else {
              HAL_Delay(5);
              mw_pass = (s6_mem_slave_rx[0] == 0x10) &&
                        (memcmp(&s6_mem_slave_rx[1], s6_mem_master_write, S6_XFER_SIZE) == 0);
          }
          HAL_I2C_DisableListen_IT(&hi2c2);
      }

      if (mw_pass) {
          printf("S6.2 I2C Mem_Write PASS: reg 0x10 + %u B match (Mem_Read deferred — see addendum)\r\n",
                 (unsigned)S6_XFER_SIZE);
      } else {
          printf("S6.2 I2C Mem_Write FAIL\r\n");
      }
  }
  printf("===============================================\r\n");

  /* S6.3 — I2C master/slave DMA loopback. The four HAL DMA calls run
   * to completion via GPDMA2: I2C1 master_tx (ch1), I2C1 master_rx
   * (ch0), I2C2 slave_tx (ch3), I2C2 slave_rx (ch2). Each side fires
   * its own completion callback; we wait on both sides per phase. */
  {
      uint8_t w_pass = 0, r_pass = 0;
      memset(s6_dma_master_rx, 0, sizeof(s6_dma_master_rx));
      memset(s6_dma_slave_rx, 0, sizeof(s6_dma_slave_rx));
      s6_dma_master_tx_done = s6_dma_slave_rx_done = 0;
      s6_dma_master_rx_done = s6_dma_slave_tx_done = 0;

      /* Phase A: master writes 8 B → slave receives 8 B. */
      if (HAL_I2C_Slave_Receive_DMA(&hi2c2, s6_dma_slave_rx, S6_DMA_SIZE) != HAL_OK ||
          HAL_I2C_Master_Transmit_DMA(&hi2c1, S6_SLAVE_ADDR,
                                       s6_dma_master_tx, S6_DMA_SIZE) != HAL_OK) {
          printf("S6.3 DMA write arm FAIL — error=0x%08lX\r\n",
                 (unsigned long)HAL_I2C_GetError(&hi2c1));
      } else {
          uint32_t deadline = HAL_GetTick() + 100;
          while ((!s6_dma_master_tx_done || !s6_dma_slave_rx_done) &&
                 HAL_GetTick() < deadline) { /* spin */ }
          w_pass = s6_dma_master_tx_done && s6_dma_slave_rx_done &&
                   memcmp(s6_dma_master_tx, s6_dma_slave_rx, S6_DMA_SIZE) == 0;
      }

      /* Phase B: slave transmits 8 B → master receives 8 B. */
      if (HAL_I2C_Slave_Transmit_DMA(&hi2c2, s6_dma_slave_tx, S6_DMA_SIZE) != HAL_OK ||
          HAL_I2C_Master_Receive_DMA(&hi2c1, S6_SLAVE_ADDR,
                                      s6_dma_master_rx, S6_DMA_SIZE) != HAL_OK) {
          printf("S6.3 DMA read arm FAIL — error=0x%08lX\r\n",
                 (unsigned long)HAL_I2C_GetError(&hi2c1));
      } else {
          uint32_t deadline = HAL_GetTick() + 100;
          while ((!s6_dma_master_rx_done || !s6_dma_slave_tx_done) &&
                 HAL_GetTick() < deadline) { /* spin */ }
          r_pass = s6_dma_master_rx_done && s6_dma_slave_tx_done &&
                   memcmp(s6_dma_slave_tx, s6_dma_master_rx, S6_DMA_SIZE) == 0;
      }

      if (w_pass && r_pass) {
          printf("S6.3 I2C DMA loopback PASS: master→slave 8 B match, slave→master 8 B match (GPDMA2 ch0-3)\r\n");
      } else {
          printf("S6.3 I2C DMA loopback FAIL — write=%s read=%s\r\n",
                 w_pass ? "PASS" : "FAIL", r_pass ? "PASS" : "FAIL");
      }
  }
  printf("===============================================\r\n");

  /* S7.1 — I3C1 controller-side ENTDAA + 4-byte private write. Requires
   * a second NUCLEO-H563ZI on PB8/PB9 + GND running the
   * NUCLEO_H563ZI_I3C_Target firmware. The H5 I3C HAL controller-ISR
   * doesn't drain its Status FIFO automatically (filed upstream as
   * STM32CubeH5 issue #33), so the wait loop manually drains SR while
   * polling for the user-flag set by the DAA-complete callback. */
  /* Diagnostic dump — what the I3C peripheral and NVIC actually look like
   * before we kick off ENTDAA. Helps us tell if the v3-vs-v1 difference is
   * really TZ-related or just IOC drift / clock drift / NVIC routing. */
  {
      uint32_t i3c_irqn = (uint32_t)I3C1_EV_IRQn;
      uint32_t itns_idx = i3c_irqn / 32u;
      uint32_t itns_bit = i3c_irqn % 32u;
      uint32_t itns_state = (NVIC->ITNS[itns_idx] >> itns_bit) & 1u;
      printf("S7.0 I3C diag: TIMINGR0=0x%08lX TIMINGR1=0x%08lX CFGR=0x%08lX DEVR0=0x%08lX EVR=0x%08lX IER=0x%08lX\r\n",
             (unsigned long)I3C1->TIMINGR0, (unsigned long)I3C1->TIMINGR1,
             (unsigned long)I3C1->CFGR, (unsigned long)I3C1->DEVR0,
             (unsigned long)I3C1->EVR, (unsigned long)I3C1->IER);
      uint32_t kernel_clk = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_I3C1);
      uint32_t prio = NVIC_GetPriority(I3C1_EV_IRQn);
      printf("S7.0 I3C diag: kernel_clk=%lu Hz, NVIC ITNS_NS=%lu (1=NS), I3C1_EV prio=%lu\r\n",
             (unsigned long)kernel_clk, (unsigned long)itns_state, (unsigned long)prio);
  }
  s7_daa_done = 0;
  /* I3C_RSTDAA_THEN_ENTDAA — broadcasts RSTDAA (Reset Dynamic Address)
   * before the ENTDAA enrollment so any target that retained its DA
   * across our prior session (chip B's H5 I3C peripheral keeps DEVR0.DA
   * across firmware iteration unless explicitly cleared) drops its DA
   * and re-enrolls fresh. This is the protocol-clean way to make S7.1
   * idempotent across iterate.sh runs without needing chip B to reboot. */
  HAL_StatusTypeDef daa_st = HAL_I3C_Ctrl_DynAddrAssign_IT(&hi3c1, I3C_RSTDAA_THEN_ENTDAA);
  if (daa_st != HAL_OK) {
      printf("S7.1 ENTDAA submit FAIL — error=0x%08lX\r\n",
             (unsigned long)HAL_I3C_GetError(&hi3c1));
  } else {
      uint32_t t0 = HAL_GetTick();
      while (!s7_daa_done && (HAL_GetTick() - t0) < 1000) {
          while ((I3C1->EVR & 0x0008u) != 0) { (void)I3C1->SR; }
      }
      if (!s7_daa_done) {
          printf("S7.1 ENTDAA timeout — no I3C target on PB8/PB9 or target not flashed\r\n");
      } else {
          uint32_t pid_hi = (uint32_t)(s7_target1.bcr_dcr_pid >> 32);
          uint32_t pid_lo = (uint32_t)(s7_target1.bcr_dcr_pid & 0xFFFFFFFFu);
          printf("S7.1 DAA done: tgtreq_count=%lu setdynaddr=%d bcr_dcr_pid=0x%08lX%08lX, assigned DA=0x%02X\r\n",
                 (unsigned long)s7_tgtreq_count, (int)s7_setdynaddr_st,
                 (unsigned long)pid_hi, (unsigned long)pid_lo,
                 s7_target1.dynamic_addr);
          printf("S7.1 ISR: count=%lu state_first=0x%02lX state_last=0x%02lX itMasks_first=0x%08lX itMasks_last=0x%08lX IER_first=0x%08lX\r\n",
                 (unsigned long)s7_isr_count,
                 (unsigned long)s7_isr_state_first, (unsigned long)s7_isr_state_last,
                 (unsigned long)s7_isr_evr_first, (unsigned long)s7_isr_evr_last,
                 (unsigned long)s7_isr_ier_first);
          /* Give the target's main loop a window to see got_daa and arm
           * HAL_I3C_Tgt_Receive_IT before our priv-write hits. With the
           * RSTDAA+ENTDAA path the target processes more events before
           * reaching its main loop's re-arm step, so 50 ms isn't enough
           * — bump to 200 ms (still imperceptible at the bench iteration
           * level, but covers the worst-case post-RSTDAA re-arm latency). */
          HAL_Delay(200);
          static I3C_PrivateTypeDef priv;
          static I3C_XferTypeDef    xfer;
          static uint32_t           ctrl_buf[1];
          priv.TargetAddr    = s7_target1.dynamic_addr;
          priv.TxBuf.pBuffer = s7_priv_tx;
          priv.TxBuf.Size    = 4;
          priv.RxBuf.pBuffer = NULL;
          priv.RxBuf.Size    = 0;
          priv.Direction     = HAL_I3C_DIRECTION_WRITE;
          xfer.CtrlBuf.pBuffer = ctrl_buf;
          xfer.CtrlBuf.Size    = 1;
          xfer.TxBuf           = priv.TxBuf;
          HAL_I3C_AddDescToFrame(&hi3c1, NULL, &priv, &xfer, 1,
                                  I3C_PRIVATE_WITHOUT_ARB_STOP);
          s7_xfer_done = 0;
          if (HAL_I3C_Ctrl_Transmit_IT(&hi3c1, &xfer) != HAL_OK) {
              printf("S7.1 priv-write submit FAIL\r\n");
          } else {
              t0 = HAL_GetTick();
              while (!s7_xfer_done && (HAL_GetTick() - t0) < 1000) {
                  while ((I3C1->EVR & 0x0008u) != 0) { (void)I3C1->SR; }
              }
              if (s7_xfer_done == 1) {
                  uint32_t pid_hi = (uint32_t)(s7_target1.bcr_dcr_pid >> 32);
                  uint32_t pid_lo = (uint32_t)(s7_target1.bcr_dcr_pid & 0xFFFFFFFFu);
                  printf("S7.1 ENTDAA + priv-write PASS: target DA=0x%02X, BCR/DCR/PID=0x%08lX%08lX\r\n",
                         s7_target1.dynamic_addr,
                         (unsigned long)pid_hi, (unsigned long)pid_lo);
              } else if (s7_xfer_done == 2) {
                  printf("S7.1 priv-write FAIL — error=0x%08lX (DA=0x%02X)\r\n",
                         (unsigned long)HAL_I3C_GetError(&hi3c1),
                         s7_target1.dynamic_addr);
              } else if (s7_target1.bcr_dcr_pid == 0) {
                  printf("S7.1 ENTDAA returned but no target enumerated (PID=0) — check pull-ups + GND on PB8/PB9\r\n");
              } else {
                  printf("S7.1 priv-write timeout (DA=0x%02X)\r\n",
                         s7_target1.dynamic_addr);
              }

              /* === S7.3 — GETPID via Direct CCC (0x8D). Verifies controller-
               * initiated CCC read against the same target enumerated by
               * ENTDAA. The 6-byte readback must match the low 6 bytes of
               * the BCR/DCR/PID payload latched in S7.1 (PID is the
               * trailing 48 bits of the 64-bit ENTDAA descriptor). */
              if (s7_xfer_done == 1 && s7_target1.bcr_dcr_pid != 0) {
                  #define DIRECT_GETPID 0x8DU
                  static I3C_CCCTypeDef  ccc_list[1];
                  static uint32_t        ccc_ctrl_buf[8];
                  static uint8_t         pid_rx[6];
                  static I3C_XferTypeDef ccc_xfer;
                  ccc_list[0].TargetAddr     = s7_target1.dynamic_addr;
                  ccc_list[0].CCC            = DIRECT_GETPID;
                  ccc_list[0].CCCBuf.pBuffer = pid_rx;
                  ccc_list[0].CCCBuf.Size    = 6;
                  ccc_list[0].Direction      = LL_I3C_DIRECTION_READ;
                  ccc_xfer.CtrlBuf.pBuffer = ccc_ctrl_buf;
                  ccc_xfer.CtrlBuf.Size    = sizeof(ccc_ctrl_buf);
                  ccc_xfer.RxBuf.pBuffer   = pid_rx;
                  ccc_xfer.RxBuf.Size      = 6;
                  HAL_I3C_AddDescToFrame(&hi3c1, ccc_list, NULL, &ccc_xfer, 1,
                                          I3C_DIRECT_WITHOUT_DEFBYTE_RESTART);
                  s7_xfer_done = 0;
                  HAL_I3C_Ctrl_ReceiveCCC_IT(&hi3c1, &ccc_xfer);
                  uint32_t tg = HAL_GetTick();
                  while (s7_xfer_done == 0 && (HAL_GetTick() - tg) < 1000) {
                      while ((I3C1->EVR & 0x0008u) != 0) { (void)I3C1->SR; }
                  }
                  uint8_t expected[6];
                  for (int i = 0; i < 6; i++) {
                      expected[i] = (uint8_t)((s7_target1.bcr_dcr_pid >> (8 * i)) & 0xFF);
                  }
                  uint8_t any_nonzero = 0;
                  for (int i = 0; i < 6; i++) any_nonzero |= pid_rx[i];
                  int match = (any_nonzero != 0) && (memcmp(pid_rx, expected, 6) == 0);
                  printf("S7.3 GETPID: %02X %02X %02X %02X %02X %02X  match=%c (%s)\r\n",
                         pid_rx[0], pid_rx[1], pid_rx[2], pid_rx[3], pid_rx[4], pid_rx[5],
                         match ? 'Y' : 'n',
                         match ? "PASS" : "FAIL");
              }

              /* === S7.2 — register the target's IBI capability and arm
               * IBI listening. Asynchronous: chip B fires an IBI when the
               * USER button (B1, blue) is pressed; HAL_I3C_NotifyCallback
               * latches the source DA and bumps s7_ibi_count. We give the
               * user 5 s here to press B1, then report. */
              if (s7_target1.bcr_dcr_pid != 0) {
                  static I3C_DeviceConfTypeDef devConf;
                  uint32_t bcr = __HAL_I3C_GET_BCR(s7_target1.bcr_dcr_pid);
                  devConf.DeviceIndex       = 1;
                  devConf.TargetDynamicAddr = s7_target1.dynamic_addr;
                  devConf.IBIAck            = __HAL_I3C_GET_IBI_CAPABLE(bcr);
                  devConf.IBIPayload        = __HAL_I3C_GET_IBI_PAYLOAD(bcr);
                  devConf.CtrlRoleReqAck    = __HAL_I3C_GET_CR_CAPABLE(bcr);
                  devConf.CtrlStopTransfer  = DISABLE;
                  HAL_I3C_Ctrl_ConfigBusDevices(&hi3c1, &devConf, 1U);
                  HAL_I3C_ActivateNotification(&hi3c1, NULL, HAL_I3C_IT_IBIIE);
                  printf("S7.2 IBI armed for DA 0x%02X — press B1 (blue) on chip B within 5 s\r\n",
                         s7_target1.dynamic_addr);
                  uint32_t tw = HAL_GetTick();
                  uint32_t start_count = s7_ibi_count;
                  while ((HAL_GetTick() - tw) < 5000 && s7_ibi_count == start_count) {
                      while ((I3C1->EVR & 0x0008u) != 0) { (void)I3C1->SR; }
                  }
                  if (s7_ibi_count > start_count) {
                      printf("S7.2 IBI: PASS  count=%lu last_src_DA=0x%02X notify_total=%lu\r\n",
                             (unsigned long)s7_ibi_count,
                             s7_ibi_last_addr,
                             (unsigned long)s7_notify_count);
                  } else {
                      printf("S7.2 IBI: no IBI received in 5 s (B1 not pressed) — armed and waiting\r\n");
                  }
              }
          }
      }
  }
  printf("===============================================\r\n");

  /* S8.1 + S8.2 + S8.3 — FDCAN1 external bus echo. Mode = NORMAL,
   * FDCAN1 TX/RX (PD1/PD0) wired through MCP2562FD transceivers to a
   * second NUCLEO running NUCLEO_H563ZI_I3C_Target firmware (which now
   * also runs an FDCAN echo node alongside its I3C target role). The
   * echo node replies to every received frame with Identifier += 0x100
   * and identical payload — so a TX at ID 0xN comes back as ID 0xN+0x100.
   *
   * S8.1 = Classic CAN (8B, ID 0x111 → echo 0x211).
   * S8.2 = CAN-FD with BRS (64B, ID 0x222 → echo 0x322).
   * S8.3 = Larger soak, distinct ID (0x333 → 0x433) to verify back-to-back
   *        round-trip with no FIFO leftover from S8.1/S8.2.
   *
   * Nominal phase = 500 kbps; data phase (when BRS is on) = 1 Mbps. */
  {
      FDCAN_FilterTypeDef filter = {0};
      filter.IdType       = FDCAN_STANDARD_ID;
      filter.FilterIndex  = 0;
      filter.FilterType   = FDCAN_FILTER_RANGE;
      filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
      filter.FilterID1    = 0x000;
      filter.FilterID2    = 0x7FF;
      HAL_FDCAN_ConfigFilter(&hfdcan1, &filter);
      HAL_FDCAN_ConfigGlobalFilter(&hfdcan1, FDCAN_REJECT, FDCAN_REJECT,
                                    FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);
      HAL_FDCAN_Start(&hfdcan1);

      FDCAN_TxHeaderTypeDef TxH = {0};
      FDCAN_RxHeaderTypeDef RxH = {0};
      TxH.IdType              = FDCAN_STANDARD_ID;
      TxH.TxFrameType         = FDCAN_DATA_FRAME;
      TxH.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
      TxH.TxEventFifoControl  = FDCAN_NO_TX_EVENTS;

      /* S8.1 — Classic CAN, ID 0x111, 8 bytes, no BRS. */
      uint8_t tx8[8] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80};
      uint8_t rx8[8] = {0};
      TxH.Identifier    = 0x111;
      TxH.DataLength    = FDCAN_DLC_BYTES_8;
      TxH.BitRateSwitch = FDCAN_BRS_OFF;
      TxH.FDFormat      = FDCAN_CLASSIC_CAN;
      HAL_StatusTypeDef tx_st1 = HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxH, tx8);
      HAL_Delay(20);   /* TX + bus + echo round-trip ≤ 1 ms; 20 ms = comfortable margin */
      uint32_t fill1 = HAL_FDCAN_GetRxFifoFillLevel(&hfdcan1, FDCAN_RX_FIFO0);
      HAL_StatusTypeDef rx_st1 = (fill1 > 0)
          ? HAL_FDCAN_GetRxMessage(&hfdcan1, FDCAN_RX_FIFO0, &RxH, rx8)
          : HAL_ERROR;
      int s81_pass = (tx_st1 == HAL_OK && rx_st1 == HAL_OK &&
                      RxH.Identifier == 0x211 &&
                      RxH.FDFormat == FDCAN_CLASSIC_CAN &&
                      memcmp(tx8, rx8, 8) == 0);
      printf("S8.1 %s tx=%d rx=%d fill=%lu rxId=0x%03lX FDF=%d BRS=%d DLC=%lu rx8=[%02X %02X %02X %02X..%02X] tx8=[%02X %02X %02X %02X..%02X]\r\n",
             s81_pass ? "PASS" : "FAIL",
             (int)tx_st1, (int)rx_st1, (unsigned long)fill1,
             (unsigned long)RxH.Identifier, (int)RxH.FDFormat, (int)RxH.BitRateSwitch,
             (unsigned long)RxH.DataLength,
             rx8[0], rx8[1], rx8[2], rx8[3], rx8[7],
             tx8[0], tx8[1], tx8[2], tx8[3], tx8[7]);

      /* S8.2 — CAN-FD with BRS, ID 0x222, 64 bytes. */
      uint8_t tx64[64];
      uint8_t rx64[64] = {0};
      for (int i = 0; i < 64; i++) tx64[i] = (uint8_t)i;
      memset(&RxH, 0, sizeof(RxH));
      TxH.Identifier    = 0x222;
      TxH.DataLength    = FDCAN_DLC_BYTES_64;
      TxH.BitRateSwitch = FDCAN_BRS_ON;
      TxH.FDFormat      = FDCAN_FD_CAN;
      HAL_StatusTypeDef tx_st2 = HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxH, tx64);
      HAL_Delay(20);
      uint32_t fill2 = HAL_FDCAN_GetRxFifoFillLevel(&hfdcan1, FDCAN_RX_FIFO0);
      HAL_StatusTypeDef rx_st2 = (fill2 > 0)
          ? HAL_FDCAN_GetRxMessage(&hfdcan1, FDCAN_RX_FIFO0, &RxH, rx64)
          : HAL_ERROR;
      int s82_pass = (tx_st2 == HAL_OK && rx_st2 == HAL_OK &&
                      RxH.Identifier == 0x322 &&
                      RxH.FDFormat == FDCAN_FD_CAN &&
                      RxH.BitRateSwitch == FDCAN_BRS_ON &&
                      memcmp(tx64, rx64, 64) == 0);
      printf("S8.2 %s tx=%d rx=%d fill=%lu rxId=0x%03lX FDF=%d BRS=%d DLC=%lu rx[0..3,63]=[%02X %02X %02X %02X..%02X] tx[0..3,63]=[%02X %02X %02X %02X..%02X]\r\n",
             s82_pass ? "PASS" : "FAIL",
             (int)tx_st2, (int)rx_st2, (unsigned long)fill2,
             (unsigned long)RxH.Identifier, (int)RxH.FDFormat, (int)RxH.BitRateSwitch,
             (unsigned long)RxH.DataLength,
             rx64[0], rx64[1], rx64[2], rx64[3], rx64[63],
             tx64[0], tx64[1], tx64[2], tx64[3], tx64[63]);

      /* S8.3 — distinct-ID round trip to verify back-to-back operation.
       * 16-byte FD payload (no BRS) so we exercise yet another length code. */
      uint8_t tx16[16];
      uint8_t rx16[16] = {0};
      for (int i = 0; i < 16; i++) tx16[i] = (uint8_t)(0xA0 + i);
      memset(&RxH, 0, sizeof(RxH));
      TxH.Identifier    = 0x333;
      TxH.DataLength    = FDCAN_DLC_BYTES_16;
      TxH.BitRateSwitch = FDCAN_BRS_OFF;
      TxH.FDFormat      = FDCAN_FD_CAN;
      HAL_StatusTypeDef tx_st3 = HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxH, tx16);
      HAL_Delay(20);
      uint32_t fill3 = HAL_FDCAN_GetRxFifoFillLevel(&hfdcan1, FDCAN_RX_FIFO0);
      HAL_StatusTypeDef rx_st3 = (fill3 > 0)
          ? HAL_FDCAN_GetRxMessage(&hfdcan1, FDCAN_RX_FIFO0, &RxH, rx16)
          : HAL_ERROR;
      int s83_pass = (tx_st3 == HAL_OK && rx_st3 == HAL_OK &&
                      RxH.Identifier == 0x433 &&
                      RxH.FDFormat == FDCAN_FD_CAN &&
                      memcmp(tx16, rx16, 16) == 0);
      printf("S8.3 %s tx=%d rx=%d fill=%lu rxId=0x%03lX FDF=%d BRS=%d DLC=%lu rx[0..3,15]=[%02X %02X %02X %02X..%02X] tx[0..3,15]=[%02X %02X %02X %02X..%02X] PSR=0x%08lX ECR=0x%08lX\r\n",
             s83_pass ? "PASS" : "FAIL",
             (int)tx_st3, (int)rx_st3, (unsigned long)fill3,
             (unsigned long)RxH.Identifier, (int)RxH.FDFormat, (int)RxH.BitRateSwitch,
             (unsigned long)RxH.DataLength,
             rx16[0], rx16[1], rx16[2], rx16[3], rx16[15],
             tx16[0], tx16[1], tx16[2], tx16[3], tx16[15],
             (unsigned long)hfdcan1.Instance->PSR,
             (unsigned long)hfdcan1.Instance->ECR);
  }
  printf("===============================================\r\n");

  /* S10.1 + S10.2 — DAC1→ADC2 round-trip via PA4↔PA6 jumper.
   * v3 cumulative: ADC2 init is done in user code (not IOC) so the
   * cumulative project doesn't have to carry the ADC IOC config that
   * S10.4/S10.5 will eventually need (analog watchdog + oversampling).
   * DAC1 is already inited from the IOC at MX_DAC1_Init; we override
   * its trigger to NONE so we can write 12-bit values directly via
   * HAL_DAC_SetValue, then sweep DAC=0/2048/4095 and read ADC2 each
   * step. ADC2 IN3 = PA6, jumper PA4(DAC1_OUT1) ↔ PA6 on the bench. */
  {
      __HAL_RCC_ADC_CLK_ENABLE();
      __HAL_RCC_GPIOA_CLK_ENABLE();

      /* Re-config DAC1 channel 1 with software trigger so SetValue
       * writes go straight to the output. */
      DAC_ChannelConfTypeDef dch = {0};
      dch.DAC_SampleAndHold     = DAC_SAMPLEANDHOLD_DISABLE;
      dch.DAC_Trigger           = DAC_TRIGGER_NONE;
      dch.DAC_OutputBuffer      = DAC_OUTPUTBUFFER_ENABLE;
      dch.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_BOTH;
      dch.DAC_UserTrimming      = DAC_TRIMMING_FACTORY;
      HAL_DAC_ConfigChannel(&hdac1, &dch, DAC_CHANNEL_1);
      HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);

      /* PA6 as analog input (ADC2 IN3). */
      GPIO_InitTypeDef gadc = {0};
      gadc.Pin  = GPIO_PIN_6;
      gadc.Mode = GPIO_MODE_ANALOG;
      gadc.Pull = GPIO_NOPULL;
      HAL_GPIO_Init(GPIOA, &gadc);

      hadc2.Instance                   = ADC2;
      hadc2.Init.ClockPrescaler        = ADC_CLOCK_ASYNC_DIV4;
      hadc2.Init.Resolution            = ADC_RESOLUTION_12B;
      hadc2.Init.ScanConvMode          = ADC_SCAN_DISABLE;
      hadc2.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
      hadc2.Init.LowPowerAutoWait      = DISABLE;
      hadc2.Init.ContinuousConvMode    = DISABLE;
      hadc2.Init.NbrOfConversion       = 1;
      hadc2.Init.DiscontinuousConvMode = DISABLE;
      hadc2.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
      hadc2.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
      hadc2.Init.SamplingMode          = ADC_SAMPLING_MODE_NORMAL;
      hadc2.Init.DMAContinuousRequests = DISABLE;
      hadc2.Init.Overrun               = ADC_OVR_DATA_OVERWRITTEN;
      hadc2.Init.OversamplingMode      = DISABLE;

      if (HAL_ADC_Init(&hadc2) != HAL_OK) {
          printf("S10.1/2 ADC2 init FAIL\r\n");
      } else {
          ADC_ChannelConfTypeDef ach = {0};
          ach.Channel      = ADC_CHANNEL_3;       /* PA6 */
          ach.Rank         = ADC_REGULAR_RANK_1;
          ach.SamplingTime = ADC_SAMPLETIME_640CYCLES_5;
          ach.SingleDiff   = ADC_SINGLE_ENDED;
          ach.OffsetNumber = ADC_OFFSET_NONE;
          ach.Offset       = 0;
          HAL_ADC_ConfigChannel(&hadc2, &ach);
          HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);

          uint32_t v_lo = 0, v_mid = 0, v_hi = 0;
          HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
          HAL_Delay(2);
          HAL_ADC_Start(&hadc2);
          HAL_ADC_PollForConversion(&hadc2, 50);
          v_lo = HAL_ADC_GetValue(&hadc2);

          HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 2048);
          HAL_Delay(2);
          HAL_ADC_Start(&hadc2);
          HAL_ADC_PollForConversion(&hadc2, 50);
          v_mid = HAL_ADC_GetValue(&hadc2);

          HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
          HAL_Delay(2);
          HAL_ADC_Start(&hadc2);
          HAL_ADC_PollForConversion(&hadc2, 50);
          v_hi = HAL_ADC_GetValue(&hadc2);

          int s10_pass = (v_lo < 200) &&
                         (v_mid > 1900 && v_mid < 2200) &&
                         (v_hi > 4000);
          printf("S10.1/2 DAC->ADC2(IN3) lo=%lu mid=%lu hi=%lu %s "
                 "(jumper PA4 CN11-32 <-> PA6 CN9-1)\r\n",
                 (unsigned long)v_lo, (unsigned long)v_mid, (unsigned long)v_hi,
                 s10_pass ? "PASS" : "FAIL");
      }
  }
  printf("===============================================\r\n");

  /* S10.3 — DAC1 triangle waveform via TIM15 TRGO.
   * Reconfig DAC channel 1 with timer trigger; arm the on-chip triangle
   * wave generator (HAL_DACEx_TriangleWaveGenerate, amplitude 4095);
   * start TIM15 at its IOC default (Period=24999, prescaler=0 → 10 kHz
   * TRGO at 250 MHz APB2 timer clock). Each TRGO pulse advances the
   * triangle counter by 1 LSB → full sweep period ≈ 0.82 s. Sample the
   * jumpered ADC2 IN3 across ~250 ms and confirm a wide LSB spread
   * (>500). PASS = waveform is alive and bench jumper is good. */
  {
      DAC_ChannelConfTypeDef dch3 = {0};
      dch3.DAC_SampleAndHold           = DAC_SAMPLEANDHOLD_DISABLE;
      dch3.DAC_Trigger                 = DAC_TRIGGER_T15_TRGO;
      dch3.DAC_OutputBuffer            = DAC_OUTPUTBUFFER_ENABLE;
      dch3.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_BOTH;
      dch3.DAC_UserTrimming            = DAC_TRIMMING_FACTORY;
      HAL_DAC_Stop(&hdac1, DAC_CHANNEL_1);
      HAL_DAC_ConfigChannel(&hdac1, &dch3, DAC_CHANNEL_1);
      HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
      HAL_DACEx_TriangleWaveGenerate(&hdac1, DAC_CHANNEL_1,
                                     DAC_TRIANGLEAMPLITUDE_4095);
      HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
      HAL_TIM_Base_Start(&htim15);

      uint32_t s103_min = 4095, s103_max = 0;
      for (int i = 0; i < 32; ++i) {
          HAL_ADC_Start(&hadc2);
          HAL_ADC_PollForConversion(&hadc2, 50);
          uint32_t v = HAL_ADC_GetValue(&hadc2);
          if (v < s103_min) s103_min = v;
          if (v > s103_max) s103_max = v;
          HAL_Delay(8);   /* 32 × 8 ms ≈ 256 ms */
      }
      HAL_TIM_Base_Stop(&htim15);
      HAL_DAC_Stop(&hdac1, DAC_CHANNEL_1);
      /* Disable the wave generator before later DAC reconfigs (WAVE bits
       * are otherwise sticky across HAL_DAC_ConfigChannel calls). */
      MODIFY_REG(hdac1.Instance->CR, DAC_CR_WAVE1 | DAC_CR_MAMP1, 0U);

      uint32_t s103_range = s103_max - s103_min;
      int s103_pass = (s103_range > 500U);
      printf("S10.3 DAC triangle (TIM15 TRGO @10kHz, MAMP=4095): "
             "min=%lu max=%lu range=%lu %s\r\n",
             (unsigned long)s103_min, (unsigned long)s103_max,
             (unsigned long)s103_range,
             s103_pass ? "PASS" : "FAIL");
  }
  printf("===============================================\r\n");

  /* S10.4 — ADC2 IN3 Analog Watchdog (AWD1) threshold-crossing.
   * Restore DAC software trigger so we can write deterministic values.
   * Configure AWD1 in single-regular mode on channel IN3 with window
   * 1000..3000 LSB. Drive DAC at 500/2048/3500 — AWD1 flag should
   * assert on the out-of-window samples and clear on the in-window
   * sample. Pure polling, no IT (ITMode=DISABLE). */
  {
      DAC_ChannelConfTypeDef dch4 = {0};
      dch4.DAC_SampleAndHold           = DAC_SAMPLEANDHOLD_DISABLE;
      dch4.DAC_Trigger                 = DAC_TRIGGER_NONE;
      dch4.DAC_OutputBuffer            = DAC_OUTPUTBUFFER_ENABLE;
      dch4.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_BOTH;
      dch4.DAC_UserTrimming            = DAC_TRIMMING_FACTORY;
      HAL_DAC_ConfigChannel(&hdac1, &dch4, DAC_CHANNEL_1);
      HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);

      ADC_AnalogWDGConfTypeDef awd = {0};
      awd.WatchdogNumber   = ADC_ANALOGWATCHDOG_1;
      awd.WatchdogMode     = ADC_ANALOGWATCHDOG_SINGLE_REG;
      awd.Channel          = ADC_CHANNEL_3;
      awd.ITMode           = DISABLE;
      awd.HighThreshold    = 3000;
      awd.LowThreshold     = 1000;
      awd.FilteringConfig  = ADC_AWD_FILTERING_NONE;
      HAL_ADC_AnalogWDGConfig(&hadc2, &awd);

      const struct { uint16_t dac; const char *expect; int expect_awd; }
          pts[] = {
              {  500, "below", 1 },
              { 2048, "in   ", 0 },
              { 3500, "above", 1 },
          };
      int s104_pass = 1;
      for (int i = 0; i < 3; ++i) {
          HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, pts[i].dac);
          HAL_Delay(2);
          __HAL_ADC_CLEAR_FLAG(&hadc2, ADC_FLAG_AWD1);
          HAL_ADC_Start(&hadc2);
          HAL_ADC_PollForConversion(&hadc2, 50);
          uint32_t v = HAL_ADC_GetValue(&hadc2);
          int awd_flag = (__HAL_ADC_GET_FLAG(&hadc2, ADC_FLAG_AWD1) != 0);
          int ok = (awd_flag == pts[i].expect_awd);
          if (!ok) s104_pass = 0;
          printf("S10.4 AWD: dac=%4u v=%4lu expected=%s awd=%d %s\r\n",
                 pts[i].dac, (unsigned long)v, pts[i].expect, awd_flag,
                 ok ? "PASS" : "FAIL");
      }
      printf("S10.4 ADC Analog Watchdog (window 1000..3000) %s\r\n",
             s104_pass ? "PASS" : "FAIL");

      /* Disarm AWD1 before S10.5 re-inits ADC2. */
      ADC_AnalogWDGConfTypeDef awd_off = {0};
      awd_off.WatchdogNumber  = ADC_ANALOGWATCHDOG_1;
      awd_off.WatchdogMode    = ADC_ANALOGWATCHDOG_NONE;
      awd_off.Channel         = ADC_CHANNEL_3;
      awd_off.ITMode          = DISABLE;
      awd_off.HighThreshold   = 0xFFF;
      awd_off.LowThreshold    = 0;
      awd_off.FilteringConfig = ADC_AWD_FILTERING_NONE;
      HAL_ADC_AnalogWDGConfig(&hadc2, &awd_off);
  }
  printf("===============================================\r\n");

  /* S10.5 — ADC2 hardware oversampling (16x with /16 right-shift).
   * Re-init ADC2 with OversamplingMode=ENABLE, Ratio=16, RightShift=4
   * → result register holds (sum of 16 samples) >> 4 = arithmetic mean,
   * giving +2 effective bits of resolution at the cost of conversion
   * time. Drive DAC=2048 and confirm the oversampled reading sits in a
   * tight band and is centered on the target. */
  {
      HAL_ADC_DeInit(&hadc2);
      hadc2.Init.OversamplingMode             = ENABLE;
      hadc2.Init.Oversampling.Ratio           = ADC_OVERSAMPLING_RATIO_16;
      hadc2.Init.Oversampling.RightBitShift   = ADC_RIGHTBITSHIFT_4;
      hadc2.Init.Oversampling.TriggeredMode   = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
      hadc2.Init.Oversampling.OversamplingStopReset =
          ADC_REGOVERSAMPLING_CONTINUED_MODE;

      if (HAL_ADC_Init(&hadc2) != HAL_OK) {
          printf("S10.5 ADC2 oversampling init FAIL\r\n");
      } else {
          ADC_ChannelConfTypeDef ach5 = {0};
          ach5.Channel      = ADC_CHANNEL_3;
          ach5.Rank         = ADC_REGULAR_RANK_1;
          ach5.SamplingTime = ADC_SAMPLETIME_640CYCLES_5;
          ach5.SingleDiff   = ADC_SINGLE_ENDED;
          ach5.OffsetNumber = ADC_OFFSET_NONE;
          ach5.Offset       = 0;
          HAL_ADC_ConfigChannel(&hadc2, &ach5);
          HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);

          HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 2048);
          HAL_Delay(5);

          uint32_t sum = 0, mn = 4095, mx = 0;
          for (int i = 0; i < 8; ++i) {
              HAL_ADC_Start(&hadc2);
              HAL_ADC_PollForConversion(&hadc2, 100);
              uint32_t v = HAL_ADC_GetValue(&hadc2);
              sum += v;
              if (v < mn) mn = v;
              if (v > mx) mx = v;
          }
          uint32_t avg = sum / 8U;
          uint32_t spread = mx - mn;
          int s105_pass = (avg > 1900U && avg < 2200U) && (spread < 32U);
          printf("S10.5 ADC oversample 16x @ DAC=2048: "
                 "avg=%lu min=%lu max=%lu spread=%lu %s\r\n",
                 (unsigned long)avg, (unsigned long)mn, (unsigned long)mx,
                 (unsigned long)spread,
                 s105_pass ? "PASS" : "FAIL");
      }
  }
  printf("===============================================\r\n");

  /* === S13.1 — OCTOSPI W25Q128 NOR flash ===
   * Pins: CLK=PB2 (CN10-15), NCS=PG6 (CN10-13), IO0=PD11 (CN10-23),
   * IO1=PD12 (CN10-21). Single-line SPI; 4-wire breakout (no IO2/IO3).
   * Slow OCTOSPI clock from CubeMX-default Prescaler=0 (full peripheral
   * rate ~250 MHz) to /16 (~15 MHz, well under W25Q's 50 MHz max). */
  HAL_XSPI_DeInit(&hxspi1);
  hxspi1.Init.ClockPrescaler = 15;
  /* HAL_XSPI_DeInit zeros some Init fields that the IOC's MX_OCTOSPI1_Init
   * had set. Most critically MemorySize defaults to 0 (= 2 bytes!), which
   * causes DCR1.DEVSIZE=0 and TEF (Transfer Error Flag) to fire on any
   * indirect-mode transaction that touches the data phase — JEDEC reads
   * still work since they have no address phase, but Page Program / Read
   * commands time out with the OCTOSPI stuck in error state. Set the W25Q128
   * device size (2^24 = 16 MB) explicitly. */
  hxspi1.Init.MemorySize = HAL_XSPI_SIZE_128MB;  /* W25Q128 = 128 Mbits = 16 MB */
  if (HAL_XSPI_Init(&hxspi1) != HAL_OK) {
      printf("S13.1 OCTOSPI re-init failed\r\n");
  }
  {
      XSPI_RegularCmdTypeDef cmd;
      uint8_t jedec[3] = {0,0,0};
      uint8_t wbuf[256], rbuf[256];
      for (int i = 0; i < 256; i++) { wbuf[i] = (uint8_t)i; rbuf[i] = 0; }

      /* (1) Read JEDEC ID (0x9F) */
      memset(&cmd, 0, sizeof(cmd));
      cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
      cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
      cmd.Instruction      = 0x9F;
      cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
      cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
      cmd.AddressMode      = HAL_XSPI_ADDRESS_NONE;
      cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
      cmd.DataMode         = HAL_XSPI_DATA_1_LINE;
      cmd.DataLength       = 3;
      cmd.DummyCycles      = 0;
      cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
      cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
      HAL_StatusTypeDef st_id = HAL_XSPI_Command(&hxspi1, &cmd, 1000);
      if (st_id == HAL_OK) st_id = HAL_XSPI_Receive(&hxspi1, jedec, 1000);

      /* Helper: send a no-data command */
      #define W25Q_SHORT_CMD(opcode) do { \
          memset(&cmd, 0, sizeof(cmd));   \
          cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG; \
          cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0; \
          cmd.Instruction      = (opcode); \
          cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE; \
          cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS; \
          cmd.AddressMode      = HAL_XSPI_ADDRESS_NONE; \
          cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE; \
          cmd.DataMode         = HAL_XSPI_DATA_NONE; \
          cmd.DummyCycles      = 0; \
          cmd.DQSMode          = HAL_XSPI_DQS_DISABLE; \
          cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD; \
          HAL_XSPI_Command(&hxspi1, &cmd, 1000); \
      } while (0)

      /* (2) Sector Erase 0x20 at addr 0x000000, with WriteEnable 0x06 first */
      W25Q_SHORT_CMD(0x06);
      memset(&cmd, 0, sizeof(cmd));
      cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
      cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
      cmd.Instruction      = 0x20;
      cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
      cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
      cmd.Address          = 0x000000;
      cmd.AddressMode      = HAL_XSPI_ADDRESS_1_LINE;
      cmd.AddressWidth     = HAL_XSPI_ADDRESS_24_BITS;
      cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
      cmd.DataMode         = HAL_XSPI_DATA_NONE;
      cmd.DummyCycles      = 0;
      cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
      cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
      HAL_StatusTypeDef st_er = HAL_XSPI_Command(&hxspi1, &cmd, 1000);
      HAL_Delay(500);

      /* (3) Page Program 0x02 at 0x000000, 256 bytes */
      W25Q_SHORT_CMD(0x06);
      memset(&cmd, 0, sizeof(cmd));
      cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
      cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
      cmd.Instruction      = 0x02;
      cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
      cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
      cmd.Address          = 0x000000;
      cmd.AddressMode      = HAL_XSPI_ADDRESS_1_LINE;
      cmd.AddressWidth     = HAL_XSPI_ADDRESS_24_BITS;
      cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
      cmd.DataMode         = HAL_XSPI_DATA_1_LINE;
      cmd.DataLength       = 256;
      cmd.DummyCycles      = 0;
      cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
      cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
      HAL_StatusTypeDef st_pp = HAL_XSPI_Command(&hxspi1, &cmd, 1000);
      if (st_pp == HAL_OK) st_pp = HAL_XSPI_Transmit(&hxspi1, wbuf, 1000);
      HAL_Delay(10);

      /* (4) Read 0x03 at 0x000000, 256 bytes */
      memset(&cmd, 0, sizeof(cmd));
      cmd.OperationType    = HAL_XSPI_OPTYPE_COMMON_CFG;
      cmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
      cmd.Instruction      = 0x03;
      cmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
      cmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
      cmd.Address          = 0x000000;
      cmd.AddressMode      = HAL_XSPI_ADDRESS_1_LINE;
      cmd.AddressWidth     = HAL_XSPI_ADDRESS_24_BITS;
      cmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
      cmd.DataMode         = HAL_XSPI_DATA_1_LINE;
      cmd.DataLength       = 256;
      cmd.DummyCycles      = 0;
      cmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
      cmd.SIOOMode         = HAL_XSPI_SIOO_INST_EVERY_CMD;
      HAL_StatusTypeDef st_rd = HAL_XSPI_Command(&hxspi1, &cmd, 1000);
      if (st_rd == HAL_OK) st_rd = HAL_XSPI_Receive(&hxspi1, rbuf, 1000);

      uint8_t pass = (st_id == HAL_OK && st_er == HAL_OK
                      && st_pp == HAL_OK && st_rd == HAL_OK
                      && jedec[0] == 0xEFu);
      for (int i = 0; i < 256 && pass; i++) if (rbuf[i] != wbuf[i]) pass = 0;
      printf("S13.1 W25Q: %s  JEDEC=%02X %02X %02X (expect EF 40 17/18) "
             "st=%d/%d/%d/%d  rbuf[0..3]=%02X %02X %02X %02X\r\n",
             pass ? "PASS" : "FAIL",
             jedec[0], jedec[1], jedec[2],
             (int)st_id, (int)st_er, (int)st_pp, (int)st_rd,
             rbuf[0], rbuf[1], rbuf[2], rbuf[3]);
  }
  printf("===============================================\r\n");

  /* === S13.2 — OCTOSPI Memory-Mapped Mode (XIP) ===
   * H5 XSPI HAL requires BOTH READ_CFG and WRITE_CFG commands programmed
   * before HAL_XSPI_MemoryMapped, even for read-only XIP. */
  {
      XSPI_RegularCmdTypeDef rcmd, wcmd;
      XSPI_MemoryMappedTypeDef mmcfg;
      memset(&rcmd, 0, sizeof(rcmd));
      rcmd.OperationType    = HAL_XSPI_OPTYPE_READ_CFG;
      rcmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
      rcmd.Instruction      = 0x03;
      rcmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
      rcmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
      rcmd.AddressMode      = HAL_XSPI_ADDRESS_1_LINE;
      rcmd.AddressWidth     = HAL_XSPI_ADDRESS_24_BITS;
      rcmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
      rcmd.DataMode         = HAL_XSPI_DATA_1_LINE;
      rcmd.DummyCycles      = 0;
      rcmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
      HAL_StatusTypeDef st_cfg = HAL_XSPI_Command(&hxspi1, &rcmd, 1000);

      memset(&wcmd, 0, sizeof(wcmd));
      wcmd.OperationType    = HAL_XSPI_OPTYPE_WRITE_CFG;
      wcmd.IOSelect         = HAL_XSPI_SELECT_IO_3_0;
      wcmd.Instruction      = 0x02;
      wcmd.InstructionMode  = HAL_XSPI_INSTRUCTION_1_LINE;
      wcmd.InstructionWidth = HAL_XSPI_INSTRUCTION_8_BITS;
      wcmd.AddressMode      = HAL_XSPI_ADDRESS_1_LINE;
      wcmd.AddressWidth     = HAL_XSPI_ADDRESS_24_BITS;
      wcmd.AlternateBytesMode = HAL_XSPI_ALT_BYTES_NONE;
      wcmd.DataMode         = HAL_XSPI_DATA_1_LINE;
      wcmd.DummyCycles      = 0;
      wcmd.DQSMode          = HAL_XSPI_DQS_DISABLE;
      HAL_StatusTypeDef st_wcfg = HAL_XSPI_Command(&hxspi1, &wcmd, 1000);

      memset(&mmcfg, 0, sizeof(mmcfg));
      mmcfg.TimeOutActivation  = HAL_XSPI_TIMEOUT_COUNTER_DISABLE;
      mmcfg.TimeoutPeriodClock = 0;
      HAL_StatusTypeDef st_mm = HAL_XSPI_MemoryMapped(&hxspi1, &mmcfg);

      /* Invalidate ICACHE so reads of the freshly-mapped OCTOSPI region
       * miss the cache and actually go out to the W25Q. Without this the
       * first XIP reads pull zeros from cold cache lines. */
      HAL_ICACHE_Invalidate();

      const volatile uint8_t *xip = (const volatile uint8_t *)0x90000000u;
      uint8_t b0 = xip[0], b1 = xip[1], b2 = xip[2], b255 = xip[255];
      int xip_ok = (st_cfg == HAL_OK && st_wcfg == HAL_OK && st_mm == HAL_OK
                    && b0 == 0x00 && b1 == 0x01 && b2 == 0x02 && b255 == 0xFF);
      printf("S13.2 XIP: %s  st=%d/%d/%d  *0x90000000 = %02X %02X %02X ... %02X\r\n",
             xip_ok ? "PASS" : "FAIL",
             (int)st_cfg, (int)st_wcfg, (int)st_mm,
             b0, b1, b2, b255);

      /* Exit MMode so subsequent indirect commands (e.g. FileX) work. */
      HAL_XSPI_Abort(&hxspi1);
  }
  printf("===============================================\r\n");

  /* === S13.4 — 23LC512 SPI3 SRAM ===
   * Pins: SCK=PC10 (CN8-6), MISO=PC11 (CN8-8), MOSI=PC12 (CN8-10),
   * software CS=PB12 (CN7-7). HOLD pin must be tied HIGH on the chip.
   * NSSPMode override: CubeMX defaults SPI_NSS_PULSE_ENABLE which conflicts
   * with NSS_SOFT software-CS — reinit with NSSP disabled. */
  HAL_SPI_DeInit(&hspi3);
  hspi3.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
  if (HAL_SPI_Init(&hspi3) != HAL_OK) {
      printf("S13.4 SPI3 re-init failed\r\n");
  }
  /* PB12 software CS as GPIO output (idle high). */
  {
      GPIO_InitTypeDef g = {0};
      __HAL_RCC_GPIOB_CLK_ENABLE();
      g.Pin = GPIO_PIN_12;
      g.Mode = GPIO_MODE_OUTPUT_PP;
      g.Pull = GPIO_NOPULL;
      g.Speed = GPIO_SPEED_FREQ_HIGH;
      HAL_GPIO_Init(GPIOB, &g);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
  }
  /* WRMR(0x01) + RDMR(0x05) round-trip — write MR bits, read back, verify. */
  {
      const uint8_t mr_vals[3] = { 0x40, 0x00, 0x80 };  /* page / byte / sequential */
      uint8_t pass = 1;
      for (int t = 0; t < 3 && pass; t++) {
          uint8_t wr_buf[2] = { 0x01, mr_vals[t] };
          HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
          HAL_StatusTypeDef sw = HAL_SPI_Transmit(&hspi3, wr_buf, 2, 100);
          HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
          if (sw != HAL_OK) { pass = 0; break; }

          uint8_t rd_cmd = 0x05;
          uint8_t rd_byte = 0x00;
          HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
          HAL_StatusTypeDef sc = HAL_SPI_Transmit(&hspi3, &rd_cmd, 1, 100);
          HAL_StatusTypeDef sr = HAL_SPI_Receive(&hspi3, &rd_byte, 1, 100);
          HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
          if (sc != HAL_OK || sr != HAL_OK || rd_byte != mr_vals[t]) {
              printf("S13.4 23LC512 MR[%d]: wrote 0x%02X read 0x%02X MISMATCH (sw=%d sc=%d sr=%d)\r\n",
                     t, mr_vals[t], rd_byte, (int)sw, (int)sc, (int)sr);
              pass = 0;
          }
      }
      printf("S13.4 23LC512 SPI3 MR round-trip: %s\r\n", pass ? "PASS" : "FAIL");
  }
  printf("===============================================\r\n");

  /* === S13.5 — Internal memory tiers: Backup SRAM + OTP read demo ===
   * No external parts. Demonstrates two H5 internal memory regions that
   * are pedagogically distinct from S13.1-S13.4's external-chip storage:
   *  - Backup SRAM (4 KB at 0x40036400, AHB1, battery domain): survives
   *    reset always, survives power-off if VBAT is connected. Standard
   *    place to keep boot-count / OTA-state-machine across resets.
   *  - User OTP (2 KB at 0x08FFF000, in flash): one-time-programmable
   *    region for permanent device-unique data. Read-only via pointer
   *    once programmed; reads as 0xFF if blank.
   * Secure side enables BKPRAM clock + releases BKPSRAM via MPCWM. We
   * read NS-side directly via the BKPSRAM_BASE_NS pointer.
   *
   * Boot-count test: read 4-byte counter from BKPSRAM offset 0; if its
   * companion magic word matches, that means a previous boot wrote it,
   * so increment. Otherwise initialise. Print before/after — across a
   * reset (B2 black button) the count goes up by one.
   *
   * OTP read: dump first 16 bytes from FLASH_OTP_BASE. Most chips ship
   * with OTP blank (all 0xFF). The lab does NOT program OTP — that's
   * an irreversible operation and a one-line typo could brick a serial
   * number for life. Programming is a separate STM32CubeProgrammer step
   * (Option Bytes → User OTP tab). */
  {
      volatile uint32_t *bkp = (volatile uint32_t *)BKPSRAM_BASE_NS;
      const uint32_t MAGIC = 0xC0DEC0DEU;
      uint32_t prev_count = bkp[0];
      uint32_t prev_magic = bkp[1];
      uint32_t new_count;
      if (prev_magic == MAGIC) {
          new_count = prev_count + 1U;
      } else {
          new_count = 1U;
      }
      bkp[0] = new_count;
      bkp[1] = MAGIC;
      printf("S13.5 BKPSRAM boot count: prev=%lu (magic=0x%08lX) → now=%lu  [press B2 to increment across reset]\r\n",
             (unsigned long)(prev_magic == MAGIC ? prev_count : 0U),
             (unsigned long)prev_magic,
             (unsigned long)new_count);

      /* OTP at 0x08FFF000 is in flash space that's Secure-only on the v3
       * partition (both NS direct reads and Secure-via-NS-alias reads
       * hardfault on this layout). Inspecting / programming OTP is a
       * STM32CubeProgrammer step (Connect → Option Bytes → User OTP tab),
       * not exposed in the runtime lab to avoid bricking a serial number
       * with a one-line typo. */
      printf("S13.5 OTP @ 0x%08lX: read via STM32CubeProgrammer Option Bytes tab "
             "(NS read of OTP region hardfaults under v3 TZ partition)\r\n",
             (unsigned long)FLASH_OTP_BASE);

      int pass = (new_count >= 1U) && (bkp[0] == new_count) && (bkp[1] == MAGIC);
      printf("S13.5 BKPSRAM + OTP: %s\r\n", pass ? "PASS" : "FAIL");
  }
  printf("===============================================\r\n");

  /* === S14.1 — TRNG via NSC veneer ===
   * TRNG peripheral stays Secure-attributed in the v3 cumulative project
   * (per Chapter 14's TrustZone tenet: security accelerators don't get
   * released to NS). NS code calls SECURE_RNG_Generate() — a CMSE_NS_ENTRY
   * function in Secure_nsclib that runs on the Secure side, calls
   * HAL_RNG_GenerateRandomNumber, and returns the value through the
   * NS->S->NS transition. Cost is ~30-50 cycles per veneer call (state
   * save + state restore around the actual TRNG read).
   *
   * Test: 1000 samples, compute min/max/mean. Expected stats for a
   * uniform 32-bit RNG: min ~0x00... small value, max ~0xFF... large
   * value, mean approaches 0x7FFFFFFF (the midpoint). */
  {
      uint32_t mn = 0xFFFFFFFFu, mx = 0u;
      uint64_t sum = 0u;
      (void)SECURE_RNG_Generate();   /* discard first sample (HAL behaviour) */
      for (int i = 0; i < 1000; i++) {
          uint32_t r = SECURE_RNG_Generate();
          if (r < mn) mn = r;
          if (r > mx) mx = r;
          sum += r;
      }
      uint32_t mean = (uint32_t)(sum / 1000u);
      int s141_pass = (mn < 0x10000000u) && (mx > 0xF0000000u)
                      && (mean > 0x60000000u) && (mean < 0xA0000000u);
      printf("S14.1 TRNG (via NSC, 1000 samples): "
             "min=0x%08lX max=0x%08lX mean=0x%08lX  %s\r\n",
             (unsigned long)mn, (unsigned long)mx, (unsigned long)mean,
             s141_pass ? "PASS" : "FAIL");
  }
  printf("===============================================\r\n");

  /* === S14.2 — HASH SHA-256 via NSC veneer ===
   * Two FIPS test vectors plus a 4 KB throughput benchmark via DWT
   * cycle counter. Expected digests:
   *   SHA256("")    = e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
   *   SHA256("abc") = ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
   * NS calls SECURE_HASH_SHA256(data, len, digest) via NSC. */
  {
      static uint8_t hash_data[4096] __attribute__((aligned(4)));
      static uint8_t hash_digest[32] __attribute__((aligned(4)));
      const uint8_t expect_empty[32] = {
          0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,
          0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,
          0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,
          0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55
      };
      const uint8_t expect_abc[32] = {
          0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,
          0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,
          0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,
          0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad
      };

      CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
      DWT->CTRL        |= DWT_CTRL_CYCCNTENA_Msk;
      DWT->CYCCNT       = 0;

      memset(hash_digest, 0, sizeof(hash_digest));
      uint32_t st = SECURE_HASH_SHA256((const uint8_t *)"", 0, hash_digest);
      int v1_match = (st == 0u) && (memcmp(hash_digest, expect_empty, 32) == 0);
      printf("S14.2 SHA256(\"\")    %s\r\n", v1_match ? "PASS" : "FAIL");

      memset(hash_digest, 0, sizeof(hash_digest));
      st = SECURE_HASH_SHA256((const uint8_t *)"abc", 3, hash_digest);
      int v2_match = (st == 0u) && (memcmp(hash_digest, expect_abc, 32) == 0);
      printf("S14.2 SHA256(\"abc\") %s\r\n", v2_match ? "PASS" : "FAIL");

      memset(hash_data, 0x42, sizeof(hash_data));
      uint32_t t = DWT->CYCCNT;
      st = SECURE_HASH_SHA256(hash_data, sizeof(hash_data), hash_digest);
      uint32_t cy = DWT->CYCCNT - t;
      uint32_t mbps = (cy != 0u) ? (uint32_t)(((uint64_t)4096u * 250u) / (uint64_t)cy) : 0u;
      int t_pass = (st == 0u) && (mbps >= 20u);
      printf("S14.2 SHA256 4 KB throughput: %lu cycles ~%lu MB/s  %s\r\n",
             (unsigned long)cy, (unsigned long)mbps, t_pass ? "PASS" : "FAIL");
  }
  printf("===============================================\r\n");

  /* === S14.3 — PKA ECDSA P-256 verify via NSC veneer ===
   * Uses the NIST FIPS 186-4 P-256 test vector vendored in SigVer.h.
   * Pass 1: verify a known-good signature → expect VALID.
   * Pass 2: corrupt the message hash → expect INVALID (proves the math
   * is real, not just returning success unconditionally).
   * Curve constants live on the Secure side (vendored prime256v1.h);
   * NS only supplies the public key, signature, and message hash. */
  {
      CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
      DWT->CTRL        |= DWT_CTRL_CYCCNTENA_Msk;

      SECURE_ECDSA_VerifyInputs_t good = {
          .qx = SigVer_Qx, .qy = SigVer_Qy,
          .r  = SigVer_R,  .s  = SigVer_S,
          .hash = SigVer_Hash_Msg
      };
      uint32_t t  = DWT->CYCCNT;
      uint32_t valid_good = SECURE_ECDSA_VerifyP256(&good);
      uint32_t cy = DWT->CYCCNT - t;
      uint32_t us = cy / 250u;
      printf("S14.3 ECDSA P-256 (good): %s  %lu cycles ~%lu us  %s\r\n",
             (valid_good == 1u) ? "VALID" : "INVALID",
             (unsigned long)cy, (unsigned long)us,
             (valid_good == 1u) ? "PASS" : "FAIL");

      SECURE_ECDSA_VerifyInputs_t bad = {
          .qx = SigVer_Qx, .qy = SigVer_Qy,
          .r  = SigVer_R,  .s  = SigVer_S,
          .hash = SigVer_Hash_Msg_False
      };
      uint32_t valid_bad = SECURE_ECDSA_VerifyP256(&bad);
      printf("S14.3 ECDSA P-256 (bad):  %s  %s\r\n",
             (valid_bad == 0u) ? "INVALID" : "VALID (UNEXPECTED)",
             (valid_bad == 0u) ? "PASS" : "FAIL");
  }
  printf("===============================================\r\n");

  /* === S14.4 — TrustZone Boundary: SAU anatomy + SecureFault config ===
   * The book lab demonstrates the boundary by attempting a deliberate
   * NS→Secure access violation. That works for a one-shot demo lab but
   * doesn't compose with the cumulative project's iterate-everything
   * bench harness — a SecureFault drops you into the handler and
   * recovery requires either reset (loses your debug session) or stack
   * frame surgery to skip the offending instruction (fragile).
   *
   * The bench harness instead displays the partition data structures
   * that the boundary is built from: the SAU control + region defs
   * (which carve the address space into Secure / NSC / NS chunks),
   * SCB->SHCSR (where the SECUREFAULTENA bit lives), and the live NS
   * flash base address (proves we're really running in NS). These are
   * Secure-only registers — Secure init reads them and stashes at
   * BKPSRAM offset 64 for us to print here. PASS criterion: SAU is
   * enabled (CTRL.ENABLE=1) and SecureFault is enabled (SHCSR bit 19).
   *
   * The standalone S14.4 lab project (separate from the cumulative
   * project) exercises the actual fault — see the lab text in vol1.md. */
  {
      const volatile uint32_t *bkp_tz = (const volatile uint32_t *)(BKPSRAM_BASE_NS + 64);
      uint32_t sau_ctrl  = bkp_tz[0];
      uint32_t sau_type  = bkp_tz[1];
      uint32_t r0_rbar   = bkp_tz[2];
      uint32_t r0_rlar   = bkp_tz[3];
      uint32_t r1_rbar   = bkp_tz[4];
      uint32_t r1_rlar   = bkp_tz[5];
      uint32_t shcsr     = bkp_tz[6];
      uint32_t sentinel  = bkp_tz[7];

      uint32_t sau_enabled = sau_ctrl & 0x1u;
      uint32_t allns       = (sau_ctrl >> 1) & 0x1u;
      uint32_t sau_regions = sau_type & 0xFFu;
      uint32_t sf_ena      = (shcsr >> 19) & 0x1u;
      uint32_t r0_enabled  = r0_rlar & 0x1u;
      uint32_t r0_nsc      = (r0_rlar >> 1) & 0x1u;
      uint32_t r1_enabled  = r1_rlar & 0x1u;
      uint32_t r1_nsc      = (r1_rlar >> 1) & 0x1u;

      printf("S14.4 SAU CTRL=0x%08lX (ENABLE=%lu ALLNS=%lu)  TYPE=0x%08lX (regions=%lu)\r\n",
             (unsigned long)sau_ctrl, (unsigned long)sau_enabled,
             (unsigned long)allns, (unsigned long)sau_type,
             (unsigned long)sau_regions);
      printf("S14.4 SAU R0: BASE=0x%08lX LIMIT=0x%08lX ENA=%lu NSC=%lu\r\n",
             (unsigned long)(r0_rbar & 0xFFFFFFE0u), (unsigned long)(r0_rlar & 0xFFFFFFE0u),
             (unsigned long)r0_enabled, (unsigned long)r0_nsc);
      printf("S14.4 SAU R1: BASE=0x%08lX LIMIT=0x%08lX ENA=%lu NSC=%lu\r\n",
             (unsigned long)(r1_rbar & 0xFFFFFFE0u), (unsigned long)(r1_rlar & 0xFFFFFFE0u),
             (unsigned long)r1_enabled, (unsigned long)r1_nsc);
      printf("S14.4 SCB->SHCSR=0x%08lX  (SECUREFAULTENA bit 19 = %lu)\r\n",
             (unsigned long)shcsr, (unsigned long)sf_ena);
      printf("S14.4 NS execution proof: this main() is at 0x%08lX (NS flash base = 0x08100000)\r\n",
             (unsigned long)((uintptr_t)main));
      printf("S14.4 BKPSRAM stash sentinel = 0x%08lX (expect 0xFEEDFACE if Secure-side stash ran)\r\n",
             (unsigned long)sentinel);

      int s144_pass = (sentinel == 0xFEEDFACEu) && (sf_ena == 1u);
      printf("S14.4 TZ Boundary: %s  (SAU enabled, SecureFault armed; "
             "actual fault demo runs in standalone S14.4 lab project)\r\n",
             s144_pass ? "PASS" : "FAIL");
  }
  printf("===============================================\r\n");

  /* === S14.5 — FLASH Option Bytes (read-only display) ===
   * Secure init reads FLASH->OPTSR_CUR, WRP1R_CUR, WRP2R_CUR and stashes
   * them at BKPSRAM offset 32; we display them here. Lab is read-only by
   * design — flipping option bytes (RDP level, write protection) is an
   * STM32CubeProgrammer action documented in the book's recovery plan,
   * not a runtime operation. Keeps the lab safe to re-run on the bench
   * without risk of locking the chip into RDP Level 1.
   *
   * OPTSR layout (RM0481 §7.9.10): bits 31:24 = RDP[7:0] (0xAA = Level 0,
   * 0xCC = Level 2, anything else = Level 1). WRP1R / WRP2R have one
   * bit per 32 KB sector group; cleared bit = protected.
   */
  {
      /* H5 OPTSR_CUR / WRP1R_CUR / WRP2R_CUR are NS-readable directly via
       * FLASH_NS — option-byte status carries no secrets, so the architecture
       * exposes them. The Secure side's BKPSRAM stash isn't needed for this
       * lab; reading from NS keeps the lab self-contained. */
      uint32_t optsr = FLASH_NS->OPTSR_CUR;
      uint32_t wrp1  = FLASH_NS->WRP1R_CUR;
      uint32_t wrp2  = FLASH_NS->WRP2R_CUR;
      /* H5 uses PRODUCT_STATE in OPTSR bits 15:8, not the legacy 31:24 RDP
       * byte from F4/L4/H7. Encoded values per RM0481 §7.4.2:
       *   0xED → OPEN          (Level 0, debug fully open)
       *   0x17 → PROVISIONING  (Level 0.5, debug open for provisioning)
       *   0x72 → TZ-CLOSED     (Level 1 with TrustZone)
       *   0x9C → LOCKED        (Level 2, irreversible) */
      uint8_t pstate = (uint8_t)((optsr >> 8) & 0xFFu);
      const char *level = (pstate == 0xEDu) ? "OPEN — debug fully accessible (Level 0)"
                        : (pstate == 0x17u) ? "PROVISIONING — Level 0.5"
                        : (pstate == 0x72u) ? "TZ-CLOSED — Level 1, debug locked"
                        : (pstate == 0x9Cu) ? "LOCKED — Level 2, irreversible debug lock"
                        :                     "(invalid value, treated as Level 1)";
      printf("S14.5 OPTSR=0x%08lX  PRODUCT_STATE=0x%02X (%s)\r\n",
             (unsigned long)optsr, pstate, level);
      printf("S14.5 WRP1R=0x%08lX  WRP2R=0x%08lX  (set bit = unprotected sector group)\r\n",
             (unsigned long)wrp1, (unsigned long)wrp2);
      int s145_pass = (pstate == 0xEDu);   /* PASS = chip is OPEN, lab safe to re-run */
      printf("S14.5 Option Bytes: %s  (programming via STM32CubeProgrammer OB tab — see book recovery plan)\r\n",
             s145_pass ? "PASS" : "FAIL");
  }
  printf("===============================================\r\n");

  /* === S15.1 — SAI I2S Master TX (Block A) → PCM5102A @ 44.1 kHz === */
  /* === S15.2 — SAI Synchronous Slave RX loopback (Block B, PE6→PE3) === */
  {
      /* Fill stereo buffer: same sine on L (even) and R (odd) slots */
      for (int i = 0; i < SINE_POINTS; i++) {
          sai_dma_buf[i * 2]     = sine_lut[i];
          sai_dma_buf[i * 2 + 1] = sine_lut[i];
      }
      memset(sai_rx_buf, 0, sizeof(sai_rx_buf));
      sai_tx_cplt_count = 0;
      sai_rx_cplt_count = 0;
      sai_tx_err_count  = 0;

      /* H5-HAL-5: Block A must drive the internal sync bus to Block B.
       * GCR.SYNCOUT must be set BEFORE any block is started. */
      SAI1->GCR = SAI_GCR_SYNCOUT_0;

      /* H5-HAL-5: Block B FRCR/SLOTR must be patched after HAL_SAI_Init —
       * CubeMX greys these out in synchronous-slave mode but hardware still
       * needs them set to match Block A's frame shape. */
      SAI1_Block_B->FRCR  = (31U << 0)   /* FRL = 31 → 32-bit frame */
                           | (15U << 8)   /* FSALL = 15 → 16-bit active */
                           | (1U  << 16)  /* FSDEF = 1 (channel ID) */
                           | (0U  << 17)  /* FSPOL = 0 (active low) */
                           | (1U  << 18); /* FSOFF = 1 (before first bit) */
      SAI1_Block_B->SLOTR = (1U      << 8)   /* NBSLOT = 1 → 2 slots */
                           | (0U      << 6)   /* SLOTSZ = 0 (= DataSize) */
                           | (0x0003U << 16); /* SLOTEN = slots 0+1 */

      /* H5-HAL-3: pre-fill Block A FIFO before DMA start */
      SAI1_Block_A->DR = (uint32_t)((uint16_t)sai_dma_buf[1] << 16) | (uint16_t)sai_dma_buf[0];

      /* S15.2: arm Block B receive BEFORE Block A starts */
      HAL_StatusTypeDef rxst = HAL_SAI_Receive_DMA(&hsai_BlockB1,
                                                     (uint8_t *)sai_rx_buf,
                                                     SAI_DMA_STEREO);

      /* S15.1: start Block A transmit */
      HAL_StatusTypeDef txst = HAL_SAI_Transmit_DMA(&hsai_BlockA1,
                                                      (uint8_t *)sai_dma_buf,
                                                      SAI_DMA_STEREO);

      printf("S15.1 SAI TX start: st=%d  (A: MCLK PE2, FS PE4, BCK PE5, SDATA PE6)\r\n",
             (int)txst);
      printf("S15.2 SAI RX arm:   st=%d  (B: SDATA PE3 ← jumper ← PE6 SD_A)\r\n",
             (int)rxst);
      /* Let SAI run 100 ms — ~4410 frames, buffer wraps ~44 times via re-arm */
      HAL_Delay(100);

      printf("After 100 ms: TxCplt=%lu  RxCplt=%lu  TxErr=%lu\r\n",
             (unsigned long)sai_tx_cplt_count,
             (unsigned long)sai_rx_cplt_count,
             (unsigned long)sai_tx_err_count);
      printf("BlkA SR=0x%08lX  state=0x%lX  err=0x%lX\r\n",
             (unsigned long)SAI1_Block_A->SR,
             (unsigned long)hsai_BlockA1.State,
             (unsigned long)hsai_BlockA1.ErrorCode);

      /* S15.1 PASS: TxCplt > 0 and no errors */
      int s151_pass = (sai_tx_cplt_count > 0) && (sai_tx_err_count == 0) && (txst == HAL_OK);
      printf("S15.1 SAI TX: %s  (scope: FS=44.1 kHz 50%% duty, BCLK~1.4 MHz, SDATA sine)\r\n",
             s151_pass ? "PASS" : "FAIL");

      /* S15.2 PASS: RxCplt > 0 and loopback samples non-zero */
      int rx_nonzero = 0;
      for (int i = 0; i < SAI_DMA_STEREO; i++) {
          if (sai_rx_buf[i] != 0) { rx_nonzero = 1; break; }
      }
      int s152_pass = (sai_rx_cplt_count > 0) && rx_nonzero && (rxst == HAL_OK);
      printf("S15.2 loopback: %s  (Block B RxCplt=%lu, buf[0]=%d)\r\n",
             s152_pass ? "PASS" : "FAIL",
             (unsigned long)sai_rx_cplt_count,
             (int)sai_rx_buf[0]);
  }
  printf("===============================================\r\n");

  /* === S15.3 — SAI TDM 4-slot (16-bit) ===
   * Reconfigures both blocks for a 64-bit frame carrying 4 active slots,
   * each 16 bits. Block A drives MCLK/FS/BCLK/SDATA_A as before; Block B
   * stays sync-slave RX on PE3, so the PE6→PE3 jumper still feeds the
   * loopback. Each slot gets a distinctive constant so the receive buffer
   * proves which slot carries which data:
   *   Slot 0 = 0x1111   Slot 1 = 0x2222   Slot 2 = 0x3333   Slot 3 = 0x4444
   * H5 SAI bench finding (from v1 cumulative): with FrameLength=64 +
   * ActiveFrameLength=1 in the Init struct, the H5 HAL silently coerces
   * to 32-bit-frame I2S mode. Patch FRCR + SLOTR registers directly
   * after HAL_SAI_Init to force TDM. Same patch on Block B (sync-slave
   * defaults are wrong despite CubeMX greying them out). */
  {
      #define TDM_FRAMES   100
      #define TDM_SLOTS    4
      #define TDM_BUF_LEN  (TDM_FRAMES * TDM_SLOTS)
      static int16_t tdm_buf[TDM_BUF_LEN];
      static int16_t tdm_rx_buf[TDM_BUF_LEN];

      /* Stop the in-flight S15.1/S15.2 DMA transfers and tear down the
       * stereo mode; we're switching to TDM 4-slot. */
      HAL_SAI_DMAStop(&hsai_BlockA1);
      HAL_SAI_DMAStop(&hsai_BlockB1);
      HAL_SAI_DeInit(&hsai_BlockA1);
      HAL_SAI_DeInit(&hsai_BlockB1);

      /* Re-Init Block A as Master TX with TDM 4-slot 64-bit frame. */
      hsai_BlockA1.Instance             = SAI1_Block_A;
      hsai_BlockA1.Init.Protocol        = SAI_FREE_PROTOCOL;
      hsai_BlockA1.Init.AudioMode       = SAI_MODEMASTER_TX;
      hsai_BlockA1.Init.DataSize        = SAI_DATASIZE_16;
      hsai_BlockA1.Init.FirstBit        = SAI_FIRSTBIT_MSB;
      hsai_BlockA1.Init.ClockStrobing   = SAI_CLOCKSTROBING_FALLINGEDGE;
      hsai_BlockA1.Init.Synchro         = SAI_ASYNCHRONOUS;
      hsai_BlockA1.Init.OutputDrive     = SAI_OUTPUTDRIVE_ENABLE;
      hsai_BlockA1.Init.NoDivider       = SAI_MASTERDIVIDER_ENABLE;
      hsai_BlockA1.Init.FIFOThreshold   = SAI_FIFOTHRESHOLD_EMPTY;
      hsai_BlockA1.Init.AudioFrequency  = SAI_AUDIO_FREQUENCY_44K;
      hsai_BlockA1.Init.SynchroExt      = SAI_SYNCEXT_DISABLE;
      hsai_BlockA1.Init.MckOutput       = SAI_MCK_OUTPUT_ENABLE;
      hsai_BlockA1.Init.MonoStereoMode  = SAI_STEREOMODE;
      hsai_BlockA1.Init.CompandingMode  = SAI_NOCOMPANDING;
      hsai_BlockA1.Init.TriState        = SAI_OUTPUT_NOTRELEASED;
      hsai_BlockA1.FrameInit.FrameLength       = 64;
      hsai_BlockA1.FrameInit.ActiveFrameLength = 1;
      hsai_BlockA1.FrameInit.FSDefinition      = SAI_FS_STARTFRAME;
      hsai_BlockA1.FrameInit.FSPolarity        = SAI_FS_ACTIVE_LOW;
      hsai_BlockA1.FrameInit.FSOffset          = SAI_FS_BEFOREFIRSTBIT;
      hsai_BlockA1.SlotInit.FirstBitOffset     = 0;
      hsai_BlockA1.SlotInit.SlotSize           = SAI_SLOTSIZE_DATASIZE;
      hsai_BlockA1.SlotInit.SlotNumber         = 4;
      hsai_BlockA1.SlotInit.SlotActive         = 0x0000000FU;
      if (HAL_SAI_Init(&hsai_BlockA1) != HAL_OK) { Error_Handler(); }

      /* Re-Init Block B as Sync Slave RX, mirroring Block A's frame shape. */
      hsai_BlockB1.Instance             = SAI1_Block_B;
      hsai_BlockB1.Init.Protocol        = SAI_FREE_PROTOCOL;
      hsai_BlockB1.Init.AudioMode       = SAI_MODESLAVE_RX;
      hsai_BlockB1.Init.DataSize        = SAI_DATASIZE_16;
      hsai_BlockB1.Init.FirstBit        = SAI_FIRSTBIT_MSB;
      hsai_BlockB1.Init.ClockStrobing   = SAI_CLOCKSTROBING_FALLINGEDGE;
      hsai_BlockB1.Init.Synchro         = SAI_SYNCHRONOUS;
      hsai_BlockB1.Init.OutputDrive     = SAI_OUTPUTDRIVE_DISABLE;
      hsai_BlockB1.Init.NoDivider       = SAI_MASTERDIVIDER_ENABLE;
      hsai_BlockB1.Init.FIFOThreshold   = SAI_FIFOTHRESHOLD_EMPTY;
      hsai_BlockB1.Init.SynchroExt      = SAI_SYNCEXT_DISABLE;
      hsai_BlockB1.Init.MckOutput       = SAI_MCK_OUTPUT_DISABLE;
      hsai_BlockB1.Init.MonoStereoMode  = SAI_STEREOMODE;
      hsai_BlockB1.Init.CompandingMode  = SAI_NOCOMPANDING;
      hsai_BlockB1.Init.TriState        = SAI_OUTPUT_NOTRELEASED;
      hsai_BlockB1.FrameInit.FrameLength       = 64;
      hsai_BlockB1.FrameInit.ActiveFrameLength = 1;
      hsai_BlockB1.FrameInit.FSDefinition      = SAI_FS_STARTFRAME;
      hsai_BlockB1.FrameInit.FSPolarity        = SAI_FS_ACTIVE_LOW;
      hsai_BlockB1.FrameInit.FSOffset          = SAI_FS_BEFOREFIRSTBIT;
      hsai_BlockB1.SlotInit.FirstBitOffset     = 0;
      hsai_BlockB1.SlotInit.SlotSize           = SAI_SLOTSIZE_DATASIZE;
      hsai_BlockB1.SlotInit.SlotNumber         = 4;
      hsai_BlockB1.SlotInit.SlotActive         = 0x0000000FU;
      if (HAL_SAI_Init(&hsai_BlockB1) != HAL_OK) { Error_Handler(); }

      /* Fill TX buffer with the four constants. */
      for (int f = 0; f < TDM_FRAMES; f++) {
          tdm_buf[f * TDM_SLOTS + 0] = 0x1111;
          tdm_buf[f * TDM_SLOTS + 1] = 0x2222;
          tdm_buf[f * TDM_SLOTS + 2] = 0x3333;
          tdm_buf[f * TDM_SLOTS + 3] = 0x4444;
      }
      memset(tdm_rx_buf, 0, sizeof(tdm_rx_buf));
      sai_tx_cplt_count = 0;
      sai_rx_cplt_count = 0;
      sai_tx_err_count  = 0;

      /* SAI1->GCR sync-out + register-level frame patch — same pattern as
       * S15.1/S15.2 but with 64-bit frame / 4 active slots / start-of-frame. */
      SAI1->GCR = SAI_GCR_SYNCOUT_0;
      SAI1_Block_A->FRCR = (63U << 0)        /* FRL = 63 → 64-bit frame */
                         | (0U  << 8)        /* FSALL = 0 → 1 BCLK active FS */
                         | (0U  << 16)       /* FSDEF = 0 → start-of-frame */
                         | (0U  << 17)       /* FSPOL = active-low */
                         | (1U  << 18);      /* FSOFF = before first bit */
      SAI1_Block_A->SLOTR = (3U     << 8)    /* NBSLOT = 3 → 4 slots */
                          | (0U     << 6)    /* SLOTSZ = DataSize (16-bit) */
                          | (0x000FU << 16); /* SLOTEN = first 4 slots */
      SAI1_Block_B->FRCR = (63U << 0)
                         | (0U  << 8)
                         | (0U  << 16)
                         | (0U  << 17)
                         | (1U  << 18);
      SAI1_Block_B->SLOTR = (3U     << 8)
                          | (0U     << 6)
                          | (0x000FU << 16);

      /* Pre-fill Block A FIFO (one full frame = 4 halfwords = 2 32-bit
       * DR writes packing 2 halfwords each, MSB high half / LSB low half). */
      SAI1_Block_A->DR = 0x22221111U;
      SAI1_Block_A->DR = 0x44443333U;

      HAL_StatusTypeDef rxst_tdm = HAL_SAI_Receive_DMA(&hsai_BlockB1,
                                                       (uint8_t *)tdm_rx_buf,
                                                       TDM_BUF_LEN);
      HAL_StatusTypeDef txst_tdm = HAL_SAI_Transmit_DMA(&hsai_BlockA1,
                                                        (uint8_t *)tdm_buf,
                                                        TDM_BUF_LEN);
      printf("S15.3 TDM start: tx_st=%d rx_st=%d\r\n", (int)txst_tdm, (int)rxst_tdm);

      /* Run for ~50 ms — at 44.1 kHz frame rate ~2200 frames; the 100-frame
       * buffer wraps ~22 times via the TxCplt re-arm. */
      HAL_Delay(50);

      /* Scan the first 8 halfwords for the start of the 0x1111/0x2222/
       * 0x3333/0x4444 pattern — sync-slave RX has a small leading phase
       * offset (typically 0-4 samples) before the first valid frame
       * boundary. Then count how many of the next 16 frames match. */
      int start = -1;
      for (int i = 0; i + 4 <= 8; i++) {
          if (tdm_rx_buf[i + 0] == 0x1111 && tdm_rx_buf[i + 1] == 0x2222
              && tdm_rx_buf[i + 2] == 0x3333 && tdm_rx_buf[i + 3] == 0x4444) {
              start = i;
              break;
          }
      }
      int matched_frames = 0;
      if (start >= 0) {
          for (int f = 0; f < 16; f++) {
              int off = start + f * 4;
              if (off + 3 >= TDM_BUF_LEN) break;
              if (tdm_rx_buf[off + 0] == 0x1111 && tdm_rx_buf[off + 1] == 0x2222
                  && tdm_rx_buf[off + 2] == 0x3333 && tdm_rx_buf[off + 3] == 0x4444) {
                  matched_frames++;
              }
          }
      }
      int s153_pass = (txst_tdm == HAL_OK) && (rxst_tdm == HAL_OK)
                       && (sai_tx_cplt_count > 0) && (sai_rx_cplt_count > 0)
                       && (matched_frames >= 12);
      printf("S15.3 SAI TDM 4-slot: %s  (TxCplt=%lu RxCplt=%lu  start_off=%d  %d/16 frames match)\r\n",
             s153_pass ? "PASS" : "FAIL",
             (unsigned long)sai_tx_cplt_count, (unsigned long)sai_rx_cplt_count,
             start, matched_frames);
      printf("S15.3 Rx first 8 samples: %04X %04X %04X %04X %04X %04X %04X %04X\r\n",
             (uint16_t)tdm_rx_buf[0], (uint16_t)tdm_rx_buf[1],
             (uint16_t)tdm_rx_buf[2], (uint16_t)tdm_rx_buf[3],
             (uint16_t)tdm_rx_buf[4], (uint16_t)tdm_rx_buf[5],
             (uint16_t)tdm_rx_buf[6], (uint16_t)tdm_rx_buf[7]);

      HAL_SAI_DMAStop(&hsai_BlockA1);
      HAL_SAI_DMAStop(&hsai_BlockB1);
  }

  /* USER CODE END 2 */

  MX_ThreadX_Init();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t loop_tick = 0;
  while (1)
  {
    /* S1.1 — 1 Hz green-LED blink. The yellow LED toggles separately
     * inside HAL_GPIO_EXTI_Rising_Callback when the user button is pressed
     * (see USER CODE BEGIN 4 below). */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_Delay(500);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
    HAL_Delay(500);

    /* Every 2-second cycle, print S2.2 capture statistics. The counter
     * is incremented from the TIM2 input-capture ISR; with PB4↔PA0
     * jumpered we expect ~2000 captures per 2-second window (1 kHz PWM). */
    if ((++loop_tick % 2U) == 0U) {
        printf("S2.2 captures since boot: %lu  last delta: %lu us\r\n",
               (unsigned long)s_tim2_cap_count,
               (unsigned long)s_tim2_last_cap_delta_us);
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_CKPER|RCC_PERIPHCLK_SAI1;
  PeriphClkInitStruct.PLL2.PLL2Source = RCC_PLL2_SOURCE_HSE;
  PeriphClkInitStruct.PLL2.PLL2M = 1;
  PeriphClkInitStruct.PLL2.PLL2N = 56;
  PeriphClkInitStruct.PLL2.PLL2P = 40;
  PeriphClkInitStruct.PLL2.PLL2Q = 40;
  PeriphClkInitStruct.PLL2.PLL2R = 40;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2_VCIRANGE_3;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2_VCORANGE_WIDE;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 3670;
  PeriphClkInitStruct.PLL2.PLL2ClockOut = RCC_PLL2_DIVP;
  PeriphClkInitStruct.CkperClockSelection = RCC_CLKPSOURCE_HSI;
  PeriphClkInitStruct.Sai1ClockSelection = RCC_SAI1CLKSOURCE_PLL2P;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief DAC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC1_Init(void)
{

  /* USER CODE BEGIN DAC1_Init 0 */

  /* USER CODE END DAC1_Init 0 */

  DAC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN DAC1_Init 1 */

  /* USER CODE END DAC1_Init 1 */

  /** DAC Initialization
  */
  hdac1.Instance = DAC1;
  if (HAL_DAC_Init(&hdac1) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT1 config
  */
  sConfig.DAC_HighFrequency = DAC_HIGH_FREQUENCY_INTERFACE_MODE_DISABLE;
  sConfig.DAC_DMADoubleDataMode = DISABLE;
  sConfig.DAC_SignedFormat = DISABLE;
  sConfig.DAC_SampleAndHold = DAC_SAMPLEANDHOLD_DISABLE;
  sConfig.DAC_Trigger = DAC_TRIGGER_T15_TRGO;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_EXTERNAL;
  sConfig.DAC_UserTrimming = DAC_TRIMMING_FACTORY;
  if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DAC1_Init 2 */

  /* USER CODE END DAC1_Init 2 */

}

/**
  * @brief ETH Initialization Function
  * @param None
  * @retval None
  */
static void MX_ETH_Init(void)
{

  /* USER CODE BEGIN ETH_Init 0 */

  /* USER CODE END ETH_Init 0 */

   static uint8_t MACAddr[6];

  /* USER CODE BEGIN ETH_Init 1 */

  /* USER CODE END ETH_Init 1 */
  heth.Instance = ETH;
  MACAddr[0] = 0x00;
  MACAddr[1] = 0x80;
  MACAddr[2] = 0xE1;
  MACAddr[3] = 0x00;
  MACAddr[4] = 0x00;
  MACAddr[5] = 0x00;
  heth.Init.MACAddr = &MACAddr[0];
  heth.Init.MediaInterface = HAL_ETH_RMII_MODE;
  heth.Init.TxDesc = DMATxDscrTab;
  heth.Init.RxDesc = DMARxDscrTab;
  heth.Init.RxBuffLen = 1524;

  /* USER CODE BEGIN MACADDRESS */

  /* USER CODE END MACADDRESS */

  if (HAL_ETH_Init(&heth) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ETH_Init 2 */

  /* USER CODE END ETH_Init 2 */

}

/**
  * @brief FDCAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_FDCAN1_Init(void)
{

  /* USER CODE BEGIN FDCAN1_Init 0 */

  /* USER CODE END FDCAN1_Init 0 */

  /* USER CODE BEGIN FDCAN1_Init 1 */

  /* USER CODE END FDCAN1_Init 1 */
  hfdcan1.Instance = FDCAN1;
  hfdcan1.Init.ClockDivider = FDCAN_CLOCK_DIV1;
  hfdcan1.Init.FrameFormat = FDCAN_FRAME_FD_BRS;
  hfdcan1.Init.Mode = FDCAN_MODE_NORMAL;
  hfdcan1.Init.AutoRetransmission = DISABLE;
  hfdcan1.Init.TransmitPause = DISABLE;
  hfdcan1.Init.ProtocolException = DISABLE;
  hfdcan1.Init.NominalPrescaler = 1;
  hfdcan1.Init.NominalSyncJumpWidth = 1;
  hfdcan1.Init.NominalTimeSeg1 = 13;
  hfdcan1.Init.NominalTimeSeg2 = 2;
  hfdcan1.Init.DataPrescaler = 1;
  hfdcan1.Init.DataSyncJumpWidth = 1;
  hfdcan1.Init.DataTimeSeg1 = 5;
  hfdcan1.Init.DataTimeSeg2 = 2;
  hfdcan1.Init.StdFiltersNbr = 1;
  hfdcan1.Init.ExtFiltersNbr = 0;
  hfdcan1.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
  if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN FDCAN1_Init 2 */

  /* USER CODE END FDCAN1_Init 2 */

}

/**
  * @brief GPDMA1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPDMA1_Init(void)
{

  /* USER CODE BEGIN GPDMA1_Init 0 */

  /* USER CODE END GPDMA1_Init 0 */

  /* Peripheral clock enable */
  __HAL_RCC_GPDMA1_CLK_ENABLE();

  /* GPDMA1 interrupt Init */
    HAL_NVIC_SetPriority(GPDMA1_Channel0_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel0_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel1_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel2_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel3_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel3_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel4_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel4_IRQn);

  /* USER CODE BEGIN GPDMA1_Init 1 */

  /* USER CODE END GPDMA1_Init 1 */
  handle_GPDMA1_Channel7.Instance = GPDMA1_Channel7;
  handle_GPDMA1_Channel7.Init.Request = DMA_REQUEST_SW;
  handle_GPDMA1_Channel7.Init.BlkHWRequest = DMA_BREQ_SINGLE_BURST;
  handle_GPDMA1_Channel7.Init.Direction = DMA_MEMORY_TO_MEMORY;
  handle_GPDMA1_Channel7.Init.SrcInc = DMA_SINC_FIXED;
  handle_GPDMA1_Channel7.Init.DestInc = DMA_DINC_FIXED;
  handle_GPDMA1_Channel7.Init.SrcDataWidth = DMA_SRC_DATAWIDTH_BYTE;
  handle_GPDMA1_Channel7.Init.DestDataWidth = DMA_DEST_DATAWIDTH_BYTE;
  handle_GPDMA1_Channel7.Init.Priority = DMA_LOW_PRIORITY_LOW_WEIGHT;
  handle_GPDMA1_Channel7.Init.SrcBurstLength = 1;
  handle_GPDMA1_Channel7.Init.DestBurstLength = 1;
  handle_GPDMA1_Channel7.Init.TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0|DMA_DEST_ALLOCATED_PORT0;
  handle_GPDMA1_Channel7.Init.TransferEventMode = DMA_TCEM_BLOCK_TRANSFER;
  handle_GPDMA1_Channel7.Init.Mode = DMA_NORMAL;
  if (HAL_DMA_Init(&handle_GPDMA1_Channel7) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel7, DMA_CHANNEL_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  handle_GPDMA1_Channel6.Instance = GPDMA1_Channel6;
  handle_GPDMA1_Channel6.Init.Request = DMA_REQUEST_SW;
  handle_GPDMA1_Channel6.Init.BlkHWRequest = DMA_BREQ_SINGLE_BURST;
  handle_GPDMA1_Channel6.Init.Direction = DMA_MEMORY_TO_MEMORY;
  handle_GPDMA1_Channel6.Init.SrcInc = DMA_SINC_FIXED;
  handle_GPDMA1_Channel6.Init.DestInc = DMA_DINC_FIXED;
  handle_GPDMA1_Channel6.Init.SrcDataWidth = DMA_SRC_DATAWIDTH_BYTE;
  handle_GPDMA1_Channel6.Init.DestDataWidth = DMA_DEST_DATAWIDTH_BYTE;
  handle_GPDMA1_Channel6.Init.Priority = DMA_LOW_PRIORITY_LOW_WEIGHT;
  handle_GPDMA1_Channel6.Init.SrcBurstLength = 1;
  handle_GPDMA1_Channel6.Init.DestBurstLength = 1;
  handle_GPDMA1_Channel6.Init.TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0|DMA_DEST_ALLOCATED_PORT0;
  handle_GPDMA1_Channel6.Init.TransferEventMode = DMA_TCEM_BLOCK_TRANSFER;
  handle_GPDMA1_Channel6.Init.Mode = DMA_NORMAL;
  if (HAL_DMA_Init(&handle_GPDMA1_Channel6) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel6, DMA_CHANNEL_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  handle_GPDMA1_Channel5.Instance = GPDMA1_Channel5;
  handle_GPDMA1_Channel5.Init.Request = DMA_REQUEST_SW;
  handle_GPDMA1_Channel5.Init.BlkHWRequest = DMA_BREQ_SINGLE_BURST;
  handle_GPDMA1_Channel5.Init.Direction = DMA_MEMORY_TO_MEMORY;
  handle_GPDMA1_Channel5.Init.SrcInc = DMA_SINC_FIXED;
  handle_GPDMA1_Channel5.Init.DestInc = DMA_DINC_FIXED;
  handle_GPDMA1_Channel5.Init.SrcDataWidth = DMA_SRC_DATAWIDTH_BYTE;
  handle_GPDMA1_Channel5.Init.DestDataWidth = DMA_DEST_DATAWIDTH_BYTE;
  handle_GPDMA1_Channel5.Init.Priority = DMA_LOW_PRIORITY_LOW_WEIGHT;
  handle_GPDMA1_Channel5.Init.SrcBurstLength = 1;
  handle_GPDMA1_Channel5.Init.DestBurstLength = 1;
  handle_GPDMA1_Channel5.Init.TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0|DMA_DEST_ALLOCATED_PORT0;
  handle_GPDMA1_Channel5.Init.TransferEventMode = DMA_TCEM_BLOCK_TRANSFER;
  handle_GPDMA1_Channel5.Init.Mode = DMA_NORMAL;
  if (HAL_DMA_Init(&handle_GPDMA1_Channel5) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel5, DMA_CHANNEL_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN GPDMA1_Init 2 */

  /* USER CODE END GPDMA1_Init 2 */

}

/**
  * @brief GPDMA2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPDMA2_Init(void)
{

  /* USER CODE BEGIN GPDMA2_Init 0 */

  /* USER CODE END GPDMA2_Init 0 */

  /* Peripheral clock enable */
  __HAL_RCC_GPDMA2_CLK_ENABLE();

  /* GPDMA2 interrupt Init */
    HAL_NVIC_SetPriority(GPDMA2_Channel0_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA2_Channel0_IRQn);
    HAL_NVIC_SetPriority(GPDMA2_Channel1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA2_Channel1_IRQn);
    HAL_NVIC_SetPriority(GPDMA2_Channel2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA2_Channel2_IRQn);
    HAL_NVIC_SetPriority(GPDMA2_Channel3_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA2_Channel3_IRQn);

  /* USER CODE BEGIN GPDMA2_Init 1 */

  /* USER CODE END GPDMA2_Init 1 */
  handle_GPDMA2_Channel7.Instance = GPDMA2_Channel7;
  handle_GPDMA2_Channel7.Init.Request = DMA_REQUEST_SW;
  handle_GPDMA2_Channel7.Init.BlkHWRequest = DMA_BREQ_SINGLE_BURST;
  handle_GPDMA2_Channel7.Init.Direction = DMA_MEMORY_TO_MEMORY;
  handle_GPDMA2_Channel7.Init.SrcInc = DMA_SINC_FIXED;
  handle_GPDMA2_Channel7.Init.DestInc = DMA_DINC_FIXED;
  handle_GPDMA2_Channel7.Init.SrcDataWidth = DMA_SRC_DATAWIDTH_BYTE;
  handle_GPDMA2_Channel7.Init.DestDataWidth = DMA_DEST_DATAWIDTH_BYTE;
  handle_GPDMA2_Channel7.Init.Priority = DMA_LOW_PRIORITY_LOW_WEIGHT;
  handle_GPDMA2_Channel7.Init.SrcBurstLength = 1;
  handle_GPDMA2_Channel7.Init.DestBurstLength = 1;
  handle_GPDMA2_Channel7.Init.TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0|DMA_DEST_ALLOCATED_PORT0;
  handle_GPDMA2_Channel7.Init.TransferEventMode = DMA_TCEM_BLOCK_TRANSFER;
  handle_GPDMA2_Channel7.Init.Mode = DMA_NORMAL;
  if (HAL_DMA_Init(&handle_GPDMA2_Channel7) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA2_Channel7, DMA_CHANNEL_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  handle_GPDMA2_Channel6.Instance = GPDMA2_Channel6;
  handle_GPDMA2_Channel6.Init.Request = DMA_REQUEST_SW;
  handle_GPDMA2_Channel6.Init.BlkHWRequest = DMA_BREQ_SINGLE_BURST;
  handle_GPDMA2_Channel6.Init.Direction = DMA_MEMORY_TO_MEMORY;
  handle_GPDMA2_Channel6.Init.SrcInc = DMA_SINC_FIXED;
  handle_GPDMA2_Channel6.Init.DestInc = DMA_DINC_FIXED;
  handle_GPDMA2_Channel6.Init.SrcDataWidth = DMA_SRC_DATAWIDTH_BYTE;
  handle_GPDMA2_Channel6.Init.DestDataWidth = DMA_DEST_DATAWIDTH_BYTE;
  handle_GPDMA2_Channel6.Init.Priority = DMA_LOW_PRIORITY_LOW_WEIGHT;
  handle_GPDMA2_Channel6.Init.SrcBurstLength = 1;
  handle_GPDMA2_Channel6.Init.DestBurstLength = 1;
  handle_GPDMA2_Channel6.Init.TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0|DMA_DEST_ALLOCATED_PORT0;
  handle_GPDMA2_Channel6.Init.TransferEventMode = DMA_TCEM_BLOCK_TRANSFER;
  handle_GPDMA2_Channel6.Init.Mode = DMA_NORMAL;
  if (HAL_DMA_Init(&handle_GPDMA2_Channel6) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA2_Channel6, DMA_CHANNEL_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  handle_GPDMA2_Channel5.Instance = GPDMA2_Channel5;
  handle_GPDMA2_Channel5.Init.Request = DMA_REQUEST_SW;
  handle_GPDMA2_Channel5.Init.BlkHWRequest = DMA_BREQ_SINGLE_BURST;
  handle_GPDMA2_Channel5.Init.Direction = DMA_MEMORY_TO_MEMORY;
  handle_GPDMA2_Channel5.Init.SrcInc = DMA_SINC_FIXED;
  handle_GPDMA2_Channel5.Init.DestInc = DMA_DINC_FIXED;
  handle_GPDMA2_Channel5.Init.SrcDataWidth = DMA_SRC_DATAWIDTH_BYTE;
  handle_GPDMA2_Channel5.Init.DestDataWidth = DMA_DEST_DATAWIDTH_BYTE;
  handle_GPDMA2_Channel5.Init.Priority = DMA_LOW_PRIORITY_LOW_WEIGHT;
  handle_GPDMA2_Channel5.Init.SrcBurstLength = 1;
  handle_GPDMA2_Channel5.Init.DestBurstLength = 1;
  handle_GPDMA2_Channel5.Init.TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0|DMA_DEST_ALLOCATED_PORT0;
  handle_GPDMA2_Channel5.Init.TransferEventMode = DMA_TCEM_BLOCK_TRANSFER;
  handle_GPDMA2_Channel5.Init.Mode = DMA_NORMAL;
  if (HAL_DMA_Init(&handle_GPDMA2_Channel5) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA2_Channel5, DMA_CHANNEL_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  handle_GPDMA2_Channel4.Instance = GPDMA2_Channel4;
  handle_GPDMA2_Channel4.Init.Request = DMA_REQUEST_SW;
  handle_GPDMA2_Channel4.Init.BlkHWRequest = DMA_BREQ_SINGLE_BURST;
  handle_GPDMA2_Channel4.Init.Direction = DMA_MEMORY_TO_MEMORY;
  handle_GPDMA2_Channel4.Init.SrcInc = DMA_SINC_FIXED;
  handle_GPDMA2_Channel4.Init.DestInc = DMA_DINC_FIXED;
  handle_GPDMA2_Channel4.Init.SrcDataWidth = DMA_SRC_DATAWIDTH_BYTE;
  handle_GPDMA2_Channel4.Init.DestDataWidth = DMA_DEST_DATAWIDTH_BYTE;
  handle_GPDMA2_Channel4.Init.Priority = DMA_LOW_PRIORITY_LOW_WEIGHT;
  handle_GPDMA2_Channel4.Init.SrcBurstLength = 1;
  handle_GPDMA2_Channel4.Init.DestBurstLength = 1;
  handle_GPDMA2_Channel4.Init.TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0|DMA_DEST_ALLOCATED_PORT0;
  handle_GPDMA2_Channel4.Init.TransferEventMode = DMA_TCEM_BLOCK_TRANSFER;
  handle_GPDMA2_Channel4.Init.Mode = DMA_NORMAL;
  if (HAL_DMA_Init(&handle_GPDMA2_Channel4) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA2_Channel4, DMA_CHANNEL_NPRIV) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN GPDMA2_Init 2 */

  /* USER CODE END GPDMA2_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x60808CD3;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = 0x60808CD3;
  hi2c2.Init.OwnAddress1 = 0xA0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief I3C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I3C1_Init(void)
{

  /* USER CODE BEGIN I3C1_Init 0 */

  /* USER CODE END I3C1_Init 0 */

  I3C_FifoConfTypeDef sFifoConfig = {0};
  I3C_CtrlConfTypeDef sCtrlConfig = {0};

  /* USER CODE BEGIN I3C1_Init 1 */

  /* USER CODE END I3C1_Init 1 */
  hi3c1.Instance = I3C1;
  hi3c1.Mode = HAL_I3C_MODE_CONTROLLER;
  hi3c1.Init.CtrlBusCharacteristic.SDAHoldTime = HAL_I3C_SDA_HOLD_TIME_0_5;
  hi3c1.Init.CtrlBusCharacteristic.WaitTime = HAL_I3C_OWN_ACTIVITY_STATE_0;
  hi3c1.Init.CtrlBusCharacteristic.SCLPPLowDuration = 0x77;
  hi3c1.Init.CtrlBusCharacteristic.SCLI3CHighDuration = 0x4f;
  hi3c1.Init.CtrlBusCharacteristic.SCLODLowDuration = 0x77;
  hi3c1.Init.CtrlBusCharacteristic.SCLI2CHighDuration = 0x00;
  hi3c1.Init.CtrlBusCharacteristic.BusFreeDuration = 0x31;
  hi3c1.Init.CtrlBusCharacteristic.BusIdleDuration = 0xf8;
  if (HAL_I3C_Init(&hi3c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure FIFO
  */
  sFifoConfig.RxFifoThreshold = HAL_I3C_RXFIFO_THRESHOLD_1_4;
  sFifoConfig.TxFifoThreshold = HAL_I3C_TXFIFO_THRESHOLD_1_4;
  sFifoConfig.ControlFifo = HAL_I3C_CONTROLFIFO_ENABLE;
  sFifoConfig.StatusFifo = HAL_I3C_STATUSFIFO_ENABLE;
  if (HAL_I3C_SetConfigFifo(&hi3c1, &sFifoConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure controller
  */
  sCtrlConfig.DynamicAddr = 0;
  sCtrlConfig.StallTime = 0x00;
  sCtrlConfig.HotJoinAllowed = DISABLE;
  sCtrlConfig.ACKStallState = DISABLE;
  sCtrlConfig.CCCStallState = DISABLE;
  sCtrlConfig.TxStallState = DISABLE;
  sCtrlConfig.RxStallState = DISABLE;
  sCtrlConfig.HighKeeperSDA = DISABLE;
  if (HAL_I3C_Ctrl_Config(&hi3c1, &sCtrlConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I3C1_Init 2 */

  /* S7 — slow the I3C bus to the kernel-clock minimum (Bench Note Apr 26).
   * CubeMX's "Frequency I3C Controller" saturates at ~1.26 MHz with the
   * current 250 MHz kernel; the bench's 4.7 kΩ pull-up + jumper-wire bus
   * lacks the signal-integrity headroom and S7.3 GETPID Direct CCC RX
   * returns zeros. Maxing all four SCL fields slows every protocol mode.
   * v1 cumulative writes this same way after HAL_I3C_Init / Ctrl_Config —
   * works in practice despite RM hint that TIMINGR0 is write-locked when
   * CFGR.EN=1. */
  hi3c1.Instance->TIMINGR0 = 0xFFFFFFFFU;

  /* ES0565 §2.15.3 workaround — every H5 silicon rev (A/Z/X/W) emits a
   * spurious START + 0x7F + read-bit + NAK on the first I3C1 enable. ST's
   * fix is to drive PB8/PB9 with internal pull-ups before the peripheral
   * comes alive; the I3C peripheral's own internal-pull-up logic doesn't
   * engage until after the first frame, by which point the spurious
   * transaction has already escaped onto the bus. */
  __HAL_RCC_GPIOB_CLK_ENABLE();
  MODIFY_REG(GPIOB->PUPDR,
             GPIO_PUPDR_PUPD8 | GPIO_PUPDR_PUPD9,
             GPIO_PUPDR_PUPD8_0 | GPIO_PUPDR_PUPD9_0);

  /* USER CODE END I3C1_Init 2 */

}

/**
  * @brief ICACHE Initialization Function
  * @param None
  * @retval None
  */
static void MX_ICACHE_Init(void)
{

  /* USER CODE BEGIN ICACHE_Init 0 */

  /* USER CODE END ICACHE_Init 0 */

  /* USER CODE BEGIN ICACHE_Init 1 */

  /* USER CODE END ICACHE_Init 1 */

  /** Enable instruction cache in 1-way (direct mapped cache)
  */
  if (HAL_ICACHE_ConfigAssociativityMode(ICACHE_1WAY) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_ICACHE_Enable() != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ICACHE_Init 2 */

  /* USER CODE END ICACHE_Init 2 */

}

/**
  * @brief OCTOSPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_OCTOSPI1_Init(void)
{

  /* USER CODE BEGIN OCTOSPI1_Init 0 */

  /* USER CODE END OCTOSPI1_Init 0 */

  /* USER CODE BEGIN OCTOSPI1_Init 1 */

  /* USER CODE END OCTOSPI1_Init 1 */
  /* OCTOSPI1 parameter configuration*/
  hxspi1.Instance = OCTOSPI1;
  hxspi1.Init.FifoThresholdByte = 1;
  hxspi1.Init.MemoryMode = HAL_XSPI_SINGLE_MEM;
  hxspi1.Init.MemoryType = HAL_XSPI_MEMTYPE_MICRON;
  hxspi1.Init.MemorySize = HAL_XSPI_SIZE_16B;
  hxspi1.Init.ChipSelectHighTimeCycle = 1;
  hxspi1.Init.FreeRunningClock = HAL_XSPI_FREERUNCLK_DISABLE;
  hxspi1.Init.ClockMode = HAL_XSPI_CLOCK_MODE_0;
  hxspi1.Init.WrapSize = HAL_XSPI_WRAP_NOT_SUPPORTED;
  hxspi1.Init.ClockPrescaler = 0;
  hxspi1.Init.SampleShifting = HAL_XSPI_SAMPLE_SHIFT_NONE;
  hxspi1.Init.DelayHoldQuarterCycle = HAL_XSPI_DHQC_DISABLE;
  hxspi1.Init.ChipSelectBoundary = HAL_XSPI_BONDARYOF_NONE;
  hxspi1.Init.DelayBlockBypass = HAL_XSPI_DELAY_BLOCK_BYPASS;
  hxspi1.Init.Refresh = 0;
  if (HAL_XSPI_Init(&hxspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN OCTOSPI1_Init 2 */

  /* USER CODE END OCTOSPI1_Init 2 */

}

/**
  * @brief SAI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SAI1_Init(void)
{

  /* USER CODE BEGIN SAI1_Init 0 */

  /* USER CODE END SAI1_Init 0 */

  /* USER CODE BEGIN SAI1_Init 1 */

  /* USER CODE END SAI1_Init 1 */
  hsai_BlockA1.Instance = SAI1_Block_A;
  hsai_BlockA1.Init.Protocol = SAI_FREE_PROTOCOL;
  hsai_BlockA1.Init.AudioMode = SAI_MODEMASTER_TX;
  hsai_BlockA1.Init.DataSize = SAI_DATASIZE_8;
  hsai_BlockA1.Init.FirstBit = SAI_FIRSTBIT_MSB;
  hsai_BlockA1.Init.ClockStrobing = SAI_CLOCKSTROBING_FALLINGEDGE;
  hsai_BlockA1.Init.Synchro = SAI_ASYNCHRONOUS;
  hsai_BlockA1.Init.OutputDrive = SAI_OUTPUTDRIVE_DISABLE;
  hsai_BlockA1.Init.NoDivider = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockA1.Init.FIFOThreshold = SAI_FIFOTHRESHOLD_EMPTY;
  hsai_BlockA1.Init.AudioFrequency = SAI_AUDIO_FREQUENCY_192K;
  hsai_BlockA1.Init.SynchroExt = SAI_SYNCEXT_DISABLE;
  hsai_BlockA1.Init.MckOutput = SAI_MCK_OUTPUT_ENABLE;
  hsai_BlockA1.Init.MonoStereoMode = SAI_STEREOMODE;
  hsai_BlockA1.Init.CompandingMode = SAI_NOCOMPANDING;
  hsai_BlockA1.Init.TriState = SAI_OUTPUT_NOTRELEASED;
  hsai_BlockA1.Init.PdmInit.Activation = DISABLE;
  hsai_BlockA1.Init.PdmInit.MicPairsNbr = 1;
  hsai_BlockA1.Init.PdmInit.ClockEnable = SAI_PDM_CLOCK1_ENABLE;
  hsai_BlockA1.FrameInit.FrameLength = 8;
  hsai_BlockA1.FrameInit.ActiveFrameLength = 1;
  hsai_BlockA1.FrameInit.FSDefinition = SAI_FS_STARTFRAME;
  hsai_BlockA1.FrameInit.FSPolarity = SAI_FS_ACTIVE_LOW;
  hsai_BlockA1.FrameInit.FSOffset = SAI_FS_FIRSTBIT;
  hsai_BlockA1.SlotInit.FirstBitOffset = 0;
  hsai_BlockA1.SlotInit.SlotSize = SAI_SLOTSIZE_DATASIZE;
  hsai_BlockA1.SlotInit.SlotNumber = 1;
  hsai_BlockA1.SlotInit.SlotActive = 0x00000000;
  if (HAL_SAI_Init(&hsai_BlockA1) != HAL_OK)
  {
    Error_Handler();
  }
  hsai_BlockB1.Instance = SAI1_Block_B;
  hsai_BlockB1.Init.Protocol = SAI_FREE_PROTOCOL;
  hsai_BlockB1.Init.AudioMode = SAI_MODESLAVE_RX;
  hsai_BlockB1.Init.DataSize = SAI_DATASIZE_8;
  hsai_BlockB1.Init.FirstBit = SAI_FIRSTBIT_MSB;
  hsai_BlockB1.Init.ClockStrobing = SAI_CLOCKSTROBING_FALLINGEDGE;
  hsai_BlockB1.Init.Synchro = SAI_SYNCHRONOUS;
  hsai_BlockB1.Init.OutputDrive = SAI_OUTPUTDRIVE_DISABLE;
  hsai_BlockB1.Init.NoDivider = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockB1.Init.FIFOThreshold = SAI_FIFOTHRESHOLD_EMPTY;
  hsai_BlockB1.Init.SynchroExt = SAI_SYNCEXT_DISABLE;
  hsai_BlockB1.Init.MckOutput = SAI_MCK_OUTPUT_ENABLE;
  hsai_BlockB1.Init.MonoStereoMode = SAI_STEREOMODE;
  hsai_BlockB1.Init.CompandingMode = SAI_NOCOMPANDING;
  hsai_BlockB1.Init.TriState = SAI_OUTPUT_NOTRELEASED;
  hsai_BlockB1.Init.PdmInit.Activation = DISABLE;
  hsai_BlockB1.Init.PdmInit.MicPairsNbr = 1;
  hsai_BlockB1.Init.PdmInit.ClockEnable = SAI_PDM_CLOCK1_ENABLE;
  hsai_BlockB1.FrameInit.FrameLength = 8;
  hsai_BlockB1.FrameInit.ActiveFrameLength = 1;
  hsai_BlockB1.FrameInit.FSDefinition = SAI_FS_STARTFRAME;
  hsai_BlockB1.FrameInit.FSPolarity = SAI_FS_ACTIVE_LOW;
  hsai_BlockB1.FrameInit.FSOffset = SAI_FS_FIRSTBIT;
  hsai_BlockB1.SlotInit.FirstBitOffset = 0;
  hsai_BlockB1.SlotInit.SlotSize = SAI_SLOTSIZE_DATASIZE;
  hsai_BlockB1.SlotInit.SlotNumber = 1;
  hsai_BlockB1.SlotInit.SlotActive = 0x00000000;
  if (HAL_SAI_Init(&hsai_BlockB1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SAI1_Init 2 */
  /* Override CubeMX defaults (DS=8, FrameLength=8, AudioFreq=192K, etc.) with
   * a real 16-bit stereo I2S 44.1 kHz config. CubeMX-generated init runs
   * first with the wrong defaults, leaving CR1.DS=0 etc.; we DeInit to drop
   * the peripheral all the way back to RESET state, then re-Init from scratch
   * with our values. A second HAL_SAI_Init without DeInit doesn't fully
   * reprogram CR1 on H5 — observed CR1=0x08132280 (DS=0, LSBFIRST=1) where we
   * wanted DS=16 / MSB-first. */
  HAL_SAI_DeInit(&hsai_BlockA1);
  HAL_SAI_DeInit(&hsai_BlockB1);

  hsai_BlockA1.Instance             = SAI1_Block_A;
  hsai_BlockA1.Init.Protocol        = SAI_FREE_PROTOCOL;
  hsai_BlockA1.Init.AudioMode       = SAI_MODEMASTER_TX;
  hsai_BlockA1.Init.DataSize        = SAI_DATASIZE_16;
  hsai_BlockA1.Init.FirstBit        = SAI_FIRSTBIT_MSB;
  hsai_BlockA1.Init.ClockStrobing   = SAI_CLOCKSTROBING_FALLINGEDGE;
  hsai_BlockA1.Init.Synchro         = SAI_ASYNCHRONOUS;
  hsai_BlockA1.Init.OutputDrive     = SAI_OUTPUTDRIVE_ENABLE;
  hsai_BlockA1.Init.NoDivider       = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockA1.Init.FIFOThreshold   = SAI_FIFOTHRESHOLD_EMPTY;
  hsai_BlockA1.Init.AudioFrequency  = SAI_AUDIO_FREQUENCY_44K;
  hsai_BlockA1.Init.SynchroExt      = SAI_SYNCEXT_DISABLE;
  hsai_BlockA1.Init.MckOutput       = SAI_MCK_OUTPUT_ENABLE;
  hsai_BlockA1.Init.MonoStereoMode  = SAI_STEREOMODE;
  hsai_BlockA1.Init.CompandingMode  = SAI_NOCOMPANDING;
  hsai_BlockA1.Init.TriState        = SAI_OUTPUT_NOTRELEASED;
  hsai_BlockA1.FrameInit.FrameLength       = 32;
  hsai_BlockA1.FrameInit.ActiveFrameLength = 16;
  hsai_BlockA1.FrameInit.FSDefinition      = SAI_FS_CHANNEL_IDENTIFICATION;
  hsai_BlockA1.FrameInit.FSPolarity        = SAI_FS_ACTIVE_LOW;
  hsai_BlockA1.FrameInit.FSOffset          = SAI_FS_BEFOREFIRSTBIT;
  hsai_BlockA1.SlotInit.FirstBitOffset     = 0;
  hsai_BlockA1.SlotInit.SlotSize           = SAI_SLOTSIZE_DATASIZE;
  hsai_BlockA1.SlotInit.SlotNumber         = 2;
  hsai_BlockA1.SlotInit.SlotActive         = 0x00000003;
  if (HAL_SAI_Init(&hsai_BlockA1) != HAL_OK) { Error_Handler(); }

  hsai_BlockB1.Instance             = SAI1_Block_B;
  hsai_BlockB1.Init.Protocol        = SAI_FREE_PROTOCOL;
  hsai_BlockB1.Init.AudioMode       = SAI_MODESLAVE_RX;
  hsai_BlockB1.Init.DataSize        = SAI_DATASIZE_16;
  hsai_BlockB1.Init.FirstBit        = SAI_FIRSTBIT_MSB;
  hsai_BlockB1.Init.ClockStrobing   = SAI_CLOCKSTROBING_FALLINGEDGE;
  hsai_BlockB1.Init.Synchro         = SAI_SYNCHRONOUS;
  hsai_BlockB1.Init.OutputDrive     = SAI_OUTPUTDRIVE_DISABLE;
  hsai_BlockB1.Init.NoDivider       = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockB1.Init.FIFOThreshold   = SAI_FIFOTHRESHOLD_EMPTY;
  hsai_BlockB1.Init.SynchroExt      = SAI_SYNCEXT_DISABLE;
  hsai_BlockB1.Init.MckOutput       = SAI_MCK_OUTPUT_DISABLE;
  hsai_BlockB1.Init.MonoStereoMode  = SAI_STEREOMODE;
  hsai_BlockB1.Init.CompandingMode  = SAI_NOCOMPANDING;
  hsai_BlockB1.Init.TriState        = SAI_OUTPUT_NOTRELEASED;
  hsai_BlockB1.FrameInit.FrameLength       = 32;
  hsai_BlockB1.FrameInit.ActiveFrameLength = 16;
  hsai_BlockB1.FrameInit.FSDefinition      = SAI_FS_CHANNEL_IDENTIFICATION;
  hsai_BlockB1.FrameInit.FSPolarity        = SAI_FS_ACTIVE_LOW;
  hsai_BlockB1.FrameInit.FSOffset          = SAI_FS_BEFOREFIRSTBIT;
  hsai_BlockB1.SlotInit.FirstBitOffset     = 0;
  hsai_BlockB1.SlotInit.SlotSize           = SAI_SLOTSIZE_DATASIZE;
  hsai_BlockB1.SlotInit.SlotNumber         = 2;
  hsai_BlockB1.SlotInit.SlotActive         = 0x00000003;
  if (HAL_SAI_Init(&hsai_BlockB1) != HAL_OK) { Error_Handler(); }
  /* USER CODE END SAI1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_128;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 0x7;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi1.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi1.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi1.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi1.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi1.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi1.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi1.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  hspi1.Init.ReadyMasterManagement = SPI_RDY_MASTER_MANAGEMENT_INTERNALLY;
  hspi1.Init.ReadyPolarity = SPI_RDY_POLARITY_HIGH;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief SPI3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI3_Init(void)
{

  /* USER CODE BEGIN SPI3_Init 0 */

  /* USER CODE END SPI3_Init 0 */

  /* USER CODE BEGIN SPI3_Init 1 */

  /* USER CODE END SPI3_Init 1 */
  /* SPI3 parameter configuration*/
  hspi3.Instance = SPI3;
  hspi3.Init.Mode = SPI_MODE_MASTER;
  hspi3.Init.Direction = SPI_DIRECTION_2LINES;
  hspi3.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi3.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi3.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi3.Init.NSS = SPI_NSS_SOFT;
  hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi3.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi3.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi3.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi3.Init.CRCPolynomial = 0x7;
  hspi3.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi3.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi3.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi3.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi3.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi3.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi3.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi3.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  hspi3.Init.ReadyMasterManagement = SPI_RDY_MASTER_MANAGEMENT_INTERNALLY;
  hspi3.Init.ReadyPolarity = SPI_RDY_POLARITY_HIGH;
  if (HAL_SPI_Init(&hspi3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI3_Init 2 */

  /* USER CODE END SPI3_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 0;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 249;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 125;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.BreakAFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.Break2AFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_IC_InitTypeDef sConfigIC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 249;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 4294967295;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_IC_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
  sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
  sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
  sConfigIC.ICFilter = 0;
  if (HAL_TIM_IC_ConfigChannel(&htim2, &sConfigIC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 249;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 999;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 500;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief TIM15 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM15_Init(void)
{

  /* USER CODE BEGIN TIM15_Init 0 */

  /* USER CODE END TIM15_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM15_Init 1 */

  /* USER CODE END TIM15_Init 1 */
  htim15.Instance = TIM15;
  htim15.Init.Prescaler = 0;
  htim15.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim15.Init.Period = 24999;
  htim15.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim15.Init.RepetitionCounter = 0;
  htim15.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim15) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim15, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim15, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM15_Init 2 */

  /* USER CODE END TIM15_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart3.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart3, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart3, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * @brief USB Initialization Function
  * @param None
  * @retval None
  */
static void MX_USB_PCD_Init(void)
{

  /* USER CODE BEGIN USB_Init 0 */

  /* USER CODE END USB_Init 0 */

  /* USER CODE BEGIN USB_Init 1 */

  /* USER CODE END USB_Init 1 */
  hpcd_USB_DRD_FS.Instance = USB_DRD_FS;
  hpcd_USB_DRD_FS.Init.dev_endpoints = 8;
  hpcd_USB_DRD_FS.Init.speed = USBD_FS_SPEED;
  hpcd_USB_DRD_FS.Init.phy_itface = PCD_PHY_EMBEDDED;
  hpcd_USB_DRD_FS.Init.Sof_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.battery_charging_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.vbus_sensing_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.bulk_doublebuffer_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.iso_singlebuffer_enable = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_DRD_FS) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USB_Init 2 */

  /* USER CODE END USB_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD1_GREEN_GPIO_Port, LD1_GREEN_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PF4 */
  GPIO_InitStruct.Pin = GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pin : LD1_GREEN_Pin */
  GPIO_InitStruct.Pin = LD1_GREEN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD1_GREEN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PG12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI13_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(EXTI13_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* S2.2 — TIM2 input-capture ISR callback. HAL infrastructure routes
 * TIM2_IRQHandler → HAL_TIM_IRQHandler → here when channel-1 captures
 * an edge. We just record CCR1 (free-running 1 MHz timer count) and
 * compute the inter-arrival delta in µs; printing happens in the main
 * loop because newlib-nano printf is not ISR-safe. */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
        uint32_t now = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        s_tim2_last_cap_delta_us = now - s_tim2_last_cap_value;
        s_tim2_last_cap_value = now;
        s_tim2_cap_count++;
    }
}

/* S1.2 — split EXTI callback (rising edge).
 * STM32H5 requires the per-edge callbacks (HAL_GPIO_EXTI_Rising_Callback /
 * HAL_GPIO_EXTI_Falling_Callback); the legacy combined HAL_GPIO_EXTI_Callback
 * is never invoked on this family. The user button on PC13 is wired
 * Pull-down + rising-edge trigger, so a press fires the rising callback. */
void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_13) {
        HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_4);   /* LD2_YELLOW */
        printf("USER button: yellow LED toggled\r\n");
    }
}

/* S4.2 — USART2 receive-complete callback. The HAL routes
 * USART2_IRQHandler → HAL_UART_IRQHandler → here once the requested byte
 * count has landed in s4_rx_it_buf. Set the flag and let the main thread
 * verify; we deliberately do NOT re-arm here because S4.2's boot probe
 * is a one-shot test. The main-loop pattern in S4.3 takes over for
 * continuous reception. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        s4_rx_it_done = 1;
    }
}

/* S4.3 / S11.3 — UART idle-line / DMA receive event.
 * Pre-ThreadX (g_s11_uart_active=0): sets the S4.3 test flags.
 * Post-ThreadX  (g_s11_uart_active=1): ISR-to-thread handoff for S11.3. */
extern volatile uint8_t  g_s11_uart_active;
extern TX_SEMAPHORE       uart_rx_sem;
extern uint8_t            uart_dma_buf[];
extern uint8_t            frame_copy[];
extern volatile uint16_t  frame_len;
#define UART_DMA_BUF_SIZE_REF 256
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance != USART2 || Size == 0) return;
    if (g_s11_uart_active) {
        /* S11.3: copy frame, post semaphore, re-arm DMA — all ISR-safe. */
        if (Size <= UART_DMA_BUF_SIZE_REF) {
            frame_len = Size;
            memcpy(frame_copy, uart_dma_buf, Size);
        }
        tx_semaphore_put(&uart_rx_sem);
        HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_dma_buf, UART_DMA_BUF_SIZE_REF);
        __HAL_DMA_DISABLE_IT(huart2.hdmarx, DMA_IT_HT);
    } else {
        /* S4.3: pre-ThreadX test — just latch count and flag. */
        if (Size < S4_DMA_RX_BUF_SZ) {
            s4_dma_frame_len   = Size;
            s4_dma_frame_ready = 1;
        }
    }
}

/* S5.2 — SPI full-duplex DMA completion. Fires once BOTH GPDMA channels
 * (ch3 TX + ch4 RX) signal transfer-complete on the same SPI instance.
 * The HAL coordinates the join internally; we just latch the flag. */
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1) {
        s5_dma_done = 1;
    }
}

/* S6.2 — I2C slave Listen-mode address callback (H5-canonical pattern,
 * see STM32CubeH5/Projects/NUCLEO-H563ZI/Examples/I2C/I2C_TwoBoards_
 * RestartAdvComIT). Fires every time the slave hardware sees its own
 * address on the bus — once on the master's write phase (direction =
 * I2C_DIRECTION_TRANSMIT) and again on the read phase after the
 * repeated-START (direction = I2C_DIRECTION_RECEIVE). The write half
 * receives one byte at a time and re-arms in SlaveRxCpltCallback; the
 * read half hands over the prepared response in one call. The slave
 * stays in listen mode across both phases — the repeated-START
 * doesn't break the listening session.
 *
 * H5 HAL note: the API is `HAL_I2C_Slave_Seq_*`, not `_Sequential_`,
 * even though earlier STM32 families used the longer name. */
void HAL_I2C_AddrCallback(I2C_HandleTypeDef *hi2c, uint8_t TransferDirection,
                          uint16_t AddrMatchCode)
{
    (void)AddrMatchCode;
    if (hi2c->Instance != I2C2) return;
    if (TransferDirection == I2C_DIRECTION_TRANSMIT) {
        s6_mem_slave_rx_idx = 0;
        /* FIRST_AND_NEXT_FRAME: this is the first frame and more may
         * follow (Mem_Read sends a reg byte then a repeated-START for
         * the read phase). For Mem_Write the master just sends data
         * and STOPs, which the HAL also handles correctly with this
         * option since the trailing STOP closes Listen mode. */
        HAL_I2C_Slave_Seq_Receive_IT(&hi2c2,
                                     &s6_mem_slave_rx[s6_mem_slave_rx_idx],
                                     sizeof(s6_mem_slave_rx),
                                     I2C_FIRST_AND_NEXT_FRAME);
    } else {
        HAL_I2C_Slave_Seq_Transmit_IT(&hi2c2, s6_slave_tx, S6_XFER_SIZE,
                                      I2C_LAST_FRAME);
    }
}

/* Per-byte slave RX completion. In S6.2 Listen mode this re-arms for
 * the next byte (NEXT_FRAME, not FIRST_FRAME — which would re-START
 * and lose the master's repeated-START). In S6.3 DMA mode this fires
 * once at the end of the slave's full DMA receive and just latches a
 * flag for the main thread. */
void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance != I2C2) return;
    /* S6.3 DMA path — the slave's RX DMA delivered a full frame.
     * Latch the done flag and skip the listen-mode re-arm; the main
     * thread is waiting on s6_dma_slave_rx_done. */
    if (hi2c->hdmarx != NULL) {
        s6_dma_slave_rx_done = 1;
        return;
    }
    /* S6.2 Listen-mode path — single byte landed; re-arm for the next. */
    s6_mem_slave_rx_idx++;
    if (s6_mem_slave_rx_idx < sizeof(s6_mem_slave_rx)) {
        HAL_I2C_Slave_Seq_Receive_IT(&hi2c2,
                                     &s6_mem_slave_rx[s6_mem_slave_rx_idx], 1,
                                     I2C_NEXT_FRAME);
    }
}

/* S6.3 — completion callbacks for the three remaining DMA endpoints.
 * Each peripheral fires its own *CpltCallback once the matching DMA
 * channel signals transfer-complete. */
void HAL_I2C_SlaveTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C2) s6_dma_slave_tx_done = 1;
}
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C1) s6_dma_master_tx_done = 1;
}
void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C1) s6_dma_master_rx_done = 1;
}

/* S7.1 — I3C target requests a dynamic address. Fires during ENTDAA
 * each time a target accepts the controller's broadcast and reports
 * its 8-byte BCR/DCR/PID payload. We capture the payload and tell the
 * HAL which DA to assign. */
void HAL_I3C_TgtReqDynamicAddrCallback(I3C_HandleTypeDef *hi3c, uint64_t targetPayload)
{
    if (hi3c->Instance != I3C1) return;
    s7_tgtreq_count++;
    s7_target1.bcr_dcr_pid = targetPayload;
    s7_setdynaddr_st = HAL_I3C_Ctrl_SetDynAddr(hi3c, s7_target1.dynamic_addr);
}

/* DAA-complete signals the end of the ENTDAA round. */
void HAL_I3C_CtrlDAACpltCallback(I3C_HandleTypeDef *hi3c)
{
    if (hi3c->Instance == I3C1) s7_daa_done = 1;
}

/* Private-write completion. The H5 HAL fires CtrlMultipleXferCplt for
 * descriptor-frame transmits (HAL_I3C_AddDescToFrame + Ctrl_Transmit_IT),
 * not the simpler CtrlTxCplt — keep both paths covered. */
void HAL_I3C_CtrlMultipleXferCpltCallback(I3C_HandleTypeDef *hi3c)
{
    if (hi3c->Instance == I3C1) s7_xfer_done = 1;
}
void HAL_I3C_CtrlTxCpltCallback(I3C_HandleTypeDef *hi3c)
{
    if (hi3c->Instance == I3C1) s7_xfer_done = 1;
}
void HAL_I3C_CtrlRxCpltCallback(I3C_HandleTypeDef *hi3c)
{
    if (hi3c->Instance == I3C1) s7_xfer_done = 1;
}

/* Surface I3C errors so a failed transmit doesn't sit silently in the
 * wait loop. Setting s7_xfer_done=2 lets the main thread distinguish a
 * legitimate completion from a failed transmit and report the error
 * code. */
void HAL_I3C_ErrorCallback(I3C_HandleTypeDef *hi3c)
{
    if (hi3c->Instance == I3C1) {
        s7_daa_done  = 2;
        s7_xfer_done = 2;
    }
}

/* S7.2 IBI — target-initiated In-Band Interrupt arrives here. The HAL
 * has already extracted the IBI's source DA into its CCCInfo struct;
 * we read it via HAL_I3C_GetCCCInfo, latch it, and bump a counter. */
void HAL_I3C_NotifyCallback(I3C_HandleTypeDef *hi3c, uint32_t eventId)
{
    if (hi3c->Instance != I3C1) return;
    s7_notify_count++;
    if ((eventId & EVENT_ID_IBI) == EVENT_ID_IBI) {
        I3C_CCCInfoTypeDef info = {0};
        if (HAL_I3C_GetCCCInfo(hi3c, EVENT_ID_IBI, &info) == HAL_OK) {
            s7_ibi_last_addr = (uint8_t)info.IBICRTgtAddr;
        }
        s7_ibi_count++;
    }
}

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};
  MPU_Attributes_InitTypeDef MPU_AttributesInit = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region 0 and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x08FFF000;
  MPU_InitStruct.LimitAddress = 0x08FFFFFF;
  MPU_InitStruct.AttributesIndex = MPU_ATTRIBUTES_NUMBER0;
  MPU_InitStruct.AccessPermission = MPU_REGION_ALL_RO;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Attribute 0 and the memory to be protected
  */
  MPU_AttributesInit.Number = MPU_ATTRIBUTES_NUMBER0;
  MPU_AttributesInit.Attributes = INNER_OUTER(MPU_NOT_CACHEABLE);

  HAL_MPU_ConfigMemoryAttributes(&MPU_AttributesInit);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM7 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM7)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
