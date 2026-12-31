"""port_bt.py PICOMITE_DIR CMM2_DIR - the PicoMite's Bluetooth host copied into the CMM2 (docs/Bluetooth_Plan.md, step 3;
Peter: port PicoMite code intact).

  PicoMite bluetooth/BTKeyboard.c .h, BTClassicKeyboard.c .h, BTSerial.c .h, BTAudio.c .h   -> Src/net/bt/picomite/
  PicoMite bluetooth/BTController.c .h, input/USBBluetooth.c (a USB Bluetooth dongle)        -> Src/net/bt/picomite/
  PicoMite bluetooth/btstack_config.h                                                        -> Src/net/bt/picomite/
                                                    (Inc/net/btstack_config.h includes it, then the CMM2's additions)

BTConsole.c (the PicoMiteBT build's BLE console, not the PC3's) is left out.

Mechanical changes only, so that a later PicoMite's Bluetooth code can be taken by running this again:
  - SaveOptions() -> SaveOptions(1), SoftReset(SOFT_RESET) -> SoftReset(): the CMM2's signatures, as port_net.py
  - routinechecks() -> routinechecks(0): the CMM2's keyboard and USB part only (its full checks run ProcessWeb and
    ProcessBT, and the call is in a btstack callback, inside the poll), as port_net.py
  - __wrap_pico_flash_bank_instance -> pico_flash_bank_instance: the PicoMite links with --wrap so that pico-sdk's
    btstack_cyw43.c takes the bond store from Option.bt_tlv; the CMM2's own btstack_cyw43 (Src/net/bt) calls it by
    its plain name
  - the other __wrap_ names of BTController.c likewise: it has btstack_cyw43_init() and the rest by their plain names, in
    pico-sdk's files' place
  - USBBluetooth.c: its firmware is read from the SD card by FatFs (FW_FILES, below) where the PicoMite's A: is LittleFS
  - SaveOptions() -> BtSaveOptions() where BTKeyboard.c saves the pairings (bt_tlv_save, from the Bluetooth poll):
    the CMM2's (Src/net/bt/BTMite_cmm2.c) waits and tries again when there is no RAM for sector 2's copy just then
    (a G1 running a program), where SaveOptions would end the program with an error
  - the BLUETOOTH commands' waits: each CheckAbort() followed by NetYield(), so that a program's other threads run
    meanwhile (tools/net_yield.py --bt, docs/Threads_Plan.md Stage 4b)
  - COM7 -> COM8 (the words in messages and comments): the PicoMite's Bluetooth serial device is its COM7, the CMM2's
    is COM8, its COM4 to COM7 being the USB serial devices (the variable com7 is mapped by BTMite_cmm2.h)
Everything else the PicoMite's own headers and core give these files comes from Inc/net/BTMite_cmm2.h, which
CMakeLists.txt makes their first include (-include). Then build, and check on the board.
"""
import os
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import net_yield

pico, cmm2 = sys.argv[1], sys.argv[2]


def rd(path):
    return open(path, newline='').read()


def wr(path, text):
    open(path, 'w', newline='').write(text)


dst = os.path.join(cmm2, 'Src', 'net', 'bt', 'picomite')
os.makedirs(dst, exist_ok=True)
FILES = ['BTKeyboard.c', 'BTKeyboard.h', 'BTClassicKeyboard.c', 'BTClassicKeyboard.h', 'BTSerial.c', 'BTSerial.h',
         'BTAudio.c', 'BTAudio.h', 'BTController.c', 'BTController.h', 'btstack_config.h', '../input/USBBluetooth.c']
REWRITES = [('SaveOptions()', 'SaveOptions(1)'), ('    SaveOptions(1);', '    BtSaveOptions();'), ('SoftReset(SOFT_RESET)', 'SoftReset()'),
            ('routinechecks()', 'routinechecks(0)'),
            ('__wrap_pico_flash_bank_instance', 'pico_flash_bank_instance'), ('COM7', 'COM8'),
            ('__wrap_btstack_cyw43_', 'btstack_cyw43_'), ('__wrap_cyw43_bluetooth_hci_process', 'cyw43_bluetooth_hci_process'),
            ('"bluetooth/BTController.h"', '"BTController.h"')]
# USBBluetooth.c's four file functions, on the SD card. FatFs alone, with the file's record in Bluetooth's heap: the dongle
# may be plugged in while a loadable program runs, where BasicFileOpen's errors ("Too many files open", no memory) would
# end the program
FW_FILES = '''static FIL *fw_file;

static bool fw_open(const char *name)
{
    extern int InitACard(void);
    if (!InitACard() || (fw_file = malloc(sizeof(FIL))) == NULL)
        return false;
    if (f_open(fw_file, name, FA_READ) == FR_OK)
        return true;
    free(fw_file);
    return false;
}

static int fw_at(uint32_t pos, uint8_t *b, int n) // n bytes from pos
{
    UINT got;
    return f_lseek(fw_file, pos) == FR_OK && f_read(fw_file, b, n, &got) == FR_OK ? (int)got : -1;
}

static uint32_t fw_size(void)
{
    return f_size(fw_file);
}

static void fw_close(void)
{
    f_close(fw_file);
    free(fw_file);
}
'''
# the serial device's number as the program knows it: COM8, or COM7 with OPTION PICOMITE (ComShown, Src/Serial.c)
COM_SHOWN = [
    ('bt_notice("Bluetooth serial device connected (COM8)\\r\\n> ");',
     'bt_notice(ComShown(BT_COM) == 8 ? "Bluetooth serial device connected (COM8)\\r\\n> " : "Bluetooth serial device connected (COM7)\\r\\n> ");'),
    ('bt_notice("Bluetooth serial device disconnected (COM8)\\r\\n> ");',
     'bt_notice(ComShown(BT_COM) == 8 ? "Bluetooth serial device disconnected (COM8)\\r\\n> " : "Bluetooth serial device disconnected (COM7)\\r\\n> ");'),
    ('snprintf(buf, sizeof(buf), " (RFCOMM channel %u) as COM8", (unsigned)sp_channel);',
     'snprintf(buf, sizeof(buf), " (RFCOMM channel %u) as COM%d", (unsigned)sp_channel, ComShown(BT_COM));'),
    ('MMPrintString(") as COM8");',
     'MMPrintString(ComShown(BT_COM) == 8 ? ") as COM8" : ") as COM7");'),
    ('snprintf(buf, len, "%s, connected (%s, COM8 %s), %lu bytes received, %lu sent",',
     'snprintf(buf, len, "%s, connected (%s, COM%d %s), %lu bytes received, %lu sent",'),
    ('bd_addr_to_str(sp_addr), how, com7 ? "open" : "closed",',
     'bd_addr_to_str(sp_addr), how, ComShown(BT_COM), com7 ? "open" : "closed",'),
]
commit = subprocess.run(['git', '-C', pico, 'rev-parse', '--short', 'HEAD'], capture_output=True, text=True).stdout.strip()
for f in FILES:
    t = rd(os.path.join(pico, 'bluetooth', f))
    n = []
    for a, b in REWRITES:
        if a in t:
            n.append('%s x%d' % (a, t.count(a)))
            t = t.replace(a, b)
    t, ys = net_yield.add_yields(t, f, net_yield.BT)
    if ys:
        n.append('NetYield x%d' % len(ys))
    if f == 'BTSerial.c':
        for a, b in COM_SHOWN:
            assert t.count(a) == 1, f + ': ' + a
            t = t.replace(a, b)
    if f.endswith('USBBluetooth.c'):
        i, j = t.index('static int fw_fnbr;'), t.index('/* ---- */')
        nl = '\r\n' if '\r\n' in t else '\n'
        t = t[:i] + FW_FILES.replace('\n', nl) + t[j:]
    assert '&lfs' not in t, f + ': a LittleFS call the CMM2 has not'
    wr(os.path.join(dst, os.path.basename(f)), t)
    print(f, ('(' + ', '.join(n) + ')') if n else '')
print('from the PicoMite at', commit)
