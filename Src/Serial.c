/***************************************************************************
CMM2 MMBasic
Serial.c

Handles the serial I/O  commands and functions in MMBasic..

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

------------------------------------------------------------------------------
  * In addition the software components from STMicroelectronics are provided
  * subject to the license as detailed below:
------------------------------------------------------------------------------
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2020 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                             www.st.com/SLA0044
  *
*******************************************************************************/


#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "tusb.h"
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart5;
extern UART_HandleTypeDef huart6;
extern volatile int ConsoleTxBufHead;
extern volatile int ConsoleTxBufTail;

// variables for com1
int com1 = 0;														// true if COM1 is enabled
int com1_buf_size;													// size of the buffer used to receive chars
int com1_baud = 0;													// determines the baud rate
char *com1_interrupt, *com1_TX_interrupt;												// pointer to the interrupt routine
int com1_ilevel;													// number nbr of chars in the buffer for an interrupt
// OPEN "COMn: baud, buf, int, =c" (the PicoMite's 7f55c45): the interrupt is due while a character c is in the receive
// buffer (comN_ichar = c, comN_icount = how many); comN_ichar is -1 for the usual trigger, a number of characters
// (comN_ilevel). The receive paths count c in and SerialGetchar() counts it out; a c thrown away when a buffer overflows
// is counted out too. COM1-COM3 count in their UART's interrupt (stm32h7xx_it.c), and SerialGetchar() reads with it
// masked. See SerialIntDue().
int com1_ichar = -1;
volatile int com1_icount;
int com1_TX_complete = false;
unsigned char *com1Rx_buf;											// pointer to the buffer for received characters
volatile int com1Rx_head, com1Rx_tail;								// head and tail of the ring buffer for com1
unsigned char *com1Tx_buf;											// pointer to the buffer for transmitted characters
volatile int com1Tx_head, com1Tx_tail;								// head and tail of the ring buffer for com1
volatile int com1complete=1;
uint16_t Rx1Buffer;
char com1_mode;                                                     // keeps track of the settings for com4
unsigned char com1_bit9 = 0;                                        // used to track the 9th bit
extern uint32_t ticks_per_microsecond;

// variables for com2
int com2 = 0;														// true if COM2 is enabled
int com2_buf_size;													// size of the buffer used to receive chars
int com2_baud = 0;													// determines the baud rate
char *com2_interrupt, *com2_TX_interrupt;												// pointer to the interrupt routine
int com2_ilevel;													// number nbr of chars in the buffer for an interrupt
int com2_ichar = -1;
volatile int com2_icount;
int com2_TX_complete = false;
unsigned char *com2Rx_buf;											// pointer to the buffer for received characters
volatile int com2Rx_head, com2Rx_tail;								// head and tail of the ring buffer for com2 Rx
unsigned char *com2Tx_buf;											// pointer to the buffer for transmitted characters
volatile int com2Tx_head, com2Tx_tail;								// head and tail of the ring buffer for com2 Tx
volatile int com2complete=1;
char com2_mode;                                                     // keeps track of the settings for com4
unsigned char com2_bit9 = 0;                                        // used to track the 9th bit

// variables for com3
int com3 = 0;														// true if COM2 is enabled
// the console's UART is running as the console (start_console to stop_console). OPTION CONSOLE in a program no longer
// stops and starts it, as it did (its input was lost, or arrived as rubbish, at every switch: Matthias, 21 Nov 2026):
// it only chooses where output goes, as on the PicoMite. A program that opens the console's own port takes the UART
// over then (ConsoleHandOver), and the console starts again at OPTION CONSOLE SERIAL or BOTH, or when the program ends
volatile int ConsoleUartUp = 0;
int com3_buf_size;													// size of the buffer used to receive chars
int com3_baud = 0;													// determines the baud rate
char *com3_interrupt, *com3_TX_interrupt;												// pointer to the interrupt routine
int com3_ilevel;													// number nbr of chars in the buffer for an interrupt
int com3_ichar = -1;
volatile int com3_icount;
int com3_TX_complete = false;
unsigned char *com3Rx_buf;											// pointer to the buffer for received characters
volatile int com3Rx_head, com3Rx_tail;								// head and tail of the ring buffer for com2 Rx
unsigned char *com3Tx_buf;											// pointer to the buffer for transmitted characters
volatile int com3Tx_head, com3Tx_tail;								// head and tail of the ring buffer for com2 Tx
volatile int com3complete=1;
char com3_mode;                                                     // keeps track of the settings for com4
unsigned char com3_bit9 = 0;                                        // used to track the 9th bit
extern volatile int ConsoleTxBufHead;
extern volatile int ConsoleTxBufTail;

uint16_t Rx2Buffer;
extern uint8_t RxBuffer, TxBuffer;

// USB serial devices, COM4-COM7: TinyUSB's CDC host, which drives the USB-UART bridges (FTDI, CP210x, CH34x,
// PL2303) through the same calls.  COMn is the interface TinyUSB numbers n-4, in the order they were plugged in.
// The callbacks run inside tuh_task(), in the main thread, as does everything else here, so the ring buffers need no
// interrupt masking.  A device unplugged while its port is open leaves the port open; plugged back in, it is set up
// again as OPEN set it up (CdcService).  As on the PicoMite, where they are COM3-COM6.
struct s_cdccom CdcCom[CDC_PORTS];

int ComReal(int n) { return n >= CDC_FIRST_COM - 1 && CDC_FIRST_COM > 1 && PicoFlavour() != PICO_NONE ? n + 1 : n; }   // (Serial.h)
int ComShown(int com) { return com >= CDC_FIRST_COM && CDC_FIRST_COM > 1 && PicoFlavour() != PICO_NONE ? com - 1 : com; }
void USBMessage(const char *m);                                     // printed once tuh_task() has returned (USBKeyboard.c)

// A port opened AS GPS: its bytes go from the ring buffer to the NMEA line assembler, as the UART interrupts put them
// (stm32h7xx_it.c), but only while no finished line waits for processgps() and none is being parsed.  A USB packet
// can hold more than one line, and the assembler keeps just one.  processgps() calls this again after each parse, as
// the PicoMite does for its Bluetooth GPS on COM7 (8c1dffc).
void CdcGpsFeed(void) {
	if(GPSchannel < CDC_FIRST_COM || GPSchannel > BT_COM) return;
	struct s_cdccom *p = GPSchannel == BT_COM ? &BtCom : &CdcCom[GPSchannel - CDC_FIRST_COM];   // (COM8: Bluetooth's)
	if(!p->open || p->Rx_buf == NULL) return;
	while(gpsready == NULL && !GPSbusy && p->Rx_head != p->Rx_tail) {
		char cc = p->Rx_buf[p->Rx_tail];
		if((unsigned char)cc == p->ichar) p->icount--;              // (a trigger character read)
		p->Rx_tail = (p->Rx_tail + 1) % p->buf_size;
		*gpsbuf = cc;
		gpsbuf++;
		gpscount++;
		if(cc == 10 || gpscount == 127) {
			*gpsbuf = 0;
			gpscount = 0;
			if(gpscurrent) { gpscurrent = 0; gpsbuf = gpsbuf1; gpsready = gpsbuf2; }
			else { gpscurrent = 1; gpsbuf = gpsbuf2; gpsready = gpsbuf1; }
			GPSlineTick = (unsigned int)mSecTimer;                  // (when the line was finished: processgps)
		}
	}
}

// The line coding and DTR/RTS that OPEN asked for.  The calls block (TinyUSB runs itself until the device answers);
// a request never sent (an ACM device that declares no line-state support) leaves its result XFER_RESULT_INVALID and
// is not an error, nor is a stalled DTR/RTS.  Returns what the device refused, or NULL, and *res how it refused it.
static const char *CdcLineSetup(int idx, xfer_result_t *res) {
	struct s_cdccom *p = &CdcCom[idx];
	cdc_line_coding_t coding = {p->baud, p->stop_bits, p->parity, p->data_bits};
	/* Each request is tried up to three times, 5 ms apart, when it fails or is not answered (9 Dec 2026): a u-blox 7
	   GPS answers nothing for about 2 ms in every 11.6 (the host core counts transaction errors), and a request that
	   fell there, with the stack's own retries, was refused: OPEN's "did not accept DTR/RTS" or "the baud rate",
	   3 times in about 25 on a G3. A STALL, the device's own answer, is not tried again. */
	for(int try = 0; try < 3; try++) {
		*res = XFER_RESULT_INVALID;
		if(!tuh_cdc_set_line_coding(idx, &coding, NULL, (uintptr_t)res) && *res == XFER_RESULT_INVALID)
			tuh_cdc_set_baudrate(idx, p->baud, NULL, (uintptr_t)res);
		if(*res != XFER_RESULT_FAILED && *res != XFER_RESULT_TIMEOUT) break;
		for(uint32_t t0 = tusb_time_millis_api(); tusb_time_millis_api() - t0 < 5; ) tuh_task();
	}
	if(*res != XFER_RESULT_INVALID && *res != XFER_RESULT_SUCCESS) return "the baud rate";
	for(int try = 0; try < 3; try++) {
		*res = XFER_RESULT_INVALID;
		tuh_cdc_set_control_line_state(idx, CDC_CONTROL_LINE_STATE_DTR | CDC_CONTROL_LINE_STATE_RTS, NULL, (uintptr_t)res);
		if(*res != XFER_RESULT_FAILED && *res != XFER_RESULT_TIMEOUT) break;
		for(uint32_t t0 = tusb_time_millis_api(); tusb_time_millis_api() - t0 < 5; ) tuh_task();
	}
	/* A STALL is the device saying it has no DTR or RTS, and the port opens without them (a Microbridge, the G1's
	   USB-serial PIC, stalls every SET_CONTROL_LINE_STATE: 8 Nov 2026). A failure or no answer is still refused. */
	if(*res != XFER_RESULT_INVALID && *res != XFER_RESULT_SUCCESS && *res != XFER_RESULT_STALLED) return "DTR/RTS";
	/* The device is read only while its port is open (Peter, 22 Oct 2026; CLOSE stops it), and armed only now, after the requests
	   above: an idle IN is disabled and re-armed on every NAK, and a SETUP sent while that goes on could be halted unsent, leaving
	   the control transfer waiting for ever (6 Nov 2026). What it held while closed comes in now, and is thrown away. */
	tuh_cdc_rx_enable(idx, true);
	for(uint32_t t0 = tusb_time_millis_api(); tusb_time_millis_api() - t0 < 5; ) tuh_task();   // the rest of it: a
	tuh_cdc_read_clear(idx);                                        // device can send what it held in several transfers
	return NULL;
}

static const char *CdcBridge(uint16_t vid) {
	switch(vid) {
		case 0x0403: return "FTDI";
		case 0x10C4: return "CP210x";
		case 0x1A86: return "CH34x";
		case 0x067B: return "PL2303";
		default:     return "CDC";
	}
}

void tuh_cdc_mount_cb(uint8_t idx) {
	if(idx >= CDC_PORTS) return;
	char m[80];
	uint16_t vid = 0, pid = 0;
	tuh_itf_info_t info;
	if(tuh_cdc_itf_get_info(idx, &info)) tuh_vid_pid_get(info.daddr, &vid, &pid);
	strcpy(m, "USB serial device (");
	strcat(m, CdcBridge(vid));
	strcat(m, ") Connected as COM");
	IntToStr(m + strlen(m), ComShown(idx + CDC_FIRST_COM), 10);
	strcat(m, "\r\n> ");
	USBMessage(m);
	if(CdcCom[idx].open) CdcCom[idx].setup = true;                  // plugged back in while open
}

void tuh_cdc_umount_cb(uint8_t idx) {
	if(idx >= CDC_PORTS) return;
	char m[48];
	strcpy(m, "USB serial device Disconnected from COM");
	IntToStr(m + strlen(m), ComShown(idx + CDC_FIRST_COM), 10);
	strcat(m, "\r\n> ");
	USBMessage(m);
}

void tuh_cdc_rx_cb(uint8_t idx) {
	uint8_t buf[64];
	uint32_t count;
	struct s_cdccom *p = idx < CDC_PORTS ? &CdcCom[idx] : NULL;
	if(p == NULL || !p->open || p->Rx_buf == NULL) {                // not open: take them anyway so the device is not held up
		while(tuh_cdc_read(idx, buf, sizeof(buf)) > 0);
		return;
	}
	int ichar = p->ichar;
	bool got = false, trig = false;
	while((count = tuh_cdc_read(idx, buf, sizeof(buf))) > 0) {
		got = true;
		for(uint32_t i = 0; i < count; i++) {
			p->Rx_buf[p->Rx_head] = buf[i];
			p->Rx_head = (p->Rx_head + 1) % p->buf_size;
			if(p->Rx_head == p->Rx_tail) {                         // full: throw away the oldest
				if(p->Rx_buf[p->Rx_tail] == ichar) p->icount--;     // (a trigger character thrown away)
				p->Rx_tail = (p->Rx_tail + 1) % p->buf_size;
			}
			if(buf[i] == ichar) { p->icount++; trig = true; }
		}
	}
	if(GPSchannel == idx + CDC_FIRST_COM) CdcGpsFeed();
	else if(ichar >= 0) { if(trig && p->interrupt != NULL) IntSignal(); }   // =c: when the trigger character has arrived
	else if(got && p->interrupt != NULL && SerialRxStatus(idx + CDC_FIRST_COM) >= p->ilevel) IntSignal();
}

void tuh_cdc_tx_complete_cb(uint8_t idx) {
	if(idx >= CDC_PORTS) return;
	struct s_cdccom *p = &CdcCom[idx];
	if(p->open && p->TX_interrupt != NULL && tuh_cdc_write_available(idx) == CFG_TUH_CDC_TX_BUFSIZE) {
		p->TX_complete = true;                                      // all of it sent
		IntSignal();
	}
}

// From CheckKeyboard(), after tuh_task(): set up a device plugged back in while its port was open, and take the
// next NMEA line of a port opened AS GPS
void CdcService(void) {
	for(int i = 0; i < CDC_PORTS; i++)
		if(CdcCom[i].setup) {
			CdcCom[i].setup = false;
			xfer_result_t res;
			if(CdcCom[i].open && tuh_cdc_mounted(i)) CdcLineSetup(i, &res);
		}
	CdcGpsFeed();
}

// The interrupt due from COM4-COM7, if any (check_interrupt)
char *CdcInterrupt(void) {
	for(int i = 0; i < CDC_PORTS; i++) {
		struct s_cdccom *p = &CdcCom[i];
		if(!p->open) continue;
		if(p->interrupt != NULL && SerialIntDue(i + CDC_FIRST_COM) && IntMay(p->interrupt)) return p->interrupt;
		if(p->TX_interrupt != NULL && p->TX_complete && IntMay(p->TX_interrupt)) {
			p->TX_complete = false;
			return p->TX_interrupt;
		}
	}
	if(BtCom.open && BtCom.interrupt != NULL && SerialIntDue(BT_COM) && IntMay(BtCom.interrupt)) return BtCom.interrupt;   // and COM8
	return NULL;
}

// COM8, the Bluetooth serial device: the PicoMite's COM7 (io/Serial.c), with the device's link, its connection again
// while the port is open, and the sending in Src/net/bt/picomite/BTSerial.c. RFCOMM, or a BLE serial service, has no
// baud rate, nor any of a UART's settings. Its state is a USB serial device's, of which it uses the receive buffer, its
// interrupt and open (BTMite_cmm2.h makes the PicoMite's com7 this open).
struct s_cdccom BtCom;
bool bt_serial_known(void);
void bt_serial_port_opened(void);
void bt_serial_port_closed(void);
bool bt_serial_putc(uint8_t c);
int bt_serial_tx_pending(void);
extern int BtStarted;
void BtPoll(void);

// Bytes from the Bluetooth serial device: BTSerial.c calls this in BTstack's context, inside the Bluetooth poll. They go
// to the receive buffer, the oldest thrown away when it is full, and on to the NMEA line assembler with the port
// opened AS GPS. A closed port drops them. (The PicoMite's SerialBTReceive.)
void SerialBTReceive(const uint8_t *data, int len) {
	if(!BtCom.open || BtCom.Rx_buf == NULL) return;
	bool trig = false;
	for(int i = 0; i < len; i++) {
		BtCom.Rx_buf[BtCom.Rx_head] = data[i];
		BtCom.Rx_head = (BtCom.Rx_head + 1) % BtCom.buf_size;
		if(BtCom.Rx_head == BtCom.Rx_tail) {
			if(BtCom.Rx_buf[BtCom.Rx_tail] == BtCom.ichar) BtCom.icount--;   // (a trigger character thrown away)
			BtCom.Rx_tail = (BtCom.Rx_tail + 1) % BtCom.buf_size;
		}
		if(data[i] == BtCom.ichar) { BtCom.icount++; trig = true; }
	}
	if(GPSchannel == BT_COM) CdcGpsFeed();
	else if(BtCom.ichar >= 0) { if(trig && BtCom.interrupt != NULL) IntSignal(); }   // =c: when the trigger character has arrived
	else if(BtCom.interrupt != NULL && SerialRxStatus(BT_COM) >= BtCom.ilevel) IntSignal();
}

// the console's UART at its baud rate, with its 16-byte receive FIFO: HAL_UART_DeInit clears CR1 (FIFOEN with it) and
// HAL_UART_Init does not set it again, so the console had a one-byte receive register, 22 us at 460800, and lost a byte
// whenever another interrupt held its handler off longer (the G2 under OPTION PICOMITE, 23 Oct 2026: every second
// character of a line just after a program). The handler still takes a byte an interrupt (RXFNE: Size 1 is below
// the threshold's two, so UART_Start_Receive_IT enables RXFNEIE, not only RXFTIE); sending is still by TC.
static void ConsoleUartStart(UART_HandleTypeDef *huart){
	HAL_UART_DeInit(huart);
	huart->Init.BaudRate = Option.Baudrate;
	HAL_UART_Init(huart);
	HAL_UARTEx_SetTxFifoThreshold(huart, UART_TXFIFO_THRESHOLD_1_8);
	HAL_UARTEx_SetRxFifoThreshold(huart, UART_RXFIFO_THRESHOLD_1_8);
	HAL_UARTEx_EnableFifoMode(huart);
	HAL_UART_Receive_IT(huart, &RxBuffer, 1);
}
void start_console(void){
	  ConsoleUartUp = 1;                                               // (first: the interrupt then takes what comes for the console)
	  if(Option.ConsolePort==3){
		  MX_USART1_UART_Init1();
		  ConsoleUartStart(&huart1);
	  } else if(Option.ConsolePort==1){
	      ExtCfg(COM1_RX_PIN, EXT_BOOT_RESERVED, 0);
	      ExtCfg(COM1_TX_PIN, EXT_BOOT_RESERVED, 0);
		  MX_USART2_UART_Init2();
		  ConsoleUartStart(&huart2);
	  } else if(Option.ConsolePort==2){
	      ExtCfg(COM2_RX_PIN, EXT_BOOT_RESERVED, 0);
	      ExtCfg(COM2_TX_PIN, EXT_BOOT_RESERVED, 0);
		  MX_UART4_Init4();
		  ConsoleUartStart(&huart4);
	  }
}
void stop_console(void){
	  if(Option.ConsolePort==3){
			while(ConsoleTxBufTail != ConsoleTxBufHead);
			MM_Delay(2);
			HAL_UART_DeInit(&huart1);
	  } else if(Option.ConsolePort==1){
			while(ConsoleTxBufTail != ConsoleTxBufHead);
			MM_Delay(2);
			HAL_UART_DeInit(&huart2);
		    ExtCfg(COM1_RX_PIN, EXT_NOT_CONFIG, 0);
		    ExtCfg(COM1_TX_PIN, EXT_NOT_CONFIG, 0);
	  } else if(Option.ConsolePort==2){
			while(ConsoleTxBufTail != ConsoleTxBufHead);
			MM_Delay(2);
			HAL_UART_DeInit(&huart4);
		    ExtCfg(COM2_RX_PIN, EXT_NOT_CONFIG, 0);
		    ExtCfg(COM2_TX_PIN, EXT_NOT_CONFIG, 0);
	  }
	  ConsoleUartUp = 0;
}
// the console's port (OPTION CONSOLE PORT n: COM n) opened by a program: only while the console sends nothing to it
// (OPTION CONSOLE SCREEN or NONE), and its UART is then stopped and handed over (COM1's and COM2's pins freed)
static void ConsoleHandOver(int n) {
    if(Option.ConsolePort != n) return;
    if(OptionConsole & 1) error("Serial Console must be disabled");
    if(ConsoleUartUp) stop_console();
}
// the console's port open as a program's COM port
int ConsolePortOpen(void) {
    return Option.ConsolePort == 3 ? com3 : Option.ConsolePort == 1 ? com1 : com2;
}
int get_baudrate(int comport, int timeout){
    float rates[14]={110,300,600,1200,2400,4800,9600,14400,19200,38400,57600,115200,230400, 460800};
    int *t=GetTempMemory(1024),i,j,k,m;
    float a, b,c;
    int pin=0;
    switch(comport){
        case 1:
            if(com1) error("Already open");
            pin=COM1_RX_PIN;
            break;
        case 2:
            if(com2) error("Already open");
            pin=COM2_RX_PIN;
            break;
    }
    WriteCoreTimer(0); j=0;t[j]=0;
    k=PinRead(pin);
    while((ReadCoreTimer() < ticks_per_microsecond * timeout * 1000000) && (j<256)){
    	routinechecks(1);
        m=PinRead(pin);
        if(m!=k){
            t[j]=ReadCoreTimer()*10/ticks_per_microsecond;
            j++;
            k=m;
        }
    }
    if(j>=2){
        c=10000000;
        k=0;
        m=10000000;
        for(i=2;i<j;i++){ //the first pulse may be spurious so ignore
            if(t[i]-t[i-1]<m)m=t[i]-t[i-1];
        }
        a=10000000.0/(float)m;
        for(i=0;i<14;i++){
            b=a/rates[i];
            if(b<1)b=rates[i]/a;
            if(b<c){c=b;k=i;}
        }
        a=rates[k];
    } else a=0;
    return a;
}
void fun_baudrate(void){
    getargs(&ep, 3,",");
    int i= getint(argv[0] ,1 ,2), timeout;                     // (COM3's receive pin is not on a connector)
    if(argc==3)timeout=getint(argv[2],1,10);
    else timeout=1;
    iret = get_baudrate(i,timeout);
    targ = T_INT;
}
/***************************************************************************************************
Initialise the serial function including the timer and interrupts.
****************************************************************************************************/

void setupuart(UART_HandleTypeDef * huartx, USART_TypeDef  * USART_ID, int de, int inv,int s2,int parity, int b7, int baud){
	  huartx->Instance = USART_ID;
	  huartx->Init.BaudRate = baud;
	  huartx->Init.StopBits = (s2 ? UART_STOPBITS_2 :UART_STOPBITS_1);
	  if(parity){
		  huartx->Init.WordLength = (b7 ? UART_WORDLENGTH_8B :UART_WORDLENGTH_9B);
		  parity--;
		  huartx->Init.Parity = (parity ? UART_PARITY_ODD : UART_PARITY_EVEN ) ;
	  } else {
		  huartx->Init.WordLength = (b7 ? UART_WORDLENGTH_7B :UART_WORDLENGTH_8B);
		  huartx->Init.Parity = UART_PARITY_NONE;
	  }
	  huartx->Init.Mode = UART_MODE_TX_RX;
	  huartx->Init.HwFlowCtl = UART_HWCONTROL_NONE;
	  huartx->Init.OverSampling = UART_OVERSAMPLING_8;
	  huartx->Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
	  huartx->Init.ClockPrescaler = UART_PRESCALER_DIV2;
	  if(inv){
		  huartx->AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_TXINVERT_INIT|UART_ADVFEATURE_RXINVERT_INIT;
		  huartx->AdvancedInit.TxPinLevelInvert = UART_ADVFEATURE_TXINV_ENABLE;
		  huartx->AdvancedInit.RxPinLevelInvert = UART_ADVFEATURE_RXINV_ENABLE;
	  } else huartx->AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_RXINVERT_INIT;
	  if(USART_ID == USART2 && de==1){
		  if (HAL_RS485Ex_Init(&huart2, UART_DE_POLARITY_HIGH, 0b11111, 0b11111) != HAL_OK)
	  	  	  {
	  		  	error("UART");
	  	  	  }
	  } else if(USART_ID == USART2 && de==2){
		  if (HAL_RS485Ex_Init(&huart2, UART_DE_POLARITY_LOW, 0b11111, 0b11111) != HAL_OK)
	  	  	  {
	  		  	error("UART");
	  	  	  }
	  } else {
		  if (HAL_UART_Init(huartx) != HAL_OK)
	  	  	  {
	  		  	error("UART");
	  	  	  }
	  }
	  if (HAL_UARTEx_SetTxFifoThreshold(huartx, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
	  {
	    SystemError=1;Error_Handler();
	  }
	  if (HAL_UARTEx_SetRxFifoThreshold(huartx, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
	  {
	    SystemError=1;Error_Handler();
	  }
	  if (HAL_UARTEx_EnableFifoMode(huartx) != HAL_OK)
	  {
	    SystemError=1;Error_Handler();
	  }
}
/***************************************************************************************************
Initialise the serial function including the timer and interrupts.
****************************************************************************************************/
void OPTSIZE SerialOpen(char *spec) {
	int baud, i, inv, oc, s2, de, parity, b7, bufsize, ilevel = 1;
	int ichar = -1;                                                 // the interrupt's trigger: -1 ilevel characters, else the character with this value (=n)
	char *interrupt, *TXinterrupt;
	GPIO_InitTypeDef GPIO_InitStruct;

	getargs(&spec, 21, ":,");										// this is a macro and must be the first executable stmt
	if(argc != 2 && (argc & 0x01) == 0) error("COM specification");

    b7 = de = parity = inv = oc = s2 = false;
    for(i = 0; i < 6; i++) {
    	if(str_equal(argv[argc - 1], "OC")) { oc = true; argc -= 2; }	// get the open collector option
    	if(str_equal(argv[argc - 1], "DEP")) { de = 1; argc -= 2; }	// get the data enable option
    	if(str_equal(argv[argc - 1], "DEN")) {
    		if(de)error("DE Can't both be negative and positive");
    		de = 2;
    		argc -= 2;
    	}	// get the data enable option
    	if(str_equal(argv[argc - 1], "EVEN")) {
    		if(parity)error("Syntax");
    		else {parity = 1; argc -= 2; }	// set even parity
    	}
    	if(str_equal(argv[argc - 1], "ODD")) {
    		if(parity)error("Syntax");
    		else {parity = 2; argc -= 2; }	// set even parity
    	}
    	if(str_equal(argv[argc - 1], "S2")) { s2 = true; argc -= 2; }	// get the two stop bit option
    	if(str_equal(argv[argc - 1], "7BIT")) { b7 = true; argc -= 2; }	// set the 7 bit byte option
    	if(str_equal(argv[argc - 1], "INV")) { inv = true; argc -= 2; }	// get the invert option
    }

	if(argc < 1 || argc > 13) error("COM specification");

	if(argc >= 3 && *argv[2]) {
		baud = getinteger(argv[2]);									// get the baud rate as a number
		if(baud<1200)error("1200 baud is minimum supported");
	} else
		baud = COM_DEFAULT_BAUD_RATE;

	if(argc >= 5 && *argv[4])
		bufsize = getinteger(argv[4]);								// get the buffer size as a number
	else
		bufsize = COM_DEFAULT_BUF_SIZE;

	if(argc >= 7) {
    	IntSignal();
    	argv[6]=strupr(argv[6]);
		interrupt = GetIntAddress(argv[6]);							// get the interrupt location
	} else
		interrupt = NULL;

	if(argc >= 9) {
		if(*argv[8] == '=')
			ichar = getint(argv[8] + 1, 1, 255);                    // =n: when the character with ASCII value n arrives
		else {
			ilevel = getinteger(argv[8]);                           // get the buffer level for interrupt as a number
			if(ilevel < 1 || ilevel > bufsize) error("COM specification");
		}
	} else
		ilevel = 1;

	if(argc >= 11) {
    	IntSignal();
    	argv[6]=strupr(argv[10]);
		TXinterrupt = GetIntAddress(argv[10]);							// get the interrupt location
	} else
		TXinterrupt = NULL;


	if(spec[3] == '1') {
	///////////////////////////////// this is COM1 ////////////////////////////////////

		if(com1) error("Already open");
		ConsoleHandOver(1);                                          // (before the pins are checked: the console's)
        CheckPin(COM1_RX_PIN, CP_CHECKALL);
        CheckPin(COM1_TX_PIN, CP_CHECKALL);

 		com1_buf_size = bufsize;									// extracted from the comspec above
		com1_interrupt = interrupt;
		com1_ilevel	= ilevel;
		com1_ichar = ichar;
		com1_TX_interrupt = TXinterrupt;
		com1_TX_complete = false;

		// setup for receive
		com1Rx_buf = GetMemory(com1_buf_size);						// setup the buffer
		com1Rx_head = com1Rx_tail = 0;
		com1_icount = 0;
		ExtCfg(COM1_RX_PIN, EXT_COM_RESERVED, 0);                   // reserve the pin for com use


		// setup for transmit
		com1Tx_buf = GetMemory(TX_BUFFER_SIZE);						// setup the buffer
		com1Tx_head = com1Tx_tail = 0;
		ExtCfg(COM1_TX_PIN, EXT_COM_RESERVED, 0);
		com1_bit9 = com1_mode = 0;
        if(parity)  com1_mode |= COM1_9B;
        if(de) {
            CheckPin(COM1_EN_PIN, CP_CHECKALL);
            ExtCfg(COM1_EN_PIN, EXT_COM_RESERVED, 0);               // reserve the pin for com use
            com1_mode |= COM1_DE;
       }

        setupuart(&huart2, USART2, de, inv, s2, parity, b7, baud);
        if(oc){
        	GPIO_InitStruct.Pin = COM1_TX_Pin;
        	GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
        	GPIO_InitStruct.Pull = GPIO_NOPULL;
        	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        	GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
        	HAL_GPIO_Init(COM1_TX_GPIO_Port, &GPIO_InitStruct);
        }
        if(Option.SerialPullup){
        	GPIO_InitStruct.Pin = COM1_RX_Pin;
        	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        	GPIO_InitStruct.Pull = GPIO_PULLUP;
        	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        	GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
        	HAL_GPIO_Init(COM1_RX_GPIO_Port, &GPIO_InitStruct);
        }
        if(de){
        	GPIO_InitStruct.Pin = COM1_DE_Pin;
        	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
        	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        	GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
        	HAL_GPIO_Init(COM1_DE_GPIO_Port, &GPIO_InitStruct);
        }
        HAL_NVIC_SetPriority(USART2_IRQn, IRQ_PRI(0), 0);
        HAL_NVIC_EnableIRQ(USART2_IRQn);
        huart2.Instance->CR1 |= USART_CR1_RXNEIE;
        com1 = true;
	}
	else if (spec[3] == '2') {
	///////////////////////////////// this is COM2 ////////////////////////////////////

		if(com2) error("Already open");
		ConsoleHandOver(2);                                          // (before the pins are checked: the console's)
        CheckPin(COM2_RX_PIN, CP_CHECKALL);
        CheckPin(COM2_TX_PIN, CP_CHECKALL);

 		com2_buf_size = bufsize;									// extracted from the comspec above
		com2_interrupt = interrupt;
		com2_ilevel	= ilevel;
		com2_ichar = ichar;
		com2_TX_interrupt = TXinterrupt;
		com2_TX_complete = false;

		// setup for receive
		com2Rx_buf = GetMemory(com2_buf_size);						// setup the buffer
		com2Rx_head = com2Rx_tail = 0;
		com2_icount = 0;
		ExtCfg(COM2_RX_PIN, EXT_COM_RESERVED, 0);                   // reserve the pin for com use


		// setup for transmit
		com2Tx_buf = GetMemory(TX_BUFFER_SIZE);						// setup the buffer
		com2Tx_head = com2Tx_tail = 0;
		ExtCfg(COM2_TX_PIN, EXT_COM_RESERVED, 0);                   // reserve the pin for com use
		com2_bit9 = com2_mode = 0;
        if(de) {
        	error("Not available on COM2");
        }
        setupuart(&huart4, UART4, de, inv, s2, parity, b7, baud);
        if(oc){
        	GPIO_InitStruct.Pin = COM2_TX_Pin;
        	GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
        	GPIO_InitStruct.Pull = GPIO_NOPULL;
        	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        	GPIO_InitStruct.Alternate = GPIO_AF8_UART4;
        	HAL_GPIO_Init(COM2_TX_GPIO_Port, &GPIO_InitStruct);
        }
        if(Option.SerialPullup){
        	GPIO_InitStruct.Pin = COM2_RX_Pin;
        	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        	GPIO_InitStruct.Pull = GPIO_PULLUP;
        	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        	GPIO_InitStruct.Alternate = GPIO_AF8_UART4;
        	HAL_GPIO_Init(COM2_RX_GPIO_Port, &GPIO_InitStruct);
        }
        HAL_NVIC_SetPriority(UART4_IRQn, IRQ_PRI(0), 0);
        HAL_NVIC_EnableIRQ(UART4_IRQn);
        huart4.Instance->CR1 |= USART_CR1_RXNEIE;
        com2 = true;
	}
	else if (spec[3] == '3') {
///////////////////////////////// this is COM3 ////////////////////////////////////

	if(com3) error("Already open");
	ConsoleHandOver(3);                                              // (OPTION CONSOLE SCREEN in the program frees it: the saved
	                                                                 // option was tested too, so only OPTION CONSOLE SAVE did)
	com3_buf_size = bufsize;									// extracted from the comspec above
	com3_interrupt = interrupt;
	com3_ilevel	= ilevel;
	com3_ichar = ichar;
	com3_TX_interrupt = TXinterrupt;
	com3_TX_complete = false;

	// setup for receive
	com3Rx_buf = GetMemory(com3_buf_size);						// setup the buffer
	com3Rx_head = com3Rx_tail = 0;
	com3_icount = 0;


	// setup for transmit
	com3Tx_buf = GetMemory(TX_BUFFER_SIZE);						// setup the buffer
	com3Tx_head = com3Tx_tail = 0;
	com3_bit9 = com3_mode = 0;
    if(de) {
    	error("Not available on COM3");
    }
    setupuart(&huart1, USART1, de, inv, s2, parity, b7, baud);
    if(oc){
        GPIO_InitStruct.Pin = GPIO_PIN_9;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    }
    if(Option.SerialPullup){
        GPIO_InitStruct.Pin = GPIO_PIN_10;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
        GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    }
    HAL_NVIC_SetPriority(USART1_IRQn, IRQ_PRI(0), 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
    huart1.Instance->CR1 |= USART_CR1_RXNEIE;
    com3 = true;
	} else if (spec[3] >= '0' + CDC_FIRST_COM && spec[3] < '0' + CDC_FIRST_COM + CDC_PORTS) {
	///////////////////////////////// this is COM4-COM7, a USB serial device ////////////////////////////////////
		int comnbr = spec[3] - '0', idx = comnbr - CDC_FIRST_COM;
		struct s_cdccom *p = &CdcCom[idx];
		char m[64];
		if(p->open) error("Already open");
		if(oc || de || inv) error("Not available on COM%", ComShown(comnbr));
		if(!tuh_cdc_mounted(idx)) error("No USB serial device for COM%", ComShown(comnbr));
		p->buf_size = bufsize;
		p->interrupt = interrupt;
		p->ilevel = ilevel;
		p->ichar = ichar;
		p->TX_interrupt = TXinterrupt;
		p->TX_complete = false;
		p->Rx_buf = GetMemory(bufsize);
		p->icount = 0;
		p->Rx_head = p->Rx_tail = 0;
		p->baud = baud;
		p->stop_bits = s2 ? CDC_LINE_CODING_STOP_BITS_2 : CDC_LINE_CODING_STOP_BITS_1;
		p->parity = parity == 1 ? CDC_LINE_CODING_PARITY_EVEN : parity == 2 ? CDC_LINE_CODING_PARITY_ODD : CDC_LINE_CODING_PARITY_NONE;
		p->data_bits = b7 ? 7 : 8;
		p->setup = false;
		p->open = true;                                             // (CdcLineSetup arms the device's IN)
		xfer_result_t res;
		const char *refused = CdcLineSetup(idx, &res);
		p->Rx_head = p->Rx_tail = 0;                                // nothing from before it was opened
		p->icount = 0;
		if(refused) {                                               // undone without asking the device anything more
			p->open = false;
			tuh_cdc_rx_enable(idx, false);
			p->interrupt = p->TX_interrupt = NULL;
			FreeMemorySafe((void *)&p->Rx_buf);
			strcpy(m, "COM");
			IntToStr(m + strlen(m), ComShown(comnbr), 10);
			strcat(m, ": the USB device did not accept ");
			strcat(m, refused);
			strcat(m, res == XFER_RESULT_STALLED ? " (it stalled)" : res == XFER_RESULT_TIMEOUT ? " (no answer)" : " (it failed)");
			error(m);
		}
	} else if (spec[3] == '0' + BT_COM) {
	///////////////////////////////// this is COM8, the Bluetooth serial device ////////////////////////////////////
		// The baud rate is taken and ignored. A remembered device that is not connected is connected again while the
		// port is open (the PicoMite's COM7: BTSerial.c).
		if(BtCom.open) error("Already open");
		if(oc || de || inv || TXinterrupt != NULL) error("Not available on COM%", ComShown(BT_COM));
		if(!BtStarted) error(RadioBtOn() ? "Bluetooth not available" : "Bluetooth is off (OPTION RADIO)");   // (on, but no module; off,
		                                                                                                    // and no USB dongle)
		if(!bt_serial_known()) error("No Bluetooth serial device for COM% - use BLUETOOTH CONNECT", ComShown(BT_COM));
		BtCom.buf_size = bufsize;
		BtCom.interrupt = interrupt;
		BtCom.ilevel = ilevel;
		BtCom.ichar = ichar;
		BtCom.TX_interrupt = NULL;
		BtCom.Rx_buf = GetMemory(bufsize);
		BtCom.Rx_head = BtCom.Rx_tail = 0;
		BtCom.icount = 0;
		BtCom.open = true;
		bt_serial_port_opened();
	} else error("Invalid COM port");
}




/***************************************************************************************************
Close a serial port.
****************************************************************************************************/
void SerialClose(int comnbr) {

	if(comnbr == 1 && com1) {
		HAL_UART_DeInit(&huart2);
		if(com1_mode & COM1_DE) {
			ExtCfg(COM1_EN_PIN, EXT_NOT_CONFIG, 0);
		}
		com1 = false;
		com1_interrupt = NULL;
        PinSetBit(COM1_RX_PIN, CNPUCLR);                            // clear the pullup or pulldown on Rx
        PinSetBit(COM1_RX_PIN, CNPDCLR);
		ExtCfg(COM1_RX_PIN, EXT_NOT_CONFIG, 0);
		ExtCfg(COM1_TX_PIN, EXT_NOT_CONFIG, 0);
		FreeMemorySafe((void *)&com1Rx_buf);
		FreeMemorySafe((void *)&com1Tx_buf);
	}

	else if(comnbr == 2 && com2) {
		HAL_UART_DeInit(&huart4);
		com2 = false;
		com2_interrupt = NULL;
        PinSetBit(COM2_RX_PIN, CNPUCLR);                            // clear the pullup or pulldown on Rx
        PinSetBit(COM2_RX_PIN, CNPDCLR);
		ExtCfg(COM2_RX_PIN, EXT_NOT_CONFIG, 0);
		ExtCfg(COM2_TX_PIN, EXT_NOT_CONFIG, 0);
		FreeMemorySafe((void *)&com2Rx_buf);
		FreeMemorySafe((void *)&com2Tx_buf);
	}

	else if(comnbr == 3 && com3) {
		HAL_UART_DeInit(&huart1);
		com3 = false;
		com3_interrupt = NULL;
		FreeMemorySafe((void *)&com3Rx_buf);
		FreeMemorySafe((void *)&com3Tx_buf);
	}

	else if(comnbr >= CDC_FIRST_COM && comnbr < CDC_FIRST_COM + CDC_PORTS && CdcCom[comnbr - CDC_FIRST_COM].open) {
		int idx = comnbr - CDC_FIRST_COM;
		struct s_cdccom *p = &CdcCom[idx];
		p->open = false;
		p->interrupt = p->TX_interrupt = NULL;
		p->setup = false;
		if(tuh_cdc_mounted(idx)) {
			tuh_cdc_rx_enable(idx, false);                          // the device's IN stopped: not read while closed
			for(uint32_t t0 = tusb_time_millis_api(); tusb_time_millis_api() - t0 < 5; ) tuh_task();   // and settled, as in CdcLineSetup,
			tuh_cdc_set_control_line_state(idx, 0, NULL, 0);        // before DTR and RTS go down
		}
		FreeMemorySafe((void *)&p->Rx_buf);
	}

	else if(comnbr == BT_COM && BtCom.open) {
		bt_serial_port_closed();                                    // (a link that is up stays up: BTSerial.c)
		BtCom.open = false;
		BtCom.interrupt = NULL;
		FreeMemorySafe((void *)&BtCom.Rx_buf);
	}
}



/***************************************************************************************************
Add a character to the serial output buffer.
****************************************************************************************************/
unsigned char SerialPutchar(int comnbr, unsigned char c) {
	/* the interrupt on after every byte, as in SerialConsolePutC: asking first if the transmitter was idle could strand this byte, and report all sent with it still here */
	if(comnbr == 1) {
		while(com1Tx_tail == ((com1Tx_head + 1) % TX_BUFFER_SIZE)); //wait if buffer full
		com1Tx_buf[com1Tx_head] = c;							// add the char
		com1Tx_head = (com1Tx_head + 1) % TX_BUFFER_SIZE;		   // advance the head of the queue
		huart2.Instance->CR1 |= USART_CR1_TCIE;
	}
	else if(comnbr == 2) {
		while(com2Tx_tail == ((com2Tx_head + 1) % TX_BUFFER_SIZE)); //wait if buffer full
		com2Tx_buf[com2Tx_head] = c;							// add the char
		com2Tx_head = (com2Tx_head + 1) % TX_BUFFER_SIZE;		   // advance the head of the queue
		huart4.Instance->CR1 |= USART_CR1_TCIE;
	}
	else if(comnbr == 3) {
		while(com3Tx_tail == ((com3Tx_head + 1) % TX_BUFFER_SIZE)); //wait if buffer full
		com3Tx_buf[com3Tx_head] = c;							// add the char
		com3Tx_head = (com3Tx_head + 1) % TX_BUFFER_SIZE;		   // advance the head of the queue
		huart1.Instance->CR1 |= USART_CR1_TCIE;
	}
	else if(comnbr >= CDC_FIRST_COM && comnbr < CDC_FIRST_COM + CDC_PORTS) {
		int idx = comnbr - CDC_FIRST_COM;                           // written as it comes, a byte lost while unplugged
		while(tuh_cdc_mounted(idx) && tuh_cdc_write_available(idx) == 0) {
			tuh_task();                                             // the device takes what was written
			CheckAbort();
		}
		if(tuh_cdc_mounted(idx)) {
			tuh_cdc_write(idx, &c, 1);
			tuh_cdc_write_flush(idx);
		}
	}
	else if(comnbr == BT_COM) {
		while(!bt_serial_putc(c)) {                                 // buffered in BTSerial.c, sent when Bluetooth can:
			BtPoll();                                               // a full buffer waits, Bluetooth kept running
			if(MMAbort) CheckAbort();                               // (Ctrl-C ends it, as for any other wait)
		}
	}
	return c;
}



/***************************************************************************************************
Write to a USB serial device for a loadable program (the com_write service). As SerialPutchar does, but a whole buffer,
and a Ctrl-C ends the wait for a device that has stopped reading: CheckAbort does nothing while a program runs. Returns the
bytes taken, which are short if it was unplugged or Ctrl-C was pressed.
****************************************************************************************************/
int SerialCdcWrite(int comnbr, const unsigned char *buf, int n) {
	int idx = comnbr - CDC_FIRST_COM, done = 0;
	while(done < n && tuh_cdc_mounted(idx)) {
		done += tuh_cdc_write(idx, buf + done, n - done);
		tuh_cdc_write_flush(idx);
		if(done < n) {
			tuh_task();                                             // the device takes what was written
			if(MMAbort) break;
		}
	}
	return done;
}

// Is the device of COM4-COM7 there? (An open port stays open while it is away, and tuh_cdc_mount_cb asks for it to be set up again.)
int SerialCdcConnected(int comnbr) {
	return tuh_cdc_mounted(comnbr - CDC_FIRST_COM);
}

/***************************************************************************************************
Get the status the serial receive buffer.
Returns the number of characters waiting in the buffer
****************************************************************************************************/
int SerialRxStatus(int comnbr) {
	int i = 0;
	if(comnbr == 1) {
	    huart2.Instance->CR1 &= ~USART_CR1_RXNEIE;
		i = com1Rx_head - com1Rx_tail;
	    huart2.Instance->CR1 |= USART_CR1_RXNEIE;
		if(i < 0) i += com1_buf_size;
	}
	else if(comnbr == 2) {
	    huart4.Instance->CR1 &= ~USART_CR1_RXNEIE;
		i = com2Rx_head - com2Rx_tail;
	    huart4.Instance->CR1 |= USART_CR1_RXNEIE;
		if(i < 0) i += com2_buf_size;
	}
	else if(comnbr == 3) {
	    huart1.Instance->CR1 &= ~USART_CR1_RXNEIE;
		i = com3Rx_head - com3Rx_tail;
	    huart1.Instance->CR1 |= USART_CR1_RXNEIE;
		if(i < 0) i += com3_buf_size;
	}
	else if(comnbr >= CDC_FIRST_COM && comnbr < CDC_FIRST_COM + CDC_PORTS) {
		struct s_cdccom *p = &CdcCom[comnbr - CDC_FIRST_COM];
		if(p->open && p->Rx_buf != NULL) {
			i = p->Rx_head - p->Rx_tail;
			if(i < 0) i += p->buf_size;
		}
	}
	else if(comnbr == BT_COM && BtCom.open && BtCom.Rx_buf != NULL) {
		i = BtCom.Rx_head - BtCom.Rx_tail;
		if(i < 0) i += BtCom.buf_size;
	}

	return i;
}


/***************************************************************************************************
Get the status the serial transmit buffer.
Returns the number of characters waiting in the buffer
****************************************************************************************************/
int SerialTxStatus(int comnbr) {
	int i = 0;
	if(comnbr == 0) {
		i = ConsoleTxBufHead - ConsoleTxBufTail;
		if(i < 0) i += CONSOLE_TX_BUF_SIZE;
	}
	if(comnbr == 1) {
		i = com1Tx_head - com1Tx_tail;
		if(i < 0) i += TX_BUFFER_SIZE;
	}
	else if(comnbr == 2) {
		i = com2Tx_head - com2Tx_tail;
		if(i < 0) i += TX_BUFFER_SIZE;
	}
	else if(comnbr == 3) {
		i = com3Tx_head - com3Tx_tail;
		if(i < 0) i += TX_BUFFER_SIZE;
	}
	else if(comnbr >= CDC_FIRST_COM && comnbr < CDC_FIRST_COM + CDC_PORTS) {
		int idx = comnbr - CDC_FIRST_COM;
		if(tuh_cdc_mounted(idx)) i = CFG_TUH_CDC_TX_BUFSIZE - tuh_cdc_write_available(idx);   // (TX_BUFFER_SIZE, tusb_config.h)
	}
	else if(comnbr == BT_COM) {
		BtPoll();                                                   // CLOSE waits for this to reach 0: Bluetooth kept sending
		i = bt_serial_tx_pending();
	}
	return i;
}



/***************************************************************************************************
Get a character from the serial receive buffer.
Note that this is returned as an integer and -1 means that there are no characters available
****************************************************************************************************/
int SerialGetchar(int comnbr) {
	int c;
    c = -1;                                                         // -1 is no data
	if(comnbr == 1) {
	    huart2.Instance->CR1 &= ~USART_CR1_RXNEIE;
		if(com1Rx_head != com1Rx_tail) {                            // if the queue has something in it
			c = com1Rx_buf[com1Rx_tail];                            // get the char
 			com1Rx_tail = (com1Rx_tail + 1) % com1_buf_size;        // and remove from the buffer
 			if(c == com1_ichar) com1_icount--;                      // (a trigger character read)
		}
	    huart2.Instance->CR1 |= USART_CR1_RXNEIE;
	}
	else if(comnbr == 2) {

	    huart4.Instance->CR1 &= ~USART_CR1_RXNEIE;
		if(com2Rx_head != com2Rx_tail) {                            // if the queue has something in it
			c = com2Rx_buf[com2Rx_tail];                            // get the char
 			com2Rx_tail = (com2Rx_tail + 1) % com2_buf_size;        // and remove from the buffer
 			if(c == com2_ichar) com2_icount--;                      // (a trigger character read)
		}
	    huart4.Instance->CR1 |= USART_CR1_RXNEIE;
	}
	else if(comnbr == 3) {

	    huart1.Instance->CR1 &= ~USART_CR1_RXNEIE;
		if(com3Rx_head != com3Rx_tail) {                            // if the queue has something in it
			c = com3Rx_buf[com3Rx_tail];                            // get the char
 			com3Rx_tail = (com3Rx_tail + 1) % com3_buf_size;        // and remove from the buffer
 			if(c == com3_ichar) com3_icount--;                      // (a trigger character read)
		}
	    huart1.Instance->CR1 |= USART_CR1_RXNEIE;
	}
	else if(comnbr >= CDC_FIRST_COM && comnbr < CDC_FIRST_COM + CDC_PORTS) {
		struct s_cdccom *p = &CdcCom[comnbr - CDC_FIRST_COM];
		if(p->open && p->Rx_buf != NULL && p->Rx_head != p->Rx_tail) {
			c = p->Rx_buf[p->Rx_tail];
			if(c == p->ichar) p->icount--;
			p->Rx_tail = (p->Rx_tail + 1) % p->buf_size;
		}
	}
	else if(comnbr == BT_COM && BtCom.open && BtCom.Rx_buf != NULL && BtCom.Rx_head != BtCom.Rx_tail) {
		c = BtCom.Rx_buf[BtCom.Rx_tail];
		if(c == BtCom.ichar) BtCom.icount--;
		BtCom.Rx_tail = (BtCom.Rx_tail + 1) % BtCom.buf_size;
	}
	return c;
}

/***************************************************************************************************
Is the COM interrupt of an open port with an interrupt routine due? (the PicoMite's SerialIntDue, 7f55c45, with COM3
and COM8.) check_interrupt asks after each signal, and again after IRETURN, so it runs again for whatever the routine
left unread:
  OPEN "COMn: baud, buf, int, =c"   while a character c is in the receive buffer
  otherwise                         while the buffer holds at least the trigger level of characters
It is in .extra, as new code is, so that nothing in bank 1 (IntScan, which calls it) moves.
****************************************************************************************************/
__attribute__((section(".extra"), noinline)) int SerialIntDue(int comnbr) {
	if(comnbr == 1) return com1_ichar >= 0 ? com1_icount > 0 : SerialRxStatus(1) >= com1_ilevel;
	if(comnbr == 2) return com2_ichar >= 0 ? com2_icount > 0 : SerialRxStatus(2) >= com2_ilevel;
	if(comnbr == 3) return com3_ichar >= 0 ? com3_icount > 0 : SerialRxStatus(3) >= com3_ilevel;
	if(comnbr >= CDC_FIRST_COM && comnbr < CDC_FIRST_COM + CDC_PORTS) {
		struct s_cdccom *p = &CdcCom[comnbr - CDC_FIRST_COM];
		return p->ichar >= 0 ? p->icount > 0 : SerialRxStatus(comnbr) >= p->ilevel;
	}
	if(comnbr == BT_COM) return BtCom.ichar >= 0 ? BtCom.icount > 0 : SerialRxStatus(BT_COM) >= BtCom.ilevel;
	return 0;
}
