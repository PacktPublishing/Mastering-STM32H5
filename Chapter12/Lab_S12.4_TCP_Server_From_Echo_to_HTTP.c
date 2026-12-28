/* --- Listing 1 --- */
#undef  TX_APP_MEM_POOL_SIZE
#define TX_APP_MEM_POOL_SIZE 65536
#undef  NX_APP_MEM_POOL_SIZE
#define NX_APP_MEM_POOL_SIZE 131072

/* --- Listing 2 --- */
#undef NX_APP_PACKET_POOL_SIZE
#define NX_APP_PACKET_POOL_SIZE   ((DEFAULT_PAYLOAD_SIZE + sizeof(NX_PACKET)) * 64)
#undef NX_APP_THREAD_STACK_SIZE
#define NX_APP_THREAD_STACK_SIZE  4096
#undef Nx_IP_INSTANCE_THREAD_SIZE
#define Nx_IP_INSTANCE_THREAD_SIZE 4096

/* --- Listing 3 --- */
#define ECHO_STACK_SIZE 16384

/* --- Listing 4 --- */
/* USER CODE BEGIN PV — add to existing block */
extern UCHAR http_server_stack[ECHO_STACK_SIZE];
extern TX_THREAD http_server_tcb;
/* USER CODE END PV */

/* USER CODE BEGIN PFP — add to existing block */
static VOID http_server_entry(ULONG arg);
/* USER CODE END PFP */

/* --- Listing 5 --- */
status = tx_thread_create(&http_server_tcb, "HTTP Server",
                          http_server_entry, 0,
                          http_server_stack, ECHO_STACK_SIZE,
                          15, 15, TX_NO_TIME_SLICE, TX_AUTO_START);
if (status != TX_SUCCESS) {
    printf("HTTP thread create failed, status=0x%02X\r\n", status);
}

/* --- Listing 6 --- */
/* USER CODE BEGIN 1 */

static const char demo_page[] =
"<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
"<title>Hello from H563ZI</title></head><body>"
"<h1>Served by your STM32H563ZI</h1>"
"<p>NetX Duo TCP + raw-socket HTTP/1.0.</p>"
"</body></html>\r\n";
#define DEMO_PAGE_LEN (sizeof(demo_page) - 1)

#define HTTP_PAGE      demo_page
#define HTTP_PAGE_LEN  DEMO_PAGE_LEN

UCHAR http_server_stack[ECHO_STACK_SIZE];
TX_THREAD http_server_tcb;
static TX_SEMAPHORE http_listen_sem;

static VOID http_listen_callback(NX_TCP_SOCKET *socket_ptr, UINT port)
{
    (void)socket_ptr;
    (void)port;
    tx_semaphore_put(&http_listen_sem);
}

static VOID http_server_entry(ULONG arg)
{
    (void)arg;
    UINT status;
    static NX_TCP_SOCKET http_socket;

    if (tx_semaphore_create(&http_listen_sem, "HTTP Listen Sem", 0)
        != TX_SUCCESS) Error_Handler();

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

        /* Drain the request — we don't actually parse it, every URL gets
         * the same page. We do release the rx packet immediately. */
        NX_PACKET *rx_packet;
        status = nx_tcp_socket_receive(&http_socket, &rx_packet,
                                       NX_IP_PERIODIC_RATE);
        if (status == NX_SUCCESS) nx_packet_release(rx_packet);

        /* Build response: status line + headers + body. The Content-Length
         * header lets the client know exactly how many bytes to read; with
         * Connection: close we don't need chunked encoding. */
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

        /* Teardown — relisten for the next client */
        nx_tcp_socket_disconnect(&http_socket, NX_IP_PERIODIC_RATE);
        nx_tcp_server_socket_unaccept(&http_socket);
        nx_tcp_server_socket_relisten(&NetXDuoEthIpInstance, 80, &http_socket);
    }
}
/* USER CODE END 1 */

/* --- Listing 7 --- */
#include "mastering_series_page.h"
...
#define HTTP_PAGE      mastering_series_page
#define HTTP_PAGE_LEN  MASTERING_SERIES_PAGE_LEN
