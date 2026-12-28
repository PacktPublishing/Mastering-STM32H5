/* --- Listing 1 --- */
__HAL_RCC_GPIOB_CLK_ENABLE();
MODIFY_REG(GPIOB->PUPDR,
    GPIO_PUPDR_PUPD8 | GPIO_PUPDR_PUPD9,
    GPIO_PUPDR_PUPD8_0 | GPIO_PUPDR_PUPD9_0);

/* --- Listing 2 --- */
/* USER CODE BEGIN I3C1_Init 2 */
hi3c1.Instance->TIMINGR0 = 0xFFFFFFFFU;
/* USER CODE END I3C1_Init 2 */

/* --- Listing 3 --- */
/* USER CODE BEGIN PV */
#define TARGET1_DYN_ADDR  0x32U

typedef struct {
    char    *TARGET_NAME;
    uint32_t TARGET_ID;
    uint64_t TARGET_BCR_DCR_PID;   /* filled in by ENTDAA callback */
    uint8_t  STATIC_ADDR;
    uint8_t  DYNAMIC_ADDR;
} TargetDesc_TypeDef;

TargetDesc_TypeDef TargetDesc1 = {
    "TARGET_ID1", 0, 0, 0, TARGET1_DYN_ADDR
};

volatile uint8_t  i3c_daa_done = 0;
volatile uint8_t  i3c_done     = 0;
volatile uint32_t i3c_last_err = 0;

uint8_t i3c_tx[4] = { 0xAA, 0xBB, 0xCC, 0xDD };
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
/* Step 1: kick off ENTDAA. The HAL enables FCIE/CFNFIE/TXFNFIE/ERRIE
 * internally — no separate HAL_I3C_ActivateNotification needed on the
 * controller side. Do NOT printf between submit and the end of the wait
 * loop: the I3C IRQ may fire immediately and newlib-nano stdio is not
 * reentrant. */
i3c_daa_done = 0;
HAL_StatusTypeDef daa = HAL_I3C_Ctrl_DynAddrAssign_IT(&hi3c1, I3C_ONLY_ENTDAA);

/* Wait for the DAA-complete callback. The inner while-loop drains the I3C
 * Status FIFO (SR) — required because the H5 HAL's DAA ISR reads the RX
 * FIFO but never reads SR, leaving the peripheral parked after each frame.
 * */
uint32_t t0 = HAL_GetTick();
while (i3c_daa_done == 0 && (HAL_GetTick() - t0) < 1000) {
    while ((I3C1->EVR & 0x0008) != 0) {   /* 0x0008 = SFNEF, status FIFO not empty */
        (void)I3C1->SR;
    }
}
printf("ENTDAA submit: %s err=0x%08lX  DA=0x%02X\r\n",
    (daa == HAL_OK) ? "OK" : "FAIL",
    HAL_I3C_GetError(&hi3c1), TargetDesc1.DYNAMIC_ADDR);

/* Step 2: private write 4 bytes to the assigned DA */
if (i3c_daa_done) {
    static I3C_PrivateTypeDef priv;
    static I3C_XferTypeDef    xfer;
    static uint32_t           priv_ctrl_buf[1];

    priv.TargetAddr    = TargetDesc1.DYNAMIC_ADDR;
    priv.TxBuf.pBuffer = i3c_tx;
    priv.TxBuf.Size    = 4;
    priv.RxBuf.pBuffer = NULL;
    priv.RxBuf.Size    = 0;
    priv.Direction     = HAL_I3C_DIRECTION_WRITE;

    xfer.CtrlBuf.pBuffer = priv_ctrl_buf;
    xfer.CtrlBuf.Size    = 1;
    xfer.TxBuf           = priv.TxBuf;

    HAL_I3C_AddDescToFrame(&hi3c1, NULL, &priv, &xfer, 1,
        I3C_PRIVATE_WITHOUT_ARB_STOP);

    i3c_done = 0;
    HAL_I3C_Ctrl_Transmit_IT(&hi3c1, &xfer);

    /* Same SR drain — TX ISR has the same not-draining-SR bug. */
    t0 = HAL_GetTick();
    while (i3c_done == 0 && (HAL_GetTick() - t0) < 1000) {
        while ((I3C1->EVR & 0x0008) != 0) {
            (void)I3C1->SR;
        }
    }
    printf("Private write to 0x%02X: i3c_done=%u\r\n",
        TargetDesc1.DYNAMIC_ADDR, (unsigned)i3c_done);
}
/* USER CODE END 2 */

/* USER CODE BEGIN 4 */
void HAL_I3C_TgtReqDynamicAddrCallback(I3C_HandleTypeDef *hi3c,
                                        uint64_t targetPayload)
{
    TargetDesc1.TARGET_BCR_DCR_PID = targetPayload;
    HAL_I3C_Ctrl_SetDynAddr(hi3c, TargetDesc1.DYNAMIC_ADDR);
}

void HAL_I3C_CtrlDAACpltCallback(I3C_HandleTypeDef *hi3c)
{
    i3c_daa_done = 1;
}

void HAL_I3C_CtrlTxCpltCallback(I3C_HandleTypeDef *hi3c)
{
    i3c_done = 1;
}

void HAL_I3C_ErrorCallback(I3C_HandleTypeDef *hi3c)
{
    i3c_last_err = HAL_I3C_GetError(hi3c);
    i3c_done = 2;
    i3c_daa_done = 2;
}
/* USER CODE END 4 */

/* --- Listing 4 --- */
/* USER CODE BEGIN PV */
#define RX_BUF_SIZE 16
uint8_t          tgt_rx[RX_BUF_SIZE];
I3C_XferTypeDef  tgt_xfer;
volatile uint8_t got_daa     = 0;
volatile uint8_t tgt_rx_done = 0;
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
/* Apply the ES0565 pull-up workaround (same as on the controller) */
MODIFY_REG(GPIOB->PUPDR,
    GPIO_PUPDR_PUPD8 | GPIO_PUPDR_PUPD9,
    GPIO_PUPDR_PUPD8_0 | GPIO_PUPDR_PUPD9_0);

/* Enable ONLY the dynamic-address-update notification at boot. Adding
 * ERRIE/FCIE here, or pre-arming HAL_I3C_Tgt_Receive_IT before the DA
 * is assigned, puts the target peripheral in a half-state that prevents
 * the controller's ENTDAA from terminating cleanly. The receive IT is
 * armed inside the main loop after EVENT_ID_DAU lands. */
HAL_I3C_ActivateNotification(&hi3c1, NULL, HAL_I3C_IT_DAUPDIE);

printf("I3C Target ready - waiting for ENTDAA\r\n");
/* USER CODE END 2 */

/* USER CODE BEGIN WHILE */
while (1) {
    if (got_daa) {
        got_daa = 0;
        printf("DAA complete - dynamic address assigned\r\n");

        /* Now arm receive IT for the controller's incoming private write.
         * RxBuf.Size is treated as expected count, not max - it must
         * match the controller's TxBuf.Size exactly or the slave's HAL
         * raises HAL_I3C_ERROR_SIZE (0x00100000) even though the bytes
         * arrived intact. */
        memset(tgt_rx, 0, RX_BUF_SIZE);
        tgt_xfer.RxBuf.pBuffer = tgt_rx;
        tgt_xfer.RxBuf.Size    = 4;
        HAL_I3C_Tgt_Receive_IT(&hi3c1, &tgt_xfer);
    }
    if (tgt_rx_done) {
        tgt_rx_done = 0;
        printf("RX: %02X %02X %02X %02X\r\n",
            tgt_rx[0], tgt_rx[1], tgt_rx[2], tgt_rx[3]);
        memset(tgt_rx, 0, RX_BUF_SIZE);
        tgt_xfer.RxBuf.pBuffer = tgt_rx;
        tgt_xfer.RxBuf.Size    = 4;
        HAL_I3C_Tgt_Receive_IT(&hi3c1, &tgt_xfer);
    }
}
/* USER CODE END WHILE */

/* USER CODE BEGIN 4 */
void HAL_I3C_NotifyCallback(I3C_HandleTypeDef *hi3c, uint32_t eventId)
{
    if (eventId & EVENT_ID_DAU) {
        got_daa = 1;
    }
}

void HAL_I3C_TgtRxCpltCallback(I3C_HandleTypeDef *hi3c)
{
    tgt_rx_done = 1;
}
/* USER CODE END 4 */
