/* --- Listing 1 --- */
/* PB12 = software CS for 23LC512. Park HIGH = chip deselected. */
#define SRAM_CS_HIGH() (GPIOB->BSRR = GPIO_BSRR_BS12)
#define SRAM_CS_LOW()  (GPIOB->BSRR = GPIO_BSRR_BR12)

/* 23LC512 instruction set we need for this lab:
 *   0x05 = RDMR  Read mode register
 *   0x01 = WRMR  Write mode register
 *   0x03 = READ  Read data byte(s) starting at 24-bit address
 *   0x02 = WRITE Write data byte(s) starting at 24-bit address
 */

static void sram_write(uint32_t addr, const uint8_t *buf, uint32_t len)
{
    uint8_t hdr[4];
    hdr[0] = 0x02;                        /* WRITE opcode */
    hdr[1] = (addr >> 16) & 0xFF;
    hdr[2] = (addr >> 8)  & 0xFF;
    hdr[3] = (addr >> 0)  & 0xFF;
    SRAM_CS_LOW();
    HAL_SPI_Transmit(&hspi3, hdr, 4, 100);
    HAL_SPI_Transmit(&hspi3, (uint8_t *)buf, len, 1000);
    SRAM_CS_HIGH();
}

static void sram_read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    uint8_t hdr[4];
    hdr[0] = 0x03;                        /* READ opcode */
    hdr[1] = (addr >> 16) & 0xFF;
    hdr[2] = (addr >> 8)  & 0xFF;
    hdr[3] = (addr >> 0)  & 0xFF;
    SRAM_CS_LOW();
    HAL_SPI_Transmit(&hspi3, hdr, 4, 100);
    HAL_SPI_Receive(&hspi3, buf, len, 1000);
    SRAM_CS_HIGH();
}

/* --- Listing 2 --- */
SRAM_CS_HIGH();    /* park CS deselected before first transaction */

const uint8_t test_vals[] = { 0x40, 0x00, 0x80 };
for (int i = 0; i < 3; i++) {
    uint8_t tx[2], rx[2];
    /* WRMR — write mode register */
    SRAM_CS_LOW();
    tx[0] = 0x01; tx[1] = test_vals[i];
    HAL_SPI_Transmit(&hspi3, tx, 2, 100);
    SRAM_CS_HIGH();

    /* RDMR — read mode register */
    SRAM_CS_LOW();
    tx[0] = 0x05; tx[1] = 0x00;
    HAL_SPI_TransmitReceive(&hspi3, tx, rx, 2, 100);
    SRAM_CS_HIGH();

    printf("WRMR<-0x%02X RDMR->0x%02X  %s\r\n",
           test_vals[i], rx[1],
           (rx[1] == test_vals[i]) ? "OK" : "MISMATCH");
}

/* --- Listing 3 --- */
#define SRAM_BYTES (64UL * 1024UL)
static uint8_t buf[256];

uint32_t errors = 0;
for (uint32_t addr = 0; addr < SRAM_BYTES; addr += sizeof(buf)) {
    /* fill buf with addr-derived pattern */
    for (uint32_t i = 0; i < sizeof(buf); i++)
        buf[i] = (uint8_t)((addr + i) & 0xFF);
    sram_write(addr, buf, sizeof(buf));
}
for (uint32_t addr = 0; addr < SRAM_BYTES; addr += sizeof(buf)) {
    sram_read(addr, buf, sizeof(buf));
    for (uint32_t i = 0; i < sizeof(buf); i++)
        if (buf[i] != (uint8_t)((addr + i) & 0xFF))
            errors++;
}
printf("23LC512 walking-pattern: %s (%lu errors over 64 KB)\r\n",
       errors == 0 ? "PASS" : "FAIL", (unsigned long)errors);
