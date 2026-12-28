/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
FDCAN_TxHeaderTypeDef TxHeader;
FDCAN_RxHeaderTypeDef RxHeader;
uint8_t TxData[8] = {0x10,0x20,0x30,0x40,0x50,0x60,0x70,0x80};
uint8_t RxData[8] = {0};
volatile uint8_t can_rx = 0;
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
/* Acceptance filter: accept all standard */
IDs into FIFO0 */
FDCAN_FilterTypeDef f;
f.IdType = FDCAN_STANDARD_ID;
f.FilterIndex = 0;
f.FilterType = FDCAN_FILTER_RANGE;
f.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
f.FilterID1 = 0x000;
f.FilterID2 = 0x7FF;
HAL_FDCAN_ConfigFilter(&hfdcan1, &f);
HAL_FDCAN_ConfigGlobalFilter(&hfdcan1, FDCAN_REJECT, FDCAN_REJECT,
FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);
HAL_FDCAN_Start(&hfdcan1);
HAL_FDCAN_ActivateNotification(&hfdcan1,
FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);
/* USER CODE END 2 */
/* USER CODE BEGIN 4 */
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t
RxFifo0ITs)
{
    if (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)
    {
        HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &RxHeader, RxData);
        can_rx = 1;
        HAL_FDCAN_ActivateNotification(hfdcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE,
        0);
    }
}
/* USER CODE END 4 */
/* In while loop – transmit every 500 ms */
TxHeader.Identifier
= 0x111;
TxHeader.IdType = FDCAN_STANDARD_ID;
TxHeader.TxFrameType = FDCAN_DATA_FRAME;
TxHeader.DataLength = FDCAN_DLC_BYTES_8;
TxHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
TxHeader.BitRateSwitch = FDCAN_BRS_OFF;
TxHeader.FDFormat = FDCAN_CLASSIC_CAN;
TxHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
TxHeader.MessageMarker = 0;
HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, TxData);
HAL_Delay(500);
if (can_rx)
{
    can_rx = 0;
    uint8_t ok = 1;
    for (int i = 0; i < 8; i++)
    if (RxData[i] != TxData[i]) { ok = 0;
        break;
    }
    printf("CAN loopback ID=0x%03lX: %s\r\n", RxHeader.Identifier, ok ? "PASS" : "FAIL");
}
