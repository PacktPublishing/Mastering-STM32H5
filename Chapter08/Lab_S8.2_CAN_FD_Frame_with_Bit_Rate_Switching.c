/* --- Listing 1 --- */
uint8_t TxFD[64], RxFD[64];
for (int i = 0; i < 64; i++) TxFD[i] = (uint8_t)i;
TxHeader.DataLength = FDCAN_DLC_BYTES_64;
TxHeader.BitRateSwitch = FDCAN_BRS_ON;
TxHeader.FDFormat = FDCAN_FD_CAN;
HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &TxHeader, TxFD);
/* In RxFifo0Callback: */
HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &RxHeader, RxFD);
uint8_t ok = 1;
for (int i = 0; i < 64; i++)
if (RxFD[i] != (uint8_t)i) { ok = 0;
    break;
}
printf("CAN FD 64B loopback: %s BRS=%s\r\n",
ok ? "PASS" : "FAIL",
RxHeader.BitRateSwitch == FDCAN_BRS_ON ? "ON" : "OFF");
