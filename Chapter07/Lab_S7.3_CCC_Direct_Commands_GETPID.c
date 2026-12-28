/* --- Listing 1 --- */
#define DIRECT_GETPID 0x8DU

static I3C_CCCTypeDef  ccc_list[1];      /* .bss — runtime initialised below */
static uint32_t        ccc_ctrl_buf[8];
static uint8_t         pid_rx[6];
static I3C_XferTypeDef ccc_xfer;

/* Build the single-element CCC list at runtime. Static initialisers can
 * inflate .data and (depending on linker layout) push the main stack
 * into a region MSPLIM rejects (addendum §STACK-1). Keep statics
 * zero-init (.bss) and fill at runtime. */
ccc_list[0].TargetAddr     = TARGET1_DYN_ADDR;
ccc_list[0].CCC            = DIRECT_GETPID;
ccc_list[0].CCCBuf.pBuffer = pid_rx;
ccc_list[0].CCCBuf.Size    = 6;
ccc_list[0].Direction      = LL_I3C_DIRECTION_READ;

ccc_xfer.CtrlBuf.pBuffer = ccc_ctrl_buf;
ccc_xfer.CtrlBuf.Size    = sizeof(ccc_ctrl_buf);
ccc_xfer.RxBuf.pBuffer   = pid_rx;
ccc_xfer.RxBuf.Size      = 6;

HAL_I3C_AddDescToFrame(&hi3c1, ccc_list, NULL, &ccc_xfer, 1,
    I3C_DIRECT_WITHOUT_DEFBYTE_RESTART);

i3c_done = 0;
HAL_StatusTypeDef ccc_rc = HAL_I3C_Ctrl_ReceiveCCC_IT(&hi3c1, &ccc_xfer);

/* Same Status-FIFO drain pattern as S7.1 / S7.2 — the H5 HAL controller
 * RX/CCC ISR has the same SR-not-drained bug. Without this drain the
 * peripheral parks and the completion callback never fires. */
uint32_t t0_ccc = HAL_GetTick();
while (i3c_done == 0 && (HAL_GetTick() - t0_ccc) < 1000) {
    while ((I3C1->EVR & 0x0008) != 0) { (void)I3C1->SR; }
}

/* Compare against the PID the controller captured during ENTDAA. The H5
 * stores byte 0 received (PID MSB) at bits 0..7 of TARGET_BCR_DCR_PID.
 * GETPID returns bytes in the same wire order (MSB first), so to extract
 * the expected sequence we walk i = 0..5 and shift by i*8. */
uint8_t expected[6];
for (int i = 0; i < 6; i++) {
    expected[i] = (uint8_t)((TargetDesc1.TARGET_BCR_DCR_PID >> (8 * i)) & 0xFF);
}
int match = (memcmp(pid_rx, expected, 6) == 0);

printf("GETPID submit rc=0x%02X done=%u  result: %02X %02X %02X %02X %02X %02X  expect: %02X %02X %02X %02X %02X %02X  match=%c\r\n",
    ccc_rc, (unsigned)i3c_done,
    pid_rx[0],   pid_rx[1],   pid_rx[2],   pid_rx[3],   pid_rx[4],   pid_rx[5],
    expected[0], expected[1], expected[2], expected[3], expected[4], expected[5],
    match ? 'Y' : 'n');
