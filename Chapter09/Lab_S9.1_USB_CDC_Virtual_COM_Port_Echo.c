/* --- Listing 1 --- */
VOID usbx_cdc_acm_read_thread_entry(ULONG thread_input)
{
    ULONG actual_length;
    UX_SLAVE_DEVICE *device;
    UX_PARAMETER_NOT_USED(thread_input);
    device = &_ux_system_slave->ux_system_slave_device;
    while (1)
    {
        /* Wait until the device is configured by the host */
        if ((device->ux_slave_device_state == UX_DEVICE_CONFIGURED)
        && (cdc_acm != UX_NULL))
        {
#ifndef UX_DEVICE_CLASS_CDC_ACM_TRANSMISSION_DISABLE
            cdc_acm->ux_slave_class_cdc_acm_transmission_status
            = UX_FALSE;
#endif
            /* Block until the host sends data */
            ux_device_class_cdc_acm_read(cdc_acm,
            (UCHAR *)UserRxBufferFS,
            64, &actual_length);
            if (actual_length != 0)
            {
                /* Echo the received data back to the host */
                ux_device_class_cdc_acm_write(cdc_acm,
                (UCHAR *)UserRxBufferFS,
                actual_length,
                &actual_length);
            }
            else
            {
                tx_thread_sleep(MS_TO_TICK(10));
            }
        }
        else
        {
            /* Device not yet configured */
            tx_thread_sleep(MS_TO_TICK(10));
        }
    }
}
