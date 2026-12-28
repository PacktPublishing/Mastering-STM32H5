/* --- Listing 1 --- */
Offset Size Field Client-mode value
------ ---- --------------- ---------------------------------
0 1 LI / VN / Mode 0x23 (LI=0, VN=4, Mode=3=client)
1 1 Stratum 0
2 1 Poll 0
3 1 Precision 0
4-7 4 Root delay 0
8-11 4 Root dispersion 0
12-15 4 Reference ID 0
16-23 8 Reference ts 0
24-31 8 Originate ts 0
32-39 8 Receive ts 0
40-47 8 Transmit ts 0 (client can also set "now")

/* --- Listing 2 --- */
#!/usr/bin/env python3
"""fake_ntp_server.py — Minimal SNTPv4 server for embedded bench testing.
Listens on UDP port 123 and responds to NTP client requests with
the host's current system time, encoded per RFC 5905.
Usage: sudo python3 fake_ntp_server.py
"""
import socket, struct, time, sys
NTP_UNIX_OFFSET = 2208988800
LISTEN_ADDR = ("0.0.0.0", 123)
def build_response(request):
now = time.time()
ntp_seconds = int(now) + NTP_UNIX_OFFSET
ntp_fraction = int((now - int(now)) * (2**32))
originate = request[40:48] if len(request) >= 48 else b"\x00" * 8
return struct.pack(
">B B b b I I 4s Q 8s Q Q",
0x24, # LI=0, VN=4, Mode=4 (server)
1, 6, -20, # Stratum, Poll, Precision
0, 0, # Root delay, dispersion
b"MACS", # Reference ID
(ntp_seconds << 32) | ntp_fraction, # Reference ts
originate, # Originate ts
(ntp_seconds << 32) | ntp_fraction, # Receive ts
(ntp_seconds << 32) | ntp_fraction, # Transmit ts
)
def main():
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
try: sock.bind(LISTEN_ADDR)
except PermissionError:
print("Error: cannot bind to port 123. Run with sudo.", file=sys.stderr)
sys.exit(1)
print(f"Fake NTP server listening on UDP {LISTEN_ADDR[0]}:{LISTEN_ADDR[1]}")
while True:
try:
req, client = sock.recvfrom(1024)
sock.sendto(build_response(req), client)
local = time.strftime("%Y-%m-%d %H:%M:%S", time.localtime())
print(f"[{local}] served {client[0]}:{client[1]}")
except KeyboardInterrupt:
print("\nShutting down."); break
if __name__ == "__main__":
main()

/* --- Listing 3 --- */
sudo python3 fake_ntp_server.py

/* --- Listing 4 --- */
extern UCHAR ntp_client_stack[ECHO_STACK_SIZE];
extern TX_THREAD ntp_client_tcb;

/* --- Listing 5 --- */
static VOID ntp_client_entry(ULONG arg);

/* --- Listing 6 --- */
/* Start the NTP client thread */
status = tx_thread_create(&ntp_client_tcb, "NTP Client",
ntp_client_entry, 0,
ntp_client_stack, ECHO_STACK_SIZE,
15, 15, TX_NO_TIME_SLICE, TX_AUTO_START);
if (status != TX_SUCCESS) {
    printf("NTP thread create failed, status=0x%02X\r\n", status);
}

/* --- Listing 7 --- */
/* ----- NTP client (SNTPv4 per RFC 5905) ----- */
#define NTP_SERVER_IP IP_ADDRESS(192, 168, 100, 230)
#define NTP_SERVER_PORT 123
#define NTP_SYNC_INTERVAL_S 5
#define NTP_TO_UNIX_OFFSET 2208988800UL
UCHAR ntp_client_stack[ECHO_STACK_SIZE];
TX_THREAD ntp_client_tcb;
static NX_UDP_SOCKET ntp_client_socket;
/* Format a Unix timestamp as "YYYY-MM-DD HH:MM:SS UTC" into buf.
* Uses the civil-from-days algorithm (Howard Hinnant, public domain). */
static void format_utc(uint32_t unix_ts, char *buf, size_t buflen)
{
    uint32_t days = unix_ts / 86400UL;
    uint32_t sod = unix_ts % 86400UL;
    uint32_t hh = sod / 3600;
    uint32_t mm = (sod % 3600) / 60;
    uint32_t ss = sod % 60;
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
    status = nx_udp_socket_bind(&ntp_client_socket, NX_ANY_PORT,
    NX_WAIT_FOREVER);
    if (status != NX_SUCCESS) Error_Handler();
    tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
    printf("NTP client starting (server 192.168.100.230:123, "
    "interval %ds)\r\n", NTP_SYNC_INTERVAL_S);
    tx_mutex_put(&print_mutex);
    while (1) {
        NX_PACKET *tx_packet, *rx_packet;
        UCHAR ntp_req[48] = {0};
        UCHAR ntp_resp[48] = {0};
        ULONG bytes_copied;
        /* Drain stale packets queued on the socket */
        while (nx_udp_socket_receive(&ntp_client_socket, &rx_packet,
        NX_NO_WAIT) == NX_SUCCESS) {
            nx_packet_release(rx_packet);
        }
        /* SNTPv4 client request: LI=0 VN=4 Mode=3 -> 0x23 */
        ntp_req[0] = 0x23;
        /* Allocate a TX packet and append the request */
        status = nx_packet_allocate(&NxAppPool, &tx_packet,
        NX_UDP_PACKET, NX_WAIT_FOREVER);
        if (status != NX_SUCCESS) {
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * TX_TIMER_TICKS_PER_SECOND);
            continue;
        }
        status = nx_packet_data_append(tx_packet, ntp_req, sizeof(ntp_req),
        &NxAppPool, NX_WAIT_FOREVER);
        if (status != NX_SUCCESS) {
            nx_packet_release(tx_packet);
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * TX_TIMER_TICKS_PER_SECOND);
            continue;
        }
        /* Send to the NTP server */
        status = nx_udp_socket_send(&ntp_client_socket, tx_packet,
        NTP_SERVER_IP, NTP_SERVER_PORT);
        if (status != NX_SUCCESS) {
            nx_packet_release(tx_packet);
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * TX_TIMER_TICKS_PER_SECOND);
            continue;
        }
        /* Wait up to 2 seconds for the reply */
        status = nx_udp_socket_receive(&ntp_client_socket, &rx_packet,
        2 * TX_TIMER_TICKS_PER_SECOND);
        if (status != NX_SUCCESS) {
            tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
            printf("NTP: no reply (status=0x%02X)\r\n", status);
            tx_mutex_put(&print_mutex);
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * TX_TIMER_TICKS_PER_SECOND);
            continue;
        }
        /* Two-call extract pattern: ask the packet how long it is, then
         * copy with an explicit size bound. The single-call alternative
         * `nx_packet_data_retrieve(rx, ntp_resp, &bytes_copied)` looks
         * tempting and shorter — but it has no buffer-size argument and
         * silently writes past the end of `ntp_resp` when the response
         * is larger than 48 bytes, corrupting the surrounding stack
         * frame. `nx_packet_data_extract_offset` takes the buffer size
         * as its fourth argument and refuses to overflow. */
        ULONG packet_len = 0;
        nx_packet_length_get(rx_packet, &packet_len);
        if (packet_len < 48 || packet_len > sizeof(ntp_resp)) {
            nx_packet_release(rx_packet);
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * TX_TIMER_TICKS_PER_SECOND);
            continue;
        }
        status = nx_packet_data_extract_offset(rx_packet, 0,
                                                ntp_resp, sizeof(ntp_resp),
                                                &bytes_copied);
        nx_packet_release(rx_packet);
        if (status != NX_SUCCESS || bytes_copied < 48) {
            tx_thread_sleep(NTP_SYNC_INTERVAL_S * TX_TIMER_TICKS_PER_SECOND);
            continue;
        }
        /* Extract transmit timestamp (bytes 40..47), big-endian u32 seconds */
        uint32_t ntp_seconds =
        ((uint32_t)ntp_resp[40] << 24)
        | ((uint32_t)ntp_resp[41] << 16)
        | ((uint32_t)ntp_resp[42] << 8)
        | ((uint32_t)ntp_resp[43]);
        uint32_t unix_ts = ntp_seconds - NTP_TO_UNIX_OFFSET;
        char timebuf[32];
        format_utc(unix_ts, timebuf, sizeof(timebuf));
        tx_mutex_get(&print_mutex, TX_WAIT_FOREVER);
        printf("NTP sync: %s (unix_ts=%lu)\r\n",
        timebuf, (unsigned long)unix_ts);
        tx_mutex_put(&print_mutex);
        tx_thread_sleep(NTP_SYNC_INTERVAL_S * TX_TIMER_TICKS_PER_SECOND);
    }
}
