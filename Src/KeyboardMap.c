/***************************************************************************

CMM2 MMBasic
KeyboardMap.c

HID boot-keyboard report decoder and international keymaps for the USB keyboard (the PicoMite's)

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
 * KeyboardMap.c -- HID boot-keyboard report decoder and international
 * keymaps for the CMM2's USB keyboard, from the PicoMite's
 * input/KeyboardMap.c.
 *
 * The keymap tables, the scancode enum, APP_MapKeyToUsage(), process_key(),
 * notbefore() and process_kbd_report() are the PicoMite's as they are
 * (CONFIG_GR is the CMM2's CONFIG_DE).  USR_KEYBRD_ProcessData() keeps the
 * CMM2 console's rules: the break key is not stored (as on the serial
 * console), Enter follows OPTION ... CR/LF/CRLF, and there is no IntSignal().
 * kbd_send_leds() honours OPTION USBKEYBOARD's no-LED flag.  The PicoMite's
 * Bluetooth, consumer-control and mouse parts are left out.  To take a newer
 * PicoMite version, copy the tables and the decoder again and keep the CMM2
 * functions.
 */

#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "tusb.h"
#include "KeyboardMap.h"

extern volatile int ConsoleRxBufHead;
extern volatile int ConsoleRxBufTail;
extern volatile char ConsoleRxBuf[];
extern char *KeyInterrupt;
extern volatile int Keycomplete;
extern int keyselect;
extern int sendCRLF;

int USBcode = -1;                   /* the last key's HID scancode */
uint32_t repeattime;                /* ms to the next auto-repeat (hid_app_task) */

const uint8_t UKkeyValue[202] = {
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_RESERVED_NO_EVENT_INDICATED                      = 0x00,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_ROLL_OVER                         = 0x01,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_POST_FAIL                               = 0x02,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_UNDEFINED                         = 0x03,
	97, 65,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A                                       = 0x04,
	98, 66,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_B                                       = 0x05,
	99, 67,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_C                                       = 0x06,
	100, 68,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_D                                       = 0x07,
	101, 69,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_E                                       = 0x08,
	102, 70,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F                                       = 0x09,
	103, 71,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_G                                       = 0x0A,
	104, 72,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_H                                       = 0x0B,
	105, 73,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_I                                       = 0x0C,
	106, 74,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_J                                       = 0x0D,
	107, 75,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_K                                       = 0x0E,
	108, 76,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_L                                       = 0x0F,
	109, 77,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_M                                       = 0x10,
	110, 78,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_N                                       = 0x11,
	111, 79,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_O                                       = 0x12,
	112, 80,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_P                                       = 0x13,
	113, 81,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Q                                       = 0x14,
	114, 82,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_R                                       = 0x15,
	115, 83,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_S                                       = 0x16,
	116, 84,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_T                                       = 0x17,
	117, 85,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_U                                       = 0x18,
	118, 86,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_V                                       = 0x19,
	119, 87,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_W                                       = 0x1A,
	120, 88,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_X                                       = 0x1B,
	121, 89,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Y                                       = 0x1C,
	122, 90,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z                                       = 0x1D,
	49, 33,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_1_AND_EXCLAMATION_POINT                 = 0x1E,
	50, 34,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_2_AND_AT                                = 0x1F,  QUOTE UK!!!!
	51, 35,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_3_AND_HASH                              = 0x20,
	52, 36,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_4_AND_DOLLAR                            = 0x21,
	53, 37,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_5_AND_PERCENT                           = 0x22,
	54, 94,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_6_AND_CARROT                            = 0x23,
	55, 38,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_7_AND_AMPERSAND                         = 0x24,
	56, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_8_AND_ASTERISK                          = 0x25,
	57, 40,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_9_AND_OPEN_PARENTHESIS                  = 0x26,
	48, 41,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_0_AND_CLOSE_PARENTHESIS                 = 0x27,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RETURN_ENTER                            = 0x28,
	27, 27,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ESCAPE                                  = 0x29,
	8, 8,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE                                  = 0x2A,
	9, 0x9f,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_TAB                                     = 0x2B,
	32, 32,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SPACEBAR                                = 0x2C,
	45, 95,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MINUS_AND_UNDERSCORE                    = 0x2D,
	61, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EQUAL_AND_PLUS                          = 0x2E,
	91, 123,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OPEN_BRACKET_AND_OPEN_CURLY_BRACE       = 0x2F,
	93, 125,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLOSE_BRACKET_AND_CLOSE_CURLY_BRACE     = 0x30,
	92, 124,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_BACK_SLASH_AND_PIPE                     = 0x31,
	35, 126,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_HASH_AND_TILDE                   = 0x32,
	59, 58,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SEMICOLON_AND_COLON                     = 0x33,
	39, 64,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_APOSTROPHE_AND_QUOTE                    = 0x34, @ UK///
	96, 126,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_GRAVE_ACCENT_AND_TILDE                  = 0x35,
	44, 60,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_COMMA_AND_LESS_THAN                     = 0x36,
	46, 62,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PERIOD_AND_GREATER_THAN                 = 0x37,
	47, 63,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_FORWARD_SLASH_AND_QUESTION_MARK         = 0x38,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CAPS_LOCK                               = 0x39,
	0x91, 0xB1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F1                                = 0x3A,
	0x92, 0xB2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F2                                = 0x3B,
	0x93, 0xB3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F3                                = 0x3C,
	0x94, 0xB4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F4                                = 0x3D,
	0x95, 0xB5, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F5                                = 0x3E,
	0x96, 0xB6, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F6                                = 0x3F,
	0x97, 0xB7, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F7                                = 0x40,
	0x98, 0xB8, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F8                                = 0x41,
	0x99, 0xB9, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F9                                = 0x42,
	0x9a, 0xBa, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F10                               = 0x43,
	0x9b, 0xBb, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F11                               = 0x44,
	0x9c, 0xBc, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F12                               = 0x45,
	0x9d, 0xBd, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PRINT_SCREEN                      = 0x46,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SCROLL_LOCK                             = 0x47,
	0x9e, 0x9e, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAUSE                                   = 0x48,
	0x84, 0x84, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INSERT                                  = 0x49,
	0x86, 0x86, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_HOME                                    = 0x4A,
	0x88, 0x88, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_UP                                 = 0x4B,
	0x7f, 0xa0, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE_FORWARD                          = 0x4C,
	0x87, 0x87, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_END                                     = 0x4D,
	0x89, 0x89, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_DOWN                               = 0x4E,
	0x83, 0xA3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_ARROW                             = 0x4F,
	0x82, 0xA2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_ARROW                              = 0x50,
	0x81, 0xA1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DOWN_ARROW                              = 0x51,
	0x80, 0xA4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_UP_ARROW                                = 0x52,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_NUM_LOCK_AND_CLEAR                        = 0x53,
	47, 47,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACK_SLASH                                = 0x54,
	42, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ASTERISK                                  = 0x55,
	45, 45,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_MINUS                                     = 0x56,
	43, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_PLUS                                      = 0x57,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ENTER                                     = 0x58,
	49, 0x87,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_1_AND_END                                 = 0x59,
	50, 0x81,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_2_AND_DOWN_ARROW                          = 0x5A,
	51, 0x89,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_3_AND_PAGE_DOWN                           = 0x5B,
	52, 0x82,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_4_AND_LEFT_ARROW                          = 0x5C,
	53, 53,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_5                                         = 0x5D,
	54, 0x83,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_6_AND_RIGHT_ARROW                         = 0x5E,
	55, 0x86,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_7_AND_HOME                                = 0x5F,
	56, 0x80,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_8_AND_UP_ARROW                            = 0x60,
	57, 0x88,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_9_AND_PAGE_UP                             = 0x61,
	48, 0x84,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_0_AND_INSERT                              = 0x62,
	46, 0x7f,	// USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERIOD_AND_DELETE                         = 0x63,
	92, 124		// USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_FORWARD_SLASH_AND_PIPE           = 0x64,
};

const uint8_t USkeyValue[202] = {
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_RESERVED_NO_EVENT_INDICATED                      = 0x00,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_ROLL_OVER                         = 0x01,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_POST_FAIL                               = 0x02,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_UNDEFINED                         = 0x03,
	97, 65,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A                                       = 0x04,
	98, 66,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_B                                       = 0x05,
	99, 67,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_C                                       = 0x06,
	100, 68,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_D                                       = 0x07,
	101, 69,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_E                                       = 0x08,
	102, 70,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F                                       = 0x09,
	103, 71,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_G                                       = 0x0A,
	104, 72,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_H                                       = 0x0B,
	105, 73,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_I                                       = 0x0C,
	106, 74,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_J                                       = 0x0D,
	107, 75,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_K                                       = 0x0E,
	108, 76,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_L                                       = 0x0F,
	109, 77,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_M                                       = 0x10,
	110, 78,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_N                                       = 0x11,
	111, 79,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_O                                       = 0x12,
	112, 80,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_P                                       = 0x13,
	113, 81,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Q                                       = 0x14,
	114, 82,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_R                                       = 0x15,
	115, 83,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_S                                       = 0x16,
	116, 84,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_T                                       = 0x17,
	117, 85,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_U                                       = 0x18,
	118, 86,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_V                                       = 0x19,
	119, 87,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_W                                       = 0x1A,
	120, 88,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_X                                       = 0x1B,
	121, 89,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Y                                       = 0x1C,
	122, 90,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z                                       = 0x1D,
	49, 33,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_1_AND_EXCLAMATION_POINT                 = 0x1E,
	50, 64,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_2_AND_AT                                = 0x1F,  QUOTE UK!!!!
	51, 35,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_3_AND_HASH                              = 0x20,
	52, 36,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_4_AND_DOLLAR                            = 0x21,
	53, 37,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_5_AND_PERCENT                           = 0x22,
	54, 94,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_6_AND_CARROT                            = 0x23,
	55, 38,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_7_AND_AMPERSAND                         = 0x24,
	56, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_8_AND_ASTERISK                          = 0x25,
	57, 40,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_9_AND_OPEN_PARENTHESIS                  = 0x26,
	48, 41,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_0_AND_CLOSE_PARENTHESIS                 = 0x27,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RETURN_ENTER                            = 0x28,
	27, 27,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ESCAPE                                  = 0x29,
	8, 8,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE                                  = 0x2A,
	9, 0x9f,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_TAB                                     = 0x2B,
	32, 32,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SPACEBAR                                = 0x2C,
	45, 95,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MINUS_AND_UNDERSCORE                    = 0x2D,
	61, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EQUAL_AND_PLUS                          = 0x2E,
	91, 123,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OPEN_BRACKET_AND_OPEN_CURLY_BRACE       = 0x2F,
	93, 125,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLOSE_BRACKET_AND_CLOSE_CURLY_BRACE     = 0x30,
	92, 124,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_BACK_SLASH_AND_PIPE                     = 0x31,
	92, 124,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_HASH_AND_TILDE                   = 0x32,
	59, 58,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SEMICOLON_AND_COLON                     = 0x33,
	39, 34,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_APOSTROPHE_AND_QUOTE                    = 0x34, @ UK///
	96, 126,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_GRAVE_ACCENT_AND_TILDE                  = 0x35,
	44, 60,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_COMMA_AND_LESS_THAN                     = 0x36,
	46, 62,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PERIOD_AND_GREATER_THAN                 = 0x37,
	47, 63,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_FORWARD_SLASH_AND_QUESTION_MARK         = 0x38,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CAPS_LOCK                               = 0x39,
	0x91, 0xB1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F1                                = 0x3A,
	0x92, 0xB2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F2                                = 0x3B,
	0x93, 0xB3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F3                                = 0x3C,
	0x94, 0xB4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F4                                = 0x3D,
	0x95, 0xB5, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F5                                = 0x3E,
	0x96, 0xB6, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F6                                = 0x3F,
	0x97, 0xB7, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F7                                = 0x40,
	0x98, 0xB8, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F8                                = 0x41,
	0x99, 0xB9, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F9                                = 0x42,
	0x9a, 0xBa, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F10                               = 0x43,
	0x9b, 0xBb, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F11                               = 0x44,
	0x9c, 0xBc, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F12                               = 0x45,
	0x9d, 0xBd, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PRINT_SCREEN                      = 0x46,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SCROLL_LOCK                             = 0x47,
	0x9e, 0x9e, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAUSE                                   = 0x48,
	0x84, 0x84, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INSERT                                  = 0x49,
	0x86, 0x86, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_HOME                                    = 0x4A,
	0x88, 0x88, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_UP                                 = 0x4B,
	0x7f, 0xa0, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE_FORWARD                          = 0x4C,
	0x87, 0x87, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_END                                     = 0x4D,
	0x89, 0x89, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_DOWN                               = 0x4E,
	0x83, 0xA3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_ARROW                             = 0x4F,
	0x82, 0xA2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_ARROW                              = 0x50,
	0x81, 0xA1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DOWN_ARROW                              = 0x51,
	0x80, 0xA4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_UP_ARROW                                = 0x52,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_NUM_LOCK_AND_CLEAR                        = 0x53,
	47, 47,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACK_SLASH                                = 0x54,
	42, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ASTERISK                                  = 0x55,
	45, 45,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_MINUS                                     = 0x56,
	43, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_PLUS                                      = 0x57,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ENTER                                     = 0x58,
	49, 0x87,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_1_AND_END                                 = 0x59,
	50, 0x81,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_2_AND_DOWN_ARROW                          = 0x5A,
	51, 0x89,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_3_AND_PAGE_DOWN                           = 0x5B,
	52, 0x82,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_4_AND_LEFT_ARROW                          = 0x5C,
	53, 53,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_5                                         = 0x5D,
	54, 0x83,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_6_AND_RIGHT_ARROW                         = 0x5E,
	55, 0x86,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_7_AND_HOME                                = 0x5F,
	56, 0x80,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_8_AND_UP_ARROW                            = 0x60,
	57, 0x88,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_9_AND_PAGE_UP                             = 0x61,
	48, 0x84,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_0_AND_INSERT                              = 0x62,
	46, 0x7f,	// USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERIOD_AND_DELETE                         = 0x63,
	92, 124		// USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_FORWARD_SLASH_AND_PIPE           = 0x64,
};
const uint8_t DEkeyValue[202] = {
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_RESERVED_NO_EVENT_INDICATED                      = 0x00,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_ROLL_OVER                         = 0x01,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_POST_FAIL                               = 0x02,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_UNDEFINED                         = 0x03,
	97, 65,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A                                       = 0x04,
	98, 66,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_B                                       = 0x05,
	99, 67,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_C                                       = 0x06,
	100, 68,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_D                                       = 0x07,
	101, 69,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_E                                       = 0x08,
	102, 70,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F                                       = 0x09,
	103, 71,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_G                                       = 0x0A,
	104, 72,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_H                                       = 0x0B,
	105, 73,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_I                                       = 0x0C,
	106, 74,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_J                                       = 0x0D,
	107, 75,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_K                                       = 0x0E,
	108, 76,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_L                                       = 0x0F,
	109, 77,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_M                                       = 0x10,
	110, 78,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_N                                       = 0x11,
	111, 79,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_O                                       = 0x12,
	112, 80,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_P                                       = 0x13,
	113, 81,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Q                                       = 0x14,
	114, 82,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_R                                       = 0x15,
	115, 83,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_S                                       = 0x16,
	116, 84,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_T                                       = 0x17,
	117, 85,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_U                                       = 0x18,
	118, 86,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_V                                       = 0x19,
	119, 87,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_W                                       = 0x1A,
	120, 88,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_X                                       = 0x1B,
	122, 90,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Y                                       = 0x1C,
	121, 89,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z                                       = 0x1D,
	49, 33,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_1_AND_EXCLAMATION_POINT                 = 0x1E,
	50, 34,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_2_AND_AT                                = 0x1F,
	51, 200,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_3_AND_HASH                              = 0x20,      DE: §=245
	52, 36,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_4_AND_DOLLAR                            = 0x21,
	53, 37,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_5_AND_PERCENT                           = 0x22,
	54, 38,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_6_AND_CARROT                            = 0x23,
	55, 47,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_7_AND_AMPERSAND                         = 0x24,
	56, 40,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_8_AND_ASTERISK                          = 0x25,
	57, 41,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_9_AND_OPEN_PARENTHESIS                  = 0x26,
	48, 61,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_0_AND_CLOSE_PARENTHESIS                 = 0x27,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RETURN_ENTER                            = 0x28,
	27, 27,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ESCAPE                                  = 0x29,
	8, 8,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE                                  = 0x2A,
	9, 0x9f,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_TAB                                     = 0x2B,
	32, 32,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SPACEBAR                                = 0x2C,
	201, 63,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MINUS_AND_UNDERSCORE                    = 0x2D,        DE: ß=225
	202, 96,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EQUAL_AND_PLUS                          = 0x2E,   DE: ´=239
	203, 204,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OPEN_BRACKET_AND_OPEN_CURLY_BRACE       = 0x2F,         DE: ü=129,Ü=154
	43, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLOSE_BRACKET_AND_CLOSE_CURLY_BRACE     = 0x30,
	35, 39,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_BACK_SLASH_AND_PIPE                     = 0x31,
	35, 39,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_HASH_AND_TILDE                   = 0x32,
	205, 206,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SEMICOLON_AND_COLON                     = 0x33,   DE: ö=228,Ö=229
	207, 208,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_APOSTROPHE_AND_QUOTE                    = 0x34,   DE: ä=132,Ä=142
	94, 209,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_GRAVE_ACCENT_AND_TILDE                  = 0x35,   DE: °=167
	44, 59,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_COMMA_AND_LESS_THAN                     = 0x36,
	46, 58,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PERIOD_AND_GREATER_THAN                 = 0x37,
	45, 95,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_FORWARD_SLASH_AND_QUESTION_MARK         = 0x38,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CAPS_LOCK                               = 0x39,
	0x91, 0xB1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F1                                = 0x3A,
	0x92, 0xB2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F2                                = 0x3B,
	0x93, 0xB3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F3                                = 0x3C,
	0x94, 0xB4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F4                                = 0x3D,
	0x95, 0xB5, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F5                                = 0x3E,
	0x96, 0xB6, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F6                                = 0x3F,
	0x97, 0xB7, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F7                                = 0x40,
	0x98, 0xB8, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F8                                = 0x41,
	0x99, 0xB9, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F9                                = 0x42,
	0x9a, 0xBa, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F10                               = 0x43,
	0x9b, 0xBb, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F11                               = 0x44,
	0x9c, 0xBc, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F12                               = 0x45,
	0x9d, 0xBd, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PRINT_SCREEN                      = 0x46,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SCROLL_LOCK                             = 0x47,
	0x9e, 0x9e, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAUSE                                   = 0x48,
	0x84, 0x84, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INSERT                                  = 0x49,
	0x86, 0x86, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_HOME                                    = 0x4A,
	0x88, 0x88, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_UP                                 = 0x4B,
	0x7f, 0xa0, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE_FORWARD                          = 0x4C,
	0x87, 0x87, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_END                                     = 0x4D,
	0x89, 0x89, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_DOWN                               = 0x4E,
	0x83, 0xA3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_ARROW                             = 0x4F,
	0x82, 0xA2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_ARROW                              = 0x50,
	0x81, 0xA1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DOWN_ARROW                              = 0x51,
	0x80, 0xA4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_UP_ARROW                                = 0x52,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_NUM_LOCK_AND_CLEAR                        = 0x53,
	47, 47,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACK_SLASH                                = 0x54,
	42, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ASTERISK                                  = 0x55,
	45, 45,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_MINUS                                     = 0x56,
	43, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_PLUS                                      = 0x57,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ENTER                                     = 0x58,
	49, 0x87,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_1_AND_END                                 = 0x59,
	50, 0x81,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_2_AND_DOWN_ARROW                          = 0x5A,
	51, 0x89,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_3_AND_PAGE_DOWN                           = 0x5B,
	52, 0x82,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_4_AND_LEFT_ARROW                          = 0x5C,
	53, 53,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_5                                         = 0x5D,
	54, 0x83,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_6_AND_RIGHT_ARROW                         = 0x5E,
	55, 0x86,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_7_AND_HOME                                = 0x5F,
	56, 0x80,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_8_AND_UP_ARROW                            = 0x60,
	57, 0x88,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_9_AND_PAGE_UP                             = 0x61,
	48, 0x84,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_0_AND_INSERT                              = 0x62,
	46, 0x7f,	// USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERIOD_AND_DELETE                         = 0x63,
	60, 62		// USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_FORWARD_SLASH_AND_PIPE           = 0x64,
};
const uint8_t FRkeyValue[202] = {
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_RESERVED_NO_EVENT_INDICATED                      = 0x00,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_ROLL_OVER                         = 0x01,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_POST_FAIL                               = 0x02,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_UNDEFINED                         = 0x03,
	113, 81,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A                                    = 0x04, FR Q
	98, 66,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_B                                     = 0x05,
	99, 67,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_C                                     = 0x06,
	100, 68,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_D                                    = 0x07,
	101, 69,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_E                                    = 0x08,
	102, 70,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F                                    = 0x09,
	103, 71,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_G                                    = 0x0A,
	104, 72,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_H                                    = 0x0B,
	105, 73,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_I                                    = 0x0C,
	106, 74,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_J                                    = 0x0D,
	107, 75,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_K                                    = 0x0E,
	108, 76,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_L                                    = 0x0F,
	44, 63,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_M                                     = 0x10, FR ,?
	110, 78,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_N                                    = 0x11,
	111, 79,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_O                                    = 0x12,
	112, 80,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_P                                    = 0x13,
	97, 65,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Q                                     = 0x14, FR A
	114, 82,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_R                                    = 0x15,
	115, 83,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_S                                    = 0x16,
	116, 84,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_T                                    = 0x17,
	117, 85,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_U                                    = 0x18,
	118, 86,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_V                                    = 0x19,
	122, 90,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_W                                    = 0x1A, FR Z
	120, 88,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_X                                    = 0x1B,
	121, 89,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Y                                    = 0x1C,
	119, 87,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z                                    = 0x1D, FR W
	38, 49,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_1_AND_EXCLAMATION_POINT               = 0x1E, FR & 1
	233, 50,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_2_AND_AT                             = 0x1F, FR é 2 ~
	34, 51,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_3_AND_HASH                            = 0x20, FR " 3 #
	39, 52,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_4_AND_DOLLAR                          = 0x21, FR ' 4 {
	40, 53,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_5_AND_PERCENT                         = 0x22, FR ( 5 [
	45, 54,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_6_AND_CARROT                          = 0x23, FR - 6
	232, 55,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_7_AND_AMPERSAND                      = 0x24, FR è 7 `
	95, 56,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_8_AND_ASTERISK                        = 0x25, FR _ 8 '\'
	135, 57,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_9_AND_OPEN_PARENTHESIS               = 0x26, FR ç 9 ^
	00, 48,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_0_AND_CLOSE_PARENTHESIS               = 0x27, FR à 0 @
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RETURN_ENTER                          = 0x28,
	27, 27,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ESCAPE                                = 0x29,
	8, 8,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE                                  = 0x2A,
	9, 0x9f,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_TAB                                     = 0x2B,
	32, 32,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SPACEBAR                              = 0x2C,
	41, 00,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MINUS_AND_UNDERSCORE                  = 0x2D, FR ) ]
	61, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EQUAL_AND_PLUS                        = 0x2E,
	94, 168,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OPEN_BRACKET_AND_OPEN_CURLY_BRACE    = 0x2F, FR ^ ¨
	36, 163,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLOSE_BRACKET_AND_CLOSE_CURLY_BRACE  = 0x30, FR $ £
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_BACK_SLASH_AND_PIPE                     = 0x31, -- not present --
	42, 181,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_HASH_AND_TILDE                = 0x32, FR * µ
	109, 77,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SEMICOLON_AND_COLON                  = 0x33, FR M
	249, 37,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_APOSTROPHE_AND_QUOTE                 = 0x34, FR ù %
	178, 00,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_GRAVE_ACCENT_AND_TILDE               = 0x35, FR ²
	59, 46,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_COMMA_AND_LESS_THAN                   = 0x36, FR ; .
	58, 47,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PERIOD_AND_GREATER_THAN               = 0x37, FR : /
	33, 167,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_FORWARD_SLASH_AND_QUESTION_MARK      = 0x38, FR ! §
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CAPS_LOCK                               = 0x39,
	0x91, 0xB1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F1                                = 0x3A,
	0x92, 0xB2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F2                                = 0x3B,
	0x93, 0xB3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F3                                = 0x3C,
	0x94, 0xB4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F4                                = 0x3D,
	0x95, 0xB5, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F5                                = 0x3E,
	0x96, 0xB6, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F6                                = 0x3F,
	0x97, 0xB7, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F7                                = 0x40,
	0x98, 0xB8, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F8                                = 0x41,
	0x99, 0xB9, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F9                                = 0x42,
	0x9a, 0xBa, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F10                               = 0x43,
	0x9b, 0xBb, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F11                               = 0x44,
	0x9c, 0xBc, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F12                               = 0x45,
	0x9d, 0xBd, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PRINT_SCREEN                      = 0x46,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SCROLL_LOCK                             = 0x47,
	0x9e, 0x9e, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAUSE                                   = 0x48,
	0x84, 0x84, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INSERT                                = 0x49,
	0x86, 0x86, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_HOME                                  = 0x4A,
	0x88, 0x88, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_UP                               = 0x4B,
	0x7f, 0xa0, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE_FORWARD                    = 0x4C,
	0x87, 0x87, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_END                               = 0x4D,
	0x89, 0x89, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_DOWN                         = 0x4E,
	0x83, 0xA3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_ARROW                       = 0x4F,
	0x82, 0xA2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_ARROW                        = 0x50,
	0x81, 0xA1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DOWN_ARROW                        = 0x51,
	0x80, 0xA4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_UP_ARROW                          = 0x52,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_NUM_LOCK_AND_CLEAR                        = 0x53,
	47, 47,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACK_SLASH                              = 0x54,
	42, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ASTERISK                                = 0x55,
	45, 45,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_MINUS                                   = 0x56,
	43, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_PLUS                                    = 0x57,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ENTER                                   = 0x58,
	49, 0x87,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_1_AND_END                             = 0x59,
	50, 0x81,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_2_AND_DOWN_ARROW                      = 0x5A,
	51, 0x89,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_3_AND_PAGE_DOWN                       = 0x5B,
	52, 0x82,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_4_AND_LEFT_ARROW                      = 0x5C,
	53, 53,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_5                                       = 0x5D,
	54, 0x83,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_6_AND_RIGHT_ARROW                     = 0x5E,
	55, 0x86,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_7_AND_HOME                            = 0x5F,
	56, 0x80,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_8_AND_UP_ARROW                        = 0x60,
	57, 0x88,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_9_AND_PAGE_UP                         = 0x61,
	48, 0x84,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_0_AND_INSERT                          = 0x62,
	46, 0x7f,	// USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERIOD_AND_DELETE                     = 0x63,
	60, 62		// USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_FORWARD_SLASH_AND_PIPE          = 0x64, FR < >
};
const uint8_t ESkeyValue[202] = {
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_RESERVED_NO_EVENT_INDICATED                    = 0x00,
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_ROLL_OVER                       = 0x01,
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_POST_FAIL                             = 0x02,
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_UNDEFINED                       = 0x03,
	97, 65,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A                                     = 0x04,
	98, 66,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_B                                     = 0x05,
	99, 67,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_C                                     = 0x06,
	100, 68,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_D                                     = 0x07,
	101, 69,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_E                                     = 0x08, ALT GR -> €
	102, 70,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F                                     = 0x09,
	103, 71,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_G                                     = 0x0A,
	104, 72,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_H                                     = 0x0B,
	105, 73,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_I                                     = 0x0C,
	106, 74,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_J                                     = 0x0D,
	107, 75,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_K                                     = 0x0E,
	108, 76,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_L                                     = 0x0F,
	109, 77,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_M                                     = 0x10,
	110, 78,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_N                                     = 0x11,
	111, 79,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_O                                     = 0x12,
	112, 80,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_P                                     = 0x13,
	113, 81,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Q                                     = 0x14,
	114, 82,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_R                                     = 0x15,
	115, 83,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_S                                     = 0x16,
	116, 84,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_T                                     = 0x17,
	117, 85,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_U                                     = 0x18,
	118, 86,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_V                                     = 0x19,
	119, 87,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_W                                     = 0x1A,
	120, 88,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_X                                     = 0x1B,
	121, 89,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Y                                     = 0x1C,
	122, 90,	//       USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z                                     = 0x1D,·
	49, 33,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_1_AND_EXCLAMATION_POINT               = 0x1E, ALT GR -> |
	50, 34,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_2_AND_AT                              = 0x1F, ALT GR -> @
	51, 0,		//         USB_HID_KEYBOARD_KEYPAD_KEYBOARD_3_AND_HASH                            = 0x20, ALT GR -> #
	52, 36,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_4_AND_DOLLAR                          = 0x21, ALT GR -> ~
	53, 37,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_5_AND_PERCENT                         = 0x22,
	54, 38,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_6_AND_CARROT                          = 0x23,
	55, 47,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_7_AND_AMPERSAND                       = 0x24,
	56, 40,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_8_AND_ASTERISK                        = 0x25,
	57, 41,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_9_AND_OPEN_PARENTHESIS                = 0x26,
	48, 61,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_0_AND_CLOSE_PARENTHESIS               = 0x27,
	10, 10,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RETURN_ENTER                          = 0x28,
	27, 27,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ESCAPE                                = 0x29,
	8, 8,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE                                = 0x2A,
	9, 0x9f,	//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_TAB                                   = 0x2B,
	32, 32,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SPACEBAR                              = 0x2C,
	39, 63,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MINUS_AND_UNDERSCORE                  = 0x2D,
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EQUAL_AND_PLUS                        = 0x2E,
	0, 94,		//         USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OPEN_BRACKET_AND_OPEN_CURLY_BRACE     = 0x2F, ALT GR -> [
	43, 42,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLOSE_BRACKET_AND_CLOSE_CURLY_BRACE   = 0x30, ALT GR -> ]
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_BACK_SLASH_AND_PIPE                   = 0x31, ALT GR -> }
	92, 0,		//         USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_HASH_AND_TILDE                 = 0x32,
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SEMICOLON_AND_COLON                   = 0x33,
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_APOSTROPHE_AND_QUOTE                  = 0x34, ALT GR -> {
	96, 96,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_GRAVE_ACCENT_AND_TILDE                = 0x35, ALT GR -> backslash  (Tecla º)
	44, 59,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_COMMA_AND_LESS_THAN                   = 0x36,
	46, 58,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PERIOD_AND_GREATER_THAN               = 0x37,
	45, 95,		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_FORWARD_SLASH_AND_QUESTION_MARK       = 0x38,
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CAPS_LOCK                             = 0x39,
	0x91, 0xB1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F1                                = 0x3A,
	0x92, 0xB2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F2                                = 0x3B,
	0x93, 0xB3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F3                                = 0x3C,
	0x94, 0xB4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F4                                = 0x3D,
	0x95, 0xB5, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F5                                = 0x3E,
	0x96, 0xB6, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F6                                = 0x3F,
	0x97, 0xB7, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F7                                = 0x40,
	0x98, 0xB8, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F8                                = 0x41,
	0x99, 0xB9, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F9                                = 0x42,
	0x9a, 0xBa, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F10                               = 0x43,
	0x9b, 0xBb, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F11                               = 0x44,
	0x9c, 0xBc, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F12                               = 0x45,
	0x9d, 0xBd, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PRINT_SCREEN                      = 0x46,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SCROLL_LOCK                             = 0x47,
	0x9e, 0x9e, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAUSE                                   = 0x48,
	0x84, 0x84, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INSERT                                = 0x49,
	0x86, 0x86, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_HOME                                  = 0x4A,
	0x88, 0x88, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_UP                               = 0x4B,
	0x7f, 0xa0, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE_FORWARD                        = 0x4C,
	0x87, 0x87, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_END                                   = 0x4D,
	0x89, 0x89, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_DOWN                             = 0x4E,
	0x83, 0xA3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_ARROW                           = 0x4F,
	0x82, 0xA2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_ARROW                            = 0x50,
	0x81, 0xA1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DOWN_ARROW                            = 0x51,
	0x80, 0xA4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_UP_ARROW                              = 0x52,
	0, 0,		//          USB_HID_KEYBOARD_KEYPAD_KEYPAD_NUM_LOCK_AND_CLEAR                      = 0x53,
	47, 47,		//        USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACK_SLASH                              = 0x54,
	42, 42,		//        USB_HID_KEYBOARD_KEYPAD_KEYPAD_ASTERISK                                = 0x55,
	45, 45,		//        USB_HID_KEYBOARD_KEYPAD_KEYPAD_MINUS                                   = 0x56,
	43, 43,		//        USB_HID_KEYBOARD_KEYPAD_KEYPAD_PLUS                                    = 0x57,
	10, 10,		//        USB_HID_KEYBOARD_KEYPAD_KEYPAD_ENTER                                   = 0x58,
	49, 0x87,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_1_AND_END                               = 0x59,
	50, 0x81,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_2_AND_DOWN_ARROW                        = 0x5A,
	51, 0x89,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_3_AND_PAGE_DOWN                         = 0x5B,
	52, 0x82,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_4_AND_LEFT_ARROW                        = 0x5C,
	53, 53,		//        USB_HID_KEYBOARD_KEYPAD_KEYPAD_5                                       = 0x5D,
	54, 0x83,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_6_AND_RIGHT_ARROW                       = 0x5E,
	55, 0x86,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_7_AND_HOME                              = 0x5F,
	56, 0x80,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_8_AND_UP_ARROW                          = 0x60,
	57, 0x88,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_9_AND_PAGE_UP                           = 0x61,
	48, 0x84,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_0_AND_INSERT                            = 0x62,
	46, 0x7f,	//      USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERIOD_AND_DELETE                       = 0x63,
	60, 62		//        USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_FORWARD_SLASH_AND_PIPE         = 0x64,
};
const uint8_t BEkeyValue[202] = {
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_RESERVED_NO_EVENT_INDICATED                      = 0x00,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_ROLL_OVER                         = 0x01,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_POST_FAIL                               = 0x02,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_UNDEFINED                         = 0x03,
	113, 81,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A                                       = 0x04,
	98, 66,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_B                                       = 0x05,
	99, 67,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_C                                       = 0x06,
	100, 68,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_D                                       = 0x07,
	101, 69,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_E                                       = 0x08,
	102, 70,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F                                       = 0x09,
	103, 71,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_G                                       = 0x0A,
	104, 72,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_H                                       = 0x0B,
	105, 73,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_I                                       = 0x0C,
	106, 74,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_J                                       = 0x0D,
	107, 75,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_K                                       = 0x0E,
	108, 76,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_L                                       = 0x0F,
	44, 63,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_M                                       = 0x10,
	110, 78,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_N                                       = 0x11,
	111, 79,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_O                                       = 0x12,
	112, 80,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_P                                       = 0x13,
	97, 65,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Q                                       = 0x14,
	114, 82,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_R                                       = 0x15,
	115, 83,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_S                                       = 0x16,
	116, 84,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_T                                       = 0x17,
	117, 85,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_U                                       = 0x18,
	118, 86,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_V                                       = 0x19,
	122, 90,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_W                             = 0x1A,
	120, 88,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_X                                       = 0x1B,
	121, 89,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Y                             = 0x1C,
	119, 87,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z                                       = 0x1D,
	38, 49,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_1_AND_EXCLAMATION_POINT                 = 0x1E,
	64, 50,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_2_AND_AT                                = 0x1F,
	34, 51,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_3_AND_HASH                              = 0x20,
	39, 52,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_4_AND_DOLLAR                            = 0x21,
	40, 53,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_5_AND_PERCENT                           = 0x22,
	36, 54,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_6_AND_CARROT                            = 0x23,
	96, 55,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_7_AND_AMPERSAND                         = 0x24,
	33, 56,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_8_AND_ASTERISK                          = 0x25,
	123, 57,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_9_AND_OPEN_PARENTHESIS                  = 0x26,
	125, 48,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_0_AND_CLOSE_PARENTHESIS                 = 0x27,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RETURN_ENTER                            = 0x28,
	27, 27,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ESCAPE                                  = 0x29,
	8, 8,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE                                  = 0x2A,
	9, 9,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_TAB                                     = 0x2B,
	32, 32,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SPACEBAR                                = 0x2C,
	41, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MINUS_AND_UNDERSCORE                    = 0x2D,
	45, 95,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EQUAL_AND_PLUS                          = 0x2E,
	91, 94,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OPEN_BRACKET_AND_OPEN_CURLY_BRACE       = 0x2F,
	36, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLOSE_BRACKET_AND_CLOSE_CURLY_BRACE     = 0x30,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_BACK_SLASH_AND_PIPE                     = 0x31,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_HASH_AND_TILDE                   = 0x32,
	109, 77,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SEMICOLON_AND_COLON                     = 0x33,
	0, 37,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_APOSTROPHE_AND_QUOTE                    = 0x34,
	35, 124,	//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_GRAVE_ACCENT_AND_TILDE                  = 0x35,
	59, 46,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_COMMA_AND_LESS_THAN                     = 0x36,
	58, 47,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PERIOD_AND_GREATER_THAN                 = 0x37,
	61, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_FORWARD_SLASH_AND_QUESTION_MARK         = 0x38,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CAPS_LOCK                               = 0x39,
	0x91, 0xB1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F1                                = 0x3A,
	0x92, 0xB2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F2                                = 0x3B,
	0x93, 0xB3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F3                                = 0x3C,
	0x94, 0xB4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F4                                = 0x3D,
	0x95, 0xB5, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F5                                = 0x3E,
	0x96, 0xB6, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F6                                = 0x3F,
	0x97, 0xB7, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F7                                = 0x40,
	0x98, 0xB8, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F8                                = 0x41,
	0x99, 0xB9, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F9                                = 0x42,
	0x9a, 0xBa, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F10                               = 0x43,
	0x9b, 0xBb, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F11                               = 0x44,
	0x9c, 0xBc, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F12                               = 0x45,
	0x9d, 0xBd, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PRINT_SCREEN                      = 0x46,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SCROLL_LOCK                             = 0x47,
	0x9e, 0x9e, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAUSE                                   = 0x48,
	0x84, 0x84, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INSERT                                  = 0x49,
	0x86, 0x86, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_HOME                                    = 0x4A,
	0x88, 0x88, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_UP                                 = 0x4B,
	0x7f, 0xa0, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE_FORWARD                          = 0x4C,
	0x87, 0x87, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_END                                     = 0x4D,
	0x89, 0x89, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_DOWN                               = 0x4E,
	0x83, 0xA3, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_ARROW                             = 0x4F,
	0x82, 0xA2, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_ARROW                              = 0x50,
	0x81, 0xA1, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DOWN_ARROW                              = 0x51,
	0x80, 0xA4, //    USB_HID_KEYBOARD_KEYPAD_KEYBOARD_UP_ARROW                                = 0x52,
	0, 0,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_NUM_LOCK_AND_CLEAR                        = 0x53,
	47, 47,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACK_SLASH                                = 0x54,
	42, 42,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ASTERISK                                  = 0x55,
	45, 45,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_MINUS                                     = 0x56,
	43, 43,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_PLUS                                      = 0x57,
	10, 10,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_ENTER                                     = 0x58,
	49, 0x87,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_1_AND_END                                 = 0x59,
	50, 0x81,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_2_AND_DOWN_ARROW                          = 0x5A,
	51, 0x89,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_3_AND_PAGE_DOWN                           = 0x5B,
	52, 0x82,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_4_AND_LEFT_ARROW                          = 0x5C,
	53, 53,		//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_5                                         = 0x5D,
	54, 0x83,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_6_AND_RIGHT_ARROW                         = 0x5E,
	55, 0x86,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_7_AND_HOME                                = 0x5F,
	56, 0x80,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_8_AND_UP_ARROW                            = 0x60,
	57, 0x88,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_9_AND_PAGE_UP                             = 0x61,
	48, 0x84,	//    USB_HID_KEYBOARD_KEYPAD_KEYPAD_0_AND_INSERT                              = 0x62,
	46, 0x7f,	// USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERIOD_AND_DELETE                         = 0x63,
	60, 62		// USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_FORWARD_SLASH_AND_PIPE           = 0x64,
};

/* Shared keyboard-state globals. Referenced from external code (e.g.
   KeyDown[] is read by the KEYDOWN() BASIC function in Functions.c).
   Storage lives here so both USB and BTH builds share state. */
int caps_lock = 0;
int num_lock = 0;
int scroll_lock = 0;
int KeyDown[7];
const uint8_t *keylayout;

static bool notbefore(int i, uint8_t *current_keys, uint8_t *prev_keys);
static void process_key(int key, uint8_t n, int modifier);

/* HID Keyboard modifier byte bits. Defined here only when tinyusb's
   class/hid/hid.h has not already provided them (USB-host build pulls
   them in via tusb.h; BLE-HID-host build does not). Both layouts are
   identical -- these are standard HID Usage IDs. */
#ifndef TUSB_HID_H_
#define KEYBOARD_MODIFIER_LEFTCTRL 0x01
#define KEYBOARD_MODIFIER_LEFTSHIFT 0x02
#define KEYBOARD_MODIFIER_LEFTALT 0x04
#define KEYBOARD_MODIFIER_LEFTGUI 0x08
#define KEYBOARD_MODIFIER_RIGHTCTRL 0x10
#define KEYBOARD_MODIFIER_RIGHTSHIFT 0x20
#define KEYBOARD_MODIFIER_RIGHTALT 0x40
#define KEYBOARD_MODIFIER_RIGHTGUI 0x80
#endif

/* HID Usage IDs for keyboard scancodes. Moved here from USBKeyboard.c
   so the BLE-HID-host build can use them too. These values are the
   USB HID Usage Page 0x07 (Keyboard) IDs -- standard, not tinyusb-
   specific despite the USB_HID_ prefix on the names. */
typedef enum
{
	USB_HID_KEYBOARD_KEYPAD_RESERVED_NO_EVENT_INDICATED = 0x00,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_ROLL_OVER = 0x01,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_POST_FAIL = 0x02,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ERROR_UNDEFINED = 0x03,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A = 0x04,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_B = 0x05,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_C = 0x06,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_D = 0x07,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_E = 0x08,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F = 0x09,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_G = 0x0A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_H = 0x0B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_I = 0x0C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_J = 0x0D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_K = 0x0E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_L = 0x0F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_M = 0x10,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_N = 0x11,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_O = 0x12,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_P = 0x13,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Q = 0x14,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_R = 0x15,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_S = 0x16,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_T = 0x17,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_U = 0x18,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_V = 0x19,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_W = 0x1A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_X = 0x1B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Y = 0x1C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z = 0x1D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_1_AND_EXCLAMATION_POINT = 0x1E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_2_AND_AT = 0x1F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_3_AND_HASH = 0x20,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_4_AND_DOLLAR = 0x21,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_5_AND_PERCENT = 0x22,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_6_AND_CARROT = 0x23,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_7_AND_AMPERSAND = 0x24,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_8_AND_ASTERISK = 0x25,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_9_AND_OPEN_PARENTHESIS = 0x26,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_0_AND_CLOSE_PARENTHESIS = 0x27,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RETURN_ENTER = 0x28,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ESCAPE = 0x29,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE = 0x2A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_TAB = 0x2B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SPACEBAR = 0x2C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MINUS_AND_UNDERSCORE = 0x2D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EQUAL_AND_PLUS = 0x2E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OPEN_BRACKET_AND_OPEN_CURLY_BRACE = 0x2F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLOSE_BRACKET_AND_CLOSE_CURLY_BRACE = 0x30,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_BACK_SLASH_AND_PIPE = 0x31,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_HASH_AND_TILDE = 0x32,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SEMICOLON_AND_COLON = 0x33,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_APOSTROPHE_AND_QUOTE = 0x34,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_GRAVE_ACCENT_AND_TILDE = 0x35,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_COMMA_AND_LESS_THAN = 0x36,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PERIOD_AND_GREATER_THAN = 0x37,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_FORWARD_SLASH_AND_QUESTION_MARK = 0x38,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CAPS_LOCK = 0x39,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F1 = 0x3A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F2 = 0x3B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F3 = 0x3C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F4 = 0x3D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F5 = 0x3E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F6 = 0x3F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F7 = 0x40,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F8 = 0x41,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F9 = 0x42,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F10 = 0x43,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F11 = 0x44,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F12 = 0x45,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PRINT_SCREEN = 0x46,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SCROLL_LOCK = 0x47,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAUSE = 0x48,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INSERT = 0x49,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_HOME = 0x4A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_UP = 0x4B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DELETE_FORWARD = 0x4C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_END = 0x4D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PAGE_DOWN = 0x4E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_ARROW = 0x4F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_ARROW = 0x50,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_DOWN_ARROW = 0x51,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_UP_ARROW = 0x52,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_NUM_LOCK_AND_CLEAR = 0x53,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACK_SLASH = 0x54,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_ASTERISK = 0x55,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_MINUS = 0x56,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_PLUS = 0x57,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_ENTER = 0x58,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_1_AND_END = 0x59,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_2_AND_DOWN_ARROW = 0x5A,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_3_AND_PAGE_DOWN = 0x5B,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_4_AND_LEFT_ARROW = 0x5C,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_5 = 0x5D,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_6_AND_RIGHT_ARROW = 0x5E,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_7_AND_HOME = 0x5F,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_8_AND_UP_ARROW = 0x60,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_9_AND_PAGE_UP = 0x61,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_0_AND_INSERT = 0x62,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERIOD_AND_DELETE = 0x63,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_FORWARD_SLASH_AND_PIPE = 0x64,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_APPLICATION = 0x65,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_POWER = 0x66,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EQUAL_SIZE = 0x67,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F13 = 0x68,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F14 = 0x69,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F15 = 0x6A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F16 = 0x6B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F17 = 0x6C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F18 = 0x6D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F19 = 0x6E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F20 = 0x6F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F21 = 0x70,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F22 = 0x71,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F23 = 0x72,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_F24 = 0x73,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EXECUTE = 0x74,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_HELP = 0x75,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MENU = 0x76,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SELECT = 0x77,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_STOP = 0x78,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_AGAIN = 0x79,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_UNDO = 0x7A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CUT = 0x7B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_COPY = 0x7C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PASTE = 0x7D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_FIND = 0x7E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_MUTE = 0x7F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_VOLUME_UP = 0x80,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_VOLUME_DOWN = 0x81,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LOCKING_CAPS_LOCK = 0x82,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LOCKING_NUM_LOCK = 0x83,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LOCKING_SCROLL_LOCK = 0x84,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_COMMA = 0x85,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_EQUAL_SIGN = 0x86,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL1 = 0x87,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL2 = 0x88,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL3 = 0x89,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL4 = 0x8A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL5 = 0x8B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL6 = 0x8C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL7 = 0x8D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL8 = 0x8E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_INTERNATIONAL9 = 0x8F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG1 = 0x90,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG2 = 0x91,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG3 = 0x92,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG4 = 0x93,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG5 = 0x94,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG6 = 0x95,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG7 = 0x96,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG8 = 0x97,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LANG9 = 0x98,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_ALTERNATE_ERASE = 0x99,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SYS_REQ_ATTENTION = 0x9A,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CANCEL = 0x9B,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLEAR = 0x9C,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_PRIOR = 0x9D,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RETURN = 0x9E,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SEPARATOR = 0x9F,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OUT = 0xA0,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_OPER = 0xA1,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CLEAR_AGAIN = 0xA2,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CR_SEL_PROPS = 0xA3,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_EX_SEL = 0xA4,
	/* Reserved                                                                         = 0xA5-0xAF */
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_00 = 0xB0,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_000 = 0xB1,
	USB_HID_KEYBOARD_KEYPAD_THOUSANDS_SEPARATOR = 0xB2,
	USB_HID_KEYBOARD_KEYPAD_DECIMAL_SEPARATOR = 0xB3,
	USB_HID_KEYBOARD_KEYPAD_CURRENCY_UNIT = 0xB4,
	USB_HID_KEYBOARD_KEYPAD_CURRENTY_SUB_UNIT = 0xB5,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_OPEN_PARENTHESIS = 0xB6,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_CLOSE_PARENTHESIS = 0xB7,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_OPEN_CURLY_BRACE = 0xB8,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_CLOSE_CURLY_BRACE = 0xB9,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_TAB = 0xBA,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACKSPACE = 0xBB,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_A = 0xBC,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_B = 0xBD,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_C = 0xBE,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_D = 0xBF,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_E = 0xC0,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_F = 0xC1,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_XOR = 0xC2,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_CARROT = 0xC3,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERCENT_SIGN = 0xC4,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_LESS_THAN = 0xC5,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_GREATER_THAN = 0xC6,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_AMPERSAND = 0xC7,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_DOUBLE_AMPERSAND = 0xC8,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_PIPE = 0xC9,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_DOUBLE_PIPE = 0xCA,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_COLON = 0xCB,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_HASH = 0xCC,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_SPACE = 0xCD,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_AT = 0xCE,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_EXCLAMATION_POINT = 0xCF,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_MEMORY_STORE = 0xD0,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_MEMORY_RECALL = 0xD1,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_MEMORY_CLEAR = 0xD2,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_MEMORY_ADD = 0xD3,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_MEMORY_SUBTRACT = 0xD4,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_MEMORY_MULTIPLY = 0xD5,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_MEMORY_DIVIDE = 0xD6,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_PLUS_MINUS = 0xD7,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_CLEAR = 0xD8,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_CLEAR_ENTRY = 0xD9,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_BINARY = 0xDA,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_OCTAL = 0xDB,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_DECIMAL = 0xDC,
	USB_HID_KEYBOARD_KEYPAD_KEYPAD_HEXADECIMAL = 0xDD,
	/* Reserved                                                                         = 0xDE-0xDF */
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_CONTROL = 0xE0,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_SHIFT = 0xE1,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_ALT = 0xE2,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_LEFT_GUI = 0xE3,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_CONTROL = 0xE4,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_SHIFT = 0xE5,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_ALT = 0xE6,
	USB_HID_KEYBOARD_KEYPAD_KEYBOARD_RIGHT_GUI = 0xE7
	// 0xE8-0xFFFF reserved
} USB_HID_KEYBOARD_KEYPAD;

static uint8_t MapKeyToChar(uint8_t keyCode, int modifier)
{
	if (keyCode == USB_HID_KEYBOARD_KEYPAD_KEYBOARD_CAPS_LOCK || keyCode == USB_HID_KEYBOARD_KEYPAD_KEYBOARD_SCROLL_LOCK || keyCode == USB_HID_KEYBOARD_KEYPAD_KEYPAD_NUM_LOCK_AND_CLEAR)
		return 0;

	if (keyCode >= USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A && keyCode <= USB_HID_KEYBOARD_KEYPAD_KEYBOARD_NON_US_FORWARD_SLASH_AND_PIPE)
	{
		if ((modifier & KEYBOARD_MODIFIER_RIGHTALT) && Option.USBKeyboard == CONFIG_DE)
		{
			if (keyCode == 0x24)
				return 0x7B;
			else if (keyCode == 0x25)
				return 0x5B;
			else if (keyCode == 0x26)
				return 0x5D;
			else if (keyCode == 0x27)
				return 0x7D;
			else if (keyCode == 0x2D)
				return 0x5C;
			else if (keyCode == 0x14)
				return 0x40;
			else if (keyCode == 0x64)
				return 124;
			else if (keyCode == 0x30)
				return 126; // 48  ~
		}
		if ((modifier & KEYBOARD_MODIFIER_RIGHTALT) && Option.USBKeyboard == CONFIG_FR)
		{
			if (keyCode == 0x1F)
				return 126; // ~
			else if (keyCode == 0x20)
				return 35; // #
			else if (keyCode == 0x21)
				return 123; // {
			else if (keyCode == 0x22)
				return 91; // [
			else if (keyCode == 0x23)
				return 124; // |
			else if (keyCode == 0x24)
				return 96; // `
			else if (keyCode == 0x25)
				return 92; // '\'
			else if (keyCode == 0x26)
				return 94; // ^
			else if (keyCode == 0x27)
				return 64; // @
			else if (keyCode == 0x2D)
				return 93; // ]
			else if (keyCode == 0x2E)
				return 125; // }
		}
		if ((modifier & KEYBOARD_MODIFIER_RIGHTALT) && Option.USBKeyboard == CONFIG_ES)
		{
			if (keyCode == 0x35)
				return 92; // backslash
			else if (keyCode == 0x1E)
				return 124; // |
			else if (keyCode == 0x08)
				return 0; // €
			else if (keyCode == 0x1F)
				return 64; // @
			else if (keyCode == 0x20)
				return 35; // #
			else if (keyCode == 0x21)
				return 0; // ~
			else if (keyCode == 0x2F)
				return 91; // [
			else if (keyCode == 0x30)
				return 93; // ]
			else if (keyCode == 0x31)
				return 125; // }
			else if (keyCode == 0x34)
				return 123; // {
		}
		if ((modifier & KEYBOARD_MODIFIER_RIGHTALT) && Option.USBKeyboard == CONFIG_BE)
		{
			if (keyCode == 0x64)
				return 92; // backslash
			else if (keyCode == 0x20)
				return 35; // |
			else if (keyCode == 0x2F)
				return 91; // €
			else if (keyCode == 0x30)
				return 93; // @
			else if (keyCode == 0x31)
				return 96; // #
			else if (keyCode == 0x34)
				return 39; // ~
			else if (keyCode == 0x38)
				return 126; // [
		}
		if (keyCode >= USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A && keyCode <= USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z && ((modifier & KEYBOARD_MODIFIER_LEFTCTRL) || (modifier & KEYBOARD_MODIFIER_RIGHTCTRL))) // Ctrl Key pressed for normal alpha key
		{
			return (keylayout[keyCode << 1] - 96);
		}
		if (keyCode >= USB_HID_KEYBOARD_KEYPAD_KEYPAD_BACK_SLASH && keyCode <= USB_HID_KEYBOARD_KEYPAD_KEYPAD_PERIOD_AND_DELETE) // Key pressed on the numeric keypad
		{
			if (num_lock)
				return (keylayout[keyCode << 1]);
			else
				return (keylayout[(keyCode << 1) + 1]);
		}
		if (keyCode >= USB_HID_KEYBOARD_KEYPAD_KEYBOARD_A && keyCode <= USB_HID_KEYBOARD_KEYPAD_KEYBOARD_Z) // Alpha key pressed
		{
			int toggle = 1;
			if (caps_lock)
				toggle = !toggle;
			if ((modifier & KEYBOARD_MODIFIER_LEFTSHIFT) || (modifier & KEYBOARD_MODIFIER_RIGHTSHIFT))
				toggle = !toggle;
			if (toggle)
				return (keylayout[keyCode << 1]);
			else
				return (keylayout[(keyCode << 1) + 1]);
		}
		else
		{ // remaining keys
			if (!((modifier & KEYBOARD_MODIFIER_LEFTSHIFT) || (modifier & KEYBOARD_MODIFIER_RIGHTSHIFT)))
				return (keylayout[keyCode << 1]);
			else
				return (keylayout[(keyCode << 1) + 1]);
		}
	}
	return 0;
}
// The character a key gives: MapKeyToChar's, and Ctrl-\ (0x1C), which every keyboard must be able to type (it is
// Print Screen's other key, KEY_IS_PRTSCR). Ctrl was applied to the letters only; '\' is tested after the layout has
// made it, so it works whichever key gives '\' (AltGr on a German keyboard, the key by Z on a UK one). (The PicoMite's,
// 25 Oct 2026.)
uint8_t APP_MapKeyToUsage(uint8_t keyCode, int modifier)
{
	uint8_t c = MapKeyToChar(keyCode, modifier);
	if (c == '\\' && (modifier & (KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_RIGHTCTRL)))
		c = CTRLKEY('\\');
	return c;
}
static bool key_is_lf;	/* Ctrl-J: an LF as it stands, where Enter's code 10 becomes what sendCRLF asks for */
static bool held_is_lf; /* the key held down, for its repeats (USR_KEYBRD_Repeat) */
void USR_KEYBRD_ProcessData(uint8_t data)
{
	static uint8_t lastdata;
	static uint32_t lasttime;
	if (data == 0)
		return;
	if (data == lastdata && HAL_GetTick() - lasttime < 25)   /* the same key twice within 25 ms */
		return;
	lasttime = HAL_GetTick();
	lastdata = data;
	if (BreakKey && data == BreakKey)
	{										 // if the user wants to stop the program
		MMAbort = true;						 // set the flag for the interpreter to see
		ConsoleRxBufHead = ConsoleRxBufTail; // empty the buffer
		return;								 // and, as on the serial console, do not store it
	}
	if (PrtScrTake(data))
		return; // OPTION PRINTSCREEN ON: the running program's screenshot (Console.c), not a key
	if (data == '\n' && !key_is_lf)
	{
		if (sendCRLF == 3)
			USR_KEYBRD_ProcessData('\r');
		if (sendCRLF == 2)
			data = '\r';
	}
	if (data == keyselect && KeyInterrupt != NULL)
	{
		Keycomplete = 1;
		IntSignal();
		return;
	}
	ConsoleRxBuf[ConsoleRxBufHead] = data;							 // store the byte in the ring buffer
	ConsoleRxBufHead = (ConsoleRxBufHead + 1) % CONSOLE_RX_BUF_SIZE; // advance the head of the queue
	if (ConsoleRxBufHead == ConsoleRxBufTail)
	{																	 // if the buffer has overflowed
		ConsoleRxBufTail = (ConsoleRxBufTail + 1) % CONSOLE_RX_BUF_SIZE; // throw away the oldest char
	}
	if (OnKeyGOSUB != NULL)
		IntSignal(); // ON KEY: a key is waiting
}

uint8_t kbd_lock_leds(void)
{
	return (num_lock ? 1 : 0) | (caps_lock ? 2 : 0) | (scroll_lock ? 4 : 0);
}

void bt_keyboard_set_leds(uint8_t leds); /* Src/net/bt/picomite/BTKeyboard.c */
void bt_ckbd_set_leds(uint8_t leds);     /* Src/net/bt/picomite/BTClassicKeyboard.c */

/* Show the lock keys on the keyboard the key came from: a USB keyboard
   through its HID[] slot, unless OPTION USBKEYBOARD asked for no LEDs, and a
   Bluetooth one through its own output report (the PicoMite's). */
static void kbd_send_leds(uint8_t n)
{
	uint8_t leds = kbd_lock_leds();
	if (n == KBD_SOURCE_BT_LE)
	{
		bt_keyboard_set_leds(leds);
		return;
	}
	if (n == KBD_SOURCE_BT_CLASSIC)
	{
		bt_ckbd_set_leds(leds);
		return;
	}
	if (Option.noLED || n >= sizeof(HID) / sizeof(HID[0]))
		return;
	HID[n].sendlights = (uint8_t)((HID[n].sendlights & ~7u) | leds);
	tuh_hid_set_report(HID[n].Device_address, HID[n].Device_instance, 0, HID_REPORT_TYPE_OUTPUT, (void *)&HID[n].sendlights, 1);
}

/* the key held down, again (and first, from process_key) */
void USR_KEYBRD_Repeat(uint8_t data)
{
	key_is_lf = held_is_lf;
	USR_KEYBRD_ProcessData(data);
	key_is_lf = false;
}

static void process_key(int key, uint8_t n, int modifier)
{
	keytimer = 0;
	/* Caps/Num/Scroll lock toggle the local state (APP_MapKeyToUsage shifts
	   case by it) and are shown on the keyboard the key came from. */
	if (key == 0x39 || key == 0x53 || key == 0x47)
	{
		if (key == 0x39)
			caps_lock = !caps_lock;
		else if (key == 0x53)
			num_lock = !num_lock;
		else
			scroll_lock = !scroll_lock;
		kbd_send_leds(n);
	}
	else
	{ // normal key
		uint8_t c = APP_MapKeyToUsage(key, modifier);
		if (c != 0)
		{
			held_is_lf = c == '\n' && key != 0x28 && key != 0x58; /* (not Return or the keypad's Enter) */
			USR_KEYBRD_Repeat(c);
			repeattime = Option.RepeatStart;
		}
	}
}
static bool notbefore(int i, uint8_t *current_keys, uint8_t *prev_keys)
{
	uint8_t test = current_keys[i];
	for (int j = 0; j < 6; j++)
	{
		if (prev_keys[j] == test)
			return false;
	}
	return true;
}
void process_kbd_report(hid_keyboard_report_t const *report, uint8_t n)
{
	static uint8_t prev_keys[6] = {0}; // previous report to check key released
	static bool lasterror = false;
	int total = 0;
	//	static int lasttotal=0;
	uint8_t current_keys[6] = {0};
	int modifier = report->modifier;
	for (int i = 0; i < 6; i++)
	{
		if (report->keycode[i])
			total++;
		if (report->keycode[i] > 0 && report->keycode[i] < 4)
		{
			lasterror = true;
			return;
		}
		lasterror = false;
	}
	for (int i = 0; i < total; i++)
		current_keys[i] = report->keycode[total - i - 1]; // Get local copy of keys pressed
	// now work out if any new keys are pressed
	if (total)
	{ // Anything to do
		if (lasterror && total == 2)
		{
			uint8_t t = current_keys[0];
			current_keys[0] = current_keys[1];
			current_keys[1] = t;
		}
		for (int k = total - 1; k >= 0; k--)
		{ // loop through all the pressed keys in reverse order
			if (notbefore(k, current_keys, prev_keys))
				process_key(current_keys[k], n, modifier);
		}
		if (current_keys[0] != prev_keys[0])
		{
			keytimer = 0;
			if (current_keys[0])
				USBcode = current_keys[0];
		}
		//		if(((keytimer>Option.RepeatStart || current_keys[0]!=prev_keys[0]) && total>=lasttotal)){
		//			process_key(current_keys[0], n, modifier);
		//		}
	}
	else
		keytimer = 0;
	memcpy(prev_keys, current_keys, sizeof(prev_keys));
	for (int i = 0; i < 6; i++)
	{
		uint8_t c = APP_MapKeyToUsage(current_keys[i], modifier);
		if (c != 0)
			KeyDown[i] = c;
		else
			KeyDown[i] = 0;
	}
	//    lasttotal=total;
	KeyDown[6] = (modifier & KEYBOARD_MODIFIER_LEFTALT ? 1 : 0) |
				 (modifier & KEYBOARD_MODIFIER_LEFTCTRL ? 2 : 0) |
				 (modifier & KEYBOARD_MODIFIER_LEFTGUI ? 4 : 0) |
				 (modifier & KEYBOARD_MODIFIER_LEFTSHIFT ? 8 : 0) |
				 (modifier & KEYBOARD_MODIFIER_RIGHTALT ? 16 : 0) |
				 (modifier & KEYBOARD_MODIFIER_RIGHTCTRL ? 32 : 0) |
				 (modifier & KEYBOARD_MODIFIER_RIGHTGUI ? 64 : 0) |
				 (modifier & KEYBOARD_MODIFIER_RIGHTSHIFT ? 128 : 0);
}
