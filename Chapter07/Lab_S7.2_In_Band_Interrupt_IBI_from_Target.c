/* --- Listing 1 --- */
HAL_I3C_ActivateNotification(&hi3c1, NULL,
    HAL_I3C_IT_DAUPDIE | EVENT_ID_IBIEND);

/* --- Listing 2 --- */
/* USER CODE BEGIN PV — adds three flags */
volatile uint8_t da_assigned   = 0;   /* latched: 1 once DA has ever been assigned */
volatile uint8_t ibi_in_flight = 0;   /* set when IBIReq submitted, cleared on EVENT_ID_IBIEND */
volatile uint8_t need_rearm_rx = 0;   /* main loop re-arms receive when this is set */
/* USER CODE END PV */

/* Inside the main loop, AFTER the existing got_daa / tgt_rx_done blocks: */

/* IBI re-arm trigger — set by the IBIEND notification */
if (need_rearm_rx) {
    need_rearm_rx = 0;
    memset(tgt_rx, 0, RX_BUF_SIZE);
    tgt_xfer.RxBuf.pBuffer = tgt_rx;
    tgt_xfer.RxBuf.Size    = 4;
    HAL_I3C_Tgt_Receive_IT(&hi3c1, &tgt_xfer);
}

/* USER button → IBI request, edge-detected with debounce.
 * IMPORTANT: the receive IT we armed in S7.1 puts the peripheral in
 * BUSY_RX (state 0x22), and HAL_I3C_Tgt_IBIReq_IT rejects everything
 * except READY (0x10) or LISTEN (0x30). Workaround: do NOT auto-rearm
 * receive after each private write — leave the peripheral in READY.
 * Re-arm only after the IBI cycle ends (need_rearm_rx above). */
{
    static GPIO_PinState last_btn = GPIO_PIN_SET;
    GPIO_PinState btn = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);
    if (last_btn == GPIO_PIN_SET && btn == GPIO_PIN_RESET) {
        HAL_Delay(20);
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET
            && da_assigned && ibi_in_flight == 0) {
            ibi_in_flight = 1;
            HAL_StatusTypeDef rc = HAL_I3C_Tgt_IBIReq_IT(&hi3c1, NULL, 0U);
            printf("IBI request submitted (rc=0x%02X)\r\n", rc);
            if (rc != HAL_OK) ibi_in_flight = 0;
        }
    }
    last_btn = btn;
}

/* USER CODE BEGIN 4 — extend NotifyCallback */
void HAL_I3C_NotifyCallback(I3C_HandleTypeDef *hi3c, uint32_t eventId)
{
    if (eventId & EVENT_ID_DAU)    { got_daa = 1; }
    if (eventId & EVENT_ID_IBIEND) { ibi_in_flight = 0; need_rearm_rx = 1; }
}
/* USER CODE END 4 */

/* --- Listing 3 --- */
if (got_daa) {
    got_daa = 0;
    da_assigned = 1;        /* <-- new line */
    printf("DAA complete — dynamic address assigned\r\n");
    /* (existing arm-receive block stays) */
}

/* --- Listing 4 --- */
/* USER CODE BEGIN PV — adds IBI receive counters */
volatile uint32_t cb_ibi_count     = 0;
volatile uint8_t  cb_ibi_last_addr = 0;
/* USER CODE END PV */

/* After the S7.1 private-write success branch, INSIDE the if (i3c_daa_done): */
{
    static I3C_DeviceConfTypeDef devConf;
    uint32_t bcr = __HAL_I3C_GET_BCR(TargetDesc1.TARGET_BCR_DCR_PID);
    devConf.DeviceIndex       = 1;
    devConf.TargetDynamicAddr = TargetDesc1.DYNAMIC_ADDR;
    devConf.IBIAck            = __HAL_I3C_GET_IBI_CAPABLE(bcr);
    devConf.IBIPayload        = __HAL_I3C_GET_IBI_PAYLOAD(bcr);
    devConf.CtrlRoleReqAck    = __HAL_I3C_GET_CR_CAPABLE(bcr);
    devConf.CtrlStopTransfer  = DISABLE;
    HAL_I3C_Ctrl_ConfigBusDevices(&hi3c1, &devConf, 1U);

    HAL_I3C_ActivateNotification(&hi3c1, NULL, HAL_I3C_IT_IBIIE);
    printf("IBI armed.  Press USER button on TARGET to fire.\r\n");
}

/* USER CODE BEGIN 4 — controller-side NotifyCallback weak override */
void HAL_I3C_NotifyCallback(I3C_HandleTypeDef *hi3c, uint32_t eventId)
{
    if ((eventId & EVENT_ID_IBI) == EVENT_ID_IBI) {
        I3C_CCCInfoTypeDef info = {0};
        if (HAL_I3C_GetCCCInfo(hi3c, EVENT_ID_IBI, &info) == HAL_OK) {
            cb_ibi_last_addr = (uint8_t)info.IBICRTgtAddr;
        }
        cb_ibi_count++;
    }
}
/* USER CODE END 4 */
