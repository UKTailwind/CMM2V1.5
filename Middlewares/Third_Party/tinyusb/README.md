# TinyUSB (host subset)

The files the CMM2's USB host needs, copied from TinyUSB master
**efab607b8** (2026-10-11, "Merge pull request #3776"): the same commit the
PicoMite builds against (`PicoMite/tinyusb-patches/README.md`), with the local
changes listed below.

- `src/tusb.c`, `tusb.h`, `tusb_option.h`, `src/common/`, `src/osal/`
- `src/host/` (the host stack and the hub driver)
- `src/class/hid/hid.h`, `hid_host.c`, `hid_host.h`
- `src/portable/synopsys/dwc2/`: the dwc2 host driver and its STM32 header
- `src/class/cdc/` (USB serial, COM4-COM7) and `src/class/msc/` (the flash
  drive, C:): from the PicoMite's patched tree (18 and 17 Oct 2026)

The PicoMite's RP2 host driver patches (`hcd_rp2040.c`, `rp2040_usb.c`) do not
apply. Master rather than release 0.21 because 0.21 needed a `usbh.c`
patch for devices behind a hub that fail their first enumeration (master's
#3862 retries them from a fresh port reset), and master also has the hub
fixes of #3776 and later dwc2 host fixes (channels retired on a root-port
disconnect, slave-mode periodic scheduling).

## Local changes

- `src/class/cdc/cdc_host.c`, `cdc_host.h`: the PicoMite's re-arm of a failed
  bulk IN, and `tuh_cdc_rx_enable()` (b8cc9c3, 22 Oct 2026). A USB serial
  device's bulk IN is armed only while BASIC has its port open, and every
  arming goes through `cdch_rx_arm()`. The PicoMite carries its own version of
  the same function (its 1dc9572); CMM2V1.5 issue #1 compares the two, and
  this one has the PicoMite's no-op for an unchanged state and its reset when
  a device goes.
- `src/portable/synopsys/dwc2/hcd_dwc2.c`: the low-speed-behind-a-hub refusal
  (below), and in slave mode an abort that retires its channel on the halt,
  keeping the PID it reached (b8cc9c3): the halt handler re-armed a NAKed IN, so
  an abort never ended a transfer to a device with nothing to send.
- `src/portable/synopsys/dwc2/hcd_dwc2.c`: an endpoint that finds no free entry
  in the table calls `tuh_dwc2_ep_full_cb()` (weak) instead of a debug assert,
  and the CMM2 reports it as `[USB EP_FULL n @a]`, as the PicoMite does.
- `src/host/usbh.c`: the reset recovery is `CFG_TUH_ENUM_RESET_RECOVERY_MS`
  (100 ms in `Inc/tusb_config.h`, 29f6c2c).
- `src/host/usbh.c`: enumeration reads each string descriptor (langid,
  manufacturer, product, serial) once with wLength 255, not 2 bytes and then
  the rest (27 Oct 2026). The WingCoolTouch/WCH touch controller of some
  monitors (27C0:0859) takes a host that reads them length-first for one that
  is not Windows and sends its touches only as a mouse's. The strings are still
  read: master added them for 8BitDo pads. Raised as PicoMite issue #141, which
  carries the same patch for its tree, and upstream as TinyUSB issue 4346.
- `src/class/cdc/cdc_host.c`: a STALL of the line requests sent at enumeration
  (`CFG_TUH_CDC_LINE_CODING_ON_ENUM`, `CFG_TUH_CDC_LINE_CONTROL_ON_ENUM`) goes on
  to the next request instead of failing the mount; a failed or timed-out
  transfer still fails it (d51b3a5, 8 Nov 2026). The Microbridge, the USB-serial
  PIC of a G1, stalls every SET_CONTROL_LINE_STATE. Still local: master
  (9ca0a74, 8 Nov 2026) fails the mount. Raised as PicoMite issue #151.
- `src/class/cdc/cdc_host.c`: `set_config_complete()` takes the device address
  and interface before its failure branch clears them; it passed address 0, a
  NULL device, to `usbh_driver_set_config_complete()` (d51b3a5). Upstream fixed
  the same in master 65537b155 (25 Oct 2026), with a NULL check added to
  `usbh_driver_set_config_complete()`: at the next update take theirs and drop
  this one.
- `src/portable/synopsys/dwc2/hcd_dwc2.c`, slave-mode IN
  (`handle_channel_in_slave`, `handle_rxflvl_irq`; 9 Dec 2026). A u-blox 7 USB
  GPS on COM4 stopped sending a few seconds after every OPEN. It answers nothing
  for about 2 ms in every 11.6, which the core counts as transaction errors, and
  three things then went wrong:
  - A transfer that ended without its transfer-complete (three transaction
    errors, a STALL, a babble) left `next_pid` at the value
    `channel_xfer_start()` had predicted for a transfer that completes. With
    nothing received, the host's expected PID turned over and the device's did
    not, so half the time the next packet was a data toggle error and was thrown
    away. Now the PID the channel reached is saved at the halt that ends any
    transfer.
  - The data toggle error's handler masked the interrupt after the first one,
    so a second left the channel enabled with nothing queued: no more data
    until CLOSE and OPEN. It is no longer masked. The transfer is tried again,
    and after three in a row the PID is turned over at the retry so that the
    repeat the device keeps sending is taken, and dropped as a repeat. It is
    also tested before NAK and ACK, as one cause is handled a pass.
  - A NAK clears the transaction error count, as Linux's dwc2 does: the errors
    added up over a transfer's whole life, so an endpoint that mostly NAKs
    failed on three errors however far apart.
  Not upstream. The PicoMite's `hcd_rp2040.c` already gives the toggle back
  after a failed transfer (its own patch).
- `src/class/cdc/cdc_host.c`: a bulk IN answered with STALL is recovered
  (`cdch_rx_clear_halt`, 9 Dec 2026): CLEAR_FEATURE(ENDPOINT_HALT) to the
  endpoint, `hcd_edpt_clear_stall()` for the host's toggle, then the IN armed
  again. It was left alone, so the port received nothing more. The PicoMite's
  `cdc_host.patch` still leaves it alone: to be fixed there with the clock work.
- `src/portable/synopsys/dwc2/hcd_dwc2.c`: `hcd_dwc2_edpt_pace()` (17 Dec 2026),
  for a USB Bluetooth dongle's bulk IN, which waits for data all the time. In
  slave mode a NAKed bulk IN is two interrupts and is tried again at once, one
  every few microseconds for as long as it waits. An endpoint set with this is
  tried again at the next frame's SOF instead (`nak_pace`, `nak_held`), its
  channel kept. Every other endpoint is as it was. Not upstream.

## The low-speed patch

`patches/hcd_dwc2-ls-behind-hub.patch` (`src/portable/synopsys/dwc2/hcd_dwc2.c`,
`patch -p1` against stock master): with `CFG_TUH_DWC2_REFUSE_LS_BEHIND_FS_HUB`
set, `hcd_edpt_open()` refuses a **low-speed device behind a hub** when the root
port is not high speed, and calls `tuh_dwc2_ls_hub_refused_cb()` (weak; the CMM2
prints a message from it).

The reason is a silicon erratum of the STM32 OTG cores on their full-speed PHY,
"Host packet transmission may hang when connecting the full speed interface
through a hub to a low-speed device" (STM32H743/753 ES0392 2.25.3, present in
revisions Y, X and V with no workaround; the same erratum is listed for the F4,
F7, H745/747 and MP1). On the CMM2 (USB2_OTG_FS, PA11/PA12, full speed only) a
low-speed keyboard or mouse behind a hub got through a few control transfers,
then a zero-length OUT never completed, and from then on every transfer to every
device hung, the hub's included, until the root port was reset. Refusing the
device before any packet is sent to it keeps the hub and the other devices on it
working. Full- and high-speed devices behind a hub are not affected (tested: a
Cherry keyboard, an HP flash drive and a DualShock 4 on one hub), and a
low-speed device plugged in directly is fine. The Raspberry Pi keyboard, whose
keyboard is low speed behind its own hub, cannot work on this port.

The configuration is `Inc/tusb_config.h`; the application side is
`Src/USBKeyboard.c` and `Src/KeyboardMap.c` (and `Src/Serial.c` and
`Src/USBDrive.c` for the CDC and MSC classes). To update, copy the same files
from a newer tree and apply the patch and the local changes.
