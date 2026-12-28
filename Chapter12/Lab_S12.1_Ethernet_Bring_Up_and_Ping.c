/* --- Listing 1 --- */
/* USER CODE BEGIN NX_ConfigurationDefines */
#define NX_IP_ADDR IP_ADDRESS(192, 168, 1, 100)
#define NX_IP_MASK IP_ADDRESS(255, 255, 255, 0)
#define NX_IP_GATEWAY IP_ADDRESS(192, 168, 1, 1)
/* USER CODE END NX_ConfigurationDefines */
/* USER CODE BEGIN Nx_Thread_Entry_1 */
/* Block until the PHY reports link up and DHCP-free IP is assigned. */
ULONG actual_status = 0;
UINT status = nx_ip_interface_status_check(&NetXDuoEthIpInstance,
0, NX_IP_LINK_ENABLED,
&actual_status, NX_WAIT_FOREVER);
if (status != NX_SUCCESS) Error_Handler();
/* Link is up — print IP and turn on green LED. */
ULONG ip, mask;
nx_ip_address_get(&NetXDuoEthIpInstance, &ip, &mask);
printf("NetX Duo up, IP=%lu.%lu.%lu.%lu\r\n",
(ip >> 24) & 0xFF, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF);
HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET); /* green LED */
/* Supervisor loop: watch for link down, toggle LED, yield CPU. */
UINT last_link = NX_TRUE;
while (1) {
    nx_ip_interface_status_check(&NetXDuoEthIpInstance, 0, NX_IP_LINK_ENABLED,
    &actual_status, 10); /* 10-tick poll */
    UINT link = (actual_status & NX_IP_LINK_ENABLED) ? NX_TRUE : NX_FALSE;
    if (link != last_link) {
        printf(link ? "Link UP\r\n" : "Link DOWN\r\n");
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0,
        link ? GPIO_PIN_SET : GPIO_PIN_RESET);
        last_link = link;
    }
    tx_thread_sleep(50); /* 500 ms poll */
}
/* USER CODE END Nx_Thread_Entry_1 */
