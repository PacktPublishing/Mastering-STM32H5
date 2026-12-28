/* --- Listing 1 --- */
/* In USER CODE BEGIN PD */
#define TRACE_BUF_SIZE 65536
/* In USER CODE BEGIN PV */
static UCHAR trace_buffer[TRACE_BUF_SIZE];
/* At the top of App_ThreadX_Init, INSIDE
USER CODE BEGIN App_ThreadX_MEM_POOL */
TX_BYTE_POOL *pool = (TX_BYTE_POOL *)memory_ptr;
CHAR *pointer;
UINT tstat = tx_trace_enable(trace_buffer,
TRACE_BUF_SIZE, 32);
printf("tx_trace_enable status=%u\r\n", tstat);
/* tstat should be 0 (TX_SUCCESS). If 255,
TX_ENABLE_EVENT_TRACE is not actually defined. */

/* --- Listing 2 --- */
dump binary memory <path> &trace_buffer[0] \
&trace_buffer[65536]
