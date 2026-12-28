/* --- Listing 1 --- */
/* TX three frames, expect echoed ID+0x100. The echo node on the
 * other NUCLEO replies to anything it sees with the source ID
 * offset by 0x100, so 0x111 -> 0x211, 0x222 -> 0x322, 0x333 -> 0x433. */
FDCAN_FilterTypeDef f = {0};
f.IdType       = FDCAN_STANDARD_ID;
f.FilterIndex  = 0;
f.FilterType   = FDCAN_FILTER_RANGE;
f.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
f.FilterID1    = 0x200;          /* accept echoes 0x200..0x4FF */
f.FilterID2    = 0x4FF;
HAL_FDCAN_ConfigFilter(&hfdcan1, &f);
HAL_FDCAN_ConfigGlobalFilter(&hfdcan1, FDCAN_REJECT, FDCAN_REJECT,
                             FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);
HAL_FDCAN_Start(&hfdcan1);
HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);

/* Frame 1 - Classic 8B at 0x111, expect 0x211 echoed. */
TxHeader.Identifier    = 0x111;
TxHeader.IdType        = FDCAN_STANDARD_ID;
TxHeader.TxFrameType   = FDCAN_DATA_FRAME;
TxHeader.DataLength    = FDCAN_DLC_BYTES_8;
TxHeader.FDFormat      = FDCAN_CLASSIC_CAN;
TxHeader.BitRateSwitch = FDCAN_BRS_OFF;
HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, tx8);
HAL_Delay(20);                   /* TX + bus + echo round-trip < 1 ms */

/* Frame 2 - FD 64B at 0x222, BRS ON, expect 0x322. */
TxHeader.Identifier    = 0x222;
TxHeader.DataLength    = FDCAN_DLC_BYTES_64;
TxHeader.FDFormat      = FDCAN_FD_CAN;
TxHeader.BitRateSwitch = FDCAN_BRS_ON;
HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, tx64);
HAL_Delay(20);

/* Frame 3 - FD-BRS 16B at 0x333, expect 0x433. */
TxHeader.Identifier    = 0x333;
TxHeader.DataLength    = FDCAN_DLC_BYTES_16;
TxHeader.FDFormat      = FDCAN_FD_CAN;
TxHeader.BitRateSwitch = FDCAN_BRS_OFF;
HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, tx16);
HAL_Delay(20);

/* --- Listing 2 --- */
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *h, uint32_t its)
{
    if (!(its & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)) return;
    FDCAN_RxHeaderTypeDef rx;
    uint8_t buf[64];
    while (HAL_FDCAN_GetRxFifoFillLevel(h, FDCAN_RX_FIFO0) > 0) {
        HAL_FDCAN_GetRxMessage(h, FDCAN_RX_FIFO0, &rx, buf);
        FDCAN_TxHeaderTypeDef tx = {
            .Identifier          = rx.Identifier + 0x100,
            .IdType              = rx.IdType,
            .TxFrameType         = FDCAN_DATA_FRAME,
            .DataLength          = rx.DataLength,
            .ErrorStateIndicator = FDCAN_ESI_ACTIVE,
            .BitRateSwitch       = rx.BitRateSwitch,
            .FDFormat            = rx.FDFormat,
            .TxEventFifoControl  = FDCAN_NO_TX_EVENTS,
            .MessageMarker       = 0,
        };
        HAL_FDCAN_AddMessageToTxFifoQ(h, &tx, buf);
    }
}
