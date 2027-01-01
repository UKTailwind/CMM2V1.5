/***************************************************************************

CMM2 MMBasic
Main program body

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
/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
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
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "TTF.h"
#include "Memory.h"
#include "FileManager.h"
#include "UiMouse.h"
#include "sdio_stm32.h"
#include <time.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define progress  "\rprogress\r\n"
#define MAINCLOCKSPEED ((HAL_GetREVID()==0x1003 || G1Hardware>=2) ? (Overclock==0 ? 480 :400) : 480)   // (OPTION OVERCLOCK: a
                                                                    // G1 of revision Y at 480MHz, as a G1 of revision V runs:
                                                                    // 504MHz on either board, its VCO at 1008MHz, crashed a G1;
                                                                    // Peter, 4 Nov 2026)
#define M40CLOCKSPEED (MAINCLOCKSPEED>>1)-1
#define LOGO_Y      0
#define LOGO_BYTES   1244                                           // number of bytes in logo image
#define LOGO_WIDTH   205                                            // width of the logo image in bits
#define SDRAM_TIMEOUT                    ((uint32_t)0xFFFF)
#define REFRESH_COUNT                    ((uint32_t)(G1Hardware==1 ? 0x0603 : (HAL_GetREVID()==0x1003 ? 761 : 917)))  /* SDRAM refresh counter: 64 ms / 8192 rows at 100 or 120 MHz, less the 20 clocks the reference manual asks for (a G1 4096 rows) */
#define SDRAM_MODEREG_BURST_LENGTH_1             ((uint16_t)0x0000)
#define SDRAM_MODEREG_BURST_LENGTH_2             ((uint16_t)0x0001)
#define SDRAM_MODEREG_BURST_LENGTH_4             ((uint16_t)0x0002)
#define SDRAM_MODEREG_BURST_LENGTH_8             ((uint16_t)0x0004)
#define SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL      ((uint16_t)0x0000)
#define SDRAM_MODEREG_BURST_TYPE_INTERLEAVED     ((uint16_t)0x0008)
#define SDRAM_MODEREG_CAS_LATENCY_2              ((uint16_t)0x0020)
#define SDRAM_MODEREG_CAS_LATENCY_3              ((uint16_t)0x0030)
#define SDRAM_MODEREG_OPERATING_MODE_STANDARD    ((uint16_t)0x0000)
#define SDRAM_MODEREG_WRITEBURST_MODE_PROGRAMMED ((uint16_t)0x0000)
#define SDRAM_MODEREG_WRITEBURST_MODE_SINGLE     ((uint16_t)0x0200)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;
ADC_HandleTypeDef hadc3;

DAC_HandleTypeDef hdac1;

DMA2D_HandleTypeDef hdma2d;

I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c2;
I2C_HandleTypeDef hi2c4;


extern LTDC_HandleTypeDef hltdc;

RNG_HandleTypeDef hrng;

RTC_HandleTypeDef hrtc;
FDCAN_HandleTypeDef hfdcan;   //CAN added
SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi2;
SPI_HandleTypeDef hspi3;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim4;
TIM_HandleTypeDef htim5;
TIM_HandleTypeDef htim6;
TIM_HandleTypeDef htim7;
TIM_HandleTypeDef htim8;
TIM_HandleTypeDef htim13;
TIM_HandleTypeDef htim16;
TIM_HandleTypeDef htim17;

UART_HandleTypeDef huart4;
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

SDRAM_HandleTypeDef hsdram1;
/* USER CODE BEGIN PV */
const int enableexFAT = 1;
SPI_HandleTypeDef SD_SPI;
struct s_PinDef *PinDef;
struct s_ModeDef *ModeDef;
int PromptFont, PromptFC, PromptBC;                             // the font and colours selected at the prompt
char BreakKey = BREAK_KEY;                                          // defaults to CTRL-C.  Set to zero to disable the break function
char IgnorePIN = false;
char WatchdogSet = false;
uint8_t RxBuffer, TxBuffer;
int WritePage=0;
int ReadPage=0;
//uint8_t* volatile DataPageAddress = (void *)0x58021400;
const int64_t initoptions[4] __attribute__ ((aligned (32)))  = {-1,-1,-1,-1};
static void FirstStartDone(void) {                                  // (initoptions, blank in the .bin: a firmware's first start is over)
	uint64_t i64[4]={0};
	int tries=0;
	while((HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, (uint32_t)initoptions, (uint64_t)((uint32_t)i64)) != HAL_OK) && (tries++ < 10));
	if(tries==10)error("Flash write fail");
}
volatile uint8_t pagesetdone=0;
int ShortScroll;
int SystemError=0;
void firstinit(int asktime, int askkeyboard);
static int KeptKeyboard(void);
static void KeepKeyboard(int k);
static void CountBoot(void);
extern void JumpToBootloader(void);
int docheck=1;
FATFS fs;                 // Work area (file system object) for logical drive
struct s_PinDef *PinDef;
struct s_ModeDef *ModeDef;
int PromptFont, PromptFC, PromptBC;                             // the font and colours selected at the prompt
uint8_t RxBuffer, TxBuffer;
int MMCharPos;
volatile int MMAbort = false;
static volatile int MarkSet = false;                                // setjmp(mark) has run: until then CheckAbort leaves a Ctrl-C
                                                                    // pending (its cleanend() jumped through the empty jmp_buf to
                                                                    // address 0, a HardFault: a Ctrl-C while setmode waited for a
                                                                    // frame at start-up after OPTION DEFAULT MODE, 1 Nov 2026)
int use_uart;
char bootcause[12]={0};
unsigned int __attribute__((section(".my_section"))) _excep_dummy; // for some reason persistent does not work on the first variable
unsigned int __attribute__((section(".my_section"))) _excep_code;  //  __attribute__ ((persistent));  // if there was an exception this is the exception code
unsigned int __attribute__((section(".my_section"))) _excep_addr;  //  __attribute__ ((persistent));  // and this is the address
unsigned int __attribute__((section(".my_section"))) _excep_cause;  //  __attribute__ ((persistent));  // and this is the address
unsigned int __attribute__((section(".my_section"))) _excep_keys;  //  __attribute__ ((persistent));  // and this is the address
unsigned int __attribute__((section(".my_section"))) rtcChange;  //  __attribute__ ((persistent));  // and this is the address
unsigned int __attribute__((section(".my_section"))) _reset_magic;   // SoftReset() sets this: a software reset without it came from outside the firmware
#include "Loader.h"
crash_t __attribute__((section(".my_section"))) Crash;              // the last crash (Loader.h)
volatile int CrashBootDone;
unsigned int __attribute__((section(".backup"))) backup_ram[1024];  //  __attribute__ ((persistent));  // and this is the address
char *InterruptReturn = NULL;
int BasicRunning = false;
volatile int keyboardseen=0;
volatile char ConsoleRxBuf[CONSOLE_RX_BUF_SIZE];
volatile int ConsoleRxBufHead = 0;
volatile int ConsoleRxBufTail = 0;
volatile char ConsoleTxBuf[CONSOLE_TX_BUF_SIZE];
volatile int ConsoleTxBufHead = 0;
volatile int ConsoleTxBufTail = 0;
uint8_t BlinkSpeed = 0;//, str[20];
extern void printoptions(void);
extern void setterminal(void);
extern volatile int ConsoleUartUp;
void initConsole(void);
void EditInputLine(void);
extern void ScreenShot(void);                                       // Console.c: Print Screen
static void PutRunToken(char *p, int n);
volatile uint64_t Count5High = 0;
uint32_t ticks_per_microsecond;
uint32_t PLL3M,PLL3N,PLL3P,PLL3Q,PLL3R,PLL3RGE;
int HseFailed = 0;                                                  // the crystal did not start: the PLLs on HSI / 8
uint32_t PllRefDiv = 1;                                             // (SystemClock_Config; PLL3_Config in ltdc.c)
volatile uint64_t uSecTimer=0;
volatile uint64_t g_uptime=0;
volatile uint64_t FastTimer=0;
volatile unsigned int SleepTimer=0;
volatile int sleeping=0;
char errstring[256]={0};
int errpos=0;
int ShortScroll;
int G1Hardware;
int RM2OnBoard;                     // a G3 V1.2: the RM2 Wi-Fi module on the board, on SPI6 (getVersion's PF6 strap)
int Overclock;
int executerun=0;
char canopen=0;	  //CAN has no pins assigned
void firstinit(int asktime, int askkeyboard);
char FunKey[NBRPROGKEYS][MAXKEYLEN + 1]= {		// data storage for the function keys
		{"FM\r\n"},//Run immediately (the file manager: FILES lists, as on the PicoMite, 19 Oct)
		{"RUN\r\n"},
		{"LIST\r\n"},
		{"EDIT\r\n"},
//
		{"AUTOSAVE \"\"\x82"},// Position cursor inside pair of double quotes
		{"XMODEM RECEIVE \"\"\x82"},
		{"XMODEM SEND \"\"\x82"},
		{"EDIT \"\"\x82"},
		{"LIST \"\"\x82"},
		{"RUN \"\"\x82"},
		{""},
		{""}
};
char __attribute__((section(".d2bss"))) lastcmd[STRINGSIZE*4];                                           // used to store the last command in case it is needed by the EDIT command
uint8_t OptionConsole=3;
SDRAM_HandleTypeDef      hsdram;
FMC_SDRAM_TimingTypeDef  SDRAM_Timing;
FMC_SDRAM_CommandTypeDef command;
extern int keyselect;
extern char *KeyInterrupt;
extern BYTE (*xchg_byte) (BYTE data_out);
extern int SDspeedRun;
extern BYTE xchg_spi (BYTE data_out);
extern BYTE xchg_bitbang (BYTE data_out);
extern const unsigned char  Misc_12x20_LE[2854];
extern const unsigned char  Hom_16x24_LE[4564];
extern const unsigned char font1[];
extern void GT911_Scan(void);
extern void closecursor();
extern void (*xmit_byte_multi) (
	const BYTE* buff,	// Data to be sent
	UINT cnt			// Number of bytes to send
);
extern void (*rcvr_byte_multi) (
	BYTE* buff,		// Buffer to store received data
	UINT cnt		// Number of bytes to receive
);
extern void xmit_spi_multi (
	const BYTE* buff,	// Data to be sent
	UINT cnt			// Number of bytes to send
);
extern void rcvr_spi_multi (
	BYTE* buff,		// Buffer to store received data
	UINT cnt		// Number of bytes to receive
);
extern void xmit_bitbang_multi (
	const BYTE* buff,	// Data to be sent
	UINT cnt			// Number of bytes to send
);
extern void rcvr_bitbang_multi (
	BYTE* buff,		// Buffer to store received data
	UINT cnt		// Number of bytes to receive
);
extern char *firststmt;
extern char *nextstmt;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static int MX_RTC_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_DAC1_Init(void);
static void MX_FMC_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C2_Init(void);
static void MX_I2C4_Init(void);
static void MX_RNG_Init(void);
static void MX_SPI1_Init(void);
static void MX_SPI2_Init(void);
static void MX_SPI3_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM4_Init(void);
static void MX_TIM5_Init(void);
static void MX_TIM6_Init(void);
static void MX_TIM7_Init(void);
static void MX_TIM8_Init(void);
static void MX_TIM16_Init(void);
static void MX_TIM17_Init(void);
static void MX_UART4_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_ADC2_Init(void);
static void MX_ADC3_Init(void);
static void MX_LTDC_Init(void);
static void MX_FDCAN1_Init(void);   //CAN added
//static void MX_DMA2D_Init(void);
static int getVersion(void);
//static uint32_t TimeoutCalculation(uint32_t timevalue);
/* USER CODE BEGIN PFP */
void PrintStatus(int now);
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#define GETCHAR_PROTOTYPE int __io_getchar(void)
#define RoundUptoPage512(a)     ((((uint64_t)a) + (uint64_t)(512*1024 - 1)) & (uint64_t)(~(512*1024 - 1)))// round up to the nearest whole integer
void DrawLogo(void);
void InsertLastcmd(char *s);
static void MX_SD_SPI_Init(void);
static void SDRAM_Initialization_Sequence(SDRAM_HandleTypeDef *hsdram, FMC_SDRAM_CommandTypeDef *Command);
static void USBearly(void);
void Power_Up(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/*
extern uint32_t _sfastcode, _efastcode, _sifastcode;
static void init_fastcode_section(void) {
    uint8_t *fastcode_ram_start = (uint8_t *) &_sfastcode,
            *fastcode_ram_end = (uint8_t *) &_efastcode,
            *fastcode_flash_start = (uint8_t *) &_sifastcode;
    size_t len = fastcode_ram_end - fastcode_ram_start;
    for(size_t i=0; i<len; i++) {
        *(fastcode_ram_start+i) = *(fastcode_flash_start+i);
    }
}
*/

void MouseProgramEnd(void);
void cleanend(void){
	int i, adjust=0;
	WatchdogSet = false;                                            // MM.WATCHDOG: true until a program ends (RUN cleared it, so
	                                                                // the program AUTORUN starts after the restart read 0)
#ifdef PCSAMPLER
	PcsReport();                                                    // the "Sampler" build: where the program's time went
#endif
	int maxH=PageTable[WritePage].ymax;
	maxH = ConsoleVRes();                                       // (the whole rows above the on-screen keyboard)
    mymemset(inpbuf,0,STRINGSIZE);
    int lastgui=gui_font_height;
	SetFont(Option.DefaultFont);
	adjust=gui_font_height-lastgui;
    GuiClickDown = GuiClickPhase = 0;                               // (a GUI CLICK cut short)
    if(GUIactive || autocursor){
    	GUIactive=0;
    	autocursor=0;
    	cmd_cursor("OFF");
    }
	closecursor();
	if(mouse1)i2c_disable();                                                  // close I2C
    if(mouse2)i2c2_disable();                                                  // close I2C
    if(mouse3)i2c3_disable();                                                  // close I2C
	PageDisplayOn();													// (PAGE DISPLAY -1 left the display off)
	if(!DisplayMerged) {                                            // (a 4 or 1-bit mode's display is the merge's, which stays
		ShareNeeded=RoundUptoPage512((uint32_t)PageTable[0].address);   // where pagegen put it: Rgb121.c. OPTION PICOMITE
		MPU_Config_nCacheable(0);                                   // keeps the mode at the prompt)
		HAL_LTDC_SetAddress(&hltdc,  (uint32_t)PageTable[0].address, LTDC_LAYER_1);
	}
    MouseProgramEnd();                                              // every mouse's interrupts, MOUSE INTERRUPT ENABLE's, and the
                                                                    // PS/2 mouse's (OPTION MOUSE 0's goes on running): USBMouse.c
    mouse1=0; mouse2=0; mouse3=0;
    OnKeyGOSUB=NULL;							            // set the next stmt to the interrupt location
    com1_interrupt=NULL;									// set the next stmt to the interrupt location
    com1_TX_interrupt=NULL;
    com2_interrupt=NULL;									// set the next stmt to the interrupt location
    com2_TX_interrupt=NULL;
    com3_interrupt=NULL;									// set the next stmt to the interrupt location
    com3_TX_interrupt=NULL;
    OnKeyOff();                                                     // ON KEY k (Commands.c)
    WAVInterrupt=NULL;									    // set the next stmt to the interrupt location
    EFFECTInterrupt=NULL;
    COLLISIONInterrupt=NULL;									    // set the next stmt to the interrupt location
    STCollisionInterrupt=NULL;
    ADCInterrupt=NULL;									    // set the next stmt to the interrupt location
    DACInterrupt=NULL;									    // set the next stmt to the interrupt location
    IrInterrupt=NULL;									    // set the next stmt to the interrupt location
    FrameInterrupt=NULL;									    // set the next stmt to the interrupt location
    CountInterrupt=NULL;
    nun1Interruptz=NULL;
    nun1Interruptc=NULL;
    nun2Interruptz=NULL;
    nun2Interruptc=NULL;
    nun3Interruptz=NULL;
    nun3Interruptc=NULL;
    mouse0Interruptz=NULL;
    mouse0Interruptc=NULL;
    mouse1Interruptz=NULL;
    mouse1Interruptc=NULL;
    mouse2Interruptz=NULL;
    mouse2Interruptc=NULL;
    mouse3Interruptz=NULL;
    mouse3Interruptc=NULL;
    autocursor=0;
    mouseupdated=0;
    for(i = 0; i < NBRINTERRUPTS; i++) {                            // scan through the interrupt table
    	inttbl[i].intp=NULL;							// set the next stmt to the interrupt location
    }
    for(i = 0; i <= NBRSETTICKS; i++) {                             // (and SETTICK FAST's)
    	TickInt[i]=NULL;
    }
    FastTickStop();
    IntReady.any = 0;                                               // nothing is armed now: signals left from the program sent
                                                                    // every statement at the prompt through check_interrupt
	ScrollLCD(adjust,1);
	CurrentY-=adjust;
    if(CurrentY + gui_font_height >= maxH-(ShortScroll?gui_font_height:0)-1) {
		ShortScroll=Option.showstatus;
        if(!ShortScroll){
            ScrollLCD(CurrentY + gui_font_height- maxH , 1);
        	CurrentY -= (CurrentY + gui_font_height * 2 - maxH );
        } else {
        	ScrollLCD(lastgui,1);
        	CurrentY -= (gui_font_height * 2 - adjust);
        }
//		CurrentY= maxH-(gui_font_height*2);
//    		CurrentY=CurrentY-(gui_font_height);
	}
	sendCRLF = CRLFDefault();
	SCB_CleanInvalidateDCache();
	CloseAudio(1);
	CloseAllFiles();

    longjmp(mark, 1);
}

void RAMSETUP(void){
	  /*##-1- Configure the SDRAM device #########################################*/
	  /* SDRAM device configuration */
	  hsdram.Instance = FMC_SDRAM_DEVICE;

	    /* In SDRAM clocks: 100 MHz on a G1 (IS42S16400J-7), 120 MHz on a G2 or G3 (W9825G6KH-6). Measured on a G3, 27 Dec 2026:
	       more write recovery than 2 slows every change of row, reads too; the controller itself keeps rows 9 clocks apart */
	  SDRAM_Timing.LoadToActiveDelay    = 2;
	  SDRAM_Timing.ExitSelfRefreshDelay = 7;
	  SDRAM_Timing.SelfRefreshTime      = 4;
	  SDRAM_Timing.RowCycleDelay        = 7;
	  SDRAM_Timing.WriteRecoveryTime    = 2;
	  SDRAM_Timing.RPDelay              = 2;
	  SDRAM_Timing.RCDDelay             = 2;

	  hsdram.Init.SDBank             = FMC_SDRAM_BANK2;
	  hsdram.Init.ColumnBitsNumber   = ((G1Hardware & 1) ? FMC_SDRAM_COLUMN_BITS_NUM_8 : FMC_SDRAM_COLUMN_BITS_NUM_9);
	  hsdram.Init.RowBitsNumber      = ((G1Hardware & 1) ? FMC_SDRAM_ROW_BITS_NUM_12 :  FMC_SDRAM_ROW_BITS_NUM_13);
	  hsdram.Init.MemoryDataWidth    = FMC_SDRAM_MEM_BUS_WIDTH_16;
	  hsdram.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
	  hsdram.Init.CASLatency         = ((G1Hardware & 1) ? FMC_SDRAM_CAS_LATENCY_3 : FMC_SDRAM_CAS_LATENCY_2);   // (the mode register too, below)
	  hsdram.Init.WriteProtection    = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
	  hsdram.Init.SDClockPeriod      = FMC_SDRAM_CLOCK_PERIOD_2;
	  hsdram.Init.ReadBurst          = FMC_SDRAM_RBURST_ENABLE;
	  hsdram.Init.ReadPipeDelay      = FMC_SDRAM_RPIPE_DELAY_1;

	  /* Initialize the SDRAM controller */
	  if(HAL_SDRAM_Init(&hsdram, &SDRAM_Timing) != HAL_OK)
	  {
	    /* Initialization Error */
	    SystemError=1;Error_Handler();
	  }

	  /* Program the SDRAM external device */
	  SDRAM_Initialization_Sequence(&hsdram, &command);

}


/* USER CODE END 0 */
void rtcChangeSet(void){
	rtcChange=0;
}
static int ErrorInPrompt, PromptCalls, PromptLevel;                 // SUB MM.PROMPT is running; the calls and the level under it
static void PromptSub(void), PromptSubOver(void);

/**
  * @brief  The application entry point.
  * @retval int
  */
int OPTSIZE main(void)
{
  /* USER CODE BEGIN 1 */
	int i, clockreset, keptkb, optionsreset = 0;
	int64_t* volatile test;
	test=(int64_t* volatile)initoptions;
	ProgMemory=NULL;                                                // (the SDRAM's, below, once it is up: flash.c ResetAllFlash)
	/* USER CODE END 1 */
  

  /* Enable I-Cache---------------------------------------------------------*/
  SCB_EnableICache();

  /* Enable D-Cache---------------------------------------------------------*/
  SCB_EnableDCache();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  USBearly();
  /* USER CODE BEGIN Init */
  //Copy fastcode to ITCRAM
 // init_fastcode_section() ;

if(_excep_code == RESTART_BOOT0){
	_excep_code = 0;
	JumpToBootloader();
}

  /* USER CODE END Init */
//  Overclock=getOverclock();
  G1Hardware=getVersion();
  SDIOcard=sdio_detect();                                         // the card on SDMMC1: its pull-ups on PC9 and PC10 (sdio_stm32.c)
  {   // the radio's data and bss (the network and Bluetooth), in D2 RAM above RAMEND, which the startup code leaves alone
      // (the linker script's .radio): set up before LoadOptions, which reads BTKeyboard.c's bt_tlv_dirty
      // (the D2 RAM's clocks on first: they are off after a reset, which loses the writes this early in a start, and
      // the startup code leaves them so, system_stm32h7xx.c's DATA_IN_D2_SRAM not being set)
      extern char _sinetdata[], _snetdata[], _enetdata[], _snetbss[], _enetbss[], _sd2bss[], _ed2bss[];
      RCC->AHB2ENR |= RCC_AHB2ENR_D2SRAM1EN | RCC_AHB2ENR_D2SRAM2EN | RCC_AHB2ENR_D2SRAM3EN;
      (void)RCC->AHB2ENR;
      __DSB();
      memcpy(_snetdata, _sinetdata, _enetdata - _snetdata);
      memset(_snetbss, 0, _enetbss - _snetbss);
      memset(_sd2bss, 0, _ed2bss - _sd2bss);                      // (and what is after it, out of DTCM: the linker script)
  }
  /* Configure the system clock */
  LoadOptions();
  G1Hardware |= (Option.CPUmode & 0x0f);
  RBStreamSize = (!G1Hardware || Option.Compile == RB_ON || Option.Compile == RB_SHADOW) ? 0x100000 : 0;   // the compiler's
  RBMode = (Option.Compile <= RB_SHADOW && RB_STREAM_SIZE) ? Option.Compile : RB_OFF;   // area (Memory.h), and OPTION COMPILE
                                                                    // as saved (Stream.c): before the heap's start is first read
  Overclock = ((Option.CPUmode >>4 ) ? 0:1);
  if(Overclock==0 && !(G1Hardware==1 && HAL_GetREVID()==0x1003)) { // (only a G1 that runs at 400MHz goes faster: an older
      Overclock=1;                                                  // firmware's OVERCLOCK ON elsewhere is left out)
      Option.CPUmode&=~0x10;
  }
  SystemClock_Config();
  /* USER CODE BEGIN SysInit */
  clockreset=MX_RTC_Init();                                         // 1: the RTC had lost the time (it was set to 2000)
  keptkb=KeptKeyboard();                                            // (before anything resets the options)
  CountBoot();                                                      // MM.INFO(BOOT COUNT)
  HAL_FLASH_Unlock();


  if(!(Option.Tab==2 || Option.Tab==3  || Option.Tab==4  || Option.Tab==8  || Option.Tab==10 ) || //check for valid options
//		  !(Option.RTC_Calibrate>=-511 && Option.RTC_Calibrate<=512) ||
//		  !(Option.MaxCtrls>=-0 && Option.MaxCtrls<=2000) ||
//		  !(Option.ConsolePort>=1 && Option.ConsolePort<=3) ||
//		  !(Option.rtcdrive>=0 && Option.rtcdrive<=3) ||
		  !(Option.USBKeyboard>=0 && Option.USBKeyboard<=MAXKEYBOARDS))// ||
//		  !(Option.mode==1 || Option.mode>=8 ) ||
//		  !(Option.editfont==1 || Option.editfont==2 || Option.editfont==3 || Option.editfont==4 || Option.editfont==7) ||
//		  !(Option.ProgramStartCode >= -2 && Option.ProgramStartCode <= 7) ||
//		  !(Option.RepeatStart>=100 && Option.RepeatRate>=25)) {
{
	  i = OldLayoutMove();                                          // an update from before RC2 (flash.c): 7.00's options
	  if(i == 1) FirstStartDone();                                  // all kept, so not the first start's reset of most of them;
	  if(i) {                                                       // and a restart, as all the set-up above read them blank
		  _excep_code = 0;
		  SoftReset();
	  }
	  ResetAllFlash();
	  rtcChange=1;
	  optionsreset=1;                                               // (blank after a reflash: the keyboard as it was kept)
	  if(keptkb >= 0) { Option.USBKeyboard = keptkb; SaveOptions(0); }
	  if(keptkb >= 0 && !clockreset) {                              // nothing to ask: a restart, as firstinit's, since all
		  _excep_code = 0;                                          // the set-up above read the options blank (CPUmode's
		  SoftReset();                                              // 0xFF made a G2 a G1 at 400 MHz, its SDRAM as a G1's)
	  }
  }

  if(*test==-1){  //first time in
	  int keyboard=Option.USBKeyboard;
	  int rtccal=Option.RTC_Calibrate;
	  char rtcdrive=Option.rtcdrive;
	  int consoleport=Option.ConsolePort;
	  int sdspeed=Option.SDspeed;
	  int mode=Option.mode;
	  uint8_t modedepth=Option.ModeDepth, modefont=Option.ModeFont;   // (OPTION DEFAULT MODE's depth and font, with its mode)
	  int mouse=Option.Mouse;
	  int sensitivity=Option.Sensitivity;                         // (OPTION MOUSE's second number and its SENSITIVITY, kept with
	  uint8_t mousespeed[4];                                        // the channel: they were reset)
	  memcpy(mousespeed, (const void *)Option.mousespeed, 4);
	  uint8_t noLED=Option.noLED;
	  int RTCi=Option.RTCinstalled;
	  int editfont=Option.editfont;
	  int maxctrls=Option.MaxCtrls;
	  ResetAllFlash();
	  Option.noLED=noLED;
	  Option.USBKeyboard=keyboard;
	  Option.RTC_Calibrate=rtccal;
	  Option.rtcdrive=rtcdrive;
	  Option.SDspeed=sdspeed;
	  Option.ConsolePort=consoleport;
	  Option.mode=mode;
	  Option.ModeDepth=modedepth;
	  Option.ModeFont=modefont;
	  Option.editfont=editfont;
	  Option.Mouse=mouse;
	  Option.Sensitivity=sensitivity;
	  memcpy((void *)Option.mousespeed, mousespeed, 4);
	  Option.RTCinstalled=RTCi;
	  Option.MaxCtrls=maxctrls;
	  SaveOptions(0);
	  gui_fcolour = PromptFC = Option.DefaultFC = WHITE;
	  gui_bcolour = PromptBC = Option.DefaultBC = BLACK;
	  _excep_code=0;
	  FirstStartDone();
	  ClearSavedVars();
  }

  HAL_PWREx_EnableBkUpReg();
  HAL_PWR_EnableBkUpAccess();
  if(!optionsreset || keptkb >= 0) KeepKeyboard(Option.USBKeyboard);   // (the keyboard known: kept for a reflash)
  strcpy(FunKey[10],(char *)Option.F11Key);
  strcpy(FunKey[11],(char *)Option.F12Key);
  if(rtcChange!=0x76767676){
//	  uint32_t subsec=2048 | 0x80000000;
	  __HAL_RCC_LSE_CONFIG(RCC_LSE_OFF);
	  int up=RTC_SMOOTHCALIB_PLUSPULSES_RESET;
	  int calibrate= -Option.RTC_Calibrate;
	  if(Option.RTC_Calibrate>0){
		  up=RTC_SMOOTHCALIB_PLUSPULSES_SET;
		  calibrate=512-Option.RTC_Calibrate;
	  }
	  HAL_RTCEx_SetSmoothCalib(&hrtc, RTC_SMOOTHCALIB_PERIOD_32SEC, up, calibrate);

	  if(Option.rtcdrive==0)__HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);
	  else if(Option.rtcdrive==1)__HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_MEDIUMLOW);
	  else if(Option.rtcdrive==2)__HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_MEDIUMHIGH);
	  else __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_HIGH);
//	  __HAL_RTC_WRITEPROTECTION_DISABLE(&hrtc);
//	  RTC->SHIFTR=subsec;
//	  __HAL_RTC_WRITEPROTECTION_ENABLE(&hrtc);

	  __HAL_RCC_LSE_CONFIG(RCC_LSE_ON);
	  rtcChange=0x76767676;
  }
  OptionConsole=Option.Console;
  PromptFont = Option.DefaultFont;
  ShortScroll = Option.showstatus;
  PeripheralBusSpeed=SystemCoreClock/2;
  ticks_per_microsecond=PeripheralBusSpeed/1000000;
  PinDef = (struct s_PinDef *)PinDef40;
  SDspeedRun = SDIOcard ? 0 : Option.SDspeed;                     // OPTION SD TIMING as this start finds it (mmc_stm32.c):
                                                                  // ignored with the card on SDMMC1 (docs/G3_SDIO_Plan.md)
  xchg_byte=(SDspeedRun==0 ? xchg_bitbang : xchg_spi);
  xmit_byte_multi=(SDspeedRun==0 ? xmit_bitbang_multi : xmit_spi_multi);
  rcvr_byte_multi=(SDspeedRun==0 ? rcvr_bitbang_multi : rcvr_spi_multi);
  RAMBASE=(0x30008000 + MRoundUp((Option.MaxCtrls ? Option.MaxCtrls + 1 : 0) * sizeof(struct s_ctrl)));   // (from 0, not used, to MaxCtrls)
  memset(blitbuff, 0, sizeof(blitbuff));                          // out of DTCM, in D2 RAM (.d2free): not zeroed by the
  memset(noisetable, 0xFF, sizeof(noisetable));                   // start-up code (noisetable's 0xFFFF: not yet made)
  goto skip;
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_DAC1_Init();
  MX_FMC_Init();
  MX_I2C1_Init();
  MX_I2C2_Init();
  MX_I2C4_Init();
  MX_RNG_Init();
  MX_SPI1_Init();
  MX_SPI2_Init();
  MX_SPI3_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_TIM5_Init();
  MX_TIM6_Init();
  MX_TIM7_Init();
  MX_TIM8_Init();
  MX_TIM16_Init();
  MX_TIM17_Init();
  MX_UART4_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_ADC3_Init();
  MX_LTDC_Init();
  MX_FDCAN1_Init();
//  MX_DMA2D_Init();
  /* USER CODE BEGIN 2 */
skip:
//MPU_Config_nCacheable(0);
MX_GPIO_Init();
MX_TIM2_Init();
MX_TIM3_Init();
MX_TIM4_Init();
MX_TIM5_Init();
MX_TIM8_Init();
MX_TIM16_Init();
MX_RNG_Init();
MX_SPI2_Init();
MX_SPI1_Init();
MX_DAC1_Init();
MX_I2C1_Init();
MX_I2C2_Init();
MX_I2C4_Init();
MX_GPIO_Init();
RAMSETUP();
// the FMC's bank 1 (0x60000000) off: nothing is on it, but it is enabled after a reset and the M7 may read it speculatively,
// slow reads that keep the display from the SDRAM (ST's AN4861). MBKEN alone: BCR1 has the whole FMC's enable too, so not
// AN4861's 0x30D2, which until 27 Dec 2026 was written to BTCR[1], the bank's timing, and left it enabled
FMC_Bank1_R->BTCR[0] &= ~FMC_BCRx_MBKEN;
// the LTDC first for the SDRAM: its read QoS in the AXI interconnect (GPV: initiator 6's READ_QOS) 15, the CPU's, the
// DMA2D's and the others' staying 0. At 1280x720 16-bit the display reads 148 MB/s, and a loadable program running
// from the SDRAM with the DMA2D copying left it short: its FIFO ran dry many times a second, lines on the screen torn
// (the web browser, 27 Nov 2026). With this, about half as often.
*(volatile uint32_t *)0x51047100 = 15;
// and one read at a time passed on to the FMC (the same interconnect: target 5, the FMC, its FN_MOD_ISS_BM's READ_ISS_OVERRIDE):
// the priority only orders what still waits in the interconnect, not the reads already queued at the FMC, and behind the
// DMA2D's the LTDC's came too late for its line, every line after it in the frame shown further to the right (a G3, 27 Dec
// 2026: 1280x720 in 16 bits with a PAGE COPY running, 266 lines looked at of 270; with this 0 of 1977, the CPU copying as
// well 0 of 1961). A PAGE COPY there takes 7% longer, Quake 1%. It cures a G1 too (29 Dec 2026), but is not set on one
if(!(G1Hardware & 1)) *(volatile uint32_t *)0x51006008 = 1;
MS7210_Release();                                                   // (PG3 high once it is 10 ms old: MS7210.c)
ProgMemory = (char *)PROGRAM_RAM;                                   // V8: the program always runs from the SDRAM, never the
                                                                    // flash (Memory.h; Option.ProgramStartCode is not used)
ProgFlash = ProgMemory;                                            // (ProgMemory is elsewhere while a flash slot's program runs)
{
    int reset=3;
	  /*Configure RESET  pin : Pin40 */
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = GPIO_PIN_13;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	while(!HAL_GPIO_ReadPin(GPIOB,  GPIO_PIN_13) && reset){
		MM_Delay(300);
		reset--;
	}
	if(reset==0){
		int i=3;
		while(FlashWriteInit((uint32_t)ProgMemory) && i)i--;                     // erase program memory
		if(i==0)error("Failed to erase flash memory");
		ResetAllFlash();
	}
}
HAL_SetFMCMemorySwappingConfig(FMC_SWAPBMAP_SDRAMB2);
initExtIO();
initConsole();
if(OptionConsole & 1)start_console();
MS7210_Start();                                                     // a G3 (its MS7210 answers), before the first setmode
InitDisplayOther();
extern void WebBlockSet(void);                                      // the network block's place, with the WiFi on, kept out of
WebBlockSet();                                                      // the heap from the first InitHeap on (Src/net/WebMite_cmm2.c)
InitHeap();
InitBasic();
InitFileIO();
BasicRunning = true;
USBKeyboardInit();                                              // TinyUSB host: devices enumerate from routinechecks() (always:
                                                                // a USB mouse or drive works with no USB keyboard option)
_excep_keys=10;
HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
for(i=0;i<=2000;i+=10){
	HAL_DAC_SetValue(&hdac1,DAC_CHANNEL_1, DAC_ALIGN_12B_R, i);
	HAL_DAC_SetValue(&hdac1,DAC_CHANNEL_2, DAC_ALIGN_12B_R, i);
	HAL_Delay(1);
}
*tknbuf = 0;
HAL_TIM_Base_Start_IT(&htim16);
if(SDspeedRun)MX_SD_SPI_Init();
ErrorInPrompt = false;
volatile uint32_t *memtest=(uint32_t *)0xD0000000;
for(i=0;i<2097152*( G1Hardware ? 1 : 4);i++)*memtest++=0xAA5555AA;
memtest=(uint32_t *)0xD0000000;
for(i=0;i<2097152*( G1Hardware ? 1 : 4);i++){
	if(*memtest++ != 0xAA5555AA)break;
}
if(i!=2097152*( G1Hardware ? 1 : 4)){
	MMPrintString("Warning 0xAA5555AA SDRAM error at ");PIntH((uint32_t)memtest);PIntHC(*memtest);MMPrintString("\r\n");
	HAL_Delay(1000);
}
memtest=(uint32_t *)0xD0000000;
for(i=0;i<2097152*( G1Hardware ? 1 : 4);i++)*memtest++ = 0x55AAAA55;
memtest=(uint32_t *)0xD0000000;
for(i=0;i<2097152*( G1Hardware ? 1 : 4);i++){
	if(*memtest++ != 0x55AAAA55)break;
}
if(i!=2097152*( G1Hardware ? 1 : 4)){
	MMPrintString("Warning 0x55AAAA55 SDRAM error at ");PIntH((uint32_t)memtest);PIntHC(*memtest);MMPrintString("\r\n");
	HAL_Delay(1000);
}
memtest=(uint32_t *)0xD0000000;
for(i=0;i<2097152*( G1Hardware ? 1 : 4);i++)*memtest++ = 0x0;
int maxW=PageTable[WritePage].xmax;
int maxH=PageTable[WritePage].ymax;
if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST) != RESET)strcpy(bootcause,"Switch");
if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST) != RESET)strcpy(bootcause,"Power-On");
if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST) != RESET)strcpy(bootcause,"Software");
uint32_t resetflags = RCC->RSR;                                  // every reset since the flags were last cleared
int probereset = ((resetflags & RCC_RSR_SFTRSTF) && _reset_magic != SOFTRESET_MAGIC);   // e.g. SYSRESETREQ from the debug probe
int brownout = ((resetflags & RCC_RSR_BORRSTF) && !(resetflags & RCC_RSR_PORRSTF));     // supply dip without a power cycle
if(brownout) strcpy(bootcause,"Brown-Out");                      // (it sets the pin's flag too: MM.INFO(RESET))
if(_excep_code == RESTART_CRASH) strcpy(bootcause,"Crash");
_reset_magic = 0;
if(!(_excep_code == RESTART_NOAUTORUN || _excep_code == RESET_COMMAND || _excep_code == SCREWUP_TIMEOUT|| _excep_code == WATCHDOG_TIMEOUT|| _excep_code == RESTART_HEAP)){
	  if(Option.Autorun==0 ){
		  DrawLogo();
		  SerUSBPutS("\033[?25h");
		  SerUSBPutS("\033[37m");
		  SerUSBPutS("\033[m");
		  GUIPrintString(maxW/2, 70+gui_font_height, gui_font, JUSTIFY_CENTER, JUSTIFY_MIDDLE, ORIENT_NORMAL, WHITE, BLACK, (char *)BoardSignOn());
		  SerUSBPutS((char *)BoardSignOn());
		  GUIPrintString(maxW/2, 70+gui_font_height*2, gui_font, JUSTIFY_CENTER, JUSTIFY_MIDDLE, ORIENT_NORMAL, WHITE, BLACK, MES_SIGNON1);
		  SerUSBPutS(MES_SIGNON1);
		  GUIPrintString(maxW/2, 70+gui_font_height*3, gui_font, JUSTIFY_CENTER, JUSTIFY_MIDDLE, ORIENT_NORMAL, WHITE, BLACK, COPYRIGHT0);
		  SerUSBPutS(COPYRIGHT0);
		  GUIPrintString(maxW/2, 70+gui_font_height*4, gui_font, JUSTIFY_CENTER, JUSTIFY_MIDDLE, ORIENT_NORMAL, WHITE, BLACK, COPYRIGHT1);
		  SerUSBPutS(COPYRIGHT1);
		  GUIPrintString(maxW/2, 70+gui_font_height*5, gui_font, JUSTIFY_CENTER, JUSTIFY_MIDDLE, ORIENT_NORMAL, WHITE, BLACK, COPYRIGHT2);
		  SerUSBPutS(COPYRIGHT2A);
		  CurrentY=70+gui_font_height*5;
		  MMPrintString("\r\n");
		  OptionFileErrorAbort = 1;
	  }
}
if(HseFailed) MMPrintString("Warning: the 8 MHz crystal did not start, the clocks are from the HSI\r\n");
if(probereset || brownout) {
    MMPrintString(brownout ? "Brown-out reset" : "Reset requested from outside the firmware (debug probe?)");
    MMPrintString(", RCC_RSR &H"); PIntH(resetflags); MMPrintString("\r\n");
}
RCC->RSR |= RCC_RSR_RMVF;                                         // clear the reset flags: RMVF is set, then cleared again
RCC->RSR &= ~RCC_RSR_RMVF;
{                                                                   // program memory (the SDRAM's) an empty program; FlashWriteInit
	FlashWriteInit((uint32_t)ProgMemory);                           // sets the writer's pointer there as it clears it
    FlashWriteByte(0); FlashWriteByte(0); FlashWriteByte(0);    // terminate the program
    FlashWriteClose();
}
if(Option.profile){                                             // (its counters are made at RUN, from the heap)
    firststmt= (char *)ProgMemory;
    nextstmt = (char *)ProgMemory;
}

if(_excep_code == WATCHDOG_TIMEOUT) {
    WatchdogSet = true;                                 // remember if it was a watchdog timeout
    MMPrintString("\r\n\nWatchdog timeout\r\n");
}
if(_excep_code == SCREWUP_TIMEOUT) {
    MMPrintString("\r\n\nCommand timeout\r\n");
}
if(_excep_code == RESTART_HEAP) {
    MMPrintString("\r\n\nError: Heap Overrun\r\n");
}

CloseAllFiles();
LibBoot();                                                          // the flash library checked, and attached (Library.c)
MouseOptionStart();                                                 // OPTION MOUSE 0: the PS/2 mouse started (UiMouse.c)
while ((i = getConsole()) != -1){;} //clear anything in console
MMAbort = false;                                                    // (and a Ctrl-C typed during start-up, with the rest)
if(setjmp(mark) != 0) {
	  ConsoleRedirect = 0;                                          // LIST ALL #n etc cut short, or FILES #n's end: the prompt
	                                                                // is the console's (the PicoMite's)
	  ThreadsStopped();                                             // (after an error or Ctrl-C: where each thread was)
	  int hadthreads = ThreadsEnd();                                // the program's threads end with it (Thread.c): this is
	                                                                // the main stack, whichever thread stopped the program
	  { extern void WebScanStop(void); WebScanStop(); }             // (a WEB SCAN that was cut short: net/picomite/WiFi.c)
	  SerUSBPutS("\033[?25h");
	  SerUSBPutS("\033[37m");
	  SerUSBPutS("\033[m");
//  	  SerUSBPutS("\033[20h");
	  sendCRLF = CRLFDefault();
	  if(MMerrno != 0) {                                            // a program stopped by an error: the stepper to a safe state
		  extern void stepper_abort_to_safe_state_on_error(void);   // (motion stopped, drivers off, buffer cleared, position
		  stepper_abort_to_safe_state_on_error();                   // unknown; the tick and the axes kept), as the PicoMite's
	  }                                                             // do_end
	  FontTable[0]=(unsigned char *)font1;
	  FontTable[1]=(unsigned char *)Misc_12x20_LE;
	  FontTable[2]=(unsigned char *)Hom_16x24_LE;
	  LoadedFontEnd();                                              // (LOAD FONT's font 8, if that is the prompt's: Draw.c)
	  LoadOptions();
	  EscapeOff = ExplicitOff = 0;                                  // (nor what an argument had turned off for itself: it
	                                                                // ended in an error or a Ctrl-C, and stayed so in every RUN)
	  OptionErrorSkip = 0;                                          // the prompt has no ON ERROR (IGNORE or RESTART) of the program's
	  RunStarting = 0;                                              // (a RUN that stopped before its program's first line)
	  ExecDepth = 0;                                                // (left by the ExecuteProgram calls the jump came out of)
	  CMM1 = false;
	  optionangle=1.0;
	  optiony=0;
	  clearrepeat();
	  FreeMemorySafe((void *)&PageTable[WPN].address);
	  FreeMemorySafe((void *)&PageTable[BPN].address);
	  if(CurrentlyPlaying != P_NOTHING)CloseAudio(1);
	  FrameInterrupt=NULL;
	  OnKeyOff();                                                   // ON KEY k: left armed, the prompt swallowed key k (issue #8)
	  FastTickStop();                                               // SETTICK FAST's TIM13 (END, an error, Ctrl-C: up to 50 kHz on at the prompt)
	  GifClose();                                                   // an animated GIF ends with its program
	  deferredcopy=0;
	  if((Option.Console & 1) && !ConsoleUartUp){                    // (the console's UART runs on under OPTION CONSOLE SCREEN:
		  SerialClose(Option.ConsolePort);                       // only stopped when a program opened its port)
		  start_console();
	  }
	  OptionConsole=Option.Console;
	  PicoTempEnd();                                                 // a program's own OPTION PICOMITE goes with it
	  if(PicoActive && PicoFlavour() != PICO_NONE) PicoModeEnd();     // (OPTION PICOMITE: the program's mode stays, PicoMode.c; a
	                                                                 // mode the program's own gave goes, as the option has)
	  else DefaultModeSet(0, 0);                                      // (OPTION DEFAULT MODE's mode, depth and font: ltdc.c)
	  WritePage=ReadPage=0;
	  if(CurrentY<0)CurrentY=0;
	  if(errpos){
		  hidecursor(0);
		  cursorenable=0;
		  FreeMemorySafe((void *)&cursorsave);
	      CloseAllFiles();
		  ShortScroll=Option.showstatus;
		  MMPrintString(errstring);
		  while(ConsoleTxBufHead != ConsoleTxBufTail){};
	      mymemset(inpbuf,0,STRINGSIZE);
	  }
	  errpos=0;
	  errstring[0]=0;
	  MMPrintString("\r\n");
	  ThreadsStoppedShow();                                         // where each thread was (Thread.c)
    // we got here via a long jump which means an error or CTRL-C or the program wants to exit to the command prompt
    // Where CONTINUE goes on: the program's place. A command typed at the prompt comes here too (an error in it, LIST, FILES),
    // whose place is in the prompt's own line: it leaves the program's. A line of EXECUTE's that stopped the program cannot go on
    if(!ErrorInPrompt) {
        if(RBInImage(nextstmt)) {
            ContinuePoint = nextstmt;
            ContinueLocalIndex = LocalIndex;                    // (and the level it goes on at: in a SUB, its own)
            ContinueLine = CurrentLinePtr;
            for(int k = LiveCalls; k < gosubindex; k++)
                if(gosubstack[k] == NULL) ContinuePoint = NULL; // (in a FUNCTION: the statement that called it is gone, and
                                                                // the program ended at its END FUNCTION)
            if(ProgMemory != ProgFlash) ContinuePoint = NULL;   // (nor a flash slot's program: ProgMemory goes back to
                                                                // program memory, ImageSlots.c)
        } else if(CurrentLinePtr) ContinuePoint = NULL;
        if(hadthreads) ContinuePoint = NULL;                    // (nor a program that had threads: their stacks have gone)
    }
    SlotProgramLeave();
    *tknbuf = 0;                                                // we do not want to run whatever is in the token buffer
    {   // a call whose arguments were being processed (a CTRL-C in them) is gone: a later error must not free its block
        extern uint32_t DefinedSubFunMem;
        DefinedSubFunMem = 0;
    }
} else {
	MarkSet = true;                                                 // (a longjmp comes back through the branch above)
	{   // the clocks (OPTION DS3231 ON: a sensible time in either goes into the other, MM_Misc.c) and the first start's
	    // questions, before MM.STARTUP and AUTORUN: they came after them, so not until an AUTORUN program had ended,
	    // and the time was asked for although the DS3231 had it
	    int asktime = ClockStart(clockreset);
	    if(asktime || (optionsreset && keptkb < 0)) firstinit(asktime, optionsreset && keptkb < 0);
	}
	if(_excep_code == RESTART_NOAUTORUN) ProgramKeepRestore();      // an option's restart: the program back from the card
	int crashed = _excep_code == RESTART_CRASH && CrashStart();     // a crash's: OPTION AUTORUN off, or not (Loader.c)
	ClearProgram();
	PrepareProgram(true);
	_excep_cause = CAUSE_MMSTARTUP;
	if(FindSubFun("MM.STARTUP", 0) >= 0) {
	ExecuteProgram("MM.STARTUP\0");
	}
	{ extern void WebStart(void); WebStart(); }                      // OPTION RADIO, WIFI: the radio up, and the network being joined, which
	                                                                // is not waited for, as the PicoMite (Src/net)
	ClockBootNTP();                                                 // and, with OPTION TIMEZONE set, the clock by NTP once it has
	                                                                // joined (Clock.c)
	if(Option.Autorun && _excep_code != RESTART_NOAUTORUN && !crashed) {         // a program about to run has the clock right, if
		extern int WifiJoinNTP; extern void WifiJoinWait(int say);  // NTP is all it can come from
		if(WifiJoinNTP && ClockNtpWaits()) WifiJoinWait(1);
	}
	_excep_cause = CAUSE_NOTHING;
	CrashBootDone = 1;
	Crash.boots = 0;
	if(AutorunSlot() && _excep_code != RESTART_NOAUTORUN && !crashed) {          // OPTION AUTORUN n: flash slot n's program (the PicoMite's)
	  strcpy(inpbuf,"FLASH RUN ");
	  IntToStr(inpbuf + strlen(inpbuf), AutorunSlot(), 10);
	  strcat(inpbuf,"\r\n");
	  tokenise(true);
	  executerun=1;
	  ExecuteProgram(tknbuf);
	  if(executerun)ImpliedEnd();
	}
	// OPTION AUTORUN ON: A:/AUTORUN.BAS, as program memory (the SDRAM's) is empty after a power up or a reset (V8)
	if(Option.Autorun && !AutorunSlot() && _excep_code != RESTART_NOAUTORUN && !crashed) {
	  FRESULT fr;
	  FILINFO fno;
	  OptionFileErrorAbort = 0;
	  if(InitSDCard()) { //make sure the SDcard is there
		  fr = f_stat("AUTORUN.BAS", &fno); //check for the file in the current directory
		  if(fr == FR_OK){ // file was not in the current directory so insert the path
			  FileLoadProgram("AUTORUN.BAS",0);
			  strcpy(inpbuf,"RUN\r\n");
			  tokenise(true);                                             // turn into executable code
			  executerun=1;
			  ExecuteProgram(tknbuf);                                     // execute the line straight away
			  if(executerun)ImpliedEnd();                               // a program without END is cleaned up as from the prompt (Gerry's b14)
		  }
	  }
	  OptionFileErrorAbort = 1;
	  mymemset(inpbuf,0,STRINGSIZE);
	}
}
ClockCheck();
if(Option.sleep)SleepTimer=Option.sleep*1000*60;
  /* USER CODE END 2 */
 

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  executerun=0;
	  SlotProgramLeave();                                          // (the prompt is program memory's: a flash slot's program
	                                                               // ends through cleanend, which does this too)
	  ShortScroll=Option.showstatus;
	  if(Option.showstatus && (OptionConsole & 2)) {              // the prompt is never on the status line (its row, the last),
		  int top = ConsoleVRes() - 2 * gui_font_height;          // however the command or program left the cursor: a program's
		  if(CurrentY > top) {                                    // newlines scroll the whole screen, and END's newline (the
			  ShortScroll = 0;                                    // landing's, below setjmp(mark)) then put the prompt on the
			  ScrollLCD(CurrentY - top, 1);                       // status line from the row above it. The whole screen up, the
			  CurrentY = top;                                     // status line's row cleared with it (PrintStatus redraws it)
			  ShortScroll = Option.showstatus;
		  }
	  }
	  MMAbort = false;
      BreakKey = BREAK_KEY;
      EchoOption = true;
      // (the locals an error or a break left in a SUB or FUNCTION stay, for CONTINUE: a call typed here clears them,
      // DefinedSubFun)
      ThreadsEnd();                                               // (threads live while a program runs: none at the prompt)
      LocalIndex = 0;                                             // this should not be needed but it ensures that all space will be cleared
      ClearTempMemory();                                           // clear temp string space (might have been used by the prompt)
      CurrentLinePtr = NULL;                                      // do not use the line number in error reporting
      nextstmt = tknbuf;                                          // (a Ctrl-C at the prompt comes to the landing with it)
      LiveFromHere();                                             // (ERASE and REDIM: the program's calls are over)
      if(MMCharPos > 1) MMPrintString("\r\n");                    // prompt should be on a new line
      if(StackLow) {                                              // the stack reached its last 1K above its floor since
          char sbuf[96];                                          // the last prompt (StackNearLimit, MMBasic.c): the
          sprintf(sbuf, "Warning: the stack came within %d bytes of its limit, at depth %d\r\n", (int)(StackLow - StackFloor), StackLowDepth);
          MMPrintString(sbuf);                                    // PicoMite's warning
          StackLow = 0;
      }
        while(Option.PIN && !IgnorePIN) {
          _excep_code = PIN_RESTART;
          if(Option.PIN == 99999999)                              // 99999999 is permanent lockdown
              MMPrintString("Console locked, press enter to restart: ");
          else
              MMPrintString("Enter PIN or 0 to restart: ");
          MMgetline(0, inpbuf);
          if(Option.PIN == 99999999) SoftReset();
          if(*inpbuf != 0) {
        	  MM_Delay(50);  ;
              i = atoi(inpbuf);
              if(i == 0) SoftReset();
              if(i == Option.PIN) {
                  IgnorePIN = true;
                  break;
              }
          }
      }
      _excep_code = 0;
      PrepareProgram(false);
      fm_active = 0;                                              // (FM is not open at the prompt: an error may have ended it)
      UiMouseEnd();                                               // (nor is EDIT: their mouse, pointer and a terminal's clicks off)
      if((fm_program_launched_from_fm || fm_relaunch_status_valid) && !*EndLine) {   // a program FM ran has ended (or
          fm_program_launched_from_fm = 0;                        // stopped with an error): FM again (FileManager.c, the
          strcpy(EndLine, "FM");                                  // PicoMite's). (FM's RUN "file" is EndLine until it runs.)
      }
      OSK_OnPromptIdle();                                         // the on-screen keyboard at the prompt (OSK.c, the PicoMite's)
      if(*EndLine) {                                              // END cmd$: the command the program ended with, as if typed
          strcpy(inpbuf, EndLine);
          *EndLine = 0;
      } else {
          if(!ErrorInPrompt && FindSubFun("MM.PROMPT", 0) >= 0) {
              PromptSub();
          } else {
              if(ErrorInPrompt) PromptSubOver();              // (it ended in an error, or with END)
              MMPrintString("> ");                            // print the prompt
          }
          *inpbuf = 0;                                            // (a number MM.PROMPT printed, or the PIN: the line begins empty)
          EditInputLine();
//	      MMPrintString(inpbuf);PRet();
          InsertLastcmd(inpbuf);                                  // save in case we want to edit it later
      }
      //MMgetline(0, inpbuf);                                       // get the input
      if(!*inpbuf) continue;                                      // ignore an empty line
      i=0;
	  int toggle=0;
	  char *p=inpbuf;
	  skipspace(p);

	  if(strlen(p) == 2 && p[1] == ':' && (toupper(*p) == 'A' || toupper(*p) == 'B' || toupper(*p) == 'C')) {   // A:, B: or C: alone: DRIVE (the PicoMite's)
		  char d = toupper(*p);
		  strcpy(p, "DRIVE \"A:\"");
		  p[7] = d;
	  }
	  if(*p=='*'){ //shortform RUN command so convert to a normal version
		  // *name [text] is RUN "name",text and *"a name" [text] is RUN "a name",text (the quoted name was split at its
		  // first space: RUN ""a",name"); * followed by a space is RUN text. The text is MM.CMDLINE$, as typed
		  char tmp[STRINGSIZE + 8], *s = p + 1, *e;
		  if(*s == ' ' || *s == 0) {                                   // no name: the program in memory
			  strcpy(tmp, "RUN ");
			  skipspace(s);
		  } else {
			  if(*s == '"') {
				  if((e = strchr(s + 1, '"')) == NULL) error("Unterminated string");
				  e++;
				  strcpy(tmp, "RUN ");
				  strncat(tmp, s, e - s);
			  } else {
				  for(e = s; *e && *e != ' '; e++);
				  strcpy(tmp, "RUN \"");
				  strncat(tmp, s, e - s);
				  strcat(tmp, "\"");
			  }
			  s = e;
			  skipspace(s);
			  if(*s && PicoFlavour() == PICO_NONE) strcat(tmp, ",");
		  }
		  if(*s && PicoFlavour() != PICO_NONE) {                      // the PicoMite's RUN takes a string: the text as one
			  char *d;
			  strcat(tmp, ",\"");
			  for(d = tmp + strlen(tmp); *s; s++) {
				  if(d - tmp > MAXSTRLEN) error("Line is too long");
				  if(*s == '"') { strcpy(d, "\"+CHR$(34)+\""); d += strlen(d); }
				  else *d++ = *s;
			  }
			  *d++ = '"';
			  *d = 0;
		  }
		  if(strlen(tmp) + strlen(s) > MAXSTRLEN) error("Line is too long");
		  strcat(tmp, s);
		  strcpy(p, tmp);
	  }

	  if(toupper(p[0])=='R' && toupper(p[1])=='U' && toupper(p[2])=='N' && (strlen(p)==3 || p[3]==' ')){
		  char *q, *s;
		  char fn[FF_MAX_LFN + 6];                                  // the quote, a name of up to 127 and ".BAS"
		  FRESULT fr;
		  FILINFO fno;
		  executerun=1;
	      if(!strchr(p,'\"')){
	    	  if(strlen(p)>3){
	    		  PutRunToken(p, p[4] != ',' || PicoFlavour() != PICO_NONE ? 4 : 5);   // the RUN token in place of "RUN " (or "RUN ,")
				  strcpy(tknbuf,inpbuf);
				  memset(tknbuf + strlen(tknbuf), 0, 3);          // ended as tokenise ends a line: RUN of a .app returns
	    	  } else {
	    		  tokenise(true);                                             // turn into executable code
	    	  }
	      } else {
		      PutRunToken(p, 4);                              // the RUN token in place of "RUN "
			  q = strchr(p,'\"');
			  if(PicoFlavour() != PICO_NONE) {                        // (the first quote is the file's only when it comes first)
				  char *t = p + sizeof(CommandToken);
				  skipspace(t);
				  if(q != t) q = NULL;
			  }
			  if(q != 0){
				  char qq[FF_MAX_LFN]={0};
				  if((s=strchr(&q[1],'\"')) != 0)*s=0;
				  else error("Syntax");
				  if(strlen(q) >= FF_MAX_LFN + 1) { PathTooLong(1); return 0; }   // (copied unchecked: #22)
				  strcpy(fn,q);
				  if(strchr(fn, '.') == NULL){
					  strcat(fn, ".BAS");
				  }
				  if(!InitSDCard()) return 0; //make sure the SDcard is there
				  getfullfilepath(&fn[1],qq);
				  fr = f_stat(qq, &fno); //check for the file in the current directory
				  *s='\"';
				  if(fr != FR_OK || (fno.fattrib & AM_DIR)){ // file was not in the current directory so insert the path
					  if(strlen(p) + strlen((char *)Option.path) >= STRINGSIZE) { PathTooLong(0); return 0; }   // (#22)
					  int slen=strlen(p) - (uint32_t)p + (uint32_t)&q[1];
					  memmove(&q[1+strlen((char *)Option.path)],&q[1],slen+1);
					  memcpy(&q[1],(char *)Option.path,strlen((char *)Option.path));
				  }
			  }
			  strcpy(tknbuf,inpbuf);
			  memset(tknbuf + strlen(tknbuf), 0, 3);              // (as above)
	      }
	  } else {
		  if(toupper(p[0])=='L' && toupper(p[1])=='S' && (strlen(p)==2 || p[2]==32)){
			  memmove(&p[10], &p[2], strlen(p)-2);
			  p[0]='L';			  p[1]='I';			  p[2]='S';			  p[3]='T';			  p[4]=' ';
			  p[5]='F';			  p[6]='I';			  p[7]='L';			  p[8]='E';			  p[9]='S';
		  }
		  for(i = 0; inpbuf[i]; i++) if(inpbuf[i] == 34) toggle = !toggle;
		  if(toggle)error("Unterminated string");
		  ProgramLineUpper(inpbuf, strlen(inpbuf), 0);              // capitals, but for strings and RUN's text (FileIO.c)
		  tokenise(true); // turn into executable code
	  }
	  if(ShortScroll){
		int ch = ConsoleVRes();                                     // (the status line: above the on-screen keyboard)
		DrawRectangle(0, ch-gui_font_height, maxW - 1, ch - 1, gui_bcolour);
	  }
	  if(setjmp(run) != 0) {
		  executerun=1;
	  }
	  PrepareProgram(false);
      CurrentLinePtr=0;
      ExecuteProgram(tknbuf);                                     // execute the line straight away
	  if(executerun)ImpliedEnd();
  	  if(Option.showstatus && CurrentY >= maxH-(gui_font_height*2)-1){
		  MX470PutS("\r\n",WHITE,BLACK);
		  CurrentY= maxH-(gui_font_height*2);
		  ShortScroll=Option.showstatus;
  	  }
  	  sendCRLF = CRLFDefault();
  	  PrintScreenOn = PrintScreenPending = 0;                         // OPTION PRINTSCREEN ends with the program
      if(Option.showstatus)PrintStatus(1);
      mymemset(inpbuf,0,STRINGSIZE);
  }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    {
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Supply configuration update enable 
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);
  /** Configure the main internal regulator output voltage
  */
  if(HAL_GetREVID()==0x1003)__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  else __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
  /** Configure LSE Drive Capability
  */
  __HAL_RCC_BKPRAM_CLK_ENABLE();
  HAL_PWREx_EnableBkUpReg();
  HAL_PWR_EnableBkUpAccess();

  /* The 8 MHz crystal first. One that does not start (the sdio branch's test rig, a CoreH743I whose HSE never became
     ready, 11 Dec 2026) left the PLLs off and the CPU on the HSI's 64 MHz: USART1, the console, is on PLL2 and said
     nothing, and the LTDC with no pixel clock stalled the bus at its first register. So: the HSI divided by 8, the
     same 8 MHz reference, and every PLL as it would have been (PllRefDiv, ltdc.c's PLL3_Config too) */
  /* HSERDY by itself is no proof of a clock: on a Generation 1 whose crystal makes no cycles at all the video's edges,
     about 46 kHz on PH0, set it, it stayed set through a reset (with HSEON clear), and the start then hung with no
     console and no warning (17 Dec 2026). So PLL1 has to lock to the HSE as well, which a working clock always does */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = (MAINCLOCKSPEED>>2);
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 20;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    __HAL_RCC_PLL_DISABLE();                                        // (its source can only be changed with it off)
    __HAL_RCC_HSE_CONFIG(RCC_HSE_OFF);
    HseFailed = 1;
    PllRefDiv = 8;
  }
  RCC_OscInitStruct = (RCC_OscInitTypeDef){0};
  /** Macro to configure the PLL clock source
  */
  __HAL_RCC_PLL_PLLSOURCE_CONFIG(HseFailed ? RCC_PLLSOURCE_HSI : RCC_PLLSOURCE_HSE);
  /** Initializes the CPU, AHB and APB busses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48|RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI
                              |(HseFailed ? 0 : RCC_OSCILLATORTYPE_HSE)|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = HseFailed ? RCC_HSE_OFF : RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = HseFailed ? RCC_PLLSOURCE_HSI : RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = PllRefDiv;
  RCC_OscInitStruct.PLL.PLLN = (MAINCLOCKSPEED>>2);
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 20;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Initializes the CPU, AHB and APB busses clocks 
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, (HAL_GetREVID()==0x1003 ? FLASH_LATENCY_2:FLASH_LATENCY_2)) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_RTC|RCC_PERIPHCLK_LTDC
                              |RCC_PERIPHCLK_USART2|RCC_PERIPHCLK_UART4
                              |RCC_PERIPHCLK_USART1|RCC_PERIPHCLK_RNG
                              |RCC_PERIPHCLK_SPI3|RCC_PERIPHCLK_SPI1
                              |RCC_PERIPHCLK_SPI2|RCC_PERIPHCLK_I2C2
                              |RCC_PERIPHCLK_ADC|RCC_PERIPHCLK_I2C1
                              |RCC_PERIPHCLK_I2C4|RCC_PERIPHCLK_USB
                              |RCC_PERIPHCLK_FMC|RCC_PERIPHCLK_CKPER;
  PeriphClkInitStruct.PLL2.PLL2M = PllRefDiv;
  PeriphClkInitStruct.PLL2.PLL2N = (HAL_GetREVID()!=0x1003 && G1Hardware==0? 120:100);
  PeriphClkInitStruct.PLL2.PLL2P = 16;
  PeriphClkInitStruct.PLL2.PLL2Q = 16;
  PeriphClkInitStruct.PLL2.PLL2R = 4;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_3;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;

  PeriphClkInitStruct.PLL3.PLL3M = PllRefDiv;
  PeriphClkInitStruct.PLL3.PLL3N = 100;
  PeriphClkInitStruct.PLL3.PLL3P = 20;
  PeriphClkInitStruct.PLL3.PLL3Q = 20;
  PeriphClkInitStruct.PLL3.PLL3R = 20;
  PeriphClkInitStruct.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_3;
  PeriphClkInitStruct.PLL3.PLL3VCOSEL = RCC_PLL3VCOWIDE;
  PeriphClkInitStruct.PLL3.PLL3FRACN = 0;

  PeriphClkInitStruct.FmcClockSelection = RCC_FMCCLKSOURCE_PLL2;
  // SPI1-3's kernel clock: PLL1Q, 48 MHz (40 on a G1). The HSI's 64 MHz (199ba1d) put the Wi-Fi module's SPI2 at
  // 32 MHz, but also OPTION SD TIMING FAST's SPI3 at 32 MHz, over an SD card's 25 MHz: Peter, 28 Nov 2026, the Wi-Fi
  // back to 24 MHz (20 on a G1) on the add-on module, the card at 24 MHz (20) as before. A G3 V1.2's on-board
  // module is on SPI6, with a clock of its own (Src/net/cyw43_bus_cmm2.c). SPI.c divides this clock as it is.
  PeriphClkInitStruct.CkperClockSelection = RCC_CLKPSOURCE_HSI;
  PeriphClkInitStruct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL;
  PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_PLL2;
  PeriphClkInitStruct.Usart16ClockSelection = RCC_USART16CLKSOURCE_PLL2;
  PeriphClkInitStruct.RngClockSelection = RCC_RNGCLKSOURCE_HSI48;
  PeriphClkInitStruct.I2c123ClockSelection = RCC_I2C123CLKSOURCE_HSI;
  PeriphClkInitStruct.UsbClockSelection = MAINCLOCKSPEED == 480 ? RCC_USBCLKSOURCE_PLL : RCC_USBCLKSOURCE_HSI48;   // (see below)
  PeriphClkInitStruct.I2c4ClockSelection = RCC_I2C4CLKSOURCE_HSI;
  PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_PLL2;
  PeriphClkInitStruct.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  // (the G1 put HSI, the 64 MHz RC oscillator, out on MCO1, PA8, with nothing using it: a clock unrelated to the
  // video's beside it; removed, Peter, 23 Oct 2026)
  /** Enable USB Voltage detector 
  */
  HAL_PWREx_EnableUSBVoltageDetector();
  /* USB's 48 MHz. PLL1Q is exactly that from the crystal when the CPU is at 480 MHz. At 400 MHz it is 40, so a G1 has HSI48, an RC
     oscillator, which left to itself ran 0.94% fast on a G2 and 0.29% slow on a G1, where full speed allows 0.25%: a forgiving device
     or a hub, which times the signal again, did not show it, but a PicoMite straight in the socket failed its transfers (6 Nov 2026).
     The CRS trims it from the RTC's crystal, here at the start only, and is then stopped. Left running it kept moving the trim: the
     average was right but the clock swung, and a CH340 through a hub lost most of its replies and then stopped answering, where with
     the trim frozen it answered 30 of 30. LSE / 32 is 1024 Hz, the rate the CRS is made for, and 46875 periods of 48 MHz exactly: FELIM
     stays the default. With no crystal running there is no sync, and the trim stays as it was. */
  if (MAINCLOCKSPEED != 480) {
    RCC_CRSInitTypeDef crs = {0};
    __HAL_RCC_CRS_CLK_ENABLE();
    crs.Prescaler = RCC_CRS_SYNC_DIV32;
    crs.Source = RCC_CRS_SYNC_SOURCE_LSE;
    crs.Polarity = RCC_CRS_SYNC_POLARITY_RISING;
    crs.ReloadValue = 46874;
    crs.ErrorLimitValue = RCC_CRS_ERRORLIMIT_DEFAULT;
    crs.HSI48CalibrationValue = RCC_CRS_HSI48CALIBRATION_DEFAULT;
    HAL_RCCEx_CRSConfig(&crs);
    HAL_Delay(30);                      // a correction each ms, and from the middle it is a few steps away
    CRS->CR &= ~(CRS_CR_AUTOTRIMEN | CRS_CR_CEN);
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */
  /** Common config 
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV6;
  hadc1.Init.Resolution = ADC_RESOLUTION_16B;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.LeftBitShift = ADC_LEFTBITSHIFT_NONE;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure the ADC multi-mode 
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Regular Channel 
  */
  sConfig.Channel = ADC_CHANNEL_11;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief ADC2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC2_Init(void)
{

  /* USER CODE BEGIN ADC2_Init 0 */

  /* USER CODE END ADC2_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC2_Init 1 */

  /* USER CODE END ADC2_Init 1 */
  /** Common config 
  */
  hadc2.Instance = ADC2;
  hadc2.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV6;
  hadc2.Init.Resolution = ADC_RESOLUTION_16B;
  hadc2.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc2.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc2.Init.LowPowerAutoWait = DISABLE;
  hadc2.Init.ContinuousConvMode = DISABLE;
  hadc2.Init.NbrOfConversion = 1;
  hadc2.Init.DiscontinuousConvMode = DISABLE;
  hadc2.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc2.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc2.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;
  hadc2.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc2.Init.LeftBitShift = ADC_LEFTBITSHIFT_NONE;
  hadc2.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc2) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Regular Channel 
  */
  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN ADC2_Init 2 */

  /* USER CODE END ADC2_Init 2 */

}

/**
  * @brief ADC3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC3_Init(void)
{

  /* USER CODE BEGIN ADC3_Init 0 */

  /* USER CODE END ADC3_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC3_Init 1 */

  /* USER CODE END ADC3_Init 1 */
  /** Common config 
  */
  hadc3.Instance = ADC3;
  hadc3.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV6;
  hadc3.Init.Resolution = ADC_RESOLUTION_16B;
  hadc3.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc3.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc3.Init.LowPowerAutoWait = DISABLE;
  hadc3.Init.ContinuousConvMode = DISABLE;
  hadc3.Init.NbrOfConversion = 1;
  hadc3.Init.DiscontinuousConvMode = DISABLE;
  hadc3.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc3.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc3.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;
  hadc3.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc3.Init.LeftBitShift = ADC_LEFTBITSHIFT_NONE;
  hadc3.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc3) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Regular Channel 
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN ADC3_Init 2 */

  /* USER CODE END ADC3_Init 2 */

}

/**
  * @brief DAC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC1_Init(void)
{

  /* USER CODE BEGIN DAC1_Init 0 */

  /* USER CODE END DAC1_Init 0 */

  DAC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN DAC1_Init 1 */

  /* USER CODE END DAC1_Init 1 */
  /** DAC Initialization 
  */
  hdac1.Instance = DAC1;
  if (HAL_DAC_Init(&hdac1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** DAC channel OUT1 config 
  */
  sConfig.DAC_SampleAndHold = DAC_SAMPLEANDHOLD_DISABLE;
  sConfig.DAC_Trigger = DAC_TRIGGER_NONE;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_ENABLE;
  sConfig.DAC_UserTrimming = DAC_TRIMMING_FACTORY;
  if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** DAC channel OUT2 config 
  */
  sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_ENABLE;
  if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_2) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN DAC1_Init 2 */

  /* USER CODE END DAC1_Init 2 */

}

/**
  * @brief DMA2D Initialization Function
  * @param None
  * @retval None
  */
/*static void MX_DMA2D_Init(void)
{

  // USER CODE BEGIN DMA2D_Init 0

  // USER CODE END DMA2D_Init 0

  // USER CODE BEGIN DMA2D_Init 1

  // USER CODE END DMA2D_Init 1
  hdma2d.Instance = DMA2D;
  hdma2d.Init.Mode = DMA2D_M2M;
  hdma2d.Init.ColorMode = DMA2D_OUTPUT_ARGB8888;
  hdma2d.Init.OutputOffset = 0;
  hdma2d.Init.BytesSwap = DMA2D_BYTES_REGULAR;
  hdma2d.Init.LineOffsetMode = DMA2D_LOM_PIXELS;
  hdma2d.LayerCfg[1].InputOffset = 0;
  hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_ARGB8888;
  hdma2d.LayerCfg[1].AlphaMode = DMA2D_NO_MODIF_ALPHA;
  hdma2d.LayerCfg[1].InputAlpha = 0;
  hdma2d.LayerCfg[1].AlphaInverted = DMA2D_REGULAR_ALPHA;
  hdma2d.LayerCfg[1].RedBlueSwap = DMA2D_RB_REGULAR;
  hdma2d.LayerCfg[1].ChromaSubSampling = DMA2D_NO_CSS;
  if (HAL_DMA2D_Init(&hdma2d) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_DMA2D_ConfigLayer(&hdma2d, 1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  // USER CODE BEGIN DMA2D_Init 2

  // USER CODE END DMA2D_Init 2

}*/

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x10707DBC;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Analogue filter 
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Digital filter 
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = 0x10707DBC;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Analogue filter 
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Digital filter 
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief I2C4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C4_Init(void)
{

  /* USER CODE BEGIN I2C4_Init 0 */

  /* USER CODE END I2C4_Init 0 */

  /* USER CODE BEGIN I2C4_Init 1 */

  /* USER CODE END I2C4_Init 1 */
  hi2c4.Instance = I2C4;
  hi2c4.Init.Timing = 0x10707DBC;
  hi2c4.Init.OwnAddress1 = 0;
  hi2c4.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c4.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c4.Init.OwnAddress2 = 0;
  hi2c4.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c4.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c4.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c4) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Analogue filter 
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c4, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /** Configure Digital filter 
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c4, 0) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN I2C4_Init 2 */

  /* USER CODE END I2C4_Init 2 */

}

/**
  * @brief LTDC Initialization Function
  * @param None
  * @retval None
  */
static void MX_LTDC_Init(void)
{

  /* USER CODE BEGIN LTDC_Init 0 */

  /* USER CODE END LTDC_Init 0 */

  LTDC_LayerCfgTypeDef pLayerCfg = {0};

  /* USER CODE BEGIN LTDC_Init 1 */

  /* USER CODE END LTDC_Init 1 */
  hltdc.Instance = LTDC;
  hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AH;
  hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AH;
  hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
  hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
  hltdc.Init.HorizontalSync = 127;
  hltdc.Init.VerticalSync = 3;
  hltdc.Init.AccumulatedHBP = 215;
  hltdc.Init.AccumulatedVBP = 26;
  hltdc.Init.AccumulatedActiveW = 1015;
  hltdc.Init.AccumulatedActiveH = 626;
  hltdc.Init.TotalWidth = 1055;
  hltdc.Init.TotalHeigh = 627;
  hltdc.Init.Backcolor.Blue = 0;
  hltdc.Init.Backcolor.Green = 0;
  hltdc.Init.Backcolor.Red = 0;
  if (HAL_LTDC_Init(&hltdc) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  pLayerCfg.WindowX0 = 0;
  pLayerCfg.WindowX1 = 800;
  pLayerCfg.WindowY0 = 0;
  pLayerCfg.WindowY1 = 600;
  pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_L8;
  pLayerCfg.Alpha = 255;
  pLayerCfg.Alpha0 = 255;
  pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
  pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
  pLayerCfg.FBStartAdress = 0x24000000;
  pLayerCfg.ImageWidth = 800;
  pLayerCfg.ImageHeight = 600;
  pLayerCfg.Backcolor.Blue = 0;
  pLayerCfg.Backcolor.Green = 0;
  pLayerCfg.Backcolor.Red = 0;
  if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, 0) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN LTDC_Init 2 */

  /* USER CODE END LTDC_Init 2 */

}

/**
  * @brief RNG Initialization Function
  * @param None
  * @retval None
  */
static void MX_RNG_Init(void)
{

  /* USER CODE BEGIN RNG_Init 0 */

  /* USER CODE END RNG_Init 0 */

  /* USER CODE BEGIN RNG_Init 1 */

  /* USER CODE END RNG_Init 1 */
  hrng.Instance = RNG;
  hrng.Init.ClockErrorDetection = RNG_CED_ENABLE;
  if (HAL_RNG_Init(&hrng) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN RNG_Init 2 */

  /* USER CODE END RNG_Init 2 */

}

/**
  * @brief RTC Initialization Function
  * @param None
  * @retval None
  */
/* RTC init function */
static int MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */
	int resetclock=0;
  /* USER CODE END RTC_Init 0 */

  RTC_TimeTypeDef sTime;
  RTC_DateTypeDef sDate;

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */

    /**Initialize RTC Only
    */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv = 7;
  hrtc.Init.SynchPrediv = 4095;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  hrtc.Init.OutPutRemap = RTC_OUTPUT_REMAP_NONE;
  /* USER CODE BEGIN RTC_Init 2 */
  if (HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
  {
	  SystemError=1;Error_Handler();
  }

  if (HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK)
  {
	  SystemError=1;Error_Handler();
  }
//  RtcGetTime();
  if(sDate.Year<18 || sTime.Hours>23 || sTime.Minutes>59){
  /* USER CODE END RTC_Init 2 */

    /**Initialize RTC and set the Time and Date
    */
	  if (HAL_RTC_Init(&hrtc) != HAL_OK)
	  {
		  SystemError=1;Error_Handler();
	  }
	  sTime.Hours = 0;
	  sTime.Minutes = 0;
	  sTime.Seconds = 0;
	  sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
	  sTime.StoreOperation = RTC_STOREOPERATION_RESET;
	  if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
	  {
		  SystemError=1;Error_Handler();
	  }
	  /* USER CODE BEGIN RTC_Init 3 */

	  /* USER CODE END RTC_Init 3 */

	  sDate.WeekDay = RTC_WEEKDAY_MONDAY;
	  sDate.Month = RTC_MONTH_JANUARY;
	  sDate.Date = 1;
	  sDate.Year = 0;

	  if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK)
	  {
		  SystemError=1;Error_Handler();
	  }
  /* USER CODE BEGIN RTC_Init 4 */
	  resetclock=1;
  }
  return resetclock;
  /* USER CODE END RTC_Init 4 */

}

/**
  * @brief FDCAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_FDCAN1_Init(void)
{

  /* USER CODE BEGIN FDCAN1_Init 0 */

  /* USER CODE END FDCAN1_Init 0 */

  /* USER CODE BEGIN FDCAN1_Init 1 */

  /* USER CODE END FDCAN1_Init 1 */
  hfdcan.Instance = FDCAN1;
  hfdcan.Init.FrameFormat = FDCAN_FRAME_CLASSIC;
  hfdcan.Init.Mode = FDCAN_MODE_NORMAL;
  hfdcan.Init.AutoRetransmission = DISABLE;
  hfdcan.Init.TransmitPause = DISABLE;
  hfdcan.Init.ProtocolException = DISABLE;
  hfdcan.Init.NominalPrescaler = 1;
  hfdcan.Init.NominalSyncJumpWidth = 1;
  hfdcan.Init.NominalTimeSeg1 = 2;
  hfdcan.Init.NominalTimeSeg2 = 2;
  hfdcan.Init.DataPrescaler = 1;
  hfdcan.Init.DataSyncJumpWidth = 1;
  hfdcan.Init.DataTimeSeg1 = 1;
  hfdcan.Init.DataTimeSeg2 = 1;
  hfdcan.Init.MessageRAMOffset = 0;
  hfdcan.Init.StdFiltersNbr = 0;
  hfdcan.Init.ExtFiltersNbr = 0;
  hfdcan.Init.RxFifo0ElmtsNbr = 0;
  hfdcan.Init.RxFifo0ElmtSize = FDCAN_DATA_BYTES_8;
  hfdcan.Init.RxFifo1ElmtsNbr = 0;
  hfdcan.Init.RxFifo1ElmtSize = FDCAN_DATA_BYTES_8;
  hfdcan.Init.RxBuffersNbr = 0;
  hfdcan.Init.RxBufferSize = FDCAN_DATA_BYTES_8;
  hfdcan.Init.TxEventsNbr = 0;
  hfdcan.Init.TxBuffersNbr = 0;
  hfdcan.Init.TxFifoQueueElmtsNbr = 0;
  hfdcan.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
  hfdcan.Init.TxElmtSize = FDCAN_DATA_BYTES_8;
  if (HAL_FDCAN_Init(&hfdcan) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN FDCAN1_Init 2 */

  /* USER CODE END FDCAN1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 0x0;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi1.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi1.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi1.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi1.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi1.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi1.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi1.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi1.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_ENABLE;
  hspi1.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 0x0;
  hspi2.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi2.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi2.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi2.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi2.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi2.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi2.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi2.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi2.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi2.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief SPI3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI3_Init(void)
{

  /* USER CODE BEGIN SPI3_Init 0 */

  /* USER CODE END SPI3_Init 0 */

  /* USER CODE BEGIN SPI3_Init 1 */

  /* USER CODE END SPI3_Init 1 */
  /* SPI3 parameter configuration*/
  hspi3.Instance = SPI3;
  hspi3.Init.Mode = SPI_MODE_MASTER;
  hspi3.Init.Direction = SPI_DIRECTION_2LINES;
  hspi3.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi3.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi3.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi3.Init.NSS = SPI_NSS_SOFT;
  hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;
  hspi3.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi3.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi3.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi3.Init.CRCPolynomial = 0x0;
  hspi3.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi3.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi3.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi3.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi3.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi3.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi3.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi3.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi3.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_ENABLE;
  hspi3.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi3) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN SPI3_Init 2 */

  /* USER CODE END SPI3_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 0xFFFFFFFF;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_ETRMODE2;
  sClockSourceConfig.ClockPolarity = TIM_CLOCKPOLARITY_NONINVERTED;
  sClockSourceConfig.ClockPrescaler = TIM_CLOCKPRESCALER_DIV1;
  sClockSourceConfig.ClockFilter = 0;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 2;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 0xFFFF;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 1249;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 1;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */

}

/**
  * @brief TIM5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM5_Init(void)
{

  /* USER CODE BEGIN TIM5_Init 0 */

  /* USER CODE END TIM5_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM5_Init 1 */

  /* USER CODE END TIM5_Init 1 */
  htim5.Instance = TIM5;
  htim5.Init.Prescaler = 0;
  htim5.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim5.Init.Period = 0xFFFFFFFF;
  htim5.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim5) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim5, &sClockSourceConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim5, &sMasterConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM5_Init 2 */
	HAL_TIM_Base_Start_IT(&htim5);
	  WriteCoreTimer(0);
	  FastTimer=0;

  /* USER CODE END TIM5_Init 2 */

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 0;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 0;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */

  /* USER CODE END TIM6_Init 2 */

}

/**
  * @brief TIM7 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM7_Init(void)
{

  /* USER CODE BEGIN TIM7_Init 0 */

  /* USER CODE END TIM7_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM7_Init 1 */

  /* USER CODE END TIM7_Init 1 */
  htim7.Instance = TIM7;
  htim7.Init.Prescaler = 0;
  htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim7.Init.Period = 0;
  htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim7) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim7, &sMasterConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM7_Init 2 */

  /* USER CODE END TIM7_Init 2 */

}

/**
  * @brief TIM8 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM8_Init(void)
{

  /* USER CODE BEGIN TIM8_Init 0 */

  /* USER CODE END TIM8_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM8_Init 1 */

  /* USER CODE END TIM8_Init 1 */
  htim8.Instance = TIM8;
  htim8.Init.Prescaler = 0;
  htim8.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim8.Init.Period = 0;
  htim8.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim8.Init.RepetitionCounter = 0;
  htim8.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim8) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim8, &sClockSourceConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim8) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim8, &sMasterConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim8, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim8, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim8, &sBreakDeadTimeConfig) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM8_Init 2 */

  /* USER CODE END TIM8_Init 2 */
  HAL_TIM_MspPostInit(&htim8);

}

/**
  * @brief TIM16 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM16_Init(void)
{

  /* USER CODE BEGIN TIM16_Init 0 */

  /* USER CODE END TIM16_Init 0 */

  /* USER CODE BEGIN TIM16_Init 1 */

  /* USER CODE END TIM16_Init 1 */
  htim16.Instance = TIM16;
  htim16.Init.Prescaler = 0;
  htim16.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim16.Init.Period = 49999;
  htim16.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim16.Init.RepetitionCounter = 0;
  htim16.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim16) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM16_Init 2 */
  htim16.Init.Prescaler = M40CLOCKSPEED;
  if (HAL_TIM_Base_Init(&htim16) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  HAL_TIM_Base_Start_IT(&htim16);
  /* USER CODE END TIM16_Init 2 */

}

/**
  * @brief TIM17 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM17_Init(void)
{

  /* USER CODE BEGIN TIM17_Init 0 */

  /* USER CODE END TIM17_Init 0 */

  /* USER CODE BEGIN TIM17_Init 1 */

  /* USER CODE END TIM17_Init 1 */
  htim17.Instance = TIM17;
  htim17.Init.Prescaler = 0;
  htim17.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim17.Init.Period = 0;
  htim17.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim17.Init.RepetitionCounter = 0;
  htim17.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim17) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN TIM17_Init 2 */

  /* USER CODE END TIM17_Init 2 */

}

/**
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 115200;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  huart4.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart4.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart4.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart4) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart4, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart4, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart4) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV2;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_EnableFifoMode(&huart1) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_RS485Ex_Init(&huart2, UART_DE_POLARITY_HIGH, 0, 0) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    SystemError=1;Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/* FMC initialization function */
static void MX_FMC_Init(void)
{

  /* USER CODE BEGIN FMC_Init 0 */

  /* USER CODE END FMC_Init 0 */

  FMC_SDRAM_TimingTypeDef SdramTiming = {0};

  /* USER CODE BEGIN FMC_Init 1 */

  /* USER CODE END FMC_Init 1 */

  /** Perform the SDRAM1 memory initialization sequence
  */
  hsdram1.Instance = FMC_SDRAM_DEVICE;
  /* hsdram1.Init */
  hsdram1.Init.SDBank = FMC_SDRAM_BANK2;
  hsdram1.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_8;
  hsdram1.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
  hsdram1.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;
  hsdram1.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
  hsdram1.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_3;
  hsdram1.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
  hsdram1.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;
  hsdram1.Init.ReadBurst = FMC_SDRAM_RBURST_ENABLE;
  hsdram1.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_1;
  /* SdramTiming */
  SdramTiming.LoadToActiveDelay = 2;
  SdramTiming.ExitSelfRefreshDelay = 7;
  SdramTiming.SelfRefreshTime = 4;
  SdramTiming.RowCycleDelay = 6;
  SdramTiming.WriteRecoveryTime = 2;
  SdramTiming.RPDelay = 2;
  SdramTiming.RCDDelay = 2;

  if (HAL_SDRAM_Init(&hsdram1, &SdramTiming) != HAL_OK)
  {
    Error_Handler( );
  }

  /* USER CODE BEGIN FMC_Init 2 */

  /* USER CODE END FMC_Init 2 */
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void USBearly(void){
	  GPIO_InitTypeDef GPIO_InitStruct = {0};
	  __HAL_RCC_GPIOA_CLK_ENABLE();
	  GPIO_InitStruct.Pin = GPIO_PIN_12 |  GPIO_PIN_11;
	  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}
// the straps: PF9 to ground on a G2 and a G3 (high on a G1), and PF6 to ground on a G3 V1.2 as well, whose RM2 Wi-Fi
// module is on the board (docs/G3_V1.2_Header_Plan.md); both pins are left analog with no pull afterwards
static int getVersion(void){
	  int j, k=1000;
	  __HAL_RCC_GPIOF_CLK_ENABLE();
	  GPIO_InitTypeDef GPIO_InitStruct = {0};
	  GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_9;
	  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	  GPIO_InitStruct.Pull = GPIO_PULLUP;
	  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
	  while(k--){
		  j = GPIOF->IDR & (GPIO_PIN_6 | GPIO_PIN_9);
	  }
	  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
	  GPIO_InitStruct.Pull = GPIO_NOPULL;
	  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
	  RM2OnBoard = (j == 0);
	  return (j & GPIO_PIN_9) != 0;
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOI_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();


  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(SD_LED_GPIO_Port, SD_LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  if(!SDIOcard) HAL_GPIO_WritePin(SD_CE_GPIO_Port, SD_CE_Pin, GPIO_PIN_SET);   // (PD2: CMD on SDMMC1)

  /*Configure GPIO pin : PE2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pins : PI8 PI3 */
  GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOI, &GPIO_InitStruct);

  /*Configure GPIO pin : SD_LED_Pin */
  GPIO_InitStruct.Pin = SD_LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(SD_LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : COUNT3_Pin COUNT4_Pin */
  GPIO_InitStruct.Pin = COUNT3_Pin|COUNT4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : SD_WP_Pin */
  GPIO_InitStruct.Pin = SD_WP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(SD_WP_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : Mouse_Pin */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*Configure GPIO pin : IR_Pin */
  GPIO_InitStruct.Pin = IR_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(IR_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : SD_CE_Pin */
  if(!SDIOcard) {                                                  // (PD2: CMD on SDMMC1, set up by sdio_init_pins)
  GPIO_InitStruct.Pin = SD_CE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(SD_CE_GPIO_Port, &GPIO_InitStruct);
  HAL_GPIO_WritePin(SD_CE_GPIO_Port, SD_CE_Pin, GPIO_PIN_SET);
  }
  /*Configure GPIO pin : SD_CD_Pin */
  GPIO_InitStruct.Pin = SD_CD_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(SD_CD_GPIO_Port, &GPIO_InitStruct);
  if(G1Hardware == 0) MS7210_ResetStart();                         // a G3's HDMI chip held in reset: PG3, which a G2 does
                                                                    // not connect (MS7210.c)
}

/* USER CODE BEGIN 4 */
void OPTSIZE MPU_Config_nCacheable(int jpg)
{
  static int neverrun=1, lastjpg=-1;
  int dp1=0, dp2=0, dp3=0, dp4=0, dp5=0 ,dp6=0;
  static MPU_Region_InitTypeDef MPU_InitStruct0; //  1Mb of variable space if G2 H/W
  static MPU_Region_InitTypeDef MPU_InitStruct1; //  512K main video memory
  static MPU_Region_InitTypeDef MPU_InitStruct2; //  512K main video memory
  static MPU_Region_InitTypeDef MPU_InitStruct3; //  512K main video memory
  static MPU_Region_InitTypeDef MPU_InitStruct4; //  512K main video memory
  static MPU_Region_InitTypeDef MPU_InitStruct5; //  512K main video memory
  static MPU_Region_InitTypeDef MPU_InitStruct6; //  512K main video memory
  static MPU_Region_InitTypeDef MPU_InitStruct7; //  the first 512Kb of variable space (G1) or video memory (G2)
  static MPU_Region_InitTypeDef MPU_InitStruct8; //  the loadable programs' 8 MB if G2 H/W (2 Nov 2026)
  static MPU_Region_InitTypeDef MPU_InitStruct9; //  4Mb of variable space
  static MPU_Region_InitTypeDef MPU_InitStruct10;//  vartbl
  static MPU_Region_InitTypeDef MPU_InitStruct11;//  funtbl
  static MPU_Region_InitTypeDef MPU_InitStruct12;//  page 0 video memory
  static MPU_Region_InitTypeDef MPU_InitStruct13;//  8Mb of variable space if G2 H/W
  static MPU_Region_InitTypeDef MPU_InitStruct14;//  8Mb of variable space if G2 H/W (16 before 2 Nov 2026)
  static MPU_Region_InitTypeDef MPU_InitStruct15;//  2Mb of variable space if G2 H/W
  switch(ShareNeeded){
	  case 0xD0300000:
		  dp6=1;
	  case 0xD0280000:
		  dp5=1;
	  case 0xD0200000:
		  dp4=1;
	  case 0xD0180000:
		  dp3=1;
	  case 0xD0100000:
		  dp2=1;
	  case 0xD0080000:
		  dp1=1;
  }
  /* Disable the MPU. While it is off the SDRAM is the default map's device memory, not cached, so the cache is written
     out and emptied first: a loadable program's stack is in the SDRAM (its video_mode comes here), and a write in the
     cache not yet in the SDRAM would be missed, or a stale line read after (3 Nov 2026: a G1 program hung on MODE 8,8) */
  SCB_CleanInvalidateDCache();
  HAL_MPU_Disable();
	  /* Configure the MPU attributes for Video Memory */
  if(dp1!=MPU_InitStruct1.IsShareable || neverrun){
	  MPU_InitStruct1.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct1.BaseAddress = 0xD0000000;
	  MPU_InitStruct1.Size = MPU_REGION_SIZE_512KB;
	  MPU_InitStruct1.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct1.IsBufferable = MPU_ACCESS_BUFFERABLE;
	  MPU_InitStruct1.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct1.IsShareable = dp1;
	  MPU_InitStruct1.Number = MPU_REGION_NUMBER1;
	  MPU_InitStruct1.TypeExtField = MPU_TEX_LEVEL0;
	  MPU_InitStruct1.SubRegionDisable = 0x00;
	  MPU_InitStruct1.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct1);
	  dp1=MPU_InitStruct1.IsShareable;
  }
  if(dp2!=MPU_InitStruct2.IsShareable || neverrun){
	  MPU_InitStruct2.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct2.BaseAddress = 0xD0080000;
	  MPU_InitStruct2.Size = MPU_REGION_SIZE_512KB;
	  MPU_InitStruct2.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct2.IsBufferable = MPU_ACCESS_BUFFERABLE;
	  MPU_InitStruct2.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct2.IsShareable = dp2;
	  MPU_InitStruct2.Number = MPU_REGION_NUMBER2;
	  MPU_InitStruct2.TypeExtField = MPU_TEX_LEVEL0;
	  MPU_InitStruct2.SubRegionDisable = 0x00;
	  MPU_InitStruct2.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct2);
	  dp2=MPU_InitStruct2.IsShareable;
  }
  if(dp3!=MPU_InitStruct3.IsShareable || neverrun){
	  MPU_InitStruct3.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct3.BaseAddress = 0xD0100000;
	  MPU_InitStruct3.Size = MPU_REGION_SIZE_512KB;
	  MPU_InitStruct3.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct3.IsBufferable = MPU_ACCESS_BUFFERABLE;
	  MPU_InitStruct3.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct3.IsShareable = dp3;
	  MPU_InitStruct3.Number = MPU_REGION_NUMBER3;
	  MPU_InitStruct3.TypeExtField = MPU_TEX_LEVEL0;
	  MPU_InitStruct3.SubRegionDisable = 0x00;
	  MPU_InitStruct3.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct3);
	  dp3=MPU_InitStruct3.IsShareable;
  }
  if(dp4!=MPU_InitStruct4.IsShareable || neverrun){
	  MPU_InitStruct4.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct4.BaseAddress = 0xD0180000;
	  MPU_InitStruct4.Size = MPU_REGION_SIZE_512KB;
	  MPU_InitStruct4.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct4.IsBufferable = MPU_ACCESS_BUFFERABLE;
	  MPU_InitStruct4.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct4.IsShareable = dp4;
	  MPU_InitStruct4.Number = MPU_REGION_NUMBER4;
	  MPU_InitStruct4.TypeExtField = MPU_TEX_LEVEL0;
	  MPU_InitStruct4.SubRegionDisable = 0x00;
	  MPU_InitStruct4.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct4);
	  dp4=MPU_InitStruct4.IsShareable;
  }
  if(dp5!=MPU_InitStruct5.IsShareable || neverrun){
	  MPU_InitStruct5.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct5.BaseAddress = 0xD0200000;
	  MPU_InitStruct5.Size = MPU_REGION_SIZE_512KB;
	  MPU_InitStruct5.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct5.IsBufferable = MPU_ACCESS_BUFFERABLE;
	  MPU_InitStruct5.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct5.IsShareable = dp5;
	  MPU_InitStruct5.Number = MPU_REGION_NUMBER5;
	  MPU_InitStruct5.TypeExtField = MPU_TEX_LEVEL0;
	  MPU_InitStruct5.SubRegionDisable = 0x00;
	  MPU_InitStruct5.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct5);
	  dp5=MPU_InitStruct5.IsShareable;
  }
  if(dp6!=MPU_InitStruct6.IsShareable || neverrun){
	  MPU_InitStruct6.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct6.BaseAddress = 0xD0280000;
	  MPU_InitStruct6.Size = MPU_REGION_SIZE_512KB;
	  MPU_InitStruct6.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct6.IsBufferable = MPU_ACCESS_BUFFERABLE;
	  MPU_InitStruct6.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct6.IsShareable = dp6;
	  MPU_InitStruct6.Number = MPU_REGION_NUMBER6;
	  MPU_InitStruct6.TypeExtField = MPU_TEX_LEVEL0;
	  MPU_InitStruct6.SubRegionDisable = 0x00;
	  MPU_InitStruct6.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct6);
	  dp5=MPU_InitStruct5.IsShareable;
  }
  if(neverrun){
	  MPU_InitStruct10.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct10.BaseAddress = 0x38000000;
	  MPU_InitStruct10.Size = MPU_REGION_SIZE_64KB;
	  MPU_InitStruct10.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct10.IsBufferable = MPU_ACCESS_BUFFERABLE;
	  MPU_InitStruct10.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct10.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
	  MPU_InitStruct10.Number = MPU_REGION_NUMBER10;
	  MPU_InitStruct10.TypeExtField = MPU_TEX_LEVEL1;
	  MPU_InitStruct10.SubRegionDisable = 0x00;
	  MPU_InitStruct10.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct10);

	  /* Configure the MPU attributes for Function hash memory*/
	  MPU_InitStruct11.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct11.BaseAddress = 0x30040000;
	  MPU_InitStruct11.Size = MPU_REGION_SIZE_32KB;
	  MPU_InitStruct11.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct11.IsBufferable = MPU_ACCESS_BUFFERABLE;
	  MPU_InitStruct11.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct11.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
	  MPU_InitStruct11.Number = MPU_REGION_NUMBER11;
	  MPU_InitStruct11.TypeExtField = MPU_TEX_LEVEL1;
	  MPU_InitStruct11.SubRegionDisable = 0x00;
	  MPU_InitStruct11.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct11);

	  /* Configure the MPU attributes for Video Memory */
	  MPU_InitStruct12.Enable = MPU_REGION_ENABLE;
	  MPU_InitStruct12.BaseAddress = 0x24000000;
	  MPU_InitStruct12.Size = MPU_REGION_SIZE_512KB;
	  MPU_InitStruct12.AccessPermission = MPU_REGION_FULL_ACCESS;
	  MPU_InitStruct12.IsBufferable = MPU_ACCESS_BUFFERABLE ;
	  MPU_InitStruct12.IsCacheable = MPU_ACCESS_CACHEABLE;
	  MPU_InitStruct12.IsShareable = MPU_ACCESS_SHAREABLE;
	  MPU_InitStruct12.Number = MPU_REGION_NUMBER12;
	  MPU_InitStruct12.TypeExtField = MPU_TEX_LEVEL0;
	  MPU_InitStruct12.SubRegionDisable = 0x00;
	  MPU_InitStruct12.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
	  HAL_MPU_ConfigRegion(&MPU_InitStruct12);

  }
  if(G1Hardware==0){ //G2 hardware
	  if(neverrun){
		  /* Configure the MPU attributes for Video Memory */
		  MPU_InitStruct7.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct7.BaseAddress = 0xD0300000;
		  MPU_InitStruct7.Size = MPU_REGION_SIZE_1MB;
		  MPU_InitStruct7.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct7.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct7.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct7.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
		  MPU_InitStruct7.Number = MPU_REGION_NUMBER7;
		  MPU_InitStruct7.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct7.SubRegionDisable = 0x00;
		  MPU_InitStruct7.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct7);
		  MPU_InitStruct0.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct0.BaseAddress = 0xD0400000;                 // 0xD0400000-0xD07FFFFF, as regions 0, 15 and 8 were (region 9,
		  MPU_InitStruct0.Size = MPU_REGION_SIZE_4MB;                // a higher number, makes its top 512 KB executable)
		  MPU_InitStruct0.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct0.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct0.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct0.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
		  MPU_InitStruct0.Number = MPU_REGION_NUMBER0;
		  MPU_InitStruct0.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct0.SubRegionDisable = 0x00;
		  MPU_InitStruct0.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct0);
		  MPU_InitStruct15.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct15.BaseAddress = SDRAMEXEC;                 // the executable window at the top of the heap and program
		  MPU_InitStruct15.Size = MPU_REGION_SIZE_1MB;               // memory above it (Memory.h): over region 14, as the higher
		  MPU_InitStruct15.AccessPermission = MPU_REGION_FULL_ACCESS;   // number (V8: the program's CSUBs run there)
		  MPU_InitStruct15.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct15.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct15.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
		  MPU_InitStruct15.Number = MPU_REGION_NUMBER15;
		  MPU_InitStruct15.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct15.SubRegionDisable = 0x00;
		  MPU_InitStruct15.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct15);
		  /* Configure the MPU attributes for the loadable programs' 8 MB (Memory.h LOADER_BASE, 2 Nov 2026): executable and
		     write-back cached, above the heap, where region 14 no longer reaches (no overlap, so no priority between them) */
		  MPU_InitStruct8.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct8.BaseAddress = LOADER_BASE;
		  MPU_InitStruct8.Size = MPU_REGION_SIZE_8MB;
		  MPU_InitStruct8.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct8.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct8.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct8.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
		  MPU_InitStruct8.Number = MPU_REGION_NUMBER8;
		  MPU_InitStruct8.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct8.SubRegionDisable = 0x00;
		  MPU_InitStruct8.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct8);
		  /* Region 9 was OPTION RAM's program at 0xD0700000, executable; the compiler's stream is there now, and the program
		     is in region 15 (V8, Memory.h), so it is off */
		  MPU_InitStruct9.Enable = MPU_REGION_DISABLE;
		  MPU_InitStruct9.BaseAddress = 0xD0700000;
		  MPU_InitStruct9.Size = MPU_REGION_SIZE_512KB;
		  MPU_InitStruct9.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct9.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct9.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct9.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
		  MPU_InitStruct9.Number = MPU_REGION_NUMBER9;
		  MPU_InitStruct9.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct9.SubRegionDisable = 0x00;
		  MPU_InitStruct9.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct9);
		  neverrun=0;
	  }
	  if(lastjpg!=jpg || neverrun){
	  /* Configure the MPU attributes for Variable SDRAM */
		  MPU_InitStruct13.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct13.BaseAddress = 0xD0800000;
		  MPU_InitStruct13.Size = MPU_REGION_SIZE_8MB;
		  MPU_InitStruct13.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct13.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct13.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct13.IsShareable = (jpg ? MPU_ACCESS_SHAREABLE : MPU_ACCESS_NOT_SHAREABLE);
		  MPU_InitStruct13.Number = MPU_REGION_NUMBER13;
		  MPU_InitStruct13.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct13.SubRegionDisable = 0x00;
		  MPU_InitStruct13.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct13);
		  /* Configure the MPU attributes for Variable SDRAM (8 MB since 2 Nov 2026: the top 8 MB is region 8's) */
		  MPU_InitStruct14.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct14.BaseAddress = 0xD1000000;
		  MPU_InitStruct14.Size = MPU_REGION_SIZE_8MB;
		  MPU_InitStruct14.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct14.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct14.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct14.IsShareable = (jpg ? MPU_ACCESS_SHAREABLE : MPU_ACCESS_NOT_SHAREABLE);
		  MPU_InitStruct14.Number = MPU_REGION_NUMBER14;
		  MPU_InitStruct14.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct14.SubRegionDisable = 0x00;
		  MPU_InitStruct14.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct14);
	  }
  } else { //Original H/W
	  if(lastjpg!=jpg || neverrun){
		  MPU_InitStruct7.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct7.BaseAddress = 0xD0300000;
		  MPU_InitStruct7.Size = MPU_REGION_SIZE_512KB;
		  MPU_InitStruct7.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct7.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct7.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct7.IsShareable = (jpg ? MPU_ACCESS_SHAREABLE : MPU_ACCESS_NOT_SHAREABLE);
		  MPU_InitStruct7.Number = MPU_REGION_NUMBER7;
		  MPU_InitStruct7.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct7.SubRegionDisable = 0x00;
		  MPU_InitStruct7.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct7);

		  MPU_InitStruct8.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct8.BaseAddress = 0xD0380000;
		  MPU_InitStruct8.Size = MPU_REGION_SIZE_512KB;
		  MPU_InitStruct8.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct8.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct8.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct8.IsShareable = (jpg ? MPU_ACCESS_SHAREABLE : MPU_ACCESS_NOT_SHAREABLE);
		  MPU_InitStruct8.Number = MPU_REGION_NUMBER8;
		  MPU_InitStruct8.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct8.SubRegionDisable = 0x00;
		  MPU_InitStruct8.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct8);

		  /* Configure the MPU attributes for SDRAM */
		  MPU_InitStruct9.Enable = MPU_REGION_ENABLE;
		  MPU_InitStruct9.BaseAddress = 0xD0400000;
		  MPU_InitStruct9.Size = MPU_REGION_SIZE_4MB;
		  MPU_InitStruct9.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct9.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct9.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct9.IsShareable = (jpg ? MPU_ACCESS_SHAREABLE : MPU_ACCESS_NOT_SHAREABLE);
		  MPU_InitStruct9.Number = MPU_REGION_NUMBER9;
		  MPU_InitStruct9.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct9.SubRegionDisable = 0x00;
		  MPU_InitStruct9.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct9);
	  }
	  if(neverrun){
		  MPU_InitStruct15.Enable = MPU_REGION_ENABLE;               // the executable window at the top of the heap and program
		  MPU_InitStruct15.BaseAddress = SDRAMEXEC;                 // memory above it (Memory.h): over region 9, as the higher
		  MPU_InitStruct15.Size = MPU_REGION_SIZE_1MB;               // number (V8: the program's CSUBs run there)
		  MPU_InitStruct15.AccessPermission = MPU_REGION_FULL_ACCESS;
		  MPU_InitStruct15.IsBufferable = MPU_ACCESS_BUFFERABLE;
		  MPU_InitStruct15.IsCacheable = MPU_ACCESS_CACHEABLE;
		  MPU_InitStruct15.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
		  MPU_InitStruct15.Number = MPU_REGION_NUMBER15;
		  MPU_InitStruct15.TypeExtField = MPU_TEX_LEVEL0;
		  MPU_InitStruct15.SubRegionDisable = 0x00;
		  MPU_InitStruct15.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
		  HAL_MPU_ConfigRegion(&MPU_InitStruct15);
		  neverrun=0;
	  }
	  static int lastexec = 0;                                     // a loadable program in the heap (Loader.c): regions 8
	  int exec = LoaderExec || LoaderModExec;                      // (or a module kept in the heap: Loader.c)
	  if(exec != lastexec) {                                       // and 9 executable while it runs (region 7 always is);
		  MPU_InitStruct8.DisableExec = MPU_InitStruct9.DisableExec = // here, since every mode change comes this way
				  (exec ? MPU_INSTRUCTION_ACCESS_ENABLE : MPU_INSTRUCTION_ACCESS_DISABLE);
		  HAL_MPU_ConfigRegion(&MPU_InitStruct8);
		  HAL_MPU_ConfigRegion(&MPU_InitStruct9);
		  lastexec = exec;
	  }
	  static int lastvram = 0;                                     // a loadable program's code in the display memory (Loader.c,
	  if(LoaderVram != lastvram || LoaderVram) {                   // CMM2IMG_FLAG_VRAM): regions 1-6 executable only while it
		  uint8_t x = LoaderVram ? MPU_INSTRUCTION_ACCESS_ENABLE : MPU_INSTRUCTION_ACCESS_DISABLE;   // runs, execute-never again
		  MPU_InitStruct1.DisableExec = MPU_InitStruct2.DisableExec = MPU_InitStruct3.DisableExec = x;   // after (Peter: set for
		  MPU_InitStruct4.DisableExec = MPU_InitStruct5.DisableExec = MPU_InitStruct6.DisableExec = x;   // the fastest reads and
		  HAL_MPU_ConfigRegion(&MPU_InitStruct1);                  // writes); again at each mode change meanwhile, which sets
		  HAL_MPU_ConfigRegion(&MPU_InitStruct2);                  // them up above
		  HAL_MPU_ConfigRegion(&MPU_InitStruct3);
		  HAL_MPU_ConfigRegion(&MPU_InitStruct4);
		  HAL_MPU_ConfigRegion(&MPU_InitStruct5);
		  HAL_MPU_ConfigRegion(&MPU_InitStruct6);
		  lastvram = LoaderVram;
	  }
  }
  /* Enable the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
  lastjpg=jpg;

}

/* SPI5 init function */
static void MX_SD_SPI_Init(void)
{

  /* SPI5 parameter configuration*/
  SD_SPI.Instance = SPI3;
  SD_SPI.Init.Mode = SPI_MODE_MASTER;
  SD_SPI.Init.Direction = SPI_DIRECTION_2LINES;
  SD_SPI.Init.DataSize = SPI_DATASIZE_8BIT;
  SD_SPI.Init.CLKPolarity = SPI_POLARITY_LOW;
  SD_SPI.Init.CLKPhase = SPI_PHASE_1EDGE;
  SD_SPI.Init.NSS = SPI_NSS_SOFT;
  SD_SPI.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;
  SD_SPI.Init.FirstBit = SPI_FIRSTBIT_MSB;
  SD_SPI.Init.TIMode = SPI_TIMODE_DISABLE;
  SD_SPI.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  SD_SPI.Init.CRCPolynomial = 0x0;
  SD_SPI.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
  SD_SPI.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  SD_SPI.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;       // (a byte a packet: mmc_stm32.c's spi3_run)
  SD_SPI.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  SD_SPI.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  SD_SPI.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  SD_SPI.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  SD_SPI.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  SD_SPI.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_ENABLE;
  SD_SPI.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&SD_SPI) != HAL_OK)
  {
	  Error_Handler( );
  }
}

void MX_USART1_UART_Init1(void){
	MX_USART1_UART_Init();
}

void MX_USART2_UART_Init2(void){
	MX_USART2_UART_Init();
}
void MX_UART4_Init4(void){
	MX_UART4_Init();
}
void MX_TIM2_Init1(void){
	MX_TIM2_Init();
}

extern volatile int WIFIconnected; extern int WebScanActive;          // the network (Src/net/WebMite_cmm2.c)
extern volatile int WifiJoining;                                    // (Src/net/picomite/WiFi.c: being joined)
extern void WebPoll(void); extern void WebConsolePutC(int c);
extern int BtStarted; extern void BtPoll(void);                     // Bluetooth (Src/net/WebMite_cmm2.c, docs/Bluetooth_Plan.md)
void CheckAbort(void) {
	if((WIFIconnected || WebScanActive || WifiJoining) && !LoaderActive) WebPoll();   // the network, at every call, as the PicoMite's
	if(BtStarted) BtPoll();                                        // and Bluetooth, as the PicoMite PC3's ProcessBT()
	routinechecks(1);                                               // CheckAbort (its own pace: ProcessWeb, Src/net)
	if(deferredcopy && pagesetdone){
		int cursorhidden=0;
		deferredcopy=0;
    	if(cursoron && (deferredtadd==(VideoColour==12 ? 1 : 0) || deferredfadd==(VideoColour==12 ? 1 : 0))){
    	    uint8_t readsave=ReadPage, writesave=WritePage; //save the current read and write page
    	    ReadPage = WritePage = (VideoColour==12 ? 1 : 0);
    		hidecursor(0);
    		cursorhidden=1;
    	    ReadPage=readsave;
    	    WritePage=writesave;
    	}
		PageCopy(deferredfadd, deferredtadd, deferredtransparent);
		if(cursorhidden){
			uint8_t readsave=ReadPage, writesave=WritePage; //save the current read and write page
			ReadPage = WritePage = (VideoColour==12 ? 1 : 0);
			showcursor(0, xcursor, ycursor);
			ReadPage=readsave;
			WritePage=writesave;
		}
	}
    if(MMAbort && MarkSet && !LoaderActive) {                       // (not before the prompt's jmp_buf is set: MarkSet; nor
                                                                    // while a loaded program runs, which takes it by poll():
                                                                    // cleanend from inside a service left its stack, 4 Nov 2026)
        WDTimer = 0;                                                // turn off the watchdog timer
        ShowCursor(0);
    	ScrewUpTimer=0;
    	cleanend();
    }
}
// OPTION SLEEP: any key that reaches the console (USB, PS/2 or serial, read by a program or not) turns the display
// back on and starts the time again. Only MMgetchar (the prompt, INPUT) did, so in a program that reads its keys
// with INKEY$ the display went off for good
static void SleepCheck(void){
	static int lasthead = -1;
	if(!Option.sleep || ConsoleRxBufHead == lasthead) return;
	lasthead = ConsoleRxBufHead;
	if(sleeping){
		GPIO_InitTypeDef GPIO_InitStruct = {0};
		GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
		HAL_GPIO_Init(GPIOI, &GPIO_InitStruct);
		sleeping=0;
	}
	SleepTimer=Option.sleep*1000*60;
}
// Due when the 1 ms tick has set USBtime to 1 (every OPTION USB POLLING ms). routinechecks(0), the keyboard's part alone,
// is for the card's driver, inside a transfer, and the flash writer's loops, where the rest must not run (a WAV's refill
// reads the card itself). It leaves USBtime 2: the rest is still due, at the next routinechecks(1) or CheckAbort. It
// cleared it, so a command that reads the card a piece at a time and checks after each piece (LOAD PNG, LOAD BMP), or a
// program that opens files, seldom found the checks due, and the sound's buffers were played again and again (24 Dec 2026)
void routinechecks(int all){
	int due=USBtime;
	if(due==1 || (due && all)){
		mT4IntEnable(0);
		if(due==1){
			CheckKeyboard();
			SleepCheck();
		}
		if(all){
			CheckSDCard();
			extern volatile int CopyClockDue;
			if(CopyClockDue || Option.RTCinstalled) ClockService();  // (the DS3231 kept in step, between statements: Clock.c)
			if(Option.MaxCtrls || osk_state)ProcessTouch();          // (the on-screen keyboard's taps too: OSK.c)
			if(GPSchannel)processgps();
			extern void BtService(void); BtService(); BtPoll();     // Bluetooth, a loadable program's polls too (its keyboard and
			                                                        // its sound: 17 Dec 2026), and the host started, on a USB dongle or the module
			if(!LoaderActive) WebPoll();                            // the network and Bluetooth (Src/net): only from the full checks, which
			else { extern void LoaderNetPumpDue(void); LoaderNetPumpDue(); }   // (a program's: if it is due, Src/net/LoaderNet.c)
			                                                        // the flash writer's loops never ask for (bank 2 stalls)
		}
		USBtime=(all ? 0 : 2);
		mT4IntEnable(1);
	}
	if(TTSOn && all) TTSCheck();                                    // PLAY TTS's speech made, at its own pace (TTS.c), and not
	                                                                // with the 1 ms tick held off, as above
}
void PrintStatus(int now){
	char *c;
	static int lastsecond=-1, len;
    int maxW=PageTable[WritePage].xmax;
	int maxH=ConsoleVRes();                                         // (its last row: above the on-screen keyboard)
	int lastx=CurrentX,lasty=CurrentY;
	RtcGetTime();									// disable the timer interrupt to prevent any conflicts while updating
	if(second==lastsecond && !now)return;
	lastsecond=second;
	char buff[STRINGSIZE];
	mymemset(buff, ' ',STRINGSIZE);
	buff[255]=0;
	len=maxW/gui_font_width;
	OptionFileErrorAbort = 0;
	int e = MMerrno, fse = FSerror;                                 // (InitSDCard sets MM.ERRNO and MM.ERRMSG$: the status line,
	char *em = MMErrMsg;                                            // drawn each second at the prompt, cleared a program's error)
	int sdok=InitSDCard(); //returns 2 if it has done an initialise
	MMerrno = e; FSerror = fse; MMErrMsg = em;
	pagesetdone=0;
	while(!pagesetdone){};
	int cursorhidden=0;
	if(cursoron && ycursor > maxH - gui_font_height- hcursor){
	   hidecursor(0);
	   cursorhidden=1;
	}
	GUIPrintString(0, maxH-gui_font_height, gui_font, JUSTIFY_LEFT, JUSTIFY_TOP, ORIENT_NORMAL, BROWN, gui_bcolour, &buff[255-len]);
	if((c = ProgName()) != NULL){
	    FRESULT fr=0;
	    FILINFO fno;
	    char *stored = c;                                           // (the name as the program keeps it: what f_stat checks)
	    mymemset(&fno,0,sizeof(FILINFO));
		if(c[1] == ':') strcpy(buff, c);                            // (with the drive it was loaded from)
		else {
			c++;
			strcpy(buff,"A:/");
			strcat(buff,c);
		}
		if(docheck>=2 && sdok)strcat(buff," - Check Disk");
		if(!sdok){
			docheck=1;
			strcat(buff," - Check Disk");
		}
		else if(docheck==1){ //new disk so check my file is on it
		    fr = f_stat(stored, &fno);                              // (c-- found it only without a drive: with one, the byte
		                                                            // before the name went too, and every program read "Wrong Disk")
		    if(fr != FR_OK || (fno.fattrib & AM_DIR)){
		    	docheck++;
		    	strcat(buff," - Wrong Disk");
		    }
		    else docheck=0;
		}
	} else if(!sdok)strcpy(buff,"Check Disk");


	GUIPrintString(maxW/2, maxH-gui_font_height, gui_font, JUSTIFY_MIDDLE, JUSTIFY_TOP, ORIENT_NORMAL, BROWN, gui_bcolour, buff);

	GUIPrintString(0, maxH-gui_font_height, gui_font, JUSTIFY_LEFT, JUSTIFY_TOP, ORIENT_NORMAL, BROWN, gui_bcolour, filepath);

	myset(buff,0,256);
	c=buff;
	IntToStrPad(c, hour, '0', 2, 10);
	c[2] = ':'; IntToStrPad(c + 3, minute, '0', 2, 10);
	c[5] = ':'; IntToStrPad(c + 6, second, '0', 2, 10);
	c[8] = ' ';
	IntToStrPad(c+9, day, '0', 2, 10);
	c[11] = '-'; IntToStrPad(c + 12, month, '0', 2, 10);
	c[14] = '-'; IntToStr(c + 15, year, 10);
	c[19]=0;
	GUIPrintString(maxW-1, maxH-gui_font_height, gui_font, JUSTIFY_RIGHT, JUSTIFY_TOP, ORIENT_NORMAL, BROWN, gui_bcolour, buff);
    if(cursorhidden)showcursor(0, xcursor,ycursor);
	CurrentY=lasty;
	CurrentX=lastx;
	OptionFileErrorAbort = true;

}	// send a character to the Console serial port
/* The interrupt is turned on after every byte, whether or not it looks needed. Asking first if the transmitter was idle, as this did, left a race: asked with the last byte
   still going, the interrupt could then find the queue empty and turn itself off before this byte went in, and nothing started it again until the next character came */
void SerialConsolePutC(int c) {
	if(!(OptionConsole & 1))return;
	if(Option.ConsolePort==3){
		while(ConsoleTxBufTail == ((ConsoleTxBufHead + 1) % CONSOLE_TX_BUF_SIZE))routinechecks(1); //wait if buffer full
		ConsoleTxBuf[ConsoleTxBufHead] = c;							// add the char
		ConsoleTxBufHead = (ConsoleTxBufHead + 1) % CONSOLE_TX_BUF_SIZE;		   // advance the head of the queue
		huart1.Instance->CR1 |= USART_CR1_TCIE;
	} else if(Option.ConsolePort==1){
		while(ConsoleTxBufTail == ((ConsoleTxBufHead + 1) % CONSOLE_TX_BUF_SIZE))routinechecks(1); //wait if buffer full
		ConsoleTxBuf[ConsoleTxBufHead] = c;							// add the char
		ConsoleTxBufHead = (ConsoleTxBufHead + 1) % CONSOLE_TX_BUF_SIZE;		   // advance the head of the queue
		huart2.Instance->CR1 |= USART_CR1_TCIE;
	} else if(Option.ConsolePort==2){
		while(ConsoleTxBufTail == ((ConsoleTxBufHead + 1) % CONSOLE_TX_BUF_SIZE))routinechecks(1); //wait if buffer full
		ConsoleTxBuf[ConsoleTxBufHead] = c;							// add the char
		ConsoleTxBufHead = (ConsoleTxBufHead + 1) % CONSOLE_TX_BUF_SIZE;		   // advance the head of the queue
		huart4.Instance->CR1 |= USART_CR1_TCIE;
	}
}

	/* LIST ALL #n, OPTION LIST #n ...: while one of these runs, everything it prints goes to file or COM port n, as
	   PRINT #n does, instead of the console (the PicoMite's: its PicoMite.c and core/Commands.c; on the CMM2 for
	   BLUETOOTH STATUS #n, 16 Nov 2026). 0 = the console. Cleared when the command ends, and by error(). */
	volatile int ConsoleRedirect = 0;
	int ConsoleRedirectDepth = 0;                                   // the ExecDepth the command ran at (see error())
	char *OutputRedirect(char *p) {                                 // reads "#n," and arms ConsoleRedirect; p past it
	    int t = T_INT, fnbr;
	    MMFLOAT f;
	    long long int i64;
	    char *s;
	    skipspace(p);
	    if(*p != '#') return p;
	    p = evaluate(p + 1, &f, &i64, &s, &t, false);
	    fnbr = (t & T_NBR) ? FloatToInt32(f) : (int)i64;
	    if(fnbr < 1 || fnbr > MAXOPENFILES) error("File number");
	    if(FileTable[fnbr].com == 0) error("File number is not open");
	    skipspace(p);
	    if(*p == ',') {
	        p++;
	        skipspace(p);
	    } else if(!(*p == 0 || *p == '\'')) error("Syntax");
	    ConsoleRedirect = fnbr;
	    ConsoleRedirectDepth = ExecDepth;
	    return p;
	}
	// A tab on the console: the serial port and Telnet are sent as many spaces as the screen shows, up to OPTION TAB's next
	// column, and not a tab, which a terminal takes to an eighth column whatever the option is (Peter, 1 Jan 2027)
	int ConsoleTabs(void) {                                         // the columns from one stop to the next
	    if(!(BasicRunning && (OptionConsole & 2))) return TabStop();   // (not on the screen: as DisplayPutC)
	    return TTFONT(gui_font >> 4) ? 8 : ScreenTabs();            // (a TrueType font's are its own: TTFPut)
	}
	int ConsoleTab(void) {                                          // the spaces for a tab where the console is now
	    int tabs = ConsoleTabs(), col = MMCharPos - 1;
	    if(BasicRunning && (OptionConsole & 2) && !TTFONT(gui_font >> 4)) return ScreenTab();
	    return tabs - (col < 0 ? 0 : col) % tabs;
	}
	// OPTION TAB. 10 is saved as 8, with TabTen to say so: firmware up to 8.00.00RC8 knows 2, 3, 4 and 8 only, and takes the
	// options for damaged with any other, so it reset them all and cleared the saved variables. (A plain 10 is a test build's)
	int TabStop(void) {
	    return Option.Tab == 8 && Option.TabTen == 10 ? 10 : Option.Tab;
	}
	void putConsole(int c) {
	    if(ConsoleRedirect && ExecDepth <= ConsoleRedirectDepth) {      // (not what a FUNCTION in LIST ALL #n's file name prints)
	        MMfputc((char)c, ConsoleRedirect);
	        return;
	    }
	    int n = c == '\t' ? ConsoleTab() : 0;                       // (before the screen's position moves)
	    DisplayPutC(c);
	    if(c != '\t') SerUSBPutC(c);
	    while(n--) SerUSBPutC(' ');
	}

	PUTCHAR_PROTOTYPE
	{
	  /* Place your implementation of fputc here */
	  /* e.g. write a character to the USART1 and Loop until the end of transmission */
	  putConsole(ch);

	  return ch;
	}
	void initConsole(void) {
	    ConsoleRxBufHead = ConsoleRxBufTail = 0;
	    ConsoleTxBufHead = ConsoleTxBufTail = 0;
	}
	// get a char from the UART1 serial port (the console)
	// will return immediately with -1 if there is no character waiting
	int getConsole(void) {
	    int c=-1;
	    extern void stepper_poll_events(void);
	    stepper_poll_events();                                          // the stepper's E-STOP and limit trips reported (stepper.c)
	    CheckAbort();
		if(Option.ConsolePort==3){
			huart1.Instance->CR1 &= ~USART_CR1_RXNEIE;
			if(ConsoleRxBufHead != ConsoleRxBufTail) {                            // if the queue has something in it
				c = ConsoleRxBuf[ConsoleRxBufTail];
				ConsoleRxBufTail = (ConsoleRxBufTail + 1) % CONSOLE_RX_BUF_SIZE;   // advance the head of the queue
			}
			huart1.Instance->CR1 |= USART_CR1_RXNEIE;
		} else if(Option.ConsolePort==1){
			huart2.Instance->CR1 &= ~USART_CR1_RXNEIE;
			if(ConsoleRxBufHead != ConsoleRxBufTail) {                            // if the queue has something in it
				c = ConsoleRxBuf[ConsoleRxBufTail];
				ConsoleRxBufTail = (ConsoleRxBufTail + 1) % CONSOLE_RX_BUF_SIZE;   // advance the head of the queue
			}
			huart2.Instance->CR1 |= USART_CR1_RXNEIE;
		} else if(Option.ConsolePort==2){
			huart4.Instance->CR1 &= ~USART_CR1_RXNEIE;
			if(ConsoleRxBufHead != ConsoleRxBufTail) {                            // if the queue has something in it
				c = ConsoleRxBuf[ConsoleRxBufTail];
				ConsoleRxBufTail = (ConsoleRxBufTail + 1) % CONSOLE_RX_BUF_SIZE;   // advance the head of the queue
			}
			huart4.Instance->CR1 |= USART_CR1_RXNEIE;
		}
	    return c;
	}
	GETCHAR_PROTOTYPE
	{
	  /* Place your implementation of fputc here */
	  /* e.g. write a character to the USART1 and Loop until the end of transmission */

	  return getConsole();
	}
	int kbhitConsole(void) {
	    int i;
	    i = ConsoleRxBufHead - ConsoleRxBufTail;
	    if(i < 0) i += CONSOLE_RX_BUF_SIZE;
	    return i;
	}
	// print a char on the Serial and USB consoles only (used in the EDIT command and dp() macro)
	void SerUSBPutC(char c) {
	    if(Option.Telnet != -1) SerialConsolePutC(c);                   // (OPTION TELNET CONSOLE ONLY: not the serial port,
	                                                                    // as the PicoMite's leaves out its USB console)
	    if(WIFIconnected && Option.Telnet && !LoaderActive) WebConsolePutC(c);   // the telnet console (Src/net)
	}
	// print a string on the Serial and USB consoles only (used in the EDIT command and dp() macro)
	void SerUSBPutS(char *s) {
	    while(*s) SerUSBPutC(*s++);
	}

	/*****************************************************************************************
	The vt100 escape code sequences
	===============================
	3 char codes            Arrow Up    esc [ A
	                        Arrow Down  esc [ B
	                        Arrow Right esc [ C
	                        Arrow Left  esc [ D

	4 char codes            Home        esc [ 1 ~
	                        Insert      esc [ 2 ~
	                        Del         esc [ 3 ~
	                        End         esc [ 4 ~
	                        Page Up     esc [ 5 ~
	                        Page Down   esc [ 6 ~

	5 char codes            F1          esc [ 1 1 ~
	                        F2          esc [ 1 2 ~
	                        F3          esc [ 1 3 ~
	                        F4          esc [ 1 4 ~
	                        F5          esc [ 1 5 ~         note the
	                        F6          esc [ 1 7 ~         disconnect
	                        F7          esc [ 1 8 ~
	                        F8          esc [ 1 9 ~
	                        F9          esc [ 2 0 ~
	                        F10         esc [ 2 1 ~         note the
	                        F11         esc [ 2 3 ~         disconnect
	                        F12         esc [ 2 4 ~

	                        SHIFT-F3    esc [ 2 5 ~         used in the editor
	                        SHIFT-F4    esc [ 2 6 ~
	                        SHIFT-F5    esc [ 2 8 ~
	                        SHIFT-F6    esc [ 2 9 ~
	                        SHIFT-F7    esc [ 3 1 ~
	                        SHIFT-F8    esc [ 3 2 ~

	*****************************************************************************************/

	// check if there is a keystroke waiting in the buffer and, if so, return with the char
	// returns -1 if no char waiting
	// the main work is to check for vt100 escape code sequences and map to Maximite codes
	// SHIFT F4-F12 Added as per piciomite 6.00.02B0
	//NB: SHIFT F1, F2, F11, and F12 don't appear to generate anything

	static int InkeyUngot[4], InkeyUngotN = 0;                     // keys given back (MMInkeyUnget), read before any other
	// a key a reader has looked at and gives back, for whatever reads the console next: the editor looks at the keys
	// after an Esc for a terminal's mouse report, and those typed straight after an Esc that leaves it go to the prompt
	void MMInkeyUnget(int c) {
	    if(c != -1 && InkeyUngotN < 4) InkeyUngot[InkeyUngotN++] = c;
	}

	static int crseen = 0;                                         // MMInkey's last key was a CR
	/* MMgetchar has given a CR, which ends a line: the LF that is Enter's other half goes with it, from the queue (the
	   keyboard's CR LF, or a terminal's) or the one MMInkey would make after a terminal's CR alone. It was left for
	   whatever read the console next: after an INPUT or a LINE INPUT, INKEY$ gave CHR$(10), so that "press any key" did
	   not wait (the conformance tests, 11 December 2026). 1 if it was there. A terminal's LF may still be on its way: it
	   has 3 ms, unless something else comes first, and one later than that is dropped by the next MMgetchar (prevchar) */
	int __attribute__((section(".extra"), noinline)) EnterLF(void) {
	    crseen = 0;
	    InkeyTimer = 0;
	    while(ConsoleRxBufHead == ConsoleRxBufTail && InkeyTimer < 3);
	    if(ConsoleRxBufHead == ConsoleRxBufTail || ConsoleRxBuf[ConsoleRxBufTail] != '\n') return 0;
	    getConsole();
	    return 1;
	}

 	int MMInkey(void) {
	    unsigned int c = -1;                                            // default no character
	    unsigned int tc = -1;                                           // default no character
	    unsigned int ttc = -1;                                          // default no character
	    static unsigned int c1 = -1;
	    static unsigned int c2 = -1;
	    static unsigned int c3 = -1;
	    static unsigned int c4 = -1;

	    if(InkeyUngotN) return InkeyUngot[--InkeyUngotN];             // a key given back comes first
	    if(c1 != -1) {                                                  // check if there are discarded chars from a previous sequence
	        c = c1; c1 = c2; c2 = c3; c3 = c4; c4 = -1;                 // shuffle the queue down
	        return c;                                                   // and return the head of the queue
	    }

	    c = getConsole();                                               // do discarded chars so get the char
        /* OSK taps should always reach the console RX queue while the
           keyboard is visible - including during PRESS-ANY-KEY prompts and
           any other input poll that calls MMInkey directly (cmd_list,
           INPUT, etc). Only run when nothing arrived this poll so we don't
           add work to the hot path. (The PicoMite's.) */
        if (c == (unsigned int)-1 && osk_state && OSK_IsActive())
        {
            ProcessTouch();
            c = getConsole();
        }
	    if(c == '\r'){
	    	crseen = 1;
	    	InkeyTimer = 0;
	    }
	    if(c==-1 && InkeyTimer>2 && crseen && sendCRLF == 3){    // a terminal's CR alone: Enter as the keyboard's CR LF
	    	c='\n';                                                     // (not with OPTION CRLF CR or LF, nor OPTION PICOMITE's CR)
	    }
	    if(!(c==-1 || c=='\r'))crseen=0;
	    if(c == 0x1b) {
	        InkeyTimer = 0;                                             // start the timer
	        while((c = getConsole()) == -1 && InkeyTimer < 30);         // get the second char with a delay of 30mS to allow the next char to arrive
	        if(c == 'O'){   //support for many linux terminal emulators
	            while((c = getConsole()) == -1 && InkeyTimer < 50);        // delay some more to allow the final chars to arrive, even at 1200 baud
	            if(c == 'P') return F1;
	            if(c == 'Q') return F2;
	            if(c == 'R') return F3;
	            if(c == 'S') return F4;
	            if(c == 'T') return F5;
	            if(c == '2'){
	                while((tc = getConsole()) == -1 && InkeyTimer < 70);        // delay some more to allow the final chars to arrive, even at 1200 baud
	                if(tc == 'R') return F3 + 0x20;
	                c1 = 'O'; c2 = c; c3 = tc; return 0x1b;                 // not a valid 4 char code
	            }
	            c1 = 'O'; c2 = c; return 0x1b;                 // not a valid 4 char code
	        }
	        if(c != '[') { c1 = c; return 0x1b; }                       // must be a square bracket
	        while((c = getConsole()) == -1 && InkeyTimer < 50);         // get the third char with delay
	        if(c == 'A') return UP;                                     // the arrow keys are three chars
	        if(c == 'B') return DOWN;
	        if(c == 'C') return RIGHT;
	        if(c == 'D') return LEFT;
	        if(c < '1' && c > '6') { c1 = '['; c2 = c; return 0x1b; }   // the 3rd char must be in this range
	        while((tc = getConsole()) == -1 && InkeyTimer < 70);        // delay some more to allow the final chars to arrive, even at 1200 baud
	        if(tc == '~') {                                             // all 4 char codes must be terminated with ~
	            if(c == '1') return HOME;
	            if(c == '2') return INSERT;
	            if(c == '3') return DEL;
	            if(c == '4') return END;
	            if(c == '5') return PUP;
	            if(c == '6') return PDOWN;
	            c1 = '['; c2 = c; c3 = tc; return 0x1b;                 // not a valid 4 char code
	        }
	        while((ttc = getConsole()) == -1 && InkeyTimer < 90);       // get the 5th char with delay
	        if(ttc == '~') {                                            // must be a ~
	            if(c == '1') {
	                if(tc >='1' && tc <= '5') return F1 + (tc - '1');   // F1 to F5
	                if(tc >='7' && tc <= '9') return F6 + (tc - '7');   // F6 to F8
	            }
	            if(c == '2') {
	                if(tc =='0' || tc == '1') return F9 + (tc - '0');   // F9 and F10
	                if(tc =='3' || tc == '4') return F11 + (tc - '3');  // F11 and F12
	                //if(tc =='5') return F3 + 0x20;                      // SHIFT-F3
                    if(tc =='5' || tc=='6') return F3 + 0x20 + tc-'5';   // SHIFT-F3 and F4
                    if(tc =='8' || tc=='9') return F5 + 0x20 + tc-'8';   // SHIFT-F5 and F6
	            }
                    if(c == '3') {
                    if(tc >='1' && tc <= '4') return F7 + 0x20 + (tc - '1');   // SHIFT-F7 to F10
                }
                //NB: SHIFT F1, F2,F9,F10, F11 and F12 don't appear to generate anything
            }
	        // nothing worked so bomb out
	        c1 = '['; c2 = c; c3 = tc; c4 = ttc;
	        return 0x1b;
	    }
	    return c;
	}

/*
	int MMInkey(void) {
	    unsigned int c = -1;                                            // default no character
	    unsigned int tc = -1;                                           // default no character
	    unsigned int ttc = -1;                                          // default no character
	    static unsigned int c1 = -1;
	    static unsigned int c2 = -1;
	    static unsigned int c3 = -1;
	    static unsigned int c4 = -1;
	    static int crseen = 0;

	    if(c1 != -1) {                                                  // check if there are discarded chars from a previous sequence
	        c = c1; c1 = c2; c2 = c3; c3 = c4; c4 = -1;                 // shuffle the queue down
	        return c;                                                   // and return the head of the queue
	    }

	    c = getConsole();                                               // do discarded chars so get the char
	    if(c == '\r'){
	    	crseen = 1;
	    	InkeyTimer = 0;
	    }
	    if(c==-1 && InkeyTimer>2 && crseen){
	    	c='\n';
	    }
	    if(!(c==-1 || c=='\r'))crseen=0;
	    if(c == 0x1b) {
	        InkeyTimer = 0;                                             // start the timer
	        while((c = getConsole()) == -1 && InkeyTimer < 30);         // get the second char with a delay of 30mS to allow the next char to arrive
	        if(c == 'O'){   //support for many linux terminal emulators
	            while((c = getConsole()) == -1 && InkeyTimer < 50);        // delay some more to allow the final chars to arrive, even at 1200 baud
	            if(c == 'P') return F1;
	            if(c == 'Q') return F2;
	            if(c == 'R') return F3;
	            if(c == 'S') return F4;
	            if(c == 'T') return F5;
	            if(c == '2'){
	                while((tc = getConsole()) == -1 && InkeyTimer < 70);        // delay some more to allow the final chars to arrive, even at 1200 baud
	                if(tc == 'R') return F3 + 0x20;
	                c1 = 'O'; c2 = c; c3 = tc; return 0x1b;                 // not a valid 4 char code
	            }
	            c1 = 'O'; c2 = c; return 0x1b;                 // not a valid 4 char code
	        }
	        if(c != '[') { c1 = c; return 0x1b; }                       // must be a square bracket
	        while((c = getConsole()) == -1 && InkeyTimer < 50);         // get the third char with delay
	        if(c == 'A') return UP;                                     // the arrow keys are three chars
	        if(c == 'B') return DOWN;
	        if(c == 'C') return RIGHT;
	        if(c == 'D') return LEFT;
	        if(c < '1' && c > '6') { c1 = '['; c2 = c; return 0x1b; }   // the 3rd char must be in this range
	        while((tc = getConsole()) == -1 && InkeyTimer < 70);        // delay some more to allow the final chars to arrive, even at 1200 baud
	        if(tc == '~') {                                             // all 4 char codes must be terminated with ~
	            if(c == '1') return HOME;
	            if(c == '2') return INSERT;
	            if(c == '3') return DEL;
	            if(c == '4') return END;
	            if(c == '5') return PUP;
	            if(c == '6') return PDOWN;
	            c1 = '['; c2 = c; c3 = tc; return 0x1b;                 // not a valid 4 char code
	        }
	        while((ttc = getConsole()) == -1 && InkeyTimer < 90);       // get the 5th char with delay
	        if(ttc == '~') {                                            // must be a ~
	            if(c == '1') {
	                if(tc >='1' && tc <= '5') return F1 + (tc - '1');   // F1 to F5
	                if(tc >='7' && tc <= '9') return F6 + (tc - '7');   // F6 to F8
	            }
	            if(c == '2') {
	                if(tc =='0' || tc == '1') return F9 + (tc - '0');   // F9 and F10
	                if(tc =='3' || tc == '4') return F11 + (tc - '3');  // F11 and F12
	                if(tc =='5') return F3 + 0x20;                      // SHIFT-F3
	            }
	        }
	        // nothing worked so bomb out
	        c1 = '['; c2 = c; c3 = tc; c4 = ttc;
	        return 0x1b;
	    }
	    return c;
	}

*/
	// get a keystroke from the console.  Will wait forever for input
		// if the char is a cr then replace it with a newline (lf)
	int MMgetchar(int update) {
		    int c;
		    static char prevchar = 0;
	//	    static char sendesc = 0;
		    loopback:
		    do {
//		       ProcessTouch();
		       ShowCursor(1);
		       CursorFollowMouse();                                   // (a linked GUI cursor follows the mouse here too)
		       if(PrintScreenPending) PrintScreenNow();               // OPTION PRINTSCREEN: Print Screen or Ctrl-\ in INPUT
		       c = MMInkey();
		       if(update && Option.showstatus)PrintStatus(0);
		       if(c == -1 && ThreadCount) ThreadPoll();              // INPUT in a program with threads: they run meanwhile
		                                                            // (the line keeps its place: the print position is each
		                                                            // thread's own, Thread.c)
		    } while(c == -1);
		    if(sleeping){
				GPIO_InitTypeDef GPIO_InitStruct = {0};
			    GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
			    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
			    GPIO_InitStruct.Pull = GPIO_NOPULL;
			    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
			    GPIO_InitStruct.Alternate = GPIO_AF14_LTDC;
			    HAL_GPIO_Init(GPIOI, &GPIO_InitStruct);
		    	sleeping=0;
		    }
	    	if(Option.sleep)SleepTimer=Option.sleep*1000*60;
	//	    if(sendesc==0){
	//	    	sendesc=1;
	//	    	SerUSBPutS("\033[20h"); //tell the terminal to send CRLF
	//	    }
		    ShowCursor(0);
		    if(c == '\n' && prevchar == '\r') {
		        prevchar = 0;
		        goto loopback;
		    }
		    prevchar = c;
		    if(c == '\r' && EnterLF()) prevchar = 0;               // (its LF has gone: one that comes now is a key)
		    if(c == '\n') c = '\r';
		    return c;
		}
		// put a character out to the serial console
		char MMputchar(char c) {
		    int n = c == '\t' ? ConsoleTab() : IsPrint(c) ? 1 : 0;  // (the columns it takes)
		    putConsole(c);
		    if(ConsoleRedirect) return c;                               // sent to #n: the console's column stays, and a listing
		                                                                // is not wrapped (the PicoMite's)
		    MMCharPos += n;
		    if(c == '\r') {
		        MMCharPos = 1;
		    }
		    return c;
		}
#define SetupTime 22
//void uSec(unsigned int us) {
//  us=us*ticks_per_microsecond-SetupTime;
//  unsigned int start= _HAL_TIM_GET_COUNTER(&htim5);
//  while (ReadCoreTimer()<us);
//}
// Wait ucnt microseconds. TIM16 counts 0 to 49999 at 1 MHz, so its wrap is taken into account at every reading. (It was taken as
// a 16 bit count from the start: a wait that the wrap fell into ended early, a PAUSE 1.4 in 35, and one over 65535, such as
// the 250 ms of STEPPER's G28 at the switch, never ended.)
void uSec(unsigned int ucnt)
{
	uint32_t last = TIM16->CNT;
	while(ucnt) {
		uint32_t now = TIM16->CNT, gone = now >= last ? now - last : now + 50000 - last;
		if(gone >= ucnt) return;
		ucnt -= gone;
		last = now;
	}
}
void shortpause(unsigned int ticks){
	  WriteCoreTimer(0);
	  while (ReadCoreTimer()<ticks);
}
void MM_Delay(int n){
	while(n--){
		uSec(1000);
    	routinechecks(1);
	}
}
void SoftReset(void){
	// what waits for the serial console goes first (OPTION WEB ... and others printed a line and lost the end of it): not in
	// an interrupt, WATCHDOG's, where nothing would send it
	for(uint32_t t = HAL_GetTick(); __get_IPSR() == 0 && ConsoleTxBufHead != ConsoleTxBufTail && HAL_GetTick() - t < 500; ) {}
	_reset_magic = SOFTRESET_MAGIC;
	NVIC_SystemReset();
}

// The loader's text: every line ends with its source, "'|n" (line n of the program) or "'|name,n" (line
// n of an #INCLUDE file).  The image keeps the source in each line's header instead (see T_NEWLINE_HDR),
// and the file names in comment lines at its top: the program's (file 1), then each #INCLUDE file's in the
// order they appear (files 2 on).  CollectIncludes() numbers them before the first line is written,
// LineSource() takes the marker off a line into tknfile/tknline/tknfilename, and the name lines are
// written after the program's own.
#define MAXINCLUDES 249
static int nincludes;
static char *includes[MAXINCLUDES];                                 // in the loader's text, each "name," unterminated
static char includename[FF_MAX_LFN];

static char *FindMarker(char *line, char *end) {                    // the last "'|" in the line: the loader's marker
    char *m = NULL;
    for(char *q = line; q + 1 < end; q++) if(q[0] == '\'' && q[1] == '|') m = q;
    return m;
}

static int IncludeIndex(char *name, int len) {                      // 2 for the first #INCLUDE file, 0 if unknown
    for(int i = 0; i < nincludes; i++)
        if(strncmp(includes[i], name, len) == 0 && includes[i][len] == ',') return i + 2;
    return 0;
}

static void CollectIncludes(char *pm) {
    nincludes = 0;
    while(*pm) {
        char *end = pm, *m, *c;
        while(*end && *end != '\n' && *end != '\r') end++;
        if((m = FindMarker(pm, end)) != NULL) {
            for(c = m + 2; c < end && *c != ','; c++);
            if(c < end && !IncludeIndex(m + 2, c - (m + 2))) {
                if(nincludes >= MAXINCLUDES) error("Too many #INCLUDE files");
                includes[nincludes++] = m + 2;
            }
        }
        pm = end;
        while(*pm == '\n' || *pm == '\r') pm++;
    }
}

static void LineSource(char *line) {
    char *m = FindMarker(line, line + strlen(line)), *c;
    tknfile = 1; tknline = 0; tknfilename = NULL;
    if(m == NULL) return;
    *m = 0;                                                         // the line ends where its marker began
    if((c = strchr(m + 2, ',')) != NULL) {
        int len = c - (m + 2);
        tknfile = IncludeIndex(m + 2, len);
        if(len >= FF_MAX_LFN) len = FF_MAX_LFN - 1;
        memcpy(includename, m + 2, len); includename[len] = 0;
        tknfilename = includename;
        tknline = atoi(c + 1);
    } else
        tknline = atoi(m + 2);
    if(tknline > LHDR_MAXLINE) error("More than % lines in a file", LHDR_MAXLINE);
    if(Option.profile) while(strlen(line) < 4) strcat(line, " ");   // the profiler counts in 8-byte slots: keep lines apart
}

// start a hand-built line with its header for tknfile/tknline (the skip byte is set by SetLineSkip)
static char *PutLineHeader(char *q) {
    *q++ = T_NEWLINE;
    *q++ = LHDR_SKIPMAX + 1;
    *q++ = LHDR_MIN + tknfile - 1;
    *q++ = LHDR_MIN + tknline / 250;
    *q++ = LHDR_MIN + tknline % 250;
    return q;
}

static void SetLineSkip(char *line) {                               // as tokenise() does at the end of a line
    int k = 0;
    while(!(line[k] == 0 && line[k + 1] == 0)) k++;
    line[1] = (k + 1 > LHDR_SKIPMAX) ? LHDR_SKIPMAX + 1 : k + 1;
}

// The symbols' counting pass (Symbols.c): the program's lines read as the image writers below read them, and
// tokenised, which records each name; the output is discarded.  (The name lines are comments, without names, and
// a RUN line keeps its argument as text.)  A line read here in another way than the writers read it is harmless:
// a name not counted is written as text.
static void SymCountProgram(char *pm) {
    char *p, prevchar = 0;
    SymRawBlock = 0;
    while(*pm) {
        p = inpbuf;
        while(!(*pm == 0 || *pm == '\r' || (*pm == '\n' && prevchar != '\r'))) {
            if(*pm == TAB) {
                do {*p++ = ' ';
                    if((p - inpbuf) >= MAXSTRLEN) goto done;        // (the writer reports the line)
                } while((p - inpbuf) % 2);
            } else {
                if(IsPrint(*pm)) {
                    *p++ = *pm;
                    if((p - inpbuf) >= MAXSTRLEN) goto done;
                }
            }
            prevchar = *pm++;
        }
        if(*pm) prevchar = *pm++;
        *p = 0;
        if(*inpbuf == 0 && (*pm == 0 || (!IsPrint(*pm) && pm[1] == 0))) break;
        LineSource(inpbuf);
        if(toupper(inpbuf[0])=='R' && toupper(inpbuf[1])=='U' && toupper(inpbuf[2])=='N' && (strlen(inpbuf)==3 || inpbuf[3]==' '))
            continue;
        if(tokenise(false)) break;
    }
done:
    SymRawBlock = 0;
}

// takes a pointer to RAM containing a program (in clear text) and writes it to program flash in tokenised format
/* Program memory cleared for an image of size bytes, and the writer's pointer put at its start. Program memory is the
   SDRAM's (V8: Memory.h PROGRAM_RAM), so this never touches the flash; the image's size is checked as it is written. */
void ProgramFlashErase(int size) {
    FlashWriteInit((uint32_t)ProgMemory);
}

// a program that could not be written whole is not left part written: program memory an empty program, as the
// PicoMite's loader leaves it, before the error is reported (SaveProgramToFlash)
static void ProgramEmpty(void) {
    ProgramFlashErase(0);
    FlashWriteByte(0); FlashWriteByte(0); FlashWriteByte(0);        // an empty program
    FlashWriteClose();
    SymTabProg = NULL;
}

// program memory made the len bytes of the image at img, whose CSUB records hold their addresses there already
// (FLASH LOAD, ImageSlots.c)
void ProgramImageToFlash(const char *img, int len) {
    SCB_CleanInvalidateDCache();
    ProgramFlashErase(len);
    SymTabProg = NULL;                                              // the old image's symbol table went with the erase
    for(int k = 0; k < len; k++) FlashWriteByte(img[k]);
    FlashWriteClose();
    SCB_CleanInvalidateDCache();
    SymSetProgram(ProgMemory);                                      // its own table: LIST or EDIT may follow on the line
}

void OPTSIZE SaveProgramToFlash(char *pm, int msg, char *fname, int size) {
    char *p, fontnbr, prevchar = 0, buf[TKNBUFSIZE];
    CommandToken endtoken;
    int nbr, i, n, SaveSizeAddr, linelong = 0;                  // (linelong: a line that #DEFINEs made MAXSTRLEN long)
    uint32_t storedupdates[MAXCFUNCTION], updatecount=0, realflashsave;
    char *SavedLinePtr = CurrentLinePtr;                            // (the scan below points it at each line, for its errors)
	SCB_CleanInvalidateDCache();
	clearrepeat();
    mycpy(buf, tknbuf, TKNBUFSIZE);                                // save the token buffer because we are going to use it
    ProgramFlashErase(size);
    nbr = 0;
    // this is used to count the number of bytes written to flash
    CollectIncludes(pm);                                        // number the #INCLUDE files first
    SymTabProg = NULL;                                          // the old image's symbol table went with the erase
    if(SymBegin(pm)) { SymCountProgram(pm); SymRank(); }       // the names: counted, then given their symbols (Symbols.c)
    for(int f = 0; f <= nincludes; f++) {                       // the name lines: the program's, then its #INCLUDE files'
        inpbuf[0]=39; inpbuf[1]=IMAGE_TAG; inpbuf[2]=IMAGE_FORMAT;   // ' then the format's stamp (see IMAGE_TAG)
        if(f == 0)
            memcpy(&inpbuf[IMAGE_NAME],fname,strlen(fname)+1);
        else {
            int len = strchr(includes[f - 1], ',') - includes[f - 1];
            memcpy(&inpbuf[IMAGE_NAME], includes[f - 1], len); inpbuf[IMAGE_NAME + len] = 0;
        }
        tknfile = f + 1; tknline = 0; tknfilename = NULL;       // line 0 marks a name line (and on the first, the format)
        if(tokenise(false)) goto toolong;                       // turn into executable code
        p = tknbuf;
        while(!(p[0] == 0 && p[1] == 0)) {
            FlashWriteByte(*p++); nbr++;

            if((realflashpointer - (uint32_t)ProgMemory) >= PROG_FLASH_SIZE - 5)
                goto exiterror1;
        }
        FlashWriteByte(0); nbr++;                              // terminate that line in flash
    }
	routinechecks(1);
    while(*pm) {
        p = inpbuf;
        while(!(*pm == 0 || *pm == '\r' || (*pm == '\n' && prevchar != '\r'))) {
            if(*pm == TAB) {
                do {*p++ = ' ';
                    if((p - inpbuf) >= MAXSTRLEN) { linelong = 1; goto exiterror1; }
                } while((p - inpbuf) % 2);
            } else {
                if(IsPrint(*pm)) {
                    *p++ = *pm;
                    if((p - inpbuf) >= MAXSTRLEN) { linelong = 1; goto exiterror1; }
                }
            }
            prevchar = *pm++;
        }
        if(*pm) prevchar = *pm++;                                   // step over the end of line char but not the terminating zero
        *p = 0;                                                     // terminate the string in inpbuf

        if(*inpbuf == 0 && (*pm == 0 || (!IsPrint(*pm) && pm[1] == 0))) break; // don't save a trailing newline
        LineSource(inpbuf);                                         // its file and line go into its header

        if(toupper(inpbuf[0])=='R' && toupper(inpbuf[1])=='U' && toupper(inpbuf[2])=='N' && (strlen(inpbuf)==3 || inpbuf[3]==' ')){
			// RUN keeps its argument as text (a file name must not be tokenised), so the line is built
			// here as tokenise() would build it: the line header, the token, the argument and three
			// zeros.  It used to be strcpy'd without the header or the zeros, so the copy below ran on
			// into whatever an earlier line had left in tknbuf, and a bare RUN memmove'd (size_t)-1 bytes.
			char *q = tknbuf, *arg = inpbuf + (inpbuf[3] ? 4 : 3);
			q = PutLineHeader(q);
			q = commandtbl_put(q, GetCommandValue("RUN"));
			while(*arg) *q++ = *arg++;
			*q++ = 0; *q++ = 0; *q++ = 0;
			SetLineSkip(tknbuf);
        } else if(tokenise(false)) goto toolong;                           // turn into executable code (or the line is too long)
        p = tknbuf;
        while(!(p[0] == 0 && p[1] == 0)) {
            FlashWriteByte(*p++); nbr++;

            if((realflashpointer - (uint32_t)ProgMemory) >= PROG_FLASH_SIZE - 5)
                goto exiterror1;
        }
        FlashWriteByte(0); nbr++;                              // terminate that line in flash
    	routinechecks(1);
    }
    FlashWriteByte(0);
    for(int z = 0; z < 4; z++) FlashWriteByte(0);                 // a word of zeros after the end, so a scan from the last line never meets the 0xFF marker (the PicoMite's bc0c157)
    FlashWriteAlign();                                            // this will flush the buffer and step the flash write pointer to the next word boundary
    if(SymTableSize()) {                                          // the symbol table: after the marker, before the CSUB records (Symbols.h)
        if((realflashpointer - (uint32_t)ProgMemory) + SymTableSize() >= PROG_FLASH_SIZE - 8) goto exiterror1;
        SymTableWrite(FlashWriteByte, realflashpointer - (uint32_t)ProgMemory);
    }
    SymEnd();
    // now we must scan the program looking for CFUNCTION/CSUB/DEFINEFONT statements, extract their data and program it into the flash used by  CFUNCTIONs
     // programs are terminated with two zero bytes and one or more bytes of 0xff.  The CFunction area starts immediately after that.
     // the format of a CFunction/CSub/Font in flash is:
     //   Unsigned Int - Address of the CFunction/CSub in program memory (points to the token representing the "CFunction" keyword) or NULL if it is a font
     //   Unsigned Int - The length of the CFunction/CSub/Font in bytes including the Offset (see below)
     //   Unsigned Int - The Offset (in words) to the main() function (ie, the entry point to the CFunction/CSub).  Omitted in a font.
     //   word1..wordN - The CFunction/CSub/Font code
     // The next CFunction/CSub/Font starts immediately following the last word of the previous CFunction/CSub/Font
    int firsthex=1;
    realflashsave= realflashpointer;
    p = (char *)ProgMemory;                                              // start scanning program memory
    while(*p != 0xff) {
    	nbr++;
    	if((nbr % 256)==0){
        	routinechecks(1);
    	}
        if(*p == 0) p++;                                            // if it is at the end of an element skip the zero marker
        if(*p == 0) break;                                          // end of the program
        if(*p == T_NEWLINE) {
            CurrentLinePtr = p;
            p += T_NEWLINE_HDR;                                                    // skip the newline token (and its header)
        }
        if(*p == T_LINENBR) p += 3;                                 // step over the line number

        skipspace(p);
        if(*p == T_LABEL) {
            p += p[1] + 2;                                          // skip over the label
            skipspace(p);                                           // and any following spaces
        }
        CommandToken tkn = commandtbl_at(p);
        if(tkn == cmdCSUB || tkn == GetCommandValue("DefineFont")) {      // found a CFUNCTION, CSUB or DEFINEFONT token
            if(tkn == GetCommandValue("DefineFont")) {
             endtoken = GetCommandValue("End DefineFont");
             p += sizeof(CommandToken);                                                // step over the token
             skipspace(p);
             if(*p == '#') p++;
             fontnbr = getint(p, 1, FONT_TABLE_SIZE);
                                                 // font 6 has some special characters, some of which depend on font 1
             if(fontnbr == 1 || fontnbr == 6 || fontnbr == 7) error("Cannot redefine fonts 1, 6 or 7");
             realflashpointer+=4;
             skipelement(p);                                     // go to the end of the command
             p--;
//            } else if(*p == GetCommandValue("DefineData")) {
//                endtoken = GetCommandValue("End DefineData");
//                fontnbr = 0;
            } else {
                endtoken = GetCommandValue("End CSub");
                realflashpointer+=4;
                fontnbr = 0;
                p += sizeof(CommandToken) - 1;                // the p++ below finishes stepping over the CSUB token
                firsthex=0;
            }
             SaveSizeAddr = realflashpointer;                                // save where we are so that we can write the CFun size in here
             realflashpointer+=4;
             p++;
             skipspace(p);
             if(!fontnbr) {
                 if(!isnamestart(*p))  error("Function name");
                 do { p++; } while(isnamechar(*p));
                 skipspace(p);
                 if(!(IsxDigit(p[0]) && IsxDigit(p[1]) && IsxDigit(p[2]))) {
                     skipelement(p);
                     p++;
                    if(*p == T_NEWLINE) {
                        CurrentLinePtr = p;
                        p += T_NEWLINE_HDR;                                        // skip the newline token (and its header)
                    }
                    if(*p == T_LINENBR) p += 3;                     // skip over a line number
                 }
             }
             do {
                 while(*p && *p != '\'') {
                     skipspace(p);
                     n = 0;
                     for(i = 0; i < 8; i++) {
                         if(!IsxDigit(*p)) error("Invalid hex word");
                         if((int)((char *)realflashpointer - ProgMemory) >= PROG_FLASH_SIZE - 5) error("Not enough memory");
                         n = n << 4;
                         if(*p <= '9')
                             n |= (*p - '0');
                         else
                             n |= (toupper(*p) - 'A' + 10);
                         p++;
                     }
                     realflashpointer+=4;
                     skipspace(p);
                     if(firsthex){
                    	 firsthex=0;
                    	 if(((n>>16) & 0xff) < 0x20)error("Can't define non-printing characters");
                     }
                 }
                 // we are at the end of a embedded code line
                 while(*p) p++;                                      // make sure that we move to the end of the line
                 p++;                                                // step to the start of the next line
                 if(*p == 0) error("Missing END declaration");
                 if(*p == T_NEWLINE) {
                     CurrentLinePtr = p;
                     p += T_NEWLINE_HDR;                                            // skip the newline token (and its header)
                 }
                 if(*p == T_LINENBR) p += 3;                         // skip over the line number
                 skipspace(p);
             } while(commandtbl_at(p) != endtoken);
             storedupdates[updatecount++]=realflashpointer - SaveSizeAddr - 4;
         }
         while(*p) p++;                                              // look for the zero marking the start of the next element
     }
    realflashpointer = realflashsave ;
    updatecount=0;
    p = (char *)ProgMemory;                                              // start scanning program memory
     while(*p != 0xff) {
     	nbr++;
     	if((nbr % 256)==0){
        	routinechecks(1);
     	}
         if(*p == 0) p++;                                            // if it is at the end of an element skip the zero marker
         if(*p == 0) break;                                          // end of the program
         if(*p == T_NEWLINE) {
             CurrentLinePtr = p;
             p += T_NEWLINE_HDR;                                                    // skip the newline token (and its header)
         }
         if(*p == T_LINENBR) p += 3;                                 // step over the line number

         skipspace(p);
         if(*p == T_LABEL) {
             p += p[1] + 2;                                          // skip over the label
             skipspace(p);                                           // and any following spaces
         }
         CommandToken tkn = commandtbl_at(p);
         if(tkn == cmdCSUB || tkn == GetCommandValue("DefineFont")) {      // found a CFUNCTION, CSUB or DEFINEFONT token
         if(tkn == GetCommandValue("DefineFont")) {      // found a CFUNCTION, CSUB or DEFINEFONT token
             endtoken = GetCommandValue("End DefineFont");
             p += sizeof(CommandToken);                                                // step over the token
             skipspace(p);
             if(*p == '#') p++;
             fontnbr = getint(p, 1, FONT_TABLE_SIZE);
                                                 // font 6 has some special characters, some of which depend on font 1
             if(fontnbr == 1 || fontnbr == 6 || fontnbr == 7) error("Cannot redefine fonts 1, 6, or 7");

             FlashWriteWord(fontnbr - 1);             // a low number (< FONT_TABLE_SIZE) marks the entry as a font
             skipelement(p);                                     // go to the end of the command
             p--;
         } else {
             endtoken = GetCommandValue("End CSub");
             FlashWriteWord((unsigned int)p);               // if a CFunction/CSub save a pointer to the declaration
             fontnbr = 0;
             p += sizeof(CommandToken) - 1;                // the p++ below finishes stepping over the CSUB token
         }
            SaveSizeAddr = realflashpointer;                                // save where we are so that we can write the CFun size in here
             FlashWriteWord(storedupdates[updatecount++]);                        // leave this blank so that we can later do the write
             p++;
             skipspace(p);
             if(!fontnbr) {
                 if(!isnamestart(*p))  error("Function name");
                 do { p++; } while(isnamechar(*p));
                 skipspace(p);
                 if(!(IsxDigit(p[0]) && IsxDigit(p[1]) && IsxDigit(p[2]))) {
                     skipelement(p);
                     p++;
                    if(*p == T_NEWLINE) {
                        CurrentLinePtr = p;
                        p += T_NEWLINE_HDR;                                        // skip the newline token (and its header)
                    }
                    if(*p == T_LINENBR) p += 3;                     // skip over a line number
                 }
             }
             do {
                 while(*p && *p != '\'') {
                     skipspace(p);
                     n = 0;
                     for(i = 0; i < 8; i++) {
                         if(!IsxDigit(*p)) error("Invalid hex word");
                         if((int)((char *)realflashpointer - ProgMemory) >= PROG_FLASH_SIZE - 5) error("Not enough memory");
                         n = n << 4;
                         if(*p <= '9')
                             n |= (*p - '0');
                         else
                             n |= (toupper(*p) - 'A' + 10);
                         p++;
                     }

                     FlashWriteWord(n);
                     skipspace(p);
                 }
                 // we are at the end of a embedded code line
                 while(*p) p++;                                      // make sure that we move to the end of the line
                 p++;                                                // step to the start of the next line
                 if(*p == 0) error("Missing END declaration");
                 if(*p == T_NEWLINE) {
                    CurrentLinePtr = p;
                    p += T_NEWLINE_HDR;                                        // skip the newline token (and its header)
                 }
                 if(*p == T_LINENBR) p += 3;                     // skip over a line number
                 skipspace(p);
             } while(commandtbl_at(p) != endtoken);
         }
         while(*p) p++;                                              // look for the zero marking the start of the next element
     }
     FlashWriteWord(0xffffffff);                                // make sure that the end of the CFunctions is terminated with an erased word
     FlashWriteClose();                                              // this will flush the buffer and step the flash write pointer to the next word boundary

    if(msg) {                                                       // if requested by the caller, print an informative message
        if(MMCharPos > 1) MMPrintString("\r\n");                    // message should be on a new line
        MMPrintString("Saved ");
        IntToStr(tknbuf, nbr + 3, 10);
        MMPrintString(tknbuf);
        MMPrintString(" bytes\r\n");
    }
    memcpy(tknbuf, buf, TKNBUFSIZE);                                // restore the token buffer in case there are other commands in it
    CurrentLinePtr = SavedLinePtr;                                  // not left on the program's last line: a command that loads
	clearrepeat();                                                  // a program and goes on (FM after EDIT's F1) is still not
    ConsoleRxBufHead = ConsoleRxBufTail = 0;                        // in a program. Not the send queue: what was printed just
                                                                    // before CHAIN or RUN was lost
//    SCB_EnableICache() ;
//    SCB_EnableDCache() ;
    return;

    // a line too long to tokenise: end the program written so far, then report it
    toolong:
        SymEnd();
        FlashWriteByte(0); FlashWriteByte(0); FlashWriteByte(0);    // terminate the program in flash
        FlashWriteClose();
        ProgramEmpty();                                             // (no part of a program left: the PicoMite's)
        error("$", tknerrmsg);

    // we only get here in an error situation while writing the program to flash
    exiterror1:
        SymEnd();
        FlashWriteByte(0); FlashWriteByte(0); FlashWriteByte(0);    // terminate the program in flash
        FlashWriteClose();
        ProgramEmpty();
        error(linelong ? "Line is too long" : "Not enough memory");  // (the PicoMite's: a line, or the program, too long)
}

// takes a pointer to RAM containing a program (in clear text) and writes it to memory in tokenised format
uint32_t OPTSIZE SaveProgramToMemory(char *pm, int msg, char *fname) {
    char *p, fontnbr, prevchar = 0, buf[TKNBUFSIZE];
    CommandToken endtoken;
    int nbr, i, n, SaveSizeAddr, linelong = 0;                  // (linelong: a line that #DEFINEs made MAXSTRLEN long)
	SCB_CleanInvalidateDCache();
    uint32_t storedupdates[MAXCFUNCTION], updatecount=0, realmemsave, retvalue;
    char *SavedLinePtr = CurrentLinePtr;                            // (the scan below points it at each line, for its errors)
	clearrepeat();
    mycpy(buf, tknbuf, TKNBUFSIZE);                                // save the token buffer because we are going to use it
    SDMemory=GetMemory(512*1024);
    realmempointer=(uint32_t)SDMemory;
    mymemset(SDMemory,0xFF,512*1024);
    nbr = 0;
    // this is used to count the number of bytes written to flash
    CollectIncludes(pm);                                        // number the #INCLUDE files first
    if(SymBegin(pm)) { SymCountProgram(pm); SymRank(); }       // the names: counted, then given their symbols (Symbols.c)
    for(int f = 0; f <= nincludes; f++) {                       // the name lines: the program's, then its #INCLUDE files'
        inpbuf[0]=39; inpbuf[1]=IMAGE_TAG; inpbuf[2]=IMAGE_FORMAT;   // ' then the format's stamp (see IMAGE_TAG)
        if(f == 0)
            memcpy(&inpbuf[IMAGE_NAME],fname,strlen(fname)+1);
        else {
            int len = strchr(includes[f - 1], ',') - includes[f - 1];
            memcpy(&inpbuf[IMAGE_NAME], includes[f - 1], len); inpbuf[IMAGE_NAME + len] = 0;
        }
        tknfile = f + 1; tknline = 0; tknfilename = NULL;       // line 0 marks a name line (and on the first, the format)
        if(tokenise(false)) goto toolong;                       // turn into executable code
        p = tknbuf;
        while(!(p[0] == 0 && p[1] == 0)) {
            MemWriteByte(*p++); nbr++;

            if((realmempointer - (uint32_t)SDMemory) >= PROG_FLASH_SIZE - 5)
                goto exiterror1;
        }
        MemWriteByte(0); nbr++;                              // terminate that line in flash
    }
	routinechecks(1);
    while(*pm) {
        p = inpbuf;
        while(!(*pm == 0 || *pm == '\r' || (*pm == '\n' && prevchar != '\r'))) {
            if(*pm == TAB) {
                do {*p++ = ' ';
                    if((p - inpbuf) >= MAXSTRLEN) { linelong = 1; goto exiterror1; }
                } while((p - inpbuf) % 2);
            } else {
                if(IsPrint(*pm)) {
                    *p++ = *pm;
                    if((p - inpbuf) >= MAXSTRLEN) { linelong = 1; goto exiterror1; }
                }
            }
            prevchar = *pm++;
        }
        if(*pm) prevchar = *pm++;                                   // step over the end of line char but not the terminating zero
        *p = 0;                                                     // terminate the string in inpbuf

        if(*inpbuf == 0 && (*pm == 0 || (!IsPrint(*pm) && pm[1] == 0))) break; // don't save a trailing newline
        LineSource(inpbuf);                                         // its file and line go into its header
        if(toupper(inpbuf[0])=='R' && toupper(inpbuf[1])=='U' && toupper(inpbuf[2])=='N' && (strlen(inpbuf)==3 || inpbuf[3]==' ')){
			// RUN keeps its argument as text (a file name must not be tokenised), so the line is built
			// here as tokenise() would build it: the line header, the token, the argument and three
			// zeros.  It used to be strcpy'd without the header or the zeros, so the copy below ran on
			// into whatever an earlier line had left in tknbuf, and a bare RUN memmove'd (size_t)-1 bytes.
			char *q = tknbuf, *arg = inpbuf + (inpbuf[3] ? 4 : 3);
			q = PutLineHeader(q);
			q = commandtbl_put(q, GetCommandValue("RUN"));
			while(*arg) *q++ = *arg++;
			*q++ = 0; *q++ = 0; *q++ = 0;
			SetLineSkip(tknbuf);
        } else if(tokenise(false)) goto toolong;                           // turn into executable code (or the line is too long)
        p = tknbuf;
        while(!(p[0] == 0 && p[1] == 0)) {
            MemWriteByte(*p++); nbr++;

            if((realmempointer - (uint32_t)SDMemory) >= PROG_FLASH_SIZE - 5)
                goto exiterror1;
        }
        MemWriteByte(0); nbr++;                              // terminate that line in flash
    	routinechecks(1);
    }
    MemWriteByte(0);
    for(int z = 0; z < 4; z++) MemWriteByte(0);                   // a word of zeros after the end (as SaveProgramToFlash)
    MemWriteAlign();                                            // this will flush the buffer and step the flash write pointer to the next word boundary
    if(SymTableSize()) {                                          // the symbol table, as SaveProgramToFlash writes it
        if((realmempointer - (uint32_t)SDMemory) + SymTableSize() >= PROG_FLASH_SIZE - 8) goto exiterror1;
        SymTableWrite(MemWriteByte, realmempointer - (uint32_t)SDMemory);
    }
    SymEnd();
    retvalue=((uint32_t)realmempointer-(uint32_t)SDMemory);    // (the comparison with the image in flash takes in the table)
    // now we must scan the program looking for CFUNCTION/CSUB/DEFINEFONT statements, extract their data and program it into the flash used by  CFUNCTIONs
     // programs are terminated with two zero bytes and one or more bytes of 0xff.  The CFunction area starts immediately after that.
     // the format of a CFunction/CSub/Font in flash is:
     //   Unsigned Int - Address of the CFunction/CSub in program memory (points to the token representing the "CFunction" keyword) or NULL if it is a font
     //   Unsigned Int - The length of the CFunction/CSub/Font in bytes including the Offset (see below)
     //   Unsigned Int - The Offset (in words) to the main() function (ie, the entry point to the CFunction/CSub).  Omitted in a font.
     //   word1..wordN - The CFunction/CSub/Font code
     // The next CFunction/CSub/Font starts immediately following the last word of the previous CFunction/CSub/Font
    realmemsave= realmempointer;
    p = SDMemory;                                              // start scanning program memory
    while(*p != 0xff) {
    	nbr++;
    	if((nbr % 256)==0){
        	routinechecks(1);
    	}
        if(*p == 0) p++;                                            // if it is at the end of an element skip the zero marker
        if(*p == 0) break;                                          // end of the program
        if(*p == T_NEWLINE) {
            CurrentLinePtr = p;
            p += T_NEWLINE_HDR;                                                    // skip the newline token (and its header)
        }
        if(*p == T_LINENBR) p += 3;                                 // step over the line number

        skipspace(p);
        if(*p == T_LABEL) {
            p += p[1] + 2;                                          // skip over the label
            skipspace(p);                                           // and any following spaces
        }
        CommandToken tkn = commandtbl_at(p);
        if(tkn == cmdCSUB || tkn == GetCommandValue("DefineFont")) {      // found a CFUNCTION, CSUB or DEFINEFONT token
			if(tkn == GetCommandValue("DefineFont")) {      // found a CFUNCTION, CSUB or DEFINEFONT token
				 endtoken = GetCommandValue("End DefineFont");
				 p += sizeof(CommandToken);                                                // step over the token
				 skipspace(p);
				 if(*p == '#') p++;
				 fontnbr = getint(p, 1, FONT_TABLE_SIZE);
													 // font 6 has some special characters, some of which depend on font 1
				 if(fontnbr == 1 || fontnbr == 6 || fontnbr == 7) {
					 FreeMemory(SDMemory);
					 error("Cannot redefine fonts 1, 6 or 7");
				 }
				 realmempointer+=4;
				 skipelement(p);                                     // go to the end of the command
				 p--;
			} else {
				endtoken = GetCommandValue("End CSub");
				realmempointer+=4;
				fontnbr = 0;
				p += sizeof(CommandToken) - 1;                // the p++ below finishes stepping over the CSUB token
			}
             SaveSizeAddr = realmempointer;                                // save where we are so that we can write the CFun size in here
             realmempointer+=4;
             p++;
             skipspace(p);
             if(!fontnbr) {
                 if(!isnamestart(*p)){
					 FreeMemory(SDMemory);
                	 error("Function name");
                 }
                 do { p++; } while(isnamechar(*p));
                 skipspace(p);
                 if(!(IsxDigit(p[0]) && IsxDigit(p[1]) && IsxDigit(p[2]))) {
                     skipelement(p);
                     p++;
                    if(*p == T_NEWLINE) {
                        CurrentLinePtr = p;
                        p += T_NEWLINE_HDR;                                        // skip the newline token (and its header)
                    }
                    if(*p == T_LINENBR) p += 3;                     // skip over a line number
                 }
             }
             do {
                 while(*p && *p != '\'') {
                     skipspace(p);
                     n = 0;
                     for(i = 0; i < 8; i++) {
                         if(!IsxDigit(*p)){
        					 FreeMemory(SDMemory);
                        	 error("Invalid hex word");
                         }
                         if((int)((char *)realmempointer - (uint32_t)SDMemory) >= PROG_FLASH_SIZE - 5) error("Not enough memory");
                         n = n << 4;
                         if(*p <= '9')
                             n |= (*p - '0');
                         else
                             n |= (toupper(*p) - 'A' + 10);
                         p++;
                     }
                     realmempointer+=4;
                     skipspace(p);
                 }
                 // we are at the end of a embedded code line
                 while(*p) p++;                                      // make sure that we move to the end of the line
                 p++;                                                // step to the start of the next line
                 if(*p == 0){
					 FreeMemory(SDMemory);
                	 error("Missing END declaration");
                 }
                 if(*p == T_NEWLINE) {
                     CurrentLinePtr = p;
                     p += T_NEWLINE_HDR;                                            // skip the newline token (and its header)
                 }
                 if(*p == T_LINENBR) p += 3;                         // skip over the line number
                 skipspace(p);
             } while(commandtbl_at(p) != endtoken);
             storedupdates[updatecount++]=realmempointer - SaveSizeAddr - 4;
         }
         while(*p) p++;                                              // look for the zero marking the start of the next element
     }
    realmempointer = realmemsave ;
    updatecount=0;
    p = SDMemory;                                              // start scanning program memory
     while(*p != 0xff) {
     	nbr++;
     	if((nbr % 256)==0){
        	routinechecks(1);
     	}
         if(*p == 0) p++;                                            // if it is at the end of an element skip the zero marker
         if(*p == 0) break;                                          // end of the program
         if(*p == T_NEWLINE) {
             CurrentLinePtr = p;
             p += T_NEWLINE_HDR;                                                    // skip the newline token (and its header)
         }
         if(*p == T_LINENBR) p += 3;                                 // step over the line number

         skipspace(p);
         if(*p == T_LABEL) {
             p += p[1] + 2;                                          // skip over the label
             skipspace(p);                                           // and any following spaces
         }
         CommandToken tkn = commandtbl_at(p);
         if(tkn == cmdCSUB || tkn == GetCommandValue("DefineFont")) {      // found a CFUNCTION, CSUB or DEFINEFONT token
			 if(tkn == GetCommandValue("DefineFont")) {      // found a CFUNCTION, CSUB or DEFINEFONT token
				 endtoken = GetCommandValue("End DefineFont");
				 p += sizeof(CommandToken);                                                // step over the token
				 skipspace(p);
				 if(*p == '#') p++;
				 fontnbr = getint(p, 1, FONT_TABLE_SIZE);
													 // font 6 has some special characters, some of which depend on font 1
				 if(fontnbr == 1 || fontnbr == 6 || fontnbr == 7) error("Cannot redefine fonts 1, 6, or 7");

				 MemWriteWord(fontnbr - 1);             // a low number (< FONT_TABLE_SIZE) marks the entry as a font
				 skipelement(p);                                     // go to the end of the command
				 p--;
			 } else {
				 endtoken = GetCommandValue("End CSub");
				 MemWriteWord((unsigned int)p);               // if a CFunction/CSub save a pointer to the declaration
				 fontnbr = 0;
				 p += sizeof(CommandToken) - 1;                // the p++ below finishes stepping over the CSUB token
			 }
             SaveSizeAddr = realmempointer;                                // save where we are so that we can write the CFun size in here
             MemWriteWord(storedupdates[updatecount++]);                        // leave this blank so that we can later do the write
             p++;
             skipspace(p);
             if(!fontnbr) {
                 if(!isnamestart(*p)){
					 FreeMemory(SDMemory);
                	 error("Function name");
                 }
                 do { p++; } while(isnamechar(*p));
                 skipspace(p);
                 if(!(IsxDigit(p[0]) && IsxDigit(p[1]) && IsxDigit(p[2]))) {
                     skipelement(p);
                     p++;
                    if(*p == T_NEWLINE) {
                        CurrentLinePtr = p;
                        p += T_NEWLINE_HDR;                                        // skip the newline token (and its header)
                    }
                    if(*p == T_LINENBR) p += 3;                     // skip over a line number
                 }
             }
             do {
                 while(*p && *p != '\'') {
                     skipspace(p);
                     n = 0;
                     for(i = 0; i < 8; i++) {
                         if(!IsxDigit(*p)){
        					 FreeMemory(SDMemory);
                        	 error("Invalid hex word");
                         }
                         if((int)((char *)realmempointer - (uint32_t)SDMemory) >= PROG_FLASH_SIZE - 5) error("Not enough memory");
                         n = n << 4;
                         if(*p <= '9')
                             n |= (*p - '0');
                         else
                             n |= (toupper(*p) - 'A' + 10);
                         p++;
                     }
                     MemWriteWord(n);
                     skipspace(p);
                 }
                 // we are at the end of a embedded code line
                 while(*p) p++;                                      // make sure that we move to the end of the line
                 p++;                                                // step to the start of the next line
                 if(*p == 0){
					 FreeMemory(SDMemory);
                	 error("Missing END declaration");
                 }
                 if(*p == T_NEWLINE) {
                    CurrentLinePtr = p;
                    p += T_NEWLINE_HDR;                                        // skip the newline token (and its header)
                 }
                 if(*p == T_LINENBR) p += 3;                     // skip over a line number
                 skipspace(p);
             } while(commandtbl_at(p) != endtoken);
         }
         while(*p) p++;                                              // look for the zero marking the start of the next element
     }
     MemWriteWord(0xffffffff);                                // make sure that the end of the CFunctions is terminated with an erased word
     MemWriteClose();                                              // this will flush the buffer and step the flash write pointer to the next word boundary
     retvalue=((uint32_t)realmempointer-(uint32_t)SDMemory);

    if(msg) {                                                       // if requested by the caller, print an informative message
        if(MMCharPos > 1) MMPrintString("\r\n");                    // message should be on a new line
        MMPrintString("Saved ");
        IntToStr(tknbuf, nbr + 3, 10);
        MMPrintString(tknbuf);
        MMPrintString(" bytes\r\n");
    }
    memcpy(tknbuf, buf, TKNBUFSIZE);                                // restore the token buffer in case there are other commands in it
    CurrentLinePtr = SavedLinePtr;                                  // not left on the program's last line: a command that loads
	clearrepeat();                                                  // a program and goes on (FM after EDIT's F1) is still not
    ConsoleRxBufHead = ConsoleRxBufTail = 0;                        // in a program. Not the send queue: what was printed just
                                                                    // before CHAIN or RUN was lost
//    SCB_EnableICache() ;
//    SCB_EnableDCache() ;
    return retvalue;

    // a line too long to tokenise: end the program written so far, then report it
    toolong:
        SymEnd();
        MemWriteByte(0); MemWriteByte(0); MemWriteByte(0);    // terminate the program
        MemWriteClose();
		FreeMemory(SDMemory);
        error("$", tknerrmsg);

    // we only get here in an error situation while writing the program to flash
    exiterror1:
        SymEnd();
        MemWriteByte(0); MemWriteByte(0); MemWriteByte(0);    // terminate the program in flash
        MemWriteClose();
		FreeMemory(SDMemory);
        error(linelong ? "Line is too long" : "Not enough memory");  // (the PicoMite's: a line, or the program, too long)
        return 0;
}
// insert a string into the start of the lastcmd buffer.
// the buffer is a sequence of strings separated by a zero byte.
// using the up arrow usere can call up the last few commands executed.
void InsertLastcmd(char *s) {
int i, slen;
    if(strcmp(lastcmd, s) == 0) return;                             // don't duplicate
    slen = strlen(s);
    if(slen < 1 || slen > STRINGSIZE*4 - 1) return;
    slen++;
    for(i = STRINGSIZE*4 - 1; i >=  slen ; i--)
        lastcmd[i] = lastcmd[i - slen];                             // shift the contents of the buffer up
    strcpy(lastcmd, s);                                             // and insert the new string in the beginning
    for(i = STRINGSIZE*4 - 1; lastcmd[i]; i--) lastcmd[i] = 0;             // zero the end of the buffer
}

// replace the first n characters of the line at p ("RUN " and anything else before the argument) with
// the RUN token, and close up the rest of the line behind it
static void PutRunToken(char *p, int n) {
    int len = strlen(p);
    char *a = commandtbl_put(p, GetCommandValue("RUN"));
    if(len < n) n = len;
    memmove(a, p + n, len - n + 1);                                 // the rest of the line and its terminator
}

// collect the rest of a console line that has run past the right hand edge of the screen.  It is added to
// what was typed before it and can only be backspaced as far as the edge.  A line longer than MAXSTRLEN
// is read to its end and then refused, so that its tail is not run as a command of its own.
static void GetLineTail(int n) {
    int c, edge = n, over = false;
    while(1) {
        c = MMgetchar(1);
        if(c == '\r') break;
        if(c == '\b') {
            if(n > edge) { MMPrintString("\b \b"); n--; }
            continue;
        }
        if(c == TAB) c = ' ';
        if(c < ' ' || c >= 0x7f) continue;
        if(n >= MAXSTRLEN) { over = true; continue; }
        inpbuf[n++] = c;
        MMputchar(c);
    }
    inpbuf[n] = 0;
    if(over) {
        MMPrintString("\r\n");
        error("Line is too long");
    }
}

// SUB MM.PROMPT, at the level above the SUB that the program stopped in: at level 1 its call took away that SUB's locals and
// loops, and CONTINUE with them. ErrorInPrompt: the landing does not take its place for the program's
static void PromptSub(void) {
    ErrorInPrompt = true;
    PromptCalls = gosubindex;
    PromptLevel = LocalIndex = ContinuePoint ? ContinueLocalIndex : 0;
    ExecuteProgram("MM.PROMPT\0");
    LocalIndex = 0;
    ErrorInPrompt = false;
}
// it came to the landing: its own locals, loops and calls go
static void PromptSubOver(void) {
    ClearVars(PromptLevel + 1);
    gosubindex = PromptCalls;
    LiveFromHere();
    ErrorInPrompt = false;
}

// the prompt again, with a line in inpbuf already (Shift-F5). A number that MM.PROMPT prints is made in inpbuf, and its INPUT
// and EVAL use it too: the line is kept meanwhile
static void __attribute__((noinline)) PromptAgain(void) {
    char line[STRINGSIZE];
    if(FindSubFun("MM.PROMPT", 0) < 0) {
        MMPrintString("> ");
        return;
    }
    strcpy(line, inpbuf);
    PromptSub();
    strcpy(inpbuf, line);
}

void OPTSIZE EditInputLine(void) {
    char *p = NULL;
    char buf[MAXKEYLEN + 3];
    int lastcmd_idx, lastcmd_edit;
    int insert, startline, maxchars;
    int CharIndex, BufEdited;
    int c, i, j;
    int maxW=PageTable[WritePage].xmax;

    maxchars = maxW / (gui_font_width);
    if(maxchars > MAXSTRLEN) maxchars = MAXSTRLEN;                                      // (a small font on a wide mode: inpbuf's size)
    if(strlen(inpbuf) >= maxchars) {
        MMPrintString(inpbuf);
        error("Line is too long to edit");
    }
    startline = MMCharPos - 1;                                                          // save the current cursor position
    MMPrintString(inpbuf);                                                              // display the contents of the input buffer (if any)
    CharIndex = strlen(inpbuf);                                                         // get the current cursor position in the line
    insert = false;
//    Cursor = C_STANDARD;
    lastcmd_edit = lastcmd_idx = 0;
    BufEdited = false; //(CharIndex != 0);
    while(1) {
        c = MMgetchar(1);
        if(KEY_IS_PRTSCR(c)) {                                                         // Print Screen or Ctrl-\: the display
            ScreenShot();                                                              // saved (Console.c), as in the editor
            continue;                                                                  // and FM (Peter, 19 and 25 Oct)
        }
        if(c == TAB) {
            strcpy(buf, "          ");                                                  // (OPTION TAB's most, 10)
            buf[TabStop() - (CharIndex % TabStop())] = 0;
        } else {
            buf[0] = c;
            buf[1] = 0;
        }
        do {
            switch(buf[0]) {
                case '\r':
                case '\n':  //if(autoOn && atoi(inpbuf) > 0) autoNext = atoi(inpbuf) + autoIncr;
                            //if(autoOn && !BufEdited) *inpbuf = 0;
                            goto saveline;
                            break;

                case '\b':  if(CharIndex > 0) {
                                BufEdited = true;
                                i = CharIndex - 1;
                                for(p = inpbuf + i; *p; p++) *p = *(p + 1);                 // remove the char from inpbuf
                                while(CharIndex)  { MMputchar('\b'); CharIndex--; }         // go to the beginning of the line
                                MMPrintString(inpbuf); MMputchar(' '); MMputchar('\b');     // display the line and erase the last char
                                for(CharIndex = strlen(inpbuf); CharIndex > i; CharIndex--)
                                    MMputchar('\b');                                        // return the cursor to the righ position
                            }
                            break;

                case CTRLKEY('S'):
                case LEFT:  if(CharIndex > 0) {
                                if(CharIndex == strlen(inpbuf)) {
                                    insert = true;
      //                              Cursor = C_INSERT;
                                }
                                MMputchar('\b');
                                CharIndex--;
                            }
                            break;

                case CTRLKEY('D'):
                case RIGHT: if(CharIndex < strlen(inpbuf)) {
                                MMputchar(inpbuf[CharIndex]);
                                CharIndex++;
                            }
                            break;

                case CTRLKEY(']'):
                case DEL:   if(CharIndex < strlen(inpbuf)) {
                                BufEdited = true;
                                i = CharIndex;
                                for(p = inpbuf + i; *p; p++) *p = *(p + 1);                 // remove the char from inpbuf
                                while(CharIndex)  { MMputchar('\b'); CharIndex--; }         // go to the beginning of the line
                                MMPrintString(inpbuf); MMputchar(' '); MMputchar('\b');     // display the line and erase the last char
                                for(CharIndex = strlen(inpbuf); CharIndex > i; CharIndex--)
                                    MMputchar('\b');                                        // return the cursor to the right position
                            }
                            break;

                case CTRLKEY('N'):
                case INSERT:insert = !insert;
//                            Cursor = C_STANDARD + insert;
                            break;

                case CTRLKEY('U'):
                case HOME:  if(CharIndex > 0) {
                                if(CharIndex == strlen(inpbuf)) {
                                    insert = true;
//                                    Cursor = C_INSERT;
                                }
                                while(CharIndex)  { MMputchar('\b'); CharIndex--; }
                            }
                            break;

                case CTRLKEY('K'):
                case END:   while(CharIndex < strlen(inpbuf))
                                MMputchar(inpbuf[CharIndex++]);
                            break;

                case 0x91:                                                                  // F1, F5 to F9: OPTION F1, F5 to F9's
                case 0x95:                                                                  // string when one is set (the
                case 0x96:                                                                  // PicoMite's), else the key's own
                case 0x97:
                case 0x98:
                case 0x99:  {
                                volatile uint8_t *k = buf[0] == 0x91 ? Option.F1Key : Option.F5Key + (buf[0] - 0x95) * sizeof(Option.F5Key);
                                if(*k) {
                                    strcpy(&buf[1], (char *)k);
                                    break;
                                }
                            }
                            // fall through
                case 0x92:
                case 0x93:
                case 0x94:
                case 0x9a:
                case 0x9b:
                case 0x9c:  if(*FunKey[buf[0] - 0x91])
                                strcpy(&buf[1], (char *)FunKey[buf[0] - 0x91]);                     // copy a function key string into the buffer
                            break;
                case 0xb3:  if(*Option.F15Key) strcpy(&buf[1], (char *)Option.F15Key);         // Shift-F3 (OPTION F15)
                            break;
                case 0xb4:  if(*Option.F16Key) strcpy(&buf[1], (char *)Option.F16Key);         // Shift-F4 (OPTION F16)
                            break;
                case 0xb5:  CurrentX = CurrentY = 0;                                            // Shift-F5: clear the screen and the terminal
                            ClearScreen(gui_bcolour);
                            SerUSBPutS("\0337\033[2J\033[H");
                            PromptAgain();
                            MMPrintString(inpbuf);                                          // (what was typed is still in the line)
                            CharIndex = strlen(inpbuf);
                            break;
                case 0xb6:  setterminal();                                                      // Shift-F6: the terminal's setup
                            SerUSBPutS("> ");
                            break;
                case 0xb7:  if(*Option.F19Key) strcpy(&buf[1], (char *)Option.F19Key);         // Shift-F7 (OPTION F19)
                            break;
                case 0xb8:  if(*Option.F20Key) strcpy(&buf[1], (char *)Option.F20Key);         // Shift-F8 (OPTION F20)
                            break;

                case CTRLKEY('E'):
                case UP:    if(!(BufEdited /*|| autoOn || CurrentLineNbr */)) {
                                while(CharIndex)  { MMputchar('\b'); CharIndex--; }         // go to the beginning of line
                                if(lastcmd_edit) {
                                    i = lastcmd_idx + strlen(&lastcmd[lastcmd_idx]) + 1;    // find the next command
                                    if(lastcmd[i] != 0 && i < STRINGSIZE*4 - 1) lastcmd_idx = i;  // and point to it for the next time around
                                } else
                                    lastcmd_edit = true;
                                strcpy(inpbuf, &lastcmd[lastcmd_idx]);                      // get the command into the buffer for editing
                                goto insert_lastcmd;
                            }
                            break;


                case CTRLKEY('X'):
                case DOWN:  if(!(BufEdited /*|| autoOn || CurrentLineNbr */)) {
                                while(CharIndex)  { MMputchar('\b'); CharIndex--; }         // go to the beginning of line
                                if(lastcmd_idx == 0)
                                    *inpbuf = lastcmd_edit = 0;
                                else {
                                    for(i = lastcmd_idx - 2; i > 0 && lastcmd[i - 1] != 0; i--);// find the start of the previous command
                                    lastcmd_idx = i;                                        // and point to it for the next time around
                                    strcpy(inpbuf, &lastcmd[i]);                            // get the command into the buffer for editing
                                }
                                goto insert_lastcmd;                                        // gotos are bad, I know, I know
                            }
                            break;

                insert_lastcmd:                                                             // goto here if we are just editing a command
                            if(strlen(inpbuf) + startline >= maxchars) {                    // if the line is too long
                                while(CharIndex)  { MMputchar('\b'); CharIndex--; }         // go to the start of the line
                                MMPrintString(inpbuf);                                      // display the offending line
                                error("Line is too long to edit");
                            }
                            MMPrintString(inpbuf);                                          // display the line
                            CharIndex = strlen(inpbuf);                                     // get the current cursor position in the line
                            for(i = 1; i < maxchars - strlen(inpbuf) - startline; i++) {    // erase the rest of the line, all but
                                MMputchar(' ');                                             // its last column: a space there left a
                                CharIndex++;                                                // serial terminal as wide as the screen
                            }                                                               // in that column with its wrap pending, so
                                                                                            // the backspaces after it stopped one short
                                                                                            // and each line recalled after the first
                                                                                            // was shown and edited a column to the left
                                                                                            // (Matthias, Tera Term, 21 Nov 2026). A
                                                                                            // recalled line never reaches that column
                            while(CharIndex > strlen(inpbuf)) { MMputchar('\b'); CharIndex--; } // return the cursor to the right position
                            break;

                default:    if(buf[0] >= ' ' && buf[0] < 0x7f) {
                                BufEdited = true;                                           // this means that something was typed
                                i = CharIndex;
                                j = strlen(inpbuf);
                                if(insert) {
                                    if(strlen(inpbuf) + startline >= maxchars - 1) break;   // sorry, line full (the
                                                                                            // prompt counted: without it an insert
                                                                                            // pushed the line past the right edge)
                                    for(p = inpbuf + strlen(inpbuf); j >= CharIndex; p--, j--) *(p + 1) = *p;
                                    inpbuf[CharIndex] = buf[0];                             // insert the char
                                    MMPrintString(&inpbuf[CharIndex]);                      // display new part of the line
                                    CharIndex++;
                                    for(j = strlen(inpbuf); j > CharIndex; j--)
                                        MMputchar('\b');                                    // return the cursor to the right position
                                } else {
                                    inpbuf[strlen(inpbuf) + 1] = 0;                         // incase we are adding to the end of the string
                                    inpbuf[CharIndex++] = buf[0];                           // overwrite the char
                                    MMputchar(buf[0]);                                      // display it
                                    if(CharIndex + startline >= maxchars) {                 // has the input gone beyond the end of the line?
                                        GetLineTail(CharIndex);                             // collect the rest of it without editing
                                        //if(autoOn && atoi(inpbuf) > 0) autoNext = atoi(inpbuf) + autoIncr;
                                        goto saveline;
                                    }
                                }
                            }
                            break;
            }
            for(i = 0; i < MAXKEYLEN + 1; i++) buf[i] = buf[i + 1];                             // shuffle down the buffer to get the next char
        } while(*buf);
    if(CharIndex == strlen(inpbuf)) {
        insert = false;
//        Cursor = C_STANDARD;
        }
    }

    saveline:
//    Cursor = C_STANDARD;
    MMPrintString("\r\n");
}
/**
  * @brief  Perform the SDRAM exernal memory inialization sequence
  * @param  hsdram: SDRAM handle
  * @param  Command: Pointer to SDRAM command structure
  * @retval None
  */
/**
  * @brief  Perform the SDRAM exernal memory inialization sequence
  * @param  hsdram: SDRAM handle
  * @param  Command: Pointer to SDRAM command structure
  * @retval None
  */
static void SDRAM_Initialization_Sequence(SDRAM_HandleTypeDef *hsdram, FMC_SDRAM_CommandTypeDef *Command)
{
  __IO uint32_t tmpmrd =0;
  /* Step 1:  Configure a clock configuration enable command */
  Command->CommandMode = FMC_SDRAM_CMD_CLK_ENABLE;
  Command->CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;;
  Command->AutoRefreshNumber = 1;
  Command->ModeRegisterDefinition = 0;

  /* Send the command */
  HAL_SDRAM_SendCommand(hsdram, Command, SDRAM_TIMEOUT);

  /* Step 2: Insert 100 us minimum delay */
  /* Inserted delay is equal to 1 ms due to systick time base unit (ms) */
  HAL_Delay(1);

  /* Step 3: Configure a PALL (precharge all) command */
  Command->CommandMode = FMC_SDRAM_CMD_PALL;
  Command->CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
  Command->AutoRefreshNumber = 1;
  Command->ModeRegisterDefinition = 0;

  /* Send the command */
  HAL_SDRAM_SendCommand(hsdram, Command, SDRAM_TIMEOUT);

  /* Step 4 : Configure a Auto-Refresh command */
  Command->CommandMode = FMC_SDRAM_CMD_AUTOREFRESH_MODE;
  Command->CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
  Command->AutoRefreshNumber = 8;
  Command->ModeRegisterDefinition = 0;

  /* Send the command */
  HAL_SDRAM_SendCommand(hsdram, Command, SDRAM_TIMEOUT);

  /* Step 5: Program the external memory mode register */
  tmpmrd = (uint32_t)SDRAM_MODEREG_BURST_LENGTH_1          |
                     SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL   |
                     ((G1Hardware & 1) ? SDRAM_MODEREG_CAS_LATENCY_3 : SDRAM_MODEREG_CAS_LATENCY_2) |
                     SDRAM_MODEREG_OPERATING_MODE_STANDARD |
                     SDRAM_MODEREG_WRITEBURST_MODE_SINGLE;

  Command->CommandMode = FMC_SDRAM_CMD_LOAD_MODE;
  Command->CommandTarget = FMC_SDRAM_CMD_TARGET_BANK2;
  Command->AutoRefreshNumber = 1;
  Command->ModeRegisterDefinition = tmpmrd;

  /* Send the command */
  HAL_SDRAM_SendCommand(hsdram, Command, SDRAM_TIMEOUT);

  /* Step 6: Set the refresh rate counter */
  /* Set the device refresh rate */
  HAL_SDRAM_ProgramRefreshRate(hsdram, REFRESH_COUNT);

}
/****************************************************************************************************************
This is the startup logo
It uses a simple form of run length encoding
For each byte:
     - The top three bits is the colour
     - The lower 5 bits is the number of horizontal bits of that colour to draw
****************************************************************************************************************/
// define where the elements of the start up messages will be placed

const char logo[LOGO_BYTES] = {
                    0x1F, 0x1D, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5E,
                    0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5C, 0x09, 0x29, 0x09, 0x25,
                    0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5A, 0x0D, 0x25, 0x0D, 0x23, 0xDE, 0x1F, 0x05, 0xE7, 0x0B, 0xE7, 0x17, 0x9E, 0x5A, 0x04, 0xE7, 0x04, 0x23, 0x04, 0xE7, 0x04, 0x21, 0xDE, 0x1F, 0x04, 0xEB, 0x07,
                    0xEB, 0x15, 0x9E, 0x59, 0x03, 0xEB, 0x03, 0x21, 0x03, 0xEB, 0x03, 0xDE, 0x1F, 0x03, 0xED, 0x05, 0xED, 0x13, 0x9E, 0x59, 0x03, 0xED, 0x05, 0xED, 0x03, 0xDC, 0x1F, 0x03, 0xEF, 0x03, 0xEF, 0x12,
                    0x9E, 0x58, 0x03, 0xEF, 0x03, 0xEF, 0x03, 0xDB, 0x1F, 0x02, 0xF1, 0x01, 0xF1, 0x10, 0x9E, 0x59, 0x02, 0xF1, 0x01, 0xF1, 0x02, 0xDA, 0x1F, 0x03, 0xFF, 0xE4, 0x10, 0x9E, 0x58, 0x03, 0xFF, 0xE4,
                    0x03, 0xD9, 0x1F, 0x02, 0xFF, 0xE6, 0x0E, 0x9E, 0x59, 0x02, 0xFF, 0xE6, 0x02, 0xD8, 0x1F, 0x03, 0xFF, 0xE6, 0x15, 0x88, 0x0B, 0x84, 0x0B, 0x41, 0x0A, 0x42, 0x03, 0xFF, 0xE6, 0x03, 0xC1, 0x0A,
                    0xC2, 0x1F, 0x0C, 0xFF, 0xE8, 0x16, 0x85, 0x0D, 0x82, 0x18, 0x41, 0x02, 0xFF, 0xE8, 0x1F, 0x1B, 0xFF, 0xE8, 0x0B, 0xE8, 0x05, 0x83, 0x02, 0xE9, 0x06, 0xE9, 0x03, 0xE8, 0x02, 0x41, 0x02, 0xFF,
                    0xE8, 0x04, 0xE8, 0x04, 0xF6, 0x08, 0xEB, 0x01, 0xFF, 0xE8, 0x09, 0xEC, 0x04, 0x82, 0x02, 0xEA, 0x04, 0xEA, 0x03, 0xE8, 0x02, 0x41, 0x02, 0xFF, 0xE8, 0x04, 0xE8, 0x04, 0xF6, 0x06, 0xED, 0x01,
                    0xEB, 0x02, 0xED, 0x02, 0xEB, 0x07, 0xF0, 0x03, 0x81, 0x03, 0xE9, 0x04, 0xE9, 0x04, 0xE8, 0x02, 0x41, 0x02, 0xEB, 0x02, 0xED, 0x02, 0xEB, 0x04, 0xE8, 0x04, 0xF6, 0x05, 0xEE, 0x01, 0xEA, 0x04,
                    0xEB, 0x04, 0xEA, 0x06, 0xF2, 0x02, 0x82, 0x02, 0xEA, 0x02, 0xEA, 0x04, 0xE8, 0x02, 0x41, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x04, 0xF6, 0x04, 0xEF, 0x01, 0xEA, 0x04, 0xEB, 0x04,
                    0xEA, 0x06, 0xF2, 0x03, 0x81, 0x03, 0xE9, 0x02, 0xE9, 0x05, 0xE8, 0x02, 0x41, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x04, 0xF6, 0x04, 0xEF, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x05,
                    0xF4, 0x02, 0x82, 0x03, 0xF2, 0x03, 0x41, 0x02, 0xE8, 0x02, 0x41, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x04, 0xF6, 0x03, 0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x05, 0xF4, 0x03,
                    0x82, 0x02, 0xF2, 0x02, 0x42, 0x02, 0xE8, 0x02, 0x41, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x04, 0xF6, 0x03, 0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x82, 0x03,
                    0xF0, 0x03, 0x42, 0x02, 0xE8, 0x02, 0x41, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x04, 0xF6, 0x03, 0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE9, 0x04, 0xE9, 0x02, 0x83, 0x02,
                    0xF0, 0x02, 0x43, 0x02, 0xE8, 0x02, 0x41, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0A, 0xE8, 0x09, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x06, 0xE8, 0x02, 0x83, 0x03,
                    0xEE, 0x03, 0x43, 0x02, 0xE8, 0x02, 0x41, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC1, 0x08, 0xE8, 0x0A, 0xE8, 0x09, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0x82, 0x02,
                    0xE8, 0x02, 0x84, 0x02, 0xEE, 0x02, 0x44, 0x02, 0xE8, 0x02, 0x41, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC5, 0x04, 0xE8, 0x0A, 0xE8, 0x09, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04,
                    0xE8, 0x02, 0x82, 0x02, 0xE8, 0x02, 0x84, 0x03, 0xEC, 0x03, 0x44, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC4, 0x05, 0xE8, 0x0A, 0xF0, 0x01, 0xEA, 0x04,
                    0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x06, 0xE8, 0x02, 0x85, 0x02, 0xEC, 0x02, 0x45, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC4, 0x05, 0xE8, 0x0A, 0xF0, 0x01,
                    0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x06, 0xE8, 0x02, 0x85, 0x03, 0xEA, 0x03, 0x45, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC3, 0x06, 0xE8, 0x0A,
                    0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x86, 0x02, 0xEA, 0x02, 0x46, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC3, 0x06, 0xE8, 0x0A,
                    0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x85, 0x03, 0xEA, 0x03, 0x45, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC2, 0x07, 0xE8, 0x0A,
                    0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x85, 0x02, 0xEC, 0x02, 0x45, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC2, 0x07, 0xE8, 0x0A,
                    0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x84, 0x03, 0xEC, 0x03, 0x44, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC1, 0x08, 0xE8, 0x0A,
                    0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x84, 0x02, 0xEE, 0x02, 0x44, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x02, 0xC1, 0x08, 0xE8, 0x0A,
                    0xE8, 0x09, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x83, 0x03, 0xEE, 0x03, 0x43, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0A, 0xE8, 0x09,
                    0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x83, 0x02, 0xF0, 0x02, 0x43, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0A, 0xE8, 0x09, 0xEA, 0x04,
                    0xEB, 0x04, 0xEA, 0x04, 0xF6, 0x02, 0x82, 0x03, 0xF0, 0x03, 0x42, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0A, 0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04,
                    0xEA, 0x04, 0xE8, 0x06, 0xE8, 0x02, 0x82, 0x02, 0xF2, 0x02, 0x42, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0A, 0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04,
                    0xEA, 0x04, 0xE8, 0x06, 0xE8, 0x02, 0x81, 0x03, 0xF2, 0x03, 0x41, 0x02, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0A, 0xF0, 0x01, 0xEA, 0x04, 0xEB, 0x04,
                    0xEA, 0x04, 0xE8, 0x02, 0x82, 0x02, 0xE8, 0x05, 0xE9, 0x02, 0xE9, 0x05, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0B, 0xEF, 0x01, 0xEA, 0x04, 0xEB, 0x04,
                    0xEA, 0x04, 0xE8, 0x02, 0x82, 0x02, 0xE8, 0x04, 0xEA, 0x02, 0xEA, 0x04, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0B, 0xEF, 0x01, 0xEA, 0x04, 0xEB, 0x04,
                    0xEA, 0x04, 0xE8, 0x02, 0x82, 0x02, 0xE8, 0x04, 0xE9, 0x04, 0xE9, 0x04, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0C, 0xEE, 0x01, 0xEA, 0x04, 0xEB, 0x04,
                    0xEA, 0x04, 0xE8, 0x02, 0x82, 0x02, 0xE8, 0x03, 0xEA, 0x04, 0xEA, 0x03, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0D, 0xED, 0x01, 0xEA, 0x04, 0xEB, 0x04,
                    0xEA, 0x04, 0xE8, 0x02, 0x82, 0x02, 0xE8, 0x03, 0xE9, 0x06, 0xE9, 0x03, 0xE8, 0x02, 0x21, 0x02, 0xEA, 0x04, 0xEB, 0x04, 0xEA, 0x04, 0xE8, 0x0B, 0xE8, 0x0F, 0xEB, 0x1F, 0x17, 0x82, 0x18, 0x42,
                    0x18, 0x21, 0x1F, 0x1F, 0x1F, 0x1F, 0x0F, 0x82, 0x0A, 0x84, 0x0A, 0x41, 0x0B, 0x44, 0x0B, 0x41, 0x0A, 0x23, 0x0C, 0x22, 0x0D, 0xC2, 0x0C, 0xC2, 0x1F, 0x1F, 0x1C, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F,
                    0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E,
                    0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F,
                    0x16, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x16, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x1F, 0x17, 0x9E, 0x5E, 0x3E, 0xDE, 0x1F, 0x18
};

void DrawLogo(void) {
    int i, j, n;
    int maxW=PageTable[WritePage].xmax;
    int LOGO_X=maxW/2-102;
    int cmap[8]={0x0,0xff,0xff00,0xffff,0xff0000,0xff00ff,0xffff00,0xffffff};
    n = 0;
    for(i = 0; i < LOGO_BYTES; i++) {
        for(j = 0; j < (logo[i] & 0b00011111); j++) {
        	DrawPixel(LOGO_X + (n % LOGO_WIDTH), LOGO_Y + (n / LOGO_WIDTH), cmap[logo[i] >> 5]);
            n++;
        }
    }
    CurrentY=70;
}

// The keyboard type in the RTC's backup register 1: battery backed (on a G1 and a G2 alike), and so kept through a
// reflash, which erases the options with mmbrun's sector, so the first start after one need not ask for it (Peter, 4 Nov
// 2026). KBDTAG and the type, or anything else: none kept
#define KBDTAG 0x4B420000u
static int KeptKeyboard(void) {
    uint32_t v = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1);
    return ((v & 0xFFFF0000u) == KBDTAG && (v & 0xFFFF) <= MAXKEYBOARDS) ? (int)(v & 0xFFFF) : -1;
}
static void KeepKeyboard(int k) { HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, KBDTAG | (uint32_t)k); }

// MM.INFO(BOOT COUNT), the PicoMite's: this start's number, counted in the RTC's backup register 2 (BOOTTAG and the
// count), battery backed like the keyboard's, so kept through a reset, a power cycle and a reflash; from 1 again if the
// RTC lost it. (The PicoMite counts in a file on its flash drive, which a reflash or a format clears.)
#define BOOTTAG 0xB0000000u
int BootCount;
static void __attribute__((section(".bank2"))) CountBoot(void) {
    uint32_t v = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR2);
    v = (v & 0xFF000000u) == BOOTTAG ? (v + 1) & 0x00FFFFFFu : 1;
    if(v == 0) v = 1;
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR2, BOOTTAG | v);
    BootCount = (int)v;
}

// the first start's questions: the keyboard if it is not known (askkeyboard), the time and date if the RTC lost them
// (asktime: its battery flat or out; with OPTION DS3231 ON, the DS3231's too: ClockStart, Clock.c). Not after a
// reflash, which leaves both alone (Peter, 4 Nov 2026). The time and date typed go into both clocks
void firstinit(int asktime, int askkeyboard){
	  int loop, redo, c;
	  int dd=01, mm=0, yy=24, h=0, m=0, s=0, keyboard = Option.USBKeyboard;
	  //prompt for various settings
	  MMAbort = false;
      BreakKey = 0;
	  MMPrintString("Initial setup - all parameters can be changed later\r\n");
	  if(askkeyboard) {
	  loop=1;
	  MMPrintString("Keyboard type: 1=UK, 2=US, 3=DE , 4=FR, 5=ES , 6=BE ? ");
	  while(loop){
		  while((c=getConsole())==-1){ShowCursor(true);}
		  if(!(c>='1' && c<=(MAXKEYBOARDS | 48)))continue;
		  loop=0;
		  ShowCursor(false);
		  putConsole(c);
		  MMPrintString("\r\n");
		  keyboard=c-48;
	  }
	  }
	  if(!asktime) goto keepclock;
	  MMPrintString("Enter time (24hr clock) HH:MM:SS ? ");
	      loop=1;
	      while(loop){ //tens of hours
	    	  while((c=getConsole())==-1){ShowCursor(true);}
	    	  if(!(c>='0' && c<='2'))continue;                  // (it was ||, so any key was taken: Enter as a digit)
	    	  ShowCursor(false);
	    	  putConsole(c);
	    	  loop=0;
	    	  h=(c-48)*10;
	      }
	      loop=1;
	      while(loop){ //units of hours
	    	  while((c=getConsole())==-1){ShowCursor(true);}
	    	  if(!IsDigitinline(c))continue;
	    	  if(!(c>='0' && c<='3') && h==20)continue;
	    	  ShowCursor(false);
	    	  putConsole(c);
	    	  loop=0;
	    	  h+=(c-48);
	      }
	      MMPrintString(":");
	      loop=1;
	      while(loop){ //tens of minutes
	    	  while((c=getConsole())==-1){ShowCursor(true);}
	    	  if(!(c>='0' && c<='5'))continue;
	    	  ShowCursor(false);
	    	  putConsole(c);
	    	  loop=0;
	    	  m=(c-48)*10;
	      }
	      loop=1;
	      while(loop){ //units of minutes
	    	  while((c=getConsole())==-1){ShowCursor(true);}
	    	  if(!IsDigitinline(c))continue;
	    	  ShowCursor(false);
	    	  putConsole(c);
	    	  loop=0;
	    	  m+=(c-48);
	      }
	      MMPrintString(":");
	      loop=1;
	      while(loop){ //tens of seconds
	    	  while((c=getConsole())==-1){ShowCursor(true);}
	    	  if(!(c>='0' && c<='5'))continue;
	    	  ShowCursor(false);
	    	  putConsole(c);
	    	  loop=0;
	    	  s=(c-48)*10;
	      }
	      loop=1;
	      while(loop){ //units of seconds
	    	  while((c=getConsole())==-1){ShowCursor(true);}
	    	  if(!IsDigitinline(c))continue;
	    	  ShowCursor(false);
	    	  putConsole(c);
	    	  loop=0;
	    	  s+=(c-48);
	      }
		  SecondsTimer = 0;
	      do {
	    	  redo=0;
		      MMPrintString("\r\nEnter date DD/MM/YY ? ");
		      loop=1;
		      while(loop){ //tens of days
		    	  while((c=getConsole())==-1){ShowCursor(true);}
		    	  if(!(c>='0' && c<='3'))continue;
		    	  ShowCursor(false);
		    	  putConsole(c);
		    	  loop=0;
		    	  dd=(c-48)*10;
		      }
		      loop=1;
		      while(loop){ //units of days
		    	  while((c=getConsole())==-1){ShowCursor(true);}
		    	  if(!IsDigitinline(c))continue;
		    	  if(!(c>='0' && c<='1') && dd==30)continue;
		    	  if(!(c>'0' && c<='9') && dd==0)continue;
		    	  ShowCursor(false);
		    	  putConsole(c);
		    	  loop=0;
		    	  dd+=(c-48);
		      }
		      MMPrintString("/");
		      loop=1;
		      while(loop){ //tens of months
		    	  while((c=getConsole())==-1){ShowCursor(true);}
		    	  if(!(c>='0' && c<='1'))continue;
		    	  ShowCursor(false);
		    	  putConsole(c);
		    	  loop=0;
		    	  mm=(c-48)*10;
		      }
		      loop=1;
		      while(loop){ //units of months
		    	  while((c=getConsole())==-1){ShowCursor(true);}
		    	  if(!IsDigitinline(c))continue;
		    	  if(!(c>='0' && c<='2') && mm)continue;
		    	  if(!(c>'0' && c<='9') && mm==0)continue;
		    	  ShowCursor(false);
		    	  putConsole(c);
		    	  loop=0;
		    	  mm+=(c-48);
		      }
		      MMPrintString("/");
		      loop=1;
		      while(loop){ //tens of years
		    	  while((c=getConsole())==-1){ShowCursor(true);}
		    	  if(!IsDigitinline(c))continue;
		    	  ShowCursor(false);
		    	  putConsole(c);
		    	  loop=0;
		    	  yy=(c-48)*10;
		      }
		      loop=1;
		      while(loop){ //units of years
		    	  while((c=getConsole())==-1){ShowCursor(true);}
		    	  if(!IsDigitinline(c))continue;
		    	  ShowCursor(false);
		    	  putConsole(c);
		    	  loop=0;
		    	  yy+=(c-48);
		      }
		      yy+=2000;
			  //check days
	          if((dd>=1 && dd<=31) && (mm==1 || mm==3 || mm==5 || mm==7 || mm==8 || mm==10 || mm==12))
	              {}
	          else if((dd>=1 && dd<=30) && (mm==4 || mm==6 || mm==9 || mm==11))
	              {}
	          else if((dd>=1 && dd<=28) && (mm==2))
	              {}
	          else if(dd==29 && mm==2 && (yy%400==0 ||(yy%4==0 && yy%100!=0)))
	              {}
	          else
	              {MMPrintString(" !Date is invalid"); redo=1;}
	      } while(redo);
			ClockSetLocal(yy, mm, dd, h, m, s, 0);                      // both clocks (the DS3231 with OPTION DS3231 ON), as local time: Clock.c
		keepclock:
			Option.USBKeyboard=keyboard;
		    SaveOptions(0);
		    KeepKeyboard(keyboard);
		    MMPrintString("\r\n");
		    while(ConsoleTxBufTail != ConsoleTxBufHead);
		    if(_excep_code != RESTART_NOAUTORUN) _excep_code = 0;      // otherwise do an automatic reset (an option's restart
		                                                                // kept: its program is still on the card, ImageSlots.c)
		    SoftReset();                                                // this will restart the processor

}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
	MMErrorString("Error:");
    char buf[20];
    IntToStr(buf, SystemError, 10);
    MMErrorString(buf);
    MMErrorString("\r\n");

  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{ 
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
