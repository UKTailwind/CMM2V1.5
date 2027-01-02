/***************************************************************************

CMM2 MMBasic
External.c

Handles reading and writing to the digital and analog input/output pins using the SETPIN and PIN commands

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
#define DEFINE_PINDEF_TABLE

#include "Hardware_Includes.h"

/* Definition for ADCx clock resources */
#define TRIGGEREDMODE                   ADC_TRIGGEREDMODE_SINGLE_TRIGGER   /* A single trigger for all channel oversampled conversions */
#define OVERSAMPLINGSTOPRESET           ADC_REGOVERSAMPLING_CONTINUED_MODE /* Oversampling buffer maintained during injection sequence */

int ExtCurrentConfig[NBRPINS+1];
volatile unsigned char ADCbits[NBRPINS+1];
volatile int INT1Count, INT1Value, INT1InitTimer, INT1Timer;
volatile int INT2Count, INT2Value, INT2InitTimer, INT2Timer;
volatile int INT3Count, INT3Value, INT3InitTimer, INT3Timer;
volatile int INT4Count, INT4Value, INT4InitTimer, INT4Timer;
volatile uint64_t INT5Count, INT5Value, INT5InitTimer, INT5Timer;
GPIO_InitTypeDef GPIO_InitDef, IR_InitDef;
volatile IntReady_t IntReady;                                       // what check_interrupt must do (External.h)
// a source has an interrupt ready: check_interrupt scans after the next statement (from an ISR or the main thread)
void IntSignal(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if(IntReady.count != 0xFFFF) IntReady.count++;
    __set_PRIMASK(primask);
}
extern TIM_HandleTypeDef htim5;
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
extern void MX_TIM2_Init1(void);
extern TIM_HandleTypeDef htim2;
extern volatile uint64_t Count5High;
extern void dacclose(void);
extern void ADCclose(void);
extern uint32_t ticks_per_microsecond;
extern char *FrameInterrupt;
extern TIM_HandleTypeDef htim17;
extern void MNInterrupt(void);
void WS2812(char *q);
void FastTickStop(void);                                            // (MM_Custom.c)
void CANclose(void);                                                // (CAN.c)
extern void CallCFuncInt1(void);                                    // this is implemented in CFunction.c
extern unsigned int CFuncInt1;                                      // we should call the CFunction Int2 function if this is non zero
extern void CallCFuncInt2(void);                                    // this is implemented in CFunction.c
extern unsigned int CFuncInt2;                                      // we should call the CFunction Int2 function if this is non zero
extern void CallCFuncInt3(void);                                    // and the INT3 and INT4 pins (CallTableP 0xd0, 0xd4)
extern unsigned int CFuncInt3;
extern void CallCFuncInt4(void);
extern unsigned int CFuncInt4;
extern volatile uint64_t FastTimer;
char *CountInterrupt=NULL;
uint64_t lastCount5High=0;
static void MX_TIM17_Init(int scale)
{

  /* USER CODE BEGIN TIM17_Init 0 */

  /* USER CODE END TIM17_Init 0 */

  /* USER CODE BEGIN TIM17_Init 1 */

  /* USER CODE END TIM17_Init 1 */
  htim17.Instance = TIM17;
  htim17.Init.Prescaler = (SystemCoreClock/40000000) * scale -1;
  htim17.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim17.Init.Period = 50000;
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

const MMFLOAT ADCdiv[17]={0,0,0,0,0,0,0,0,(MMFLOAT)0xFF00,0,(MMFLOAT)0xFFC0,0,(MMFLOAT)0xFFF0,0,(MMFLOAT)0xFFFC,0,(MMFLOAT)0xFFFF};
static unsigned char ADCraw[NBRPINS+1];                             // SETPIN pin, ARAW: PIN() is the count, not the voltage
#define ADC_RAW 0x100                                               // (ExtCfg's option for ARAW: the bits, and this)

// an analog pin's conversion (left-aligned in 16 bits): its voltage, or for SETPIN ARAW the count itself, the PicoMite's
// (one conversion, no averaging): 0 to 4095 under OPTION PICOMITE (12 bits), 0 to 65535 without it (16)
static void PinAdcValue(int pin, uint32_t v) {
    if(ADCraw[pin]) iret = v >> (16 - ADCbits[pin]);
    else fret = (double)v / ADCdiv[ADCbits[pin]] * VCC;
}
int ADC_init(int32_t pin, int fast){
	int ADCinuse;
	  /*##-1- Configure the ADC peripheral #######################################*/
	  if(pin>0){
		  if(PinDef[pin].ADC==ADC1)  {
			  ADCinuse=1;
				  HAL_ADC_DeInit(&hadc1);
				  if(ADCbits[pin]==8){
					  hadc1.Init.Resolution  = ADC_RESOLUTION_8B;
					  hadc1.Init.Oversampling.Ratio                 = 2;    /* Oversampling ratio */
					  hadc1.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc1.Init.LeftBitShift						= ADC_LEFTBITSHIFT_7;
				  }
				  else if(ADCbits[pin]==10){
					  hadc1.Init.Resolution  = ADC_RESOLUTION_10B;
					  hadc1.Init.Oversampling.Ratio                 = 8;    /* Oversampling ratio */
					  hadc1.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc1.Init.LeftBitShift						= ADC_LEFTBITSHIFT_3;
				  }
				  else if(ADCbits[pin]==12){
					  hadc1.Init.Resolution  = ADC_RESOLUTION_12B;
					  hadc1.Init.Oversampling.Ratio                 = 16;    /* Oversampling ratio */
					  hadc1.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc1.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
				  else if(ADCbits[pin]==14){
					  hadc1.Init.Resolution  = ADC_RESOLUTION_14B;
					  hadc1.Init.Oversampling.Ratio                 = 32;    /* Oversampling ratio */
					  hadc1.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_3;         /* Right shift of the oversampled summation */
					  hadc1.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
				  else if(ADCbits[pin]==16){
					  hadc1.Init.Resolution  = ADC_RESOLUTION_16B;
					  hadc1.Init.Oversampling.Ratio                 = 64;    /* Oversampling ratio */
					  hadc1.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_6;         /* Right shift of the oversampled summation */
					  hadc1.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
		  } else if(PinDef[pin].ADC==ADC2) {
			  ADCinuse=2;
				  HAL_ADC_DeInit(&hadc2);
				  if(ADCbits[pin]==8){
					  hadc2.Init.Resolution  = ADC_RESOLUTION_8B;
					  hadc2.Init.Oversampling.Ratio                 = 2;    /* Oversampling ratio */
					  hadc2.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc2.Init.LeftBitShift						= ADC_LEFTBITSHIFT_7;
				  }
				  else if(ADCbits[pin]==10){
					  hadc2.Init.Resolution  = ADC_RESOLUTION_10B;
					  hadc2.Init.Oversampling.Ratio                 = 8;    /* Oversampling ratio */
					  hadc2.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc2.Init.LeftBitShift						= ADC_LEFTBITSHIFT_3;
				  }
				  else if(ADCbits[pin]==12){
					  hadc2.Init.Resolution  = ADC_RESOLUTION_12B;
					  hadc2.Init.Oversampling.Ratio                 = 16;    /* Oversampling ratio */
					  hadc2.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc2.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
				  else if(ADCbits[pin]==14){
					  hadc2.Init.Resolution  = ADC_RESOLUTION_14B;
					  hadc2.Init.Oversampling.Ratio                 = 32;    /* Oversampling ratio */
					  hadc2.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_3;         /* Right shift of the oversampled summation */
					  hadc2.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
				  else if(ADCbits[pin]==16){
					  hadc2.Init.Resolution  = ADC_RESOLUTION_16B;
					  hadc2.Init.Oversampling.Ratio                 = 64;    /* Oversampling ratio */
					  hadc2.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_6;         /* Right shift of the oversampled summation */
					  hadc2.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
		  } else {
			  ADCinuse=3;
				  HAL_ADC_DeInit(&hadc3);
				  if(ADCbits[pin]==8){
					  hadc3.Init.Resolution  = ADC_RESOLUTION_8B;
					  hadc3.Init.Oversampling.Ratio                 = 2;    /* Oversampling ratio */
					  hadc3.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc3.Init.LeftBitShift						= ADC_LEFTBITSHIFT_7;
				  }
				  else if(ADCbits[pin]==10){
					  hadc3.Init.Resolution  = ADC_RESOLUTION_10B;
					  hadc3.Init.Oversampling.Ratio                 = 8;    /* Oversampling ratio */
					  hadc3.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc3.Init.LeftBitShift						= ADC_LEFTBITSHIFT_3;
				  }
				  else if(ADCbits[pin]==12){
					  hadc3.Init.Resolution  = ADC_RESOLUTION_12B;
					  hadc3.Init.Oversampling.Ratio                 = 16;    /* Oversampling ratio */
					  hadc3.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_NONE;         /* Right shift of the oversampled summation */
					  hadc3.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
				  else if(ADCbits[pin]==14){
					  hadc3.Init.Resolution  = ADC_RESOLUTION_14B;
					  hadc3.Init.Oversampling.Ratio                 = 32;    /* Oversampling ratio */
					  hadc3.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_3;         /* Right shift of the oversampled summation */
					  hadc3.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
				  else if(ADCbits[pin]==16){
					  hadc3.Init.Resolution  = ADC_RESOLUTION_16B;
					  hadc3.Init.Oversampling.Ratio                 = 64;    /* Oversampling ratio */
					  hadc3.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_6;         /* Right shift of the oversampled summation */
					  hadc3.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
				  }
			  }
	  } else if(pin==0) {
		  ADCinuse=2;
			  hadc2.Init.Resolution  = ADC_RESOLUTION_16B;
			  hadc2.Init.Oversampling.Ratio                 = 256;    /* Oversampling ratio */
			  hadc2.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_8;         /* Right shift of the oversampled summation */
			  hadc2.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
	  } else {
		  ADCinuse=3;
			  hadc3.Init.Resolution  = ADC_RESOLUTION_16B;
			  hadc3.Init.Oversampling.Ratio                 = 256;    /* Oversampling ratio */
			  hadc3.Init.Oversampling.RightBitShift         = ADC_RIGHTBITSHIFT_8;         /* Right shift of the oversampled summation */
			  hadc3.Init.LeftBitShift						= ADC_LEFTBITSHIFT_NONE;
	  }
	  if(ADCinuse==1){
		  hadc1.Instance = ADC1;
		  hadc1.Init.ClockPrescaler           = (fast || ADCbits[pin]==8 ? ADC_CLOCK_SYNC_PCLK_DIV4 : ADC_CLOCK_ASYNC_DIV6);      /* Synchronous clock mode, input ADC clock divided by 4*/
		  hadc1.Init.ScanConvMode             = DISABLE;                       /* Sequencer disabled (ADC conversion on only 1 channel: channel set on rank 1) */
		  hadc1.Init.EOCSelection             = ADC_EOC_SINGLE_CONV;           /* EOC flag picked-up to indicate conversion end */
		  hadc1.Init.LowPowerAutoWait         = DISABLE;                       /* Auto-delayed conversion feature disabled */
		  hadc1.Init.ContinuousConvMode       = DISABLE;                        /* Continuous mode enabled (automatic conversion restart after each conversion) */
		  hadc1.Init.NbrOfConversion          = 1;                             /* Parameter discarded because sequencer is disabled */
		  hadc1.Init.DiscontinuousConvMode    = DISABLE;                       /* Parameter discarded because sequencer is disabled */
		  hadc1.Init.NbrOfDiscConversion      = 1;                             /* Parameter discarded because sequencer is disabled */
		  hadc1.Init.ExternalTrigConv         = ADC_SOFTWARE_START;            /* Software start to trig the 1st conversion manually, without external event */
		  hadc1.Init.ExternalTrigConvEdge     = ADC_EXTERNALTRIGCONVEDGE_NONE; /* Parameter discarded because software trigger chosen */
		  hadc1.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;         /* DR mode selected */
		  hadc1.Init.Overrun                  = ADC_OVR_DATA_OVERWRITTEN;      /* DR register is overwritten with the last conversion result in case of overrun */
		  hadc1.Init.OversamplingMode         = ENABLE;                        /* Oversampling enabled */
		  hadc1.Init.Oversampling.TriggeredMode         = ADC_TRIGGEREDMODE_SINGLE_TRIGGER ;         /* Specifies whether or not a trigger is needed for each sample */
		  hadc1.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE ; /* Specifies whether or not the oversampling buffer is maintained during injection sequence */
		  if (HAL_ADC_Init(&hadc1) != HAL_OK)
		  {
			  /* ADC initialization Error */
			  error("HAL_ADC_Init");
		  }


		  /* Run the ADC calibration in single-ended mode */
		  if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
		  {
			  /* Calibration Error */
			  error("HAL_ADCEx_Calibration_Start");
		  }
	  } else if(ADCinuse==2){
		  hadc2.Instance = ADC2;
		  hadc2.Init.ClockPrescaler           = (fast || ADCbits[pin]==8 ? ADC_CLOCK_SYNC_PCLK_DIV4 : ADC_CLOCK_ASYNC_DIV6);      /* Synchronous clock mode, input ADC clock divided by 4*/
		  hadc2.Init.ScanConvMode             = DISABLE;                       /* Sequencer disabled (ADC conversion on only 1 channel: channel set on rank 1) */
		  hadc2.Init.EOCSelection             = ADC_EOC_SINGLE_CONV;           /* EOC flag picked-up to indicate conversion end */
		  hadc2.Init.LowPowerAutoWait         = DISABLE;                       /* Auto-delayed conversion feature disabled */
		  hadc2.Init.ContinuousConvMode       = DISABLE;                        /* Continuous mode enabled (automatic conversion restart after each conversion) */
		  hadc2.Init.NbrOfConversion          = 1;                             /* Parameter discarded because sequencer is disabled */
		  hadc2.Init.DiscontinuousConvMode    = DISABLE;                       /* Parameter discarded because sequencer is disabled */
		  hadc2.Init.NbrOfDiscConversion      = 1;                             /* Parameter discarded because sequencer is disabled */
		  hadc2.Init.ExternalTrigConv         = ADC_SOFTWARE_START;            /* Software start to trig the 1st conversion manually, without external event */
		  hadc2.Init.ExternalTrigConvEdge     = ADC_EXTERNALTRIGCONVEDGE_NONE; /* Parameter discarded because software trigger chosen */
		  hadc2.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;         /* DR mode selected */
		  hadc2.Init.Overrun                  = ADC_OVR_DATA_OVERWRITTEN;      /* DR register is overwritten with the last conversion result in case of overrun */
		  hadc2.Init.OversamplingMode         = ENABLE;                        /* Oversampling enabled */
		  hadc2.Init.Oversampling.TriggeredMode         = ADC_TRIGGEREDMODE_SINGLE_TRIGGER ;         /* Specifies whether or not a trigger is needed for each sample */
		  hadc2.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE ; /* Specifies whether or not the oversampling buffer is maintained during injection sequence */
		  if (HAL_ADC_Init(&hadc2) != HAL_OK)
		  {
			  /* ADC initialization Error */
			  error("HAL_ADC_Init");
		  }


		  /* Run the ADC calibration in single-ended mode */
		  if (HAL_ADCEx_Calibration_Start(&hadc2, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
		  {
			  /* Calibration Error */
			  error("HAL_ADCEx_Calibration_Start");
		  }
	  }	else if(ADCinuse==3 ){
		  hadc3.Instance = ADC3;
		  hadc3.Init.ClockPrescaler           = (fast || ADCbits[pin]==8 ? ADC_CLOCK_SYNC_PCLK_DIV4 : ADC_CLOCK_ASYNC_DIV6);      /* Synchronous clock mode, input ADC clock divided by 4*/
		  hadc3.Init.ScanConvMode             = DISABLE;                       /* Sequencer disabled (ADC conversion on only 1 channel: channel set on rank 1) */
		  hadc3.Init.EOCSelection             = ADC_EOC_SINGLE_CONV;           /* EOC flag picked-up to indicate conversion end */
		  hadc3.Init.LowPowerAutoWait         = DISABLE;                       /* Auto-delayed conversion feature disabled */
		  hadc3.Init.ContinuousConvMode       = DISABLE;                        /* Continuous mode enabled (automatic conversion restart after each conversion) */
		  hadc3.Init.NbrOfConversion          = 1;                             /* Parameter discarded because sequencer is disabled */
		  hadc3.Init.DiscontinuousConvMode    = DISABLE;                       /* Parameter discarded because sequencer is disabled */
		  hadc3.Init.NbrOfDiscConversion      = 1;                             /* Parameter discarded because sequencer is disabled */
		  hadc3.Init.ExternalTrigConv         = ADC_SOFTWARE_START;            /* Software start to trig the 1st conversion manually, without external event */
		  hadc3.Init.ExternalTrigConvEdge     = ADC_EXTERNALTRIGCONVEDGE_NONE; /* Parameter discarded because software trigger chosen */
		  hadc3.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;         /* DR mode selected */
		  hadc3.Init.Overrun                  = ADC_OVR_DATA_OVERWRITTEN;      /* DR register is overwritten with the last conversion result in case of overrun */
		  hadc3.Init.OversamplingMode         = ENABLE;                        /* Oversampling enabled */
		  hadc3.Init.Oversampling.TriggeredMode         = ADC_TRIGGEREDMODE_SINGLE_TRIGGER ;         /* Specifies whether or not a trigger is needed for each sample */
		  hadc3.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE ; /* Specifies whether or not the oversampling buffer is maintained during injection sequence */
		  if (HAL_ADC_Init(&hadc3) != HAL_OK)
		  {
			  /* ADC initialization Error */
			  error("HAL_ADC_Init");
		  }


		  /* Run the ADC calibration in single-ended mode */
		  if (HAL_ADCEx_Calibration_Start(&hadc3, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
		  {
			  /* Calibration Error */
			  error("HAL_ADCEx_Calibration_Start");
		  }
	  }
	  if(pin>0){

		  GPIO_InitTypeDef GPIO_InitStruct;
		  /*##-2- Configure peripheral GPIO ##########################################*/
		  /* ADC Channel GPIO pin configuration */
		  GPIO_InitStruct.Pin = PinDef[pin].bitnbr;
		  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
		  GPIO_InitStruct.Pull = GPIO_NOPULL;
		  HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitStruct);
	  }
	  return ADCinuse;
}


extern inline void PinSetBit(int pin, unsigned int offset) {
	GPIO_InitTypeDef GPIO_InitDef;
	switch (offset){
	case LATCLR:
		PinDef[pin].sfr->BSRR = (PinDef[pin].bitnbr)<<16;return;
	case LATSET:
		PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr;return;
	case LATINV:
		PinDef[pin].sfr->ODR ^= PinDef[pin].bitnbr;return;
	case TRISSET:
		GPIO_InitDef.Pull = GPIO_NOPULL; //set as input with no pullup or down
		GPIO_InitDef.Pin = PinDef[pin].bitnbr;
		GPIO_InitDef.Mode = GPIO_MODE_INPUT;
		GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
	case TRISCLR:
		GPIO_InitDef.Pull = GPIO_NOPULL; //set as output with no pullup or down
		GPIO_InitDef.Pin = PinDef[pin].bitnbr;
		GPIO_InitDef.Mode = GPIO_MODE_OUTPUT_PP;
		GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
	case CNPUSET:
		GPIO_InitDef.Pin = PinDef[pin].bitnbr;
		GPIO_InitDef.Pull = GPIO_PULLUP; //set as input with pullup
		GPIO_InitDef.Mode = GPIO_MODE_INPUT;
		GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
	    return;
	case CNPDSET:
		GPIO_InitDef.Pin = PinDef[pin].bitnbr;
		GPIO_InitDef.Pull = GPIO_PULLDOWN; //set as input with pulldown
		GPIO_InitDef.Mode = GPIO_MODE_INPUT;
		GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
	    return;
	case CNPUCLR:
	case CNPDCLR:
		GPIO_InitDef.Pin = PinDef[pin].bitnbr;
		GPIO_InitDef.Pull = GPIO_NOPULL; //set as input with no pullup or down
		GPIO_InitDef.Mode = GPIO_MODE_INPUT;
		GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
		return;
	case ODCCLR:
		GPIO_InitDef.Pull = GPIO_NOPULL; //set as push-pull output
		GPIO_InitDef.Pin = PinDef[pin].bitnbr;
		GPIO_InitDef.Mode = GPIO_MODE_OUTPUT_PP;
		GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
		return;
	case ODCSET:
		GPIO_InitDef.Pull = GPIO_NOPULL; //set as output with open drain
		GPIO_InitDef.Pin = PinDef[pin].bitnbr;
		GPIO_InitDef.Mode = GPIO_MODE_OUTPUT_OD;
		GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
		return;
	default: error("Unknown PinSetBit command");
	}
}
// return the value of a pin's input
int PinRead(int pin) {
    return  PinDef[pin].sfr->IDR & PinDef[pin].bitnbr? 1: 0;
}
// return a pointer to the pin's sfr register
volatile unsigned int GetPinStatus(int pin) {
    return (PinDef[pin].sfr->ODR>>PinDef[pin].bitnbr) & 1;
}
// return an integer representing the bit number in the sfr corresponding to the pin's bit
int GetPinBit(int pin) {
    return PinDef[pin].bitnbr;
}
void WriteCoreTimer(unsigned long timeset){
	FastTimer+=__HAL_TIM_GET_COUNTER(&htim5);
	__HAL_TIM_SET_COUNTER(&htim5, timeset);
}
unsigned long ReadCoreTimer(void){
	return __HAL_TIM_GET_COUNTER(&htim5);
}
unsigned long readusclock(void){
	return __HAL_TIM_GET_COUNTER(&htim5)/ticks_per_microsecond;
}
void writeusclock(unsigned long timeset){
	FastTimer+=__HAL_TIM_GET_COUNTER(&htim5);
	__HAL_TIM_SET_COUNTER(&htim5, timeset*ticks_per_microsecond);
}
unsigned long ReadCount5(void){
	return __HAL_TIM_GET_COUNTER(&htim2);
}
void WriteCount5(unsigned long timeset){
	__HAL_TIM_SET_COUNTER(&htim2, timeset);
}

/*******************************************************************************************
External I/O related commands in MMBasic
========================================
These are the functions responsible for executing the ext I/O related  commands in MMBasic
They are supported by utility functions that are grouped at the end of this file

Each function is responsible for decoding a command
all function names are in the form cmd_xxxx() (for a basic command) or fun_xxxx() (for a
basic function) so, if you want to search for the function responsible for the LOCATE command
look for cmd_name

There are 4 items of information that are setup before the command is run.
All these are globals.

int cmdtoken	This is the token number of the command (some commands can handle multiple
				statement types and this helps them differentiate)

char *cmdline	This is the command line terminated with a zero char and trimmed of leading
				spaces.  It may exist anywhere in memory (or even ROM).

char *nextstmt	This is a pointer to the next statement to be executed.  The only thing a
				y=spi(1,2,3command can do with it is save it or change it to some other location.

char *CurrentLinePtr  This is read only and is set to NULL if the command is in immediate mode.

The only actions a command can do to change the program flow is to change nextstmt or
execute longjmp(mark, 1) if it wants to abort the program.

********************************************************************************************/


// this is invoked as a command (ie, pin(3) = 1)
// first get the argument then step over the closing bracket.  Search through the rest of the command line looking
// for the equals sign and step over it, evaluate the rest of the command and set the pin accordingly
void cmd_pin(void) {
	int pin;
    long long int value;
	pin = GetPinArg(cmdline);
    if(IsInvalidPin(pin)) error("Invalid pin");
	cmdline = GetAssignedValue(cmdline, "Invalid syntax");          // the = after the ) (#101)
	value = getinteger(cmdline);
    if(ExtCurrentConfig[pin] == EXT_NOT_CONFIG || ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT)
		PinPut(pin, value != 0);
		else ExtSet(pin, value);
}

/* PIN(n) and PIN(n) = v for a CSUB (the PicoMite's PinVal and PinPut, through the CallTable).  Neither may call
   error(): its longjmp would abandon the CSUB.  So they check and give a defined answer instead: PinVal is 0 for
   an invalid pin, and for an analog, frequency or period input (PIN( reads those through the ADC and the timers,
   which can raise errors); PinPut does nothing to a pin that is not an output. */
MMFLOAT PinVal(int pin) {
    if(IsInvalidPin(pin)) return 0;
    switch(ExtCurrentConfig[pin]) {
        case EXT_DIG_IN: case EXT_CNT_IN: case EXT_INT_HI: case EXT_INT_LO: case EXT_INT_BOTH:
        case EXT_DIG_OUT: case EXT_OC_OUT:
            return (MMFLOAT)ExtInp(pin);
        default:
            return 0;
    }
}
void PinPut(int pin, int val) {
    if(IsInvalidPin(pin)) return;
    if(ExtCurrentConfig[pin] == EXT_NOT_CONFIG || ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT)
		PinDef[pin].sfr->BSRR = (PinDef[pin].bitnbr)<<(val ? 0:16);
}



/* an analog input's conversion (SETPIN AIN's bits, left-aligned in 16 as ADCdiv has them), from the ADC its pin is on:
   PIN()'s, and a loadable program's adc_read (Loader.c) */
uint32_t PinAnalogRaw(int pin) {
	ADC_ChannelConfTypeDef sConfig = {0};
	ADC_HandleTypeDef *h;
	uint32_t v;
	int inuse = ADC_init(pin, 0);
	h = inuse == 1 ? &hadc1 : inuse == 2 ? &hadc2 : &hadc3;
	sConfig.Channel      = PinDef[pin].ADCchannel;                  /* Sampled channel number */
	sConfig.Rank         = ADC_REGULAR_RANK_1;                      /* Rank of sampled channel number ADCx_CHANNEL */
	sConfig.SamplingTime = (ADCbits[pin]<10 ? ADC_SAMPLETIME_2CYCLES_5 : (ADCbits[pin]<12 ? ADC_SAMPLETIME_8CYCLES_5 : ADC_SAMPLETIME_64CYCLES_5));
	sConfig.SingleDiff   = ADC_SINGLE_ENDED;                        /* Single-ended input channel */
	sConfig.OffsetNumber = ADC_OFFSET_NONE;                         /* No offset subtraction */
	sConfig.Offset = 0;
	if(HAL_ADC_ConfigChannel(h, &sConfig) != HAL_OK) error("HAL_ADC_ConfigChannel");
	if(HAL_ADC_Start(h) != HAL_OK) error("HAL_ADC_Start");
	if(HAL_ADC_PollForConversion(h, 10) != HAL_OK) error("HAL_ADC_PollForConversion");
	v = HAL_ADC_GetValue(h);
	if(HAL_ADC_DeInit(h) != HAL_OK) error("HAL_ADC_DeInit");
	return v;
}

// this is invoked as a function (ie, x = pin(3) )
void fun_pin(void) {
    if(PicoFlavour() != PICO_NONE) {                                // the PicoMite's PIN(TEMP), without quotes, and PIN(BOOTSEL),
        if(checkstring(ep, "TEMP")) ep = "\"TEMP\"";                // a button that is not here
        else if(checkstring(ep, "BOOTSEL")) {
            iret = 0;
            targ = T_INT;
            return;
        }
    }
    MMFLOAT f;
    long long int i64;
    char *ss;
    int t=PinFnArg(ep, &f, &i64, &ss);                             // (OPTION PICOMITE: GPn or "GPn" is its pin)
	ADC_ChannelConfTypeDef sConfig;
	int pin;
	if(t & T_STR){
		ss=MtoC(ss);
		if(strcasecmp(ss, "DAC1")==0){
			ADC_init(0 ,0);
		      sConfig.Channel      = ADC_CHANNEL_DAC1CH1_ADC2;             /* Sampled channel number */
			  sConfig.Rank         = ADC_REGULAR_RANK_1;          /* Rank of sampled channel number ADCx_CHANNEL */
			  sConfig.SamplingTime = ADC_SAMPLETIME_64CYCLES_5;    /* Sampling time (number of clock cycles unit) */
			  sConfig.SingleDiff   = ADC_SINGLE_ENDED;            /* Single-ended input channel */
			  sConfig.OffsetNumber = ADC_OFFSET_NONE;             /* No offset subtraction */
			  sConfig.Offset = 0;                                 /* Parameter discarded because offset correction is disabled */


			  if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK)
			  {
			    /* Channel Configuration Error */
				    error("HAL_ADC_ConfigChannel");
			  }
		    if (HAL_ADC_Start(&hadc2) != HAL_OK)
		    {
		      /* Start Conversation Error */
		      error("HAL_ADC_Start");
		    }

		    /*##-4- Wait for the end of conversion #####################################*/
		    /*  For simplicity reasons, this example is just waiting till the end of the
		        conversion, but application may perform other tasks while conversion
		        operation is ongoing. */
		    if (HAL_ADC_PollForConversion(&hadc2, 50) != HAL_OK)
		    {
		      /* End Of Conversion flag not set on time */
		        error("HAL_ADC_PollForConversion");
		    }
		    else
		    {
		      /* ADC conversion completed */
		      /*##-5- Get the converted value of regular channel  ########################*/
    			fret=(double)(HAL_ADC_GetValue(&hadc2))/ADCdiv[16] * VCC;
		    }
			if (HAL_ADC_DeInit(&hadc2) != HAL_OK)
			{
			    /* ADC de-initialization Error */
			    error("HAL_ADC_DeInit");
			}


		    targ = T_NBR;
		    return;
		} else if(strcasecmp(ss, "DAC2")==0){
			ADC_init(0 ,0);
		      sConfig.Channel      = ADC_CHANNEL_DAC1CH2_ADC2;             /* Sampled channel number */
			  sConfig.Rank         = ADC_REGULAR_RANK_1;          /* Rank of sampled channel number ADCx_CHANNEL */
			  sConfig.SamplingTime = ADC_SAMPLETIME_64CYCLES_5;    /* Sampling time (number of clock cycles unit) */
			  sConfig.SingleDiff   = ADC_SINGLE_ENDED;            /* Single-ended input channel */
			  sConfig.OffsetNumber = ADC_OFFSET_NONE;             /* No offset subtraction */
			  sConfig.Offset = 0;                                 /* Parameter discarded because offset correction is disabled */


			  if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK)
			  {
			    /* Channel Configuration Error */
				    error("HAL_ADC_ConfigChannel");
			  }
		    if (HAL_ADC_Start(&hadc2) != HAL_OK)
		    {
		      /* Start Conversation Error */
		      error("HAL_ADC_Start");
		    }

		    /*##-4- Wait for the end of conversion #####################################*/
		    /*  For simplicity reasons, this example is just waiting till the end of the
		        conversion, but application may perform other tasks while conversion
		        operation is ongoing. */
		    if (HAL_ADC_PollForConversion(&hadc2, 50) != HAL_OK)
		    {
		      /* End Of Conversion flag not set on time */
		        error("HAL_ADC_PollForConversion");
		    }
		    else
		    {
		      /* ADC conversion completed */
		      /*##-5- Get the converted value of regular channel  ########################*/
    			fret=(double)(HAL_ADC_GetValue(&hadc2))/ADCdiv[16] * VCC;
		    }

			if (HAL_ADC_DeInit(&hadc2) != HAL_OK)
			{
			    /* ADC de-initialization Error */
			    error("HAL_ADC_DeInit");
			}

		    targ = T_NBR;
		    return;
		} else if(strcasecmp(ss, "BAT")==0){
			ADC_init(-1 ,0);
		      sConfig.Channel      = ADC_CHANNEL_VBAT_DIV4;             /* Sampled channel number */
			  sConfig.Rank         = ADC_REGULAR_RANK_1;          /* Rank of sampled channel number ADCx_CHANNEL */
			  sConfig.SamplingTime = ADC_SAMPLETIME_64CYCLES_5;    /* Sampling time (number of clock cycles unit) */
			  sConfig.SingleDiff   = ADC_SINGLE_ENDED;            /* Single-ended input channel */
			  sConfig.OffsetNumber = ADC_OFFSET_NONE;             /* No offset subtraction */
			  sConfig.Offset = 0;                                 /* Parameter discarded because offset correction is disabled */


			  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
			  {
			    /* Channel Configuration Error */
				    error("HAL_ADC_ConfigChannel");
			  }
		    if (HAL_ADC_Start(&hadc3) != HAL_OK)
		    {
		      /* Start Conversation Error */
		      error("HAL_ADC_Start");
		    }

		    /*##-4- Wait for the end of conversion #####################################*/
		    /*  For simplicity reasons, this example is just waiting till the end of the
		        conversion, but application may perform other tasks while conversion
		        operation is ongoing. */
		    if (HAL_ADC_PollForConversion(&hadc3, 50) != HAL_OK)
		    {
		      /* End Of Conversion flag not set on time */
		        error("HAL_ADC_PollForConversion");
		    }
		    else
		    {
		      /* ADC conversion completed */
		      /*##-5- Get the converted value of regular channel  ########################*/
    			fret=(double)(HAL_ADC_GetValue(&hadc3))/ADCdiv[16] * VCC * (double)4.0;
		    }
			if (HAL_ADC_DeInit(&hadc3) != HAL_OK)
			{
			    /* ADC de-initialization Error */
			    error("HAL_ADC_DeInit");
			}


		    targ = T_NBR;
		    return;
		} else if(strcasecmp(ss, "TEMP")==0){
			uint16_t *TS_CAL1=(uint16_t *)0x1FF1E820;
			uint16_t *TS_CAL2=(uint16_t *)0x1FF1E840;
			ADC_init(-1 ,0);
		      sConfig.Channel      = ADC_CHANNEL_TEMPSENSOR;             /* Sampled channel number */
			  sConfig.Rank         = ADC_REGULAR_RANK_1;          /* Rank of sampled channel number ADCx_CHANNEL */
			  sConfig.SamplingTime = ADC_SAMPLETIME_64CYCLES_5;    /* Sampling time (number of clock cycles unit) */
			  sConfig.SingleDiff   = ADC_SINGLE_ENDED;            /* Single-ended input channel */
			  sConfig.OffsetNumber = ADC_OFFSET_NONE;             /* No offset subtraction */
			  sConfig.Offset = 0;                                 /* Parameter discarded because offset correction is disabled */

			  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
			  {
			    /* Channel Configuration Error */
				    error("HAL_ADC_ConfigChannel");
			  }
		    if (HAL_ADC_Start(&hadc3) != HAL_OK)
		    {
		      /* Start Conversation Error */
		      error("HAL_ADC_Start");
		    }

		    /*##-4- Wait for the end of conversion #####################################*/
		    /*  For simplicity reasons, this example is just waiting till the end of the
		        conversion, but application may perform other tasks while conversion
		        operation is ongoing. */
		    if (HAL_ADC_PollForConversion(&hadc3, 50) != HAL_OK)
		    {
		      /* End Of Conversion flag not set on time */
		        error("HAL_ADC_PollForConversion");
		    }
		    else
		    {
		      /* ADC conversion completed */
		      /*##-5- Get the converted value of regular channel  ########################*/
		      fret = ((double)(80.0)) / ((double)(*TS_CAL2-*TS_CAL1)) * (((double)(HAL_ADC_GetValue(&hadc3)))-((double)*TS_CAL1)) + ((double)30.0) ;
		    }
			if (HAL_ADC_DeInit(&hadc3) != HAL_OK)
			{
			    /* ADC de-initialization Error */
			    error("HAL_ADC_DeInit");
			}


		    targ = T_NBR;
		    return;
		} else if(strcasecmp(ss, "SREF")==0){
			uint16_t *VREF=(uint16_t *)0x1FF1E860;
			fret=(MMFLOAT)*VREF/(MMFLOAT)0xFFFF * (MMFLOAT)3.3;
		    targ = T_NBR;
			return;
		} else if(strcasecmp(ss, "IREF")==0){
			  ADC_init(-1 ,0);
		      sConfig.Channel      = ADC_CHANNEL_VREFINT;             /* Sampled channel number */
			  sConfig.Rank         = ADC_REGULAR_RANK_1;          /* Rank of sampled channel number ADCx_CHANNEL */
			  sConfig.SamplingTime = ADC_SAMPLETIME_64CYCLES_5;    /* Sampling time (number of clock cycles unit) */
			  sConfig.SingleDiff   = ADC_SINGLE_ENDED;            /* Single-ended input channel */
			  sConfig.OffsetNumber = ADC_OFFSET_NONE;             /* No offset subtraction */
			  sConfig.Offset = 0;                                 /* Parameter discarded because offset correction is disabled */


			  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
			  {
			    /* Channel Configuration Error */
				    error("HAL_ADC_ConfigChannel");
			  }
		    if (HAL_ADC_Start(&hadc3) != HAL_OK)
		    {
		      /* Start Conversation Error */
		      error("HAL_ADC_Start");
		    }

		    /*##-4- Wait for the end of conversion #####################################*/
		    /*  For simplicity reasons, this example is just waiting till the end of the
		        conversion, but application may perform other tasks while conversion
		        operation is ongoing. */
		    if (HAL_ADC_PollForConversion(&hadc3, 50) != HAL_OK)
		    {
		      /* End Of Conversion flag not set on time */
		        error("HAL_ADC_PollForConversion");
		    }
		    else
		    {
		      /* ADC conversion completed */
		      /*##-5- Get the converted value of regular channel  ########################*/
    			fret=(double)(HAL_ADC_GetValue(&hadc3))/ADCdiv[16] * VCC;
		    }

			if (HAL_ADC_DeInit(&hadc3) != HAL_OK)
			{
			    /* ADC de-initialization Error */
			    error("HAL_ADC_DeInit");
			}

		    targ = T_NBR;
		    return;
		} else error("Syntax");
	} else {
		if(t & T_INT) pin = i64;
		else pin = FloatToInt32(f);
        if(IsInvalidPin(pin)) error("Invalid pin");
        switch(ExtCurrentConfig[pin]) {
            case EXT_DIG_IN:
            					iret = PinDef[pin].sfr->IDR & PinDef[pin].bitnbr? 1: 0;
            					targ = T_INT;
            					return;
            case EXT_CNT_IN:
            case EXT_INT_HI:
            case EXT_INT_LO:
            case EXT_INT_BOTH:
            case EXT_DIG_OUT:
            case EXT_OC_OUT:    iret = ExtInp(pin);
                                targ = T_INT;
                                return;
            case EXT_PER_IN:	// if period measurement get the count and average it over the number of cycles
                                if(pin == INT1PIN) fret = (MMFLOAT)ExtInp(pin) / INT1InitTimer;
                                else if(pin == INT2PIN)  fret = (MMFLOAT)ExtInp(pin) / (MMFLOAT)INT2InitTimer;
                                else if(pin == INT3PIN)  fret = (MMFLOAT)ExtInp(pin) / (MMFLOAT)INT3InitTimer;
                                else if(pin == INT4PIN)  fret = (MMFLOAT)ExtInp(pin) / (MMFLOAT)INT4InitTimer;
                                else if(pin == COUNT5)  fret = (MMFLOAT)ExtInp(pin) / (MMFLOAT)INT5InitTimer;
                                targ = T_NBR;
                                return;
            case EXT_FREQ_IN:	// if frequency measurement get the count and scale the reading
                                if(pin == INT1PIN) fret = (MMFLOAT)(ExtInp(pin)) * (MMFLOAT)1000.0 / (MMFLOAT)INT1InitTimer;
                                else if(pin == INT2PIN)  fret = (MMFLOAT)(ExtInp(pin)) * (MMFLOAT)1000.0 / (MMFLOAT)INT2InitTimer;
                                else if(pin == INT3PIN)  fret = (MMFLOAT)(ExtInp(pin)) * (MMFLOAT)1000.0 / (MMFLOAT)INT3InitTimer;
                                else if(pin == INT4PIN)  fret = (MMFLOAT)(ExtInp(pin)) * (MMFLOAT)1000.0 / (MMFLOAT)INT4InitTimer;
                                else if(pin == COUNT5)  fret = (MMFLOAT)(ExtInp(pin)) * (MMFLOAT)1000.0 / (MMFLOAT)INT5InitTimer;
                                 targ = T_NBR;
                                return;
            case EXT_ANA_IN:    break;
            default:            error("Pin is not an input");
        }

		PinAdcValue(pin, PinAnalogRaw(pin));                        // (the conversion: PinAnalogRaw, above)
		targ = ADCraw[pin] ? T_INT : T_NBR;
		return;
	}
}



// this is invoked as a command (ie, port(3, 8) = Value)
// first get the arguments then step over the closing bracket.  Search through the rest of the command line looking
// for the equals sign and step over it, evaluate the rest of the command and set the pins accordingly
void cmd_port(void) {
	int pin, nbr;
	uint64_t value;                                                 // (unsigned: beyond 32 pins a signed int repeated bit 31)
	uint64_t mask = 0, set = 0;                                     // the pins as GPs (gpio_put_masked64), and those set
    int i, gp, g;
	getargs(&cmdline, NBRPINS * 4, ",");

	if((argc & 0b11) != 0b11) error("Invalid syntax");

    // step over the equals sign and get the value for the assignment
	cmdline = GetAssignedValue(cmdline, "Invalid syntax");          // the = after the ) (#101)
	value = getinteger(cmdline);

    for(i = 0; i < argc; i += 4) {
        gp = PinArgGP(argv[i], &pin);
        nbr = getinteger(argv[i + 2]);

        if(nbr < 0 || (gp < 0 && pin <= 0)) error("Invalid argument");

        while(nbr) {
            if(gp >= 0) pin = GPPinOf(gp++);
            if(IsInvalidPin(pin) || !(ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT)) error("Invalid output pin");
            if((g = PinGP(pin)) < 0) ExtSet(pin, value & 1);        // (a pin with no GP: at once)
            else {
                mask |= (uint64_t)1 << g;                           // (a pin given twice: the last value, as before)
                set = (set & ~((uint64_t)1 << g)) | ((value & 1) << g);
            }
            value >>= 1;
            nbr--;
            pin++;
        }
    }
    gpio_put_masked64(mask, set);                                   // all at once, a port's pins in one write (the
}                                                                   // PicoMite's in one: gpio_xor_mask64)



// this is invoked as a function (ie, x = port(10,8) )
void fun_port(void) {
	int pin, nbr, i, gp, g;
	int first[NBRPINS], port[NBRPINS], count[NBRPINS];
	int64_t value = 0;                                              // (up to 64 pins)
	uint64_t now;

	getargs(&ep, NBRPINS * 4, ",");
	if((argc & 0b11) != 0b11) error("Invalid syntax");
    for(i = 0; i <= argc / 4; i++) {                                // the arguments, before the pins: a FUNCTION in them can change one
        port[i] = PinArgGP(argv[i * 4], &first[i]);
        count[i] = getinteger(argv[i * 4 + 2]);
        if(count[i] < 0 || (port[i] < 0 && first[i] <= 0)) error("Invalid argument");
    }
	now = gpio_get_all64();                                         // every pin read at once (a port in one read), as the
	                                                                // PicoMite reads them

    while(--i >= 0) {
        gp = port[i];
        pin = first[i];
        nbr = count[i];
        pin += nbr - 1;                                             // we start by reading the most significant bit
        if(gp >= 0) gp += nbr - 1;                                  // (a GP name's: n consecutive GP numbers, as for PORT =)

        while(nbr) {
            if(gp >= 0) pin = GPPinOf(gp--);
            if(IsInvalidPin(pin) || !(ExtCurrentConfig[pin] == EXT_DIG_IN || ExtCurrentConfig[pin] == EXT_INT_HI || ExtCurrentConfig[pin] == EXT_INT_LO || ExtCurrentConfig[pin] == EXT_INT_BOTH
                || ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT)) error("Invalid input pin");   // (an output's state too, as b14's and the PicoMite's)
            value <<= 1;
            value |= (g = PinGP(pin)) < 0 ? PinRead(pin) : (int)((now >> g) & 1);
            nbr--;
            pin--;
        }
    }

    iret = value;
    targ = T_INT;
}



static int PicoSetpin(int argc, char **argv);
void cmd_setpin(void) {
	int i = 0, pin = 0, value, option = 0;
	getargs(&cmdline, 7, ",");
	if(argc%2 == 0 || argc < 3) error("Argument count");
    if(PicoSetpin(argc, argv)) return;                              // (the PicoMite's forms: a port's pins, PWM, IR)

    if(checkstring(argv[2], "OFF") || checkstring(argv[2], "0"))
        value = EXT_NOT_CONFIG;
    else if(checkstring(argv[2], "AIN"))
        value = EXT_ANA_IN;
    else if(checkstring(argv[2], "ARAW")) {                        // (the PicoMite's: AIN's, its PIN() the count)
        if(argc == 5) error("Syntax");
        value = EXT_ANA_IN;
        option = ADC_RAW | (PicoFlavour() != PICO_NONE ? 12 : 16);
    }
    else if(checkstring(argv[2], "DIN"))
        value = EXT_DIG_IN;
    else if(checkstring(argv[2], "FIN"))
        value = EXT_FREQ_IN;
    else if(checkstring(argv[2], "PIN"))
        value = EXT_PER_IN;
    else if(checkstring(argv[2], "CIN"))
        value = EXT_CNT_IN;
    else if(checkstring(argv[2], "INTH"))
        value = EXT_INT_HI;
    else if(checkstring(argv[2], "INTL"))
        value = EXT_INT_LO;
    else if(checkstring(argv[2], "DOUT"))
        value = EXT_DIG_OUT;
    else if(checkstring(argv[2], "OOUT"))
        value = EXT_OC_OUT;
    else if(checkstring(argv[2], "INTB"))
        value = EXT_INT_BOTH;
    else
        value = getint(argv[2], 1, 9);

    // check for any options
    switch(value) {
    	case EXT_ANA_IN:if(option & ADC_RAW) break;                // (ARAW: its bits set above)
    					if(argc == 5) {
    						option = getint((argv[4]), 8, 16);
    						if(option & 1)error("Invalid bit count");
        					} else
        					option = 16;
        break;

        case EXT_DIG_IN:    if(argc == 5) {
                                if(checkstring(argv[4], "PULLUP")) option = CNPUSET;
                                else if(checkstring(argv[4], "PULLDOWN")) option = CNPDSET;
                                else error("Invalid option");
                            } else
                                option = 0;
                            break;
        case EXT_INT_HI:
        case EXT_INT_LO:
        case EXT_INT_BOTH:  if(argc == 7) {
                                if(checkstring(argv[6], "PULLUP")) option = CNPUSET;
                                else if(checkstring(argv[6], "PULLDOWN")) option = CNPDSET;
                                else error("Invalid option");
                            } else
                                option = 0;
                            break;
        case EXT_FREQ_IN:   if(argc == 5)
                                option = getint((argv[4]), 10, 100000);
                            else
                                option = 1000;
                            break;
        case EXT_CNT_IN:   if(argc == 5) {
                                pin = GetPinArg(argv[0]);                                 // (here, and not again below)
                                if(pin == COUNT5) option = (int)GetIntAddress(argv[4]);   // its interrupt
                                else option = getint(argv[4], 1, 5);                      // the edge and pull (ExtCfg)
                            } else
                                option = 0;
                            break;
        case EXT_PER_IN:   if(argc == 5)
                                option = getint((argv[4]), 1, 10000);
                            else
                                option = 1;
                            break;
        case EXT_DIG_OUT:   if(argc == 5) {
                                if(checkstring(argv[4], "OC"))
                                    value = EXT_OC_OUT;
                            else
                                error("Invalid option");
                            }
                            break;
        default:            if(argc > 3) error("Unexpected text");
    }

	if(pin == 0) pin = GetPinArg(argv[0]);                          // (CIN's fifth argument is the edge and pull on pins 7-10, the interrupt on 18)
	char *interrupt = NULL;
	if(value == EXT_INT_HI || value == EXT_INT_LO || value == EXT_INT_BOTH) {   // (before the pin is changed: it was left armed
		if(argc < 5) error("Argument count");                       // with no routine, or with an old one's)
		interrupt = GetIntAddress(argv[4]);							// get the interrupt routine's location
        for(i = 0; i < NBRINTERRUPTS; i++) if(inttbl[i].pin == 0 || inttbl[i].pin == pin) break;
        if(i >= NBRINTERRUPTS) error("Too many interrupts");
	}
    {
        CheckPin(pin, CP_IGNORE_INUSE);
        ExtCfg(pin, value, option);                                 // (it frees the pin's own entry)
    }

	if(interrupt != NULL) {
		// we need to set up a software interrupt
        inttbl[i].pin = pin;
		inttbl[i].intp = interrupt;
		inttbl[i].last = ExtInp(pin);								// save the current pin value for the first test
        switch(value) {                                             // and set trigger polarity
            case EXT_INT_HI:    inttbl[i].lohi = T_LOHI; break;
            case EXT_INT_LO:    inttbl[i].lohi = T_HILO; break;
            case EXT_INT_BOTH:  inttbl[i].lohi = T_BOTH; break;
        }
		IntPoll();
	}
}



void cmd_pulse(void) {
    int pin, i, x, y;
    MMFLOAT f;

	getargs(&cmdline, 3, ",");
	if(argc != 3) error("Invalid syntax");
	pin = GetPinArg(argv[0]);
    if(IsInvalidPin(pin)) error("Invalid pin");
	if(!(ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT)) error("Pin is not an output");

    f = getnumber(argv[2]);                                         // get the pulse width
    if(f < 0) error("Number out of bounds");
    x = f;                                                          // get the integer portion (in mSec)
    y = (int)((f - (MMFLOAT)x) * 1000.0);                             // get the fractional portion (in uSec)

    for(i = 0; i < NBR_PULSE_SLOTS; i++)                            // search looking to see if the pin is in use
        if(PulseCnt[i] != 0 && PulsePin[i] == pin) {
            mT4IntEnable(0);       									// disable the timer interrupt to prevent any conflicts while updating
            PulseCnt[i] = x;                                        // and if the pin is in use, set its time to the new setting or reset if the user wants to terminate
            mT4IntEnable(1);
            if(x == 0) PinSetBit(PulsePin[i], LATINV);
            return;
        }

    if(x == 0 && y == 0) return;                                    // silently ignore a zero pulse width

    if(x < 3) {                                                     // if this is under 3 milliseconds just do it now
        PinSetBit(pin, LATINV);                    // starting edge of the pulse
        uSec(x * 1000 + y);
        PinSetBit(pin, LATINV);                    // finishing edge
        return;
    }

    for(i = 0; i < NBR_PULSE_SLOTS; i++)
        if(PulseCnt[i] == 0) break;                                 // find a spare slot

    if(i >= NBR_PULSE_SLOTS) error("Too many concurrent PULSE commands");

    PinSetBit(pin, LATINV);                        // starting edge of the pulse
    if(x == 1) uSec(500);                                           // prevent too narrow a pulse if there is just one count
    PulsePin[i] = pin;                                              // save the details
    PulseCnt[i] = x;
    PulseActive = true;
}


// LIST PINS (the PicoMite's): each I/O pin of the connector, its GP name (the PicoMite's pin it is, where it is one) and
// what it is set to now: SETPIN's word, or Reserved (a COM port, I2C, SPI, PWM, the stepper and the like) or DS18B20
extern void ListNewLine(int *ListCnt, int all);                     // (Commands.c: LIST's lines, with its pause)
void ListPins(void) {
	static const char *const cfg[] = {"OFF", "AIN", "DIN", "FIN", "PIN", "CIN", "INTH", "INTL", "DOUT", "DOUT OC", "INTB"};
	int listcnt = 1;
	char b[48], gp[16];
	for(int pin = 1; pin <= NBRPINS; pin++) {
		int c = ExtCurrentConfig[pin], g = PinGP(pin);
		const char *s;
		if(IsInvalidPin(pin)) continue;
		if(c == EXT_ANA_IN && ADCraw[pin]) s = "ARAW";
		else if(c >= 0 && c <= EXT_INT_BOTH) s = cfg[c];
		else if(c == EXT_DS18B20_RESERVED) s = "DS18B20";
		else s = "Reserved";
		if(g >= 0) sprintf(gp, "GP%d", g);
		else strcpy(gp, "-");
		sprintf(b, "Pin %-3d %-5s %s", pin, gp, s);
		MMPrintString(b);
		ListNewLine(&listcnt, 0);
	}
}

void fun_pulsin(void) { //allowas timeouts up to 10 seconds
    int pin, polarity;
    unsigned int t1, t2;

	getargs(&ep, 7, ",");
	if((argc &1) != 1 || argc < 3) error("Invalid syntax");
    pin = GetPinArg(argv[0]);
    if(IsInvalidPin(pin)) error("Invalid pin");
	if(ExtCurrentConfig[pin] != EXT_DIG_IN) error("Pin is not an input");
    polarity = getinteger(argv[2]);

    t1 = t2 = 100000;                                               // default timeout is 100mS
    if(argc >= 5) t1 = t2 = getint(argv[4], 5, 10000000);
    if(argc == 7) t2 = getint(argv[6], 5, 10000000);
    iret = -1;                                                      // in anticipation of a timeout
    targ = T_INT;                                                   // (after the arguments, which may hold a function of another type: a timeout returns from below)
    writeusclock(0);
    if(polarity) {
        while(PinRead(pin)) if(readusclock() > t1) return;
        while(!PinRead(pin)) if(readusclock() > t1) return;
        writeusclock(0);
        while(PinRead(pin)) if(readusclock() > t2) return;
    } else {
        while(!PinRead(pin)) if(readusclock() > t1) return;
        while(PinRead(pin)) if(readusclock() > t1) return;
        writeusclock(0);
        while(!PinRead(pin)) if(readusclock() > t2) return;
    }
    t1 = readusclock();
    iret = t1;
}



/****************************************************************************************************************************
IR routines
*****************************************************************************************************************************/

void cmd_ir(void) {
    char *p;
    int i, pin, dev, cmd;
    if(checkstring(cmdline, "CLOSE")) {
        IrClose();
    	HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);
    } else if((p = checkstring(cmdline, "SEND"))) {
        getargs(&p, 5, ",");
        pin = GetPinArg(argv[0]);
        dev = getint(argv[2], 0, 0b11111);
        cmd = getint(argv[4], 0, 0b1111111);
        ExtCfg(pin, EXT_DIG_OUT, 0);
        cmd = (dev << 7) | cmd;
        IRSendSignal(pin, 186);
        for(i = 0; i < 12; i++) {
            uSec(600);
            if(cmd & 1)
                IRSendSignal(pin, 92);
            else
                IRSendSignal(pin, 46);
            cmd >>= 1;
        }
    } else {
        getargs(&cmdline, 5, ",");
        if(IrState != IR_CLOSED) error("Already open");
        if(argc%2 == 0 || argc == 0) error("Invalid syntax");
        IrVarType = 0;
        IrDev = findvar(argv[0], V_FIND);
        RequireGlobal(IrDev);                                       // the timer interrupt writes through it (IR is not open yet)
        if(VREC(VarIndex)->type & T_CONST) error("Cannot change a constant");
        if(FoundType() & T_STR)  error("Invalid variable");
        if(FoundType() & T_NBR) IrVarType |= 0b01;
        IrCmd = findvar(argv[2], V_FIND);
        RequireGlobal(IrCmd);
        if(VREC(VarIndex)->type & T_CONST) error("Cannot change a constant");
        if(FoundType() & T_STR)  error("Invalid variable");
        if(FoundType() & T_NBR) IrVarType |= 0b10;
        IntSignal();
        IrInterrupt = GetIntAddress(argv[4]);							// get the interrupt location
        IrInit();
    }
}


void IrInit(void) {
    writeusclock(0);
//******    ExtCfg(IRPIN, EXT_DIG_IN, 0);
	IR_InitDef.Pull = GPIO_PULLUP; //set as input with no pullup or down
	IR_InitDef.Pin = PinDef[IRPIN].bitnbr;
	IR_InitDef.Mode = GPIO_MODE_IT_RISING_FALLING;
	IR_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	HAL_NVIC_SetPriority(EXTI15_10_IRQn, IRQ_PRI(2), 0);
	HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
	HAL_GPIO_Init(PinDef[IRPIN].sfr, &IR_InitDef);
    IrReset();
}


const char *ExtKeeps(void) {                                        // (Kept, MMBasic.c)
    return IrState != IR_CLOSED && (Kept(IrDev) || Kept(IrCmd)) ? "IR" : NULL;
}

// IR off: the timer no longer decodes a message, so nothing more is written to the variables IR OPEN gave it (ClearExternalIO,
// and EDIT and FM before they clear the variables and the heap: the PicoMite's ClearRuntime does it there)
void IrClose(void) {
    IrState = IR_CLOSED;
    IrInterrupt = NULL;
    IrGotMsg = false;
}

void IrReset(void) {
	IrState = IR_WAIT_START;
    IrCount = 0;
    writeusclock(0);
}


// this modulates (at about 38KHz) the IR beam for transmit
// half_cycles is the number of half cycles to send.  ie, 186 is about 2.4mSec
void IRSendSignal(int pin, int half_cycles) {
    while(half_cycles--) {
        PinSetBit(pin, LATINV);
        uSec(13);
    }
}




/****************************************************************************************************************************
 The LCD command
*****************************************************************************************************************************/
/*
void LCD_Nibble(int Data, int Flag, int Wait_uSec);
void LCD_Byte(int Data, int Flag, int Wait_uSec);
void LcdPinSet(int pin, int val);
static char lcd_pins[6];

void cmd_lcd(void)
 {
    char *p;
    int i, j;

    if((p = checkstring(cmdline, "INIT"))) {
        getargs(&p, 11, ",");
        if(argc != 11) error("Invalid syntax");
        if(*lcd_pins) error("Already open");
        for(i = 0; i < 6; i++) {
            lcd_pins[i] = GetPinArg(argv[i * 2]);
            if(ExtCurrentConfig[(int)lcd_pins[i]] >= EXT_COM_RESERVED)  error("Pin is in use");
            ExtCfg(lcd_pins[i], EXT_DIG_OUT, 0);
            ExtCfg(lcd_pins[i], EXT_COM_RESERVED, 0);
        }
        LCD_Nibble(0b0011, 0, 5000);                                // reset
        LCD_Nibble(0b0011, 0, 5000);                                // reset
        LCD_Nibble(0b0011, 0, 5000);                                // reset
        LCD_Nibble(0b0010, 0, 2000);                                // 4 bit mode
        LCD_Byte(0b00101100, 0, 600);                               // 4 bits, 2 lines
        LCD_Byte(0b00001100, 0, 600);                               // display on, no cursor
        LCD_Byte(0b00000110, 0, 600);                               // increment on write
        LCD_Byte(0b00000001, 0, 3000);                              // clear the display
        return;
    }

    if(!*lcd_pins) error("Not open");
    if(checkstring(cmdline, "CLOSE")) {
        for(i = 0; i < 6; i++) {
			ExtCfg(lcd_pins[i], EXT_NOT_CONFIG, 0);					// all set to unconfigured
			ExtSet(lcd_pins[i], 0);									// all outputs (when set) default to low
            *lcd_pins = 0;
        }
    } else if((p = checkstring(cmdline, "CLEAR"))) {                // clear the display
        LCD_Byte(0b00000001, 0, 3000);
    } else if((p = checkstring(cmdline, "CMD")) || (p = checkstring(cmdline, "DATA"))) { // send a command or data
        getargs(&p, MAX_ARG_COUNT * 2, ",");
        for(i = 0; i < argc; i += 2) {
            j = getint(argv[i], 0, 255);
            LCD_Byte(j, toupper(*cmdline) == 'D', 0);
        }
    } else {
        const char linestart[4] = {0, 64, 20, 84};
        int center, pos;

        getargs(&cmdline, 5, ",");
        if(argc != 5) error("Invalid syntax");
        i = getint(argv[0], 1, 4);
        pos = 1;
        if(checkstring(argv[2], "C8"))
            center = 8;
        else if(checkstring(argv[2], "C16"))
            center = 16;
        else if(checkstring(argv[2], "C20"))
            center = 20;
        else if(checkstring(argv[2], "C40"))
            center = 40;
        else {
            center = 0;
            pos = getint(argv[2], 1, 256);
        }
        p = getstring(argv[4]);                                     // returns an MMBasic string
        i = 128 + linestart[i - 1] + (pos - 1);
        LCD_Byte(i, 0, 600);
        for(j = 0; j < (center - *p) / 2; j++) {
            LCD_Byte(' ', 1, 0);
        }
        for(i = 1; i <= *p; i++) {
            LCD_Byte(p[i], 1, 0);
            j++;
        }
        for(; j < center; j++) {
            LCD_Byte(' ', 1, 0);
        }
    }
}



void LCD_Nibble(int Data, int Flag, int Wait_uSec) {
    int i;
    LcdPinSet(lcd_pins[4], Flag);
    for(i = 0; i < 4; i++)
        LcdPinSet(lcd_pins[i], (Data >> i) & 1);
    LcdPinSet(lcd_pins[5], 1); uSec(250); LcdPinSet(lcd_pins[5], 0);
    if(Wait_uSec)
        uSec(Wait_uSec);
    else
        uSec(250);
}


void LCD_Byte(int Data, int Flag, int Wait_uSec) {
    LCD_Nibble(Data/16, Flag, 0);
    LCD_Nibble(Data, Flag, Wait_uSec);
}


void LcdPinSet(int pin, int val) {
    PinSetBit(pin, val ? LATSET : LATCLR);
}
*/
// round a float to an integer
unsigned short FloatToUint16(MMFLOAT x) {
    if(x<0 || x > 65535 + 0.5)
        error("Number range");
    return (x >= 0 ? (unsigned short)(x + 0.5) : (unsigned short)(x - 0.5)) ;
}

/****************************************************************************************************************************
 The DHT22 function
*****************************************************************************************************************************/

//#define CoreTicks(us) (((us * 1000u) / (2000000000u/PeripheralBusSpeed)))  // how many core timer ticks does the argument in uS represent

void DHT22(char *p) {
    int pin;
    long long int r;
    int i, timeout, scale=0;;
    MMFLOAT *temp, *humid;

    getargs(&p, 7, ",");
    if(!(argc == 5 || argc == 7)) error("Incorrect number of arguments");

    // get the two variables
	temp = findvar(argv[2], V_FIND);
	if(!(FoundType() & T_NBR)) error("Invalid variable");
	humid = findvar(argv[4], V_FIND);
	if(!(FoundType() & T_NBR)) error("Invalid variable");

    // get the pin number and set it up
    pin = GetPinArg(argv[0]);
    if(IsInvalidPin(pin)) error("Invalid pin");
    if(ExtCurrentConfig[pin] != EXT_NOT_CONFIG)  error("Pin is in use");
    ExtCfg(pin, EXT_OC_OUT, 0);
    if(argc==7){
    	scale=getint(argv[6],0,1);
    }
    // pulse the pin low for 1mS
    PinSetBit(pin, LATCLR);
    uSec(1000+scale*18000);
    writeusclock(0);
    timeout = 400;
    PinSetBit(pin, CNPUSET);
    uSec(5);
    // wait for the DHT22 to pull the pin low and return it high then take it low again
    while(PinRead(pin)) if(readusclock() > timeout) goto error_exit;
    while(!PinRead(pin)) if(readusclock() > timeout) goto error_exit;
    while(PinRead(pin)) if(readusclock() > timeout) goto error_exit;

    // now we wait for the pin to go high and measure how long it stays high (> 50uS is a one bit, < 50uS is a zero bit)
    for(r = i = 0; i < 40; i++) {
    	timeout=400;
        while(!PinRead(pin)) if(readusclock() > timeout) goto error_exit;
        timeout=400;writeusclock(0);
        while(PinRead(pin)) if(readusclock() > timeout) goto error_exit;
        r <<= 1;
        r |= (readusclock() > 50);
    }

    // we have all 40 bits
    // first validate against the checksum
    if( ( ( ((r >> 8) & 0xff) + ((r >> 16) & 0xff) + ((r >> 24) & 0xff) + ((r >> 32) & 0xff) ) & 0xff) != (r & 0xff)) goto error_exit;                                           // returning temperature
    if(scale==0){
		*temp = (MMFLOAT)((r >> 8) &0x7fff) / 10.0;                       // get the temperature
		if((r >> 8) &0x8000) *temp = -*temp;                            // the top bit is the sign
		*humid = (MMFLOAT)(r >> 24) / 10.0;                               // get the humidity
    } else {
		*temp = (MMFLOAT)((signed char)((r>>16) & 0xFF));                       // get the temperature
		*humid = (MMFLOAT)((signed char)(r >> 32));                               // get the humidity
    }
    goto normal_exit;

error_exit:
    *temp = *humid = 1000.0;                                        // an obviously incorrect reading

normal_exit:
    ExtCfg(pin, EXT_NOT_CONFIG, 0);
    PinSetBit(pin, LATCLR);
}

/* BITSTREAM pin, count, array() [, mode]: the array's values are the times in microseconds between the pin's changes,
   0 to 65535 (TIM17 counts microseconds in 16 bits; the PicoMite's go to 67108). Mode 0, push-pull, changes the pin and
   then waits each time, as it always did here and as the PicoMite's bitstream() does; mode 1, open-collector, drives
   the pin low or lets it go (pulled up, high) and waits first, as the PicoMite's bitstream2() does, and needs an even
   count so that the pin ends released.
   BITSTREAM pin1, count1, array1(), mode1, pin2, count2, array2() [, mode2 [, logic]]: two streams at once, each pin
   changing at its own times (the PicoMite's dual-pin form, 26 Oct 2026). When the pins are the same pin, 'logic'
   says how the two streams make its level: 0 XOR (a change on either), 1 AND, 2 OR. A pin not set up is made an
   output, open-drain and pulled up for mode 1. Interrupts are off while the streams run. */
static unsigned short *BitstreamTimes(char *arg, int num, int argn, const char *small) {
	MMFLOAT *a1float=NULL;
	int64_t *a1int=NULL;
	unsigned short *data;
	if(parsenumberarray(arg, &a1float, &a1int, argn, 1, NULL, false, NULL) < num) error((char *)small);
	data=GetTempMemory(num * sizeof(unsigned short));
	for(int i = 0; i < num; i++) {
		if(a1float!=NULL) data[i] = FloatToUint16(*a1float++);
		else {
			if(*a1int <0 || *a1int>65535) error("Number range");
			data[i] = *a1int++;
		}
	}
	return data;
}

static int BitstreamPin(int pin, int mode, int num, const char *odd) {
	if(IsInvalidPin(pin)) error("Invalid pin");
	if(!(ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT || ExtCurrentConfig[pin] == EXT_NOT_CONFIG))
		error("Pin is not an output");
	if(mode) {                                                      // open-collector: open-drain, pulled up, released
		if(num & 1) error((char *)odd);
		PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr;                 // (first, or a pin not set up would go low for a moment)
		if(ExtCurrentConfig[pin] != EXT_OC_OUT) ExtCfg(pin, EXT_OC_OUT, 0);
		int b = 2 * __builtin_ctz(PinDef[pin].bitnbr);              // the pull-up alone: PinSetBit's CNPUSET makes the pin an input,
		MODIFY_REG(PinDef[pin].sfr->PUPDR, 3u << b, GPIO_PULLUP << b);   // and nothing came out
	} else if(ExtCurrentConfig[pin] == EXT_NOT_CONFIG) ExtCfg(pin, EXT_DIG_OUT, 0);
	return pin;
}

// the two streams (n2 0 for one): wait each change's time since the last, then change (the PicoMite's bitstream2)
static void Bitstream2(int pin1, int mode1, unsigned short *d1, int n1, int pin2, int mode2, unsigned short *d2, int n2, int samepin, int logic) {
	int i1 = 0, i2 = 0, s1 = mode1, s2 = mode2, prev, do1, do2;   // (open-collector starts released: high, 1)
	unsigned int r1 = n1 ? d1[0] : 0, r2 = n2 ? d2[0] : 0, wait;
	prev = logic == 1 ? (s1 & s2) : logic == 2 ? (s1 | s2) : (s1 ^ s2);
	__disable_irq();
	MX_TIM17_Init(20);
	__HAL_TIM_SET_AUTORELOAD(&htim17, 0xFFFF);
	__HAL_TIM_SET_COUNTER(&htim17, 0);
	__HAL_TIM_ENABLE(&htim17);
	while(i1 < n1 || i2 < n2) {
		do1 = i1 < n1 && (i2 >= n2 || r1 <= r2);
		do2 = i2 < n2 && (i1 >= n1 || r2 <= r1);
		wait = do1 ? r1 : r2;
		while(__HAL_TIM_GET_COUNTER(&htim17) < wait);
		__HAL_TIM_SET_COUNTER(&htim17, 0);
		if(i1 < n1 && !do1) r1 -= wait;
		if(i2 < n2 && !do2) r2 -= wait;
		if(do1) { s1 ^= 1; if(++i1 < n1) r1 = d1[i1]; }
		if(do2) { s2 ^= 1; if(++i2 < n2) r2 = d2[i2]; }
		if(samepin) {                                               // one pin: the streams' levels combined, the pin
			int c = logic == 1 ? (s1 & s2) : logic == 2 ? (s1 | s2) : (s1 ^ s2);   // changed when that changes (XOR: two
			if(c != prev) { PinDef[pin1].sfr->ODR ^= PinDef[pin1].bitnbr; prev = c; }   // changes at once cancel)
		} else {
			if(do1) PinDef[pin1].sfr->ODR ^= PinDef[pin1].bitnbr;   // (open-drain: low, or released)
			if(do2) PinDef[pin2].sfr->ODR ^= PinDef[pin2].bitnbr;
		}
	}
	HAL_TIM_Base_Stop(&htim17);
	__enable_irq();
}

extern void serialtx(uint64_t gpmask, unsigned char *string, int baud);   // (Src/stepper_cmm2.c)

/* DEVICE SERIALTX pin, baudrate, ostring$: the string sent on the pin as serial data, 8N1, the line high when idle (the
   PicoMite's). The pin is made an output if it is not set up. Interrupts are off while it is sent: serialtx, the
   stepper's TMC22xx transmitter, times the bits by the cycle counter. */
void SerialTX(char *tp) {
	int pin, baud;
	char *s;
	getargs(&tp, 5, ",");
	if(argc != 5) error("Argument count");
	pin = GetPinArg(argv[0]);
	if(IsInvalidPin(pin)) error("Invalid pin");
	baud = getint(argv[2], 110, 230400);
	s = getstring(argv[4]);
	if(!(ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_NOT_CONFIG)) error("Pin | is in use", pin);
	if(ExtCurrentConfig[pin] == EXT_NOT_CONFIG) ExtCfg(pin, EXT_DIG_OUT, 0);
	PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr;                     // (idle, high, before the start bit)
	serialtx(1ULL << PinGP(pin), (unsigned char *)s, baud);
}

/* DEVICE SERIALRX pin, baudrate, istring$, timeout, status [, nbr] [, terminators$]: serial data from the pin, 8N1,
   into istring$ (the PicoMite's). It returns when nbr characters have come (status 2), when one of terminators$ has
   (3), or after timeout milliseconds (-1, with what had come in istring$). nbr is at most what istring$ holds (255
   unless its LENGTH says less), and that if it is left out. A character whose stop bit is low is dropped. The pin is
   made an input, pulled up, if it is not set up, and must be high (idle) at the start: "Framing error". Interrupts are
   off while it waits; the bits are timed by the cycle counter, made 64 bits for a timeout of up to 100 s. */
static uint64_t RxCyc64;
static uint32_t RxCycLast;
static uint64_t RxCycles(void) {
	uint32_t c = DWT->CYCCNT;
	RxCyc64 += (uint32_t)(c - RxCycLast);
	RxCycLast = c;
	return RxCyc64;
}
static int RxUntil(uint64_t t, uint64_t deadline) {                // 0 if the deadline comes first
	uint64_t n;
	while((n = RxCycles()) < t) if(n >= deadline) return 0;
	return 1;
}
void SerialRX(char *tp) {
	int pin, baud, maxchars = 255, size, stype, istat = -1, count = 0;
	unsigned char *buf, *term = NULL;
	void *status;
	uint64_t deadline, t;
	uint32_t bit;
	getargs(&tp, 13, ",");
	if(argc < 9) error("Argument count");
	pin = GetPinArg(argv[0]);
	if(IsInvalidPin(pin)) error("Invalid pin");
	if(!(ExtCurrentConfig[pin] == EXT_DIG_IN || ExtCurrentConfig[pin] == EXT_NOT_CONFIG)) error("Pin | is not off or an input", pin);
	if(ExtCurrentConfig[pin] == EXT_NOT_CONFIG) ExtCfg(pin, EXT_DIG_IN, CNPUSET);
	baud = getint(argv[2], 110, 230400);
	buf = findvar(argv[4], V_FIND);
	if(!(VREC(VarIndex)->type & T_STR)) StandardError(6);
	size = VREC(VarIndex)->size;                                    // (its LENGTH, 255 unless it said less)
	deadline = (uint64_t)getint(argv[6], 1, 100000) * (SystemCoreClock / 1000);
	status = findvar(argv[8], V_FIND);
	stype = VREC(VarIndex)->type;
	if(!(stype & (T_NBR | T_INT))) StandardError(6);
	if(argc > 9 && *argv[10]) maxchars = getint(argv[10], 1, 255);
	if(maxchars > size) maxchars = size;
	if(argc == 13) term = (unsigned char *)getstring(argv[12]);
	if(!(PinDef[pin].sfr->IDR & PinDef[pin].bitnbr)) error("Framing error");
	bit = SystemCoreClock / baud;
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->LAR = 0xC5ACCE55;                                          // (the M7's DWT is locked until this is written)
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
	buf[0] = 0;
	__disable_irq();
	RxCycLast = DWT->CYCCNT;
	RxCyc64 = 0;
	for(;;) {
		unsigned int c = 0;
		while(PinDef[pin].sfr->IDR & PinDef[pin].bitnbr) if(RxCycles() >= deadline) goto done;   // a start bit
		t = RxCycles() + bit / 2;                                   // its middle
		if(!RxUntil(t, deadline)) goto done;
		if(PinDef[pin].sfr->IDR & PinDef[pin].bitnbr) continue;    // (high again: a glitch)
		for(int i = 0; i < 8; i++) {                                // the 8 bits, LSB first, each at its middle
			t += bit;
			if(!RxUntil(t, deadline)) goto done;
			if(PinDef[pin].sfr->IDR & PinDef[pin].bitnbr) c |= 1 << i;
		}
		t += bit;
		if(!RxUntil(t, deadline)) goto done;
		if(!(PinDef[pin].sfr->IDR & PinDef[pin].bitnbr)) continue; // (the stop bit low: dropped)
		buf[++count] = c;
		buf[0] = count;
		if(count == maxchars) { istat = 2; break; }
		if(term) for(int i = 0; i < term[0]; i++) if(c == term[i + 1]) { istat = 3; goto done; }
	}
done:
	__enable_irq();
	if(stype & T_INT) *(int64_t *)status = istat;
	else *(MMFLOAT *)status = istat;
}

void Bitstream(char *tp){
	int i,num,pin,mode = 0;
	unsigned short *data, now;
	getargs(&tp, 17,",");
	if(argc == 13 || argc == 15 || argc == 17) {                    // two pins
		int mode2 = 0, logic = 0, num2, pin2;
		unsigned short *data2;
		num=getint(argv[2],1,250000);
		if(*argv[6]) mode=getint(argv[6],0,1);
		num2=getint(argv[10],1,250000);
		if(argc >= 15 && *argv[14]) mode2=getint(argv[14],0,1);
		if(argc == 17) logic=getint(argv[16],0,2);
		pin=BitstreamPin(GetPinArg(argv[0]), mode, num, "Open-collector mode requires even number of transitions for pin1");
		pin2=GetPinArg(argv[8]);
		if(pin2 != pin) pin2=BitstreamPin(pin2, mode2, num2, "Open-collector mode requires even number of transitions for pin2");
		else if(mode2 && (num2 & 1)) error("Open-collector mode requires even number of transitions for pin2");
		if(pin2 != pin && logic) error("Logic parameter only valid when both pins are the same");
		data=BitstreamTimes(argv[4], num, 3, "Array 1 too small");
		data2=BitstreamTimes(argv[12], num2, 7, "Array 2 too small");
		Bitstream2(pin, mode, data, num, pin2, mode2, data2, num2, pin2 == pin, logic);
		return;
	}
	if(!(argc == 5 || argc == 7)) error("Argument count");
	num=getint(argv[2],1,250000);
	if(argc == 7 && *argv[6]) mode=getint(argv[6],0,1);
	pin=BitstreamPin(GetPinArg(argv[0]), mode, num, "Open-collector mode requires even number of transitions");
	data=BitstreamTimes(argv[4], num, 3, "Array too small");
	if(mode) {                                                      // (the PicoMite's: one stream through bitstream2)
		Bitstream2(pin, mode, data, num, pin, mode, NULL, 0, 1, 0);
		return;
	}
	__disable_irq();
	MX_TIM17_Init(20);
	__HAL_TIM_SET_AUTORELOAD(&htim17, 0xFFFF);                      // (its 50000 never ended a time above that)
	for(i=0;i<num;i++){
		__HAL_TIM_SET_COUNTER(&htim17,0);
	    if(i==0)__HAL_TIM_ENABLE(&htim17);
			PinDef[pin].sfr->ODR ^= PinDef[pin].bitnbr;
		now=data[i];
		while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
	}
	HAL_TIM_Base_Stop(&htim17);
	__enable_irq();
}

// SYNC n [,U|M|S] sets a period in microseconds, milliseconds or seconds; SYNC waits for the end of the current
// period; SYNC 0 clears it (the PicoMite's)
void cmd_sync(void){
	uint64_t i;
	static uint64_t synctime = 0, endtime = 0;
	getargs(&cmdline, 3, ",");
	if(synctime && argc == 0){
		while(GetuSec() < endtime){
			if(endtime - GetuSec() > 2000) {
				CheckAbort();
				if(ThreadCount) ThreadSleepDeaf(endtime - 2000);        // the other threads run until 2 ms before the time
			}
		}
		endtime += synctime;
	} else {
		if(argc == 0) error("SYNC not initialised");
		i = getint(argv[0], 0, 0x7FFFFFFFFFFFFFFF);
		if(i){
			if(argc == 3){
				if(checkstring(argv[2], "U")) i *= 1;
				else if(checkstring(argv[2], "M")) i *= 1000;
				else if(checkstring(argv[2], "S")) i *= 1000000;
				else error("Syntax");
			}
			synctime = i;
			endtime = GetuSec() + synctime;
		} else synctime = endtime = 0;
	}
}

void cmd_bitbang(void){
	char *tp;
	tp = checkstring(cmdline, "WS2812");
	if(tp) {
		WS2812(tp);
		return;
	}
	tp = checkstring(cmdline, "DHT22");
	if(tp) {
		DHT22(tp);
		return;
	}
	tp = checkstring(cmdline, "BITSTREAM");
	if(tp) {
		Bitstream(tp);
		return;
	}
	error("Unknown BITBANG option");
}
// the same three as commands of their own: HUMID (DHT22), WS2812 and BITSTREAM, as the PicoMite spells them
void cmd_humid(void){ DHT22(cmdline); }
void cmd_ws2812(void){ WS2812(cmdline); }
void cmd_bitstream(void){ Bitstream(cmdline); }
/* Added type W for  support for SK6812 RGBW Leds */
void WS2812(char *q){
        int64_t *dest=NULL;
        uint32_t pin, red , green, blue,white;
        short T0H=0,T0L=0,T1H=0,T1L=0;
        char *p;
        short now;
        int i, j, bit, nbr=0,colours=3;
        int64_t colour1;
    	getargs(&q, 7, ",");
        if(argc!=7)error("Argument count");
    	p=argv[0];
    	if(toupper(*p)=='O'){
    		T1H=13;
    		T1L=11;
    		T0H=6;
    		T0L=15;
    	} else if(toupper(*p)=='B'){
    		T1H=15;
    		T1L=8;
    		T0H=7;
    		T0L=16;
    	} else if(toupper(*p)=='S'){
    		T1H=11;
    		T1L=11;
    		T0H=5;
    		T0L=17;
       	} else if(toupper(*p)=='W'){
       	    colours=4;
            T1H=12;      // 0.6uS
            T1L=12;      // 0.6uS
            T0H=6;       // 0.3uS
            T0L=18;      // 0.9uS
    	} else error("Syntax");

            nbr=getint(argv[4],1,512);
            if(nbr>1){
                // the array whole (a%(k) read nbr values from element k, past the end), with its size checked
                if(parseintegerarray(argv[6], &dest, 4, 1, NULL, false, NULL) < nbr) error("Array size");
            } else {
                // one LED: its colour, with the white byte above the red for type W (RGBW), so up to &HFFFFFFFF; as a
                // 64-bit value, since the loop below reads dest[] as 64-bit (it read past a 32-bit one)
                colour1=getint(argv[6],0,colours==4 ? 0xFFFFFFFFLL : 0xFFFFFFF);   // (what RGB() gives, with its transparency)
                dest = &colour1;
            }

        pin=GetPinArg(argv[2]);
        if(IsInvalidPin(pin)) error("Invalid pin");
    	//if(!(ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT)) error("Pin is not an output");
    	if(!(ExtCurrentConfig[pin] == EXT_NOT_CONFIG || ExtCurrentConfig[pin] == EXT_DIG_OUT))  error("Pin | is in use",pin);
    	ExtCfg(pin, EXT_DIG_OUT, 0);
		PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr<<16;
		//uSec(60);
		p=GetTempMemory((nbr+1)*colours);                              // (colours bytes an LED: nbr+1 was overrun)
		uSec(80);
    	for(i=0;i<nbr;i++){
    		green=(dest[i]>>8) & 0xFF;
    		red=(dest[i]>>16) & 0xFF;
    		blue=dest[i] & 0xFF;
    		if(colours==4)white=(dest[i]>>24) & 0xFF;
			p[0]=0;p[1]=0;p[2]=0;
			if(colours==4){p[3]=0;}
    		for(j=0;j<8;j++){
    			bit=1<<j;
    			if( green &  (1<<(7-j)) )p[0] |= bit;
    			if(red   & (1<<(7-j)))p[1] |= bit;
    			if(blue  & (1<<(7-j)))p[2] |= bit;
                if(colours==4){
    			    if(white  & (1<<(7-j)))p[3] |= bit;
                }
    		}
    		p+=colours;
    	}
    	p-=(nbr*colours);
        __disable_irq();
        MX_TIM17_Init(1);
        HAL_TIM_Base_Start(&htim17);
    	for(i=0;i<nbr*colours;i++){
    		__HAL_TIM_SET_COUNTER(&htim17,0);
    		for(j=0;j<8;j++){
    			if(*p & 1){
    				PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr;now=__HAL_TIM_GET_COUNTER(&htim17)+T1H;while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    				PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr<<16;now=__HAL_TIM_GET_COUNTER(&htim17)+T1L;while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    			} else {
    				PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr;now=__HAL_TIM_GET_COUNTER(&htim17)+T0H;while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    				PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr<<16;now=__HAL_TIM_GET_COUNTER(&htim17)+T0L;while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    			}
    			*p>>=1;
    		}
    		p++;
    	}
        HAL_TIM_Base_Stop(&htim17);
        __enable_irq();
}


/*
void cmd_bitbang(void){
	char *tp;
	tp = checkstring(cmdline, "WS2812");
	if(tp) {
		WS2812(tp);
		return;
	}
	tp = checkstring(cmdline, "DHT22");
	if(tp) {
		DHT22(tp);
		return;
	}
	tp = checkstring(cmdline, "BITSTREAM");
	if(tp) {
		void *ptr1 = NULL;
		int i,num;
		uint32_t pin;
		MMFLOAT *a1float=NULL;
		int64_t *a1int=NULL;
		unsigned short *data, now;
		getargs(&tp, 5,",");
		if(!(argc == 5)) error("Argument count");
		num=getint(argv[2],1,250000);
        pin=GetPinArg(argv[0]);
        if(IsInvalidPin(pin)) error("Invalid pin");
    	if(!(ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT)) error("Pin is not an output");
		ptr1 = findvar(argv[4], V_FIND | V_EMPTY_OK | V_NOFIND_ERR);
		if(VREC(VarIndex)->type & T_NBR) {
			if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
			if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
				error("Argument 2 must be an array");
			}
			if((DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase) < num-1)error("Array too small");
			a1float = (MMFLOAT *)ptr1;
		} else if(VREC(VarIndex)->type & T_INT) {
			if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
			if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
				error("Argument 2 must be an array");
			}
			if((DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase) < num-1)error("Array too small");
			a1int = (int64_t *)ptr1;
		} else error("Argument 2 must be an array");
		data=GetTempMemory(num * sizeof(unsigned short));
		if(a1float!=NULL){
			for(i=0; i< num;i++)data[i]= FloatToUint16(*a1float++);
		} else {
			for(i=0; i< num;i++){
				if(*a1int <0 || *a1int>65535)error("Number range");
				data[i]= *a1int++ ;
			}
		}
        __disable_irq();
        MX_TIM17_Init(20);
    	for(i=0;i<num;i++){
     		__HAL_TIM_SET_COUNTER(&htim17,0);
            if(i==0)__HAL_TIM_ENABLE(&htim17);
       		PinDef[pin].sfr->ODR ^= PinDef[pin].bitnbr;
     		now=data[i];
    		while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    	}
        HAL_TIM_Base_Stop(&htim17);
        __enable_irq();
		return;
	}
}
*/
/*
void WS2812(char *q){
       void *ptr1 = NULL;
        int64_t *dest=NULL;
        uint32_t pin, red , green, blue, colour;
        short T0H=0,T0L=0,T1H=0,T1L=0;
        char *p;
        short now;
        int i, j, bit, nbr=0;
    	getargs(&q, 7, ",");
        if(!(argc == 5 || argc==7))error("Argument count");
    	p=argv[0];
    	if(toupper(*p)=='O'){
    		T1H=13;
    		T1L=11;
    		T0H=6;
    		T0L=15;
    	} else if(toupper(*p)=='B'){
    		T1H=15;
    		T1L=8;
    		T0H=7;
    		T0L=16;
    	} else if(toupper(*p)=='S'){
    		T1H=11;
    		T1L=11;
    		T0H=5;
    		T0L=17;
    	} else error("Syntax");
    	if(argc==7){
            nbr=getint(argv[4],1,64);
            if(nbr>1){
                ptr1 = findvar(argv[6], V_FIND | V_EMPTY_OK);
                if(VREC(VarIndex)->type & T_INT) {
                    if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
                    if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                        error("Argument 1 must be integer array");
                    } else {
                        if((DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase + 1)<nbr)error("Array size");
                    }
                    dest = (long long int *)ptr1;
                } else error("Argument 1 must be integer array");
            } else {
                colour=getint(argv[6],0,0xFFFFFF);
                dest = (long long int *)&colour;
            }
    	} else {
			ptr1 = findvar(argv[4], V_FIND | V_EMPTY_OK);
			if(VREC(VarIndex)->type & T_INT) {
				if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
				if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
					error("Argument 1 must be integer array");
				}
				nbr=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase)+1;
				dest = (long long int *)ptr1;
			} else error("Argument 1 must be integer array");
			}
        pin=GetPinArg(argv[2]);
        if(IsInvalidPin(pin)) error("Invalid pin");
    	if(!(ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT)) error("Pin is not an output");
		PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr<<16;
		p=GetTempMemory((nbr+1)*3);
		uSec(60);
    	for(i=0;i<nbr;i++){
    		green=(dest[i]>>8) & 0xFF;
    		red=(dest[i]>>16) & 0xFF;
    		blue=dest[i] & 0xFF;
			p[0]=0;p[1]=0;p[2]=0;
    		for(j=0;j<8;j++){
    			bit=1<<j;
    			if( green &  (1<<(7-j)) )p[0] |= bit;
    			if(red   & (1<<(7-j)))p[1] |= bit;
    			if(blue  & (1<<(7-j)))p[2] |= bit;
    		}
    		p+=3;
    	}
    	p-=(nbr*3);
        __disable_irq();
        MX_TIM17_Init(1);
        HAL_TIM_Base_Start(&htim17);
    	for(i=0;i<nbr*3;i++){
    		__HAL_TIM_SET_COUNTER(&htim17,0);
    		for(j=0;j<8;j++){
    			if(*p & 1){
    				PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr;now=__HAL_TIM_GET_COUNTER(&htim17)+T1H;while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    				PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr<<16;now=__HAL_TIM_GET_COUNTER(&htim17)+T1L;while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    			} else {
    				PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr;now=__HAL_TIM_GET_COUNTER(&htim17)+T0H;while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    				PinDef[pin].sfr->BSRR = PinDef[pin].bitnbr<<16;now=__HAL_TIM_GET_COUNTER(&htim17)+T0L;while(__HAL_TIM_GET_COUNTER(&htim17)<now){};
    			}
    			*p>>=1;
    		}
    		p++;
    	}
        HAL_TIM_Base_Stop(&htim17);
        __enable_irq();
}
*/
/****************************************************************************************************************************
 The DISTANCE function
*****************************************************************************************************************************/

void fun_distance(void) {
    int trig, echo,techo;

	getargs(&ep, 3, ",");
	if((argc &1) != 1) error("Invalid syntax");
    trig = GetPinArg(argv[0]);
    if(argc == 3)
        echo = GetPinArg(argv[2]);
    else
        echo = trig;                                                // they are the same if it is a 3-pin device
    if(IsInvalidPin(trig) || IsInvalidPin(echo)) error("Invalid pin");
    if(ExtCurrentConfig[trig] >= EXT_COM_RESERVED || ExtCurrentConfig[echo] >= EXT_COM_RESERVED)  error("Pin is in use");
    targ = T_NBR;                                                   // (here, as the time-outs below return a number too)
    ExtCfg(echo, EXT_DIG_IN, CNPUSET);                              // setup the echo input
    PinSetBit(trig, LATCLR);                                        // trigger output must start low
    ExtCfg(trig, EXT_DIG_OUT, 0);                                   // setup the trigger output
    PinSetBit(trig, LATSET); uSec(20); PinSetBit(trig, LATCLR);     // pulse the trigger
    uSec(50);
    ExtCfg(echo, EXT_DIG_IN, CNPUSET);                              // this is in case the sensor is a 3-pin type
    uSec(50);
    PauseTimer = 0;                                                 // this is our timeout
    while(PinRead(echo)) if(PauseTimer > 50) { fret = -2; return; } // wait for the acknowledgement pulse start
    while(!PinRead(echo)) if(PauseTimer > 100) { fret = -2; return;}// then its end
    PauseTimer = 0;
    WriteCoreTimer(0);
    while(PinRead(echo)) {                                          // now wait for the echo pulse
        if(PauseTimer > 38) {                                       // timeout is 38mS
            fret = -1;
            return;
        }
    }
    techo=ReadCoreTimer();
    // we have the echo, convert the time to centimeters
    fret = ((MMFLOAT)techo)/((MMFLOAT)ticks_per_microsecond * 58.0);  // 58 us per cm (11600 assumed 200 ticks a microsecond: at 480 MHz there are 240)
    targ = T_NBR;
}




/****************************************************************************************************************************
 The KEYPAD command
*****************************************************************************************************************************/
/*
static char keypad_pins[8];
MMFLOAT *KeypadVar;
char *KeypadInterrupt = NULL;
void KeypadClose(void);

void cmd_keypad(void) {
    int i, j;

    if(checkstring(cmdline, "CLOSE"))
        KeypadClose();
    else {
        getargs(&cmdline, 19, ",");
        if(argc%2 == 0 || argc < 17) error("Invalid syntax");
        if(KeypadInterrupt != NULL) error("Already open");
        KeypadVar = findvar(argv[0], V_FIND);
        RequireGlobal(KeypadVar);                                   // written on every key (the keypad is not armed yet)
        if(VREC(VarIndex)->type & T_CONST) error("Cannot change a constant");
        if(!(FoundType() & T_NBR)) error("Floating point variable required");
        IntPoll();
        KeypadInterrupt = GetIntAddress(argv[2]);					// get the interrupt location
        for(i = 0; i < 8; i++) {
            if(i == 7 && argc < 19) {
                keypad_pins[i] = 0;
                break;
            }
            j = GetPinArg(argv[(i + 2) * 2]);
            if(IsInvalidPin(j)) error("Invalid pin");
            if(ExtCurrentConfig[j] >= EXT_COM_RESERVED)  error("Pin is in use");
            if(i < 4) {
                ExtCfg(j, EXT_DIG_IN, CNPUSET);
            } else {
                ExtCfg(j, EXT_OC_OUT, 0);
                PinSetBit(j, LATSET);
            }
            ExtCfg(j, EXT_COM_RESERVED, 0);
            keypad_pins[i] = j;
        }
    }
}


void KeypadClose(void) {
    int i;
    if(KeypadInterrupt == NULL) return;
    for(i = 0; i < 8; i++) {
        if(keypad_pins[i]) {
            ExtCfg(keypad_pins[i], EXT_NOT_CONFIG, 0);				// all set to unconfigured
        }
    }
    KeypadInterrupt = NULL;
}


int KeypadCheck(void) {
    static unsigned char count = 0, keydown = false;
    int i, j;
    const char PadLookup[16] = { 1, 2, 3, 20, 4, 5, 6, 21, 7, 8, 9, 22, 10, 0, 11, 23 };

    if(count++ % 64) return false;                                  // only check every 64 loops through the interrupt processor

    for(j = 4; j < 8; j++) {                                        // j controls the pull down pins
        if(keypad_pins[j]) {                                        // we might just have 3 pull down pins
            PinSetBit(keypad_pins[j], LATCLR);                      // pull it low
            for(i = 0; i < 4; i++) {                                // i is the row sense inputs
                if(PinRead(keypad_pins[i]) == 0) {                  // if it is low we have found a keypress
                    if(keydown) goto exitcheck;                     // we have already reported this, so just exit
                    uSec(40 * 1000);                                // wait 40mS and check again
                    if(PinRead(keypad_pins[i]) != 0) goto exitcheck;// must be contact bounce if it is now high
                    *KeypadVar = PadLookup[(i << 2) | (j - 4)];     // lookup the key value and set the variable
                    PinSetBit(keypad_pins[j], LATSET);
                    keydown = true;                                 // record that we know that the key is down
                    return true;                                    // and tell the interrupt processor that we are good to go
                }
            }
            PinSetBit(keypad_pins[j], LATSET);                      // wasn't this pin, clear the pulldown
        }
    }
    keydown = false;                                                // no key down, record the fact
    return false;

exitcheck:
    PinSetBit(keypad_pins[j], LATSET);
    return false;
}
*/





/*******************************************************************************************
********************************************************************************************

Utility routines for the external I/O commands and functions in MMBasic

********************************************************************************************
********************************************************************************************/


void MouseProgramEnd(void);                                         // (USBMouse.c)
void ClearExternalIO(void) {
	int i;

    memset(&PIDchannels, 0, sizeof(s_PIDchan) * (MAXPID + 1));     // a PID channel left running calls into the old program
    PWMClose(0); PWMClose(1);                                       // close any running PWM output
    SerialClose(1); SerialClose(2); SerialClose(3);                             // same for serial ports
    SPIClose();SPI2Close();                                            // and the SPI
    { extern void WebClearIO(void); WebClearIO(); }                 // MQTT, the TCP client and the network's interrupts (Src/net)
    ADCclose();
	dacclose();
	CloseAudio(1);
    ResetDisplay();
    i2c_disable();                                                  // close I2C
    i2c2_disable();                                                  // close I2C
    i2c3_disable();                                                  // close I2C
    MouseProgramEnd();                                              // every mouse's interrupts, MOUSE INTERRUPT ENABLE's, and the
                                                                    // PS/2 mouse's (OPTION MOUSE 0's goes on running): USBMouse.c
    IrClose();
//    KeypadInterrupt = NULL;
    FrameInterrupt=NULL;
    nun1=0; nun2=0; nun3=0;
    classic1=0; classic2=0; classic3=0;
    mouse0=0; mouse1=0; mouse2=0; mouse3=0;
    nun1Interruptc=NULL;
    nun2Interruptc=NULL;
    nun3Interruptc=NULL;
    nun1Interruptz=NULL;
    nun2Interruptz=NULL;
    nun3Interruptz=NULL;
    mouse0Interruptc=NULL;
    mouse1Interruptc=NULL;
    mouse2Interruptc=NULL;
    mouse3Interruptc=NULL;
    mouse0Interruptz=NULL;
    mouse1Interruptz=NULL;
    mouse2Interruptz=NULL;
    mouse3Interruptz=NULL;
    mouse0Interruptu=NULL;
    mouse1Interruptu=NULL;
    mouse2Interruptu=NULL;
    MouseIntAny=NULL; MouseIntAnyFound=0;                          // MOUSE INTERRUPT ENABLE's (USBMouse.c)
    nun1foundz = nun2foundz = nun3foundz = nun1foundc = nun2foundc = nun3foundc = 0;   // and the events they had not
    mouse0foundz = mouse1foundz = mouse2foundz = mouse3foundz = 0;  // taken: none carries into the next program
    mouse0foundc = mouse1foundc = mouse2foundc = mouse3foundc = 0;
    mouse0leftup = mouse1leftup = mouse2leftup = mouse3leftup = 0;
    Framecomplete = 0;
    GamepadInterruptsOff();                                         // GAMEPAD INTERRUPT ENABLE's (USBGamepad.c)
    mouse3Interruptu=NULL;
//    *lcd_pins = 0;                                                  // close the LCD
    ds18b20Timer = -1;                                              // turn off the ds18b20 timer

	for(i = 1; i < NBRPINS + 1; i++) {
		if(CheckPin(i, CP_NOABORT | CP_IGNORE_INUSE | CP_IGNORE_RESERVED)) {    // don't reset invalid or boot reserved pins
			ExtCfg(i, EXT_NOT_CONFIG, 0);							// all set to unconfigured
		}
	}

	for(i = 0; i < NBRINTERRUPTS; i++) {
		inttbl[i].pin = 0;                                          // disable all interrupts
	}
	InterruptReturn = NULL;
	IntReady.any = 0;                                               // no interrupt armed, none signalled
    OnKeyGOSUB = NULL;
    OnKeyOff();                                                     // and ON KEY k (Commands.c)

    for(i = 0; i <= NBRSETTICKS; i++) TickInt[i] = NULL;
    for(i = 0; i < NBRSETTICKS; i++) TickActive[i] = 1;
    FastTickStop();                                                 // (SETTICK FAST's TIM13)
    CANclose();                                                     // (a program run again found it open)


	for(i = 0; i < NBR_PULSE_SLOTS; i++) PulseCnt[i] = 0;           // disable any pending pulse commands
    PulseActive = false;
	GifClose();                                                    // (an animated GIF's: Gif.c)
	autocursor=0;
	if(GuiClickPin) GuiClickPin = GuiClickPinInv = 0;              // GUI CLICK PIN's pin goes with the rest (the PicoMite's)
	GuiClickEmulated = 0;                                           // (a programmed click's MsgBox refusal, the PicoMite's)
}



/****************************************************************************************************************************
Initialise the I/O pins
*****************************************************************************************************************************/
void initExtIO(void) {
	int i;
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOE_CLK_ENABLE();
	__HAL_RCC_GPIOF_CLK_ENABLE();
	__HAL_RCC_GPIOG_CLK_ENABLE();
	__HAL_RCC_GPIOH_CLK_ENABLE();
	__HAL_RCC_GPIOI_CLK_ENABLE();
	for(i = 1; i < NBRPINS + 1; i++) {
        if(CheckPin(i, CP_NOABORT | CP_IGNORE_INUSE | CP_IGNORE_RESERVED | CP_IGNORE_BOOTRES)){
            ExtCfg(i, EXT_NOT_CONFIG, 0);							// all set to unconfigured
        }
	}
	oc1=0;oc2=0;oc3=0;oc4=0;oc5=0; //set all PWM to off
}

int getinttblpos(int tbl[],int pin){
    int i=0;
    while (tbl[i]!=pin){
        i++;
    }
    return i;
}

/****************************************************************************************************************************
Configure an I/O pin
*****************************************************************************************************************************/
void ExtCfg(int pin, int cfg, int option) {
	uint32_t edge = GPIO_MODE_IT_RISING, pull = GPIO_PULLDOWN;      // a counting input's, unless SETPIN CIN says
	int i;

    if(IsInvalidPin(pin)) error("Invalid pin");

    CheckPin(pin, CP_IGNORE_INUSE | CP_IGNORE_RESERVED);

    if(cfg >= EXT_COM_RESERVED) {
        ExtCurrentConfig[pin] = cfg;                                // don't do anything except set the config type
        return;
    }

	// make sure that interrupts are disabled in case we are changing from an interrupt input
    if(pin == INT1PIN) HAL_NVIC_DisableIRQ(EXTI1_IRQn);
    if(pin == INT2PIN) HAL_NVIC_DisableIRQ(EXTI2_IRQn);
    if(pin == INT3PIN) HAL_NVIC_DisableIRQ(EXTI3_IRQn);
    if(pin == INT4PIN) HAL_NVIC_DisableIRQ(EXTI4_IRQn);
    if(pin == IRPIN) HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);

    // make sure any pullups/pulldowns are removed in case we are changing from a digital input
    PinSetBit(pin, CNPUCLR);  PinSetBit(pin, CNPDCLR);

	for(i = 0; i < NBRINTERRUPTS; i++)
        if(inttbl[i].pin == pin)
            inttbl[i].pin = 0;                                           // start off by disable a software interrupt (if set) on this pin

	switch(cfg) {
		case EXT_NOT_CONFIG:
								GPIO_InitDef.Pull = GPIO_NOPULL; //set as input with no pullup or down
								GPIO_InitDef.Pin = PinDef[pin].bitnbr;
								GPIO_InitDef.Mode = GPIO_MODE_ANALOG;
								GPIO_InitDef.Speed = GPIO_SPEED_FREQ_LOW;
								HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
								break;


		case EXT_ANA_IN:        if(!(PinDef[pin].mode & ANALOG_IN)) error("Invalid configuration");
								ADCbits[pin]=option & 0xFF;
								ADCraw[pin]=(option & ADC_RAW) != 0;    // (SETPIN ARAW)
								break;

		case EXT_PER_IN:		// same as counting, so fall through unless high speed
								if(pin == COUNT5) error("Invalid configuration");
   		case EXT_FREQ_IN:		// same as counting, so fall through
		case EXT_CNT_IN:		if(pin == INT3PIN && mouse0) error("H/W Interrupt in use for mouse");
								if(cfg == EXT_CNT_IN && option) {                           // SETPIN pin, CIN, 1-5 (the PicoMite's)
									edge = option == 2 ? GPIO_MODE_IT_FALLING : option >= 3 ? GPIO_MODE_IT_RISING | GPIO_MODE_IT_FALLING : GPIO_MODE_IT_RISING;
									pull = option == 2 || option == 5 ? GPIO_PULLUP : option == 3 ? GPIO_NOPULL : GPIO_PULLDOWN;
								}
        						if(pin == INT1PIN) {
									GPIO_InitDef.Pull = pull;                         // (SETPIN CIN's option: pull-down unless it says)
									GPIO_InitDef.Pin = COUNT1_Pin;
									GPIO_InitDef.Mode = edge;
									GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
									HAL_NVIC_SetPriority(EXTI1_IRQn, IRQ_PRI(2), 0);
									HAL_NVIC_EnableIRQ(EXTI1_IRQn);
									HAL_GPIO_Init(COUNT1_GPIO_Port, &GPIO_InitDef);
									INT1Count = INT1Value = 0;
                                    INT1Timer = INT1InitTimer = option;  // only used for frequency and period measurement
									break;
								}
								if(pin == INT2PIN) {
									GPIO_InitDef.Pull = pull;                         // (SETPIN CIN's option: pull-down unless it says)
									GPIO_InitDef.Pin = COUNT2_Pin;
									GPIO_InitDef.Mode = edge;
									GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
									HAL_NVIC_SetPriority(EXTI2_IRQn, IRQ_PRI(2), 0);
									HAL_NVIC_EnableIRQ(EXTI2_IRQn);
									HAL_GPIO_Init(COUNT2_GPIO_Port, &GPIO_InitDef);
									INT2Count = INT2Value = 0;
                                    INT2Timer = INT2InitTimer = option;  // only used for frequency and period measurement
									break;
								}
								if(pin == INT3PIN) {
									GPIO_InitDef.Pull = pull;                         // (SETPIN CIN's option: pull-down unless it says)
									GPIO_InitDef.Pin = COUNT3_Pin;
									GPIO_InitDef.Mode = edge;
									GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
									HAL_NVIC_SetPriority(EXTI3_IRQn, IRQ_PRI(2), 0);
									HAL_NVIC_EnableIRQ(EXTI3_IRQn);
									HAL_GPIO_Init(COUNT3_GPIO_Port, &GPIO_InitDef);
									INT3Count = INT3Value = 0;
                                    INT3Timer = INT3InitTimer = option;  // only used for frequency and period measurement
									break;
								}
								if(pin == INT4PIN) {
									GPIO_InitDef.Pull = pull;                         // (SETPIN CIN's option: pull-down unless it says)
									GPIO_InitDef.Pin = COUNT4_Pin;
									GPIO_InitDef.Mode = edge;
									GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
									HAL_NVIC_SetPriority(EXTI4_IRQn, IRQ_PRI(2), 0);
									HAL_NVIC_EnableIRQ(EXTI4_IRQn);
									HAL_GPIO_Init(COUNT4_GPIO_Port, &GPIO_InitDef);
									INT4Count = INT4Value = 0;
                                    INT4Timer = INT4InitTimer = option;  // only used for frequency and period measurement
									break;
								}
								if(pin == COUNT5) {
									HAL_TIM_Base_DeInit(&htim2);
									MX_TIM2_Init1();
									Count5High=0 ;
									WriteCount5(0);
									lastCount5High=0;
									HAL_TIM_Base_Start_IT(&htim2);
									INT5Count = INT5Value = 0;
                                    if(option && cfg==EXT_CNT_IN){
                                    	CountInterrupt=(char *)option;
                                    	IntSignal();
                                    } else {
                                    	INT5Timer = INT5InitTimer = option;  // only used for frequency and period measurement
                                    }
									break;
								}
				                error("Invalid configuration");		// not an interrupt enabled pin
								return;

		case EXT_INT_LO:											// same as digital input, so fall through
		case EXT_INT_HI:											// same as digital input, so fall through
		case EXT_INT_BOTH:											// same as digital input, so fall through
		case EXT_DIG_IN:		if(!(PinDef[pin].mode & DIGITAL_IN)) error("Invalid configuration");
									GPIO_InitDef.Pin = PinDef[pin].bitnbr;
									GPIO_InitDef.Pull = GPIO_NOPULL; //set as input with no pullup or down
									if(option==CNPUSET)GPIO_InitDef.Pull = GPIO_PULLUP;
									if(option==CNPDSET)GPIO_InitDef.Pull = GPIO_PULLDOWN;
									GPIO_InitDef.Mode = GPIO_MODE_INPUT;
									GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
									HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
									break;

		case EXT_DIG_OUT:		if(!(PinDef[pin].mode & DIGITAL_OUT)) error("Invalid configuration");
									GPIO_InitDef.Pull = GPIO_NOPULL; //set as input with no pullup or down
									GPIO_InitDef.Pin = PinDef[pin].bitnbr;
									GPIO_InitDef.Mode = GPIO_MODE_OUTPUT_PP;
									GPIO_InitDef.Speed = GPIO_SPEED_FREQ_HIGH;
									HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
								break;

		case EXT_OC_OUT:		if(!(PinDef[pin].mode & DIGITAL_OUT)) error("Invalid configuration");
									GPIO_InitDef.Pull = GPIO_NOPULL; //set as input with no pullup or down
									GPIO_InitDef.Pin = PinDef[pin].bitnbr;
									GPIO_InitDef.Mode = GPIO_MODE_OUTPUT_OD;
									GPIO_InitDef.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
									HAL_GPIO_Init(PinDef[pin].sfr, &GPIO_InitDef);
								break;

		default:				error("Invalid configuration");
		                        return;
	}
	ExtCurrentConfig[pin] = cfg;
	if(cfg == EXT_NOT_CONFIG) ExtSet(pin, 0);						// set the default output to low

}



/****************************************************************************************************************************
Set the output of a digital I/O pin or set the current count for an interrupt pin
*****************************************************************************************************************************/
void ExtSet(int pin, long long int val){

    if(ExtCurrentConfig[pin] == EXT_NOT_CONFIG || ExtCurrentConfig[pin] == EXT_DIG_OUT || ExtCurrentConfig[pin] == EXT_OC_OUT) {
		PinDef[pin].sfr->BSRR = (PinDef[pin].bitnbr)<<(val ? 0:16);return;
    }
    else if(ExtCurrentConfig[pin] == EXT_CNT_IN){ //allow the user to zero the count
        if(pin == INT1PIN) INT1Count=val;
        if(pin == INT2PIN) INT2Count=val;
        if(pin == INT3PIN) INT3Count=val;
        if(pin == INT4PIN) INT4Count=val;
        if(pin == COUNT5) {Count5High=val>>32 ; WriteCount5(val & 0xFFFFFFFF); if(CountInterrupt != NULL) IntSignal();}

    }
    else
        error("Pin is not an output");
}



/****************************************************************************************************************************
Get the value of an I/O pin and returns it
For digital returns 0 if low or 1 if high
For analog returns the reading as a 10 bit number with 0b1111111111 = 3.3V
*****************************************************************************************************************************/
int64_t ExtInp(int pin){
	// read from a digital input
	if(ExtCurrentConfig[pin] == EXT_DIG_IN || ExtCurrentConfig[pin] == EXT_INT_HI || ExtCurrentConfig[pin] == EXT_INT_LO || ExtCurrentConfig[pin] == EXT_INT_BOTH || ExtCurrentConfig[pin] == EXT_OC_OUT || ExtCurrentConfig[pin] == EXT_DIG_OUT) {
        return  PinRead(pin);
	}

	// read from a frequency/period input
	if(ExtCurrentConfig[pin] == EXT_FREQ_IN || ExtCurrentConfig[pin] == EXT_PER_IN) {
		// select input channel
        if(pin == INT1PIN) return INT1Value;
        if(pin == INT2PIN) return INT2Value;
        if(pin == INT3PIN) return INT3Value;
        if(pin == INT4PIN) return INT4Value;
        if(pin == COUNT5) return INT5Value;
	}

	// read from a counter input
	if(ExtCurrentConfig[pin] == EXT_CNT_IN) {
		// select input channel
        if(pin == INT1PIN) return INT1Count;
        if(pin == INT2PIN) return INT2Count;
        if(pin == INT3PIN) return INT3Count;
        if(pin == INT4PIN) return INT4Count;
        if(pin == COUNT5) return Count5High<<32 | ReadCount5();
	}
	return 0;
}



/****************************************************************************************************************************
New, more portable, method of manipulating an I/O pin
*****************************************************************************************************************************/













void *IrDev, *IrCmd;
volatile char IrVarType;
volatile char IrState, IrGotMsg;
int IrBits, IrCount;
volatile unsigned int LastIrMs;                                     // when the last whole NEC message came, or a repeat was taken (the
                                                                    // tick, Timers.c: one with its end spoilt counts as lost)
char *IrInterrupt;



/****************************************************************************************************************************
Interrupt service routines for the counting functions (eg, frequency, period)
*****************************************************************************************************************************/


// perform the counting functions for INT0
// this interrupt is also used by the IR command and also to wake us from sleep


// perform the counting functions for INT1
void TM_EXTI_Handler_1(void) {
	if(ExtCurrentConfig[INT1PIN] == EXT_PER_IN) {
        if(--INT1Timer <= 0) {
            INT1Value = INT1Count;
            INT1Timer = INT1InitTimer;
            INT1Count = 0;
        }
	}
    else {
        if(CFuncInt1)
            CallCFuncInt1();                                        // Hardware interrupt 2 for a CFunction (see CFunction.c)
        else
            INT1Count++;
    }

}



// perform the counting functions for INT2
void TM_EXTI_Handler_2(void) {
    if(ExtCurrentConfig[INT2PIN] == EXT_PER_IN) {
        if(--INT2Timer <= 0) {
            INT2Value = INT2Count;
            INT2Timer = INT2InitTimer;
            INT2Count = 0;
        }
    }
    else {
        if(CFuncInt2)
            CallCFuncInt2();                                        // Hardware interrupt 2 for a CFunction (see CFunction.c)
        else
            INT2Count++;
    }
}




// perform the counting functions for INT3
void TM_EXTI_Handler_3(void) {
	if(mouse0)MNInterrupt();
		else {
		if(ExtCurrentConfig[INT3PIN] == EXT_PER_IN) {
			if(--INT3Timer <= 0) {
				INT3Value = INT3Count;
				INT3Timer = INT3InitTimer;
				INT3Count = 0;
			}
		}
		else if(CFuncInt3)
			CallCFuncInt3();                                        // a CSUB's interrupt routine (see CFunctions.c)
		else
			INT3Count++;
		}
}




// perform the counting functions for INT4
void TM_EXTI_Handler_4(void) {
	if(ExtCurrentConfig[INT4PIN] == EXT_PER_IN) {
        if(--INT4Timer <= 0) {
            INT4Value = INT4Count;
            INT4Timer = INT4InitTimer;
            INT4Count = 0;
        }
	}
	else if(CFuncInt4)
		CallCFuncInt4();                                            // a CSUB's interrupt routine (see CFunctions.c)
	else
		INT4Count++;
}

void TM_EXTI_Handler_5(void){
    int ElapsedMicroSec;
    static unsigned int LastIrBits;                                 // NEC: the last whole message
        ElapsedMicroSec = readusclock();
        switch(IrState) {
            case IR_WAIT_START:
                writeusclock(0);                                           // reset the timer
                IrState = IR_WAIT_START_END;                        // wait for the end of the start bit
                break;
            case IR_WAIT_START_END:
                if(ElapsedMicroSec > 2000 && ElapsedMicroSec < 2800)
                    IrState = SONY_WAIT_BIT_START;                  // probably a Sony remote, now wait for the first data bit
                else if(ElapsedMicroSec > 7000 && ElapsedMicroSec < 11500)
                    IrState = NEC_WAIT_FIRST_BIT_START;             // probably an NEC remote, now wait for the first data bit
                else {
                    IrReset();                                      // the start bit was not valid
                    break;
                }
                IrCount = 0;                                        // count the bits in the message
                IrBits = 0;                                         // reset the bit accumulator
                writeusclock(0);                                           // reset the timer
                break;
            case SONY_WAIT_BIT_START:
                if(ElapsedMicroSec < 300 || ElapsedMicroSec > 900) { IrReset(); break; }
                writeusclock(0);                                           // reset the timer
                IrState = SONY_WAIT_BIT_END;                         // wait for the end of this data bit
                break;
            case SONY_WAIT_BIT_END:
                if(ElapsedMicroSec < 300 || ElapsedMicroSec > 1500 || IrCount > 20) { IrReset(); break; }
                IrBits |= (ElapsedMicroSec > 900) << IrCount;       // get the data bit
                IrCount++;                                          // and increment our count
                writeusclock(0);                                           // reset the timer
                IrState = SONY_WAIT_BIT_START;                       // go back and wait for the next data bit
                break;
            case NEC_WAIT_FIRST_BIT_START:
            	if(ElapsedMicroSec > 1300 && ElapsedMicroSec < 3000) {      // (2250 is sent, and a stretched mark shortens it)
                    // not if the message that it repeats was not read: a remote repeats every 108 ms, so what is older is another
                    // button's, or from before IR was opened
                    if(!LastIrBits || (unsigned int)mSecTimer - LastIrMs > 150) { IrReset(); break; }
                    IrBits = LastIrBits;                            // key is held down so just repeat the last code
                    IrCount = 32;                                   // and signal that we are finished
                    writeusclock(0);                                // (or the next edge was refused and the repeat lost with it,
                    IrState = NEC_WAIT_BIT_END;                     // unless the timer interrupt came before that edge)
                    break;
                }
                else if(ElapsedMicroSec >= 3000 && ElapsedMicroSec < 5800) {     // (4500 is sent)
                    LastIrBits = 0;                                 // a new message: nothing to repeat until all of it is read
                    IrState = NEC_WAIT_BIT_END;                     // wait for the end of this data bit
                } else {
                    IrReset();                                      // the start bit was not valid
                    break;
                }
                writeusclock(0);                                           // reset the timer
                break;
            case NEC_WAIT_BIT_START:
                // the time is from the start of the mark before to the start of this one, 1125 for a 0 and 2250 for a 1 however
                // much the receiver stretches the marks (1029 for 560 seen, close to the remote); what is neither is refused
                if(ElapsedMicroSec < 850 || ElapsedMicroSec > 2800 || (ElapsedMicroSec > 1480 && ElapsedMicroSec < 1750)) { IrReset(); break; }
                IrBits |= (ElapsedMicroSec > 1680) << (31 - IrCount);// get the data bit
                IrCount++;                                          // and increment our count
                if(IrCount == 32) {                                 // (only a whole one: half of a spoilt one was repeated)
                    LastIrBits = IrBits;
                    LastIrMs = mSecTimer;
                }
                writeusclock(0);                                           // reset the timer
                IrState = NEC_WAIT_BIT_END;                         // wait for the end of this data bit
                break;
            case NEC_WAIT_BIT_END:
                if(IrCount == 32) break;                            // (the mark that ends the message: its length says nothing)
                if(ElapsedMicroSec < 300 || ElapsedMicroSec > 1500) { IrReset(); break; }   // (560 is sent; 300 keeps short noise out)
                IrState = NEC_WAIT_BIT_START;                       // wait for the next bit: the timer runs on from this mark's start
                break;
        }
    }

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == GPIO_PIN_1)
  {
	  TM_EXTI_Handler_1();
  }
  if (GPIO_Pin == GPIO_PIN_2)
  {
	  TM_EXTI_Handler_2();
  }
  if (GPIO_Pin == GPIO_PIN_3)
  {
	  TM_EXTI_Handler_3();
  }
  if (GPIO_Pin == GPIO_PIN_4)
  {
	  TM_EXTI_Handler_4();
  }
  if (GPIO_Pin == GPIO_PIN_12)
  {
	  TM_EXTI_Handler_5();
  }
}
int IsInvalidPin(int pin) {
    if(pin < 1 || pin > NBRPINS) return true;
    if(PinDef[pin].mode & PUNUSED) return true;
    return false;
}

/* The PicoMite's GP names (Peter's map, 23 Oct 2026; in every mode since 25 Oct, not only under OPTION PICOMITE). Each
   PicoMite GPIO is the pin here that has its function, where
   one does, so that a PicoMite program's wiring carries over: COM1 on GP0 and GP1, PWM 1A, 1B, 2A and 2B on GP2-5, the
   counting inputs on GP6-9 (the PicoMite's INT1-4 pins), SPI2 on GP10-12, the fast counting pin on GP13, I2C2 on GP14
   and GP15, I2C on GP16 and GP17, SPI on GP18-20, the analog inputs on GP26-28, and COM2 on GP36 and GP37 (the
   RP2350B's UART1 pins: the connector has two pins more than a Pico has GPs). 0: no pin here.
   GP40-46 are the RP2350B's analogue inputs (the Pico Computer 3's ADC pins, and an RP2350B PicoMite's): every I/O pin
   of the connector has a GP number already, so they are second names for its analogue pins, the ones a program using
   them is least likely to want as well (Peter, 17 Nov 2026, docs/MicroPython_Book_Gaps.md): GP40-42 the pins of
   GP26-28 (the RP2040's ADC0-2, so ADC channel n is GP40+n on both), GP43-46 those of GP6-9. A pin's own name (its
   lowest GP) is the one PinGP gives. */
static const unsigned char GPPin[48] = {
     8, 10, 12, 22, 36, 31,  7, 13, 15, 24,                        // GP0-9
    40, 38, 35, 18, 27, 28,  3,  5, 23, 19,                        // GP10-19
    21, 33, 32,  0,  0,  0, 26, 29, 37,  0,                        // GP20-29
     0,  0,  0,  0,  0,  0, 16, 11,  0,  0,                        // GP30-39
    26, 29, 37,  7, 13, 15, 24,  0};                               // GP40-47 (GP40-46: second names, above)
#define NBRGP (int)sizeof(GPPin)

// the GP number of a PicoMite pin name, GPn (any case), at 's', -1 if it is not one; 'end': what may follow it
static int GPName(char *s, const char *end) {
    int n, i = 3;
    if(toupper((unsigned char)s[0]) != 'G' || toupper((unsigned char)s[1]) != 'P' || !isdigit((unsigned char)s[2])) return -1;
    n = s[2] - '0';
    if(isdigit((unsigned char)s[3])) n = n * 10 + s[i++] - '0';
    while(s[i] == ' ') i++;
    if(s[i] && !strchr(end, s[i])) return -1;                       // (GP1A, GP1$ and GP1 + 1 are not pin names)
    return n;
}

// the same for an MMBasic string, which is the whole name
static int GPString(char *ms) {
    char b[5];
    int len = *(unsigned char *)ms;
    if(len < 3 || len > 4) return -1;
    memcpy(b, ms + 1, len);
    b[len] = 0;
    return GPName(b, "");
}

// a GP's pin, 0 if it has none (GPPinOf without the error, for a loadable program's services: Loader.c)
int GPPinNone(int gp) {
    return (gp < 0 || gp >= NBRGP) ? 0 : GPPin[gp];
}

// a GP's pin; an error for a GP that has none
int GPPinOf(int gp) {
    if(gp < 0 || gp >= NBRGP) error("Invalid GPIO");
    if(GPPin[gp] == 0) error("GP% is not available on the Colour Maximite 2", gp);
    return GPPin[gp];
}

/* The PicoMite's GPIOs as one 64-bit word, bit n GPn, with the pico SDK's names (gpio_set_mask64 ...), so that code
   written for its single GPIO register runs here: PORT and PORT() below, and the stepper's pulses and limit switches.
   Each GP is the pin GPPin[] gives it, whatever OPTION PICOMITE is; a GP with no pin is left out. The pins of one
   GPIO port change in one BSRR write and are read in one IDR read, so they change and are read together; the ports
   follow each other a few cycles apart (on the PicoMite all the pins are in one register). Nothing is checked: the
   callers check that the pins are set up (PORT: outputs, PORT(): inputs or outputs), as the PicoMite's do. BSRR
   writes are atomic, so an interrupt that changes other pins of the same port is safe. (Peter, 25 Oct 2026.) */
#define GPPORTS 11                                                  // GPIOA to GPIOK at most
static GPIO_TypeDef *GPPortReg[GPPORTS];                            // the ports that have GPs
static uint8_t GPPortN[GPPORTS], GPPortGP[GPPORTS][24];             // and each one's GPs (second names too: GP40-46)
static uint8_t GPPortOf[NBRGP];                                     // a GP's port (an index into GPPortReg)
static uint16_t GPBit[NBRGP];                                       // and its bit there (PinDef's bitnbr), 0: no pin
static int8_t PinGPOf[NBRPINS + 1];                                 // a pin's GP, -1: none
static int GPPorts;                                                 // 0 until GPMaskInit

static void GPMaskInit(void) {
    int gp, i;
    for(i = 0; i <= NBRPINS; i++) PinGPOf[i] = -1;
    for(gp = 0; gp < NBRGP; gp++) {
        int pin = GPPin[gp];
        if(pin == 0) continue;
        for(i = 0; i < GPPorts && GPPortReg[i] != PinDef[pin].sfr; i++);
        if(i == GPPorts) GPPortReg[GPPorts++] = PinDef[pin].sfr;
        GPPortOf[gp] = i;
        GPBit[gp] = PinDef[pin].bitnbr;
        GPPortGP[i][GPPortN[i]++] = gp;
        if(PinGPOf[pin] < 0) PinGPOf[pin] = gp;                     // (its own name, not a second one: GP26, not GP40)
    }
}

// a pin's GP number, -1 if it has none (every I/O pin of the connector has one)
int PinGP(int pin) {
    if(!GPPorts) GPMaskInit();
    return (pin < 0 || pin > NBRPINS) ? -1 : PinGPOf[pin];
}

// the GPs in mask set to value's bits: a port's in one BSRR write
void gpio_put_masked64(uint64_t mask, uint64_t value) {
    uint32_t bsrr[GPPORTS] = {0};
    int i;
    if(!GPPorts) GPMaskInit();
    while(mask) {
        int gp = __builtin_ctzll(mask);
        mask &= mask - 1;
        if(gp >= NBRGP || !GPBit[gp]) continue;
        bsrr[GPPortOf[gp]] |= ((value >> gp) & 1) ? GPBit[gp] : (uint32_t)GPBit[gp] << 16;
    }
    for(i = 0; i < GPPorts; i++)
        if(bsrr[i]) GPPortReg[i]->BSRR = bsrr[i];
}

// one GP set to value (the pico SDK's gpio_put): its pin's BSRR
void gpio_put(uint32_t gp, int value) {
    if(!GPPorts) GPMaskInit();
    if(gp >= NBRGP || !GPBit[gp]) return;
    GPPortReg[GPPortOf[gp]]->BSRR = value ? GPBit[gp] : (uint32_t)GPBit[gp] << 16;
}

// one GP made an output or an input with no pull (the pico SDK's gpio_set_dir); ExtCfg sets a pin up for MMBasic
void gpio_set_dir(uint32_t gp, int out) {
    GPIO_InitTypeDef g = {0};
    if(gp >= NBRGP || !GPPin[gp]) return;
    g.Pin = PinDef[GPPin[gp]].bitnbr;
    g.Mode = out ? GPIO_MODE_OUTPUT_PP : GPIO_MODE_INPUT;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(PinDef[GPPin[gp]].sfr, &g);
}

void gpio_set_mask64(uint64_t mask) {
    gpio_put_masked64(mask, mask);
}

void gpio_clr_mask64(uint64_t mask) {
    gpio_put_masked64(mask, 0);
}

void gpio_xor_mask64(uint64_t mask) {
    gpio_put_masked64(mask, ~gpio_get_out_level_all64());
}

// the GPs' levels from the ports' IDR (or ODR: the output latches), a port in one read; 0 for a GP with no pin
static uint64_t GPGather(int odr) {
    uint64_t r = 0;
    int i, k;
    if(!GPPorts) GPMaskInit();
    for(i = 0; i < GPPorts; i++) {
        uint32_t v = odr ? GPPortReg[i]->ODR : GPPortReg[i]->IDR;
        for(k = 0; k < GPPortN[i]; k++) {
            int gp = GPPortGP[i][k];
            if(v & GPBit[gp]) r |= (uint64_t)1 << gp;
        }
    }
    return r;
}

uint64_t gpio_get_all64(void) {
    return GPGather(0);
}

uint64_t gpio_get_out_level_all64(void) {
    return GPGather(1);
}

/* A pin argument: a pin number, or a PicoMite GP name, unquoted as the PicoMite takes it or as a string. Returns the GP
   number (-1 for a number) and puts the pin in *pin: a GP name's is GPPin[]'s (0: none). */
int PinArgGP(char *p, int *pin) {
    MMFLOAT f;
    long long int i64;
    char *s;
    int gp, t = T_NOTYPE;
    skipspace(p);
    if((gp = GPName(p, ",)")) < 0) {
        evaluate(p, &f, &i64, &s, &t, false);
        if(!(t & T_STR)) {
            *pin = (t & T_INT) ? i64 : FloatToInt64(f);
            return -1;
        }
        if((gp = GPString(s)) < 0) error("Invalid pin string");
    }
    if(gp >= NBRGP) error("Invalid GPIO");
    *pin = GPPin[gp];
    return gp;
}

// a pin argument (PinArgGP) as its pin; a GP name with no pin here is an error
int GetPinArg(char *p) {
    int pin, gp = PinArgGP(p, &pin);
    if(gp >= 0) pin = GPPinOf(gp);
    return pin;
}

// and checked as getint(p, 1, NBRPINS) checks a number
int GetPinArgN(char *p) {
    int pin = GetPinArg(p);
    if(pin < 1 || pin > NBRPINS) error("% is invalid (valid is % to %)", pin, 1, NBRPINS);
    return pin;
}

/* PIN('s argument, which may be a string of its own (DAC1 and so on): evaluated, its type returned, as evaluate gives
   them, except that a GP name, unquoted or as a string, is its pin (T_INT) */
int PinFnArg(char *p, MMFLOAT *f, long long int *i64, char **s) {
    int t = T_NOTYPE, gp;
    skipspace(p);
    gp = GPName(p, ",)");
    if(gp < 0) {
        evaluate(p, f, i64, s, &t, false);
        if(!(t & T_STR) || (gp = GPString(*s)) < 0) return t;
    }
    *i64 = GPPinOf(gp);
    return T_INT;
}

// the GP that a pin argument names: a GP name's, or the GP whose pin a number is (-1: none)
static int GPArg(char *p) {
    int pin, gp = PinArgGP(p, &pin);
    if(gp >= 0 || pin <= 0) return gp;
    for(gp = 0; gp < NBRGP; gp++) if(GPPin[gp] == pin) return gp;
    return -1;
}

/* What a GP is in a PicoMite port (the RP2350's GPIO functions, as its PinDef gives them), -1 if it is not one of
   the port's pins: COM1 and COM2 (UART0, UART1) TX 0, RX 1; I2C and I2C2 (I2C0, I2C1) SDA 0, SCL 1; SPI and SPI2
   (SPI0, SPI1) RX 0, SCK 2, TX 3 */
static int GPRole(int gp, int port) {
    switch(port) {
        case 0: case 1: if(gp % 4 > 1 || ((gp / 4) % 4 == 1 || (gp / 4) % 4 == 2) != port) return -1;
                        return gp % 4;
        case 2: case 3: return (gp / 2) % 2 == port - 2 ? gp % 2 : -1;
        default:        return (gp / 8) % 2 == port - 4 && gp % 4 != 1 ? gp % 4 : -1;
    }
}

/* OPTION PICOMITE's SETPINs that a CMM2 has no use for (Peter, 23 Oct 2026). With the pins of a COM, I2C or SPI port
   (SETPIN GP0, GP1, COM1 or SETPIN GP20, GP19, GP18, SPI, in any order) SETPIN checks them as the PicoMite does, by
   their functions there, and does nothing more: the port is the CMM2's own, on its own pins, when it is opened. SETPIN
   pin, PWM (or PWM1A and so on) is checked to be one of PWM 1A, 1B, 2A and 2B, which are GP2-5 on both, and the PWM
   command sets the pin up. SETPIN pin, IR is the CMM2's IR receiver. FFIN, the RP2350's fast frequency input, is on
   GP1, which is COM1's here, and the fast counting pin's FIN (GP13) is the same. 1: it was one of these. */
static int PicoSetpin(int argc, char **argv) {
    static const char *const ports[] = {"COM1", "COM2", "I2C", "I2C2", "SPI", "SPI2"};
    static const char *const pwms[] = {"PWM1A", "PWM1B", "PWM2A", "PWM2B"};
    static const unsigned char pwmpin[] = {12, 22, 36, 31};
    char *s = argv[2];
    int port, n = 0, i, j, role[3];
    if(argc == 3 && checkstring(argv[2], "IR")) {
        GetPinArg(argv[0]);
        return 1;
    }
    skipspace(s);
    if(argc == 3 && (checkstring(s, "PWM") || (strncasecmp(s, "PWM", 3) == 0 && isdigit((unsigned char)s[3])))) {
        j = GetPinArg(argv[0]);
        for(i = 0; i < 4 && pwmpin[i] != j; i++);
        if(i == 4 || (isdigit((unsigned char)s[3]) && !checkstring(s, (char *)pwms[i]))) error("Invalid configuration");
        return 1;
    }
    if(checkstring(argv[2], "FFIN")) error("Not available: use SETPIN GP13, FIN");
    for(port = 0; port < 6; port++) {
        n = port < 4 ? 2 : 3;
        if(argc == n * 2 + 1 && checkstring(argv[n * 2], (char *)ports[port])) break;
    }
    if(port == 6) return 0;
    for(i = 0; i < n; i++) {
        j = GPArg(argv[i * 2]);
        if(j < 0 || (role[i] = GPRole(j, port)) < 0) error("Invalid configuration");
        for(j = 0; j < i; j++) if(role[j] == role[i]) error("Invalid configuration");
    }
    return 1;
}

int MIPS16 CheckPin(int pin, int action) {


    if(pin < 1 || pin > NBRPINS || (PinDef[pin].mode & PUNUSED)) {
        if(!(action & CP_NOABORT)) error("Pin % is invalid", pin);
        return false;
    }

    if(!(action & CP_IGNORE_INUSE) && ExtCurrentConfig[pin] > EXT_NOT_CONFIG && ExtCurrentConfig[pin] < EXT_COM_RESERVED) {
        if(!(action & CP_NOABORT)) error("Pin % is in use", pin);
        return false;
    }

    if(!(action & CP_IGNORE_BOOTRES) && ExtCurrentConfig[pin] == EXT_BOOT_RESERVED) {
        if(!(action & CP_NOABORT)) {
            error("Pin % is reserved on startup", pin);
            MM_Delay(1000);
        }
        return false;
    }

    if(!(action & CP_IGNORE_RESERVED) && ExtCurrentConfig[pin] >= EXT_COM_RESERVED) {
        if(!(action & CP_NOABORT)) error("Pin % is in use", pin);
        return false;
    }

    return true;
}
