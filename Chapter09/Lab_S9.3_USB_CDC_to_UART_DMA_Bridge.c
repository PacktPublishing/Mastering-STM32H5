/* --- Listing 1 --- */
VOID usbx_cdc_acm_read_thread_entry(ULONG thread_input)
{
    ULONG actual_length;
    ULONG senddataflag = 0;
    UX_SLAVE_DEVICE *device;
    UX_PARAMETER_NOT_USED(thread_input);
    device = &_ux_system_slave->ux_system_slave_device;
    while (1)
    {
        if ((device->ux_slave_device_state
        == UX_DEVICE_CONFIGURED)
        && (cdc_acm != UX_NULL))
        {
#ifndef UX_DEVICE_CLASS_CDC_ACM_TRANSMISSION_DISABLE
            cdc_acm->ux_slave_class_cdc_acm_transmission_status
            = UX_FALSE;
#endif
            ux_device_class_cdc_acm_read(
            cdc_acm, (UCHAR *)UserRxBufferFS,
            64, &actual_length);
            if (actual_length != 0)
            {
                if (HAL_UART_Transmit_DMA(uart_handler,
                (uint8_t *)UserRxBufferFS,
                actual_length) != HAL_OK)
                {
                    Error_Handler();
                }
                if (tx_event_flags_get(&EventFlag,
                TX_NEW_TRANSMITTED_DATA,
                TX_OR_CLEAR, &senddataflag,
                TX_WAIT_FOREVER) != TX_SUCCESS)
                {
                    Error_Handler();
                }
            }
            else
            {
                tx_thread_sleep(MS_TO_TICK(10));
            }
        }
        else
        {
            tx_thread_sleep(MS_TO_TICK(10));
        }
    }
}

/* --- Listing 2 --- */
VOID usbx_cdc_acm_write_thread_entry(
ULONG thread_input)
{
    ULONG receivedataflag = 0;
    ULONG actual_length, buffptr, buffsize;
    UX_PARAMETER_NOT_USED(thread_input);
    while (1)
    {
        if (tx_event_flags_get(&EventFlag,
        RX_NEW_RECEIVED_DATA, TX_OR_CLEAR,
        &receivedataflag,
        TX_WAIT_FOREVER) != TX_SUCCESS)
        {
            Error_Handler();
        }
#ifndef UX_DEVICE_CLASS_CDC_ACM_TRANSMISSION_DISABLE
        cdc_acm->ux_slave_class_cdc_acm_transmission_status
        = UX_FALSE;
#endif
        if (UserTxBufPtrOut != UserTxBufPtrIn)
        {
            if (UserTxBufPtrOut > UserTxBufPtrIn)
            {
                buffsize = APP_RX_DATA_SIZE
                - UserTxBufPtrOut;
            }
            else
            {
                buffsize = UserTxBufPtrIn
                - UserTxBufPtrOut;
            }
            buffptr = UserTxBufPtrOut;
            if (ux_device_class_cdc_acm_write(cdc_acm,
            (UCHAR *)(&UserTxBufferFS[buffptr]),
            buffsize,
            &actual_length) == UX_SUCCESS)
            {
                UserTxBufPtrOut += buffsize;
                if (UserTxBufPtrOut == APP_TX_DATA_SIZE)
                {
                    UserTxBufPtrOut = 0;
                }
            }
        }
    }
}

/* --- Listing 3 --- */
void HAL_UART_TxCpltCallback(
UART_HandleTypeDef *huart)
{
    if (tx_event_flags_set(&EventFlag,
    TX_NEW_TRANSMITTED_DATA, TX_OR)
    != TX_SUCCESS)
    {
        Error_Handler();
    }
}
void HAL_UART_RxCpltCallback(
UART_HandleTypeDef *huart)
{
    if (tx_event_flags_set(&EventFlag,
    RX_NEW_RECEIVED_DATA, TX_OR)
    != TX_SUCCESS)
    {
        Error_Handler();
    }
    UserTxBufPtrIn++;
    if (UserTxBufPtrIn == APP_TX_DATA_SIZE)
    {
        UserTxBufPtrIn = 0;
    }
    HAL_UART_Receive_IT(uart_handler,
    (uint8_t *)UserTxBufferFS
    + UserTxBufPtrIn, 1);
}
