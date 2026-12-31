/* WebMite_cmm2.c: the Colour Maximite 2's side of the PicoMite's network code (Src/net/picomite, docs/Web_Plan.md,
   step 2).
     - The globals the PicoMite defines in its PicoMite.c, misc/Custom.c, core/MM_Misc.c and misc/FileIO.c, with their
       values there.
     - Its file and time helpers on the CMM2's FatFS and clock: ExistsFile, FileSize, SDCardConfigured,
       set_time_epoch_us (WEB NTP's time: the PicoMite's uptime offset, and the CMM2's date and time and its RTC too).
     - The network block (NetBlock.h): on a G2 or G3, the 128 KB of MMBasic's SDRAM heap below the executable window,
       kept out of the heap at every wipe (Memory.c HeapWipe: WebBlockMark). A G1's comes with step 7 of the plan (the
       top of its display memory); until then Wi-Fi does not start on a G1.
     - Wi-Fi's start at power-up with OPTION WIFI (the PicoMite's main: cyw43_arch_init_with_country, then WebConnect),
       after a check that the module is there.
     - WebPoll: the network pumped from routinechecks' full checks, on its 1 ms tick (main.c). Never from the flash
       writer's loops, which call routinechecks(0): the network code is in bank 2, which stalls while a sector of it is
       erased or written. */
#include "WebMite_cmm2.h"
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include <time.h>
#include "NetBlock.h"
#include "picomite/BTController.h"                // (Src/net/bt/picomite: a USB Bluetooth dongle)
#include "pico/cyw43_arch.h"
#include "lwip/netif.h"
#include "picomite/WiFi.h"
#include "cyw43_fw_cmm2.h"                     // (cyw43_fw_release)
#define BT_HEAP_NO_MACROS
#include "bt_heap.h"                            // (Bluetooth's block: its size and BtHeapInit)

/* ---- the PicoMite's globals ---- */
volatile int WIFIconnected = 0;                 // (PicoMite.c)
volatile int LastWifiErr = 0;
volatile int scantimer = 0;
int startupcomplete = 0;
int WebScanActive = 0;
volatile bool TCPreceived = false;              // (misc/Custom.c)
char *TCPreceiveInterrupt = NULL;
static int NetHold;                                  // a G1's display memory lent (WebLend, WebGiveBack)
int WebNetHeld(void) { return NetHold; }             // (LoaderNet.c's pump: nothing to pump while it is lent)
char *MQTTInterrupt = NULL;                     // (core/MM_Misc.c)
volatile bool MQTTComplete = false;
char *UDPinterrupt = NULL;
volatile bool UDPreceive = false;
int64_t TimeOffsetToUptime = 1704067200;        // (1 Jan 2024, the PicoMite's: WebStart sets it from the CMM2's clock)
uint32_t TimeSubSecondUs = 0;
int FatFSFileSystem = 1;                        // (misc/FileIO.c: 0 is the PicoMite's flash drive; the CMM2's are FatFS)
char id_out[12];                                // (PicoMite.c: the board's ID, for the default host name)
int clocktimer = 0;

_Static_assert(STRINGSIZE == 256, "WebMite_cmm2.h declares MQTT's buffers with the PicoMite's STRINGSIZE");

/* ---- files ---- */
// a name as BasicFileOpen (FileIO.c) makes it: the directory through fullpath, the current drive's root for "/x"
static void net_fullname(char *fname, char *out) {
    char pp[FF_MAX_LFN] = {0};
    char q[FF_MAX_LFN] = {0};
    if (!SplitPath(fname, q, pp) || !JoinPath(q, pp, out)) // (checked: a copy of the split and join that ran a long name
        out[0] = 0;                                         // from a web request over the stack, #22)
}

static int net_stat(char *p, FILINFO *f) {
    char q[FF_MAX_LFN];
    if (!InitSDCard()) return -1;
    net_fullname(p, q);
    memset(f, 0, sizeof(FILINFO));
    FSerror = f_stat(q, f);
    return FSerror == FR_OK && !(f->fattrib & AM_DIR);
}

int ExistsFile(char *p) {
    FILINFO f;
    return net_stat(p, &f);
}

int FileSize(char *p) {
    FILINFO f;
    int r = net_stat(p, &f);
    return r < 0 ? -1 : r ? (int)f.fsize : 0;
}

int SDCardConfigured(void) {
    return 1;                                   // (the CMM2 always has its card slot)
}

/* ---- time ---- */
// WEB NTP's time, UTC (the PicoMite's, core/MM_Misc.c): the CMM2's clock set to it, which holds UTC (Src/Clock.c: the
// H743's RTC, and the DS3231 with OPTION DS3231 ON, or the next copy from it put the old time back), then the
// PicoMite's uptime offset to the microsecond
void set_time_epoch_us(int64_t epoch_us) {
    const uint64_t now = time_us_64();
    ClockNTP(epoch_us);                                             // (to the RTC's 4096th of a second: it was the whole second)
    const uint32_t sub = (uint32_t)(epoch_us % 1000000);
    TimeSubSecondUs = (uint32_t)((now % 1000000 + 1000000 - sub) % 1000000); // so that (now - phase) % 1000000 == sub
    TimeOffsetToUptime = epoch_us / 1000000 - (int64_t)((now - TimeSubSecondUs) / 1000000);
}

// the PicoMite's uptime offset from the CMM2's clock, so that mbedTLS's time is the real one, in UTC: whenever the
// clock is set (ClockSetUTC: TIME$ =, DATE$ =, a GPS), and at the WiFi's start. (It was set at the WiFi's start alone,
// from the date and time as they stood, so TLS did not see a clock set later.)
void NetClockSet(long long utc) {
    TimeSubSecondUs = 0;
    TimeOffsetToUptime = (int64_t)utc - (int64_t)(time_us_64() / 1000000);
}

/* ---- the board's name on the network ---- */
// the board's ID, which OPTION WIFI's default host name ends with. That name is CMM2 and the ID: it was the PicoMite's, PICO
// and the ID, until 17 Dec 2026, so one saved before then is put right as the options are loaded (LoadOptions, flash.c). A
// name the user gave is left as it is.
void WebNameSet(void) {
    uint32_t w = HAL_GetUIDw0() ^ HAL_GetUIDw1() ^ HAL_GetUIDw2();
    sprintf(id_out, "%08lX", (unsigned long)w);
    if (!memcmp(Option.hostname, "PICO", 4) && !strcmp((char *)Option.hostname + 4, id_out)) memcpy(Option.hostname, "CMM2", 4);
}

/* ---- the network block ---- */
// at start-up, before the first InitHeap: the block's place when OPTION RADIO's WiFi half is on (a G2 or G3), with a
// network to join or not: WEB SCAN needs none (Peter, 25 Dec 2026; it was only with OPTION WIFI set)
void WebBlockSet(void) {
    WebNameSet();
    NetBlock = NULL;
    if (RadioWifiOn())                                  // (a G1: the display memory's top 128 KB, Memory.h)
        NetBlock = (uint8_t *)(G1Hardware ? G1_NET_BLOCK : SDRAMEXEC - NET_BLOCK_SIZE);
    BtBlock = NULL;                                     // and Bluetooth's heap, below the network block's place
    if (RadioBtOn())
        BtBlock = (uint8_t *)(SDRAMEXEC - (G1Hardware ? 0 : NET_BLOCK_SIZE) - BT_BLOCK_SIZE);
}

// Bluetooth's block (Inc/net/bt_heap.h): BT_BLOCK_SIZE of MMBasic's SDRAM heap at a fixed place, kept out of it as the
// network block is, whose memory BTstack and the PicoMite's Bluetooth host take (Src/net/bt/bt_heap.c)
uint8_t *BtBlock;
int BtBlockInHeap(void **addr, int *size) {
    if (BtBlock == NULL) return 0;
    *addr = BtBlock;
    *size = BT_BLOCK_SIZE;
    return 1;
}

// OPTION RADIO: Bluetooth's half on (cyw43_arch_cmm2.c, which sets BTstack up with the chip as pico-sdk's does)
int RadioBt(void) {
    return RadioBtOn();
}

// the block's pages kept out of MMBasic's SDRAM heap (HeapWipe): its contents are lwIP's and outlive RUN and NEW
int WebBlockInHeap(void **addr, int *size) {
    if (NetBlock == NULL || G1Hardware) return 0;
    *addr = NetBlock;
    *size = NET_BLOCK_SIZE;
    return 1;
}

/* ---- start-up ---- */
static void reserve_pins(void);

// with no module answering: the network block given back to the heap, SPI2 off, and pins 32, 33, 38 and 40 as they are
// without OPTION WIFI (not configured), so that the header's passed-through pins work as before. (A G3 V1.2's module
// is on the board, on SPI6: the connector's pins and SPI2 were never Wi-Fi's there.)
static void release_net(void) {
    void *b = NetBlock;
    NetBlock = NULL;
    if (b && !G1Hardware) FreeMemory(b);                // (a G1's is display memory, not the heap's)
}
/* Bluetooth's block is kept with no module answering (19 December 2026): a USB dongle is Bluetooth without the module,
   and WebStart has already set BTstack up over the block (BtHeapInit, then cyw43_arch_init). Given back, the block was
   BASIC's memory while BTstack, started again on the dongle, still took from it: a program's large array overwrote it,
   and a G2 with a USB Wi-Fi adapter and a dongle crashed in memset as RUN started a program, or Bluetooth stopped for
   good the next time the speaker's stream started. With OPTION RADIO's Bluetooth half on, its 64 KB are Bluetooth's
   from start-up, as the manual says; OPTION RADIO WEB or NONE gives them back. */
static void release_bt(void) {
}
static void release_pins(void) {
    if (RM2OnBoard) {
        SPI6->CR1 = 0;
        GPIOF->BSRR = 1u << (8 + 16);                   // the module off (WL_ON, PF8), as pin 32 freed turns the
        return;                                         // add-on's off
    }
    SPI2->CR1 = 0;
    ExtCfg(32, EXT_NOT_CONFIG, 0);
    ExtCfg(33, EXT_NOT_CONFIG, 0);
    ExtCfg(38, EXT_NOT_CONFIG, 0);
    ExtCfg(40, EXT_NOT_CONFIG, 0);
}
static void release_all(void) {
    release_net();
    release_bt();
    release_pins();
}

/* ---- the USB Wi-Fi adapter (Src/net/USBWiFi_cmm2.c, usbwifi/CMM2_Plan.md in the PicoMite's repository) ----
   A G1 or G2 (or a G3 before V1.2) whose add-on module did not answer takes a Pico W or Pico 2 W on USB instead (Peter,
   18 Dec 2026, C2: "which ever is easiest to code", so the module is looked for first, as before). One that is set up
   by then is taken at once; otherwise the start goes on without waiting, and it is looked for once more 5 s later (C3:
   "don't wait but set a timer for say 5 seconds and re-evaluate then"), from WebPoll. Its network block stays out of
   the heap until then: lwIP's buffers are in it with the adapter too. No Bluetooth comes from it (C4). */
extern int WifiOnAdapter;                               // (uw_dispatch.c: every network call to the adapter's)
extern bool usbwifi_here(void);                         // (USBWiFi_cmm2.c: set up and answering)
static uint32_t adapter_look_ms;                        // when to look for it again (0: not to)
#define ADAPTER_LOOK_MS 5000

static int adapter_start(void) {
    WifiOnAdapter = 1;
    if (cyw43_arch_init_with_country(wifi_country_to_cyw43(Option.wifi_country_code)) != 0) {
        WifiOnAdapter = 0;
        return 0;
    }
    cyw43_arch_enable_sta_mode();
    if (!CurrentLinePtr && !LoaderActive) MMPrintString("WiFi on the USB adapter\r\n");    // (not into a program's output)
    startupcomplete = 1;
    WebConnectBoot();
    return 1;
}

static void adapter_look(void) {
    adapter_look_ms = 0;
    if (usbwifi_here() && adapter_start()) return;
    if (!CurrentLinePtr && !LoaderActive) MMPrintString("WiFi not found\r\n");
    release_net();
}

int WebLooking(void) {
    return adapter_look_ms != 0;
}
// a G3 V1.2 built without its RM2 module (the straps, PF6 and PF9 low, say it is on the board, and nothing answered):
// OPTION RADIO NONE saved, as a board with no module has by default, so that later starts do not look for it again and
// the user is left at the prompt; OPTION WIFI or OPTION RADIO turn it on again. The sound comes off Bluetooth with it.
// (An add-on module's OPTION RADIO is kept: it may only be unplugged for now.) A save that finds no RAM for the
// sector's copy leaves the option set until the next start, which then tries again.
static void radio_none(void) {
    extern int OptionSaveSoft;
    Option.Radio = RADIO_WIFI_OFF | RADIO_BT_OFF | RADIO_NONE_SET;
    Option.audio_bluetooth = 0;
    OptionSaveSoft = 1;
    SaveOptions(1);
    MMPrintString("No module on this board: OPTION RADIO NONE\r\n");
}
// OPTION RADIO's halves (the PicoMite PC3's): the WiFi with its half on, Bluetooth with its own
// (docs/Bluetooth_Plan.md). With no OPTION WIFI the WiFi is up and joins nothing (wj_connect, picomite/WiFi.c), as the
// PicoMite's is: WEB SCAN lists the networks, and WEB CONNECT can join one. Both on the one chip: one cyw43_arch_init
// (which also sets BTstack up with Bluetooth's half on: cyw43_arch_cmm2.c), then the WiFi's join and the Bluetooth
// host's start, as the PC3's main has them.
void WebStart(void) {
    int wifi = RadioWifiOn(), bt = RadioBtOn() && BtBlock != NULL, up;
    if (!wifi && !bt) return;
    if (wifi && NetBlock == NULL) return;
    if (bt) BtHeapInit(BtBlock, BT_BLOCK_SIZE);         // (its heap, before cyw43_arch_init sets BTstack up)
    NetClockSet(ClockUTC());
    if (cyw43_arch_init_with_country(wifi_country_to_cyw43(Option.wifi_country_code)) != 0) return;
    cyw43_state.trace_flags |= CYW43_TRACE_ASYNC_EV;    // (the chip's events to the radio's log: cyw43_driver_cmm2.c)
    if (wifi) {
        cyw43_arch_enable_sta_mode();           // (the chip's firmware loaded: a missing module fails here)
        up = (cyw43_state.itf_state & (1 << CYW43_ITF_STA)) != 0;   // (no answer to the gSPI test read: no module)
    } else {
        up = 1;
    }
    if (up && bt)                               // Bluetooth's patch, now (the chip's firmware too if the WiFi is off):
        up = cyw43_bluetooth_hci_init() == 0;   // what BTstack's HCI transport asks for when Bluetooth starts
    cyw43_fw_release();                         // (the firmware's inflated copy: Src/net/cyw43_fw_cmm2.c)
    if (!up) {
        MMPrintString("WiFi module not found\r\n");
        cyw43_arch_deinit();
        if (wifi && !RM2OnBoard) {              // the USB Wi-Fi adapter instead, now or in 5 s (above)
            release_bt();                       // (as before: no module, no Bluetooth block)
            release_pins();                     // (the connector's four pins free again: the module is not there)
            if (usbwifi_here() && adapter_start()) return;
            adapter_look_ms = cyw43_hal_ticks_ms() + ADAPTER_LOOK_MS;
            if (!adapter_look_ms) adapter_look_ms = 1;
            return;
        }
        release_all();                          // the board as without OPTION WIFI: the block back in the heap,
        if (RM2OnBoard) radio_none();           // SPI2 off and the four pins free again; a G3 V1.2 without its module:
        return;                                 // OPTION RADIO NONE
    }
    reserve_pins();
    if (wifi) {
        startupcomplete = 1;
        WebConnectBoot();                       // (not waited for: Src/net/picomite/WiFi.c)
    }
    if (bt) {
        extern void btc_chip_ready(void);       // (bt/picomite/BTController.c: the Bluetooth host is started on it by
        btc_chip_ready();                       // BtService, unless there is a USB dongle)
    }
}

/* ---- the Bluetooth host's start, and a USB dongle (17 Dec 2026, docs/Bluetooth_Plan.md) ----
   From the main loop's full checks. Bluetooth's block is taken at start-up with OPTION RADIO's half on (WebBlockSet); for a
   dongle without it, it is taken when the dongle comes, if those pages of the heap are free: if a program has them, the
   dongle waits until it ends. Once taken it is kept until the next restart. */
void BtService(void) {
    extern bool usbbt_here(void);
    extern void btc_service(void);
    extern volatile int BTController;
    extern int HeapTake(void *addr, int size);
    extern int BtStarted;
    static int heap_set;                        // (in the radio's bss: a G1's WebGiveBack clears it with BTstack's)
    if (NetHold) return;
    if (usbbt_here() && !RadioBtOn() && !heap_set) {   // (with Bluetooth's half on its block is kept: release_bt)
        uint8_t *b = BtBlock ? BtBlock : (uint8_t *)(SDRAMEXEC - (G1Hardware ? 0 : NET_BLOCK_SIZE) - BT_BLOCK_SIZE);
        if (BtBlock == NULL && !HeapTake(b, BT_BLOCK_SIZE)) return;
        BtBlock = b;
        BtHeapInit(BtBlock, BT_BLOCK_SIZE);
        heap_set = 1;
    }
    btc_service();
    BtStarted = BTController != 0;
}

/* ---- the Bluetooth poll ---- */
// from routinechecks' full checks and CheckAbort (main.c), as the PicoMite PC3's ProcessBT(): the radio, BTstack's work,
// the notices its callbacks posted, the pairings' save. Not again from inside itself, nor while a G1's display memory
// is lent (WebLend), nor from a callback of the radio's poll, whichever poll that is (WebInCallback: cyw43_arch_cmm2.c).
// While a loadable program runs it is called from the program's own polls (Loader.c's poll, LoaderNet.c's net_poll).
int BtStarted;
volatile uint32_t BtLastPoll;                   // (the 1 ms tick's count at the last one: LoaderNet.c's pump_due)
static int BtBusy, WebBusy;
void BtPoll(void) {
    extern void bt_keyboard_poll(void);
    if (BtBusy || WebInCallback || NetHold || !BtStarted) return;
    BtLastPoll = HAL_GetTick();
    BtBusy = 1;
    bt_keyboard_poll();
    BtBusy = 0;
}

// from error() (MMBasic.c): an error raised in either poll, the TCP server's "No response to request" say, leaves by
// longjmp. Its flag was left set, and the network was then not polled again until the next restart.
void NetErrorRelease(void) {
    BtBusy = WebBusy = WebInCallback = 0;   // (a WEB command the error ended: ThreadErrorRelease, which knows whose it is)
}

// from the loader as it clears up after a program (Loader.c): 1, no poll of the network and so no error from it, which
// would leave the rest of that undone; then 0
void NetPollHold(int on) {
    WebBusy = on;
}

/* ---- the poll ---- */
// from routinechecks' full checks (main.c), on its 1 ms tick: the PicoMite's CheckAbort's ProcessWeb(1). Not again
// from inside itself, nor from a callback of the radio's poll that prints (WebInCallback: cyw43_arch_cmm2.c).
/* WEB: the PicoMite's cmd_web, with the network the running thread's for the command (ThreadNetEnter, Thread.c), so
   that one thread at a time is in the network's code (docs/Threads_Plan.md, Stage 4b). With no thread, cmd_web. */
void cmd_web_threads(void) {
    extern void cmd_web(void);
    extern int ThreadNetEnter(int k);
    extern void ThreadNetLeave(int k);
    extern const volatile void *WebHeld;
    if (!ThreadNetEnter(0)) return;                                 // (an interrupt first: this statement again after it)
    cmd_web();
    WebHeld = NULL;                                                 // (WebScanStop, picomite/WiFi.c)
    ThreadNetLeave(0);
}

/* BLUETOOTH: the PicoMite's cmd_bluetooth, with Bluetooth the running thread's for the command, as WEB (Thread.c) */
void cmd_bluetooth_threads(void) {
    extern void cmd_bluetooth(void);
    extern int ThreadNetEnter(int k);
    extern void ThreadNetLeave(int k);
    if (!ThreadNetEnter(1)) return;
    cmd_bluetooth();
    ThreadNetLeave(1);
}

/* In a WEB command's wait (the PicoMite's loops, each poll followed by this: tools/net_yield.py): the program's other
   threads run meanwhile. Never in ProcessWeb or lwIP's callbacks, which every thread's CheckAbort reaches. */
void NetYield(void) {
    extern int ThreadCount;
    extern void ThreadPoll(void);
    if (ThreadCount) ThreadPoll();
    /* Bluetooth too (Peter, 18 December 2026): a WEB command's wait (Src/net/picomite/MMTCPclient.c's DNS, connect,
       TLS open and reads) did not reach BtPoll, which routinechecks calls, so a speaker on a USB Bluetooth dongle
       stopped for as long as it waited: 0.5-1.5 s for a TLS connection through the USB Wi-Fi adapter. BtPoll refuses
       from inside itself, from a callback of the radio's poll and while a G1's display memory is lent. As the
       PicoMite's NetYield (core/MMBasic.h, NETYIELD_BT).
       Once a millisecond at most (19 December 2026): a WEB command's wait loop (WEB SCAN's, ProcessWeb and NetYield over
       and over for 500 ms) called it thousands of times a millisecond, and bt_keyboard_poll's own throttle lets one call
       in a hundred through whatever the time, so the dongle's endpoints were polled so often that the USB Wi-Fi
       adapter's frames on the same USB were lost: on a G2 with both, WEB SCAN found nothing, the dongle dropped off
       the USB and came back, and once the board lost its network until it was restarted. As routinechecks's 1 ms tick. */
    if (HAL_GetTick() != BtLastPoll)
        BtPoll();
}

// the link's changes to the radio's log (cyw43_driver_cmm2.c): the join's state (cyw43.h's WIFI_JOIN_STATE_*: 1, the
// state of a join under way, is also that of a join done, as cyw43_ctrl.c folds its 0xE01 back to it), the interface's
// link, up and address bits (1, 2, 4: 7 is all well) and the SPI transfers that failed
static void web_log_link(void) {
    static uint32_t join = 0xFFFFFFFFu, errs;
    static int link = -1;
    extern uint32_t cyw43_cmm2_bus_errors(void);
    struct netif *n = &cyw43_state.netif[CYW43_ITF_STA];
    int l = (netif_is_link_up(n) ? 1 : 0) | (netif_is_up(n) ? 2 : 0) | (ip4_addr_isany_val(*netif_ip4_addr(n)) ? 0 : 4);
    uint32_t e = cyw43_cmm2_bus_errors();
    if (cyw43_state.wifi_join_state != join || l != link || e != errs)
        cyw43_cmm2_log("link: join 0x%lX, netif %d, bus errors %lu\n",
                       (unsigned long)cyw43_state.wifi_join_state, l, (unsigned long)e);
    join = cyw43_state.wifi_join_state;
    link = l;
    errs = e;
}

void WebPoll(void) {
    if (adapter_look_ms && !WebBusy && !WebInCallback && (int32_t)(cyw43_hal_ticks_ms() - adapter_look_ms) >= 0) {
        WebBusy = 1;
        adapter_look();                         // (the USB Wi-Fi adapter's second look, 5 s after the start)
        WebBusy = 0;
    }
    if (WebBusy || WebInCallback || NetHold || !(WIFIconnected || WebScanActive || WifiJoining)) return;
    WebBusy = 1;
    ProcessWeb(1);
    NtpService();                                       // (the start-up's NTP, if its answer is still awaited: MMntp.c)
    web_log_link();
    WebBusy = 0;
}

/* ---- OPTION, OPTION LIST and MM.INFO: the PicoMite's (core/MM_Misc.c, PICOMITEWEB), with the CMM2's PO, getargs,
   SaveOptions(1) and SoftReset(). Called by MiscSTM32.c's cmd_option and printoptions, and MM_Misc.c's fun_info. ---- */
extern void PO(char *s, int m);
extern void PO2Str(char *s1, const char *s2, int m);
extern void PO2Int(char *s1, int64_t n);
extern void PO3Int(char *s1, int64_t n1, int64_t n2);

// OPTION WIFI, RADIO, TCP SERVER PORT, UDP SERVER PORT, TELNET CONSOLE, TFTP, WEB MESSAGES: 1 if it was one of them
int WebOption(char *cmdline) {
    char *tp;
    /* OPTION RADIO BOTH | WEB | BLUETOOTH | NONE: the PicoMite PC3's, which halves of the radio the next start brings
       up. With WEB or NONE the Bluetooth host is not started; with BLUETOOTH or NONE the WiFi is left down (no join,
       no servers) and the WEB commands refuse. The stored WiFi network and the Bluetooth pairings are kept. Saved,
       then a restart. On the CMM2, whose module is optional, NONE is the default, and OPTION WIFI turns the WiFi's
       half on (docs/Bluetooth_Plan.md); a G3 V1.2, with the module on its board, has WEB (LoadOptions, flash.c). */
    tp = checkstring(cmdline, "RADIO");
    if (tp) {
        uint8_t radio = 0;
        if (CurrentLinePtr) error("Invalid in a program");
        if (checkstring(tp, "BOTH")) radio = 0;
        else if (checkstring(tp, "WEB")) radio = RADIO_BT_OFF;
        else if (checkstring(tp, "BLUETOOTH")) radio = RADIO_WIFI_OFF;
        else if (checkstring(tp, "NONE")) radio = RADIO_WIFI_OFF | RADIO_BT_OFF | RADIO_NONE_SET;
        else error("Syntax: OPTION RADIO BOTH @ WEB @ BLUETOOTH @ NONE", '|', '|', '|');
        if ((radio & RADIO_BT_OFF) && Option.audio_bluetooth && BTController != BTC_DONGLE) error("Audio is on Bluetooth (OPTION AUDIO)");
        Option.Radio = radio;
        SaveOptions(1);
        SoftReset();
        return 1;
    }
    tp = checkstring(cmdline, "WEB MESSAGES");
    if (tp) {
        if (checkstring(tp, "OFF")) {
            optionsuppressstatus = 1;
            return 1;
        }
        if (checkstring(tp, "ON")) {
            optionsuppressstatus = 0;
            return 1;
        }
    }
    /* OPTION AUDIO BLUETOOTH [idle]: the sound to a Bluetooth speaker as well as the DACs (Src/net/bt/BTMite_cmm2.c,
       the PicoMite's BTAudio.c). idle is the seconds of silence before the stream is suspended, 0 for never (default
       60), kept as idle + 1 so that 0 means no Bluetooth. OPTION AUDIO DAC: the DACs only again. */
    tp = checkstring(cmdline, "AUDIO");
    if (tp) {
        char *p;
        if ((p = checkstring(tp, "BLUETOOTH"))) {
            int idle = 60;
            if (*p && *p != '\'') idle = getint((unsigned char *)p, 0, 250);
            if (!btc_available()) error(RadioBtOn() ? "Bluetooth not available" : "Bluetooth is off (OPTION RADIO)");
            if (Option.audio_bluetooth) {                       // already the output: only the timeout changes
                Option.audio_bluetooth = idle + 1;
                SaveOptions(1);
                return 1;
            }
            if (CurrentLinePtr) error("Invalid in a program");
            Option.audio_bluetooth = idle + 1;
            SaveOptions(1);
            SoftReset();
            return 1;
        }
        if (checkstring(tp, "DAC")) {
            if (!Option.audio_bluetooth) return 1;
            if (CurrentLinePtr) error("Invalid in a program");
            Option.audio_bluetooth = 0;
            SaveOptions(1);
            SoftReset();
            return 1;
        }
        if(PicoFlavour() != PICO_NONE) return 1;                    // (OPTION AUDIO I2S, DISABLE and pins: a PicoMite's wiring)
        error("Syntax: OPTION AUDIO BLUETOOTH [idle] @ DAC", '|');
    }
    tp = checkstring(cmdline, "WIFI");
    if (tp) {
        setwifi((unsigned char *)tp);
        if (*Option.SSID) Option.Radio &= ~(RADIO_WIFI_OFF | RADIO_NONE_SET);   // a network given: the WiFi's half of
        else if (!RM2OnBoard) Option.Radio |= RADIO_WIFI_OFF;   // OPTION RADIO on with it; OPTION WIFI "", "": off again, and
        SaveOptions(1);                                 // its memory and pins free. A G3's own stays, for WEB SCAN
        SoftReset();
        return 1;
    }
    tp = checkstring(cmdline, "TCP SERVER PORT");
    if (tp) {
        getargs(&tp, 3, ",");
        if (CurrentLinePtr) error("Invalid in a program");
        if (argc == 0) error("Syntax");
        int port = getint(argv[0], 0, 65535), ms = 5000;            // (both right first: the port alone was set, unsaved)
        if (argc == 3) ms = getint(argv[2], 1000, 20000);
        Option.TCP_PORT = port;
        Option.ServerResponceTime = ms;
        SaveOptions(1);
        SoftReset();
        return 1;
    }
    tp = checkstring(cmdline, "UDP SERVER PORT");
    if (tp) {
        getargs(&tp, 3, ",");
        if (CurrentLinePtr) error("Invalid in a program");
        if (argc == 0) error("Syntax");
        int port = getint(argv[0], 0, 65535), ms = 5000;
        if (argc == 3) ms = getint(argv[2], 1000, 20000);
        Option.UDP_PORT = port;
        Option.UDPServerResponceTime = ms;
        SaveOptions(1);
        SoftReset();
        return 1;
    }
    tp = checkstring(cmdline, "TELNET CONSOLE");
    if (tp) {
        if (CurrentLinePtr) error("Invalid in a program");
        if (checkstring(tp, "OFF")) Option.Telnet = 0;
        else if (checkstring(tp, "ON")) Option.Telnet = 1;
        else if (checkstring(tp, "ONLY")) Option.Telnet = -1;
        else error("Syntax");
        SaveOptions(1);
        SoftReset();
        return 1;
    }
    // (OPTION TIMEZONE is Src/Zone.c's, ZoneOption: a board without WiFi has it too)
    tp = checkstring(cmdline, "TFTP");
    if (tp) {
        if (CurrentLinePtr) error("Invalid in a program");
        if (checkstring(tp, "OFF") || checkstring(tp, "DISABLE")) Option.disabletftp = 1;
        else if (checkstring(tp, "ON") || checkstring(tp, "ENABLE")) Option.disabletftp = 0;
        else error("Syntax");
        SaveOptions(1);
        SoftReset();
        return 1;
    }
    return 0;
}

void WebOptionList(void) {
    if (*Option.SSID) {
        char password[] = "****************************************************************";
        password[strlen((char *)Option.PASSWORD)] = 0;
        PO("WIFI", 1);
        MMPrintString((char *)Option.SSID);
        MMPrintString(", ");
        MMPrintString(password);
        MMPrintString(", ");
        MMPrintString((char *)Option.hostname);
        if (*Option.ipaddress) {
            MMPrintString(", ");
            MMPrintString((char *)Option.ipaddress);
            MMPrintString(", ");
            MMPrintString((char *)Option.mask);
            MMPrintString(", ");
            MMPrintString((char *)Option.gateway);
        }
        if (Option.wifi_country_code) {
            MMPrintString(", ");
            MMPrintString((char *)wifi_country_to_string(Option.wifi_country_code));
        }
        MMPrintString("\r\n");
    }
    // OPTION RADIO, unless it is what OPTION WIFI alone gives (the WiFi's half on with a network, and on a G3 V1.2 without
    // one; Bluetooth's off)
    int radio = Option.Radio & (RADIO_WIFI_OFF | RADIO_BT_OFF);
    if (radio != (RADIO_BT_OFF | (*Option.SSID || RM2OnBoard ? 0 : RADIO_WIFI_OFF)))
        PO2Str("RADIO", radio == 0 ? "BOTH" : radio == RADIO_BT_OFF ? "WEB" : radio == RADIO_WIFI_OFF ? "BLUETOOTH" : "NONE", 1);
    if (Option.audio_bluetooth) PO2Int("AUDIO BLUETOOTH", Option.audio_bluetooth - 1);
    if (Option.TCP_PORT && Option.ServerResponceTime != 5000) PO3Int("TCP SERVER PORT", Option.TCP_PORT, Option.ServerResponceTime);
    if (Option.TCP_PORT && Option.ServerResponceTime == 5000) PO2Int("TCP SERVER PORT", Option.TCP_PORT);
    if (Option.UDP_PORT && Option.UDPServerResponceTime != 5000) PO3Int("UDP SERVER PORT", Option.UDP_PORT, Option.UDPServerResponceTime);
    if (Option.UDP_PORT && Option.UDPServerResponceTime == 5000) PO2Int("UDP SERVER PORT", Option.UDP_PORT);
    if (Option.Telnet == 1) PO2Str("TELNET", "CONSOLE ON", 1);
    if (Option.Telnet == -1) PO2Str("TELNET", "CONSOLE ONLY", 1);
    if (Option.disabletftp == 1) PO2Str("TFTP", "OFF", 1);
    ClockOptionList();                                  // OPTION TIMEZONE (Src/Clock.c)
}

// MM.INFO(TCP REQUEST n), (TCP PORT), (UDP PORT), (IP ADDRESS), (MAX CONNECTIONS), (WIFI STATUS), (TCPIP STATUS), (TELNET) and
// MM.INFO(OPTION SSID): 1 if it was one of them (iret or sret and targ set)
int WebInfo(char *ep) {
    char *tp;
    extern int GitInfo(char *ep);                      // MM.INFO(GIT STATUS): the GIT command's module (User.c), here
    if (GitInfo(ep)) return 1;                         // as MM.INFO's own code is in bank 1, which is full
    extern int TTFInfo(char *ep);                      // MM.INFO(TEXT WIDTH ...), (TEXT FIT ...): TTF.c
    if (TTFInfo(ep)) return 1;
    if ((tp = checkstring(ep, "BLUETOOTH"))) {          // MM.INFO(BLUETOOTH SPEAKER | KEYBOARD | SERIAL): the PicoMite's
        extern void bt_info(unsigned char *tp, char *out);   // (Src/net/bt/picomite/BTAudio.c)
        bt_info((unsigned char *)tp, (char *)sret);
        CtoM(sret);
        targ = T_STR;
        return 1;
    }
    if ((tp = checkstring(ep, "TCP REQUEST"))) {
        int i = getint(tp, 1, MaxPcb) - 1;
        iret = TCPstate ? TCPstate->inttrig[i] : 0;
        targ = T_INT;
        return 1;
    }
    if (checkstring(ep, "TCP PORT")) {
        iret = Option.TCP_PORT;
        targ = T_INT;
        return 1;
    }
    if (checkstring(ep, "UDP PORT")) {
        iret = Option.UDP_PORT;
        targ = T_INT;
        return 1;
    }
    if (checkstring(ep, "IP ADDRESS")) {
        if (CurrentLinePtr) {
            WifiJoinWait(0);                    // (a program's: the start-up's join, if its first try is still going on)
            sret = GetTempStrMemory();          // (the other threads ran in that wait: sret is one of theirs by now)
        }
        /* no interface at all if the radio didn't start */
        strcpy((char *)sret, netif_list ? ip4addr_ntoa(netif_ip4_addr(netif_list)) : "0.0.0.0");
        CtoM(sret);
        targ = T_STR;
        return 1;
    }
    if (checkstring(ep, "MAX CONNECTIONS")) {
        iret = MaxPcb;
        targ = T_INT;
        return 1;
    }
    if (checkstring(ep, "WIFI STATUS")) {
        if (CurrentLinePtr) WifiJoinWait(0);
        int live = startupcomplete ? cyw43_wifi_link_status(&cyw43_state, CYW43_ITF_STA) : CYW43_LINK_DOWN;
        if (live < 0) iret = live;
        else if (WIFIconnected) iret = live;
        else iret = LastWifiErr ? LastWifiErr : live;
        targ = T_INT;
        return 1;
    }
    if (checkstring(ep, "TCPIP STATUS")) {
        if (CurrentLinePtr) WifiJoinWait(0);
        iret = startupcomplete ? cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) : CYW43_LINK_DOWN;
        targ = T_INT;
        return 1;
    }
    if (checkstring(ep, "TELNET")) {
        /* the PicoMite's (core/MM_Misc.c): 1 while a telnet client is attached to the console, 0 otherwise.
           telnet_pcb_no is 99 when no client is connected, but a clean remote close can clear the pcb slot
           without resetting it, so require both to agree. TCPstate is NULL until the TCP server has been started. */
        iret = 0;
        if (TCPstate) {
            int pcb = TCPstate->telnet_pcb_no;
            if (pcb >= 0 && pcb < MaxPcb && TCPstate->client_pcb[pcb])
                iret = 1;
        }
        targ = T_INT;
        return 1;
    }
    if ((tp = checkstring(ep, "OPTION")) && checkstring(tp, "SSID")) {
        strcpy((char *)sret, (char *)Option.SSID);
        CtoM(sret);
        targ = T_STR;
        return 1;
    }
    return 0;
}

/* ---- a program's start and end, and its interrupts: the PicoMite's (core/MM_Misc.c check_interrupt, misc/External.c
   ClearExternalIO, core/Commands.c's RUN) ---- */
// check_interrupt (MM_Misc.c): WEB TCP INTERRUPT, MQTT's and WEB UDP INTERRUPT's, in the PicoMite's order; NULL if none
char *WebInterrupt(void) {
    char *a;
    extern int IntMay(char *routine);                               // (its thread can take it now: Thread.c)
    if (TCPreceived && TCPreceiveInterrupt && IntMay((char *)TCPreceiveInterrupt)) {
        a = (char *)TCPreceiveInterrupt;
        TCPreceived = 0;
        return a;
    }
    if (MQTTComplete && MQTTInterrupt != NULL && IntMay((char *)MQTTInterrupt)) {
        MQTTComplete = false;
        return (char *)MQTTInterrupt;
    }
    if (UDPreceive && UDPinterrupt != NULL && IntMay((char *)UDPinterrupt)) {
        UDPreceive = false;
        return (char *)UDPinterrupt;
    }
    return NULL;
}

// ClearExternalIO (External.c): MQTT and the TCP client closed, as the PicoMite's, and the interrupts the old program
// set forgotten (the PicoMite keeps TCPreceiveInterrupt and UDPinterrupt, which point into the old program)
void WebClearIO(void) {
    optionsuppressstatus = 0;                           // OPTION WEB MESSAGES OFF lasts until the program's end, as the
    MQTTInterrupt = NULL;                               // PicoMite's ClearRuntime has it (RUN and NEW)
    MQTTComplete = 0;
    TCPreceiveInterrupt = NULL;
    TCPreceived = false;
    UDPinterrupt = NULL;
    UDPreceive = false;
    if (!startupcomplete) return;
    extern void WebScanStop(void); WebScanStop();       // (a WEB SCAN this program's RUN cut short: picomite/WiFi.c)
    closeMQTT();
    close_tcpclient();
    tftp_client_stop();                                 // (WEB TFTP's socket, and its file if CloseAllFiles has not)
}

// RUN, with a program to run (Commands.c): the web server's connections from before closed, as the PicoMite's
void WebRunStart(void) {
    if (startupcomplete) cleanserver();
}

// the four pins (32 WL_ON, 33 CS, 38 data, 40 clock) and SPI2 are Wi-Fi's: SETPIN, SPI2 OPEN and SPI2Close leave them.
// Not on a G3 V1.2, whose module is on the board, on SPI6: the pins and SPI2 stay BASIC's.
static void reserve_pins(void) {
    if (RM2OnBoard) return;
    ExtCfg(32, EXT_BOOT_RESERVED, 0);
    ExtCfg(33, EXT_BOOT_RESERVED, 0);
    ExtCfg(38, EXT_BOOT_RESERVED, 0);
    ExtCfg(40, EXT_BOOT_RESERVED, 0);
}

// the console's output (main.c putConsole and SerUSBPutC, never from an interrupt): the telnet console's copy and the
// network pumped, as the PicoMite's console output does (TelnetPutC, then ProcessWeb)
void WebConsolePutC(int c) {
    if (NetHold) return;
    TelnetPutC(c, 0);
    WebPoll();
}

/* A G1's display memory lent to a loadable program built --vram (Loader.c): the network block is in it. From WebLend,
   before the loader writes anything there, nothing of the network runs (the poll, telnet's output) until WebGiveBack,
   once the program has ended; then the network starts again from nothing, as at power up: the network code's data
   and bss set again (the linker script puts them first in .data and .bss, between _snetdata and _enetdata, _snetbss
   and _enetbss) and WebStart, which starts the radio and joins again (about 3 s). The interrupts a BASIC program set
   are kept. (docs/Web_Plan.md: Peter, 15 Nov 2026) */
void WebLend(void) {
    if (G1Hardware && NetBlock) NetHold = 1;
}
void WebGiveBack(void) {
    extern char _sinetdata[], _snetdata[], _enetdata[], _snetbss[], _enetbss[];
    char *t = TCPreceiveInterrupt, *u = UDPinterrupt, *m = MQTTInterrupt;
    uint8_t *block = BtBlock;
    if (!NetHold) return;
    memcpy(_snetdata, _sinetdata, _enetdata - _snetdata);   // (Bluetooth's heap too: WebStart starts it again)
    memset(_snetbss, 0, _enetbss - _snetbss);                       // (NetHold 0 again)
    TCPreceiveInterrupt = t;
    UDPinterrupt = u;
    MQTTInterrupt = m;
    ExtCurrentConfig[32] = ExtCurrentConfig[33] = ExtCurrentConfig[38] = ExtCurrentConfig[40] = EXT_NOT_CONFIG;   // as at
    WebBlockSet();                                  // power up: WebStart reserves them again (ExtCfg refuses a pin that
    if (BtBlock == NULL) BtBlock = block;           // (a USB dongle's, taken since: still marked in the heap)
    WebStart();                                     // is boot-reserved already), or frees them with no module
}
