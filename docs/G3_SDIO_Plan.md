# Colour Maximite 2 G3: the SD card on 4-bit SDIO

*11 December 2026. A review of the G3 V1.2 (the schematic and Gerbers of 8 December) and a design for the board after
it, here called the SDIO board. The V1.2's connections are from the net list in its Gerber zip
(FlyingProbeTesting.json), and the processor's from ST's datasheet (DS12110 Rev 11) and errata sheet (ES0392 Rev 16).
12 December: the G3 V1.3 is that board, reviewed below and good to order (The V1.3 review); the firmware has run on a
test rig (The sdio branch). No V1.3 has been built yet.*

## Summary

- **It takes one pin freed, the socket's six signals rewired and six resistors added.** The HDMI chip's interrupt
  moves off PC8. Every other pin the card needs is already on the socket or not connected.
- **The straps stay.** PF6 and PF9 stay on GND. Peter's idea, that the card's pull-ups tell the firmware which board
  it is on, works, and it does not need the straps' pins back.
- **The H743's SDIO hardware is sound.** On the chips made now, ST lists one fault, which does no harm.
- **The PicoMite PC3's SDIO.c is the base for the driver.** About a third of it moves nearly as it is. The part that
  drives the PIO is replaced by less code, as the H743 does that work in hardware.
- **The bus goes from 3 MB/s to 24 MB/s,** before overheads: one line at 24 MHz (OPTION SD TIMING FAST) to four at
  48 MHz.
- **The V1.3 carries it** (12 December): reviewed from its schematic, Gerbers and BOM, and good to order.

## Board connections

U13 is the STM32H743IIT6 (LQFP176), CARD1 the SD-111 socket and U21 the MS7210.

### The six pins

The H743 has two SDMMC peripherals. Only SDMMC1 can be used, and its pins are fixed:

| SDMMC1 | Pin | On a V1.2 |
|---|---|---|
| CK | PC12 (141) | on the socket, as SPI3's data out |
| CMD | PD2 (144) | on the socket, as the chip select |
| D0 | **PC8 (117)** | **the MS7210's interrupt: the one pin to free** |
| D1 | PC9 (118) | not connected |
| D2 | PC10 (139) | on the socket, as SPI3's clock |
| D3 | PC11 (140) | on the socket, as SPI3's data in |

SDMMC2 would need PB14 and PB15 (SPI2), PB3 and PB4 (SPI1), PD6 (LTDC B2) or PC1 (the connector), and PD7 (the RTC's
interrupt) or PA0 (COM2). All are in use.

### Change 1: the HDMI interrupt

| Net | Now | Change to |
|---|---|---|
| PC8_HDMI_INT | U13 pin 117 (PC8), U21 pin 10, R161 | U13 **pin 8 (PC13)**, U21 pin 10, R161 |

- **R161 (27K to VCC) goes with the interrupt.** It must not be left on PC8.
- **PC13** (Peter, 11 December) because the track already passes under its pad, on the bottom layer. CMM2pinout.xlsm
  has it down for the RetroMax, but nothing in the firmware uses it.
- **The firmware does not read the interrupt today,** so moving it needs no change there.

### Change 2: the socket

| CARD1 pin | Signal | Now | Change to |
|---|---|---|---|
| 1 | DAT3 | PD2 (144) | **PC11 (140)** |
| 2 | CMD | PC12 (141) | **PD2 (144)** |
| 5 | CLK | PC10 (139) | **PC12 (141)**, through R171 (R166 on the V1.3) |
| 7 | DAT0 | PC11 (140) | **PC8 (117)** |
| 8 | DAT1 | not connected | **PC9 (118)** |
| 9 | DAT2 | not connected | **PC10 (139)** |
| 10 | CD | PD3 (145) | no change |
| 11 | WP | PH12 (89) | no change |
| 3, 6, 12, 13 | GND | GND | no change |
| 4 | VDD | SD_VDD | no change |

### Change 3: the resistors

| Part | Value | Connect |
|---|---|---|
| R166 | 10K | CMD (PD2) to VCC |
| R167 | 10K | DAT0 (PC8) to VCC |
| R168 | 10K | DAT1 (PC9) to VCC |
| R169 | 10K | DAT2 (PC10) to VCC |
| R170 | 10K | DAT3 (PC11) to VCC |
| R171 | 33 ohms | in series with CLK, beside U13 pin 141 |
| R164 | **1 ohm, was 2.2** | VCC to SD_VDD, as now |

- **The pull-ups can be anything from 10K to 100K,** as the SD specification allows. The firmware's test for them
  (below) works across that range.
- **On the parts list already:** 10K 0603 (C25804) and 33 ohms 0805 (C17634).
- **No pull-up on CLK.**
- **R164** (Peter, 11 December: 1 ohm): a card may draw 200 mA in High Speed mode. 2.2 ohms then drops 0.44 V, and 1
  ohm 0.2 V. The PicoMite's notes (its docs/SDIO_4bit_Design_Review.md) say 1 ohm or less.
- **On the V1.3 the names differ:** the 33 ohms is R166 and the pull-ups are R167 (PC8), R168 (PC9), R169 (PC10), R170
  (PC11) and R171 (PD2), all 0402 (The V1.3 review).

### The nets to check on the new Gerbers

(With this plan's names. The V1.3's, checked, are in The V1.3 review.)

| Net | Everything on it |
|---|---|
| PD2 | U13 pin 144, CARD1 pin 2, R166 |
| PC8 | U13 pin 117, CARD1 pin 7, R167 |
| PC9 | U13 pin 118, CARD1 pin 8, R168 |
| PC10 | U13 pin 139, CARD1 pin 9, R169 |
| PC11 | U13 pin 140, CARD1 pin 1, R170 |
| PC12 | U13 pin 141, R171 |
| SD_CLK (new) | R171, CARD1 pin 5 |
| HDMI_INT | U13 pin 8, U21 pin 10, R161 |
| GND | U13 pins 24 (PF6) and 27 (PF9), among the rest |

### Layout

- **All the socket's tracks are redone.** From left to right the tracks leave U13 as PC10, PC11, PC12, PD2, PD3. At
  the socket they are now wanted as PC9, PC8, PC12, PD3, PD2, PC11, PC10: nearly the reverse, so they cross.
- **PC8 and PC9 are on U13's left side** and the socket is below it. The HDMI interrupt's old track from PC13 to PC8
  runs inside U13's ring of pads. Removing it clears some of the way.
- **Lengths need no matching.** Straight from pin to pad is 25 to 38 mm. 10 mm of difference is about 0.07 ns, in a
  clock period of 20.8 ns.
- **Ground:** keep the six tracks over the unbroken GND plane, and C77 and C78 close to the socket. On the
  PicoMite's first test rig, long power and ground leads were behind its errors.
- **The DAT1 and DAT2 pads of the SD-111 have never been used.** Their spacing is the SD standard's. Check them
  against the SD-111's drawing before ordering.
- **A wrong note on the drawing:** it says the RM2 is on SPI2 with its data on PG13. It is on SPI6, with the clock on
  PG13 and the data on PG14 (docs/G3_V1.2_Header_Plan.md).

## The V1.3 review (12 December 2026)

*The G3 V1.3's schematic, Gerbers, BOM and placement file of 12 December, 13:05 (EasyEDA Pro). The connections are
from the Gerbers' net list (FlyingProbeTesting.json), the tracks traced through the four copper layers, and the parts
from the BOM.*

**It is good to order,** once the socket's DAT1 and DAT2 pads are checked against its drawing (below). The socket, the
resistors and the HDMI interrupt are as planned, and the console's CH340C is now a CH343K, checked against WCH's
datasheet.

### The connections

| CARD1 pin | Signal | Net | Also on it |
|---|---|---|---|
| 1 | DAT3 | PC11 | U13 pin 140; R170 to VCC |
| 2 | CMD | PD2 | U13 pin 144; R171 to VCC |
| 5 | CLK | through R166 | R166 to U13 pin 141 (PC12) |
| 7 | DAT0 | PC8 | U13 pin 117; R167 to VCC |
| 8 | DAT1 | PC9 | U13 pin 118; R168 to VCC |
| 9 | DAT2 | PC10 | U13 pin 139; R169 to VCC |
| 10 | CD | PD3_SDCD | U13 pin 145 |
| 11 | WP | PH12 | U13 pin 89 |
| 4 | VDD | SD_VDD | R164 from VCC; C77, C78 |
| 3, 6, 12, 13 | GND | GND | |

- **The HDMI interrupt:** U13 pin 8 (PC13), U21 pin 10 and R161 (27K to VCC) are one net (NET_22 in the Gerbers). The
  schematic's label at U21 was renamed to match on the way.
- **The parts:** R166 33 ohms 0402 (C25105); R167-R171 10K 0402 (C25744); R164 1 ohm 1206 (C17928); C78 100 nF 0402
  (C1525); C77 100 uF 1206 (C15008).
- **Nothing else moved:** apart from these and the console's parts, every net joins the same pins as before.

### The layout

| Net | Route | Vias | Length |
|---|---|---|---|
| PC8 DAT0 | top 12 mm, inner layer 2 24 mm | 2 | 36 mm |
| PC9 DAT1 | top 11 mm, inner layer 2 24 mm | 2 | 35 mm |
| PC10 DAT2 | top 24 mm, bottom 22 mm | 2 | 46 mm |
| PC11 DAT3 | top 48 mm | 0 | 48 mm |
| PD2 CMD | top 20 mm, bottom 18 mm | 2 | 37 mm |
| CLK | top: 2.1 mm to R166, then 31 mm to the socket | 0 | 33 mm |

- **R166 is 2.1 mm from U13 pin 141,** so it damps CLK at its source.
- **The lengths need no matching:** the 15 mm between the shortest and the longest is about 0.1 ns.
- **Ground:** the top-layer tracks run over inner layer 1's unbroken plane; DAT0 and DAT1 run inside inner layer 2,
  beside it. The socket's GND pins 3 and 6 have vias within 1.4 mm.
- **CLK beside the data lines:** within 0.5 mm of DAT3 for 3.8 mm, 1.5 mm of it where the tracks leave the
  neighbouring pins 140 and 141 (0.27 mm apart there, before R166) and the rest at 0.48 mm; never within 0.5 mm of CMD
  (0.52 mm at the closest). On the hand-wired rig, data lines switching beside CLK caused its read errors.
- **The pull-ups** are 1.9 to 2.7 mm from their socket pins.
- **C78 (100 nF) is 2.8 mm from the socket's VDD pin,** C77 4.7 mm.
- **Left as they are, being minor:** the nearest via to C78's ground pad is 3.2 mm away; DAT2's and CMD's bottom-layer
  runs start under a part of inner layer 2 that other tracks cut up.
- **Still to check before ordering** (Layout, above): the SD-111's DAT1 and DAT2 pads, used for the first time, against
  its drawing. Their spacing from the others on the board is the footprint's, unchanged since the V1.2.

How it got there, the same day: the pull-ups were missing (11:26); added, but R169 on card detect (11:49); R169 moved to
PC10 (11:53); CLK moved away from DAT3 and CMD, and C78 to the socket (11:59); then the CH343K (13:05).

### The console's CH343K

U44, a CH343K (ESSOP10, C5832295), replaces U7 (CH340C), as on the new PC3 (Peter, 12 December). Checked against
WCH's CH343 datasheet, V1E:

| CH343K pin | Net | The datasheet |
|---|---|---|
| 1 UD+, 2 UD- | USB-DP, USB-DM: both of USB7's D+ pins and both of its D- pins | to the USB lines directly, no resistors |
| 4 VDD5, 10 V3 | VCC (3.3 V); C130 and C131, 100 nF | at 3.6 V or less, V3 is tied to VDD5 and keeps its 0.1 uF capacitor |
| 7 VIO | VCC | the same supply as the processor |
| 8 TXD, 9 RXD | PA10 (U13 pin 121), PA9 (pin 120): the pins the CH340C had | TXD an output; RXD an input with a pull-up |
| 5 RTS, 6 CTS/DTR | not connected | outputs, or an input used only with hardware flow control |
| 3, the pad | GND | |

- **USB7 (the same USB-C socket, renamed):** CC1 and CC2 each have 5.1K to GND (R111, R110), which a USB-C supply
  needs to see before it gives 5 V.
- **D+ and D-:** 29 and 31 mm on the top layer, 0.3 mm wide and 0.21 mm apart, with no vias, over inner layer 1 all the
  way.
- **The capacitors:** C130 is 2.8 mm from V3 and C131 3.4 mm from VDD5; the chip's pad has a ground via 0.8 mm away.
- **At the order:** check U44's orientation in JLC's placement preview. The placement file's pin 1 matches the board's.

## How the firmware tells the boards apart

`getVersion()` ([Src/main.c](../Src/main.c)) reads the straps as now. With both low the board is a V1.2 or an SDIO
board, and the pull-ups tell which: PC9 and PC10 are each driven low for a moment and let go.

| Board | PF9 | PF6 | PC9 and PC10 | The card |
|---|---|---|---|---|
| G1 | high | high | not read | SPI3 |
| G2, G3 V1.1 | low | high | not read | SPI3 |
| G3 V1.2 | low | low | low | SPI3 |
| **SDIO board** | low | low | **both high** | **SDMMC1** |

### Why those two pins

All five pulled-up pins read high on an SDIO board, but only two are sure to read low on a V1.2:

| Pin | On a V1.2 | Use it? |
|---|---|---|
| **PC9** | not connected | **yes** |
| **PC10** | the card's clock, which nothing pulls up | **yes** |
| PC8 | pulled up by R161 | no: always high |
| PC11 | the card's data out | no: the card may drive it |
| PD2 | the card's DAT3 | no: pulled up inside a card that is fitted |

### The reading

- **The test:** each pin is driven low for a moment, then let go with no pull, and read 10 µs later. A pull-up has
  brought it back high by then: 47K and 30 pF is 1.4 µs a time constant. With none, the pin stays low: the most it
  can leak, 250 nA, would raise it by about 0.2 V in that time.
- **Not the processor's pull-downs:** the first plan read the pins against them. They are 30K to 50K, and against
  the test module's 47K pull-ups a pin would sit at about 1.5 V, which is neither high nor low.
- **A reset in the middle of a read** can leave the card holding DAT1 or DAT2 low. So PC12 is pulsed about 2000 times
  while the pins are read, and a pin counts as high if it is ever high. On an SDIO board that clocks the card to the
  end of its block, 1042 clocks at most. On a V1.2 PC12 is the card's data in, with no clock, and the pulses do
  nothing.

### Freeing the straps: not needed

The pull-ups could replace the straps, which would give back PF6 and PF9. It is not proposed:

- **No pin is short.** With the interrupt on PC13, PB2 (58), PB10 (79), PG9 (152) and PB6 (164) are still not
  connected.
- **Released firmware should still start the board.** It finds the V1.2's straps, and everything should work but the
  card, which is "not found". With PF9 released it would start as a G1, with a G1's clock and SDRAM settings.
- **The G1 and G2 stay out of it.** Without the straps, the pull-ups would have to be read on every board.

If a pin is ever wanted, PF6 can go. PF9 should stay.

## Is the H743's SDIO robust?

Yes, the hardware. The bad reputation is mostly that of ST's software.

- **The errata:** six for SDMMC. Five are only on the old revisions Y and W. The sixth is on every revision: the end
  bits of a reply and of data read are not checked, which ST says causes no failure.
- **Others use it:** ArduPilot's
  [Matek H743](https://github.com/ArduPilot/ardupilot/blob/master/libraries/AP_HAL_ChibiOS/hwdef/MatekH743/hwdef.dat)
  has a card on the same six pins, in 4-bit mode. PX4's
  [FMU v6C](https://github.com/PX4/PX4-Autopilot/blob/main/boards/px4/fmu-v6c/nuttx-config/include/board.h), also an
  H743, runs its card at 24 MHz.
- **The complaints** on ST's forum mostly involve the HAL and CubeMX's code, the cache, or a clock too fast for the
  wiring. [Some](https://community.st.com/stm32-mcus-embedded-software-32/stm32h743-unreliable-micro-sd-transfers-83825)
  were never explained. In those read for this review ST confirmed no fault in the chip. The CMM2 would use neither
  the HAL's SD driver nor CubeMX's.
- **Errors would be seen.** Today's SPI driver throws away the CRC of the data it reads, and sends a dummy one with the
  data it writes. SDMMC checks and makes a CRC for each data line.
- **The timing at 48 MHz:** a card may take 14 ns of the 20.8 ns to put out its data, and the H743 wants it 3 ns
  before the clock. That leaves 3.8 ns for the tracks both ways, which need under 1 ns.

## Firmware

The base is misc/SDIO.c of the PicoMite (a23b7fb, 7 December), which runs a card in 4-bit mode on the RP2350 boards,
the PC3 among them. It was written from the SD specification, with no code from elsewhere.

### What moves

| In SDIO.c | On the CMM2 |
|---|---|
| `sdio_disk_initialize`, `_read`, `_write`, `_ioctl` | Nearly as they are |
| `read_once`, `write_once`, `sdio_stop`, `sdio_cmd6`: retries and recovery | Nearly as they are |
| `sdio_command` | Rewritten: SDMMC's ARG, CMD and RESP registers |
| `sdio_rx`, `sdio_tx_block`, `sdio_wait_ready` | Rewritten: SDMMC's FIFO, its CRC checks and its busy flag |
| `sdio_slower` | Kept, but as steps of the clock: 48, 24, then 12 MHz |
| `sdio_settle`'s test read of 32 sectors | Kept, to choose the clock at the start |
| The PIO programs, CRC7 and CRC16, the sample points | Not needed: the hardware's work |

It meets FatFs at the same place as the SPI driver: the `sd_disk_` functions of
[Src/mmc_stm32.c](../Src/mmc_stm32.c) test which board it is and call it.

### What to change

1. **Board detection:** `sdio_detect()`, called just after `getVersion()`, sets `SDIOcard` when PC9 and PC10 come
   back high (above). It turns on port C's clock itself, as `getVersion()` does port F's.
2. **Leave the pins alone on an SDIO board:**
   - `MX_GPIO_Init` makes PD2 an output, high.
   - `MX_SPI3_Init` and `MX_SD_SPI_Init` give PC10-PC12 to SPI3.
   - `InitFileIO` makes PC10-PC12 GPIOs for OPTION SD TIMING NORMAL.
3. **The pins:** PC8-PC12 and PD2, alternate function 12.
4. **The clock:** PLL1Q or PLL2R, whichever gives the card the faster clock up to 50 MHz, chosen at each mount
   (12 December, after the test rig): on a G3 PLL1Q, 48 MHz at CLKDIV 0 (PLL2R is 240 MHz, which gives only 40); on a
   G1 PLL2R, 200 MHz, 50 MHz at CLKDIV 2 (PLL1Q is 40 MHz). 400 kHz for the start.
5. **The transfers:** the processor moves the data, not DMA, with SDMMC's hardware flow control on (below).
6. **Keep what the SPI driver does besides:** the SD LED (`SD_LED_Triggered`), `diskcheckrate`, and `routinechecks(0)`
   after each block, which keeps USB going. Card detect and write protect are as now (`disk_timerproc`).
7. **`GET_SECTOR_COUNT` must write an `LBA_t`.** FatFs here has 64-bit sector numbers (`FF_LBA64`). SDIO.c writes 32
   bits, and so does the SPI driver. Only `f_mkfs` and `f_fdisk` ask, and nothing calls them today.
8. **OPTION SD TIMING is ignored on an SDIO board** (Peter, 11 December). It is taken, saved and listed as now, and
   has no effect: the card runs the same whichever is set.

### Why not DMA

- **The cache and the DMA's reach** are behind many of the troubles reported by others.
- **SDMMC1's DMA reaches only the AXI SRAM, the SDRAM and the QSPI.** It cannot reach the DTCM or the D2 RAM, where
  FatFs's buffers may be. SDIO.c's own test, `NOT_SRAM`, would not catch it: it takes 0x20000000 and above as safe,
  and on the H743 that is the DTCM.
- **Nothing is lost.** The SPI driver keeps the processor for the whole transfer as it is. With flow control on, the
  card's clock stops if an interrupt holds the processor up, so nothing overruns.

### The read left open

SDIO.c ends a read with the card still in the middle of it and the clock stopped, so that a read that carries on from
there needs no command. That makes reading a file in small pieces fast. The PIO stops the clock simply by stopping.

On the H743 it would take flow control to do it, with one long transfer left unfinished, and that is untried. The
first version should end each read with CMD12. Leaving reads open can come later, once the rest is proved.

12 December: the driver reads ahead instead. When single-sector reads come in order it fetches the next 8 sectors with
one command and serves the reads after from them. On the rig INPUT$ over 1.48 MB went from 1.66 s to 0.27 s.

## The sdio branch

*11 December 2026: written and built. 12 December: run on the test rig below, where it needed CMD held high between
commands and a 50 MHz clock to read cleanly; the read-ahead, write protect and the kernel clock's choice came the same
day (the branch's log).* The firmware above is on the `sdio` branch, in its own clone (`CMM2V1.5-sdio`, beside this
folder), so that nothing reaches `threads` or `main` until it has been tested.

| File | What |
|---|---|
| [Src/sdio_stm32.c](../Src/sdio_stm32.c), [Inc/sdio_stm32.h](../Inc/sdio_stm32.h) | The driver, the detection and OPTION SDIO TEST |
| [Src/mmc_stm32.c](../Src/mmc_stm32.c) | The `sd_disk_` functions hand over to it; card detect and write protect as for SPI, unless the test rig's CD INVERT is set |
| [Src/main.c](../Src/main.c) | `sdio_detect()` after `getVersion()`; PD2 left alone; OPTION SD TIMING ignored |
| [Src/MiscSTM32.c](../Src/MiscSTM32.c) | OPTION SDIO TEST |

Where it differs from the plan above:

- **It looks for the pull-ups on every board** (`SDIO_ANYBOARD` in sdio_stm32.h), so that it can be tried on a
  CoreH743I. The test is safe on every board (above). Set it to 0 to look only on a board with a V1.2's straps.
- **Card detect and write protect are as for SPI:** the SDIO board keeps the same socket (Peter, 12 December).
  Only on the microSD test rig, whose switch is the other way round and which has no write protect, does
  `OPTION SDIO TEST CD INVERT` turn card detect over and ignore write protect, until a restart.
- **OPTION SDIO TEST** (a development command, described at the end of sdio_stm32.c) reports the clock and the error
  counts, times raw reads and file writes and reads with a check, sets the clock divider and the pins' speed, and can
  invert card detect until a restart, for a module whose switch is the other way round.

### The test rig

A CoreH743I (a G1's processor module) on Waveshare's own OpenH743I-C carrier, with the microSD module the PicoMite
used for its SDIO tests. The module has 47K pull-ups on CMD and DAT0-DAT3; CLK is wired straight to PC12, with no
series resistor, for the first tests.

| Module | Processor | On the carrier |
|---|---|---|
| DAT0 | PC8 | SDMMC header P6, pin 3 |
| CMD | PD2 | P6 pin 4 |
| CLK | PC12 | P6 pin 5 |
| DAT3 | PC11 | P6 pin 6 |
| DAT2 | PC10 | P6 pin 7 |
| DAT1 | PC9 | P6 pin 8 |
| CD | PD3 | DCMI header P13, pin 9 (P6 pin 9 goes to PC13 through JMP1: leave JMP1 off) |
| 3.3 V, GND | | P6 pins 1 and 2 |

- **The console:** the carrier's CP2102, on UART1, with JMP2's jumpers on 1-2 (PA9) and 3-4 (PA10), at 115200.
  The core board's PA9-VBUS jumper must be off.
- **H1** (PC10 or PB13 to I2S3's clock) without a jumper on 1-2, which would put PC10 on the I2S header.
- **The clock:** a G1 runs at 400 MHz unless OPTION OVERCLOCK ON, so PLL1Q is 40 MHz; the driver takes PLL2R
  (200 MHz) instead and runs the card at 50 MHz. On the rig 50 MHz was clean and 40 MHz marginal.
- **A revision Y chip** (a G1 at 400 MHz has one): its five extra SDMMC errata are for features the driver does not
  use, and it starts every transfer with its command, never DTEN (2.8.4).
- **What it cannot show:** the SDIO board's own tracks at 48 MHz, and the card beside HDMI and the on-board Wi-Fi.

## Tests

On the first SDIO board:

- **Detection:** with no card, with each card, and after a reset in the middle of a read and of a write. The
  PicoMite's notes have a reset in the middle of a transfer as not yet tried, and here the detection depends on it
  too.
- **Cards:** High Speed and Default Speed, SDHC and SDXC, and an old card of 2 GB or less.
- **Soak:** 60 MB written and verified, then 360 MB read and verified, at 48 MHz, with the CRC errors, timeouts and
  retries counted. The PicoMite's, the same size on a Pico Computer 2, had none.
- **The rig's failures:** OPTION SDIO TEST SCAN of files of 0xF0s, 0xFFs and random data (all four DAT lines switching
  together), at 48 MHz and at CLOCK 4 and 8, with CMDHI 1 and 0. On the hand-wired rig slower clocks were worse; on the
  board none should fail.
- **With everything else going:** Wi-Fi, Bluetooth audio, a WAV file playing, USB, and the highest video mode.
- **Changing the card** with the board running.
- **HDMI:** it starts as before, with the interrupt moved.
- **OPTION SD TIMING** NORMAL and FAST: no difference.
- **Older firmware** on the SDIO board: it starts as a G3 with Wi-Fi, and reports no card.

Regression: a G1, a G2 and a G3 V1.2 each start as the same board, with the card on SPI as before.

## Decided (Peter, 11 and 12 December 2026)

1. The HDMI interrupt moves to PC13. The other choice was to leave it unconnected.
2. R164 is 1 ohm. The other choice was 0.
3. OPTION SD TIMING is ignored on an SDIO board. The other choice was to refuse it.

Then (12 December):

4. The SDIO board keeps the full-size socket: card detect and write protect have the main firmware's sense.
5. The console's CH340C becomes a CH343K, as on the PC3.
