/***************************************************************************

CMM2 MMBasic
PWM.c

Handles the PWM and SERVO commands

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
#include "main.h"
//TM_PWM_TIM_t TIM4_Data, TIM3_Data;

static unsigned int f1=0xFFFFFFFF, f2=0xFFFFFFFF;                                         // a place to save the last used frequency
char oc1, oc2, oc3, oc4, oc5;
//char s[20];
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim8;
static int dcy[2][3];
static int invertchannel[2][3]={0};

// flags which are true is the OCx module is opened

/* The PWM and SERVO commands use the same function. An empty duty or pulse width leaves that output as it is (the
   PicoMite's PWM 1, f, , dutyB drives only B), and OFF stops a channel as STOP does. With OPTION PICOMITE they take the
   PicoMite's arguments (Peter, 23 Oct 2026): PWM channel, freq, [dutyA] [, dutyB] [, phase] [, defer], where phase is
   the CMM2's centre (both count up and down, at twice the frequency) and defer, a start left to PWM SYNC, is not
   available; SERVO channel, [positionA] [, positionB], a position of -20 to 120 being a pulse of 0.8 to 2.2 ms (1 ms
   at 0, 2 ms at 100) at 50Hz. Output C is the CMM2's alone. */
void cmd_pwm(void) {
	GPIO_InitTypeDef GPIO_InitStruct = {0};                         // (all zero: TIM8, PWM 2, is an advanced timer, and the HAL
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};                // ORs the fields left unset, OCNPolarity, OCIdleState,
    TIM_MasterConfigTypeDef sMasterConfig = {0};                    // OCNIdleState and MasterOutputTrigger2, into its CCER and
    TIM_OC_InitTypeDef sConfigOC = {0};                             // CR2: from the stack they enabled outputs and inverted 2A)
	int i, j, channel, f, centre=0, outputs = 3, pico = (PicoFlavour() != PICO_NONE);
    unsigned int fk;
	MMFLOAT  a, duty;
	int prescale=0, counts;

	getcsvaluesbut(&cmdline, 11, ARG_WORD(1));                      // (a FUNCTION in them can set the other channel)
	if((argc & 0x01) == 0 || argc < 3) error("Invalid syntax");

    channel = getint(argv[0], 1, 2)-1;

    if(checkstring(argv[2], "STOP") || checkstring(argv[2], "OFF")){
        PWMClose(channel);
        return;
    }
    if(pico) outputs = 2;                                           // (the PicoMite's channels have A and B)
	if(cmdtoken == GetCommandValue("PWM")) {
        if(pico) {
            if(argc >= 9 && *argv[8]) centre = getint(argv[8], 0, 1);  // phase
            if(argc == 11 && *argv[10] && getint(argv[10], 0, 1)) error("Deferred start is not available");
        } else if(argc==11)centre=getint(argv[10],0,1);
        float fb;
        double fq;                                                  // (the PicoMite's can have a fraction: PWM 1, 0.5, 50)
        if(pico) {
            fq = getnumber(argv[2]);
            if(!(fq >= 0.1 && fq <= 20000000)) error("Invalid frequency");
            fq *= centre + 1;
            fb = fq;                                                // (compared below: a whole number, or the bits of a
            if(fq == (int)fq) f = (int)fq;                          // float, which are above any of those)
            else memcpy(&f, &fb, 4);
        } else fq = f = getint(argv[2], 1, 20000000)*(centre+1);
        do {
        	prescale++;
        	counts=round((double)SystemCoreClock /(double)2.0/(double)prescale/fq);
        } while(counts>65535);
        counts--;
        prescale--;
        j = 4;
        for(i = 0; i < (3); i++, j += 2) {
            if(i >= outputs || argc < j  || !*argv[j])
                dcy[channel][i] = -1;
            else {
                duty = getnumber(argv[j]);
                if(duty < -100.0 || duty > 100.0)error("Number out of bounds");
            	invertchannel[channel][i]=0;
                if(duty<0){
                	duty=-duty;
                	invertchannel[channel][i]=1;
                }
                dcy[channel][i] = duty * 100.0;
                if(duty == 100.0) dcy[channel][i] = 10100;
                dcy[channel][i] = (counts * dcy[channel][i]) / 10000;
            }
        }
    } else {
        // Command must be SERVO
        f = (pico || !*argv[2]) ? 0 : getinteger(argv[2]);         // (the PicoMite's has no frequency)
        if(pico && argc > 5) error("Argument count");
        if(f >= 20) { //must be a frequency
            if(f > 1000) error("% out of bounds", f);
            j = 4;
        } else {
            f = 50;
            j = 2;
        }
        do {
        	prescale++;
        	counts=round((double)SystemCoreClock /(double)2.0/(double)prescale/(double)f);
        } while(counts>65535);
        counts--;
        prescale--;

        for(i = 0; i < 3; i++, j += 2) {
            if(i >= outputs || argc < j || !*argv[j])
                dcy[channel][i] = -1;
            else {
                long double ontime = getnumber(argv[j]);
                if(pico) {                                          // a position: 0 is 1 ms, 100 is 2 ms
                    if(ontime < -20.0 || ontime > 120.0) error("Number out of bounds");
                    ontime = 1.0 + ontime / 100.0;
                }
                if(ontime < 0.01 || ontime > 18.9) error("Number out of bounds");
                a=((double)1.0)/((double)f) * ((double)1000.0);
                duty = ontime / a *((double)100.0);
                if(duty>99.9) error("Number out of bounds");
                invertchannel[channel][i] = 0;                      // (a servo's pulses are positive, whatever PWM left)
                dcy[channel][i] = duty * 100.0;
                dcy[channel][i] = (counts * dcy[channel][i]) / 10000;
            }
        }
    }
    fk = (unsigned int)f | (centre ? 0x80000000u : 0);              // (the timer's frequency and its counting: centre or up)
    if(channel==0 && fk!=f1){ //reset the clock if needed
//        PInt(prescale);PIntComma(counts);
        f1 = fk;                                                    // (the outputs that run keep running: their duty is set below)
    	htim3.Instance = TIM3;
    	htim3.Init.Prescaler = prescale;
    	htim3.Init.CounterMode = (centre ? TIM_COUNTERMODE_CENTERALIGNED3 :TIM_COUNTERMODE_UP);
    	htim3.Init.Period = counts;
    	htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    	htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    	if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
    	{
    		error("HAL_TIM_Base_Init(htim3)");
    	}

    	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    	if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
    	{
    		error("HAL_TIM_ConfigClockSource(htim3, sClockSourceConfig)");
    	}

    	if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
    	{
    		error("HAL_TIM_PWM_Init(htim3)");
    	}

    	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    	if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
    	{
    		error("HAL_TIMEx_MasterConfigSynchronization(htim3, sMasterConfig)");
    	}
    } else if(channel==1 && fk!=f2){								// (controller 2's timer: not when controller 1 keeps its frequency)
        f2 = fk;
    	htim8.Instance = TIM8;
    	htim8.Init.Prescaler = prescale;
    	htim8.Init.CounterMode =  (centre ? TIM_COUNTERMODE_CENTERALIGNED3 :TIM_COUNTERMODE_UP);
    	htim8.Init.Period = counts;
    	htim8.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    	htim8.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    	if (HAL_TIM_Base_Init(&htim8) != HAL_OK)
    	{
    		error("HAL_TIM_Base_Init(htim8)");
    	}

    	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    	if (HAL_TIM_ConfigClockSource(&htim8, &sClockSourceConfig) != HAL_OK)
    	{
    		error("HAL_TIM_ConfigClockSource(htim8, sClockSourceConfig)");
    	}

    	if (HAL_TIM_PWM_Init(&htim8) != HAL_OK)
    	{
    		error("HAL_TIM_PWM_Init(htim8)");
    	}

    	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    	if (HAL_TIMEx_MasterConfigSynchronization(&htim8, &sMasterConfig) != HAL_OK)
    	{
    		error("HAL_TIMEx_MasterConfigSynchronization(htim8, sMasterConfig)");
    	}
    }

    // this is channel 1
    if(channel == 0) {
        // this is output 1A
        if(dcy[0][0] < 0) {
            ;                                                       // (left as it is)
        } else if(!oc1) {
//        	PIntComma(dcy[0][0]);MMPrintString("\r\n");
            ExtCfg(PWM_CH1_PIN, EXT_COM_RESERVED, 0);
            sConfigOC.OCMode = TIM_OCMODE_PWM1;
            sConfigOC.Pulse = dcy[0][0];
            sConfigOC.OCPolarity = (invertchannel[channel][0] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH);
            sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
            if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
            {
              error("HAL_TIM_PWM_ConfigChannel");
            }
            GPIO_InitStruct.Pin = PWM_1A_Pin;
            GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
            GPIO_InitStruct.Pull = GPIO_NOPULL;
            GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
            GPIO_InitStruct.Alternate = GPIO_AF2_TIM3;
            HAL_GPIO_Init(PWM_1A_GPIO_Port, &GPIO_InitStruct);
            /* Start channel 1 */
            if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK)
            {
              /* PWM Generation Error */
            	error("HAL_TIM_PWM_Start");
            }
            oc1 = true;
        } else {
        	htim3.Instance->CCR1 = dcy[0][0];
        	htim3.Instance->CCER &=~(1<<1);
        	htim3.Instance->CCER |= (invertchannel[0][0] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH)<<0;   // (CCxP: TIM_OCPOLARITY_LOW is bit 1 already)
        }

        // this is output 1B
        if(dcy[0][1] >= 0) {
            if(!oc2) {
                ExtCfg(PWM_CH2_PIN, EXT_COM_RESERVED, 0);
                sConfigOC.OCMode = TIM_OCMODE_PWM1;
                sConfigOC.Pulse = dcy[0][1];
                sConfigOC.OCPolarity = (invertchannel[channel][1] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH);
                sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
                if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
                {
                  error("HAL_TIM_PWM_ConfigChannel");
                }
                GPIO_InitStruct.Pin = PWM_1B_Pin;
                GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
                GPIO_InitStruct.Pull = GPIO_NOPULL;
                GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
                GPIO_InitStruct.Alternate = GPIO_AF2_TIM3;
                HAL_GPIO_Init(PWM_1B_GPIO_Port, &GPIO_InitStruct);
                /* Start channel 1 */
                if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK)
                {
                  /* PWM Generation Error */
                	error("HAL_TIM_PWM_Start");
                }
                oc2 = true;
            } else {
            	htim3.Instance->CCR2 = dcy[0][1];							// (output B's register: CCR1 is output A's)
            	htim3.Instance->CCER &=~(1<<5);
            	htim3.Instance->CCER |= (invertchannel[0][1] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH)<<4;   // (CCxP: TIM_OCPOLARITY_LOW is bit 1 already)
            }
        }
        // this is output 1C
        if(dcy[0][2] >= 0) {
            if(!oc3) {
                ExtCfg(PWM_CH3_PIN, EXT_COM_RESERVED, 0);
                sConfigOC.OCMode = TIM_OCMODE_PWM1;
                sConfigOC.Pulse = dcy[0][2];
                sConfigOC.OCPolarity = (invertchannel[channel][2] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH);
                sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
                if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
                {
                  error("HAL_TIM_PWM_ConfigChannel");
                }
                GPIO_InitStruct.Pin = PWM_1C_Pin;
                GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
                GPIO_InitStruct.Pull = GPIO_NOPULL;
                GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
                GPIO_InitStruct.Alternate = GPIO_AF2_TIM3;
                HAL_GPIO_Init(PWM_1C_GPIO_Port, &GPIO_InitStruct);
                /* Start channel 1 */
                if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK)
                {
                  /* PWM Generation Error */
                	error("HAL_TIM_PWM_Start");
                }
                oc3 = true;
            } else {
            	htim3.Instance->CCR3 = dcy[0][2];							// (output C's register)
            	htim3.Instance->CCER &=~(1<<9);
            	htim3.Instance->CCER |= (invertchannel[0][2] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH)<<8;   // (CCxP: TIM_OCPOLARITY_LOW is bit 1 already)
            }
        }
        // now set the timer for channel 2
    } else {
        // this is channel 2A
        if(dcy[1][0] < 0) {
            ;                                                       // (left as it is)
        } else if(!oc4) {
            ExtCfg(PWM_CH4_PIN, EXT_COM_RESERVED, 0);
            sConfigOC.OCMode = TIM_OCMODE_PWM1;
            sConfigOC.Pulse = dcy[1][0];
            sConfigOC.OCPolarity = (invertchannel[channel][0] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH);
            sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
            if (HAL_TIM_PWM_ConfigChannel(&htim8, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
            {
              error("HAL_TIM_PWM_ConfigChannel");
            }
            GPIO_InitStruct.Pin = PWM_2A_Pin;
            GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
            GPIO_InitStruct.Pull = GPIO_NOPULL;
            GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
            GPIO_InitStruct.Alternate = GPIO_AF3_TIM8;
            HAL_GPIO_Init(PWM_2A_GPIO_Port, &GPIO_InitStruct);
            /* Start channel 1 */
            if (HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_1) != HAL_OK)
            {
              /* PWM Generation Error */
            	error("HAL_TIM_PWM_Start");
            }
            oc4 = true;
        } else {
        	htim8.Instance->CCR1 = dcy[1][0];
        	htim8.Instance->CCER &=~(1<<1);
        	htim8.Instance->CCER |= (invertchannel[1][0] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH)<<0;   // (CCxP: TIM_OCPOLARITY_LOW is bit 1 already)
        }

        // this is output 2B
        if(dcy[1][1] >= 0) {
            if(!oc5) {
                ExtCfg(PWM_CH5_PIN, EXT_COM_RESERVED, 0);
                sConfigOC.OCMode = TIM_OCMODE_PWM1;
                sConfigOC.Pulse = dcy[1][1];
                sConfigOC.OCPolarity = (invertchannel[channel][1] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH);
                sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
                if (HAL_TIM_PWM_ConfigChannel(&htim8, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
                {
                  error("HAL_TIM_PWM_ConfigChannel");
                }
                GPIO_InitStruct.Pin = PWM_2B_Pin;
                GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
                GPIO_InitStruct.Pull = GPIO_NOPULL;
                GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
                GPIO_InitStruct.Alternate = GPIO_AF3_TIM8;
                HAL_GPIO_Init(PWM_2B_GPIO_Port, &GPIO_InitStruct);
                /* Start channel 1 */
                if (HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_2) != HAL_OK)
                {
                  /* PWM Generation Error */
                	error("HAL_TIM_PWM_Start");
                }
                oc5 = true;
            } else {
            	htim8.Instance->CCR2 = dcy[1][1];							// (output B's register)
            	htim8.Instance->CCER &=~(1<<5);
            	htim8.Instance->CCER |= (invertchannel[1][1] ? TIM_OCPOLARITY_LOW : TIM_OCPOLARITY_HIGH)<<4;   // (CCxP: TIM_OCPOLARITY_LOW is bit 1 already)
            }
        }
    }
}


// close the PWM output
void PWMClose(int channel) {
    switch(channel) {
        case 0:
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_2);
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_3);
            HAL_TIM_Base_DeInit(&htim3);
            if(oc1) ExtCfg(PWM_CH1_PIN, EXT_NOT_CONFIG, 0);
            if(oc2) ExtCfg(PWM_CH2_PIN, EXT_NOT_CONFIG, 0);
            if(oc3) ExtCfg(PWM_CH3_PIN, EXT_NOT_CONFIG, 0);
            oc1 = oc2 = oc3 = false;
            f1=0;
            break;
        case 1:
            HAL_TIM_PWM_Stop(&htim8, TIM_CHANNEL_1);
            HAL_TIM_PWM_Stop(&htim8, TIM_CHANNEL_2);
            HAL_TIM_Base_DeInit(&htim8);
            if(oc4) ExtCfg(PWM_CH4_PIN, EXT_NOT_CONFIG, 0);
            if(oc5) ExtCfg(PWM_CH5_PIN, EXT_NOT_CONFIG, 0);
            oc4 = oc5 = false;
            f2=0;
            break;
    }
}
