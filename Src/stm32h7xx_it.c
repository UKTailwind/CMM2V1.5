/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32h7xx_it.c
  * @brief   Interrupt Service Routines.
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
#include <dr_mp3.h>
#include "main.h"
#include "allcommands.h"
#include "stm32h7xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "Configuration.h"
#include "Serial.h"
#include "GPS.h"
#include "Audio.h"
#include "sam.h"
#include "reciter.h"
#include "Memory.h"
#include "Flash.h"
#include "IOPorts.h"
#include "External.h"
#include "PrintScreen.h"                                // (PrtScrTake: OPTION PRINTSCREEN ON, Console.c)
#include "HdmiAudio.h"                                  // (a G3's sound through HDMI as well: HdmiPut)
#include "Hardware_Includes.h"
#include "Loader.h"                                     // (Crash)
/* USER CODE END Includes */


/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
 
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern FDCAN_HandleTypeDef hfdcan;    //CAN added
extern DAC_HandleTypeDef hdac1;
extern DMA2D_HandleTypeDef hdma2d;
extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;
extern I2C_HandleTypeDef hi2c4;
extern LTDC_HandleTypeDef hltdc;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim5;
extern TIM_HandleTypeDef htim6;
extern TIM_HandleTypeDef htim7;
extern TIM_HandleTypeDef htim13;
extern TIM_HandleTypeDef htim16;
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
/* USER CODE BEGIN EV */
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
extern void Timer1msHandler(void);
extern void Audio_Interrupt(void);
extern volatile uint64_t Count5High;
extern volatile int ConsoleRxBufHead;
extern volatile int ConsoleRxBufTail;
extern volatile char ConsoleTxBuf[];
extern volatile int ConsoleTxBufHead;
extern volatile int ConsoleTxBufTail;
extern volatile char ConsoleRxBuf[];
extern char BreakKey;
extern char *OnKeyGOSUB;                                            // ON KEY (signalled when a key is stored)
extern char *CountInterrupt;                                        // the COUNT5 interrupt (signalled when the high word moves)
extern volatile int MMAbort;
extern int64_t *d1point, *d2point;
extern int d1max, d2max;
extern volatile int d1pos, d2pos;
extern volatile uint64_t * volatile a1point, * volatile a2point, * volatile a3point;
extern volatile MMFLOAT  * volatile a1float, * volatile a2float, * volatile a3float;
extern int ADCmax;
extern volatile int ADCpos;
extern volatile int ADCchannelA;
extern volatile int ADCchannelB;
extern volatile int ADCchannelC;
extern DAC_HandleTypeDef hdac1;
extern int ADCtriggervalue;
extern int ADCtriggerchannel;
extern int ADCnegativeslope;
extern int ADCtriggertimeout;
extern MMFLOAT ADCscale[3], ADCbottom[3];
extern volatile int ADCcomplete;
extern void error(char *msg, ...);
extern volatile MMFLOAT VCC;
extern const MMFLOAT ADCdiv[];
extern volatile unsigned char ADCbits[];
extern volatile uint64_t uSecTimer;
extern volatile uint64_t g_uptime;
extern volatile uint64_t FastTimer;
extern uint8_t OptionConsole;
extern volatile uint8_t FlashDone;
extern volatile int sound_v_left[MAXSOUNDS];
extern volatile int sound_v_right[MAXSOUNDS];
extern volatile float sound_PhaseAC_left[MAXSOUNDS], sound_PhaseAC_right[MAXSOUNDS];
extern volatile float sound_PhaseM_left[MAXSOUNDS], sound_PhaseM_right[MAXSOUNDS];
extern volatile unsigned short * sound_mode_left[MAXSOUNDS];
extern volatile unsigned short * sound_mode_right[MAXSOUNDS];
extern volatile uint64_t SoundPlay;
extern volatile int ppos;                                                       // playing position for PLAY WAV
extern volatile int ppose;                                                       // playing position for PLAY WAV
extern int nchannels;
extern volatile e_CurrentlyPlaying CurrentlyPlaying;
extern volatile e_CurrentlyPlaying CurrentlyPlayinge;
extern volatile int swingbuf,nextbuf, playreadcomplete;
extern volatile int swingbufe ,nextbufe , playreadcompletee;
extern char *sbuff1, *sbuff2;
extern uint16_t *ibuff1, *ibuff2;
extern char *sbuff1e, *sbuff2e;
extern uint16_t *ibuff1e, *ibuff2e;
extern volatile int WAVcomplete;
extern volatile int audiofinished;
extern volatile int audiorepeat;
extern DAC_HandleTypeDef hdac1;
extern volatile float PhaseM_left, PhaseM_right;
extern const unsigned short SineTable[4096];
extern uint16_t *flacbuff;
extern volatile float PhaseAC_left, PhaseAC_right;
extern TIM_HandleTypeDef htim4;
extern volatile uint64_t bcount[3];
extern volatile uint64_t bcounte[3];
extern volatile unsigned char PWM_count;
extern char *pbuffp;
extern const unsigned short whitenoise[2];
extern const unsigned short nulltable[4096];
extern const unsigned short squaretable[4096];
extern const unsigned short sawtable[4096];
// polyBLEP for PLAY SOUND's square and sawtooth (the PicoMite's). An edge that can only fall on a sample tick carries
// alias images that beat against the true harmonics, a pitch-dependent shimmer on held notes; the band-limited edge
// differs from the naive one only within a tick of it, by (1-t)^2 of the step towards its midpoint. The square rises at
// 2048 and falls at the wrap, the sawtooth falls at the wrap; ph is the phase (0 to 4096), inc its step a tick.
static inline int blep_square(int j, float ph, float inc){
	float d;
	if(inc <= 0.0f) return j;
	if(ph < inc) d = ph;
	else if(4096.0f - ph < inc) d = 4096.0f - ph;
	else if(ph >= 2048.0f && ph - 2048.0f < inc) d = ph - 2048.0f;
	else if(ph < 2048.0f && 2048.0f - ph < inc) d = 2048.0f - ph;
	else return j;
	d = 1.0f - d / inc;
	return 2000 + (int)((float)(j - 2000) * (1.0f - d * d));
}
static inline int blep_saw(int j, float ph, float inc){
	float d;
	if(inc <= 0.0f) return j;
	if(ph < inc) { d = 1.0f - ph / inc; return j + (int)(1900.0f * d * d); }
	if(4096.0f - ph < inc) { d = 1.0f - (4096.0f - ph) / inc; return j - (int)(1900.0f * d * d); }
	return j;
}
extern volatile int sound_v_target_left[MAXSOUNDS], sound_v_target_right[MAXSOUNDS];
extern volatile int vol_target_left, vol_target_right;
extern void ramp_volume(void);
extern int mono;
extern RNG_HandleTypeDef hrng;/* USER CODE END EV */
extern int overrun;                                               // value of MM.OW
extern volatile char *DACInterrupt;
extern volatile int DACcomplete;
extern void dacclose(void);
extern char *KeyInterrupt;
extern volatile int Keycomplete;
extern int keyselect;
extern volatile int TickTimer[NBRSETTICKS+1];
extern int ExtCurrentConfig[];
extern void SerialConsolePutC(int c);

/******************************************************************************/
/*           Cortex Processor Interruption and Exception Handlers          */ 
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */

  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/* A crash: a fault (a bad pointer, a jump to nowhere), in a loadable program or the firmware. It is noted in Crash,
   which a reset keeps, and the board restarted: CrashStart (Loader.c) does the rest as it starts again, the options'
   flash among it, which is not for here. They spun here for good (the manual said a fault restarted the board: Peter,
   11 Dec 2026). Three in a row before the start-up has got to OPTION AUTORUN still do, or it would restart for ever.
   In bank 1, which is never erased (.extra): the ITCM, where the rest of this file is, has no room. */
__attribute__((section(".extra"), used, noreturn)) void CrashRestart(uint32_t *frame) {
  uint32_t a = (uint32_t)frame, cfsr = SCB->CFSR;
  if(Crash.magic != CRASH_MAGIC) { Crash.magic = CRASH_MAGIC; Crash.boots = 0; }
  Crash.cfsr = cfsr;
  Crash.addr = (cfsr & SCB_CFSR_BFARVALID_Msk) ? SCB->BFAR : (cfsr & SCB_CFSR_MMARVALID_Msk) ? SCB->MMFAR : 0xFFFFFFFFu;
  Crash.pc = Crash.lr = 0;
  if(!(a & 3) && (a - 0x20000000u < 0x1FFE0u || a - 0x24000000u < 0x7FFE0u || a - 0x30000000u < 0x47FE0u ||
     a - 0xD0000000u < 0x1FFFFE0u)) {                               // (a stack that has run out of its RAM: no frame)
    SCB_CleanDCache_by_Addr((uint32_t *)(a & ~31u), 64);            // (the MPU is off in a HardFault, so this read is of
    Crash.lr = frame[5];                                           // the SDRAM itself, and the frame was still in the cache)
    Crash.pc = frame[6];
  }
  Crash.app = LoaderActive;
  if(CrashBootDone) Crash.boots = 0;
  else if(++Crash.boots >= 3) while(1);
  _excep_code = RESTART_CRASH;
  _reset_magic = SOFTRESET_MAGIC;
  __DSB();
  NVIC_SystemReset();
  while(1);
}

// the registers the core pushed, on the stack in use, to CrashRestart, on the main stack from its top: nothing goes back
__attribute__((section(".extra"), naked)) void HardFault_Handler(void) {
  __asm volatile(
    "tst   lr, #4            \n"
    "ite   eq                \n"
    "mrseq r0, msp           \n"
    "mrsne r0, psp           \n"
    "ldr   r1, =_estack      \n"
    "msr   msp, r1           \n"
    "b     CrashRestart      \n"
    ".ltorg                  \n");
}
void MemManage_Handler(void) __attribute__((alias("HardFault_Handler")));
void BusFault_Handler(void) __attribute__((alias("HardFault_Handler")));
void UsageFault_Handler(void) __attribute__((alias("HardFault_Handler")));

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */
  extern void LoaderPendSV(void);
  LoaderPendSV();                                                   // a loadable program's sound refilled (Loader.c)

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */
  Timer1msHandler();
    /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32H7xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32h7xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles FDCAN1 interrupt 0.
  */
void FDCAN1_IT0_IRQHandler(void)
{
  /* USER CODE BEGIN FDCAN1_IT0_IRQn 0 */

  /* USER CODE END FDCAN1_IT0_IRQn 0 */
  HAL_FDCAN_IRQHandler(&hfdcan);
  /* USER CODE BEGIN FDCAN1_IT0_IRQn 1 */

  /* USER CODE END FDCAN1_IT0_IRQn 1 */
}


/**
  * @brief This function handles TIM2 global interrupt.
  */
void TIM2_IRQHandler(void)
{
  /* USER CODE BEGIN TIM2_IRQn 0 */

  /* USER CODE END TIM2_IRQn 0 */
  HAL_TIM_IRQHandler(&htim2);
  /* USER CODE BEGIN TIM2_IRQn 1 */
  if(ExtCurrentConfig[COUNT5]==EXT_CNT_IN) {
    Count5High++;
    if(CountInterrupt != NULL) IntSignal();                         // (the count interrupt: the high word moved)
  }

  /* USER CODE END TIM2_IRQn 1 */
}

/**
  * @brief This function handles TIM4 global interrupt.
  */
void TIM4_IRQHandler(void)
{
  /* USER CODE BEGIN TIM4_IRQn 0 */

  /* USER CODE END TIM4_IRQn 0 */
  HAL_TIM_IRQHandler(&htim4);
  /* USER CODE BEGIN TIM4_IRQn 1 */
  Audio_Interrupt();
  /* USER CODE END TIM4_IRQn 1 */
}

/**
  * @brief This function handles I2C1 event interrupt.
  */
void I2C1_EV_IRQHandler(void)
{
  /* USER CODE BEGIN I2C1_EV_IRQn 0 */

  /* USER CODE END I2C1_EV_IRQn 0 */
  HAL_I2C_EV_IRQHandler(&hi2c1);
  /* USER CODE BEGIN I2C1_EV_IRQn 1 */

  /* USER CODE END I2C1_EV_IRQn 1 */
}

/**
  * @brief This function handles I2C2 event interrupt.
  */
void I2C2_EV_IRQHandler(void)
{
  /* USER CODE BEGIN I2C2_EV_IRQn 0 */

  /* USER CODE END I2C2_EV_IRQn 0 */
  HAL_I2C_EV_IRQHandler(&hi2c2);
  /* USER CODE BEGIN I2C2_EV_IRQn 1 */

  /* USER CODE END I2C2_EV_IRQn 1 */
}

/**
  * @brief This function handles USART1 global interrupt.
  */
extern volatile int ConsoleUartUp;                                  // (Serial.c: the console has its UART)
void USART1_IRQHandler(void)
{
  /* USER CODE BEGIN USART1_IRQn 0 */
  	uint32_t isrflags   = READ_REG(huart1.Instance->ISR);
  	__HAL_UART_CLEAR_OREFLAG(&huart1);
  	__HAL_UART_CLEAR_NEFLAG(&huart1);
  	__HAL_UART_CLEAR_FEFLAG(&huart1);
  	if(Option.ConsolePort==3 && ConsoleUartUp){                      // the console has the port (OPTION CONSOLE only chooses where its
  	                                                                  // output goes, so input still arrives with
  	                                                                  // SCREEN or NONE: Matthias, 21 Nov 2026)
  		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET){
  			ConsoleRxBuf[ConsoleRxBufHead]  = huart1.Instance->RDR;   // store the byte in the ring buffer
  			if(BreakKey && ConsoleRxBuf[ConsoleRxBufHead] == BreakKey) {// if the user wants to stop the progran
  				MMAbort = true;                                        // set the flag for the interpreter to see
  				ConsoleRxBufHead = ConsoleRxBufTail;                    // empty the buffer
  			} else if(PrtScrTake(ConsoleRxBuf[ConsoleRxBufHead])) {   // OPTION PRINTSCREEN ON: the running program's
  				;                                                       // screenshot (Console.c), not a key
  			} else if(ConsoleRxBuf[ConsoleRxBufHead] ==keyselect && KeyInterrupt!=NULL){
  					Keycomplete=1;
  					IntSignal();
  			} else {
  				ConsoleRxBufHead = (ConsoleRxBufHead + 1) % CONSOLE_RX_BUF_SIZE;     // advance the head of the queue
  				int i = ConsoleRxBufHead - ConsoleRxBufTail;
  				if(i < 0) i += CONSOLE_RX_BUF_SIZE;
  				if(ConsoleRxBufHead == ConsoleRxBufTail) {                           // if the buffer has overflowed
  					ConsoleRxBufTail = (ConsoleRxBufTail + 1) % CONSOLE_RX_BUF_SIZE; // throw away the oldest char
  				}
  				if(OnKeyGOSUB != NULL) IntSignal();                         // ON KEY: a key is waiting
  			}
  		}
  		if ((isrflags & USART_ISR_TC) != RESET){
  			if(ConsoleTxBufTail != ConsoleTxBufHead) {
  				huart1.Instance->TDR = ConsoleTxBuf[ConsoleTxBufTail];
  				ConsoleTxBufTail = (ConsoleTxBufTail + 1) % CONSOLE_TX_BUF_SIZE; // advance the tail of the queue
  			} else {
  				huart1.Instance->CR1 &= ~USART_CR1_TCIE;
  			}

  		}
  	} else if(com3) {
  		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET){
  			char cc = huart1.Instance->RDR;
  	        if(GPSchannel==3){
  	            *gpsbuf=cc;
  	            gpsbuf++;
  	            gpscount++;
  	            if((char)cc==10 || gpscount==127){
  	               if(gpscurrent){
  	                   *gpsbuf=0;
  	                   gpscurrent=0;
  	                   gpscount=0;
  	                   gpsbuf=gpsbuf1;
  	                   gpsready=gpsbuf2; GPSlineTick=(unsigned int)mSecTimer;
  	               } else {
  	                   *gpsbuf=0;
  	                   gpscurrent=1;
  	                   gpscount=0;
  	                   gpsbuf=gpsbuf2;
  	                   gpsready=gpsbuf1; GPSlineTick=(unsigned int)mSecTimer;

  	               }
  	            }
  	        } else {
  	        	com3Rx_buf[com3Rx_head]  = cc;   // store the byte in the ring buffer
  	        	com3Rx_head = (com3Rx_head + 1) % com3_buf_size;     // advance the head of the queue
  	        	if(com3Rx_head == com3Rx_tail) {                           // if the buffer has overflowed
  	        		if(com3Rx_buf[com3Rx_tail] == com3_ichar) com3_icount--;   // (a trigger character thrown away)
  	        		com3Rx_tail = (com3Rx_tail + 1) % com3_buf_size; // throw away the oldest char
  	        	}
  	        	if(com3_ichar >= 0) {                                  // =c: signal when the trigger character arrives
  	        		if((unsigned char)cc == com3_ichar) { com3_icount++; IntSignal(); }
  	        	} else if(com3_interrupt != NULL) {                     // signal on the byte that brings the buffer up to its level
  	        		int n = com3Rx_head - com3Rx_tail;
  	        		if(n < 0) n += com3_buf_size;
  	        		if(n == com3_ilevel) IntSignal();
  	        	}
  	        }
  		}
  		if ((isrflags & USART_ISR_TC) != RESET){
  			if(com3Tx_head != com3Tx_tail) {
  				huart1.Instance->TDR = com3Tx_buf[com3Tx_tail];
  			    com3Tx_tail = (com3Tx_tail + 1) % TX_BUFFER_SIZE;       // advance the tail of the queue
  			} else {
  		        huart1.Instance->CR1 &= ~USART_CR1_TCIE;
  		        if(com3_TX_interrupt != NULL) { com3_TX_complete = true; IntSignal(); }  // all of it sent: OPEN's transmit interrupt
  			}
  		}
  	} else {                                                           // nobody's (the console stopped, COM3 not open): a
  		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET) (void)huart1.Instance->RDR;   // byte read and
  		huart1.Instance->CR1 &= ~USART_CR1_TCIE;                                 // dropped, never put in a buffer
  	}                                                                     // that is not there
  	return;

  /* USER CODE END USART1_IRQn 0 */
  HAL_UART_IRQHandler(&huart1);
  /* USER CODE BEGIN USART1_IRQn 1 */

  /* USER CODE END USART1_IRQn 1 */
}

/**
  * @brief This function handles USART2 global interrupt.
  */
void USART2_IRQHandler(void)
{
  /* USER CODE BEGIN USART2_IRQn 0 */
	uint32_t isrflags   = READ_REG(huart2.Instance->ISR);
 	__HAL_UART_CLEAR_OREFLAG(&huart2);
  	__HAL_UART_CLEAR_NEFLAG(&huart2);
  	__HAL_UART_CLEAR_FEFLAG(&huart2);
  	if(Option.ConsolePort==1 && ConsoleUartUp){                      // the console has the port (OPTION CONSOLE only chooses where its
  	                                                                  // output goes, so input still arrives with
  	                                                                  // SCREEN or NONE: Matthias, 21 Nov 2026)
  		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET){
  			ConsoleRxBuf[ConsoleRxBufHead]  = huart2.Instance->RDR;   // store the byte in the ring buffer
  			if(BreakKey && ConsoleRxBuf[ConsoleRxBufHead] == BreakKey) {// if the user wants to stop the progran
  				MMAbort = true;                                        // set the flag for the interpreter to see
  				ConsoleRxBufHead = ConsoleRxBufTail;                    // empty the buffer
  			} else if(PrtScrTake(ConsoleRxBuf[ConsoleRxBufHead])) {   // OPTION PRINTSCREEN ON: the running program's
  				;                                                       // screenshot (Console.c), not a key
  			} else if(ConsoleRxBuf[ConsoleRxBufHead] ==keyselect && KeyInterrupt!=NULL){
  					Keycomplete=1;
  					IntSignal();
  			} else {
  				ConsoleRxBufHead = (ConsoleRxBufHead + 1) % CONSOLE_RX_BUF_SIZE;     // advance the head of the queue
  				if(ConsoleRxBufHead == ConsoleRxBufTail) {                           // if the buffer has overflowed
  					ConsoleRxBufTail = (ConsoleRxBufTail + 1) % CONSOLE_RX_BUF_SIZE; // throw away the oldest char
  				}
  				if(OnKeyGOSUB != NULL) IntSignal();                         // ON KEY: a key is waiting
  			}
  		}
  		if ((isrflags & USART_ISR_TC) != RESET){
  			if(ConsoleTxBufTail != ConsoleTxBufHead) {
  				huart2.Instance->TDR = ConsoleTxBuf[ConsoleTxBufTail];
  				ConsoleTxBufTail = (ConsoleTxBufTail + 1) % CONSOLE_TX_BUF_SIZE; // advance the tail of the queue
  			} else {
  				huart2.Instance->CR1 &= ~USART_CR1_TCIE;
  			}

  		}
  	} else if(com1) {
		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET){
			char cc = huart2.Instance->RDR;
			if(GPSchannel==1){
				*gpsbuf=cc;
				gpsbuf++;
				gpscount++;
				if((char)cc==10 || gpscount==127){
				   if(gpscurrent){
					   *gpsbuf=0;
					   gpscurrent=0;
					   gpscount=0;
					   gpsbuf=gpsbuf1;
					   gpsready=gpsbuf2; GPSlineTick=(unsigned int)mSecTimer;
				   } else {
					   *gpsbuf=0;
					   gpscurrent=1;
					   gpscount=0;
					   gpsbuf=gpsbuf2;
					   gpsready=gpsbuf1; GPSlineTick=(unsigned int)mSecTimer;
				   }
				}
			} else {
				com1Rx_buf[com1Rx_head]  = cc;   // store the byte in the ring buffer
				com1Rx_head = (com1Rx_head + 1) % com1_buf_size;     // advance the head of the queue
				if(com1Rx_head == com1Rx_tail) {                           // if the buffer has overflowed
					if(com1Rx_buf[com1Rx_tail] == com1_ichar) com1_icount--;   // (a trigger character thrown away)
					com1Rx_tail = (com1Rx_tail + 1) % com1_buf_size; // throw away the oldest char
				}
				if(com1_ichar >= 0) {                                  // =c: signal when the trigger character arrives
					if((unsigned char)cc == com1_ichar) { com1_icount++; IntSignal(); }
				} else if(com1_interrupt != NULL) {                     // signal on the byte that brings the buffer up to its level
					int n = com1Rx_head - com1Rx_tail;
					if(n < 0) n += com1_buf_size;
					if(n == com1_ilevel) IntSignal();
				}
			}
		}

		if ((isrflags & USART_ISR_TC) != RESET){
			if(com1Tx_head != com1Tx_tail) {
				huart2.Instance->TDR = com1Tx_buf[com1Tx_tail];
				com1Tx_tail = (com1Tx_tail + 1) % TX_BUFFER_SIZE;       // advance the tail of the queue
			} else {
				huart2.Instance->CR1 &= ~USART_CR1_TCIE;
				if(com1_TX_interrupt != NULL) { com1_TX_complete = true; IntSignal(); }  // all of it sent: OPEN's transmit interrupt
			}
		}
  	} else {                                                           // nobody's (the console stopped, COM1 not open): a
  		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET) (void)huart2.Instance->RDR;   // byte read and
  		huart2.Instance->CR1 &= ~USART_CR1_TCIE;                                 // dropped, never put in a buffer
  	}                                                                     // that is not there
	return;

  /* USER CODE END USART2_IRQn 0 */
  HAL_UART_IRQHandler(&huart2);
  /* USER CODE BEGIN USART2_IRQn 1 */

  /* USER CODE END USART2_IRQn 1 */
}

/**
  * @brief This function handles UART4 global interrupt.
  */
void UART4_IRQHandler(void)
{
  /* USER CODE BEGIN UART4_IRQn 0 */
	uint32_t isrflags   = READ_REG(huart4.Instance->ISR);
 	__HAL_UART_CLEAR_OREFLAG(&huart4);
  	__HAL_UART_CLEAR_NEFLAG(&huart4);
  	__HAL_UART_CLEAR_FEFLAG(&huart4);
  	if(Option.ConsolePort==2 && ConsoleUartUp){                      // the console has the port (OPTION CONSOLE only chooses where its
  	                                                                  // output goes, so input still arrives with
  	                                                                  // SCREEN or NONE: Matthias, 21 Nov 2026)
  		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET){
  			ConsoleRxBuf[ConsoleRxBufHead]  = huart4.Instance->RDR;   // store the byte in the ring buffer
  			if(BreakKey && ConsoleRxBuf[ConsoleRxBufHead] == BreakKey) {// if the user wants to stop the progran
  				MMAbort = true;                                        // set the flag for the interpreter to see
  				ConsoleRxBufHead = ConsoleRxBufTail;                    // empty the buffer
  			} else if(PrtScrTake(ConsoleRxBuf[ConsoleRxBufHead])) {   // OPTION PRINTSCREEN ON: the running program's
  				;                                                       // screenshot (Console.c), not a key
  			} else if(ConsoleRxBuf[ConsoleRxBufHead] ==keyselect && KeyInterrupt!=NULL){
  					Keycomplete=1;
  					IntSignal();
  			} else {
  				ConsoleRxBufHead = (ConsoleRxBufHead + 1) % CONSOLE_RX_BUF_SIZE;     // advance the head of the queue
  				if(ConsoleRxBufHead == ConsoleRxBufTail) {                           // if the buffer has overflowed
  					ConsoleRxBufTail = (ConsoleRxBufTail + 1) % CONSOLE_RX_BUF_SIZE; // throw away the oldest char
  				}
  				if(OnKeyGOSUB != NULL) IntSignal();                         // ON KEY: a key is waiting
  			}
  		}
  		if ((isrflags & USART_ISR_TC) != RESET){
  			if(ConsoleTxBufTail != ConsoleTxBufHead) {
  				huart4.Instance->TDR = ConsoleTxBuf[ConsoleTxBufTail];
  				ConsoleTxBufTail = (ConsoleTxBufTail + 1) % CONSOLE_TX_BUF_SIZE; // advance the tail of the queue
  			} else {
  				huart4.Instance->CR1 &= ~USART_CR1_TCIE;
  			}

  		}
  	} else if(com2) {
		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET){
			char cc = huart4.Instance->RDR;
			if(GPSchannel==2){
				*gpsbuf=cc;
				gpsbuf++;
				gpscount++;
				if((char)cc==10 || gpscount==127){
				   if(gpscurrent){
					   *gpsbuf=0;
					   gpscurrent=0;
					   gpscount=0;
					   gpsbuf=gpsbuf1;
					   gpsready=gpsbuf2; GPSlineTick=(unsigned int)mSecTimer;
				   } else {
					   *gpsbuf=0;
					   gpscurrent=1;
					   gpscount=0;
					   gpsbuf=gpsbuf2;
					   gpsready=gpsbuf1; GPSlineTick=(unsigned int)mSecTimer;

				   }
				}
			} else {
				com2Rx_buf[com2Rx_head]  = cc;   // store the byte in the ring buffer
				com2Rx_head = (com2Rx_head + 1) % com2_buf_size;     // advance the head of the queue
				if(com2Rx_head == com2Rx_tail) {                           // if the buffer has overflowed
					if(com2Rx_buf[com2Rx_tail] == com2_ichar) com2_icount--;   // (a trigger character thrown away)
					com2Rx_tail = (com2Rx_tail + 1) % com2_buf_size; // throw away the oldest char
				}
				if(com2_ichar >= 0) {                                  // =c: signal when the trigger character arrives
					if((unsigned char)cc == com2_ichar) { com2_icount++; IntSignal(); }
				} else if(com2_interrupt != NULL) {                     // signal on the byte that brings the buffer up to its level
					int n = com2Rx_head - com2Rx_tail;
					if(n < 0) n += com2_buf_size;
					if(n == com2_ilevel) IntSignal();
				}
			}
		}
		if ((isrflags & USART_ISR_TC) != RESET){
			if(com2Tx_head != com2Tx_tail) {
				huart4.Instance->TDR = com2Tx_buf[com2Tx_tail];
				com2Tx_tail = (com2Tx_tail + 1) % TX_BUFFER_SIZE;       // advance the tail of the queue
			} else {
				huart4.Instance->CR1 &= ~USART_CR1_TCIE;
				if(com2_TX_interrupt != NULL) { com2_TX_complete = true; IntSignal(); }  // all of it sent: OPEN's transmit interrupt
			}
		}
  	} else {                                                           // nobody's (the console stopped, COM2 not open): a
  		if ((isrflags & USART_ISR_RXNE_RXFNE) != RESET) (void)huart4.Instance->RDR;   // byte read and
  		huart4.Instance->CR1 &= ~USART_CR1_TCIE;                                 // dropped, never put in a buffer
  	}                                                                     // that is not there
	return;

  /* USER CODE END UART4_IRQn 0 */
  HAL_UART_IRQHandler(&huart4);
  /* USER CODE BEGIN UART4_IRQn 1 */

  /* USER CODE END UART4_IRQn 1 */
}

/**
  * @brief This function handles TIM6 global interrupt, DAC1_CH1 and DAC1_CH2 underrun error interrupts.
  */
void TIM6_DAC_IRQHandler(void)
{
  /* USER CODE BEGIN TIM6_DAC_IRQn 0 */

  /* USER CODE END TIM6_DAC_IRQn 0 */
  HAL_DAC_IRQHandler(&hdac1);
  HAL_TIM_IRQHandler(&htim6);
  /* USER CODE BEGIN TIM6_DAC_IRQn 1 */
	if(d1max){
		if(!d2max){
			HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, d1point[d1pos]);
			d1pos++;
			if(d1pos>d1max){
				if(DACInterrupt != NULL){
					DACcomplete=true;
					IntSignal();
					dacclose();
				}
				else d1pos=0;
			}
		} else {
			HAL_DACEx_DualSetValue(&hdac1, DAC_ALIGN_12B_R, DAC_CH1(d1point[d1pos], d2point[d2pos]), DAC_CH2(d1point[d1pos], d2point[d2pos]));
			d1pos++;
			if(d1pos>d1max){
				if(DACInterrupt != NULL){
					DACcomplete=true;
					IntSignal();
					dacclose();
				}
				else d1pos=0;
			}
			d2pos++;
			if(d2pos>d2max) d2pos=0;
		}
	}

  /* USER CODE END TIM6_DAC_IRQn 1 */
}

/**
  * @brief This function handles TIM7 global interrupt.
  */
void TIM7_IRQHandler(void)
{
  /* USER CODE BEGIN TIM7_IRQn 0 */
	static int lastread, ADCtriggerfound, timeout;
	int c, c1, c2=0, c3=0, a;
	if( (HAL_IS_BIT_SET(hadc1.Instance->ISR, EOC_SINGLE_CONV))){
		c1=HAL_ADC_GetValue(&hadc1);
		if(ADCpos < ADCmax)HAL_ADC_Start(&hadc1);
		if(ADCchannelB){
			a=10000; while (HAL_IS_BIT_CLR(hadc2.Instance->ISR, EOC_SINGLE_CONV) && a--);
			c2=HAL_ADC_GetValue(&hadc2);
			if(ADCpos < ADCmax)HAL_ADC_Start(&hadc2);
		}
		if(ADCchannelC){
			a=10000; while (HAL_IS_BIT_CLR(hadc3.Instance->ISR, EOC_SINGLE_CONV) && a--);
			c3=HAL_ADC_GetValue(&hadc3);
			if(ADCpos < ADCmax)HAL_ADC_Start(&hadc3);
		}
		a1float[ADCpos]=(MMFLOAT)c1 * ADCscale[0] + ADCbottom[0];
		if(ADCchannelB && a2float!=NULL)a2float[ADCpos]=(MMFLOAT)c2 * ADCscale[1] + ADCbottom[1];
		if(ADCchannelC && a3float!=NULL)a3float[ADCpos]=(MMFLOAT)c3 * ADCscale[2] + ADCbottom[2];
		if(ADCpos==ADCmax){
			__HAL_TIM_SET_COUNTER(&htim7, 0);
			HAL_NVIC_DisableIRQ(TIM7_IRQn);
			HAL_TIM_Base_Stop(&htim7);
			HAL_TIM_Base_DeInit(&htim7);
			__HAL_RCC_TIM7_CLK_DISABLE();
			ADCcomplete=true;
			IntSignal();
			TIM7->SR=0;
			return;
		}
		if(ADCtriggerchannel){
			if(ADCtriggerchannel==1)c=c1;
			else if(ADCtriggerchannel==2)c=c2;
			else c=c3;
			if(ADCpos==0){
				ADCtriggerfound=0;
				lastread=c;
				timeout=ADCtriggertimeout;
			} else if(!ADCtriggerfound){
				if(ADCnegativeslope){ //if looking for down slope
					if(lastread>=ADCtriggervalue && c<ADCtriggervalue){
						ADCtriggerfound=1;
					} else {
						lastread=c;
						ADCpos--;
						a1float[ADCpos]=(MMFLOAT)c1 * ADCscale[0] + ADCbottom[0];
						if(ADCchannelB && a2float!=NULL)a2float[ADCpos]=(MMFLOAT)c2 * ADCscale[1] + ADCbottom[1];
						if(ADCchannelC && a3float!=NULL)a3float[ADCpos]=(MMFLOAT)c3 * ADCscale[2] + ADCbottom[2];
					}
				} else {
					if(lastread<=ADCtriggervalue && c>ADCtriggervalue){
						ADCtriggerfound=1;
					} else {
						lastread=c;
						ADCpos--;
						a1float[ADCpos]=(MMFLOAT)c1 * ADCscale[0] + ADCbottom[0];
						if(ADCchannelB && a2float!=NULL)a2float[ADCpos]=(MMFLOAT)c2 * ADCscale[1] + ADCbottom[1];
						if(ADCchannelC && a3float!=NULL)a3float[ADCpos]=(MMFLOAT)c3 * ADCscale[2] + ADCbottom[2];
					}
				}
			}
			if(ADCtriggertimeout && !ADCtriggerfound && --timeout <= 0) ADCtriggerfound=1;   // ADC TRIGGER's timeout, in samples: the capture starts anyway
		}
		ADCpos++;
	} else overrun++;
  /* USER CODE END TIM7_IRQn 0 */
  HAL_TIM_IRQHandler(&htim7);
  /* USER CODE BEGIN TIM7_IRQn 1 */

  /* USER CODE END TIM7_IRQn 1 */
}

/**
  * @brief This function handles LTDC global interrupt.
  */
void LTDC_IRQHandler(void)
{
  /* USER CODE BEGIN LTDC_IRQn 0 */

  /* USER CODE END LTDC_IRQn 0 */
  HAL_LTDC_IRQHandler(&hltdc);
  /* USER CODE BEGIN LTDC_IRQn 1 */

  /* USER CODE END LTDC_IRQn 1 */
}

/**
  * @brief This function handles DMA2D global interrupt.
  */
void DMA2D_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2D_IRQn 0 */

  /* USER CODE END DMA2D_IRQn 0 */
  extern void LoaderDMA2D(void);
  LoaderDMA2D();                                                    // a loadable program's copies (Loader.c): the
                                                                    // firmware's own use of the DMA2D is not set up
  /* USER CODE BEGIN DMA2D_IRQn 1 */

  /* USER CODE END DMA2D_IRQn 1 */
}

/**
  * @brief This function handles I2C4 event interrupt.
  */
void I2C4_EV_IRQHandler(void)
{
  /* USER CODE BEGIN I2C4_EV_IRQn 0 */

  /* USER CODE END I2C4_EV_IRQn 0 */
  HAL_I2C_EV_IRQHandler(&hi2c4);
  /* USER CODE BEGIN I2C4_EV_IRQn 1 */

  /* USER CODE END I2C4_EV_IRQn 1 */
}

/* OTG_FS_IRQHandler (USB On The Go FS global interrupt) is in USBKeyboard.c: TinyUSB's tuh_int_handler(). */
/**
  * @brief This function handles TIM8 update interrupt and TIM13 global interrupt.
  */
void TIM8_UP_TIM13_IRQHandler(void)
{
  /* USER CODE BEGIN TIM8_UP_TIM13_IRQn 0 */

  /* USER CODE END TIM8_UP_TIM13_IRQn 0 */
  HAL_TIM_IRQHandler(&htim13);
  /* USER CODE BEGIN TIM8_UP_TIM13_IRQn 1 */
  TickTimer[NBRSETTICKS]++;
  IntSignal();                                                      // (SETTICK FAST: each tick is one scan)

  /* USER CODE END TIM8_UP_TIM13_IRQn 1 */
}

/**
  * @brief This function handles TIM16 global interrupt.
  */
void TIM16_IRQHandler(void)
{
  /* USER CODE BEGIN TIM16_IRQn 0 */

  /* USER CODE END TIM16_IRQn 0 */
  HAL_TIM_IRQHandler(&htim16);
  /* USER CODE BEGIN TIM16_IRQn 1 */
	uSecTimer++;
	g_uptime++;

  /* USER CODE END TIM16_IRQn 1 */
}

/* USER CODE BEGIN 1 */
void TIM5_IRQHandler(void)
{
  /* USER CODE BEGIN TIM16_IRQn 0 */

  /* USER CODE END TIM16_IRQn 0 */
  HAL_TIM_IRQHandler(&htim5);
  /* USER CODE BEGIN TIM16_IRQn 1 */
  FastTimer+=0x100000000;
  /* USER CODE END TIM16_IRQn 1 */
}
void FLASH_IRQHandler(void)
{
  /* USER CODE BEGIN FLASH_IRQn 0 */

  /* USER CODE END FLASH_IRQn 0 */
  HAL_FLASH_IRQHandler();
  /* USER CODE BEGIN FLASH_IRQn 1 */
  FlashDone=1;
  /* USER CODE END FLASH_IRQn 1 */
}
void EXTI4_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); //PC4 COUNT1
}
void EXTI1_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1); //PG2 COUNT2
}
void EXTI2_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2); //PG2 COUNT3
}
void EXTI3_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3); //PG3 COUNT4, PI3 MOUSE
}
void EXTI15_10_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12); //PI8 IR
}
void EXTI9_5_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_7);
}

/* StopAudio's fade (AudioFadeOut, Audio.c): a sound stopped while it is heard plays on for 5 ms, its level going from
   full to nothing over AudioFadeN ticks, AudioFade of them left (then nothing until TIM4 stops); 0 when there is none.
   At the end of Audio_Interrupt the DACs' values are written again at the tick's gain g (32768 for full), about the
   midpoint (the DACs settle over microseconds: the first value, a fraction of one before, is never heard), and HDMI's
   and Bluetooth's 16-bit pairs are taken at it. (Not at each of the interrupt's DAC writes: ITCM has no room) */
volatile int AudioFade, AudioFadeN;
void Audio_Interrupt(void)  {
    static int volramp = 0;
    static int32_t hl, hr;                                          // a G3's pair for HDMI (HdmiAudio.c), 16-bit, held as
    int h16 = 0;                                                    // the DACs' are; h16: this tick's source has 16 bits
    int g = 32768;                                                  // StopAudio's fade: this tick's gain
    if(AudioFadeN) { g = (AudioFade << 15) / AudioFadeN; if(AudioFade) AudioFade--; }
    if((CurrentlyPlaying == P_TONE || CurrentlyPlaying == P_TTS) && ++volramp >= 11) {   // PLAY VOLUME ramps (0.25 ms a step)
    	volramp = 0;
    	if(vol_left != vol_target_left || vol_right != vol_target_right) ramp_volume();
    }
    // play a tone
    if(CurrentlyPlaying == P_TONE){
        if(!SoundPlay){                                             // ended: stop here; audio_checks does the rest (2a, 2d)
        	if(!audiofinished) {
        		HAL_TIM_Base_Stop_IT(&htim4);
        		HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, 2000);
        		HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, 2000);
        		audiofinished = 1;
        	}
        } else {
        	SoundPlay--;
        	HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, (((SineTable[(int)PhaseAC_left]-2000)  * mapping[vol_left]) / 2000)+2000);
        	HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, (((SineTable[(int)PhaseAC_right]-2000)  * mapping[vol_right]) / 2000)+2000);
        	PhaseAC_left = PhaseAC_left + PhaseM_left;
        	PhaseAC_right = PhaseAC_right + PhaseM_right;
        	if(PhaseAC_left>=4096.0)PhaseAC_left-=4096.0;
        	if(PhaseAC_right>=4096.0)PhaseAC_right-=4096.0;
        }
    } else if(CurrentlyPlaying == P_MP3 || CurrentlyPlaying == P_WAV  || CurrentlyPlaying == P_FLAC || CurrentlyPlaying == P_ARRAY || CurrentlyPlaying == P_SAMPLE || CurrentlyPlaying == P_BBC) {
    	static int repeat = 0;                                      // PLAY ARRAY below 32 kHz: each sample held audiorepeat ticks
        if(bcount[1]==0 && bcount[2]==0 && playreadcomplete==1){
        	HAL_TIM_Base_Stop_IT(&htim4);
        }
        if(swingbuf){ //buffer is primed
        	if(swingbuf==1)flacbuff=(uint16_t *)sbuff1;
        	else flacbuff=(uint16_t *)sbuff2;
        	h16 = (HdmiRate != 0);                                  // (a G3: the buffers hold 16 bits, iconvert's)
        	if(mono){                                               // (FLAC and MP3 too: they took two samples a tick)
        		if(ppos<bcount[swingbuf]){
        			if(h16) {
        				hl = hr = (int16_t)flacbuff[ppos++];
        				HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, HDMI_DAC(hl));
        				HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, HDMI_DAC(hl));
        			} else {
					HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, flacbuff[ppos]);
					HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, flacbuff[ppos++]);
        			}
        		}
        	} else {
				if(ppos<bcount[swingbuf]){
					if(h16) {
						hl = (int16_t)flacbuff[ppos];
						hr = (int16_t)flacbuff[ppos+1];
						HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, HDMI_DAC(hl));
						HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, HDMI_DAC(hr));
					} else {
					HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, flacbuff[ppos]);
					HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, flacbuff[ppos+1]);
					}
					if(++repeat >= audiorepeat) { repeat = 0; ppos += 2; }
				}
        	}
        	if(ppos==bcount[swingbuf]){
        		int psave=ppos;
        		bcount[swingbuf]=0;
        		ppos=0;
        		if(swingbuf==1)swingbuf=2;
        		else swingbuf=1;
        		if(bcount[swingbuf]==0 && !playreadcomplete){ //nothing ready yet so flip back
            		if(swingbuf==1){
            			swingbuf=2;
            			nextbuf=1;
            		}
            		else {
            			swingbuf=1;
            			nextbuf=2;
            		}
            		bcount[swingbuf]=psave;
            		ppos=0;
        		}
        	}
        }
    } else if(CurrentlyPlaying == P_MOD || CurrentlyPlaying == P_OPL || CurrentlyPlaying == P_STREAM) {   // (PLAY OPL's buffers
                                                                    // are MOD's: OPL.c; and a program's sound: Loader.c)
    	int32_t c1=0,c2=0,c3=0,c4=0, out=0;                          // MOD and EFFECT, signed, each at half level (i2convert)
        if(bcount[1]==0 && bcount[2]==0 && playreadcomplete==1){    // a module played once has ended (audio_checks finishes)
        	HAL_TIM_Base_Stop_IT(&htim4);
        }
        if(swingbuf){ //buffer is primed
        	if(swingbuf==1)flacbuff=(uint16_t *)sbuff1;
        	else flacbuff=(uint16_t *)sbuff2;
        	if(ppos<bcount[swingbuf]){
        		c1=(int16_t)flacbuff[ppos++];
        		c2=(int16_t)flacbuff[ppos++];
        		out=1;
        	}
        	if(ppos==bcount[swingbuf]){
        		int psave=ppos;
        		if(CurrentlyPlaying == P_STREAM) SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;   // the program's refill (Loader.c)
        		bcount[swingbuf]=0;
        		ppos=0;
        		if(swingbuf==1)swingbuf=2;
        		else swingbuf=1;
        		if(bcount[swingbuf]==0 && !playreadcomplete){ //nothing ready yet so flip back (not at the end of a module played once)
            		if(swingbuf==1){
            			swingbuf=2;
            			nextbuf=1;
            		}
            		else {
            			swingbuf=1;
            			nextbuf=2;
            		}
            		bcount[swingbuf]=psave;
            		ppos=0;
        		}
        	}
        }
        if(CurrentlyPlayinge == P_WAV){
    		if(swingbufe==1)flacbuff=(uint16_t *)sbuff1e;
    		else flacbuff=(uint16_t *)sbuff2e;
    		if(ppose<bcounte[swingbufe]){
    			c3=(int16_t)(mono ? flacbuff[ppose] : flacbuff[ppose++]);
    			c4=(int16_t)flacbuff[ppose++];
    			out=1;
    		}
        	if(ppose==bcounte[swingbufe]){
        		int psave=ppose;
        		bcounte[swingbufe]=0;
        		ppose=0;
        		if(swingbufe==1)swingbufe=2;
        		else swingbufe=1;
        		if(bcounte[swingbufe]==0 && !playreadcompletee){ //nothing ready yet so flip back
            		if(swingbufe==1){
            			swingbufe=2;
            			nextbufe=1;
            		}
            		else {
            			swingbufe=1;
            			nextbufe=2;
            		}
            		bcounte[swingbufe]=psave;
            		ppose=0;
        		}
        	}
        }
        h16 = (HdmiRate != 0);                                      // (a G3: each at full level, i2convert's: HDMI has their sum)
        if(out && h16){
        	hl = c1 + c3;
        	hr = c2 + c4;
        	HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, HDMI_DAC2(hl));
        	HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, HDMI_DAC2(hr));
        } else if(out){                                             // together up to +-1900 about 2000, as the other sources (the
        	HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, 2000 + ((c1 + c3) * 1900) / 32768);   // centre was 2048, and the
        	HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, 2000 + ((c2 + c4) * 1900) / 32768);   // MOD stopped while the
        }                                                           // EFFECT waited for data)
    } else if(CurrentlyPlaying == P_TTS) {
    	int a, b;
        if(bcount[1]==0){                                           // ended: stop here; audio_checks does the rest (2a, 2d)
        	if(!audiofinished) {
        		HAL_TIM_Base_Stop_IT(&htim4);
        		HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, 2000);
        		HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, 2000);
        		audiofinished = 1;
        	}
        } else {
			a = (unsigned char)sbuff1[ppos++] - 128;                   // SAM's unsigned 8 bits about 128: +-1900 about 2000 (the centre
			b = a;                                                  // was scaled with the volume, 2048 at 100 and 672 at 50)
			a = 2000 + (a * mapping[vol_left] * 19) / 2560;
			b = 2000 + (b * mapping[vol_right] * 19) / 2560;
			if(ppos == bcount[1])bcount[1] = 0;                       //buffer used up
			HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, a);
			HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, b);
        }
    } else if(CurrentlyPlaying == P_SOUND) {
    	static int noisedwellleft[MAXSOUNDS]={0}, noisedwellright[MAXSOUNDS]={0};
    	static uint32_t noiseleft[MAXSOUNDS]={0}, noiseright[MAXSOUNDS]={0};
    	int i,j;
    	int leftv=0, rightv=0;
    	static int soundramp = 0;
    	if(++soundramp >= 44) {                                     // channel volumes ramp to their targets, a step a millisecond
    		soundramp = 0;
    		for(i=0;i<MAXSOUNDS;i++){
    			if(sound_v_left[i] < sound_v_target_left[i]) sound_v_left[i]++;
    			else if(sound_v_left[i] > sound_v_target_left[i]) sound_v_left[i]--;
    			if(sound_v_right[i] < sound_v_target_right[i]) sound_v_right[i]++;
    			else if(sound_v_right[i] > sound_v_target_right[i]) sound_v_right[i]--;
    		}
    	}
    	for(i=0;i<MAXSOUNDS;i++){ //first update the 8 sound pointers
    		if(sound_mode_left[i]!=nulltable){
    			if(sound_mode_left[i]!=whitenoise){
    				sound_PhaseAC_left[i] = sound_PhaseAC_left[i] + sound_PhaseM_left[i];
    				if(sound_PhaseAC_left[i]>=4096.0)sound_PhaseAC_left[i]-=4096.0;
    				j = (int)sound_mode_left[i][(int)sound_PhaseAC_left[i]];
    				if(sound_mode_left[i] == squaretable) j = blep_square(j, sound_PhaseAC_left[i], sound_PhaseM_left[i]);
    				else if(sound_mode_left[i] == sawtable) j = blep_saw(j, sound_PhaseAC_left[i], sound_PhaseM_left[i]);
    				j= (j-2000)*mapping[sound_v_left[i]]/2000;
    				leftv+=j;
    			} else {
    				if(noisedwellleft[i]<=0){
    					noisedwellleft[i]=sound_PhaseM_left[i];
    				    HAL_RNG_GenerateRandomNumber(&hrng, &noiseleft[i]);
    				    noiseleft[i]=(float)noiseleft[i]/(float)0xFFFFFFFF*3800.0+100;
    				}
    				if(noisedwellleft[i])noisedwellleft[i]--;
    				j = (int)noiseleft[i];
    				j= (j-2000)*mapping[sound_v_left[i]]/2000;
    				leftv+=j;
    			}
    		}
    		if(sound_mode_right[i]!=nulltable){
    			if(sound_mode_right[i]!=whitenoise){
        			sound_PhaseAC_right[i] = sound_PhaseAC_right[i] + sound_PhaseM_right[i];
        			if(sound_PhaseAC_right[i]>=4096.0)sound_PhaseAC_right[i]-=4096.0;
        			j = (int)sound_mode_right[i][(int)sound_PhaseAC_right[i]];
        			if(sound_mode_right[i] == squaretable) j = blep_square(j, sound_PhaseAC_right[i], sound_PhaseM_right[i]);
        			else if(sound_mode_right[i] == sawtable) j = blep_saw(j, sound_PhaseAC_right[i], sound_PhaseM_right[i]);
        			j= (j-2000)*mapping[sound_v_right[i]]/2000;
        			rightv += j;
    			} else {
    				if(noisedwellright[i]<=0){
    					noisedwellright[i]=sound_PhaseM_right[i];
    				    HAL_RNG_GenerateRandomNumber(&hrng, &noiseright[i]);
    				    noiseright[i]=(float)noiseright[i]/(float)0xFFFFFFFF*3800.0+100;
    				}
    				if(noisedwellright[i])noisedwellright[i]--;
    				j = (int)noiseright[i];
    				j= (j-2000)*mapping[sound_v_right[i]]/2000;
    				rightv+=j;
    			}
    		}
    	}
		leftv+=2000;
		rightv+=2000;
    	HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, (uint16_t)leftv);
    	HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, (uint16_t)rightv);
    } else {
        // play must be paused: glide to the midpoint, a sixty-fourth of the way a tick, not a step there (a click)
        int l = HAL_DAC_GetValue(&hdac1, DAC_LEFT), r = HAL_DAC_GetValue(&hdac1, DAC_RIGHT), s;
        if(l != 2000) { s = (2000 - l) / 64; l += s ? s : (l < 2000 ? 1 : -1); HAL_DAC_SetValue(&hdac1,DAC_LEFT, DAC_ALIGN_12B_R, l); }
        if(r != 2000) { s = (2000 - r) / 64; r += s ? s : (r < 2000 ? 1 : -1); HAL_DAC_SetValue(&hdac1,DAC_RIGHT, DAC_ALIGN_12B_R, r); }
        if(HdmiRate) {                                              // (HDMI's glides from its own last pair: the DACs' widened
        	h16 = 1;                                                // would step by up to a sixteenth)
        	hl -= hl / 64 ? hl / 64 : (hl > 0) - (hl < 0);
        	hr -= hr / 64 ? hr / 64 : (hr > 0) - (hr < 0);
        }
    }
    if(g != 32768) {                                                // StopAudio's fade
    	DAC_LEFT_DHR = 2000 + (((int)(DAC_LEFT_DHR & 0xFFF) - 2000) * g) / 32768;
    	DAC_RIGHT_DHR = 2000 + (((int)(DAC_RIGHT_DHR & 0xFFF) - 2000) * g) / 32768;
    }
    if(HdmiRate || BtRing) {                                        // a G3: the tick's pair to HDMI's ring too, the 12-bit
    	if(!h16) {                                                  // sources' (tone, SOUND, the BBC's, speech, the glide)
    		hl = ((int32_t)(DAC_LEFT_DHR & 0xFFF) - 2000) * 16;    // widened from the DACs' values
    		hr = ((int32_t)(DAC_RIGHT_DHR & 0xFFF) - 2000) * 16;    // (at the fade's gain: the DACs' were)
    	}
    	int32_t pl = hl, pr = hr;
    	if(h16 && g != 32768) { pl = hl * g / 32768; pr = hr * g / 32768; }   // StopAudio's fade
    	if(HdmiRate) HdmiPut(pl, pr);
    	if(BtRing) BtPut(pl, pr);                                   // and with OPTION AUDIO BLUETOOTH, to Bluetooth's
    }
}


/* USER CODE END 1 */
/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
