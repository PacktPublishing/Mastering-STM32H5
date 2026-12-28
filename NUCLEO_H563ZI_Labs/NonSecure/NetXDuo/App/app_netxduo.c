/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    app_netxduo.c
  * @author  MCD Application Team
  * @brief   NetXDuo applicative file
  ******************************************************************************
    * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_netxduo.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "main.h"
#include "nx_stm32_eth_driver.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
#define ECHO_STACK_SIZE 16384
extern UCHAR udp_echo_stack[ECHO_STACK_SIZE];
extern UCHAR tcp_echo_stack[ECHO_STACK_SIZE];
extern UCHAR ntp_client_stack[ECHO_STACK_SIZE];
extern UCHAR http_server_stack[ECHO_STACK_SIZE];
extern TX_THREAD udp_echo_tcb;
extern TX_THREAD tcp_echo_tcb;
extern TX_THREAD ntp_client_tcb;
extern TX_THREAD http_server_tcb;
extern TX_MUTEX print_mutex;
NX_IP NetXDuoEthIpInstance;
NX_PACKET_POOL NxAppPool;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
static VOID udp_echo_entry(ULONG arg);
static VOID tcp_echo_entry(ULONG arg);
static VOID ntp_client_entry(ULONG arg);
static VOID http_server_entry(ULONG arg);
/* USER CODE END PFP */

/**
  * @brief  Application NetXDuo Initialization.
  * @param memory_ptr: memory pointer
  * @retval int
  */
UINT MX_NetXDuo_Init(VOID *memory_ptr)
{
  UINT ret = NX_SUCCESS;
  TX_BYTE_POOL *byte_pool = (TX_BYTE_POOL*)memory_ptr;

   /* USER CODE BEGIN App_NetXDuo_MEM_POOL */
  printf(">> NX_APP_PACKET_POOL_SIZE = %lu bytes (capacity ~%lu packets)\r\n",
         (unsigned long)NX_APP_PACKET_POOL_SIZE,
         (unsigned long)(NX_APP_PACKET_POOL_SIZE / (DEFAULT_PAYLOAD_SIZE + sizeof(NX_PACKET))));
  /* USER CODE END App_NetXDuo_MEM_POOL */
  /* USER CODE BEGIN 0 */

  /* USER CODE END 0 */

  /* USER CODE BEGIN MX_NetXDuo_Init */
  nx_ip_interface_physical_address_set(&NetXDuoEthIpInstance,
                                         0,
                                         0x00000080UL,
                                         0xE1112233UL,
                                         NX_FALSE);
  /* USER CODE END MX_NetXDuo_Init */

  return ret;
}

/* USER CODE BEGIN 1 */

/* ----- UDP echo server ----- */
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

        status = nx_udp_socket_receive(&udp_echo_socket, &packet, NX_WAIT_FOREVER);
        if (status != NX_SUCCESS) continue;

        nxd_udp_source_extract(packet, &src_ip, &src_port);
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("UDP RX %lu bytes from port %u\r\n",
               packet->nx_packet_length, src_port);
        tx_mutex_put(&print_mutex);

        status = nxd_udp_socket_send(&udp_echo_socket, packet, &src_ip, src_port);
        if (status != NX_SUCCESS) nx_packet_release(packet);
    }
}

static TX_SEMAPHORE tcp_listen_sem;

static VOID tcp_listen_callback(NX_TCP_SOCKET *socket_ptr, UINT port)
{
    (void)socket_ptr;
    (void)port;
    tx_semaphore_put(&tcp_listen_sem);
}

/* ----- TCP echo server ----- */
UCHAR tcp_echo_stack[ECHO_STACK_SIZE];
TX_THREAD tcp_echo_tcb;

static VOID tcp_echo_entry(ULONG arg)
{
    (void)arg;
    UINT status;

    static NX_TCP_SOCKET tcp_echo_socket;
    status = tx_semaphore_create(&tcp_listen_sem, "TCP Listen Sem", 0);
    if (status != TX_SUCCESS) Error_Handler();

    status = nx_tcp_socket_create(&NetXDuoEthIpInstance, &tcp_echo_socket,
                                  "TCP Echo", NX_IP_NORMAL,
                                  NX_FRAGMENT_OKAY, 0x80, 1024, NX_NULL, NX_NULL);
    if (status != NX_SUCCESS) Error_Handler();

    status = nx_tcp_server_socket_listen(&NetXDuoEthIpInstance, 7,
                                         &tcp_echo_socket, 5,
                                         tcp_listen_callback);
    if (status != NX_SUCCESS) Error_Handler();

    tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
    printf("TCP echo server listening on port 7 (callback mode)\r\n");
    tx_mutex_put(&print_mutex);

    while (1) {
        status = tx_semaphore_get(&tcp_listen_sem, TX_WAIT_FOREVER);
        if (status != TX_SUCCESS) continue;

        status = nx_tcp_server_socket_accept(&tcp_echo_socket, 2 * NX_IP_PERIODIC_RATE);
        if (status != NX_SUCCESS) {
            nx_tcp_server_socket_unaccept(&tcp_echo_socket);
            nx_tcp_server_socket_relisten(&NetXDuoEthIpInstance, 7, &tcp_echo_socket);
            continue;
        }

        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("TCP client connected\r\n");
        tx_mutex_put(&print_mutex);

        while (1) {
            NX_PACKET *rx_packet;
            NX_PACKET *tx_packet;
            static UCHAR buffer[DEFAULT_PAYLOAD_SIZE];
            ULONG bytes_copied;
            ULONG packet_len;

            status = nx_tcp_socket_receive(&tcp_echo_socket, &rx_packet, NX_WAIT_FOREVER);
            if (status != NX_SUCCESS) break;

            tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
            printf("TCP RX %lu bytes\r\n", rx_packet->nx_packet_length);
            tx_mutex_put(&print_mutex);

            nx_packet_length_get(rx_packet, &packet_len);
            if (packet_len > sizeof(buffer)) {
                nx_packet_release(rx_packet);
                continue;
            }
            status = nx_packet_data_extract_offset(rx_packet, 0,
                                                    buffer, sizeof(buffer),
                                                    &bytes_copied);
            nx_packet_release(rx_packet);
            if (status != NX_SUCCESS) continue;

            status = nx_packet_allocate(&NxAppPool, &tx_packet,
                                        NX_TCP_PACKET, NX_WAIT_FOREVER);
            if (status != NX_SUCCESS) continue;

            status = nx_packet_data_append(tx_packet, buffer, bytes_copied,
                                           &NxAppPool, NX_WAIT_FOREVER);
            if (status != NX_SUCCESS) {
                nx_packet_release(tx_packet);
                continue;
            }

            status = nx_tcp_socket_send(&tcp_echo_socket, tx_packet, NX_WAIT_FOREVER);
            if (status != NX_SUCCESS) nx_packet_release(tx_packet);
        }

        nx_tcp_socket_disconnect(&tcp_echo_socket, NX_NO_WAIT);
        nx_tcp_server_socket_unaccept(&tcp_echo_socket);
        nx_tcp_server_socket_relisten(&NetXDuoEthIpInstance, 7, &tcp_echo_socket);

        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("TCP client disconnected\r\n");
        tx_mutex_put(&print_mutex);
    }
}

/* ----- HTTP server (S12 lab — serves slim Mastering Series landing page) ----- */
UCHAR http_server_stack[ECHO_STACK_SIZE];
TX_THREAD http_server_tcb;
static TX_SEMAPHORE http_listen_sem;

static VOID http_listen_callback(NX_TCP_SOCKET *socket_ptr, UINT port)
{
    (void)socket_ptr;
    (void)port;
    tx_semaphore_put(&http_listen_sem);
}

#include "mastering_series_page.h"

static const char demo_page[] =
"<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
"<title>Hello from H563ZI</title></head><body>"
"<h1>Served by your STM32H563ZI</h1>"
"<p>NetX Duo TCP + raw-socket HTTP/1.0 \xe2\x80\x94 see vol1.md S12.x.</p>"
"</body></html>\r\n";
#define DEMO_PAGE_LEN (sizeof(demo_page) - 1)

#define HTTP_PAGE      mastering_series_page
#define HTTP_PAGE_LEN  MASTERING_SERIES_PAGE_LEN

static VOID http_server_entry(ULONG arg)
{
    (void)arg;
    UINT status;
    static NX_TCP_SOCKET http_socket;

    if (tx_semaphore_create(&http_listen_sem, "HTTP Listen Sem", 0) != TX_SUCCESS)
        Error_Handler();

    status = nx_tcp_socket_create(&NetXDuoEthIpInstance, &http_socket,
                                  "HTTP Server", NX_IP_NORMAL,
                                  NX_FRAGMENT_OKAY, 0x80, 4096, NX_NULL, NX_NULL);
    if (status != NX_SUCCESS) Error_Handler();

    status = nx_tcp_server_socket_listen(&NetXDuoEthIpInstance, 80,
                                         &http_socket, 5,
                                         http_listen_callback);
    if (status != NX_SUCCESS) Error_Handler();

    tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
    printf("HTTP server listening on port 80 (page %u bytes)\r\n",
           (unsigned)HTTP_PAGE_LEN);
    tx_mutex_put(&print_mutex);

    while (1) {
        if (tx_semaphore_get(&http_listen_sem, TX_WAIT_FOREVER) != TX_SUCCESS)
            continue;
        if (nx_tcp_server_socket_accept(&http_socket, 2 * NX_IP_PERIODIC_RATE)
            != NX_SUCCESS) {
            nx_tcp_server_socket_unaccept(&http_socket);
            nx_tcp_server_socket_relisten(&NetXDuoEthIpInstance, 80, &http_socket);
            continue;
        }

        NX_PACKET *rx_packet;
        status = nx_tcp_socket_receive(&http_socket, &rx_packet, NX_IP_PERIODIC_RATE);
        if (status == NX_SUCCESS) {
            tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
            printf("HTTP request %lu bytes\r\n", rx_packet->nx_packet_length);
            tx_mutex_put(&print_mutex);
            nx_packet_release(rx_packet);
        }

        char hdr[160];
        int hlen = snprintf(hdr, sizeof(hdr),
            "HTTP/1.0 200 OK\r\n"
            "Content-Type: text/html; charset=utf-8\r\n"
            "Content-Length: %u\r\n"
            "Connection: close\r\n"
            "Server: NetX-Duo-on-H563ZI\r\n"
            "\r\n",
            (unsigned)HTTP_PAGE_LEN);

        NX_PACKET *tx_packet;
        if (nx_packet_allocate(&NxAppPool, &tx_packet, NX_TCP_PACKET,
                               NX_WAIT_FOREVER) == NX_SUCCESS) {
            if (nx_packet_data_append(tx_packet, hdr, hlen, &NxAppPool,
                                      NX_WAIT_FOREVER) == NX_SUCCESS &&
                nx_packet_data_append(tx_packet, (void *)HTTP_PAGE,
                                      HTTP_PAGE_LEN, &NxAppPool,
                                      NX_WAIT_FOREVER) == NX_SUCCESS) {
                if (nx_tcp_socket_send(&http_socket, tx_packet,
                                       2 * NX_IP_PERIODIC_RATE) != NX_SUCCESS)
                    nx_packet_release(tx_packet);
            } else {
                nx_packet_release(tx_packet);
            }
        }

        nx_tcp_socket_disconnect(&http_socket, NX_IP_PERIODIC_RATE);
        nx_tcp_server_socket_unaccept(&http_socket);
        nx_tcp_server_socket_relisten(&NetXDuoEthIpInstance, 80, &http_socket);
    }
}

/* ----- NTP client (SNTPv4 per RFC 5905) ----- */

#define NTP_SERVER_IP        IP_ADDRESS(192, 168, 100, 230)
#define NTP_SERVER_PORT      123
#define NTP_SYNC_INTERVAL_S  5

#define NTP_TO_UNIX_OFFSET   2208988800UL

UCHAR ntp_client_stack[ECHO_STACK_SIZE];
TX_THREAD ntp_client_tcb;
static NX_UDP_SOCKET ntp_client_socket;

static void format_utc(uint32_t unix_ts, char *buf, size_t buflen)
{
    uint32_t days = unix_ts / 86400UL;
    uint32_t sod  = unix_ts % 86400UL;
    uint32_t hh   = sod / 3600;
    uint32_t mm   = (sod % 3600) / 60;
    uint32_t ss   = sod % 60;

    int32_t z = (int32_t)days + 719468;
    int32_t era = (z >= 0 ? z : z - 146096) / 146097;
    uint32_t doe = (uint32_t)(z - era * 146097);
    uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int32_t y = (int32_t)yoe + era * 400;
    uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    uint32_t mp = (5 * doy + 2) / 153;
    uint32_t d = doy - (153 * mp + 2) / 5 + 1;
    uint32_t m = mp < 10 ? mp + 3 : mp - 9;
    if (m <= 2) y += 1;

    snprintf(buf, buflen, "%04ld-%02lu-%02lu %02lu:%02lu:%02lu UTC",
             (long)y, (unsigned long)m, (unsigned long)d,
             (unsigned long)hh, (unsigned long)mm, (unsigned long)ss);
}

static VOID ntp_client_entry(ULONG arg)
{
    (void)arg;
    UINT status;

    status = nx_udp_socket_create(&NetXDuoEthIpInstance, &ntp_client_socket,
                                  "NTP Client", NX_IP_NORMAL,
                                  NX_FRAGMENT_OKAY, 0x80, 8);
    if (status != NX_SUCCESS) Error_Handler();

    status = nx_udp_socket_bind(&ntp_client_socket, NX_ANY_PORT, NX_WAIT_FOREVER);
    if (status != NX_SUCCESS) Error_Handler();

    tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
    printf("NTP client starting (server 192.168.100.230:123, interval %ds)\r\n",
           NTP_SYNC_INTERVAL_S);
    tx_mutex_put(&print_mutex);

    while (1) {
        NX_PACKET *tx_packet;
        NX_PACKET *rx_packet;
        UCHAR ntp_req[48] = {0};
        UCHAR ntp_resp[48] = {0};
        ULONG bytes_copied;

        while (nx_udp_socket_receive(&ntp_client_socket, &rx_packet, NX_NO_WAIT) == NX_SUCCESS) {
            nx_packet_release(rx_packet);
        }

        ntp_req[0] = 0x23;

        status = nx_packet_allocate(&NxAppPool, &tx_packet,
                                    NX_UDP_PACKET, NX_WAIT_FOREVER);
        if (status != NX_SUCCESS) {
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * NX_IP_PERIODIC_RATE);
            continue;
        }
        status = nx_packet_data_append(tx_packet, ntp_req, sizeof(ntp_req),
                                       &NxAppPool, NX_WAIT_FOREVER);
        if (status != NX_SUCCESS) {
            nx_packet_release(tx_packet);
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * NX_IP_PERIODIC_RATE);
            continue;
        }

        status = nx_udp_socket_send(&ntp_client_socket, tx_packet,
                                    NTP_SERVER_IP, NTP_SERVER_PORT);
        if (status != NX_SUCCESS) {
            nx_packet_release(tx_packet);
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * NX_IP_PERIODIC_RATE);
            continue;
        }

        status = nx_udp_socket_receive(&ntp_client_socket, &rx_packet,
                                       2 * NX_IP_PERIODIC_RATE);
        if (status != NX_SUCCESS) {
            tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
            printf("NTP: no reply (status=0x%02X)\r\n", status);
            tx_mutex_put(&print_mutex);
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * NX_IP_PERIODIC_RATE);
            continue;
        }

        {
            ULONG packet_len = 0;
            nx_packet_length_get(rx_packet, &packet_len);
            if (packet_len < 48 || packet_len > sizeof(ntp_resp)) {
                nx_packet_release(rx_packet);
                tx_thread_sleep(NTP_SYNC_INTERVAL_S * NX_IP_PERIODIC_RATE);
                continue;
            }
        }
        status = nx_packet_data_extract_offset(rx_packet, 0,
                                                ntp_resp, sizeof(ntp_resp),
                                                &bytes_copied);
        nx_packet_release(rx_packet);
        if (status != NX_SUCCESS || bytes_copied < 48) {
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * NX_IP_PERIODIC_RATE);
            continue;
        }

        uint32_t ntp_seconds =
              ((uint32_t)ntp_resp[40] << 24)
            | ((uint32_t)ntp_resp[41] << 16)
            | ((uint32_t)ntp_resp[42] <<  8)
            | ((uint32_t)ntp_resp[43]);

        uint32_t unix_ts = ntp_seconds - NTP_TO_UNIX_OFFSET;

        char timebuf[32];
        format_utc(unix_ts, timebuf, sizeof(timebuf));

        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("NTP sync: %s  (unix_ts=%lu)\r\n",
               timebuf, (unsigned long)unix_ts);
        tx_mutex_put(&print_mutex);

        tx_thread_sleep(NTP_SYNC_INTERVAL_S * TX_TIMER_TICKS_PER_SECOND);
    }
}
/* USER CODE END 1 */
