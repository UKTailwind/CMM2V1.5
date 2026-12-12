/* sdio_stm32.h: the SD card in 4-bit SD mode on SDMMC1 (Src/sdio_stm32.c, docs/G3_SDIO_Plan.md) */
#ifndef SDIO_STM32_H
#define SDIO_STM32_H
#include "ff.h"
#include "diskio.h"

/* 1: look for the card's pull-ups on every board, so that a G1 with a card wired to its CoreH743I's header can be
   tested (the sdio branch). 0: only on a board strapped as a G3 V1.2 (PF6 and PF9 low), as the plan has it. */
#ifndef SDIO_ANYBOARD
#define SDIO_ANYBOARD 1
#endif

extern int SDIOcard;                    /* 1: the card is on SDMMC1, not SPI3 (sdio_detect, at the start) */
extern int sdio_cd_invert;              /* OPTION SDIO TEST CD INVERT: card detect high when a card is in, and write
                                           protect ignored (the microSD test rig) */

/* What the driver settled on at mount, and what has happened since: OPTION SDIO TEST */
struct sdio_info_s {
    uint32_t ker_hz;                    /* SDMMC1's kernel clock, PLL1Q */
    uint32_t hz;                        /* the card's clock */
    uint16_t div;                       /* CLKDIV: 0 the kernel clock itself, n the kernel clock / 2n */
    uint8_t highspeed;                  /* 1: the card was switched to High Speed */
    uint8_t type;                       /* CT_ flags (diskio.h) */
    uint32_t crc_errors;                /* data and response CRC errors since mount */
    uint32_t timeouts;                  /* command and data timeouts since mount */
    uint32_t retries;                   /* reads and writes that needed another try */
    uint32_t slowdowns;                 /* times the clock was slowed after CRC errors */
};
extern struct sdio_info_s sdio_info;

int sdio_detect(void);
void sdio_init_pins(void);
DSTATUS sdio_disk_initialize(void);
DRESULT sdio_disk_read(BYTE *buff, LBA_t sector, UINT count);
DRESULT sdio_disk_write(const BYTE *buff, LBA_t sector, UINT count);
DRESULT sdio_disk_ioctl(BYTE cmd, void *buff);
void sdio_test(char *p);
#endif
