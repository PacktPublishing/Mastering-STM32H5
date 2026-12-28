/* --- Listing 1 --- */
0x05, 0x01, /* Usage Page (Generic Desktop) */
0x09, 0x06, /* Usage (Keyboard) */
0xA1, 0x01, /* Collection (Application) */
0x05, 0x07, /* Usage Page (Key Codes) */
0x19, 0xE0, /* Usage Minimum (224) */
0x29, 0xE7, /* Usage Maximum (231) */
0x15, 0x00, /* Logical Minimum (0) */
0x25, 0x01, /* Logical Maximum (1) */
0x75, 0x01, /* Report Size (1) */
0x95, 0x08, /* Report Count (8) */
0x81, 0x02, /* Input (Data,Var,Abs) Modifier byte */
0x95, 0x01, /* Report Count (1) */
0x75, 0x08, /* Report Size (8) */
0x81, 0x01, /* Input (Const) Reserved byte */
0x95, 0x06, /* Report Count (6) */
0x75, 0x08, /* Report Size (8) */
0x15, 0x00, /* Logical Minimum (0) */
0x25, 0x65, /* Logical Maximum (101) */
0x05, 0x07, /* Usage Page (Key Codes) */
0x19, 0x00, /* Usage Minimum (0) */
0x29, 0x65, /* Usage Maximum (101) */
0x81, 0x00, /* Input (Data,Array) 6 key codes */

/* --- Listing 2 --- */
VOID usbx_hid_thread_entry(ULONG thread_input)
{
    UX_SLAVE_DEVICE *device;
    UX_SLAVE_CLASS_HID_EVENT hid_event;
    UX_PARAMETER_NOT_USED(thread_input);
    device = &_ux_system_slave->ux_system_slave_device;
    while (1)
    {
        if ((device->ux_slave_device_state
        == UX_DEVICE_CONFIGURED)
        && (hid_mouse != UX_NULL))
        {
            tx_thread_sleep(MS_TO_TICK(10));
            if (User_Button_State != 0U)
            {
                /* Key down: keycode 0x04 = 'a' */
                ux_utility_memory_set(&hid_event, 0,
                sizeof(UX_SLAVE_CLASS_HID_EVENT));
                hid_event
                .ux_device_class_hid_event_length = 8;
                hid_event
                .ux_device_class_hid_event_buffer[2]
                = 0x04;
                ux_device_class_hid_event_set(
                hid_mouse, &hid_event);
                tx_thread_sleep(MS_TO_TICK(50));
                /* Key up: empty report */
                ux_utility_memory_set(&hid_event, 0,
                sizeof(UX_SLAVE_CLASS_HID_EVENT));
                hid_event
                .ux_device_class_hid_event_length = 8;
                ux_device_class_hid_event_set(
                hid_mouse, &hid_event);
                User_Button_State = 0U;
            }
        }
        else
        {
            tx_thread_sleep(MS_TO_TICK(10));
        }
    }
}
