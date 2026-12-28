/* --- Listing 1 --- */
/* At the bottom of app_netxduo.h */
/* USER CODE BEGIN 1 */
#undef NX_APP_PACKET_POOL_SIZE
#define NX_APP_PACKET_POOL_SIZE \
((DEFAULT_PAYLOAD_SIZE + sizeof(NX_PACKET)) * 32)
/* USER CODE END 1 */

/* --- Listing 2 --- */
/* In app_azure_rtos_config.h */
/* USER CODE BEGIN EC */
#undef TX_APP_MEM_POOL_SIZE
#define TX_APP_MEM_POOL_SIZE 65536
#undef NX_APP_MEM_POOL_SIZE
#define NX_APP_MEM_POOL_SIZE 65536
/* USER CODE END EC */

/* --- Listing 3 --- */
/* In app_netxduo.c */
/* USER CODE BEGIN PV */
extern TX_MUTEX print_mutex;
/* USER CODE END PV */

/* --- Listing 4 --- */
/* USER CODE BEGIN 1 */
#define ECHO_STACK_SIZE 4096
UCHAR udp_echo_stack[ECHO_STACK_SIZE];
TX_THREAD udp_echo_tcb;
static NX_UDP_SOCKET udp_echo_socket;
static VOID udp_echo_entry(ULONG arg)
{
    (void)arg;
    UINT status;
    status = nx_udp_socket_create(&NetXDuoEthIpInstance, &udp_echo_socket,
    "UDP Echo", NX_IP_NORMAL,
    NX_FRAGMENT_OKAY, 0x80, 32);
    if (status != NX_SUCCESS) Error_Handler();
    status = nx_udp_socket_bind(&udp_echo_socket, 7, NX_WAIT_FOREVER);
    if (status != NX_SUCCESS) Error_Handler();
    tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
    printf("UDP echo server listening on port 7\r\n");
    tx_mutex_put(&print_mutex);
    while (1) {
        NX_PACKET *packet;
        NXD_ADDRESS src_ip;
        UINT src_port;
        status = nx_udp_socket_receive(&udp_echo_socket, &packet,
        NX_WAIT_FOREVER);
        if (status != NX_SUCCESS) continue;
        nxd_udp_source_extract(packet, &src_ip, &src_port);
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("UDP RX %lu bytes from port %u\r\n",
        packet->nx_packet_length, src_port);
        tx_mutex_put(&print_mutex);
        /* Echo the packet back — NetX takes ownership on success */
        status = nxd_udp_socket_send(&udp_echo_socket, packet,
        &src_ip, src_port);
        if (status != NX_SUCCESS) nx_packet_release(packet);
    }
}
/* USER CODE END 1 */

/* --- Listing 5 --- */
/* USER CODE BEGIN PV */
#define ECHO_STACK_SIZE 4096
extern UCHAR udp_echo_stack[ECHO_STACK_SIZE];
extern TX_THREAD udp_echo_tcb;
extern TX_MUTEX print_mutex;
/* USER CODE END PV */

/* --- Listing 6 --- */
/* USER CODE BEGIN PFP */
static VOID udp_echo_entry(ULONG arg);
/* USER CODE END PFP */

/* --- Listing 7 --- */
/* Start the UDP echo thread */
status = tx_thread_create(&udp_echo_tcb, "UDP Echo",
udp_echo_entry, 0,
udp_echo_stack, ECHO_STACK_SIZE,
15, 15, TX_NO_TIME_SLICE, TX_AUTO_START);
if (status != TX_SUCCESS) {
    printf("UDP thread create failed, status=0x%02X\r\n", status);
}

/* --- Listing 8 --- */
echo 'Hello UDP' | nc -u -w1 192.168.100.10 7

/* --- Listing 9 --- */
$c = New-Object System.Net.Sockets.UdpClient
$c.Connect("192.168.100.10", 7)
$c.Send([Text.Encoding]::ASCII.GetBytes("Hello UDP"), 9)
$c.ReceiveAsync().Result.Buffer | ForEach-Object { [char]$_ } | Join-String
