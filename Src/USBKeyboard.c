/***************************************************************************

CMM2 MMBasic
USBKeyboard.c

The CMM2's USB keyboard, through the TinyUSB host stack

Copyright 2011-2026 Geoff Graham, Peter Mather and Gerry Allardice.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holders nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

4. The name MMBasic be used when referring to the interpreter in any
   documentation and promotional material and the original copyright message
  be displayed  on the console at startup (additional copyright messages may
   be added).

5. All advertising materials mentioning features or use of this software must
   display the following acknowledgement: This product includes software
   developed by Geoff Graham and Peter Mather.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*******************************************************************************/
/*
 * USBKeyboard.c -- the CMM2's USB keyboard, through the TinyUSB host stack.
 *
 * The keyboard layer is the PicoMite's input/USBKeyboard.c: the HID[] slot
 * table, FindFreeSlot(), the mount, unmount and report callbacks, and
 * hid_app_task(), which asks each slot for its next report every report_rate
 * milliseconds and auto-repeats the held key.  Keyboards only for now: the
 * PicoMite's mice, gamepads and touch panels can follow on the same slots.
 * Reports are decoded by KeyboardMap.c, also the PicoMite's.
 *
 * The STM32 side replaces the ST USB host library.  The H743's USB2_OTG_FS
 * core (PA11 DM, PA12 DP, on-chip full-speed PHY) is TinyUSB's root port 0;
 * its 48 MHz clock is PLL1Q at 480 MHz, or HSI48 trimmed once from the RTC's
 * crystal, and the USB voltage detector is on, both from SystemClock_Config().  VBUS is not switched by software.  Hubs are
 * enabled (tusb_config.h), so a keyboard with a built-in hub enumerates.
 *
 * The interrupt only queues events; CheckKeyboard(), called from
 * routinechecks() every OPTION USBPOLLING ms, runs tuh_task() and then
 * hid_app_task(), so every callback below runs in the main thread.
 */

#include <stdarg.h>
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "tusb.h"
#include "KeyboardMap.h"
#include "USBGamepad.h"
#include "FileManager.h"

volatile struct s_HID HID[HID_SLOTS] = {0};
static uint8_t Current_USB_devices = 0;     /* slots in use */
uint8_t KeyRaw[8];                          /* the last keyboard report as it came, its HID usage codes: a loadable
                                               program's keys_raw (Loader.c, version 9: a PC emulator's scan codes) */
static bool USBenabled = false;
extern const char *KBrdList[];

/* The callbacks run inside tuh_task(), so they do not print: printing can
   reach routinechecks() (a full console buffer, a screen scroll), and from
   there CheckSDCard() can longjmp out through TinyUSB.  They leave their
   message here and CheckKeyboard() prints it once tuh_task() has returned. */
static char usbmsg[160];
void USBMessage(const char *m)
{
	if (CurrentLinePtr || fm_active || RunStarting)
		return; /* not while a program runs or starts (RUN from a program), nor in FM (its screen; FM finds a drive when it is asked for) */
	if (strlen(usbmsg) + strlen(m) < sizeof(usbmsg))
		strcat(usbmsg, m);
}

/* TinyUSB's millisecond clock (osal_none): the HAL tick, from SysTick. */
uint32_t tusb_time_millis_api(void)
{
	return HAL_GetTick();
}

/* TU_ASSERT would execute BKPT when the core's debug-enable bit is set (it
   can be, after an ST-Link session), halting the CMM2: never do that. */
void tusb_no_breakpoint(void)
{
}

/* TinyUSB's log (CFG_TUSB_DEBUG), for diagnosis: written into a RAM ring,
   from the interrupt as well, and sent to the serial console only (never
   the screen) by usblog_drain(), as far as the console's transmit buffer
   has room, so that logging never waits and never re-enters routinechecks(). */
#if CFG_TUSB_DEBUG
static char usblog[16384];
static volatile uint32_t usblog_head, usblog_tail;
extern volatile int ConsoleTxBufHead, ConsoleTxBufTail;
void SerialConsolePutC(int c);
int tusb_log_printf(const char *fmt, ...)
{
	static bool linestart = true;                               /* each line starts with the HAL tick, in ms */
	char b[200];
	int n = 0;
	if (HAL_GetTick() > 15000)
		return 0;                                               /* the start-up only: then a pad's reports flood it */
	if (linestart)
		n = snprintf(b, sizeof(b), "%6lu ", (unsigned long)HAL_GetTick());
	va_list ap;
	va_start(ap, fmt);
	n += vsnprintf(b + n, sizeof(b) - n, fmt, ap);
	va_end(ap);
	linestart = n > 0 && b[(n < (int)sizeof(b) ? n : (int)sizeof(b) - 1) - 1] == '\n';
	if (n > (int)sizeof(b) - 1)
		n = sizeof(b) - 1;
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	for (int i = 0; i < n; i++)
	{
		uint32_t next = (usblog_head + 1) % sizeof(usblog);
		if (next == usblog_tail)
			break; /* full: drop the rest */
		usblog[usblog_head] = b[i];
		usblog_head = next;
	}
	__set_PRIMASK(primask);
	return n;
}
static void usblog_drain(void)
{
	while (usblog_tail != usblog_head)
	{
		int room = (ConsoleTxBufTail - ConsoleTxBufHead - 1 + CONSOLE_TX_BUF_SIZE) % CONSOLE_TX_BUF_SIZE;
		if (room < 2)
			return;
		char c = usblog[usblog_tail];
		usblog_tail = (usblog_tail + 1) % sizeof(usblog);
		SerialConsolePutC(c);
	}
}
#else
int tusb_log_printf(const char *fmt, ...)
{
	(void)fmt;
	return 0;
}
#define usblog_drain()
#endif

void OTG_FS_IRQHandler(void)
{
	tuh_int_handler(BOARD_TUH_RHPORT);
}

void clearrepeat(void)
{
	keytimer = 0;
	repeattime = Option.RepeatStart;
	memset(KeyDown, 0, sizeof(KeyDown));
}

/* Bring the host up.  The core is reset first, so a soft restart starts from
   a clean controller; TinyUSB then powers the port and resets whatever is
   attached (a hub included) before it enumerates. */
void USBKeyboardInit(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	clearrepeat();
	for (int i = 0; i < HID_SLOTS; i++)
	{
		memset((void *)&HID[i], 0, sizeof(struct s_HID));
		HID[i].report_requested = true;
	}
	Current_USB_devices = 0;

	__HAL_RCC_GPIOA_CLK_ENABLE();
	GPIO_InitStruct.Pin = GPIO_PIN_11 | GPIO_PIN_12;            /* DM, DP */
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF10_OTG1_FS;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	__HAL_RCC_USB_OTG_FS_CLK_ENABLE();
	__HAL_RCC_USB_OTG_FS_FORCE_RESET();
	__HAL_RCC_USB_OTG_FS_RELEASE_RESET();
	HAL_NVIC_SetPriority(OTG_FS_IRQn, IRQ_PRI(0), 0);                    /* TinyUSB enables it */

	const tusb_rhport_init_t host_init = {.role = TUSB_ROLE_HOST, .speed = TUSB_SPEED_FULL};
	TU_LOG1("USBKeyboardInit: tusb_init\r\n");
	tusb_init(BOARD_TUH_RHPORT, &host_init);
	USBenabled = true;
}

/* Every millisecond, from Timer1msHandler(): time since each slot's last report. */
void USBKeyboardTick(void)
{
	for (int i = 0; i < HID_SLOTS; i++)
	{
		if (HID[i].Device_type && HID[i].report_timer < 10000)
			HID[i].report_timer++;
	}
}

static void hid_app_task(void)
{
	if (KeyDown[0] && keytimer > (int)repeattime)
	{
		uint8_t c = KeyDown[0];
		if (!(c == 0 || c == PDOWN || c == PUP || c == CTRLKEY('P') || c == CTRLKEY('L') || c == 25 || c == F5 || c == F4 || c == CTRLKEY('T')))
		{
			USR_KEYBRD_Repeat(c);
		}
		keytimer = 0;
		repeattime = Option.RepeatRate;
	}
	for (int i = 0; i < HID_SLOTS; i++)
	{
		if (HID[i].active == false)
			continue;
		USBTouchTask(i); /* a touch screen's switch to multi-touch, beside its reports (USBTouch.c: the PicoMite's) */
		if (HID[i].report_requested)
			continue;
		if (HID[i].report_timer >= HID[i].report_rate)
		{
			if (HID[i].Device_type == HID_ITF_PROTOCOL_KEYBOARD && HID[i].notfirsttime == 0)
			{
				HID[i].notfirsttime = 1;
				if (!Option.noLED)
					tuh_hid_set_report(HID[i].Device_address, HID[i].Device_instance, 0, HID_REPORT_TYPE_OUTPUT, (void *)&HID[i].sendlights, 1);
			}
			HID[i].report_requested = true;
			if (!tuh_hid_receive_report(HID[i].Device_address, HID[i].Device_instance))
			{
				// Allow retry on next poll cycle instead of permanent deactivation
				HID[i].report_requested = false;
				HID[i].report_timer = 0;
			}
		}
	}
	USBGamepadTask(); /* a PS4's light bar and motors */
}

/* The dwc2 driver found no free endpoint entry for a device's endpoint (CFG_TUH_DWC2_ENDPOINT_MAX), so that
   device's driver did not start. Said as the PicoMite says it: "[USB EP_FULL n @a]", n the running count and a the
   last one's endpoint (ep_addr | dev_addr << 8, in hex), printed by CheckKeyboard outside tuh_task(), the first five
   times only. */
static volatile uint16_t ep_full_n, ep_full_at;
void tuh_dwc2_ep_full_cb(uint8_t dev_addr, uint8_t ep_addr)
{
	ep_full_n++;
	ep_full_at = ep_addr | (dev_addr << 8);
}
static void EpFullService(void)
{
	static uint16_t reported = 0;
	static int lines = 0;
	char b[12];
	if (ep_full_n == reported)
		return;
	reported = ep_full_n;
	if (lines >= 5)
		return;
	lines++;
	MMPrintString("\r\n[USB EP_FULL ");
	IntToStr(b, reported, 10);
	MMPrintString(b);
	MMPrintString(" @");
	IntToStr(b, ep_full_at, 16);
	MMPrintString(b);
	MMPrintString("]\r\n");
}

void USBTask(void);
bool usbbt_claimed(uint8_t daddr);

/* tuh_task() must not run inside itself; the guard is a second line of
   defence behind the callbacks not printing (USBMessage). */
void CheckKeyboard(void)
{
	static volatile bool busy = false;
	if (!USBenabled || busy)
		return;
	busy = true;
	USBTask(); /* tuh_task(), but not from inside itself (Src/net/bt/picomite/USBBluetooth.c: a Bluetooth dongle's poll) */
	hid_app_task();
	CdcService();
	usblog_drain();
	busy = false;
	if (usbmsg[0])
	{
		char m[sizeof(usbmsg)];
		strcpy(m, usbmsg);
		usbmsg[0] = 0;
		MMPrintString(m);
	}
	EpFullService();     /* [USB EP_FULL ...] */
	USBGamepadService(); /* GAMEPAD MONITOR's lines */
}

//--------------------------------------------------------------------+
// TinyUSB Callbacks
//--------------------------------------------------------------------+

/* The dwc2 driver refused a low-speed device behind a hub: on this core's
   full-speed port such a device hangs the controller (STM32 erratum, see
   CFG_TUH_DWC2_REFUSE_LS_BEHIND_FS_HUB in tusb_config.h). */
void tuh_dwc2_ls_hub_refused_cb(uint8_t hub_addr, uint8_t hub_port)
{
	(void)hub_addr;
	(void)hub_port;
	USBMessage("USB low-speed device behind a hub is not supported: plug it in directly\r\n> ");
}

/* A device none of the drivers here took (all its interfaces configured): say so, with its VID and PID, so that a
   pad can be configured or reported. Not for a mouse already reported as ignored. */
static uint8_t ignored_daddr;
void tuh_mount_cb(uint8_t dev_addr)
{
	for (int i = 0; i < HID_SLOTS; i++)
		if (HID[i].active && HID[i].Device_address == dev_addr)
			return;
	extern bool usbwifi_claimed(uint8_t daddr);	// (Src/net/USBWiFi_cmm2.c: the USB Wi-Fi adapter)
	if (dev_addr == ignored_daddr || tuh_msc_mounted(dev_addr) || XInputClaimed(dev_addr) || usbbt_claimed(dev_addr) ||
	    usbwifi_claimed(dev_addr))
		return;
	for (uint8_t i = 0; i < CFG_TUH_CDC; i++)
	{
		tuh_itf_info_t info;
		if (tuh_cdc_mounted(i) && tuh_cdc_itf_get_info(i, &info) && info.daddr == dev_addr)
			return;
	}
	uint16_t vid = 0, pid = 0;
	char m[80];
	tuh_vid_pid_get(dev_addr, &vid, &pid);
	strcpy(m, "USB device (vid &H");
	IntToStr(m + strlen(m), vid, 16);
	strcat(m, ", pid &H");
	IntToStr(m + strlen(m), pid, 16);
	strcat(m, ") connected: not supported\r\n> ");
	USBMessage(m);
}

void tuh_umount_cb(uint8_t dev_addr)
{
	(void)dev_addr;
}

static int FindFreeSlot(uint8_t itf_protocol)
{
	if (itf_protocol == HID_ITF_PROTOCOL_KEYBOARD && !HID[0].active)
		return 0;
	if (itf_protocol == HID_ITF_PROTOCOL_MOUSE && !HID[1].active)
		return 1; /* a mouse is channel 2, as on the PicoMite */
	if (itf_protocol == HID_ITF_PROTOCOL_NONE)
	{ /* a gamepad: channel 3, then 4, as on the PicoMite */
		if (!HID[2].active)
			return 2;
		if (!HID[3].active)
			return 3;
	}
	for (int i = HID_SLOTS - 1; i >= 0; i--)
	{
		if (!HID[i].active)
			return i;
	}
	return -1;
}

/* A slot for a gamepad that is not a HID interface (an X-input pad, USBXInput.c), counted as a device */
int USBGamepadSlot(void)
{
	int slot = FindFreeSlot(HID_ITF_PROTOCOL_NONE);
	if (slot == -1 || Current_USB_devices >= HID_SLOTS)
		return -1;
	Current_USB_devices++;
	return slot;
}

void USBGamepadSlotFree(int slot)
{
	memset((void *)&HID[slot], 0, sizeof(struct s_HID));
	HID[slot].report_requested = true;
	Current_USB_devices--;
}

// Invoked when device with hid interface is mounted
void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance, uint8_t const *desc_report, uint16_t desc_len)
{
	__DSB();
	uint16_t pid, vid;
	uint8_t itf_protocol = tuh_hid_interface_protocol(dev_addr, instance);
	if (itf_protocol == HID_ITF_PROTOCOL_MOUSE)
	{ /* a mouse (USBMouse.c): channel 2, and only while no other mouse is open (one at a time) */
		char m[160];
		int slot, open = MouseOpenChannel();
		if (UsbMouse)
			return; /* a second mouse, or a second mouse interface of the same one */
		if (open >= 0)
		{
			ignored_daddr = dev_addr;
			strcpy(m, "USB mouse ignored: the mouse on channel ");
			IntToStr(m + strlen(m), open, 10);
			strcat(m, " is open\r\n> ");
			USBMessage(m);
			return;
		}
		if ((slot = FindFreeSlot(itf_protocol)) == -1 || Current_USB_devices == HID_SLOTS)
			return;
		tuh_vid_pid_get(dev_addr, &vid, &pid);
		HID[slot].vid = vid;
		HID[slot].pid = pid;
		HID[slot].Device_address = dev_addr;
		HID[slot].Device_instance = instance;
		HID[slot].Device_type = HID_ITF_PROTOCOL_MOUSE;
		HID[slot].report_rate = 10; // a mouse: every 10 ms, as a PS/2 mouse streams (Peter, 18 Oct)
		HID[slot].report_timer = -(10 + (slot + 2) * 500);
		HID[slot].report_requested = false;
		HID[slot].mouse_type = MOUSE_TYPE_STANDARD_8BIT;
		memset((void *)&HID[slot].mouse_info, 0, sizeof(mouse_info_t));
		mouse_info_t mi;                                              /* its own layout, by which its reports are read */
		memset(&mi, 0, sizeof(mi));
		if (desc_len > 0 && desc_report != NULL)
		{
			HID[slot].mouse_type = analyze_mouse_descriptor(desc_report, desc_len, &mi);
			memcpy((void *)&HID[slot].mouse_info, &mi, sizeof(mouse_info_t));
		}
		/* always the report protocol (Peter, 18 Oct): the wheel is in its reports, and X and Y at the mouse's own width; in the
		   boot protocol they are a byte each, and a fast mouse that sends the low byte of what it counted wraps */
		tuh_hid_set_protocol(dev_addr, instance, HID_PROTOCOL_REPORT);
		USBMouseAttached(slot);
		HID[slot].active = true;
		strcpy(m, "USB Mouse Connected on channel ");
		IntToStr(m + strlen(m), USBMOUSE_CHANNEL, 10);
		strcat(m, tuh_speed_get(dev_addr) == TUSB_SPEED_LOW ? " (low speed)" : " (full speed)");
		if (mi.layout_valid)
		{ /* the layout its descriptor gives (the PicoMite prints it too) */
			strcat(m, "\r\n  its reports: X ");
			IntToStr(m + strlen(m), mi.f_x.bit_size, 10);
			strcat(m, " bits at bit ");
			IntToStr(m + strlen(m), mi.f_x.bit_offset, 10);
			strcat(m, ", Y ");
			IntToStr(m + strlen(m), mi.f_y.bit_size, 10);
			strcat(m, " bits at bit ");
			IntToStr(m + strlen(m), mi.f_y.bit_offset, 10);
			if (mi.has_wheel)
				strcat(m, ", a wheel");
			if (mi.uses_report_id)
			{
				strcat(m, ", report ID ");
				IntToStr(m + strlen(m), mi.report_id, 10);
			}
			strcat(m, "\r\n> ");
		}
		else
			strcat(m, "\r\n  no X and Y in its descriptor: its reports read as boot reports\r\n> ");
		USBMessage(m);
		Current_USB_devices++;
		return;
	}
	if (itf_protocol == HID_ITF_PROTOCOL_NONE)
	{ /* a touch screen (USBTouch.c: before the gamepads, which a monitor could take one for), or a gamepad (USBGamepad.c);
		 any other interface stays unclaimed and its slot free */
		int slot = FindFreeSlot(itf_protocol);
		if (slot != -1 && Current_USB_devices < HID_SLOTS &&
			(USBTouchMount(dev_addr, instance, desc_report, desc_len, slot) || USBGamepadMount(dev_addr, instance, slot)))
			Current_USB_devices++;
		else if (slot != -1 && !HID[slot].active)
			HID[slot].vid = HID[slot].pid = 0; /* an interface not taken leaves no IDs on the empty channel (PicoMite #142) */
		return;
	}
	if (itf_protocol != HID_ITF_PROTOCOL_KEYBOARD)
		return; /* keyboards, a mouse and gamepads: leave other interfaces unclaimed */
	/* A keyboard with media keys may have a second interface that also says it is a boot keyboard: its report
	   descriptor adds n-key rollover, the media (consumer) and system keys, even a mouse, each with a report ID.
	   In the boot protocol TinyUSB sets, it has nothing to send, and those keys are not processed here, so only
	   a device's first keyboard interface takes a slot (the second one had channel 4). */
	for (int i = 0; i < HID_SLOTS; i++)
		if (HID[i].active && HID[i].Device_address == dev_addr && HID[i].Device_type == HID_ITF_PROTOCOL_KEYBOARD)
			return;
	if (Option.USBKeyboard == NO_KEYBOARD)
	{ /* OPTION USBKEYBOARD DISABLE: the keyboard is not used (it was read with the UK layout) */
		USBMessage("USB Keyboard ignored: OPTION USBKEYBOARD DISABLE\r\n> ");
		return;
	}
	int slot = FindFreeSlot(itf_protocol);
	if (slot == -1 || Current_USB_devices == HID_SLOTS)
		return; /* all slots in use: skip quietly rather than error mid-enumeration */
	tuh_vid_pid_get(dev_addr, &vid, &pid);
	HID[slot].vid = vid;
	HID[slot].pid = pid;
	if (Option.USBKeyboard == CONFIG_US)
		keylayout = USkeyValue;
	else if (Option.USBKeyboard == CONFIG_DE)
		keylayout = DEkeyValue;
	else if (Option.USBKeyboard == CONFIG_FR)
		keylayout = FRkeyValue;
	else if (Option.USBKeyboard == CONFIG_ES)
		keylayout = ESkeyValue;
	else if (Option.USBKeyboard == CONFIG_BE)
		keylayout = BEkeyValue;
	else
		keylayout = UKkeyValue;
	HID[slot].Device_address = dev_addr;
	HID[slot].Device_instance = instance;
	HID[slot].Device_type = HID_ITF_PROTOCOL_KEYBOARD;
	caps_lock = Option.KeyLocks != 0xFF && (Option.KeyLocks & 1); /* OPTION KEYBOARD's; unset, both off as always */
	num_lock = Option.KeyLocks != 0xFF && (Option.KeyLocks & 2);
	scroll_lock = 0;
	HID[slot].sendlights = kbd_lock_leds();
	HID[slot].report_rate = 20; // mSec between report
	HID[slot].report_timer = -(10 + (slot + 2) * 500);
	HID[slot].active = true;
	HID[slot].report_requested = false;
	{
		char m[64];
		strcpy(m, KBrdList[(int)Option.USBKeyboard]);
		strcat(m, " USB Keyboard Connected on channel ");
		IntToStr(m + strlen(m), slot + 1, 10);
		strcat(m, "\r\n> ");
		USBMessage(m);
	}
	keyboardseen = 1;
	SD_LED_GPIO_Port->BSRR = SD_LED_Pin; /* the CMM2 lights its LED while a keyboard is there */
	Current_USB_devices++;
}

// Invoked when device with hid interface is un-mounted
void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance)
{
	__DSB();
	int i;
	for (i = 0; i < HID_SLOTS; i++)
	{
		if (HID[i].active && instance == HID[i].Device_instance && dev_addr == HID[i].Device_address && HID[i].Device_type == HID_ITF_PROTOCOL_KEYBOARD)
		{
			USBMessage("USB Keyboard Disconnected\r\n> ");
			break;
		}
		if (HID[i].active && instance == HID[i].Device_instance && dev_addr == HID[i].Device_address && HID[i].Device_type == HID_ITF_PROTOCOL_MOUSE)
		{
			USBMouseDetached();
			USBMessage("USB Mouse Disconnected\r\n> ");
			break;
		}
		if (HID[i].active && instance == HID[i].Device_instance && dev_addr == HID[i].Device_address && IsGamepadType(HID[i].Device_type))
		{
			USBGamepadDetached(i);
			break;
		}
		if (HID[i].active && instance == HID[i].Device_instance && dev_addr == HID[i].Device_address &&
			(HID[i].Device_type == USB_TOUCH || HID[i].Device_type == USB_TOUCHMOUSE))
		{
			USBTouchUnmount(dev_addr, instance, i);
			break;
		}
	}
	if (i < HID_SLOTS)
	{
		memset((void *)&HID[i], 0, sizeof(struct s_HID));
		HID[i].report_requested = true;
		Current_USB_devices--;
		clearrepeat(); /* a key held as it went must not go on repeating */
		int keyboards = 0;
		for (int j = 0; j < HID_SLOTS; j++)
			if (HID[j].active && HID[j].Device_type == HID_ITF_PROTOCOL_KEYBOARD)
				keyboards++;
		if (!keyboards)
		{
			keyboardseen = 0;
			memset(KeyRaw, 0, sizeof(KeyRaw));       // (no keys held by a keyboard unplugged)
			SD_LED_GPIO_Port->BSRR = SD_LED_Pin << 16;
		}
	}
}

// Invoked when received report from device via interrupt endpoint
void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance, uint8_t const *report, uint16_t len)
{
	__DSB();
	int n = -1;
	for (int i = 0; i < HID_SLOTS; i++)
		if (HID[i].active && instance == HID[i].Device_instance && dev_addr == HID[i].Device_address)
		{
			n = i;
			break;
		}
	if (n < 0)
		return; // no matching device found, discard report
	memcpy((void *)&HID[n].report[1], report, (len > 64 ? 64 : len));
	HID[n].report[0] = (len > 64 ? 64 : len);
	if (HID[n].Device_type == HID_ITF_PROTOCOL_KEYBOARD && len >= sizeof(hid_keyboard_report_t))
	{
		memcpy(KeyRaw, report, sizeof(KeyRaw));
		process_kbd_report((hid_keyboard_report_t const *)report, n);
	}
	else if (HID[n].Device_type == HID_ITF_PROTOCOL_MOUSE)
		USBMouseReport(report, len, n);
	else if (IsGamepadType(HID[n].Device_type))
		USBGamepadReport(report, len, n);
	else if (HID[n].Device_type == USB_TOUCH || HID[n].Device_type == USB_TOUCHMOUSE)
		USBTouchReport(dev_addr, instance, report, len, n);
	HID[n].report_requested = false;
	HID[n].report_timer = 0;
}
