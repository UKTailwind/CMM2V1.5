/***********************************************************************************************************************
CMM2 MMBasic

sdio_stm32.c: the SD card in 4-bit SD mode on SDMMC1 (docs/G3_SDIO_Plan.md)

The protocol is the PicoMite's misc/SDIO.c (PicoMite a23b7fb, written from the SD Physical Layer Simplified
Specification), with its PIO programs and software CRCs replaced by the H743's SDMMC1, which makes the clock, sends
the commands, checks and makes every CRC, and waits for the card's busy signal. In outline:

  Pins    PC8-PC11 D0-D3, PC12 CLK, PD2 CMD: alternate function 12. Card detect (PD3) and write protect (PH12) are
          as for SPI, the same socket. (The microSD test rig has its card detect the other way round and no write
          protect switch: OPTION SDIO TEST CD INVERT turns card detect over and ignores write protect.)
  Clock   SDMMC1's kernel clock: PLL1Q or PLL2R, whichever gives the card the faster clock up to 50 MHz (sdmmc_start):
          PLL1Q on a G3 (48 MHz), PLL2R on a G1 (200 MHz, 50 MHz at CLKDIV 2). 400 kHz to start; then 50 MHz or less
          for a card switched to High Speed, 25 MHz or less for one that is not, and slower steps after repeated CRC
          errors.
  Data    moved by the processor through the FIFO, not by the IDMA, with hardware flow control on: if the processor
          is held up, SDMMC_CK stops and the card waits, so nothing overruns. No cache maintenance, and any buffer
          will do (the IDMA reaches only the AXI SRAM, the SDRAM and the QSPI, not the DTCM or the D2 RAM).
  Reads   CMD17 for one sector; CMD18 and CMD12 for more. (SDIO.c's read left open between calls is not done.)
  Writes  CMD24; or ACMD23, CMD25 and CMD12. Then CMD13 until the card is ready again.
  Errors  up to four tries. A transfer that fails with a CRC error three times running, or the eighth CRC error in
          256 good transfers, slows the clock a step. (Not sooner: in High Speed mode a hand-wired card was worse,
          not better, slower; see sdio_slower.) The transfers are started with the command (CMDTRANS), never with DTEN, which keeps clear of
          ES0392 2.8.4 on a revision Y chip.

sdio_detect, at the start, tells a board with the card on SDMMC1 by the card's pull-ups on PC9 and PC10.
OPTION SDIO TEST is a development command (sdio_test, at the end).
***********************************************************************************************************************/
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "sdio_stm32.h"

int SDIOcard;
int sdio_cd_invert;
struct sdio_info_s sdio_info;

extern volatile BYTE SDCardStat;
extern volatile int diskcheckrate;

#define SDX SDMMC1

/* errors (internal) */
#define E_TIMEOUT -1
#define E_CRC -2
#define E_RESP -3
#define E_CARD -4

/* response types */
#define R_NONE 0
#define R_48 1                                  /* 48 bits, CRC and command index checked (R1, R1b, R6, R7) */
#define R_48RAW 2                               /* 48 bits, nothing checked (R3) */
#define R_136 3                                 /* 136 bits (R2: CID, CSD) */

#define R1_ERRORS 0xE4380000u                   /* R1 card status bits that mean the command just sent has failed */
#define SDIO_SLOWEST 8                          /* the slowest data clock tried: CLKDIV 8, kernel / 16 (3 MHz) */

#define CMD_FLAGS (SDMMC_ICR_CCRCFAILC | SDMMC_ICR_CTIMEOUTC | SDMMC_ICR_CMDRENDC | SDMMC_ICR_CMDSENTC | \
                   SDMMC_ICR_BUSYD0ENDC)
#define ALL_FLAGS (CMD_FLAGS | SDMMC_ICR_DCRCFAILC | SDMMC_ICR_DTIMEOUTC | SDMMC_ICR_TXUNDERRC | SDMMC_ICR_RXOVERRC | \
                   SDMMC_ICR_DATAENDC | SDMMC_ICR_DHOLDC | SDMMC_ICR_DBCKENDC | SDMMC_ICR_DABORTC | \
                   SDMMC_ICR_SDIOITC | SDMMC_ICR_ACKFAILC | SDMMC_ICR_ACKTIMEOUTC | SDMMC_ICR_VSWENDC | \
                   SDMMC_ICR_CKSTOPC | SDMMC_ICR_IDMATEC | SDMMC_ICR_IDMABTCC)
#define DATA_ERRORS (SDMMC_STA_DCRCFAIL | SDMMC_STA_DTIMEOUT | SDMMC_STA_RXOVERR | SDMMC_STA_TXUNDERR | SDMMC_STA_DABORT)

static uint32_t card_rca, card_ocr;
static uint8_t card_csd[16], card_cid[16];
static uint8_t card_type;
static uint8_t crc_since;                       /* CRC errors since the clock was chosen, or 256 good transfers */
static uint8_t good_since;                      /* good transfers, counted to 256 */
#define RA_N 8                                  /* the read-ahead (sdio_disk_read): sectors at a time */
static uint32_t ra_buf[RA_N * 128];             /* the sectors it holds: ra_count of them from ra_first */
static uint32_t ra_first, ra_count, ra_next = 0xFFFFFFFFu, card_secs;   /* ra_next: after the last read */
static uint8_t calibrating;                     /* errors are expected, and not counted */
static uint8_t pad_speed = GPIO_SPEED_FREQ_MEDIUM;  /* CMD and D0-D3's speed: OPTION SDIO TEST PADS */
static uint8_t clk_speed = GPIO_SPEED_FREQ_MEDIUM;  /* CLK's speed: OPTION SDIO TEST PADS n, clk */
static uint8_t hs_allowed = 1;                  /* 0: the card is left at Default Speed (OPTION SDIO TEST HS) */
static uint8_t cmd_hold = 1;                    /* 1: CMD driven high between commands (OPTION SDIO TEST CMDHI) */
static uint8_t rx_dlyb = 0;                     /* 1: data sampled with the delay block's clock (OPTION SDIO TEST RXCLK) */
static uint8_t rx_sel, rx_unit;                 /* its phase (0-12) and unit delay (0-127) */
static uint8_t ker_sel = 0;                     /* the kernel clock: 0 the faster card clock, 1 PLL1Q, 2 PLL2R (TEST KER) */
static uint8_t clock_fixed = 0;                 /* 1: OPTION SDIO TEST CLOCK chose the clock; no slowing until a mount */
static uint32_t tmpblk[128];                    /* 512 bytes, for the driver's own reads */
#define TMP ((uint8_t *)tmpblk)

#define COUNT(x)              \
    do                        \
    {                         \
        if (!calibrating)     \
            sdio_info.x++;    \
    } while (0)

/*----------------------------------------------------------------------------------------------------------------------
 Which board: called from main() just after getVersion(), before the clocks are set up (HSI, 64 MHz)

 An SDIO board pulls CMD and D0-D3 up (10K to 100K). Two of those pins are sure to read low on every other board:
 PC9 is not connected on a G1, a G2 or a G3, and PC10 is the SPI card's clock, which nothing pulls up. Each is driven
 low for a moment and let go, with no pull of its own: a pull-up brings it back in a few microseconds, and with none
 it stays low far longer than the 15 microseconds it is given. (The processor's pull-downs are not used to test
 against: they are 30K to 50K, and against a 47K pull-up a pin would sit at about 1.5 V.)

 A reset in the middle of a read can leave the card driving DAT1 or DAT2 low, so after a first look that fails the
 card is sent CMD0, bit-banged with PC12 as its clock and PD2 as CMD, which ends any transfer (a multiple block read
 never ends of itself) and lets the data lines go; and between later tries PC12 is pulsed, which clocks the card on.
 On the other boards PC12 is the SPI card's data in and PD2 its chip select, with no clock: the card does nothing.
----------------------------------------------------------------------------------------------------------------------*/
static void det_wait(uint32_t us)
{
    volatile uint32_t n = (SystemCoreClock / 4000000u) * us;
    while (n)
        n--;
}

static void det_clocks(int n)
{
    for (int k = 0; k < n; k++)
    {
        GPIOC->BSRR = 1u << 12;
        __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
        GPIOC->BSRR = 1u << 28;
        __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    }
}

/* CMD0 (GO_IDLE_STATE), after 80 clocks with CMD high that see out any command the card thinks it is receiving. */
static void det_cmd0(void)
{
    static const uint8_t cmd0[6] = {0x40, 0, 0, 0, 0, 0x95};
    uint32_t moder;
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIODEN;
    (void)RCC->AHB4ENR;
    moder = GPIOD->MODER;
    GPIOD->BSRR = 1u << 2;
    MODIFY_REG(GPIOD->MODER, 3u << 4, 1u << 4);                 /* PD2 an output, high */
    det_clocks(80);
    for (int i = 0; i < 48; i++)
    {
        GPIOD->BSRR = (cmd0[i >> 3] & (0x80 >> (i & 7))) ? 1u << 2 : 1u << 18;
        det_clocks(1);                                          /* the card takes CMD on the rising edge */
    }
    GPIOD->BSRR = 1u << 2;
    det_clocks(16);
    GPIOD->MODER = moder;
}

int sdio_detect(void)
{
    GPIO_TypeDef *c = GPIOC;
    const uint32_t b9 = 1u << 9, b10 = 1u << 10, b12 = 1u << 12;
    const uint32_t m = (3u << 18) | (3u << 20) | (3u << 24);
    uint32_t moder, pupdr;
    int found = 0;
#if !SDIO_ANYBOARD
    if (!RM2OnBoard)
        return 0;
#endif
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;
    (void)RCC->AHB4ENR;
    moder = c->MODER;
    pupdr = c->PUPDR;
    c->PUPDR &= ~m;                                             /* no pulls on PC9, PC10 or PC12 */
    c->BSRR = b12 << 16;
    MODIFY_REG(c->MODER, 3u << 24, 1u << 24);                   /* PC12 an output, low */
    for (int t = 0; t < 8 && !found; t++)
    {
        c->BSRR = (b9 | b10) << 16;
        MODIFY_REG(c->MODER, (3u << 18) | (3u << 20), (1u << 18) | (1u << 20));   /* PC9 and PC10 driven low */
        det_wait(1);
        MODIFY_REG(c->MODER, (3u << 18) | (3u << 20), 0);       /* let go: inputs, no pull */
        det_wait(10);                                           /* 47K and 30 pF: 1.4 us a time constant */
        found = (c->IDR & (b9 | b10)) == (b9 | b10);
        if (!found && !t)
            det_cmd0();
        else if (!found)
            det_clocks(300 + t);                                /* about 300 clocks a try (a block is 1042 at most),
                                                                   odd and even in turn */
    }
    c->MODER = moder;                                           /* as they were: analog after a reset */
    c->PUPDR = pupdr;
    return found;
}

/*----------------------------------------------------------------------------------------------------------------------
 The peripheral
----------------------------------------------------------------------------------------------------------------------*/
/* The six pins to SDMMC1. The internal pull-ups on CMD and D0-D3 sit beside the board's own. */
void sdio_init_pins(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    g.Mode = GPIO_MODE_AF_PP;
    g.Alternate = GPIO_AF12_SDMMC1;
    g.Speed = pad_speed;
    g.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC, &g);
    g.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOD, &g);
    g.Pin = GPIO_PIN_12;
    g.Pull = GPIO_NOPULL;
    g.Speed = clk_speed;
    HAL_GPIO_Init(GPIOC, &g);
}

/* The receive clock: SDMMC_CK as it comes back in through its own pad (the default), or that through the delay
   block, which the peripheral's reset also resets. The delay block is set up here; the SELCLKRX bits to go with it
   in CLKCR are returned, for the caller's one write to CLKCR. */
static uint32_t rxclk_setup(void)
{
    if (!rx_dlyb)
        return 0;
    DLYB_SDMMC1->CR = DLYB_CR_DEN | DLYB_CR_SEN;
    DLYB_SDMMC1->CFGR = rx_sel | ((uint32_t)rx_unit << DLYB_CFGR_UNIT_Pos);
    DLYB_SDMMC1->CR = DLYB_CR_DEN;
    return SDMMC_CLKCR_SELCLKRX_1;                              /* sdmmc_fb_ck */
}

/* CMD from the peripheral, or held high by the pin itself from the end of each response to the next command (as the
   PicoMite does: left to its pull-ups it picks up the data lines switching beside it, and the card takes that for
   the start of a command, and may miss the real one). */
static inline void cmd_line_held(int held)
{
    if (!cmd_hold)
        return;
    if (held)
    {
        GPIOD->BSRR = GPIO_PIN_2;
        MODIFY_REG(GPIOD->MODER, 3u << 4, 1u << 4);
    }
    else
        MODIFY_REG(GPIOD->MODER, 3u << 4, 2u << 4);
}

/* CLKCR is written only with both state machines idle, and at least seven bus clocks apart (RM0433). After a reset
   of the peripheral whose CLKCR was written twice in a row, later changes to CLKDIV were not all taken: the register
   read back the new divider while the card's clock kept an old one (found on the test rig, 12 Dec 2026). */
static void set_clock(uint32_t div)
{
    MODIFY_REG(SDX->CLKCR, SDMMC_CLKCR_CLKDIV, div);
    sdio_info.div = div;
    sdio_info.hz = div ? sdio_info.ker_hz / (2 * div) : sdio_info.ker_hz;
    uSec(2);
}

/* SDMMC1 reset and powered, its clock at 400 kHz or less, one data line, hardware flow control on. */
/* The High Speed card clock a kernel clock gives: the kernel clock itself up to 50 MHz, else the fastest division of
   it that is 50 MHz or less (sdio_disk_initialize's div50). */
static uint32_t hs_hz(uint32_t ker)
{
    uint32_t div = ker <= 50000000 ? 0 : (ker + 99999999) / 100000000;
    return div ? ker / (2 * div) : ker;
}

/* SDMMC1's kernel clock is PLL1Q or PLL2R, whichever gives the card the faster clock, 50 MHz or less: on a G1 at
   400 MHz PLL1Q is 40 MHz and PLL2R 200 MHz (50 MHz at CLKDIV 2); on a G3 at 480 MHz PLL1Q is 48 MHz (CLKDIV 0) and
   PLL2R 240 MHz (only 40 MHz). The test rig ran clean at 50 MHz and was marginal at 40. PLL2R is taken only up to
   200 MHz, the most it has been run at, and only if it is running. OPTION SDIO TEST KER 1 or 2 fixes the choice. */
static void sdmmc_start(void)
{
    PLL1_ClocksTypeDef pll;
    PLL2_ClocksTypeDef pll2;
    uint32_t q1, r2;
    int use2;
    HAL_RCCEx_GetPLL1ClockFreq(&pll);
    HAL_RCCEx_GetPLL2ClockFreq(&pll2);
    q1 = (RCC->PLLCFGR & RCC_PLLCFGR_DIVQ1EN) ? pll.PLL1_Q_Frequency : 0;
    r2 = ((RCC->CR & RCC_CR_PLL2RDY) && (RCC->PLLCFGR & RCC_PLLCFGR_DIVR2EN) && pll2.PLL2_R_Frequency <= 200000000)
             ? pll2.PLL2_R_Frequency : 0;
    use2 = ker_sel == 2 || (ker_sel == 0 && hs_hz(r2) > hs_hz(q1));
    __HAL_RCC_SDMMC_CONFIG(use2 ? RCC_SDMMCCLKSOURCE_PLL2 : RCC_SDMMCCLKSOURCE_PLL);   /* PLL1Q after a reset */
    __HAL_RCC_SDMMC1_CLK_ENABLE();
    __HAL_RCC_SDMMC1_FORCE_RESET();
    __HAL_RCC_SDMMC1_RELEASE_RESET();
    sdio_info.ker_hz = use2 ? pll2.PLL2_R_Frequency : pll.PLL1_Q_Frequency;
    SDX->POWER = 0;
    SDX->CLKCR = SDMMC_CLKCR_HWFC_EN | SDMMC_CLKCR_NEGEDGE | rxclk_setup();   /* CMD and DAT out on CK's fall */
    uSec(2);
    set_clock((sdio_info.ker_hz + 799999) / 800000);
    SDX->MASK = 0;
    SDX->ICR = ALL_FLAGS;
    SDX->POWER = SDMMC_POWER_PWRCTRL;                           /* on: the clock runs */
    HAL_Delay(2);                                               /* the card's 74 clocks: 185 us at 400 kHz */
}

/* The peripheral reset, whatever its FIFO and state machines hold, with its clock and bus width kept. */
static void sdmmc_reset(void)
{
    uint32_t clkcr = SDX->CLKCR;
    __HAL_RCC_SDMMC1_FORCE_RESET();
    __HAL_RCC_SDMMC1_RELEASE_RESET();
    uSec(2);
    SDX->CLKCR = (clkcr & ~SDMMC_CLKCR_SELCLKRX) | rxclk_setup();
    uSec(2);
    SDX->MASK = 0;
    SDX->ICR = ALL_FLAGS;
    SDX->POWER = SDMMC_POWER_PWRCTRL;
    uSec(10);
}

/*----------------------------------------------------------------------------------------------------------------------
 Commands
----------------------------------------------------------------------------------------------------------------------*/
/* Send a command and collect its response: a uint32_t for the 48-bit ones, 16 bytes for R_136. flags: CMDTRANS for a
   command that starts a transfer (the data path set up already), CMDSTOP for CMD12 during one. */
static int sdio_command(uint32_t cmd, uint32_t arg, int rtype, void *resp, uint32_t flags)
{
    uint32_t sta, w = cmd | flags | SDMMC_CMD_CPSMEN, wait;
    unsigned long long limit = mSecTimer + 50;
    if (rtype == R_48)
        w |= SDMMC_CMD_WAITRESP_0;
    else if (rtype == R_48RAW)
        w |= SDMMC_CMD_WAITRESP_1;
    else if (rtype == R_136)
        w |= SDMMC_CMD_WAITRESP;
    wait = rtype == R_NONE ? SDMMC_STA_CMDSENT : (SDMMC_STA_CMDREND | SDMMC_STA_CCRCFAIL | SDMMC_STA_CTIMEOUT);
    while (SDX->STA & SDMMC_STA_CPSMACT)
        if (mSecTimer > limit)
            break;
    SDX->ICR = CMD_FLAGS;
    SDX->ARG = arg;
    cmd_line_held(0);
    SDX->CMD = w;
    while (!((sta = SDX->STA) & wait))
    {
        if (mSecTimer > limit)
        {
            cmd_line_held(1);
            COUNT(timeouts);
            return E_TIMEOUT;
        }
    }
    cmd_line_held(1);
    SDX->ICR = CMD_FLAGS;
    if (sta & SDMMC_STA_CTIMEOUT)
    {
        COUNT(timeouts);
        return E_TIMEOUT;
    }
    if (rtype == R_NONE)
        return 0;
    if (rtype != R_48RAW && (sta & SDMMC_STA_CCRCFAIL))
    {
        COUNT(crc_errors);
        return E_CRC;
    }
    if (rtype == R_136)
    {
        /* RESP1 to RESP4: bits 127..0 of the register, the last byte its CRC7 and a 0 */
        uint32_t v[4] = {SDX->RESP1, SDX->RESP2, SDX->RESP3, SDX->RESP4};
        uint8_t *r = resp;
        for (int i = 0; i < 16; i++)
            r[i] = v[i >> 2] >> (24 - 8 * (i & 3));
        return 0;
    }
    *(uint32_t *)resp = SDX->RESP1;
    if (rtype == R_48 && (SDX->RESPCMD & 0x3F) != cmd)
        return E_RESP;
    return 0;
}

/* Application command: CMD55 first. */
static int sdio_acmd(uint32_t cmd, uint32_t arg, int rtype, void *resp, uint32_t flags)
{
    uint32_t r;
    int e = sdio_command(55, card_rca << 16, R_48, &r, 0);
    if (e)
        return e;
    return sdio_command(cmd, arg, rtype, resp, flags);
}

/* CMD13 until the card is in the transfer state and ready for data: after a write, CMD12 or CMD7, which may leave it
   busy for a while. */
static int sdio_wait_ready(uint32_t ms)
{
    uint32_t r;
    unsigned long long limit = mSecTimer + ms;
    do
    {
        if (!sdio_command(13, card_rca << 16, R_48, &r, 0) && ((r >> 9) & 15) == 4 && (r & 0x100))
            return 0;
        AudioCardWait();                                        /* a sound made from memory goes on (Audio.c) */
    } while (mSecTimer < limit);
    COUNT(timeouts);
    return E_TIMEOUT;
}

/*----------------------------------------------------------------------------------------------------------------------
 Data

 The data path is set up first; the command then starts it (CMDTRANS). The FIFO is 16 words: half of it is read or
 written at a time, and the tail a word at a time. DATAEND comes once the last word has left the FIFO.
----------------------------------------------------------------------------------------------------------------------*/
static void data_setup(uint32_t blksz, uint32_t nblk, int rx, uint32_t ms)
{
    uint64_t t = (uint64_t)sdio_info.hz / 1000 * ms;
    SDX->DTIMER = t > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)t;
    SDX->DLEN = blksz * nblk;
    SDX->DCTRL = (rx ? SDMMC_DCTRL_DTDIR : 0) | ((31 - __builtin_clz(blksz)) << SDMMC_DCTRL_DBLOCKSIZE_Pos);
}

static int data_end(int e)
{
    SDX->CMD &= ~SDMMC_CMD_CMDTRANS;
    SDX->ICR = ALL_FLAGS;
    return e;
}

/* Receive nblk blocks of blksz bytes into buf, started by command cmd (app: an application command). */
static int sdio_read_data(uint8_t *buf, uint32_t blksz, uint32_t nblk, uint32_t cmd, uint32_t arg, int app)
{
    uint32_t r, sta, w, left = blksz * nblk / 4, inblk = 0;
    unsigned long long limit;
    int e;
    data_setup(blksz, nblk, 1, 250);
    e = app ? sdio_acmd(cmd, arg, R_48, &r, SDMMC_CMD_CMDTRANS) : sdio_command(cmd, arg, R_48, &r, SDMMC_CMD_CMDTRANS);
    if (!e && (r & R1_ERRORS))
        e = E_CARD;
    if (e)
        return data_end(e);
    limit = mSecTimer + 500;
    while (1)
    {
        sta = SDX->STA;
        if (sta & DATA_ERRORS)
        {
            if (sta & SDMMC_STA_DCRCFAIL)
            {
                COUNT(crc_errors);
                e = E_CRC;
            }
            else
            {
                COUNT(timeouts);
                e = E_TIMEOUT;
            }
            break;
        }
        if (left >= 8 && (sta & SDMMC_STA_RXFIFOHF))
        {
            for (int i = 0; i < 8; i++)
            {
                w = SDX->FIFO;
                memcpy(buf, &w, 4);
                buf += 4;
            }
            left -= 8;
            inblk += 32;
        }
        else if (left && !(sta & SDMMC_STA_RXFIFOE))
        {
            w = SDX->FIFO;
            memcpy(buf, &w, 4);
            buf += 4;
            left--;
            inblk += 4;
        }
        else if (!left && (sta & SDMMC_STA_DATAEND))
            break;
        else if (mSecTimer > limit)
        {
            COUNT(timeouts);
            e = E_TIMEOUT;
            break;
        }
        if (inblk >= blksz)
        {
            inblk -= blksz;
            limit = mSecTimer + 500;
            if (nblk > 1)
            {
                routinechecks(0);                               /* the card waits meanwhile: flow control */
                AudioCardWait();
            }
        }
    }
    return data_end(e);
}

/* Send nblk blocks of 512 bytes, started by command cmd. */
static int sdio_write_data(const uint8_t *buf, uint32_t nblk, uint32_t cmd, uint32_t arg)
{
    uint32_t r, sta, w, left = nblk * 128, inblk = 0;
    unsigned long long limit;
    int e;
    data_setup(512, nblk, 0, 1000);
    e = sdio_command(cmd, arg, R_48, &r, SDMMC_CMD_CMDTRANS);
    if (!e && (r & R1_ERRORS))
        e = E_CARD;
    if (e)
        return data_end(e);
    limit = mSecTimer + 1000;
    while (1)
    {
        sta = SDX->STA;
        if (sta & DATA_ERRORS)
        {
            if (sta & SDMMC_STA_DCRCFAIL)                       /* the card's CRC status: it saw a bad CRC */
            {
                COUNT(crc_errors);
                e = E_CRC;
            }
            else
            {
                COUNT(timeouts);
                e = E_TIMEOUT;
            }
            break;
        }
        if (left >= 8 && (sta & SDMMC_STA_TXFIFOHE))
        {
            for (int i = 0; i < 8; i++)
            {
                memcpy(&w, buf, 4);
                SDX->FIFO = w;
                buf += 4;
            }
            left -= 8;
            inblk += 32;
        }
        else if (left && !(sta & SDMMC_STA_TXFIFOF))
        {
            memcpy(&w, buf, 4);
            SDX->FIFO = w;
            buf += 4;
            left--;
            inblk += 4;
        }
        else if (!left && (sta & SDMMC_STA_DATAEND))
            break;
        else if (mSecTimer > limit)
        {
            COUNT(timeouts);
            e = E_TIMEOUT;
            break;
        }
        if (inblk >= 512)
        {
            inblk -= 512;
            limit = mSecTimer + 1000;
            if (nblk > 1)
            {
                routinechecks(0);
                AudioCardWait();
            }
        }
    }
    return data_end(e);
}

/*----------------------------------------------------------------------------------------------------------------------
 Reading and writing sectors
----------------------------------------------------------------------------------------------------------------------*/
/* Get the card back to the transfer state, ready for a command, whatever it was doing and whether or not it was
   doing anything. The peripheral is reset first. CMD12 is refused, unanswered, by a card with nothing in progress,
   so it is the card's own account of its state (CMD13) that counts. */
static int sdio_stop(void)
{
    uint32_t r;
    int quiet = calibrating, e = E_CARD;
    calibrating = 1;
    sdmmc_reset();
    for (int i = 0; i < 4 && e; i++)
    {
        sdio_command(12, 0, R_48, &r, 0);
        if (!sdio_wait_ready(500))
            e = 0;
    }
    calibrating = quiet;
    return e;
}

static int read_once(uint8_t *buf, uint32_t sector, uint32_t count)
{
    uint32_t r, addr = (card_type & CT_BLOCK) ? sector : sector * 512;
    int e;
    if (count == 1)
        return sdio_read_data(buf, 512, 1, 17, addr, 0);
    e = sdio_read_data(buf, 512, count, 18, addr, 0);
    if (!e)
        e = sdio_command(12, 0, R_48, &r, SDMMC_CMD_CMDSTOP);
    if (!e)
        e = sdio_wait_ready(250);
    return e;
}

static int write_once(const uint8_t *buf, uint32_t sector, uint32_t count)
{
    uint32_t r, addr = (card_type & CT_BLOCK) ? sector : sector * 512;
    int e;
    if (count > 1)
        sdio_acmd(23, count, R_48, &r, 0);                      /* pre-erase; a refusal does not matter */
    e = sdio_write_data(buf, count, count > 1 ? 25 : 24, addr);
    if (!e && count > 1)
        e = sdio_command(12, 0, R_48, &r, SDMMC_CMD_CMDSTOP);
    if (!e)
        e = sdio_wait_ready(1000);
    return e;
}

/* CMD6: ask about (mode 0) or switch (mode 1) the card's functions. The 64 bytes of status are left in TMP. */
static int sdio_cmd6(uint32_t arg)
{
    int e = sdio_read_data(TMP, 64, 1, 6, arg, 0);
    if (e)
        sdio_stop();
    return e;
}

/*----------------------------------------------------------------------------------------------------------------------
 The clock: the fastest the card's speed mode allows that reads cleanly, slowed a step after errors
----------------------------------------------------------------------------------------------------------------------*/
/* A read with a CRC that changes nothing: the 64-byte SD Status, three times; then `blocks` sectors from `sector`. */
static int test_reads(uint32_t sector, int blocks)
{
    int e = 0;
    for (int k = 0; k < 3 && !e; k++)
        e = sdio_read_data(TMP, 64, 1, 13, 0, 1);
    for (int k = 0; k < blocks && !e; k++)
        e = read_once(TMP, sector + k, 1);
    if (e)
        sdio_stop();
    return e;
}

/* From CLKDIV div, slower a step at a time until the test reads pass. */
static int sdio_settle(uint32_t div, uint32_t sector, int blocks)
{
    int e = E_CRC;
    calibrating = 1;
    for (; div <= SDIO_SLOWEST && e; div++)
    {
        set_clock(div);
        e = test_reads(sector, blocks);
    }
    calibrating = 0;
    crc_since = 0;
    return e;
}

/* Sectors with something in them to test on: the start of the first FAT. */
static uint32_t busy_sector(void)
{
    uint32_t part = 0, sector = 0;
    calibrating = 1;
    if (!read_once(TMP, 0, 1) && TMP[510] == 0x55 && TMP[511] == 0xAA)
    {
        if (TMP[0] != 0xEB && TMP[0] != 0xE9)                   /* a partition table, not a boot sector */
        {
            part = TMP[454] | (TMP[455] << 8) | (TMP[456] << 16) | ((uint32_t)TMP[457] << 24);
            if (read_once(TMP, part, 1) || TMP[510] != 0x55 || TMP[511] != 0xAA)
                part = 0, TMP[14] = TMP[15] = 0;
        }
        sector = part + (TMP[14] | (TMP[15] << 8));             /* reserved sectors come before the FAT */
    }
    else
        sdio_stop();
    calibrating = 0;
    return sector;
}

/* A transfer that failed three times running, or the eighth CRC error in 256 good transfers. On the CoreH743I test
   rig, in High Speed mode, slowing down made reads of some data worse: the card switches its outputs while CLK is
   high, and with four lines switching together the bounce on its ground at a slow clock can look like a clock edge.
   At 50 MHz that moment falls on CLK's own falling edge. So an error now and then is retried, not slowed for. */
static void sdio_slower(uint32_t sector)
{
    if (clock_fixed)
        return;
    sdio_info.slowdowns++;
    sdio_settle(sdio_info.div < SDIO_SLOWEST ? sdio_info.div + 1 : SDIO_SLOWEST, sector, 32);
}

/*----------------------------------------------------------------------------------------------------------------------
 Mount

 It takes many commands, most of them ACMD41 asking whether the card is ready, and it ended at the first reply that was
 lost or damaged: on wiring where that happens now and then, a card that reads (a read is tried four times) might not be
 mounted (a PicoMite user's board, 17 December 2026; its aa3a1e5). So a few lost replies in a row are allowed while the
 card gets ready, and the whole is done up to MOUNT_TRIES times, but not after a second: a card that never gets ready, or
 whose data lines are not all connected, takes that long to fail once.
----------------------------------------------------------------------------------------------------------------------*/
#define MOUNT_TRIES 4
#define MOUNT_LOST 4                            /* replies lost one after another before the card is taken not to answer */

static DSTATUS sdio_mount(void)
{
    uint32_t r, div25, div50;
    int v2, lost = 0;
    unsigned long long limit;
    SDCardStat |= STA_NOINIT;
    if (SDCardStat & STA_NODISK)
        return SDCardStat;
    card_type = 0;
    card_rca = 0;
    clock_fixed = 0;
    memset(&sdio_info, 0, sizeof(sdio_info));
    ra_count = 0;
    ra_next = 0xFFFFFFFFu;
    sdmmc_start();
    div25 = (sdio_info.ker_hz + 49999999) / 50000000;          /* Default Speed: 25 MHz or less */
    div50 = sdio_info.ker_hz <= 50000000 ? 0 : (sdio_info.ker_hz + 99999999) / 100000000;   /* High Speed: 50 */

    /* identification, at 400 kHz: a card that is not version 2 does not answer CMD8 */
    calibrating = 1;
    sdio_command(0, 0, R_NONE, NULL, 0);
    v2 = !sdio_command(8, 0x1AA, R_48, &r, 0) && (r & 0xFFF) == 0x1AA;
    if (!v2)
        sdio_command(0, 0, R_NONE, NULL, 0);
    limit = mSecTimer + 1000;
    do
    {
        if (!sdio_acmd(41, v2 ? 0x50FF8000 : 0x00FF8000, R_48RAW, &r, 0))
            lost = 0;
        else if (++lost > MOUNT_LOST)
            goto fail;
        else
            r = 0;                                              /* ask again */
        if (mSecTimer > limit)
            goto fail;
    } while (!(r & 0x80000000u));
    card_ocr = r;
    if (sdio_command(2, 0, R_136, card_cid, 0) || sdio_command(3, 0, R_48, &r, 0))
        goto fail;
    card_rca = r >> 16;
    if (sdio_command(9, card_rca << 16, R_136, card_csd, 0))
        goto fail;

    /* transfer state, Default Speed */
    set_clock(div25);
    if (sdio_command(7, card_rca << 16, R_48, &r, 0) || sdio_wait_ready(500))
        goto fail;
    card_type = v2 ? ((card_ocr & 0x40000000) ? CT_SD2 | CT_BLOCK : CT_SD2) : CT_SD1;
    if (!(card_type & CT_BLOCK) && sdio_command(16, 512, R_48, &r, 0))
        goto fail;
    sdio_acmd(42, 0, R_48, &r, 0);                              /* the card's own pull-up off DAT3 */
    if (sdio_acmd(6, 2, R_48, &r, 0))
        goto fail;
    MODIFY_REG(SDX->CLKCR, SDMMC_CLKCR_WIDBUS, SDMMC_CLKCR_WIDBUS_0);   /* four data lines */
    calibrating = 0;

    /* High Speed, if the card has it: 0x00FFFFF1 asks, 0x80FFFFF1 switches, and the answer says what it took */
    if (hs_allowed && !sdio_cmd6(0x00FFFFF1) && (TMP[13] & 2) && !sdio_cmd6(0x80FFFFF1) && (TMP[16] & 0x0F) == 1)
        sdio_info.highspeed = 1;
    if (sdio_settle(sdio_info.highspeed ? div50 : div25, 0, 0))
        goto fail;
    if (sdio_settle(sdio_info.div, busy_sector(), 32))
        goto fail;
    sdio_info.type = card_type;
    SDCardStat &= ~STA_NOINIT;
    {
        LBA_t n = 0;
        sdio_disk_ioctl(GET_SECTOR_COUNT, &n);
        card_secs = (uint32_t)n;                                /* where the read-ahead stops */
    }
    return SDCardStat;
fail:
    calibrating = 0;
    return SDCardStat;
}

DSTATUS sdio_disk_initialize(void)
{
    unsigned long long limit = mSecTimer + 1000;
    for (int i = 0; i < MOUNT_TRIES && (sdio_mount() & (STA_NOINIT | STA_NODISK)) == STA_NOINIT && mSecTimer < limit; i++)
        ;
    return SDCardStat;
}

/*----------------------------------------------------------------------------------------------------------------------
 FatFs disk functions (mmc_stm32.c's sd_disk_ functions call these when SDIOcard is set)
----------------------------------------------------------------------------------------------------------------------*/
static void sd_led(void)
{
    HAL_GPIO_WritePin(SD_LED_GPIO_Port, SD_LED_Pin, GPIO_PIN_SET);
    SD_LED_Triggered = 10;
}

/* Read-ahead. FatFs asks for one sector at a time when a file is read in pieces smaller than a sector (INPUT$, LINE
   INPUT, a program loading, the FAT), and the card takes about 240 us to answer each single-sector command: on the
   test rig (12 Dec 2026) a read that needed the next sector cost 259 us, one from the sector FatFs already held 18 us.
   So when a single-sector read follows the read before it, the next RA_N sectors come in with one command and the
   reads after are served from ra_buf (declared at the top). Any write empties it (sdio_disk_write), as does a mount.
   RA_N is 8 for the DTCM: the linker keeps 18 KB of it for the stack. */

static DRESULT read_tries(BYTE *buff, uint32_t sector, UINT count)
{
    int e;
    sd_led();
    for (int attempt = 0; attempt < 4; attempt++)
    {
        if (!(e = read_once(buff, sector, count)))
        {
            diskcheckrate = 1;
            if (!++good_since)
                crc_since = 0;
            return RES_OK;
        }
        sdio_info.retries++;
        sdio_stop();
        if (e == E_CRC && (attempt >= 2 || ++crc_since >= 8))
            sdio_slower(sector);
    }
    return RES_ERROR;
}

DRESULT sdio_disk_read(BYTE *buff, LBA_t sector, UINT count)
{
    uint32_t s = (uint32_t)sector;
    if (!count)
        return RES_PARERR;
    if (SDCardStat & STA_NOINIT)
        return RES_NOTRDY;
    if (count == 1)
    {
        if (s - ra_first < ra_count)
        {
            memcpy(buff, (BYTE *)ra_buf + (s - ra_first) * 512, 512);
            ra_next = s + 1;
            diskcheckrate = 1;
            return RES_OK;
        }
        if (s == ra_next && s + RA_N <= card_secs)
        {
            ra_count = 0;
            if (read_tries((BYTE *)ra_buf, s, RA_N) == RES_OK)
            {
                ra_first = s;
                ra_count = RA_N;
                memcpy(buff, ra_buf, 512);
                ra_next = s + 1;
                return RES_OK;
            }
        }
    }
    ra_next = s + count;
    return read_tries(buff, s, count);
}

DRESULT sdio_disk_write(const BYTE *buff, LBA_t sector, UINT count)
{
    int e;
    if (!count)
        return RES_PARERR;
    if (SDCardStat & STA_NOINIT)
        return RES_NOTRDY;
    ra_count = 0;                                               /* the read-ahead may hold these sectors */
    sd_led();
    for (int attempt = 0; attempt < 4; attempt++)
    {
        if (!(e = write_once(buff, (uint32_t)sector, count)))
        {
            diskcheckrate = 1;
            if (!++good_since)
                crc_since = 0;
            return RES_OK;
        }
        sdio_info.retries++;
        sdio_stop();
        if (e == E_CRC && (attempt >= 2 || ++crc_since >= 8))
            sdio_slower((uint32_t)sector);
    }
    return RES_ERROR;
}

DRESULT sdio_disk_ioctl(BYTE cmd, void *buff)
{
    uint32_t r;
    BYTE *csd = card_csd;
    if (SDCardStat & STA_NOINIT)
        return RES_NOTRDY;
    switch (cmd)
    {
    case CTRL_SYNC:                                             /* writes are complete before sdio_disk_write returns */
        return RES_OK;
    case GET_SECTOR_COUNT:                                      /* an LBA_t: FF_LBA64 is on */
        if ((csd[0] >> 6) == 1)
            *(LBA_t *)buff = (LBA_t)(csd[9] + ((DWORD)csd[8] << 8) + ((DWORD)(csd[7] & 63) << 16) + 1) << 10;
        else
        {
            BYTE n = (csd[5] & 15) + ((csd[10] & 128) >> 7) + ((csd[9] & 3) << 1) + 2;
            DWORD csz = (csd[8] >> 6) + ((WORD)csd[7] << 2) + ((WORD)(csd[6] & 3) << 10) + 1;
            *(LBA_t *)buff = (LBA_t)csz << (n - 9);
        }
        return RES_OK;
    case GET_BLOCK_SIZE:
    case MMC_GET_SDSTAT:
        if (sdio_read_data(TMP, 64, 1, 13, 0, 1))
        {
            sdio_stop();
            return RES_ERROR;
        }
        if (cmd == GET_BLOCK_SIZE)
            *(DWORD *)buff = 16UL << (TMP[10] >> 4);
        else
            memcpy(buff, TMP, 64);
        return RES_OK;
    case MMC_GET_TYPE:
        *(BYTE *)buff = card_type;
        return RES_OK;
    case MMC_GET_CSD:
        memcpy(buff, card_csd, 16);
        return RES_OK;
    case MMC_GET_CID:
        memcpy(buff, card_cid, 16);
        return RES_OK;
    case MMC_GET_OCR:                                           /* asks the card something, to see that it is there */
        if (sdio_command(13, card_rca << 16, R_48, &r, 0))
            return RES_ERROR;
        for (int i = 0; i < 4; i++)
            ((BYTE *)buff)[i] = card_ocr >> (24 - 8 * i);
        return RES_OK;
    case CTRL_POWER:
        SDCardStat |= STA_NOINIT;
        return RES_OK;
    }
    return RES_PARERR;
}

/*----------------------------------------------------------------------------------------------------------------------
 OPTION SDIO TEST: a development command

   OPTION SDIO TEST                  what the driver settled on, and its error counts
   OPTION SDIO TEST WRITE n          write n sectors of a pattern to A:/sdiotest.bin, timed
   OPTION SDIO TEST VERIFY n         read them back, timed, and check every word
   OPTION SDIO TEST CLOCK div        the card's clock at CLKDIV div (0 the kernel clock, n kernel / 2n), checked
                                     on 32 sectors, and kept there (not slowed after errors) until the next mount
   OPTION SDIO TEST PADS n [, clk]   the pins' speed: 0 low, 1 medium (the default), 2 high, 3 very high; n for
                                     CMD and D0-D3, clk for CLK (n if left out)
   OPTION SDIO TEST CMDHI 0|1        1: CMD driven high by its pin between commands, as the PicoMite does
   OPTION SDIO TEST HS 0|1           0: leave the card at Default Speed at the next mount
   OPTION SDIO TEST KER 0|1|2        the kernel clock from the next mount: 0 the one giving the faster card clock
                                     (the default), 1 PLL1Q, 2 PLL2R
   OPTION SDIO TEST RXCLK 0|sel,unit read data sampled with SDMMC_CK from its pad (0), or that through the delay
                                     block: phase sel 1-12 of 12 cells of unit delay unit (0-127)
                                     (The I/O compensation cell and the delay line's length are reached with POKE
                                     and PEEK: SYSCFG_CCCSR at &H58000420, DLYB_SDMMC1 at &H52008000.)
   OPTION SDIO TEST SCAN f$ [, n]    read file f$'s sectors n times (1 if left out), 64 at a time, with no retries
                                     and no change of clock, and count the errors
   OPTION SDIO TEST CD NORMAL|INVERT card detect low (NORMAL) or high (INVERT) when a card is in, until a restart;
                                     INVERT ignores write protect too (the microSD test rig)
----------------------------------------------------------------------------------------------------------------------*/
/* OPTION SDIO TEST's code is in bank 2 (the linker script's .bank2: foreground only, never from an interrupt or
   routinechecks), for bank 1's room. */
__attribute__((section(".bank2"))) static void sdio_report(void)
{
    char s[160];
    if (!SDIOcard)
    {
        MMPrintString("SDIO: not found (no pull-ups on PC9 and PC10 at the start); the card is on SPI\r\n");
        return;
    }
    sprintf(s, "SDIO: kernel %lu Hz, card %lu Hz (CLKDIV %u), %s Speed, type %u, pads %u clk %u, CD %s\r\n",
            (unsigned long)sdio_info.ker_hz, (unsigned long)sdio_info.hz, sdio_info.div,
            sdio_info.highspeed ? "High" : "Default", sdio_info.type, pad_speed, clk_speed,
            sdio_cd_invert ? "inverted" : "normal");
    MMPrintString(s);
    sprintf(s, "HS %u, CMDHI %u, RXCLK %u,%u\r\n", hs_allowed, cmd_hold, rx_dlyb ? rx_sel : 0, rx_unit);
    MMPrintString(s);
    sprintf(s, "CRC errors %lu, timeouts %lu, retries %lu, slowdowns %lu, status 0x%02X\r\n",
            (unsigned long)sdio_info.crc_errors, (unsigned long)sdio_info.timeouts, (unsigned long)sdio_info.retries,
            (unsigned long)sdio_info.slowdowns, SDCardStat);
    MMPrintString(s);
}

static unsigned long kbs(uint32_t sectors, long long us)
{
    return (unsigned long)((uint64_t)sectors * 512 * 1000 / (uint64_t)(us > 0 ? us : 1));
}

__attribute__((section(".bank2"))) void sdio_test(char *p)
{
    char *tp;
    char s[160];
    if (!*p)
    {
        sdio_report();
        return;
    }
    if ((tp = checkstring(p, "CD")))
    {
        if (checkstring(tp, "NORMAL"))
            sdio_cd_invert = 0;
        else if (checkstring(tp, "INVERT"))
            sdio_cd_invert = 1;
        else
            error("Syntax");
        return;
    }
    if ((tp = checkstring(p, "PADS")))
    {
        getargs(&tp, 3, ",");
        pad_speed = getint(argv[0], 0, 3);
        clk_speed = argc >= 3 ? getint(argv[2], 0, 3) : pad_speed;
        if (SDIOcard)
            sdio_init_pins();
        return;
    }
    if ((tp = checkstring(p, "KER")))
    {
        ker_sel = getint(tp, 0, 2);
        return;
    }
    if ((tp = checkstring(p, "HS")))
    {
        hs_allowed = getint(tp, 0, 1);
        return;
    }
    if ((tp = checkstring(p, "CMDHI")))
    {
        cmd_line_held(0);
        cmd_hold = getint(tp, 0, 1);
        return;
    }
    if ((tp = checkstring(p, "RXCLK")))
    {
        getargs(&tp, 3, ",");
        int sel = getint(argv[0], 0, 12);
        rx_dlyb = sel != 0;
        if (rx_dlyb)
        {
            if (argc < 3)
                error("Syntax");
            rx_sel = sel;
            rx_unit = getint(argv[2], 0, 127);
        }
        if (SDIOcard)
        {
            MODIFY_REG(SDX->CLKCR, SDMMC_CLKCR_SELCLKRX, rxclk_setup());
            uSec(2);
        }
        return;
    }
    if (!SDIOcard)
        error("No SDIO card interface");
    if (!InitACard())
        error("SD card not found");
    if ((tp = checkstring(p, "CLOCK")))
    {
        int div = getint(tp, 0, 1023);
        int e;
        set_clock(div);
        clock_fixed = 1;
        calibrating = 1;
        e = test_reads(busy_sector(), 32);
        calibrating = 0;
        crc_since = 0;
        sprintf(s, "card clock %lu Hz (CLKDIV %d): %s\r\n", (unsigned long)sdio_info.hz, div,
                e ? "test reads FAILED" : "test reads passed");
        MMPrintString(s);
        return;
    }
    if ((tp = checkstring(p, "SCAN")))
    {
        getargs(&tp, 3, ",");
        char *fn = getCstring(argv[0]);
        int passes = argc >= 3 ? getint(argv[2], 1, 10000) : 1;
        FIL *f = GetTempMemory(sizeof(FIL));
        uint8_t *buf = GetTempMemory(64 * 512);
        uint32_t first, n, csize, nclust, reads = 0, crc = 0, tmo = 0, other = 0, frag = 0;
        if (f_open(f, fn, FA_READ) != FR_OK)
            error("File not found");
        csize = f->obj.fs->csize;
        first = (uint32_t)(f->obj.fs->database + (LBA_t)(f->obj.sclust - 2) * csize);
        n = (uint32_t)(f_size(f) / 512);
        nclust = (n + csize - 1) / csize;
        for (uint32_t c = 1; c < nclust && !frag; c++)          /* only a file in one piece is read raw */
            if (f_lseek(f, (FSIZE_t)c * csize * 512 + 1) != FR_OK || f->clust != f->obj.sclust + c)
                frag = c;
        f_close(f);
        if (frag)
            error("Syntax");                                    /* in pieces */
        uint32_t div = sdio_info.div, reinit = 0;
        calibrating = 1;
        long long t = Getuptime();
        for (int k = 0; k < passes && crc + tmo + other < 20; k++)
            for (uint32_t i = 0; i < n && crc + tmo + other < 20; i += 64)
            {
                uint32_t c = n - i > 64 ? 64 : n - i;
                int e = read_once(buf, first + i, c);
                reads++;
                if (e)
                {
                    if (e == E_CRC)
                        crc++;
                    else if (e == E_TIMEOUT)
                        tmo++;
                    else
                        other++;
                    if (sdio_stop())
                    {
                        reinit++;
                        if (sdio_disk_initialize() & STA_NOINIT)
                            error("SD card not found");
                        calibrating = 1;
                        set_clock(div);
                    }
                }
            }
        t = Getuptime() - t;
        calibrating = 0;
        sprintf(s, "scan %lu@%lu x%d %luHz: %lu reads %lu crc %lu tmo %lu other %lu reinit %luKB/s\r\n",
                (unsigned long)n, (unsigned long)first, passes, (unsigned long)sdio_info.hz, (unsigned long)reads,
                (unsigned long)crc, (unsigned long)tmo, (unsigned long)other, (unsigned long)reinit, kbs(n * passes, t));
        MMPrintString(s);
        return;
    }
    int write = 0;
    if ((tp = checkstring(p, "WRITE")))
        write = 1;
    else if (!(tp = checkstring(p, "VERIFY")))
        error("Syntax");
    {
        uint32_t n = getint(tp, 1, 0x7FFFFFFF), chunk = 64, left = n, x, bad = 0;
        uint32_t *buf = GetTempMemory(chunk * 512);
        FIL *f = GetTempMemory(sizeof(FIL));
        FRESULT fr;
        UINT got;
        long long t, total = 0;
        fr = f_open(f, "0:/sdiotest.bin", write ? (FA_WRITE | FA_CREATE_ALWAYS) : FA_READ);
        for (uint32_t k = 0; left && fr == FR_OK; k++)
        {
            uint32_t c = left > chunk ? chunk : left;
            x = 0x12345678 + k;
            if (write)
                for (uint32_t i = 0; i < c * 128; i++)
                {
                    x ^= x << 13, x ^= x >> 17, x ^= x << 5;
                    buf[i] = x;
                }
            t = Getuptime();
            fr = write ? f_write(f, buf, c * 512, &got) : f_read(f, buf, c * 512, &got);
            total += Getuptime() - t;
            if (fr == FR_OK && got != c * 512)
                fr = FR_DENIED;
            if (!write && fr == FR_OK)
                for (uint32_t i = 0; i < c * 128; i++)
                {
                    x ^= x << 13, x ^= x >> 17, x ^= x << 5;
                    if (buf[i] != x && !bad++)
                    {
                        sprintf(s, "  bad at %lu: %08lX not %08lX\r\n",
                                (unsigned long)(k * chunk * 512 + i * 4), (unsigned long)buf[i], (unsigned long)x);
                        MMPrintString(s);
                    }
                }
            left -= c;
        }
        t = Getuptime();
        f_close(f);
        total += Getuptime() - t;
        sprintf(s, "file %s %lu sectors: result %d, %lu us, %lu KB/s, %lu bad words\r\n", write ? "write" : "read",
                (unsigned long)n, fr, (unsigned long)total, kbs(n, total), (unsigned long)bad);
        MMPrintString(s);
    }
}
