/***************************************************************************
CMM2 MMBasic
MM_Misc.c

Handles all the miscelaneous commands and functions in MMBasic.  These are commands and functions that do not
comfortably fit anywhere else.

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
#include "Loader.h"
#include <time.h>
#include "upng.h"
#include "CMMfontZero.h"
#include "CMMfontOne.h"
#include "CMMfontTwo.h"
#include <stdio.h>
#include "ffconf.h"
#include "hxcmod.h"
#include "USBGamepad.h"
#include "cJSON.h"
//#include "xregex.h"
#include "re.h"
#include "aes.h"

extern const unsigned char  Misc_12x20_LE[2854];
extern const unsigned char  Hom_16x24_LE[4564];
extern const unsigned char font1[];
extern int colourmap[16];
extern modcontext mcontext;
extern volatile uint64_t FastTimer;
extern int resolve_path(char *path,char *result,char *pos);
struct s_inttbl inttbl[NBRINTERRUPTS];
extern char *InterruptReturn;
extern void cmd_fasttick(char *p);
int TickPeriod[NBRSETTICKS];
volatile int TickTimer[NBRSETTICKS+1];
volatile unsigned char TickActive[NBRSETTICKS];
char *TickInt[NBRSETTICKS+1];
char *OnKeyGOSUB = NULL;
const char *daystrings[] = {"dummy","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"};
int CMM1=false;
char EchoOption = true;
unsigned long long int __attribute__((section(".my_section"))) saved_variable;  //  __attribute__ ((persistent));  // and this is the address
int sendCRLF=3;
// OPTION CRLF's default, which loading, running and ending a program and the prompt return to: CRLF, or CR under
// OPTION PICOMITE, as the PicoMite's keyboard sends it (and MMInkey then adds no LF after a terminal's CR)
int CRLFDefault(void) {
	return PicoFlavour() != PICO_NONE ? 2 : 3;
}
unsigned int CurrentCpuSpeed;
MMFLOAT optionangle=1.0;
int optiony=0;
char *CSubInterrupt = NULL;                                     // INTERRUPT sub: the SUB run when a CSUB sets CSubComplete
volatile char CSubComplete = 0;                                     // through CallTableP 0xc0 (a bool on the PicoMite); INTERRUPT alone sets it
unsigned int PeripheralBusSpeed;
int SaveOptionErrorSkip=0;
static int SaveMMerrno, SaveMMerrline, SaveErrorSkipDepth;         // the caller's error state across an interrupt SUB
static char SaveMMErrMsg[256];                                      // (the size of errstring, which MMErrMsg points at)
extern RTC_HandleTypeDef hrtc;
extern volatile int ADCcomplete;
extern volatile int Keycomplete;
extern volatile int DACcomplete;
extern volatile uint64_t * volatile a1point, * volatile a2point, * volatile a3point;
extern volatile MMFLOAT  * volatile a1float, * volatile a2float, * volatile a3float;
extern int ADCmax;
extern volatile int ADCchannelA;
extern volatile int ADCchannelB;
extern volatile int ADCchannelC;
extern volatile int ConsoleTxBufHead;
extern volatile int ConsoleTxBufTail;
extern char *LCDList[];
extern volatile BYTE SDCardStat;
extern volatile int keyboardseen;
extern BYTE MDD_SDSPI_CardDetectState(void);
extern volatile uint64_t uSecTimer;
extern TIM_HandleTypeDef htim16;
extern a_flist *alist;
extern int StartEditLine,StartEditCharacter;
extern const char *FErrorMsg[];
extern char FunKey[NBRPROGKEYS][MAXKEYLEN + 1];
extern int overrun; // value of MM.OW
extern char bootcause[12];
extern int mmOWvalue;
extern volatile int TouchState;
extern volatile struct s_nunstruct nunstruct[4];
extern volatile struct s_nunstruct mousestruct[4];
extern const char *KBrdList[];
extern void MX470Cursor(int x, int y);
extern void MX470Display(int fn);
extern void setterminal(void);
extern char *firststmt;
extern char *nextstmt;
extern volatile uint64_t Count5High;
extern uint64_t lastCount5High;

extern uint8_t getrnd(void);
//extern uint32_t restart_reason;
extern unsigned int b64d_size(unsigned int in_size);
extern unsigned int b64e_size(unsigned int in_size);
extern unsigned int b64_encode(const unsigned char* in, unsigned int in_len, unsigned char* out);
extern unsigned int b64_decode(const unsigned char* in, unsigned int in_len, unsigned char* out);
void parselongAES(char *p, int ivadd, uint8_t *keyx, uint8_t *ivx, int64_t **inint, int64_t **outint);


void integersort(int64_t *iarray, int n, long long *index, int flags, int startpoint){
    int i, j = n, s = 1;
    int64_t t;
    if((flags & 1) == 0){
		while (s) {
			s = 0;
			for (i = 1; i < j; i++) {
				if (iarray[i] < iarray[i - 1]) {
					t = iarray[i];
					iarray[i] = iarray[i - 1];
					iarray[i - 1] = t;
					s = 1;
			        if(index!=NULL){
			        	t=index[i-1+startpoint];
			        	index[i-1+startpoint]=index[i+startpoint];
			        	index[i+startpoint]=t;
			        }
				}
			}
			j--;
		}
    } else {
		while (s) {
			s = 0;
			for (i = 1; i < j; i++) {
				if (iarray[i] > iarray[i - 1]) {
					t = iarray[i];
					iarray[i] = iarray[i - 1];
					iarray[i - 1] = t;
					s = 1;
			        if(index!=NULL){
			        	t=index[i-1+startpoint];
			        	index[i-1+startpoint]=index[i+startpoint];
			        	index[i+startpoint]=t;
			        }
				}
			}
			j--;
		}
    }
}
void floatsort(MMFLOAT *farray, int n, long long *index, int flags, int startpoint){
    int i, j = n, s = 1;
    int64_t t;
    MMFLOAT f;
    if((flags & 1) == 0){
		while (s) {
			s = 0;
			for (i = 1; i < j; i++) {
				if (farray[i] < farray[i - 1]) {
					f = farray[i];
					farray[i] = farray[i - 1];
					farray[i - 1] = f;
					s = 1;
			        if(index!=NULL){
			        	t=index[i-1+startpoint];
			        	index[i-1+startpoint]=index[i+startpoint];
			        	index[i+startpoint]=t;
			        }
				}
			}
			j--;
		}
    } else {
		while (s) {
			s = 0;
			for (i = 1; i < j; i++) {
				if (farray[i] > farray[i - 1]) {
					f = farray[i];
					farray[i] = farray[i - 1];
					farray[i - 1] = f;
					s = 1;
			        if(index!=NULL){
			        	t=index[i-1+startpoint];
			        	index[i-1+startpoint]=index[i+startpoint];
			        	index[i+startpoint]=t;
			        }
				}
			}
			j--;
		}
    }
}
/*
void stringsort(unsigned char *sarray, int n, int offset, long long *index, int flags, int startpoint){
	int ii,i, s = 1,isave;
	int k;
	unsigned char *s1,*s2,*p1,*p2;
	unsigned char temp;
	int reverse= 1-((flags & 1)<<1);
    while (s){
      s=0;
      for(i=1;i<n;i++){
        s2=i*offset+sarray;
        s1=(i-1)*offset+sarray;
        ii = *s1 < *s2 ? *s1 : *s2; //get the smaller  length
        p1 = s1 + 1; p2 = s2 + 1;
        k=0; //assume the strings match
        while((ii--) && (k==0)) {
          if(flags & 2){
			  if(toupper(*p1) > toupper(*p2)){
				k=reverse; //earlier in the array is bigger
			  }
			  if(toupper(*p1) < toupper(*p2)){
				 k=-reverse; //later in the array is bigger
			  }
          } else {
			  if(*p1 > *p2){
				k=reverse; //earlier in the array is bigger
			  }
			  if(*p1 < *p2){
				 k=-reverse; //later in the array is bigger
			  }
          }
          p1++; p2++;
        }
      // if up to this point the strings match
      // make the decision based on which one is shorter
      if(k==0){
        if(*s1 > *s2) k=reverse;
        if(*s1 < *s2) k=-reverse;
      }
      if (k==1){ // if earlier is bigger swap them round
        ii = *s1 > *s2 ? *s1 : *s2; //get the bigger length
        ii++;
        p1=s1;p2=s2;
        while(ii--){
          temp=*p1;
          *p1=*p2;
          *p2=temp;
          p1++; p2++;
        }
        s=1;
        if(index!=NULL){
        	isave=index[i-1+startpoint];
        	index[i-1+startpoint]=index[i+startpoint];
        	index[i+startpoint]=isave;
        }
      }
      routinechecks(1);
    }
  }
}
*/
/* enhance string sort from pico */
void stringsort(unsigned char *sarray, int n, int offset, long long *index, int flags, int startpoint){
	int ii,i, s = 1,isave;
	int k;
	unsigned char *s1,*s2,*p1,*p2;
	unsigned char temp;
	int reverse= 1-((flags & 1)<<1);
    while (s){
        s=0;
        for(i=1;i<n;i++){
            s2=i*offset+sarray;
            s1=(i-1)*offset+sarray;
            ii = *s1 < *s2 ? *s1 : *s2; //get the smaller  length
            p1 = s1 + 1; p2 = s2 + 1;
            k=0; //assume the strings match
            while((ii--) && (k==0)) {
            if(flags & 2){
                if(toupper(*p1) > toupper(*p2)){
                    k=reverse; //earlier in the array is bigger
                }
                if(toupper(*p1) < toupper(*p2)){
                    k=-reverse; //later in the array is bigger
                }
            } else {
                if(*p1 > *p2){
                    k=reverse; //earlier in the array is bigger
                }
                if(*p1 < *p2){
                    k=-reverse; //later in the array is bigger
                }
            }
            p1++; p2++;
            }
        // if up to this point the strings match
        // make the decision based on which one is shorter
            if(k==0){
                if(*s1 > *s2) k=reverse;
                if(*s1 < *s2) k=-reverse;
            }
            if (k==1){ // if earlier is bigger swap them round
                ii = *s1 > *s2 ? *s1 : *s2; //get the bigger length
                ii++;
                p1=s1;p2=s2;
                while(ii--){
                temp=*p1;
                *p1=*p2;
                *p2=temp;
                p1++; p2++;
                }
                s=1;
                if(index!=NULL){
                    isave=index[i-1+startpoint];
                    index[i-1+startpoint]=index[i+startpoint];
                    index[i+startpoint]=isave;
                }
            }
        }
    }
    if((flags & 5) == 5){
        for(i=n-1;i>=0;i--){
            s2=i*offset+sarray;
            if(*s2 !=0)break;
        }
        i++;
        if(i){
            s2=(n-i)*offset+sarray;
            memmove(s2,sarray,offset*i);
            memset(sarray,0,offset*(n-i));
            if(index!=NULL){
                long long int *newindex=(long long int *)GetTempMemory(n* sizeof(long long int));
                memmove(&newindex[n-i],&index[startpoint],i*sizeof(long long int));
                memmove(newindex,&index[startpoint+i],(n-i)*sizeof(long long int));
                memmove(&index[startpoint],newindex,n*sizeof(long long int));
            }
        }
    } else if(flags & 4){
        for(i=0;i<n;i++){
            s2=i*offset+sarray;
            if(*s2 !=0)break;
        }
        if(i){
            s2=i*offset+sarray;
            memmove(sarray,s2,offset*(n-i));
            s2=(n-i)*offset+sarray;
            memset(s2,0,offset*i);
            if(index!=NULL){
                long long int *newindex=(long long int *)GetTempMemory(n* sizeof(long long int));
                memmove(newindex,&index[startpoint+i],(n-i)*sizeof(long long int));
                memmove(&newindex[n-i],&index[startpoint],i*sizeof(long long int));
                memmove(&index[startpoint],newindex,n*sizeof(long long int));
            }
        }
    }
}

/* SORT by a stable merge sort (Peter, 26 Nov 2026: "do the faster SORT"). The bubble sorts above took 38 s for 20,000
   numbers on a G1 and held every thread meanwhile. The result is the same, element for element and index for index:
   the order is the one the bubble sort's swap test gives (an element goes before an earlier one only if that test
   would swap them), and both sorts are stable, so elements it does not order keep their places, as the index shows.
   (A float NaN, which no comparison orders, may end in another place.) A list of positions is merge-sorted, then the
   elements, and the index's entries with them, are moved along its cycles. It needs 8 bytes an element from the heap;
   without them the bubble sorts above are used. In bank 2: SORT runs in the foreground only. */
#define SORT_BANK2 __attribute__((section(".bank2"), noinline))
typedef struct { void *a; int size; int flags; } sortkey_t;
// 1 if element y must come before element x, x being the earlier: the bubble sorts' swap tests
static int SORT_BANK2 SortBefore(const sortkey_t *k, int x, int y, int type) {
    if(type == T_INT) {
        int64_t *a = k->a;
        return (k->flags & 1) ? a[y] > a[x] : a[y] < a[x];
    }
    if(type == T_NBR) {
        MMFLOAT *a = k->a;
        return (k->flags & 1) ? a[y] > a[x] : a[y] < a[x];
    }
    unsigned char *s1 = (unsigned char *)k->a + x * k->size, *s2 = (unsigned char *)k->a + y * k->size;
    int reverse = 1 - ((k->flags & 1) << 1), kk = 0;
    int ii = *s1 < *s2 ? *s1 : *s2;
    unsigned char *p1 = s1 + 1, *p2 = s2 + 1;
    while(ii-- && kk == 0) {
        int c1 = *p1, c2 = *p2;
        if(k->flags & 2) { c1 = toupper(c1); c2 = toupper(c2); }
        if(c1 > c2) kk = reverse;
        if(c1 < c2) kk = -reverse;
        p1++; p2++;
    }
    if(kk == 0) {
        if(*s1 > *s2) kk = reverse;
        if(*s1 < *s2) kk = -reverse;
    }
    return kk == 1;
}
// n elements of size bytes at a, in place; index (or NULL) the index array, its entries from startpoint. 0 if there was
// no memory for it (nothing done)
static int SORT_BANK2 MergeSort(void *a, int n, int size, int type, int flags, long long *index, int startpoint) {
    int *p, *t, *src, *dst, w, i;
    unsigned char held[STRINGSIZE + 8];
    sortkey_t k = { a, size, flags };
    if(n < 2) return 1;
    if((p = GetMemoryNull(2 * n * sizeof(int))) == NULL) return 0;
    t = p + n;
    for(i = 0; i < n; i++) p[i] = i;
    src = p; dst = t;
    for(w = 1; w < n; w *= 2) {                                     // bottom-up: runs of w merged into runs of 2w
        for(i = 0; i < n; i += 2 * w) {
            int l = i, m = i + w < n ? i + w : n, r = i + 2 * w < n ? i + 2 * w : n, o = i, x = l, y = m;
            while(x < m && y < r) dst[o++] = SortBefore(&k, src[x], src[y], type) ? src[y++] : src[x++];
            while(x < m) dst[o++] = src[x++];
            while(y < r) dst[o++] = src[y++];
        }
        int *s = src; src = dst; dst = s;
    }
    // src[j] is the element that goes to place j: the moves follow each cycle once, the place done marked -1
    for(i = 0; i < n; i++) {
        int j, from;
        long long ix = 0;
        if(src[i] < 0 || src[i] == i) continue;
        memcpy(held, (char *)a + i * size, size);
        if(index) ix = index[startpoint + i];
        for(j = i; (from = src[j]) != i; j = from) {
            memcpy((char *)a + j * size, (char *)a + from * size, size);
            if(index) index[startpoint + j] = index[startpoint + from];
            src[j] = -1;
        }
        memcpy((char *)a + j * size, held, size);
        if(index) index[startpoint + j] = ix;
        src[j] = -1;
    }
    FreeMemory(p);
    return 1;
}

/*enhanced sort from pico */
void cmd_sort(void){
    MMFLOAT *a3float=NULL;
    int64_t *a3int=NULL,*a4int=NULL;
    unsigned char *a3str=NULL;
    int i, size=0, truesize,flags=0, maxsize=0, startpoint=0;
	getargs(&cmdline,9,",");
    size=parseany(argv[0],&a3float,&a3int,&a3str,&maxsize,true)-1;
    truesize=size;
    if(argc>=3 && *argv[2]){
        int card=parseintegerarray(argv[2],&a4int,2,1,NULL,true, NULL)-1;
    	if(card !=size)error("Array size mismatch");
    }
    if(argc>=5 && *argv[4])flags=getint(argv[4],0,7);
    if(argc>=7 && *argv[6])startpoint=getint(argv[6],OptionBase,size+OptionBase)-OptionBase;    // (from 0, before the size is
    size-=startpoint;                                               // taken from it: #29)
    if(argc==9)size=getint(argv[8],1,size+1)-1;
    if(a3float!=NULL){
    	a3float+=startpoint;
    	if(a4int!=NULL)for(i=0;i<truesize+1;i++)a4int[i]=i+OptionBase;
    	if(!MergeSort(a3float, size+1, sizeof(MMFLOAT), T_NBR, flags, a4int, startpoint))
    	    floatsort(a3float, size+1, a4int, flags, startpoint);  // (no memory for the merge sort)
    } else if(a3int!=NULL){
    	a3int+=startpoint;
    	if(a4int!=NULL)for(i=0;i<truesize+1;i++)a4int[i]=i+OptionBase;
    	if(!MergeSort(a3int, size+1, sizeof(int64_t), T_INT, flags, a4int, startpoint))
    	    integersort(a3int,  size+1, a4int, flags, startpoint);
    } else if(a3str!=NULL){
    	a3str+=((startpoint)*(maxsize+1));
    	if(a4int!=NULL)for(i=0;i<truesize+1;i++)a4int[i]=i+OptionBase;
    	if(!MergeSort(a3str, size+1, maxsize+1, T_STR, flags & 3, a4int, startpoint) || (flags & 4))
    	    stringsort(a3str, size+1,maxsize+1, a4int, flags, startpoint);   // (no memory; or flag 4's move of the empty
    	                                                                      // strings, after one pass that finds it sorted)
    }
}
/*
void cmd_sort(void){
    void *ptr1 = NULL;
    void *ptr2 = NULL;
    MMFLOAT *a3float=NULL;
    int64_t *a3int=NULL,*a4int=NULL;
    unsigned char *a3str=NULL;
    int i, size, truesize,flags=0, maxsize=0, startpoint=0;
	getargs(&cmdline,9,",");
    ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK | V_NOFIND_ERR);
    if(VREC(VarIndex)->type & T_NBR) {
        if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
        if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
            error("Argument 1 must be array");
        }
        a3float = (MMFLOAT *)ptr1;
    } else if(VREC(VarIndex)->type & T_INT) {
        if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
        if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
            error("Argument 1 must be array");
        }
        a3int = (int64_t *)ptr1;
    } else if(VREC(VarIndex)->type & T_STR) {
        if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
        if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
            error("Argument 1 must be array");
        }
        a3str = (unsigned char *)ptr1;
        maxsize=VREC(VarIndex)->size;
    } else error("Argument 1 must be array");
	if((uint32_t)ptr1!=(uint32_t)VREC(VarIndex)->val.s)error("Argument 1 must be array");
    truesize=size=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
    if(argc>=3 && *argv[2]){
    	ptr2 = findvar(argv[2], V_FIND | V_EMPTY_OK | V_NOFIND_ERR);
    	if(VREC(VarIndex)->type & T_INT) {
    		if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
    		if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0]) ) {		// Not an array
    			error("Argument 2 must be integer array");
    		}
    		a4int = (int64_t *)ptr2;
    	} else error("Argument 2 must be integer array");
    	if((DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase) !=size)error("Arrays should be the same size");
		if((uint32_t)ptr2!=(uint32_t)VREC(VarIndex)->val.s)error("Argument 2 must be array");
    }
    if(argc>=5 && *argv[4])flags=getint(argv[4],0,3);
    if(argc>=7 && *argv[6])startpoint=getint(argv[6],OptionBase,size+OptionBase);
    size-=startpoint;
    if(argc==9)size=getint(argv[8],1,size+1+OptionBase)-1;
    if(startpoint)startpoint-=OptionBase;
    if(a3float!=NULL){
    	a3float+=startpoint;
    	if(a4int!=NULL)for(i=0;i<truesize+1;i++)a4int[i]=i+OptionBase;
    	floatsort(a3float, size+1, a4int, flags, startpoint);
    } else if(a3int!=NULL){
    	a3int+=startpoint;
    	if(a4int!=NULL)for(i=0;i<truesize+1;i++)a4int[i]=i+OptionBase;
    	integersort(a3int,  size+1, a4int, flags, startpoint);
    } else if(a3str!=NULL){
    	a3str+=((startpoint)*(maxsize+1));
    	if(a4int!=NULL)for(i=0;i<truesize+1;i++)a4int[i]=i+OptionBase;
    	stringsort(a3str,  size+1,maxsize+1, a4int, flags, startpoint);
    }
}
*/
void fun_datetime(void){
	if(checkstring(ep, "NOW")){
	    sret = GetTempStrMemory();                                  // (after the argument below, which changes sret)
	    RtcGetTime();									// disable the timer interrupt to prevent any conflicts while updating
	    IntToStrPad(sret, day, '0', 2, 10);
	    sret[2] = '-'; IntToStrPad(sret + 3, month, '0', 2, 10);
	    sret[5] = '-'; IntToStr(sret + 6, year, 10);
	    sret[10] = ' ';
	    IntToStrPad(sret+11, hour, '0', 2, 10);
	    sret[13] = ':'; IntToStrPad(sret + 14, minute, '0', 2, 10);
	    sret[16] = ':'; IntToStrPad(sret + 17, second, '0', 2, 10);
	} else {
		struct tm  *tm;
		struct tm tma;
		tm=&tma;
	    // DATETIME$(UTC): the clock's own time, without OPTION TIMEZONE's offset (Clock.c). The word gives way to a
	    // variable of that name where the program has one (10 Dec 2026, as the PicoMite's): this function takes a
	    // number of seconds, and a variable called utc that holds one is likely in just the programs this is for,
	    // which would have printed the present time and said nothing. So UTC is the word only when nothing follows
	    // it (UTC + 5 is an expression) and no such variable exists; the look creates none. A variable counts only
	    // if the bare name is its own: with utc$ or utc% (found on the G1: utc$ = DATETIME$(UTC) stopped with "UTC
	    // Different type already declared") or an array utc(), UTC is still the word (V_QUIET). And only a number
	    // counts, as the PicoMite's: DIM STRING utc : utc = DATETIME$(UTC) is the same line with the type declared
	    char *u = checkstring(ep, "UTC");
	    int word = u && !*u;
	    if(word && findvar(ep, V_NOFIND_NULL | V_QUIET) != NULL && !(VREC(VarIndex)->type & T_STR)) word = 0;
	    time_t timestamp = word ? (time_t)ClockUTC() : getint(ep, -2147483648LL, 2147483647LL);    // (0x80000000 was +2147483648: every number was refused) /* See README.md if your system lacks timegm(). */
	    tm=gmtime(&timestamp);
	    sret = GetTempStrMemory();
	    IntToStrPad(sret, tm->tm_mday, '0', 2, 10);
	    sret[2] = '-'; IntToStrPad(sret + 3, tm->tm_mon+1, '0', 2, 10);
	    sret[5] = '-'; IntToStr(sret + 6, tm->tm_year+1900, 10);
	    sret[10] = ' ';
	    IntToStrPad(sret+11, tm->tm_hour, '0', 2, 10);
	    sret[13] = ':'; IntToStrPad(sret + 14, tm->tm_min, '0', 2, 10);
	    sret[16] = ':'; IntToStrPad(sret + 17, tm->tm_sec, '0', 2, 10);
	}
    CtoM(sret);
    targ = T_STR;
}
void fun_keydown(void) {
	int i,n=getint(ep,0,8);
	iret=0;
	while(MMInkey() != -1); // clear anything in the input buffer
	if(n==8){
		iret=(caps_lock ? 1: 0) |
				(num_lock ? 2: 0) |
				(scroll_lock ? 4: 0);
	} else if(n){
		iret = KeyDown[n-1];											        // this is the character
	} else {
		for(i=0;i<6;i++){
			if(KeyDown[i])iret++;
		}
	}
	targ=T_INT;
}
int MouseReadChannel(int chan);
void fun_mouse(void){
	iret=-1;
	int chan=2;
	char *p;
	getargs(&ep,3,",");
	if(argc==3)chan=getint(argv[2],0,3);
	chan=MouseReadChannel(chan);                                    // a USB or Bluetooth mouse is any channel, and is read after
	                                                                // it is unplugged; else its mouse, OPTION MOUSE 0's started,
	                                                                // or "Not open" (USBMouse.c)
	p=argv[0];
	if(toupper(*p)=='X')iret=mousestruct[chan].ax;
	else if(toupper(*p)=='Y')iret=mousestruct[chan].ay;
	else if(toupper(*p)=='L')iret=mousestruct[chan].L;
	else if(toupper(*p)=='R')iret=mousestruct[chan].R;
	else if(toupper(*p)=='W')iret=mousestruct[chan].C;
	else if(toupper(*p)=='S')iret=mousestruct[chan].az;
	else if(toupper(*p)=='T')iret=mousestruct[chan].classic[0];
	else if(toupper(*p)=='D'){
		iret=mousestruct[chan].Z;
		mousestruct[chan].Z=0;                                      // read once (it was reported for ever: Gerry's b14)
	}
	else if(toupper(*p)=='Z'){
		iret=mousestruct[chan].az;
		mousestruct[chan].az=0;
	}
	else error("Syntax");
    targ = T_INT;
}

void fun_format(void) {
	char *p, *fmt;
	int inspec;
	getargs(&ep, 3, ",");
	if(argc%2 == 0) error("Invalid syntax");
	if(argc == 3)
		fmt = getCstring(argv[2]);
	else
		fmt = "%g";

	// check the format string for errors that might crash the CPU
	for(inspec = 0, p = fmt; *p; p++) {
		if(*p == '%') {
			inspec++;
			if(inspec > 1) error("Only one format specifier (@) allowed", '%');   // (% is error()'s code for a number: the PicoMite's #111)
			continue;
		}

		if(inspec == 1 && (*p == 'g' || *p == 'G' || *p == 'f' || *p == 'e' || *p == 'E'|| *p == 'l'))
			inspec++;


		if(inspec == 1 && !(IsDigitinline(*p) || *p == '+' || *p == '-' || *p == '.' || *p == ' '))
			error("Illegal character in format specification");
	}
	if(inspec != 2) error("Format specification not found");
	MMFLOAT v = getnumber(argv[0]);								// (before sret is set: a string function in the number, FORMAT$(LEN(STR$(x))), sets sret too)
	sret = GetTempStrMemory();									// this will last for the life of the command
	if(snprintf(sret, STRINGSIZE, fmt, v) > MAXSTRLEN) error("String too long");   // (a width of 300 overran sret)
	CtoM(sret);
	targ=T_STR;
}

void cmd_guiMX170(void) {
    char *p;
    if((p = checkstring(cmdline, "CURSOR"))){
    	cmd_cursor(p);
    	return;
    }
    if((p = checkstring(cmdline, "BITMAP"))){
        int x, y, fc, bc, h, w, scale, t, bytes;
        char *s;
        MMFLOAT f;
        long long int i64;
        int cursorhidden=0;

        getargs(&p, 15, ",");
        if(!(argc & 1) || argc < 5) error("Argument count");

        // set the defaults
        h = 8; w = 8; scale = 1; bytes = 8; fc = gui_fcolour; bc = gui_bcolour;

        x = getinteger(argv[0]);
        y = getinteger(argv[2]);

        // get the type of argument 3 (the bitmap) and its value (integer or string)
        t = T_NOTYPE;
        evaluate(argv[4], &f, &i64, &s, &t, true);
        if(t & T_NBR)
            error("Invalid argument");
        else if(t & T_INT)
            s = (char *)&i64;
        else if(t & T_STR) {
            s = argstringkept(s, argv, argc, 4);
            bytes = *s++;
        }

        if(argc > 5 && *argv[6]) w = getint(argv[6], 1, HRes);
        if(argc > 7 && *argv[8]) h = getint(argv[8], 1, VRes);
        if(argc > 9 && *argv[10]) scale = getint(argv[10], 1, 15);
        if(argc > 11 && *argv[12]) fc = getint(argv[12], 0, WHITE);
        if(argc == 15) bc = getint(argv[14], -1, WHITE);
        if(h * w > bytes * 8) error("Not enough data");
		if(cursoron)
			if( !(xcursor + wcursor < x||
				xcursor > x + w * scale ||
				ycursor + hcursor < y ||
				ycursor > y + h * scale)){
				hidecursor(0);
				cursorhidden=1;
			}

        DrawBitmap(x, y, w, h, scale, fc, bc, (unsigned char *)s);
        if(cursorhidden)showcursor(0, xcursor, ycursor);
    	return;
    }
    error("Syntax");
}
long long int GetuSec(void){
	uint64_t fifty,gettime;
	do {
		fifty=uSecTimer;
		gettime= (uint64_t) __HAL_TIM_GET_COUNTER(&htim16) + uSecTimer*50000;
	} while(uSecTimer!=fifty);
	return gettime ;											        // this is the character
}
long long int Getuptime(void){
	uint64_t fifty,gettime;
	do {
		fifty=g_uptime;
		gettime= (uint64_t) __HAL_TIM_GET_COUNTER(&htim16) + g_uptime*50000;
	} while(g_uptime!=fifty);
	return gettime ;											        // this is the character
}
// TIMER and TIMER = n, as the PicoMite's cores (TimerVal and TimerSet) for a CSUB too: milliseconds
// TIMER = n moves TimerZero only: the clock itself (TIM16 and uSecTimer: GetuSec, MicrosNow) runs on from start-up,
// never back, as the PicoMite's time_us_64 does. The network's timers, loadable programs' and every timeout here
// read it (a TIMER = 0 in a program had stopped the network's housekeeping, and so telnet, until the clock caught
// up: 15 Nov 2026)
static long long int TimerZero;
MMFLOAT TimerVal(void) {
	return (MMFLOAT)(GetuSec() - TimerZero)/1000.0;
}
// INTERRUPT sub names the SUB to run when a CSUB sets CSubComplete (CallTableP 0xc0); INTERRUPT 0 forgets it;
// INTERRUPT alone sets the flag, so a program can raise it too (the PicoMite's)
void cmd_csubinterrupt(void) {
    getargs(&cmdline, 1, ",");
    if(argc != 0) {
        if(checkstring(argv[0], "0")) {
            CSubInterrupt = NULL;
            CSubComplete = 0;
        } else {
            CSubInterrupt = GetIntAddress(argv[0]);
            CSubComplete = 0;
            IntPoll();
        }
    } else CSubComplete = 1;
}

// LINPUT(ls%(), #fnbr, n): the next n bytes of file fnbr into the long string, whose new length is returned (the
// PicoMite's)
void fun_linputstr(void) {
    int j, nbr, fnbr;
    int64_t *dest = NULL;
    uint8_t *q = NULL;
    unsigned int read = 0;
    getargs(&ep, 5, ",");
    if(argc != 5) error("Syntax");
    j = (parseintegerarray(argv[0], &dest, 1, 1, NULL, true, NULL) - 1) * 8;
    q = (uint8_t *)&dest[1];
    nbr = getint(argv[4], 0, j);                                    // a count, not a position: OPTION BASE is not in it (#29)
    if(*argv[2] == '#') argv[2]++;
    fnbr = getinteger(argv[2]);
    if(fnbr == 0) error("Syntax");
    if(fnbr < 1 || fnbr > MAXOPENFILES) error("File number is invalid");
    if(FileTable[fnbr].com == 0) error("File number is not open");
    if(FileTable[fnbr].com <= MAXCOMPORTS) error("Input from file only");
    FileGetData(fnbr, q, nbr, &read);
    dest[0] = read;                                                 // the new length of the string
    iret = dest[0];
    targ = T_INT;
}
void fun_uSec(void) {
	fret=TimerVal();
	targ=T_NBR;
}
void cmd_uSec(void){
	while(*cmdline && tokenfunction(*cmdline) != op_equal) cmdline++;
	if(!*cmdline) error("Syntax");
	TimerSet(getinteger(++cmdline));
}
void TimerSet(long long int ms) {
	TimerZero = GetuSec() - ms*1000;
}

void fun_epoch(void){
	char *arg;
	struct tm  *tm;
	struct tm tma;
	tm=&tma;
	int d, m, y, h, min, s;
	if(checkstring(ep, "UTC")) {                                    // EPOCH(UTC): the clock itself, true Unix time (Clock.c);
		iret = ClockUTC();                                          // EPOCH(NOW) is the local time's, so that
		targ = T_INT;                                               // DATETIME$(EPOCH(NOW)) is DATE$ and TIME$
		return;
	}
	if(!checkstring(ep, "NOW"))
	{
		arg = getCstring(ep);
		getargs(&arg, 11, "-/ :");										// this is a macro and must be the first executable stmt in a block
		if(!(argc == 11)) error("Syntax");
			d = atoi(argv[0]);
			m = atoi(argv[2]);
			y = atoi(argv[4]);
			if(d>1000){
				int tmp=d;
				d=y;
				y=tmp;
			}
			if(y >= 0 && y < 100) y += 2000;
			if(d < 1 || d > 31 || m < 1 || m > 12 || y < 1902 || y > 2999) error("Invalid date");
			h = atoi(argv[6]);
			min  = atoi(argv[8]);
			s = atoi(argv[10]);
			if(h < 0 || h > 23 || min < 0 || min > 59 || s < 0 || s > 59) error("Invalid time");   // (it tested m)
			tm->tm_year = y - 1900;
			tm->tm_mon = m - 1;
			tm->tm_mday = d;
			tm->tm_hour = h;
			tm->tm_min = min;
			tm->tm_sec = s;
	} else {
		RtcGetTime();									// disable the timer interrupt to prevent any conflicts while updating
		tm->tm_year = year - 1900;
		tm->tm_mon = month - 1;
		tm->tm_mday = day;
		tm->tm_hour = hour;
		tm->tm_min = minute;
		tm->tm_sec = second;
	}
	    int day_ = tm->tm_mday, month_ = tm->tm_mon;
	    time_t timestamp = timegm(tm); /* See README.md if your system lacks timegm(). */
	    tm = gmtime(&timestamp);
	    if(tm->tm_mday != day_ || tm->tm_mon != month_) error("Invalid date");   // (31-02 was the 3rd of March)
	    iret=timestamp;
	    targ = T_INT;
}
// a pause of f milliseconds, for PAUSE and the PicoMite's CPU SLEEP (cmd_cpu): an interrupt that cuts it short runs,
// then the statement (pausetoken) runs again and carries on with what was left (PauseInterrupted). ClearStack drops
// that at RUN: an interrupt that ended in an error never came back to it (Gerry, 27 Oct 2026: the next run's first
// PAUSE took the old one's count and timer and ended at once, so its SETTICK interrupt was not called)
int PauseInterrupted = false;
long long int PauseUntil;                                           // (each thread's: Thread.c)
/* The pause is measured against the microsecond clock (GetuSec, which only runs forward: TIMER = n does not move it),
   not PauseTimer: that counter is one for the whole firmware, zeroed here, by DISTANCE() and by XMODEM, and a pause now
   lets the program's other threads run (docs/Threads_Plan.md, Stage 2: ThreadSleepUntil). The time it ends at is kept
   in PauseUntil across an interrupt that cuts it short, as the count was; each thread has its own PauseUntil and
   PauseInterrupted (Thread.c's context), since each takes the interrupts it set up (Stage 4b). */
static int PauseGoesOn(void) {                                      // this PAUSE was cut short by an interrupt and goes on now:
    return PauseInterrupted && InterruptReturn == NULL;             // its time is known, and the argument is not evaluated again
}                                                                   // (a FUNCTION in it was called once more for every interrupt)
static void PauseFor(MMFLOAT f, char *pausetoken) {                 // (f is not looked at when it goes on)
    long long int t;
    if(!PauseGoesOn()) {
        if(f < 0) error("Number out of bounds");
        if(f < 0.05) return;

        if(f < 1.5) {
            uSec(f * 1000);                                         // if less than 1.5mS do the pause right now
            return;                                                 // and exit straight away
        }
    }
    if(InterruptReturn == NULL) {
        // we are running pause in a normal program
        // if we have reentered (from an interrupt) the time the pause ends at is kept: an interrupted pause resumes
        // from where it was when interrupted
        if(!PauseInterrupted) PauseUntil = GetuSec() + (long long int)(f * 1000);
        PauseInterrupted = false;
        ThreadDoing(1);                                             // (the list after Ctrl-C: in PAUSE)
        while(GetuSec() < PauseUntil) {
            CheckAbort();
            if(check_interrupt()) {
                ThreadDoing(0);
                // if there is an interrupt fake the return point to the start of this stmt
                // and return immediately to the program processor so that it can send us off
                // to the interrupt routine.  When the interrupt routine finishes we should reexecute
                // this stmt and because PauseInterrupted is kept we can see that we need to
                // resume pausing rather than start a new pause time.
                InterruptReturn = pausetoken;                       // point to this command's token
                PauseInterrupted = true;                            // show that this stmt was interrupted
                return;                                             // and let the interrupt run
            }
            if(ThreadCount) ThreadSleepUntil(PauseUntil);           // the threads run meanwhile; back at the time, for an
        }                                                           // interrupt, or when none of them can run
        ThreadDoing(0);
    } else {
        // we are running pause in an interrupt: no interrupt is taken, and no thread runs
        t = GetuSec() + (long long int)(f * 1000);
        while(GetuSec() < t) CheckAbort();
    }
}
void cmd_pause(void) {
    char *pausetoken = CmdTokenPtr;                                 // this statement, to re-run if an interrupt cuts the pause
                                                                    // short (taken now: a FUNCTION in the argument moves it)
    PauseFor(PauseGoesOn() ? 0 : getnumber(cmdline), pausetoken);
}

// a position v in a long string of max characters. Checked last: a FUNCTION in an argument can change the array's length
static void LongCheck(long long int v, long long int max) {
    if(v < 1 || v > max) error("~ is invalid (valid is ~ to ~)", v, 1LL, max);
}

void cmd_longString(void){
    char *tp;
    tp = checkstring(cmdline, (char *)"SETBYTE");
    if(tp){
        int64_t *dest=NULL;
        int p=0;
        uint8_t *q=NULL;
        int nbr;
        int j=0;
    	getargs(&tp, 5, (char *)",");
        if(argc != 5)error("Argument count");
        j=(parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1)*8;
        q=(uint8_t *)&dest[1];
        p = getint(argv[2],OptionBase,j-1+OptionBase);              // (j bytes, counted from OPTION BASE: #29)
        nbr=getint(argv[4],0,255);
        q[p-OptionBase]=nbr;
        return;
    }
    tp = checkstring(cmdline, (char *)"APPEND");
    if(tp){
        int64_t *dest=NULL;
        char *p= NULL;
        char *q= NULL;
        int i,j,nbr;
        getargs(&tp, 3, (char *)",");
        if(argc != 3)error("Argument count");
        p=(char *)getstring(argv[2]);                               // (first: a FUNCTION in it can add to the same array)
        j=parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1;
        q=(char *)&dest[1];
        q+=dest[0];
        nbr = i = *p++;
        if(j*8 < dest[0]+i)error("Integer array too small");
        while(i--)*q++=*p++;
        dest[0]+=nbr;
        return;
    }
    tp = checkstring(cmdline, (char *)"TRIM");
    if(tp){
        int64_t *dest=NULL;
        long long int trim;
        char *p, *q=NULL;
        int i;
        getargs(&tp, 3, (char *)",");
        if(argc != 3)error("Argument count");
        trim=getinteger(argv[2]);                                   // (first: a FUNCTION in it can shorten the array)
        parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL);
        LongCheck(trim, dest[0]);
        q=(char *)&dest[1];
        i = dest[0]-trim;
        p=q+trim;
        while(i--)*q++=*p++;
        dest[0]-=trim;
        return;
    }
    tp = checkstring(cmdline, (char *)"REPLACE");
    if(tp){
        int64_t *dest=NULL;
        char *p=NULL;
        char *q=NULL;
        int i;
        long long int nbr;
        getargs(&tp, 5, (char *)",");
        if(argc != 5)error("Argument count");
        p=getstringkept(argv,argc,2);
        nbr=getinteger(argv[4]);
        parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL);       // (last: a FUNCTION in either can change the array)
        LongCheck(nbr, dest[0]-*p+1);
        q=(char *)&dest[1];
        q+=nbr-1;
        i = *p++;
        while(i--)*q++=*p++;
        return;
    }
    tp = checkstring(cmdline, (char *)"LOAD");
    if(tp){
        int64_t *dest=NULL;
        char *p;
        char *q=NULL;
        int i,j;
        getargs(&tp, 5, ( char *)",");
        if(argc != 5)error("Argument count");
        int64_t nbr=getint(argv[2], 0, 0x7FFFFFFF);
        p=(char *)getstring(argv[4]);                               // (before the array is emptied: the text can be made from it)
        j=parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1;
        q=(char *)&dest[1];
        dest[0]=0;
        if(nbr> *p)nbr=*p;
        i=nbr;                                                      // (the count as cut to the string: nbr was copied)
        p++;
        if(j*8 < dest[0]+nbr)error("Integer array too small");
        while(i--)*q++=*p++;
        dest[0]+=nbr;
        return;
    }
    tp = checkstring(cmdline, (char *)"LEFT");
    if(tp){
        int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i,j,nbr;
        getargs(&tp, 5, (char *)",");
        if(argc != 5)error("Argument count");
        j=parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1;
        q=(char *)&dest[1];
        parseintegerarray(argv[2],&src,2,1,NULL,false, NULL);
        p=(char *)&src[1];
        nbr=i=getint(argv[4], 0, 0x7FFFFFFF);                       // (a negative count ran away)
        if(nbr>src[0])nbr=i=src[0];
        if(j*8 < i)error("Destination array too small");
        while(i--)*q++=*p++;
        dest[0]=nbr;
        return;
    }
    tp = checkstring(cmdline, (char *)"RIGHT");
    if(tp){
        int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i,j,nbr;
        getargs(&tp, 5, (char *)",");
        if(argc != 5)error("Argument count");
        j=parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1;
        q=(char *)&dest[1];
        parseintegerarray(argv[2],&src,2,1,NULL,false, NULL);
        p=(char *)&src[1];
        nbr=i=getint(argv[4], 0, 0x7FFFFFFF);
        if(nbr>src[0]){
            nbr=i=src[0];
        } else p+=(src[0]-nbr);
        if(j*8 < i)error("Destination array too small");
        while(i--)*q++=*p++;
        dest[0]=nbr;
        return;
    }
    tp = checkstring(cmdline, (char *)"MID");
    if(tp){
       int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i,j,nbr=0x7FFFFFFF;
        long long int start;
        getargs(&tp, 7,(char *)",");
        if(argc < 5)error("Argument count");
        start=getinteger(argv[4]);                                  // (the numbers first: a FUNCTION in one can change the arrays)
        if(argc==7)nbr=getint(argv[6], 0, 0x7FFFFFFF);
        j=parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1;
        q=(char *)&dest[1];
        parseintegerarray(argv[2],&src,2,1,NULL,false, NULL);
        LongCheck(start, src[0]);
        p=(char *)&src[1];
        p+=start-1;
        if(nbr > src[0] - start + 1){                               // (nbr+start could overflow: the PicoMite's #72)
            nbr=src[0]-start+1;
        }
        i=nbr;
        if(j*8 < nbr)error("Destination array too small");
        while(i--)*q++=*p++;
        dest[0]=nbr;
        return;
    }
    tp = checkstring(cmdline, (char *)"CLEAR");
    if(tp){
        int64_t *dest=NULL;
        getargs(&tp, 1, (char *)",");
        if(argc != 1)error("Argument count");
        parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL);
        dest[0]=0;
        return;
    }
    tp = checkstring(cmdline, (char *)"RESIZE");
    if(tp){
        int64_t *dest=NULL;
        int j=0;
        getargs(&tp, 3, (char *)",");
        if(argc != 3)error("Argument count");
        j=(parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1)*8;
        dest[0] = getint(argv[2], 0, j);
        return;
    }
    tp = checkstring(cmdline, (char *)"UCASE");
    if(tp){
        int64_t *dest=NULL;
        char *q=NULL;
        int i;
        getargs(&tp, 1, (char *)",");
        if(argc != 1)error("Argument count");
        parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL);
        q=(char *)&dest[1];
        i=dest[0];
        while(i--){
        if(*q >= 'a' && *q <= 'z')
            *q -= 0x20;
        q++;
        }
        return;
    }
    /* Picomite version  */
    tp = checkstring(cmdline, "PRINT");
    if (tp)
    {
        int64_t *dest = NULL;
        char *q = NULL;
        int j, fnbr = 0;
        bool docrlf = true;
        getargs(&tp, 5, ",;");
        if (argc == 5)
            error("Syntax");
        if (argc >= 3)
        {
            if (*argv[0] == '#')
                argv[0]++;              // check if the first arg is a file number
            fnbr = getinteger(argv[0]); // get the number
            parseintegerarray(argv[2], &dest, 2, 1, NULL, true, NULL);
            if (argc == 4)
                if (*argv[3] == ';')
                    docrlf = false;
        }
        else
        {
            parseintegerarray(argv[0], &dest, 1, 1, NULL, true, NULL);
            if (argc == 2)
                if (*argv[1] == ';')
                    docrlf = false;
        }
        q = (char *)&dest[1];
        j = dest[0];
        while (j--)
        {
            MMfputc(*q++, fnbr);
        }
        if (docrlf)
            MMfputs("\2\r\n", fnbr);
        return;
    }


    tp = checkstring(cmdline, (char *)"LCASE");
    if(tp){
        int64_t *dest=NULL;
        char *q=NULL;
        int i;
        getargs(&tp, 1, (char *)",");
        if(argc != 1)error("Argument count");
        parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL);
        q=(char *)&dest[1];
        i=dest[0];
        while(i--){
            if(*q >= 'A' && *q <= 'Z')
                *q += 0x20;
            q++;
        }
        return;
    }
    tp = checkstring(cmdline, (char *)"COPY");
    if(tp){
       int64_t *dest=NULL, *src=NULL;
        int j;
        getargs(&tp, 3, (char *)",");
        if(argc != 3)error("Argument count");
        j=parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1;   // element 0 holds the length (the PicoMite's d8fc39f)
        parseintegerarray(argv[2],&src,2,1,NULL,false, NULL);
        if(j*8 < src[0])error("Destination array too small");       // (the destination is as it was: it can be the source)
        memmove(&dest[1],&src[1],src[0]);
        dest[0]=src[0];
        return;
    }
    tp = checkstring(cmdline, (char *)"CONCAT");
    if(tp){
        int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i=0,j,d=0,s=0;
        getargs(&tp, 3, (char *)",");
        if(argc != 3)error("Argument count");
        j=parseintegerarray(argv[0],&dest,1,1,NULL,true, NULL)-1;
        q=(char *)&dest[1];
        d=dest[0];
        parseintegerarray(argv[2],&src,2,1,NULL,false, NULL);
        p=(char *)&src[1];
        i = s = src[0];
        if(j*8 < (d+s))error("Destination array too small");
        q+=d;
        while(i--)*q++=*p++;
        dest[0]+=src[0];
        return;
    }
    //unsigned char * parselongAES(uint8_t *p, int ivadd, uint8_t *keyx, uint8_t *ivx, int64_t **inint, int64_t **outint)
        tp = checkstring(cmdline, "AES128");
        if(tp) {
            struct AES_ctx ctx;
            unsigned char keyx[16];
            char * p;
            int64_t *dest=NULL, *src=NULL;
            char *qq=NULL;
            char *q=NULL;
    //void parselongAES(uint8_t *p, int ivadd, uint8_t *keyx, uint8_t *ivx, int64_t **inint, int64_t **outint){
            if((p=checkstring(tp, "ENCRYPT CBC"))){
                uint8_t iv[16];
                for(int i=0;i<16;i++)iv[i]=getrnd();
                parselongAES(p, 16, &keyx[0], &iv[0], &src, &dest);
                qq=(char *)&src[1];
                q=(char *)&dest[1];
                int64_t len=src[0];                                  // (src can be dest)
                dest[0]=len+16;
                memmove(&q[16],qq,len);
                memcpy(q,iv,16);
                AES_init_ctx_iv(&ctx, keyx, iv);
                AES_CBC_encrypt_buffer(&ctx, (unsigned char *)&q[16], len);
                return;
            } else if((p=checkstring(tp,"DECRYPT CBC"))){
                uint8_t iv[16];
                parselongAES(p, -16, &keyx[0], NULL, &src, &dest);
                dest[0]=src[0]-16;
                qq=(char *)&src[1];
                q=(char *)&dest[1];
                memcpy(iv,qq,16); //restore the IV
                memmove(q,&qq[16],dest[0]);
                AES_init_ctx_iv(&ctx, keyx, iv);
                AES_CBC_decrypt_buffer(&ctx, (unsigned char *)q, dest[0]);
                return;
            } else if((p=checkstring(tp,"ENCRYPT ECB"))){
                struct AES_ctx ctxcopy;
                parselongAES(p, 0, &keyx[0], NULL, &src, &dest);
                qq=(char *)&src[1];
                q=(char *)&dest[1];
                dest[0]=src[0];
                memcpy(q,qq,src[0]);
                AES_init_ctx(&ctxcopy, keyx);
                for(int i=0;i<src[0];i+=16){
                    memcpy(&ctx,&ctxcopy,sizeof(ctx));
                    AES_ECB_encrypt(&ctx, (unsigned char *)&q[i]);
                }
                return;
            } else if((p=checkstring(tp, "DECRYPT ECB"))){
                struct AES_ctx ctxcopy;
                parselongAES(p, 0, &keyx[0], NULL, &src, &dest);
                qq=(char *)&src[1];
                q=(char *)&dest[1];
                dest[0]=src[0];
                memcpy(q,qq,src[0]);
                AES_init_ctx(&ctxcopy, keyx);
                for(int i=0;i<src[0];i+=16){
                    memcpy(&ctx,&ctxcopy,sizeof(ctx));
                    AES_ECB_decrypt(&ctx, (unsigned char *)&q[i]);
                }
                return;
            } else if((p=checkstring(tp, "ENCRYPT CTR"))){
                uint8_t iv[16];
                for(int i=0;i<16;i++)iv[i]=getrnd();
                parselongAES(p, 16, &keyx[0], &iv[0], &src, &dest);
                qq=(char *)&src[1];
                q=(char *)&dest[1];
                int64_t len=src[0];                                  // (src can be dest)
                dest[0]=len+16;
                memmove(&q[16],qq,len);
                memcpy(q,iv,16);
                AES_init_ctx_iv(&ctx, keyx, iv);
                AES_CTR_xcrypt_buffer(&ctx, (unsigned char *)&q[16], len);
                return;
            } else if((p=checkstring(tp, "DECRYPT CTR"))){
                uint8_t iv[16];
                parselongAES(p, -16, &keyx[0], NULL, &src, &dest);
                dest[0]=src[0]-16;
                qq=(char *)&src[1];
                q=(char *)&dest[1];
                memcpy(iv,qq,16); //restore the IV
                memmove(q,&qq[16],dest[0]);
                AES_init_ctx_iv(&ctx, keyx, iv);
                AES_CTR_xcrypt_buffer(&ctx, (unsigned char *)q, dest[0]);
                return;
            } else error("Syntax");
        }
        tp = checkstring(cmdline,"BASE64");
        if(tp) {
            char * p;
            if((p=checkstring(tp, "ENCODE"))){
                int64_t *dest=NULL, *src=NULL;
                unsigned char *qq=NULL;
                unsigned char *q=NULL;
                int j;
                getargs(&p, 3, ",");
                if(argc != 3)error("Argument count");
                j=parseintegerarray(argv[2],&dest,2,1,NULL,true, NULL)-1;
                q=(unsigned char *)&dest[1];
                parseintegerarray(argv[0],&src,1,1,NULL,false, NULL);
                qq=(unsigned char *)&src[1];
                if(j*8 < b64e_size(src[0]))error("Destination array too small");
                dest[0]=b64_encode(qq, src[0], q);
                return;
            } else if((p=checkstring(tp, "DECODE"))){
                int64_t *dest=NULL, *src=NULL;
                unsigned char *qq=NULL;
                unsigned char *q=NULL;
                int j;
                getargs(&p, 3,",");
                if(argc != 3)error("Argument count");
                j=parseintegerarray(argv[2],&dest,2,1,NULL,true, NULL)-1;
                q=(unsigned char *)&dest[1];
                parseintegerarray(argv[0],&src,1,1,NULL,false, NULL);
                qq=(unsigned char *)&src[1];
                if(j*8 < b64d_size(src[0]))error("Destination array too small");
                dest[0]=b64_decode(qq, src[0], q);
                return;
            } else error("Syntax");
        }
    error("Invalid option");
}

void parselongAES(char *p, int ivadd, uint8_t *keyx, uint8_t *ivx, int64_t **inint, int64_t **outint){
	int64_t *a1int=NULL, *a2int=NULL, *a3int=NULL, *a4int=NULL;
	unsigned char *a1str=NULL,*a4str=NULL;
	MMFLOAT *a1float=NULL, *a4float=NULL;
	int card1, card3;
	getargs(&p,7,",");
	if(ivx==NULL){
		if(argc!=5)error("Syntax");
	} else {
		if(argc<5)error("Syntax");
	}
	*outint=NULL;
// first process the key
	int length=0;
	card1= parseany(argv[0], &a1float, &a1int, &a1str, &length, false);
	if(card1!=16)error("Key must be 16 elements long");
	if(a1int!=NULL){
		for(int i=0;i<16;i++){
			if(a1int[i]<0 || a1int[i]>255)error("Key number out of bounds 0-255");
			keyx[i]=a1int[i];
		}
	} else if (a1float!=NULL){
		for(int i=0;i<16;i++){
			if(a1float[i]<0 || a1float[i]>255)error("Key number out of bounds 0-255");
			keyx[i]=a1float[i];
		}
	} else if(a1str!=NULL){
		for(int i=0;i<16;i++){
			keyx[i]=a1str[i+1];
		}
	}
//next process the initialisation vector if any
	if(argc==7){
		length=0;
		card1= parseany(argv[6], &a4float, &a4int, &a4str, &length, false);
		if(card1!=16)error("Initialisation vector must be 16 elements long");
		if(a4int!=NULL){
			for(int i=0;i<16;i++){
				if(a4int[i]<0 || a4int[i]>255)error("Key number out of bounds 0-255");
				ivx[i]=a4int[i];
			}
		} else if (a4float!=NULL){
			for(int i=0;i<16;i++){
				if(a4float[i]<0 || a4float[i]>255)error("Key number out of bounds 0-255");
				ivx[i]=a4float[i];
			}
		} else if(a4str!=NULL){
			for(int i=0;i<16;i++){
				ivx[i]=a4str[i+1];
			}
		}
	}
//now process the longstring used for input
	parseintegerarray(argv[2],&a2int,2,1,NULL,false, NULL);
	if(*a2int % 16)error("input must be multiple of 16 elements long");
	if(*a2int < (ivadd < 0 ? 16 : 0))error("input must be at least 16 elements long");  // DECRYPT CBC and CTR take the 16 bytes of
                                                                    // the initialisation vector off (#27)
    *inint=a2int;
	card3=parseintegerarray(argv[4],&a3int,3,1,NULL,false, NULL);
	if((card3-1)*8<*a2int + ivadd)error("Output array too small");
    *outint=a3int;
}


void fun_LGetStr(void){
        char *p;
        char *s=NULL;
        int64_t *src=NULL;
        int start,nbr,j;
        getargs(&ep, 5, (char *)",");
        if(argc != 5)error("Argument count");
        j=(parseintegerarray(argv[0],&src,2,1,NULL,false, NULL)-1)*8;
        start = getint(argv[2],1,j);
        nbr = getinteger(argv[4]);
        if(nbr < 1 || nbr > MAXSTRLEN) error("Number out of bounds");
        if(start+nbr>src[0])nbr=src[0]-start+1;
        if(nbr < 0) nbr = 0;                                            // start past the end: an empty string (it wrote ~4 GB)
        sret = GetTempMemory(STRINGSIZE);                                       // this will last for the life of the command
        s=(char *)&src[1];
        s+=(start-1);
        p=(char *)sret+1;
        *sret=nbr;
        while(nbr--)*p++=*s++;                                          // (no C terminator: with 255 characters it was the
                                                                        // 257th byte of this 256-byte block, a zero in the
                                                                        // next heap page: the first byte of an SQL database's
                                                                        // FatFs record, so COMMIT failed "disk I/O error",
                                                                        // Matthias, 18 Nov 2026. The PicoMite's has it too)
        targ = T_STR;
}

void fun_LGetByte(void){
        uint8_t *s=NULL;
        int64_t *src=NULL;
        int start,j;
    	getargs(&ep, 3, (char *)",");
        if(argc != 3)error("Argument count");
        j=(parseintegerarray(argv[0],&src,2,1,NULL,false, NULL)-1)*8;
        s=(uint8_t *)&src[1];
        start = getint(argv[2],OptionBase,j-1+OptionBase);          // (j bytes, counted from OPTION BASE: #29)
        iret=s[start-OptionBase];
        targ = T_INT;
}

// LINSTR(array%(), search$ [, start [, size]]): the PicoMite's.  With size, search$ is a regular expression and
// size receives the match's length (an integer or a float).  The regex runs on a terminated copy of the long string
// from start (it ran on the array itself, unterminated: stale bytes past the length matched, or it ran off the end);
// search$ is copied by its length (Mstrcpy: a CHR$(0) in it ended a strcpy) and read with OPTION ESCAPE off.
void fun_LInstr(void){
    int64_t *src = NULL;
    char srch[STRINGSIZE];
    char *str = NULL;
    int slen, found = 0, i, j, n;
    getargs(&ep, 7, ",");
    if(argc < 3 || argc > 7) error("Argument count");
    int64_t start;
    Mstrcpy(srch, argc == 7 ? RawString(argv[2]) : getstring(argv[2]));   // (a regular expression has its own \ sequences;
                                                                    // first: a FUNCTION in start can change its variable)
    if(argc >= 5 && *argv[4]) start = getinteger(argv[4]) - 1;
    else start = 0;
    j = (parseintegerarray(argv[0], &src, 2, 1, NULL, false, NULL) - 1);
    str = (char *)&src[0];
    if(argc < 7) {
        slen = *srch;
        iret = 0;
        if(start > src[0] || start < 0 || slen == 0 || src[0] == 0 || slen > src[0] - start) found = 1;
        if(!found) {
            n = src[0] - slen - start;
            for(i = start; i <= n + start; i++) {
                if(str[i + 8] == srch[1]) {
                    for(j = 0; j < slen; j++)
                        if(str[j + i + 8] != srch[j + 1]) break;
                    if(j == slen) { iret = i + 1; break; }
                }
            }
        }
    } else {                                                        // search$ is a regular expression
        int match_length;
        void *temp;
        MMFLOAT *tempf = NULL;
        int64_t *tempi = NULL;
        MtoC(srch);
        temp = findvar(argv[6], V_FIND);
        if(!(FoundType() & (T_NBR | T_INT))) error("Invalid variable");
        if(FoundType() & T_INT) tempi = temp;
        else tempf = temp;
        if(start < 0 || start > src[0]) {                           // a start outside the string: 0, as without size
            iret = 0;
            if(tempf) *tempf = 0.0;
            else *tempi = 0;
            targ = T_INT;
            return;
        }
        int hay_len = (int)src[0] - (int)start;                     // the long string from start, terminated
        if(hay_len < 0) hay_len = 0;
        char *hay = GetTempMemory(hay_len + 1);
        if(hay_len) memcpy(hay, &str[start + 8], hay_len);
        hay[hay_len] = 0;
        int match_idx = re_match(srch, hay, &match_length);
        if(match_idx != -1) {
            if(tempf) *tempf = (MMFLOAT)match_length;
            else *tempi = (int64_t)match_length;
            iret = match_idx + 1 + start;
        } else {
            iret = 0;
            if(tempf) *tempf = 0.0;
            else *tempi = 0;
        }
    }
    targ = T_INT;
}

void fun_LCompare(void){
    int64_t *dest, *src;
    char *p=NULL;
    char *q=NULL;
    int d=0,s=0,found=0;
    getargs(&ep, 3, (char *)",");
    if(argc != 3)error("Argument count");
    parseintegerarray(argv[0],&dest,1,1,NULL,false, NULL);
    q=(char *)&dest[1];
    d=dest[0];
    parseintegerarray(argv[2],&src,1,1,NULL,false, NULL);
    p=(char *)&src[1];
    s=src[0];
    while(!found) {
        if(d == 0 && s == 0) {found=1;iret=0;}
        if(d == 0 && !found) {found=1;iret=-1;}
        if(s == 0 && !found) {found=1;iret=1;}
        if(*q < *p && !found) {found=1;iret=-1;}
        if(*q > *p && !found) {found=1;iret=1;}
        q++;  p++;  d--; s--;
    }
    targ = T_INT;
}

void fun_LLen(void) {
    int64_t *dest=NULL;
    getargs(&ep, 1, (char *)",");
    if(argc != 1)error("Argument count");
    parseintegerarray(argv[0],&dest,1,1,NULL,false, NULL);
    iret=dest[0];
    targ = T_INT;
}


#ifdef PRFEPARSE
void cmd_longString(void){
    char *tp;
    tp = checkstring(cmdline, "SETBYTE");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        int p=0;
        uint8_t *q=NULL;
        int nbr;
        int j=0;
    	getargs(&tp, 5, ",");
        if(argc != 5)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase)*8-1;
            dest = (long long int *)ptr1;
            q=(uint8_t *)&dest[1];
        } else error("Argument 1 must be integer array");
        p = getint(argv[2],OptionBase,j-OptionBase);
        nbr=getint(argv[4],0,255);
        q[p-OptionBase]=nbr;
         return;
    }
    tp = checkstring(cmdline, "APPEND");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        char *p= NULL;
        char *q= NULL;
        int i,j,nbr;
    	getargs(&tp, 3, ",");
        if(argc != 3)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (long long int *)ptr1;
            q=(char *)&dest[1];
            q+=dest[0];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
        p=getstring(argv[2]);
        nbr = i = *p++;
         if(j*8 < dest[0]+i)error("Integer array too small");
        while(i--)*q++=*p++;
        dest[0]+=nbr;
        return;
    }
    tp = checkstring(cmdline, "TRIM");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        uint32_t trim;
        char *p, *q=NULL;
        int i;
    	getargs(&tp, 3, ",");
        if(argc != 3)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (long long int *)ptr1;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        trim=getint(argv[2],1,dest[0]-1);
        i = dest[0]-trim;
        p=q+trim;
        while(i--)*q++=*p++;
        dest[0]-=trim;
        return;
    }
    tp = checkstring(cmdline, "REPLACE");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        char *p=NULL;
        char *q=NULL;
        int i,nbr;
    	getargs(&tp, 5, ",");
        if(argc != 5)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (long long int *)ptr1;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        p=getstring(argv[2]);
        nbr=getint(argv[4],1,dest[0]-*p+1);
        q+=nbr-1;
        i = *p++;
        while(i--)*q++=*p++;
        return;
    }
    tp = checkstring(cmdline, "LOAD");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        char *p;
        char *q=NULL;
        int i,j;
    	getargs(&tp, 5, ",");
        if(argc != 5)error("Argument count");
        int64_t nbr=getinteger(argv[2]);
        i=nbr;
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (long long int *)ptr1;
            dest[0]=0;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
        p=getstring(argv[4]);
        if(nbr> *p)nbr=*p;
        p++;
        if(j*8 < dest[0]+nbr)error("Integer array too small");
        while(i--)*q++=*p++;
        dest[0]+=nbr;
        return;
    }
    tp = checkstring(cmdline, "LEFT");
    if(tp){
        void *ptr1 = NULL;
        void *ptr2 = NULL;
        int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i,j,nbr;
    	getargs(&tp, 5, ",");
        if(argc != 5)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (int64_t *)ptr1;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
        ptr2 = findvar(argv[2], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 2 must be integer array");
            }
            src = (int64_t *)ptr2;
            p=(char *)&src[1];
        } else error("Argument 2 must be integer array");
        nbr=i=getinteger(argv[4]);
        if(nbr>src[0])nbr=i=src[0];
        if(j*8 < i)error("Destination array too small");
        while(i--)*q++=*p++;
        dest[0]=nbr;
        return;
    }
    tp = checkstring(cmdline, "RIGHT");
    if(tp){
        void *ptr1 = NULL;
        void *ptr2 = NULL;
        int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i,j,nbr;
    	getargs(&tp, 5, ",");
        if(argc != 5)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (int64_t *)ptr1;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
        ptr2 = findvar(argv[2], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 2 must be integer array");
            }
            src = (int64_t *)ptr2;
            p=(char *)&src[1];
        } else error("Argument 2 must be integer array");
        nbr=i=getinteger(argv[4]);
        if(nbr>src[0]){
            nbr=i=src[0];
        } else p+=(src[0]-nbr);
        if(j*8 < i)error("Destination array too small");
        while(i--)*q++=*p++;
        dest[0]=nbr;
        return;
    }
    tp = checkstring(cmdline, "MID");
    if(tp){
        void *ptr1 = NULL;
        void *ptr2 = NULL;
        int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i,j,nbr,start;
    	getargs(&tp, 7, ",");
        if(argc != 7)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (int64_t *)ptr1;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
        ptr2 = findvar(argv[2], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 2 must be integer array");
            }
            src = (int64_t *)ptr2;
            p=(char *)&src[1];
        } else error("Argument 2 must be integer array");
        start=getint(argv[4],1,src[0]);
        nbr=getinteger(argv[6]);
        p+=start-1;
        if(nbr+start>src[0]){
            nbr=src[0]-start+1;
        }
        i=nbr;
        if(j*8 < nbr)error("Destination array too small");
        while(i--)*q++=*p++;
        dest[0]=nbr;
        return;
    }
    tp = checkstring(cmdline, "CLEAR");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        getargs(&tp, 1, ",");
        if(argc != 1)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (long long int *)ptr1;
        } else error("Argument 1 must be integer array");
        dest[0]=0;
        return;
    }
    tp = checkstring(cmdline, "RESIZE");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        int j=0;
        getargs(&tp, 3, ",");
        if(argc != 3)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase)*8;
            dest = (long long int *)ptr1;
        } else error("Argument 1 must be integer array");
        dest[0] = getint(argv[2], 0, j);
        return;
    }
    tp = checkstring(cmdline, "UCASE");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        char *q=NULL;
        int i;
    	getargs(&tp, 1, ",");
        if(argc != 1)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (long long int *)ptr1;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        i=dest[0];
        while(i--){
        if(*q >= 'a' && *q <= 'z')
            *q -= 0x20;
        q++;
        }
        return;
    }
    tp = checkstring(cmdline, "PRINT");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        char *q=NULL;
        int i, j, fnbr;
    	getargs(&tp, 5, ",;");
        if(argc < 1 || argc > 4)error("Argument count");
        if(argc > 0 && *argv[0] == '#') {								// check if the first arg is a file number
            argv[0]++;
            fnbr = getinteger(argv[0]);									// get the number
            i = 1;
            if(argc >= 2 && *argv[1] == ',') i = 2;						// and set the next argument to be looked at
        }
        else {
            fnbr = 0;													// no file number so default to the standard output
            i = 0;
        }
        if(argc>=1){
            ptr1 = findvar(argv[i], V_FIND | V_EMPTY_OK);
            if(VREC(VarIndex)->type & T_INT) {
                if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
                if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                    error("Argument must be integer array");
                }
                dest = (long long int *)ptr1;
                q=(char *)&dest[1];
            } else error("Argument must be integer array");
            j=dest[0];
            while(j--){
                MMfputc(*q++, fnbr);
            }
            i++;
        }
        if(argc > i){
            if(*argv[i] == ';') return;
        }
        MMfputs("\2\r\n", fnbr);
        return;
    }
    tp = checkstring(cmdline, "LCASE");
    if(tp){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        char *q=NULL;
        int i;
    	getargs(&tp, 1, ",");
        if(argc != 1)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (long long int *)ptr1;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        i=dest[0];
        while(i--){
            if(*q >= 'A' && *q <= 'Z')
                *q += 0x20;
            q++;
        }
        return;
    }
    tp = checkstring(cmdline, "COPY");
    if(tp){
        void *ptr1 = NULL;
        void *ptr2 = NULL;
        int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i=0,j;
    	getargs(&tp, 3, ",");
        if(argc != 3)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (int64_t *)ptr1;
            dest[0]=0;
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
        ptr2 = findvar(argv[2], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 2 must be integer array");
            }
            src = (int64_t *)ptr2;
            p=(char *)&src[1];
            i=src[0];
        } else error("Argument 2 must be integer array");
        if(j*8 <i)error("Destination array too small");
        while(i--)*q++=*p++;
        dest[0]=src[0];
        return;
    }
    tp = checkstring(cmdline, "CONCAT");
    if(tp){
        void *ptr1 = NULL;
        void *ptr2 = NULL;
        int64_t *dest=NULL, *src=NULL;
        char *p=NULL;
        char *q=NULL;
        int i=0,j,d=0,s=0;
    	getargs(&tp, 3, ",");
        if(argc != 3)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (int64_t *)ptr1;
            d=dest[0];
            q=(char *)&dest[1];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
        ptr2 = findvar(argv[2], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 2 must be integer array");
            }
            src = (int64_t *)ptr2;
            p=(char *)&src[1];
            i = s = src[0];
        } else error("Argument 2 must be integer array");
        if(j*8 < (d+s))error("Destination array too small");
        q+=d;
        while(i--)*q++=*p++;
        dest[0]+=src[0];
        return;
    }
    error("Invalid option");
}

#endif

#ifdef PRFEPARSE
void fun_LGetStr(void){
        void *ptr1 = NULL;
        char *p;
        char *s=NULL;
        int64_t *src=NULL;
        int start,nbr,j;
    	getargs(&ep, 5, ",");
        if(argc != 5)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            src = (int64_t *)ptr1;
            s=(char *)&src[1];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase)*8;
        start = getint(argv[2],1,j);
	nbr = getinteger(argv[4]);
	if(nbr < 1 || nbr > MAXSTRLEN) error("Number out of bounds");
        if(start+nbr>src[0])nbr=src[0]-start+1;
	sret = GetTempStrMemory();                                       // this will last for the life of the command
        s+=(start-1);
        p=sret+1;
        *sret=nbr;
        while(nbr--)*p++=*s++;                                          // (no C terminator: see the fun_LGetStr above)
        targ = T_STR;
}

void fun_LGetByte(void){
        void *ptr1 = NULL;
        uint8_t *s=NULL;
        int64_t *src=NULL;
        int start,j;
    	getargs(&ep, 3, ",");
        if(argc != 3)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            src = (int64_t *)ptr1;
            s=(uint8_t *)&src[1];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase)*8-1;
        start = getint(argv[2],OptionBase,j-OptionBase);
        iret=s[start-OptionBase];
        targ = T_INT;
}


void fun_LInstr(void){
        void *ptr1 = NULL;
        int64_t *dest=NULL;
        char *srch;
        char *str=NULL;
        int slen,found=0,i,j,n;
        getargs(&ep, 7, ",");
        if(argc <3  || argc > 7)error("Argument count");
        int64_t start;
        if(argc>=5 && *argv[4])start=getinteger(argv[4])-1;
        else start=0;
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK | V_NOFIND_ERR);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {      // Not an array
                error("Argument 1 must be integer array");
            }
            dest = (long long int *)ptr1;
            str=(char *)&dest[0];
        } else error("Argument 1 must be integer array");
        j=(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase);
        srch=getstring(argv[2]);
        if(argc<7){
            slen=*srch;
            iret=0;
            if(start>dest[0] || start<0 || slen==0 || dest[0]==0 || slen>dest[0]-start)found=1;
            if(!found){
                n=dest[0]- slen - start;

                for(i = start; i <= n + start; i++) {
                    if(str[i + 8] == srch[1]) {
                        for(j = 0; j < slen; j++)
                            if(str[j + i + 8] != srch[j + 1])
                                break;
                        if(j == slen) {iret= i + 1; break;}
                    }
                }
            }
        } else { //search string is a regular expression
            regex_t regex;
            int reti;
            regmatch_t pmatch;
            MMFLOAT *temp=NULL;
            MtoC(srch);
            temp = findvar(argv[6], V_FIND);
            if(!(FoundType() & T_NBR)) error("Invalid variable");
            reti = regcomp(&regex, srch, 0);
            if( reti ) error("Could not compile regex");
	        reti = regexec(&regex, &str[start+8], 1, &pmatch, 0);
            if( !reti ){
                iret=pmatch.rm_so+1+start;
                if(temp)*temp=(MMFLOAT)(pmatch.rm_eo-pmatch.rm_so);
            }
            else if( reti == REG_NOMATCH ){
                iret=0;
                if(temp)*temp=0.0;
            }
            else{
                error("Regex execution error");
            }
        }
        targ = T_INT;
}


void fun_LCompare(void){
        void *ptr1 = NULL;
        void *ptr2 = NULL;
        int64_t *dest, *src;
        char *p=NULL;
        char *q=NULL;
        int d=0,s=0,found=0;
    	getargs(&ep, 3, ",");
        if(argc != 3)error("Argument count");
        ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 1 must be integer array");
            }
            dest = (int64_t *)ptr1;
            q=(char *)&dest[1];
            d=dest[0];
        } else error("Argument 1 must be integer array");
        ptr2 = findvar(argv[2], V_FIND | V_EMPTY_OK);
        if(VREC(VarIndex)->type & T_INT) {
            if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
            if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
                error("Argument 2 must be integer array");
            }
            src = (int64_t *)ptr2;
            p=(char *)&src[1];
            s=src[0];
        } else error("Argument 2 must be integer array");
    while(!found) {
        if(d == 0 && s == 0) {found=1;iret=0;}
        if(d == 0 && !found) {found=1;iret=-1;}
        if(s == 0 && !found) {found=1;iret=1;}
        if(*q < *p && !found) {found=1;iret=-1;}
        if(*q > *p && !found) {found=1;iret=1;}
        q++;  p++;  d--; s--;
    }
        targ = T_INT;
}

void fun_LLen(void) {
    void *ptr1 = NULL;
    int64_t *dest=NULL;
    getargs(&ep, 1, ",");
    if(argc != 1)error("Argument count");
    ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
    if(VREC(VarIndex)->type & T_INT) {
        if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
        if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) {		// Not an array
            error("Argument 1 must be integer array");
        }
        dest = (long long int *)ptr1;
    } else error("Argument 1 must be integer array");
    iret=dest[0];
    targ = T_INT;
}
#endif

// (the clock: the H743's RTC and the DS3231, UTC inside and local time through OPTION TIMEZONE, is Clock.c's:
// copy_clock, ClockStart, ClockSetLocal and the rest)

// this is invoked as a command (ie, date$ = "6/7/2010")
// search through the line looking for the equals sign and step over it,
// evaluate the rest of the command, split it up and save in the system counters
void cmd_date(void) {
	char *arg;
	int dd, mm, yy;
	while(*cmdline && tokenfunction(*cmdline) != op_equal) cmdline++;
	if(!*cmdline) error("Syntax");
	++cmdline;
	arg = getCstring(cmdline);
	{
		getargs(&arg, 5, "-/");										// this is a macro and must be the first executable stmt in a block
		if(argc != 5) error("Syntax");
		dd = atoi(argv[0]);
		mm = atoi(argv[2]);
		yy = atoi(argv[4]);
		if(dd > 1000 && PicoFlavour() != PICO_NONE) {               // the PicoMite's: the year may be first
			int t = dd;
			dd = yy;
			yy = t;
		}
		if(yy >= 0 && yy < 100) yy += 2000;
	    //check year
	    if(yy>=2000 && yy<=2099)                                       // (the RTC and the DS3231 hold 2000 to 2099)
	    {
	        //check month
	        if(mm>=1 && mm<=12)
	        {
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
	                error("Day is invalid");
	        }
	        else
	        {
	            error("Month is not valid");
	        }
	    }
	    else
	    {
	        error("Year is not valid");
	    }

		RtcGetTime();                                               // the time of day as it is now, which goes back with the new date
		ClockSetLocal(yy, mm, dd, hour, minute, second, RtcSubTicks * 15625 / 64);  // (local time: Clock.c; the DS3231 too with OPTION
		                                                            // DS3231 ON; the fraction of the second kept, in microseconds)
	}
}

// this is invoked as a function
void fun_date(void) {
    sret = GetTempStrMemory();                                    // this will last for the life of the command
	if(Option.RTCinstalled==0) RtcGetTime();                        // the local date (Clock.c),
	else DS3231GetTime();                                           // from the DS3231 itself with OPTION DS3231 ON
	IntToStrPad(sret, day, '0', 2, 10);
	sret[2] = '-'; IntToStrPad(sret + 3, month, '0', 2, 10);
	sret[5] = '-'; IntToStr(sret + 6, year, 10);
	CtoM(sret);
    targ = T_STR;
}

// this is invoked as a function
void fun_day(void) {
    char *arg;
    struct tm  *tm;
    struct tm tma;
    tm=&tma;
    time_t time_of_day;
    int i;
    int d, m, y;
    if(!checkstring(ep, "NOW"))
    {
        arg = getCstring(ep);
        getargs(&arg, 5, "-/");										// this is a macro and must be the first executable stmt in a block
        if(!(argc == 5))error("Syntax");
        d = atoi(argv[0]);
        m = atoi(argv[2]);
        y = atoi(argv[4]);
		if(d>1000){
			int tmp=d;
			d=y;
			y=tmp;
		}
        if(y >= 0 && y < 100) y += 2000;
        if(d < 1 || d > 31 || m < 1 || m > 12 || y < 1902 || y > 2999) error("Invalid date");
        tm->tm_year = y - 1900;
        tm->tm_mon = m - 1;
        tm->tm_mday = d;
        tm->tm_hour = 0;
        tm->tm_min = 0;
        tm->tm_sec = 0;
        time_of_day = timegm(tm);
        tm=gmtime(&time_of_day);
        if(tm->tm_mday != d || tm->tm_mon != m - 1) error("Invalid date");   // (31-02 was the 3rd of March's)
        i=tm->tm_wday;
        if(i==0)i=7;
        sret = GetTempStrMemory();                                  // (after the argument, which changes sret)
    	strcpy(sret,daystrings[i]);
    } else {
        RtcGetTime();									// disable the timer interrupt to prevent any conflicts while updating
        sret = GetTempStrMemory();
    	strcpy(sret,daystrings[day_of_week]);
    }
    CtoM(sret);
    targ = T_STR;
}

// this is invoked as a command (ie, time$ = "6:10:45")
// search through the line looking for the equals sign and step over it,
// evaluate the rest of the command, split it up and save in the system counters
void cmd_time(void) {
	char *arg;
	int h = 0;
	int m = 0;
	int s = 0;
    MMFLOAT f;
    long long int i64;
    char *ss;
    int t=0;
    int offset;
	while(*cmdline && tokenfunction(*cmdline) != op_equal) cmdline++;
	if(!*cmdline) error("Syntax");
	++cmdline;
    evaluate(cmdline, &f, &i64, &ss, &t, false);
	if(t & T_STR){
		arg = GetTempStrMemory();                                   // (the value above: evaluated again here, a FUNCTION in it
		Mstrcpy(arg, ss);                                           // was called twice)
		MtoC(arg);
		{
			getargs(&arg, 5, ":");								// this is a macro and must be the first executable stmt in a block
			if(argc%2 == 0) error("Syntax");
			h = atoi(argv[0]);
			if(argc >= 3) m = atoi(argv[2]);
			if(argc == 5) s = atoi(argv[4]);
			if(h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) error("Invalid time");
			RtcGetTime();                                           // the date as it is now, which goes back with the new time
			SecondsTimer = 0;
			ClockSetLocal(year, month, day, h, m, s, 0);            // (local time: Clock.c; the DS3231 too with OPTION DS3231 ON)
	    }
	} else {
		long long utc;
		offset=(t & T_INT) ? i64 : FloatToInt64(f);                 // TIME$ = n: the clock moved by n seconds (across midnight
		utc = ClockUTC() + offset;                                  // the date changes too); 2000 to 2099 is what it holds
		if(utc < 946684800LL || utc > 4102444799LL) error("Invalid time");
		SecondsTimer = 0;
		ClockSetUTC(utc, -1);                                       // the new second starts now, as TIME$ = "hh:mm:ss"'s does:
		                                                            // TIME$ = 0 at a pulse from outside lines the clock up
		                                                            // with it (the PicoMite's 4a506b0). For some hours of 9
		                                                            // December 2026 the fraction was kept here
	}
}




// OPTION MILLISECONDS: ON until it is turned off or the CMM2 restarts, as the PicoMite's optionfulltime. It was
// Option.fulltime, which went to flash with the next OPTION that saved the options, outlived a power cycle and was
// never shown by OPTION LIST (15 Dec 2026, Peter)
static char OptionMilliseconds = false;

// this is invoked as a function
void fun_time(void) {
	sret = GetTempStrMemory();									// this will last for the life of the command
	if(OptionMilliseconds || Option.RTCinstalled==0) RtcGetTime();     // the local time (Clock.c),
	else DS3231GetTime();                                           // from the DS3231 itself with OPTION DS3231 ON
	IntToStrPad(sret, hour, '0', 2, 10);
	sret[2] = ':'; IntToStrPad(sret + 3, minute, '0', 2, 10);
	sret[5] = ':'; IntToStrPad(sret + 6, second, '0', 2, 10);
	if(OptionMilliseconds){
		sret[8] = '.'; IntToStrPad(sret + 9, milliseconds, '0', 3, 10);
	}
	CtoM(sret);
    targ = T_STR;
}



void cmd_ireturn(void){
  if(InterruptReturn == NULL) error("Not in interrupt");
  checkend(cmdline);
  nextstmt = InterruptReturn;
  if(LocalIndex)    ClearVars(LocalIndex--);                        // delete any local variables
    TempMemoryIsChanged = true;                                     // signal that temporary memory should be checked
    InterruptReturn = NULL;
    if(DelayedDrawKeyboard) {
        DelayedDrawKeyboard = false;
        DrawKeyboard(1);                                            // the pop-up GUI keyboard should be drawn AFTER the pen down interrupt
    }
    if(DelayedDrawFmtBox) {
        DelayedDrawFmtBox = false;
        DrawFmtBox(1);                                              // the pop-up GUI keyboard should be drawn AFTER the pen down interrupt
    }
    if(DelayedDrawListbox) {
        DelayedDrawListbox = false;
        DrawListBoxPopup(1);                                        // the pop-up listbox should be drawn AFTER the pen down interrupt
    }
    // the caller's error state again; a count gains one when this statement will use one up on completion (in
    // the loop of ON ERROR SKIP, not a FUNCTION's deeper one), as the statements of the handler did not
    ErrorSkipDepth = SaveErrorSkipDepth;
    OptionErrorSkip = SaveOptionErrorSkip;
    if(OptionErrorSkip > 0 && OptionErrorSkip < 100000 && ExecDepth <= ErrorSkipDepth) OptionErrorSkip++;
    strcpy(ErrMsgWritable(), SaveMMErrMsg);                         // (not onto a constant: Commands.c)
    MMerrno = SaveMMerrno;
    MMerrline = SaveMMerrline;
    IntSignal();                                                    // scan once more: another interrupt may have become due meanwhile (S1c)
    if(ThreadCount) ThreadIntDone();                                // (a routine handed out of turn: back to the thread it cut)
}


// set up the tick interrupt
void cmd_settick(void){
    int period;
    int irq=0;;
    char s[STRINGSIZE];
    char *tp = checkstring(cmdline, "FAST");                         // SETTICK FAST frequency, target: TIM13 (MM_Custom.c;
    if(tp && *tp != ',') {                                          // no command reached it before), not a variable FAST
        cmd_fasttick(tp);
        return;
    }
    getargs(&cmdline, 5, ",");
    strcpy(s,argv[0]);
    if(!(argc == 3 || argc == 5)) error("Argument count");
    if(argc == 5) irq = getint(argv[4], 1, NBRSETTICKS) - 1;
    if(checkstring(argv[0],"PAUSE")){
        TickActive[irq]=0;
        return;
    } else if(checkstring(argv[0],"RESUME")){
        TickActive[irq]=1;
        return;
    } else period = getint(argv[0], 0, INT_MAX);                       // (-1 was a typo for 0: the PicoMite's ed4ddbc)
    if(period == 0) {
        TickInt[irq] = NULL;                                        // turn off the interrupt
    } else {
        TickInt[irq] = GetIntAddress(argv[2]);                      // get a pointer to the interrupt routine
        TickPeriod[irq] = period;                                   // (after it: with an error in the name nothing is changed)
        TickTimer[irq] = 0;                                         // set the timer running
        TickActive[irq]=1;

    }
}


char PathDrive(const char *p);
bool usb_msc_is_mounted(void);
void DriveCurrent(void);
void OPTSIZE cmd_option(void) {
	char *tp;
	extern int WebOption(char *cmdline);                            // OPTION WIFI, TCP SERVER PORT, UDP SERVER PORT, TELNET
	if(WebOption(cmdline)) return;                                  // CONSOLE, TFTP, WEB MESSAGES (Src/net/WebMite_cmm2.c)
	if(ZoneOption(cmdline)) return;                                 // OPTION TIMEZONE (Zone.c; its values to Clock.c's ZoneApply)

	tp = checkstring(cmdline, "LOCAL VARIABLES");                  // the PicoMite's local region size: a no-op here, where the
	if(tp) {                                                        // region is larger than any it sets (Peter, 17 Oct)
		getint(tp, 1, 100000);
		return;
	}
	tp = checkstring(cmdline, "SCREEN KEYBOARD");                  // the PicoMite's on-screen keyboard (OSK.c): n % of the screen,
	if(tp) {                                                        // 0 none, [, M] its modifiers held by a finger (Peter, 27 Oct)
        /* Option.VRes_reserved is the stored value; OptionVResreserved is
           the runtime working copy used by the editor / prompt. Keep both
           in sync so the new value takes effect immediately and survives
           a reboot. */
		getargs(&tp, 3, ",");
		if(argc < 1) error("Argument count");
        Option.VRes_reserved = getint(argv[0], 0, 50);
        if(!CurrentLinePtr) {                                       // at the prompt the strip at once (none in MODE n,1: Peter, 27
            OptionVResreserved = VideoColour == 1 ? 0 : Option.VRes_reserved;   // Oct 2026), and the console's rows; in a
            if(gui_font) SetFont(gui_font);                         // program the keyboard and its strip come with KEYBOARD ON
        }
        Option.Multi = 0;
        if (argc == 3 && toupper(*argv[2]) == 'M')
            Option.Multi = true;
        SaveOptions(1);
		return;
	}
	tp = checkstring(cmdline, "LOGGING");                          // the PicoMite's: each error message added to A:/log.txt
	if(tp) {                                                        // (error(), LogError in FileIO.c); off when a program runs, and
		if(checkstring(tp, "ON")) { OptionLogging = 1; return; }    // not saved
		if(checkstring(tp, "OFF")) { OptionLogging = 0; return; }
		error("Syntax");
	}
	tp = checkstring(cmdline, "NOCHECK");                          // the PicoMite's: no Ctrl-C or interrupt checks between
	if(tp) {                                                        // statements, for speed. Here those checks run only when
		if(!checkstring(tp, "ON") && !checkstring(tp, "OFF")) error("Syntax");   // something is waiting (a flag), so it is
		return;                                                     // accepted and does nothing: Ctrl-C still stops a program
	}
	if(checkstring(cmdline, "TRACECACHE") || checkstring(cmdline, "CACHE SUB") || checkstring(cmdline, "CACHE DEBUG"))
		return;                                                     // the PicoMite's trace cache (gone there in c50b6bc, where
		                                                            // these are now errors): accepted and ignored, for the
		                                                            // programs written for it (Elite; Peter, 17 Oct)
	tp = checkstring(cmdline, "SYMBOLS");
	if(tp) {                                                        // OPTION SYMBOLS OFF at the top of a program: accepted where the
                                                                    // PicoMite accepts it, and a no-op here (SymFindOff in Symbols.c);
                                                                    // it is only checked for where it is
#ifdef SYMBOLS_TEST_SWITCH
		if(CurrentLinePtr == NULL) {                                // the testing switch (Configuration.h): programs saved from now on
			if(checkstring(tp, "ON")) SymEnabled = true;            // as symbols or as text
			else if(checkstring(tp, "OFF")) SymEnabled = false;
			else error("Syntax");
			return;
		}
#endif
		if(!checkstring(tp, "OFF")) error("Syntax");
		if(CurrentLinePtr == NULL) error("Invalid at command prompt");
		if(CurrentLinePtr != SymOffLine) error("Must be at the top of the program");
		return;
	}
	tp = checkstring(cmdline, "BASE");
	if(tp) {
		if(DimUsed) error("Must be before DIM or LOCAL");
		OptionBase = getint(tp, 0, 1);
		return;
	}

	tp = checkstring(cmdline, "ESCAPE");
	    if(tp) {
	        if(checkstring(tp, "OFF")) OptionEscape = false;        // (it could only be turned on: Gerry's b14)
	        else OptionEscape = true;
	        return;
	}

	tp = checkstring(cmdline, "EXPLICIT");
	if(tp) {
//        if(varcnt != 0) error("Variables already defined");
		OptionExplicit = true;
		return;
	}

    // OPTION DEFAULT COLOURS fc [, bc]: the PicoMite's, a name of its 16 colours each (bc black if it is left out), kept
    // with the options and used at once; MODE keeps them (ltdc.c)
    if((tp = checkstring(cmdline, "DEFAULT COLOURS")) != NULL || (tp = checkstring(cmdline, "DEFAULT COLORS")) != NULL) {
        int c[2] = {15, 0};
        getargs(&tp, 3, ",");
        if(argc != 1 && argc != 3) error("Syntax");
        for(int a = 0; a < argc; a += 2) {
            int n = 0;
            while(n < 16 && !checkstring(argv[a], (char *)DefColourName[n])) n++;
            if(n == 16) error("Invalid colour: $", argv[a]);
            c[a / 2] = n;
        }
        if(c[0] == c[1]) error("Foreground and Background colours are the same");
        Option.DefaultFC = DefColour(c[0]);
        Option.DefaultBC = DefColour(c[1]);
        SaveOptions(1);
        PromptFC = Option.DefaultFC;
        PromptBC = Option.DefaultBC;
        ResetDisplay();
        ClearScreen(gui_bcolour);
        CurrentX = CurrentY = 0;
        return;
    }

    tp = checkstring(cmdline, "DEFAULT");
	if(tp) {
		SymBindGlobalsChanged();                                    // what an unsuffixed name may bind to (Symbols.h)
		if(checkstring(tp, "INTEGER"))	{ DefaultType = T_INT; 	return; }
		if(checkstring(tp, "FLOAT"))	{ DefaultType = T_NBR; 	return; }
		if(checkstring(tp, "STRING"))	{ DefaultType = T_STR; 	return; }
		if(checkstring(tp, "NONE"))	    { DefaultType = T_NOTYPE; 	return; }
	}

    tp = checkstring(cmdline, "F11");
	if(tp) {
		char p[STRINGSIZE];
		strcpy(p,getCstring(tp));
		if(strlen(p)>=sizeof(Option.F11Key))error("Maximum 63 characters");
		else strcpy((char *)Option.F11Key, p);
		SaveOptions(1);
		strcpy(FunKey[10],(char *)Option.F11Key);
		return;
	}
    tp = checkstring(cmdline, "F12");
	if(tp) {
		char p[STRINGSIZE];
		strcpy(p,getCstring(tp));
		if(strlen(p)>=sizeof(Option.F12Key))error("Maximum 63 characters");
		else strcpy((char *)Option.F12Key, p);
		SaveOptions(1);
		strcpy(FunKey[11],(char *)Option.F12Key);
		return;
	}
	{                                                               // F15, F16, F19, F20: Shift-F3, F4, F7, F8 (Gerry's b14); F1
		static const char *const fkn[] = {"F15", "F16", "F19", "F20", "F1", "F5", "F6", "F7", "F8", "F9"};   // and F5 to F9,
		volatile uint8_t *fkk[] = {Option.F15Key, Option.F16Key, Option.F19Key, Option.F20Key,              // the PicoMite's
		                           Option.F1Key, Option.F5Key, Option.F6Key, Option.F7Key, Option.F8Key, Option.F9Key};
		for(int k = 0; k < 10; k++) {
			if((tp = checkstring(cmdline, (char *)fkn[k]))) {
				char p[STRINGSIZE];
				strcpy(p,getCstring(tp));
				if(strlen(p)>=sizeof(Option.F15Key))error("Maximum 63 characters");
				strcpy((char *)fkk[k], p);
				SaveOptions(1);
				return;
			}
		}
	}

    tp = checkstring(cmdline, "SEARCH PATH");
	if(tp) {
		char p[STRINGSIZE];
		if(checkstring(tp, "DISABLE"))	mymemset((char *)Option.path,0,sizeof(Option.path));
		else {
			strcpy(p,getCstring(tp));
			if(strlen(p)>=sizeof(Option.path))error("Maximum 127 characters");
			else {
				if(p[0]!='/')error("Path must start and end with /");
				if(p[strlen(p)-1]!='/')error("Path must start and end with /");
				strcpy((char *)Option.path, p);
			}
		}
		SaveOptions(1);
		return;
	}

	tp = checkstring(cmdline, "PRINTSCREEN");
	if(tp) {                                                        // the PicoMite's (25 Oct 2026)
		char *fp = checkstring(tp, "FORMAT");
		if(fp) {                                                    // permanent: the file Print Screen and Ctrl-\ save, a PNG
			int bmp = checkstring(fp, "BMP") != NULL;               // (SAVE PNG, the CMM2's default) or a BMP (SAVE IMAGE)
			if(!bmp && !checkstring(fp, "PNG")) error("Syntax");
			if((Option.PrintScreenFormat == 1) != bmp) {
				Option.PrintScreenFormat = bmp ? 1 : 0;
				SaveOptions(1);
			}
			return;
		}
		// temporary: while a program runs, Print Screen and Ctrl-\ save the screen too (Console.c); off at RUN and at the prompt
		if(checkstring(tp, "ON")) PrintScreenOn = 1;
		else if(checkstring(tp, "OFF")) PrintScreenOn = PrintScreenPending = 0;
		else error("Syntax");
		return;
	}

	tp = checkstring(cmdline, "CRLF");
	if(tp) {
	   	if(CurrentLinePtr==NULL) error("Only valid in a program");
		if(checkstring(tp, "CRLF"))	{ sendCRLF = 3; 	return; }
		if(checkstring(tp, "CR"))	{ sendCRLF = 2; 	return; }
		if(checkstring(tp, "LF"))	{ sendCRLF = 1; 	return; }
	}

	tp = checkstring(cmdline, "BREAK");
	if(tp) {
		BreakKey = getinteger(tp);
		return;
	}
    tp = checkstring(cmdline, "MILLISECONDS");
	if(tp) {
		if(checkstring(tp, "ON"))		{ OptionMilliseconds = true; return; }
		if(checkstring(tp, "OFF"))		{ OptionMilliseconds = false; return;  }
	}

    tp = checkstring(cmdline, "LEGACY");
	if(tp) {
	   	if(PicoFlavour() != PICO_NONE) {                             // the PicoMite's: in any mode, and at the prompt; the
	   		if(checkstring(tp, "ON")) {                              // colours 0 to 15; the fonts stay
	   			memcpy(colourmap, PicoCMM1, sizeof(colourmap));
	   			CMM1 = true;
	   			return;
	   		}
	   		if(checkstring(tp, "OFF")) {
	   			CMM1 = false;
	   			return;
	   		}
	   		error("Syntax");
	   	}
	   	if(CurrentLinePtr==NULL) error("Only valid in a program");
	   	if(VideoColour!=8)error("Display must be in 8-bit mode for legacy use");
		if(checkstring(tp, "ON"))		{
			FontTable[0]=(unsigned char *)CMMfontZero;
			FontTable[1]=(unsigned char *)CMMfontOne;
			FontTable[2]=(unsigned char *)CMMfontTwo;
			colourmap[0]=CLUT[0];
			colourmap[1]=CLUT[3];
			colourmap[2]=CLUT[28];
			colourmap[3]=CLUT[31];
			colourmap[4]=CLUT[224];
			colourmap[5]=CLUT[227];
			colourmap[6]=CLUT[252];
			colourmap[7]=CLUT[255];
			CMM1 = true;
			return;
		}
		if(checkstring(tp, "OFF"))		{
			FontTable[0]=(unsigned char *)font1;
			FontTable[1]=(unsigned char *)Misc_12x20_LE;
			FontTable[2]=(unsigned char *)Hom_16x24_LE;
			CMM1 = false;
			return;
		}
	}

	tp = checkstring(cmdline, "AUTORUN");                           // OPTION AUTORUN ON | OFF | n [, NORESET]: n, the PicoMite's, is
	if(tp) {                                                        // flash slot n's program (FLASH RUN n at power-up: main.c), 0
		int a;                                                      // OFF; NORESET is kept and listed (flash.h)
		getargs(&tp, 3, ",");
		if(argc != 1 && argc != 3) error("Argument count");
		if(checkstring(argv[0], "ON")) a = 1;
		else if(checkstring(argv[0], "OFF")) a = 0;
		else if((a = getint(argv[0], 0, MAXFLASHSLOTS))) a += AUTORUN_SLOT;
		if(argc == 3) {
			if(!checkstring(argv[2], "NORESET")) error("Syntax");
			if(a) a |= AUTORUN_NORESET;
		}
		Option.Autorun = a;
		SaveOptions(1);
		return;
	}
	tp = checkstring(cmdline, "STATUS");
	if(tp) {
    	if(CurrentLinePtr) error("Invalid in a program");
		if(checkstring(tp, "ON")){
			if(Option.showstatus == true)return;
	    	ShowCursor(false);
			Option.showstatus = true;
			SaveOptions(1);
			cleanend();
			return;
		}
		if(checkstring(tp, "OFF"))		{
		    if((OptionConsole & 2) && !CurrentLinePtr) {                 // if we are at the command prompt on the LCD
		    	ShowCursor(false);
		    	int lastx=CurrentX,lasty=CurrentY;
		    	char buff[255];
		    	int i;
		    	for(i=0;i<Option.Width;i++)buff[i]=' ';
		    	GUIPrintString(0, ConsoleVRes()-gui_font_height-1, gui_font, JUSTIFY_LEFT, JUSTIFY_TOP, ORIENT_NORMAL, BROWN, BLACK, buff);
		    	CurrentY=lasty;
		    	CurrentX=lastx;
		    }
			Option.showstatus = false;
			SaveOptions(1);
			return;
		}
		error("Syntax");
	}

	tp = checkstring(cmdline, "CASE");
	if(tp) {
		if(checkstring(tp, "LOWER"))	{ Option.Listcase = CONFIG_LOWER; SaveOptions(1); return; }
		if(checkstring(tp, "UPPER"))	{ Option.Listcase = CONFIG_UPPER; SaveOptions(1); return; }
		if(checkstring(tp, "TITLE"))	{ Option.Listcase = CONFIG_TITLE; SaveOptions(1); return; }
	}
	tp = checkstring(cmdline, "ANGLE");
	if(tp) {
		if(checkstring(tp, "DEGREES"))	{ optionangle=RADCONV; return; }
		if(checkstring(tp, "RADIANS"))	{ optionangle=1.0; return; }
	}
	tp = checkstring(cmdline, "Y_AXIS");
	if(tp) {
	   	if(CurrentLinePtr==NULL) error("Only valid in a program");
		if(checkstring(tp, "UP"))	{ optiony=1; return; }
		if(checkstring(tp, "DOWN"))	{ optiony=0; return; }
	}


    tp = checkstring(cmdline, "TAB");
	if(tp) {
		if(checkstring(tp, "2"))		{ Option.Tab = 2; SaveOptions(1); return; }
		if(checkstring(tp, "3"))		{ Option.Tab = 3; SaveOptions(1); return; }
		if(checkstring(tp, "4"))		{ Option.Tab = 4; SaveOptions(1); return; }
		if(checkstring(tp, "8"))		{ Option.Tab = 8; SaveOptions(1); return; }
		if(checkstring(tp, "10"))		{ Option.Tab = 10; SaveOptions(1); return; }
	}
    tp = checkstring(cmdline, "BAUDRATE");
	if(tp) {
    	if(CurrentLinePtr) error("Invalid in a program");
    	ShortScroll=Option.showstatus;
        int i;
		i = getinteger(tp);
        if(i > PeripheralBusSpeed/17) error("Baud rate too high");
        if(i < 100) error("Number out of bounds");
        Option.Baudrate = i;
        SaveOptions(1);
        MMPrintString("Restart to activate");                // set the console baud rate
		return;
	}
    tp = checkstring(cmdline, "VCC");
	if(tp) {
        MMFLOAT f;
		f = getnumber(tp);
        if(f > 3.6) error("VCC too high");
        if(f < 1.8) error("VCC too low");
        VCC=f;
		return;
	}

	tp = checkstring(cmdline, "PIN");
	if(tp) {
    	int i;
		i = getint(tp, 0, 99999999);
        Option.PIN = i;
        SaveOptions(1);
		return;
	}


    tp = checkstring(cmdline, "COLOURCODE");
    if(tp == NULL) tp = checkstring(cmdline, "COLORCODE");
	if(tp) {
		if(checkstring(tp, "ON"))		{ Option.colourmode = 1; SaveOptions(1); return; }
		if(checkstring(tp, "OFF"))		{ Option.colourmode = 0; SaveOptions(1); return;  }
		if(checkstring(tp, "REVERSE"))		{ Option.colourmode = -1; SaveOptions(1); return;  }
	}

	OtherOptions();
}
void cmd_JumpToBootloader(void){
    if(G3Hardware) {                                        // a G3's HDMI chip reset (PG3 low 20 ms): the soft reset lets
        MS7210_ResetStart();                                // PG3 float, the pull-up releases it, and it waits idle, no
        MM_Delay(20);                                       // HDMI out, while ST's bootloader runs (main's jump comes
    }                                                       // before anything knows a G3 from a G1: MS7210.c)
    _excep_code = RESTART_BOOT0;                            // otherwise do an automatic reset
	while(ConsoleTxBufTail != ConsoleTxBufHead);
	MM_Delay(10);
    SoftReset();                                                // this will restart the processor

}

void JumpToBootloader(void)
{
  uint32_t i=0;
  void (*SysMemBootJump)(void);

  /* Set the address of the entry point to bootloader */
     volatile uint32_t BootAddr = 0x1FF09800;
  /* Disable all interrupts */
     __disable_irq();

  /* Disable Systick timer */
     SysTick->CTRL = 0;

  /* Set the clock to the default state */
     HAL_RCC_DeInit();

  /* Clear Interrupt Enable Register & Interrupt Pending Register */
     for (i=0;i<5;i++)
     {
	  NVIC->ICER[i]=0xFFFFFFFF;
	  NVIC->ICPR[i]=0xFFFFFFFF;
     }
  /* Re-enable all interrupts */
     __enable_irq();

  /* Set up the jump to booloader address + 4 */
     SysMemBootJump = (void (*)(void)) (*((uint32_t *) ((BootAddr + 4))));

  /* Set the main stack pointer to the bootloader stack */
     __set_MSP(*(uint32_t *)BootAddr);

  /* Call the function to jump to bootloader location */
     SysMemBootJump();
  /* Jump is done successfully */
     while (1)
     {
      /* Code should never reach this loop */
     }
}

#define STM32_UUID       ((uint8_t*)0x1FF1E800)
// board SN 48 bit
static inline uint64_t mix(uint64_t h)
{
    h ^= h >> 23;
    h *= 0x2127599bf4325c37ULL;
    h ^= h >> 47;
    //
    return h;
}

uint64_t fastHash64(const void * buf, size_t len, uint64_t seed)
{
    const uint64_t m = 0x880355f21e6d1965ULL;   //Always as unsigned long long
    const uint64_t * pos = (const uint64_t*)buf;
    const uint64_t * end = pos + (len / 8);
    const unsigned char * pos2;
    uint64_t h = seed ^ (len * m);
    uint64_t v;

    while(pos != end)
    {
        v  = *pos++;
        h ^= mix(v);
        h *= m;
    }

    pos2 = (const unsigned char*)pos;
    v = 0;

    switch(len & 7)
    {
        case 7: v ^= (uint64_t)pos2[6] << 48;
        case 6: v ^= (uint64_t)pos2[5] << 40;
        case 5: v ^= (uint64_t)pos2[4] << 32;
        case 4: v ^= (uint64_t)pos2[3] << 24;
        case 3: v ^= (uint64_t)pos2[2] << 16;
        case 2: v ^= (uint64_t)pos2[1] << 8;
        case 1: v ^= (uint64_t)pos2[0];
                h ^= mix(v);
                h *= m;
    }

    return mix(h);
}

int64_t getBoardSerial(void)
{
  uint64_t hash = fastHash64(STM32_UUID, 12, 1234554321) & 0xFFFFFFFFFFFF;
  return hash;
}


// function (which looks like a pre defined variable) to return the type of platform
void fun_device(void){
	sret = GetTempStrMemory();									// this will last for the life of the command
    if(PicoDeviceName()) strcpy(sret, PicoDeviceName());           // (OPTION PICOMITE: the PicoMite's name, for a program
    else strcpy(sret, (G1Hardware ? "Colour Maximite 2" : G3Hardware ? "Colour Maximite 2 G3" : "Colour Maximite 2 G2"));   // that configures itself by it)
    CtoM(sret);
    targ = T_STR;
}
#define RoundUptoPage(a)     ((((uint64_t)a) + (uint64_t)(128*1024 - 1)) & (uint64_t)(~(128*1024 - 1)))// round up to the nearest whole integer

extern char WAVfilename[];
extern volatile int audiofinished;
void OPTSIZE fun_info(void){
	char *tp;
	sret = GetTempStrMemory();									// this will last for the life of the command
	char rettype='S';
	extern int WebInfo(char *ep);                                   // IP ADDRESS, WIFI STATUS, TCP REQUEST n, OPTION SSID ...
	if(WebInfo(ep)) return;                                         // (the PicoMite's network: Src/net/WebMite_cmm2.c)
	tp=checkstring(ep, "PIN");
	if(tp){
		int pin;
		if(PinArgGP(tp, &pin) < 0 && (pin < 1 || pin > NBRPINS)) error("% is invalid (valid is % to %)", pin, 1, NBRPINS);
		sret = GetTempStrMemory();                                  // (the argument has changed it)
		if(IsInvalidPin(pin))strcpy(sret,"Invalid");                // (and a GP name with no pin here)
		else if(ExtCurrentConfig[pin] >= EXT_COM_RESERVED)strcpy(sret,"Reserved");   // (100 up: a bit test took a period,
		                                                            // counting or interrupt input for one)
		else if(ExtCurrentConfig[pin]) strcpy(sret,"In Use");
		else strcpy(sret,"Unused");
		CtoM(sret);
		targ=T_STR;
		return;
	}
	tp=checkstring(ep, "PINNO");                                    // the pin a GP name is (External.c)
	if(tp){
		iret = GetPinArg(tp);
		targ=T_INT;
		return;
	}
	if(checkstring(ep, "MAX GP")){                                  // the highest GP: OPTION PICOMITE's PicoMite's, else ours
		iret = PicoMaxGP();
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "FLASH ADDRESS");                            // an image slot's (ImageSlots.c: the PicoMite's)
	if(tp){
		iret = (int64_t)(uint32_t)ImageSlotAddress(getint(tp, 1, MAXIMAGESLOTS));
		targ=T_INT;
		return;
	}
	if((tp = checkstring(ep, "FLASH"))){                            // the slot whose program is running, 0 for none: a RAM
		checkend(tp);                                               // (not FLASH ADRESS 1, which gave the slot: as the PicoMite's)
		iret = FlashLoad > MAXFLASHSLOTS ? FlashLoad - MAXFLASHSLOTS : FlashLoad;   // slot's own number, as the PicoMite's (ImageSlots.c)
		targ=T_INT;
		return;
	}
	if(checkstring(ep, "WRITEBUFF")){                               // the PicoMite's buffer being drawn into: here the write page's
		iret = (int64_t)GetPageAddress(WritePage);
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "USB VID");                                 // the PicoMite's: a USB slot's device, by its vendor and product
	if(tp){
		iret = HID[getint(tp, 1, HID_SLOTS) - 1].vid;
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "USB PID");
	if(tp){
		iret = HID[getint(tp, 1, HID_SLOTS) - 1].pid;
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "USB");                                     // MM.INFO(USB n): the type of the device in USB slot n (1 a
	if(tp){                                                         // keyboard, 2 a mouse, 128 up a gamepad, 0 none), and n = 0
		int n = getint(tp, 0, HID_SLOTS), t;                        // the number of devices: the PicoMite's, which programs use to
		if(n == 0) {                                                // find the mouse (MMbg). The CMM2's own pad types are given as
			iret = 0;                                               // the PicoMite's: its X-input pad (134) as
			for(int i = 0; i < HID_SLOTS; i++) if(HID[i].Device_type) iret++;   // XBOX, 131
		} else {
			t = HID[n - 1].Device_type;
			iret = t == GAMEPAD_XINPUT ? GAMEPAD_XBOX : t;
		}
		targ=T_INT;
		return;
	}
	if(checkstring(ep, "DISPLAY")){                                 // the video mode's number, so a program can tell a VGA or HDMI
		iret = PicoActive ? PicoModeNow : VideoMode;                // screen from an LCD panel (Peter, 23 Oct 2026); in a PicoMite
		targ=T_INT;                                                 // mode (OPTION PICOMITE) the PicoMite's, as LCDPANEL's
		return;
	}
	if(checkstring(ep, "TILE HEIGHT")){                             // MODE n,1's tiles (Mono.c): the PicoMite's
		iret = MonoTileH;
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "PAGE ADDRESS");
	if(tp){
		iret = (int64_t)((uint32_t)GetPageAddress(getint(tp, 0, LastPage)));
		targ=T_INT;
		return;
	}
    tp=checkstring(ep, "FONT ADDRESS");
		if(tp){
		iret=(int64_t)((uint32_t)FontTable[getint(tp,1,FONT_TABLE_SIZE)-1]);
		checkend(skipexpression(tp));                               // (FONT ADDRESS 1,2 was font 1: as the PicoMite's)
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "FONT POINTER");
		if(tp){
		iret=(int64_t)((uint32_t)&FontTable[getint(tp,1,FONT_TABLE_SIZE)-1]);
		checkend(skipexpression(tp));
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "FRAMEBUFFER");
	if(tp){
		iret = (int64_t)((uint32_t)PageTable[WPN].address);
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "SAMPLE PLAYING");
	if(tp){
		iret = (int64_t)((uint32_t)hxcmod_effectplaying(&mcontext,getint(tp, 1, NUMMAXSEFFECTS)-1));
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "UPTIME");
	if(tp){
        fret = (MMFLOAT)Getuptime()/1000000.0;
        targ = T_NBR;
		return;
	}
	tp=checkstring(ep, "FILESIZE");
	if(tp){
		char pp[FF_MAX_LFN] = {0};
		char q[FF_MAX_LFN]={0};
		static DIR djd;
		static FILINFO fnod;
		mymemset(&djd,0,sizeof(DIR));
		mymemset(&fnod,0,sizeof(FILINFO));
		char *p = getFstring(tp);
		if(p[strlen(p)-1]=='\\' || p[strlen(p)-1]=='/' || p[strlen(p)-1]==':')error("Invalid file specification");
		SplitPath(p, q, pp);                                        // (checked: copied unchecked before, #22)
		if(pp[0]==0)strcpy(pp,"*");
		if(!InitSDCard()) error((char *)FErrorMsg[20]);					// setup the SD card
		JoinPath(q, pp, q);                                         // (checked: #22)
		ErrorCheck(0);
//		if(strcmp(q,"/*")==0 || strcmp(q,"/A:")==0 || strcmp(q,"/a:")==0){ iret=-2; targ=T_INT; MMErrMsg = (char *)FErrorMsg[4]; return;}
		FSerror = f_stat(q, &fnod);
		int pico = PicoFlavour() != PICO_NONE;                      // (the PicoMite's: 0 for no file, and for a folder)
		if(FSerror != FR_OK){ iret=pico ? 0 : -1; targ=T_INT; MMErrMsg = (char *)FErrorMsg[4]; return;}
		if((fnod.fattrib & AM_DIR)){ iret=pico ? 0 : -2; targ=T_INT; MMErrMsg = (char *)FErrorMsg[4]; return;}
		iret=fnod.fsize;
		targ=T_INT;
		return;
	}
	tp=checkstring(ep, "EXISTS DIR");
	if(tp){
		int i;
	    char *p;
	    DIR dir;
	    char rp[STRINGSIZE],oldfilepath[STRINGSIZE];
	    p = strupr(getFstring(tp));  // get the directory name and convert to a standard C string
		targ=T_INT;                                                 // (after the name: a string function or a join in it sets targ, and the returns below kept that)
	    for(i=0;i<strlen(p);i++)if(p[i]=='\\')p[i]='/';  //allow backslash for the DOS oldies
	    if(strcmp(p,".")==0){iret=1;return;} //nothing to do
	    if(strlen(p)==0){iret=1;return;};//nothing to do
	    strcpy(oldfilepath,filepath); //save the path in case the change of directory fails
	    char drv = PathDrive(p);                                    // (A: or C:: FileIO.c)
	    if(drv == 'C' && !usb_msc_is_mounted()) { iret = 0; return; }
	    if(p[1]==':'){ //modify the requested path so that if the disk is specified the pathname is absolute and starts with /
	    	if(p[2]=='/')p+=2;
	    	else {
	    		p[1]='/';
	    		p++;
	    	}
	    }
	    // built, resolved and checked as CHDIR's (FileIO.c): it was the same unchecked code into filepath (#22)
	    if(!PathResolve(p, drv, rp)) { iret = 0; return; }
		strcpy(filepath,rp); // (for InitSDCard and f_opendir: oldfilepath is put back below)
	    if(!InitSDCard()) { //If no disk restore the old path and return
	    	strcpy(filepath,oldfilepath);
	    	DriveCurrent();
	    	iret = 0;                                               // (whatever was in it before: a function in the name sets it)
	    	return;
	    }
		FSerror = f_opendir(&dir, &filepath[2]); //finally change directory always using an absolute pathname
		if(FSerror != FR_OK)iret=0;
		else iret=1;
		targ=T_INT;
		strcpy(filepath,oldfilepath); //if it didn't work restore the original path
		DriveCurrent();                                             // (and the drive)
//		ErrorCheck(0); // error if the pathname was invalid
		return;
	}
	tp=checkstring(ep, "EXISTS FILE");
	if(tp){
		char pp[FF_MAX_LFN] = {0};
		char q[FF_MAX_LFN]={0};
		static DIR djd;
		static FILINFO fnod;
		mymemset(&djd,0,sizeof(DIR));
		mymemset(&fnod,0,sizeof(FILINFO));
		char *p = getFstring(tp);
//		if(p[strlen(p)-1]=='\\' || p[strlen(p)-1]=='/' || p[strlen(p)-1]==':')error("Invalid file specification");
		SplitPath(p, q, pp);                                        // (checked: copied unchecked before, #22)
		if(pp[0]==0)strcpy(pp,"*");
		if(!InitSDCard()) error((char *)FErrorMsg[20]);					// setup the SD card
		JoinPath(q, pp, q);                                         // (checked: #22)
		ErrorCheck(0);
//		if(strcmp(q,"/*")==0 || strcmp(q,"/A:")==0 || strcmp(q,"/a:")==0){ iret=-2; targ=T_INT; MMErrMsg = (char *)FErrorMsg[4]; return;}
		FSerror = f_stat(q, &fnod);
		if(FSerror != FR_OK){ iret=0; targ=T_INT; MMErrMsg = (char *)FErrorMsg[4]; return;}
		if((fnod.fattrib & AM_DIR)){ iret=PicoFlavour() != PICO_NONE ? -1 : 0; targ=T_INT; MMErrMsg = (char *)FErrorMsg[4]; return;}   // (-1: the PicoMite's)
		iret=1;
		targ=T_INT;
		return;
	}
	tp=checkstring(ep,"DIRECTORY");
	if(tp){
		strcpy(sret,filepath);
		if(sret[strlen(sret)-1]!='/')strcat(sret,"/");
		CtoM(sret);
	    targ=T_STR;
		return;
	}

	tp=checkstring(ep, "MODIFIED");
	if(tp){
	    char pp[FF_MAX_LFN] = {0};
	    char q[FF_MAX_LFN]={0};
	    static DIR djd;
	    static FILINFO fnod;
		mymemset(&djd,0,sizeof(DIR));
		mymemset(&fnod,0,sizeof(FILINFO));
		char *p = getFstring(tp);
		sret = GetTempStrMemory();                                  // (after the name, which sets sret if it is a function or a join: a missing file gave the name back, not "")
		if(p[strlen(p)-1]=='\\' || p[strlen(p)-1]=='/')p[strlen(p)-1]=0;
		SplitPath(p, q, pp);                                        // (checked: copied unchecked before, #22)
		if(pp[0]==0)strcpy(pp,"*");
		if(!InitSDCard()) error((char *)FErrorMsg[20]);					// setup the SD card
		JoinPath(q, pp, q);                                         // (checked: #22)
		ErrorCheck(0);
		FSerror = f_stat(q, &fnod);
		if(FSerror != FR_OK){ iret=-1; targ=T_STR; MMErrMsg = (char *)FErrorMsg[4]; return;}
//		if((fnod.fattrib & AM_DIR)){ iret=-2; targ=T_INT; MMErrMsg = (char *)FErrorMsg[4]; return;}
	    IntToStr(sret , ((fnod.fdate>>9)&0x7F)+1980, 10);
	    sret[4] = '-'; IntToStrPad(sret + 5, (fnod.fdate>>5)&0xF, '0', 2, 10);
	    sret[7] = '-'; IntToStrPad(sret + 8, fnod.fdate&0x1F, '0', 2, 10);
	    sret[10] = ' ';
	    IntToStrPad(sret+11, (fnod.ftime>>11)&0x1F, '0', 2, 10);
	    sret[13] = ':'; IntToStrPad(sret + 14, (fnod.ftime>>5)&0x3F, '0', 2, 10);
	    sret[16] = ':'; IntToStrPad(sret + 17, (fnod.ftime&0x1F)*2, '0', 2, 10);
		CtoM(sret);
	    targ=T_STR;
		return;
	}
	tp=checkstring(ep, "OPTION");
	if(tp){
		if(checkstring(tp, "TIMEZONE")){                            // as OPTION TIMEZONE takes it, "9.5, AU", or OFF (Zone.c)
			ZoneOptionText(sret);
		} else if(checkstring(tp, "ANGLE")){
			if(optionangle==1.0)strcpy(sret,"RADIANS");
			else strcpy(sret,"DEGREES");
		} else if(checkstring(tp, "Y_AXIS")){
			if(optiony==1)strcpy(sret,"UP");
			else strcpy(sret,"DOWN");
		} else if(checkstring(tp, "AUTORUN")){
			if(Option.Autorun == false)strcpy(sret,"Off");
			else if(AutorunSlot()) IntToStr(sret, AutorunSlot(), 10);   // (the slot, as the PicoMite means to)
			else strcpy(sret,"On");
		} else if(checkstring(tp, "CONSOLE PORT")){				// (before CONSOLE, which matched it)
			iret=Option.ConsolePort;
			targ=T_INT;
			return;
		} else if(checkstring(tp, "CONSOLE")){
			if(OptionConsole == 3)strcpy(sret,"Both");
			else if(OptionConsole == 2)strcpy(sret,"Screen");
			else if(OptionConsole == 0)strcpy(sret,"None");
			else strcpy(sret,"Serial");
		} else if(checkstring(tp, "EXPLICIT")){
			if(OptionExplicit == false)strcpy(sret,"Off");
			else strcpy(sret,"On");
		} else if(checkstring(tp, "LEGACY")){
			if(CMM1)strcpy(sret,"On");
			else strcpy(sret,"Off");
		} else if(checkstring(tp, "PROFILING")){
			if(Option.profile)strcpy(sret,"On");
			else strcpy(sret,"Off");
		} else if(checkstring(tp, "USBKEYBOARD")){
			strcpy(sret,(Option.USBKeyboard == NO_KEYBOARD ? "Disabled" : (char *)KBrdList[(int)Option.USBKeyboard]));
		} else if(checkstring(tp, "KEYBOARD")){                    // the PicoMite's: its name for the layout ("" for none, GR
			strcpy(sret, (char *)KBrdList[(int)Option.USBKeyboard]);   // for our DE)
			if(strcmp(sret, "DE") == 0) strcpy(sret, "GR");
		} else if(checkstring(tp, "AUDIO")){                       // the PicoMite's: how its audio is wired.  Here the DAC, which
			strcpy(sret, Option.audio_bluetooth ? "BLUETOOTH" : PicoIsPC3() ? "I2S" : PicoFlavour() != PICO_NONE ? "PWM" : "DAC");   // does what the
			                                                        // PicoMite's PWM audio does; or OPTION AUDIO BLUETOOTH's
		} else if(checkstring(tp, "WIDTH")){                       // the PicoMite's: the console's columns and rows
			iret=Option.Width;
			targ=T_INT;
			return;
		} else if(checkstring(tp, "HEIGHT")){
			iret=Option.Height;
			targ=T_INT;
			return;
		} else if(checkstring(tp, "DEFAULT")){
			if(DefaultType == T_INT)strcpy(sret,"Integer");
			else if(DefaultType == T_NBR)strcpy(sret,"Float");
			else if(DefaultType == T_STR)strcpy(sret,"String");
			else strcpy(sret,"None");
		} else if(checkstring(tp, "BASE")){
			if(OptionBase==1)iret=1;
			else iret=0;
			targ=T_INT;
			return;
		} else if(checkstring(tp, "MOUSE")){
			iret=Option.Mouse;
			targ=T_INT;
			return;
		} else if(checkstring(tp, "BREAK")){
			iret=BreakKey;
			targ=T_INT;
			return;
		} else if(PicoFlavour() != PICO_NONE && checkstring(tp, "AUTOREFRESH")) {
			strcpy(sret, "OFF");
		} else if(PicoFlavour() != PICO_NONE && checkstring(tp, "FLASH SIZE")) {
			iret=16 * 1024 * 1024;                                  // (a PC3's)
			targ=T_INT;
			return;
		} else error("Syntax");
		CtoM(sret);
	    targ=T_STR;
		return;
	}
	if(checkstring(ep, "CPUSPEED")){
		if(PicoFlavour() != PICO_NONE) IntToStr(sret, SystemCoreClock, 10);   // OPTION PICOMITE: a string, as the PicoMite's
		else {
			iret=SystemCoreClock;
			rettype='I';
		}
	} else if(checkstring(ep, "MODE")){
		fret = VideoMode+(VideoColour==1? 0.1: VideoColour==4? 0.4: (VideoColour==8? 0.8: (VideoColour==12? 0.12: (VideoColour==16 ? 0.16 : 0.32))));
	    rettype='N';
	} else if(checkstring(ep, "DEVICE")){
	    fun_device();
	    return;
	} else if(checkstring(ep, "UPTIME")){
		fret=(MMFLOAT)(ReadCoreTimer() + FastTimer)/(MMFLOAT)ticks_per_microsecond/1000000.0;
		rettype='N';
	} else if(checkstring(ep, "SEARCH PATH")){
	    strcpy(sret, (char *)Option.path);
	} else if(checkstring(ep, "LCDPANEL")){                       // the PicoMite's: on its VGA and HDMI builds "MODE1" to "MODE5",
	    strcpy(sret, "MODE");                                       // which programs test for "MODE" (a VGA or HDMI screen, not an
	    IntToStr(sret + 4, PicoActive ? PicoModeNow : VideoMode, 10);   // LCD panel: the chess programs). Here the CMM2's mode
	                                                                // number, or the PicoMite's under OPTION PICOMITE
	} else if(checkstring(ep, "PLATFORM")){                        // the PicoMite's OPTION PLATFORM name: "CMM2" here (Peter, 26
	    strcpy(sret, "CMM2");                                       // Oct)
	} else if(checkstring(ep, "SYSTEM I2C")){                      // the PicoMite's: what a PicoMite with no OPTION SYSTEM I2C says
	    strcpy(sret, PicoIsPC3() ? "I2C" : "");                     // (18 Oct: Picofrog); a PC3 has one, on the first I2C
	} else if(checkstring(ep, "VERSION")){
		//char *p;
	    //fret = (MMFLOAT)strtol(VERSION, &p, 10);
	    //fret += (MMFLOAT)strtol(p + 1, &p, 10) / (MMFLOAT)100.0;
	    //fret += (MMFLOAT)strtol(p + 1, &p, 10) / (MMFLOAT)10000.0;
		fun_version();
		rettype='N';
	} else if(checkstring(ep, "DISK SIZE")){
	    if(!InitSDCard()) error((char *)FErrorMsg[20]);					// setup the SD card
	    FATFS *fs;
	    DWORD fre_clust;
	    /* Get volume information and free clusters of drive 1 */
	    f_getfree(filepath[0] == 'C' ? "C:" : "A:", &fre_clust, &fs);   // (the current drive)
	    /* Get total sectors and free sectors */
	    iret= (uint64_t)(fs->n_fatent - 2) * (uint64_t)fs->csize *(uint64_t)FF_MAX_SS;
		rettype='I';
	} else if(checkstring(ep, "FREE SPACE")){
	    if(!InitSDCard()) error((char *)FErrorMsg[20]);					// setup the SD card
	    FATFS *fs;
	    DWORD fre_clust;
	    /* Get volume information and free clusters of drive 1 */
	    f_getfree(filepath[0] == 'C' ? "C:" : "A:", &fre_clust, &fs);   // (the current drive)
	    /* Get total sectors and free sectors */
	     iret = (uint64_t)fre_clust * (uint64_t)fs->csize  *(uint64_t)FF_MAX_SS;
		rettype='I';
	} else if(checkstring(ep, "FONTWIDTH")){
	    iret = FontTable[gui_font >> 4][0] * (gui_font & 0b1111);
		rettype='I';
	} else if(checkstring(ep, "FONTHEIGHT")){                     // the console's line spacing (SetFont), which programs place
	    iret = gui_font_height;                                     // lines by: font 7's is 10 here, its glyphs 8 (Z-MIM's *font small)
		rettype='I';
	} else if(checkstring(ep, "HPOS")){
	    iret = CurrentX;
		rettype='I';
	} else if(checkstring(ep, "VPOS")){
	    iret = CurrentY;
		rettype='I';
	} else if(checkstring(ep, "OVERRUN")){
	    iret = overrun;
		rettype='I';
	} else if(checkstring(ep, "FRAMEH")){
	    iret = PageTable[WPN].xmax;
		rettype='I';
	} else if(checkstring(ep, "ONEWIRE")){
		iret = mmOWvalue;
		rettype='I';
	} else if(checkstring(ep, "I2C")){
	    iret = mmI2Cvalue;
		rettype='I';
	} else if(checkstring(ep, "FCOLOUR") || checkstring(ep, "FCOLOR") ){
		iret=PicoColour(gui_fcolour);
		rettype='I';
	} else if(checkstring(ep, "BCOLOUR") || checkstring(ep, "BCOLOR")){
		iret=PicoColour(gui_bcolour);
		rettype='I';
	} else if((tp = checkstring(ep, "FONT"))){
		checkend(tp);                                               // (not FONT ADRESS 1, which gave the font's number)
		iret=(gui_font >> 4)+1;
		rettype='I';
	} else if(checkstring(ep, "RTC")){
	    iret = Option.RTCinstalled;
		rettype='I';
	} else if(checkstring(ep, "TIMEZONE")){                        // the hours from UTC in force now, daylight saving
	    fret = ZoneHours();                                         // included (Clock.c); 0 with OPTION TIMEZONE OFF
		rettype='N';
	} else if(checkstring(ep, "LINES")){
	    iret = LineCount;
		rettype='I';
	} else if(checkstring(ep, "LINE")){                            // the PicoMite's: the line running, as the number an error
		char *p = CurrentLinePtr;                                   // there would give, "LIBRARY" in the library, and "UNKNOWN"
		if(p && InLibrary(p)) strcpy(sret, "LIBRARY");              // at the prompt
		else if(p && InProgMemory(p)) {
			if(*p != T_NEWLINE)                                     // (inside a line: find its start, as error() does)
				for(char *line = (char *)ProgMemory; *line == T_NEWLINE; line = NextLine(line))
					if(p < NextLine(line)) { p = line; break; }
			IntToStr(sret, LHDR_LINE(p), 10);
		} else strcpy(sret, "UNKNOWN");
	} else if(checkstring(ep, "CALLTABLE")){                       // the PicoMite's: the CSUB call table, in its layout: under
		extern const void * const CallTableP[], * const CallTablePS[];   // OPTION PICOMITE in its soft-float convention, the one
		iret = (int64_t)(uint32_t)(PicoFlavour() != PICO_NONE ? CallTablePS : CallTableP);   // its CSUBs get (CFunctions.c)
		rettype='I';
	} else if(checkstring(ep, "MAX VARS")){                        // the PicoMite's
		iret = MAXVARS;
		rettype='I';
	} else if(checkstring(ep, "SYSTEM HEAP")){                     // the PicoMite's: what malloc can still have (syscalls.c)
		extern uint32_t SystemHeapFree(void);
		iret = SystemHeapFree();
		rettype='I';
	} else if(checkstring(ep, "HARDWARE")){
	    iret = G1Hardware;
		rettype='I';
	} else if(checkstring(ep, "ERRNO")){
	    iret = MMerrno;
		rettype='I';
	} else if(checkstring(ep, "ERRMSG")){
		if(MMErrMsg[0]==13)strcpy(sret, &MMErrMsg[2]);
		else strcpy(sret, MMErrMsg);
	} else if(checkstring(ep, "FRAMEV")){
	    iret = PageTable[WPN].ymax;
		rettype='I';
	} else if((tp = checkstring(ep, "THREAD")) != NULL){            // the thread running: 0 the main program (Thread.c);
		char *lp = checkstring(tp, "LOCK");                         // THREAD LOCK k: the thread that has lock k, -1 none
		char *ap = checkstring(tp, "ARG");                          // THREAD ARG n: a thread's own call asks for its
		if(ap) {                                                    // arguments by it (Thread.c, CallText), of any type
			int n = getinteger(ap);                                 // (before sret is read)
			targ = ThreadArg(n, &iret, &fret, sret);
			return;
		}
		if(checkstring(tp, "FREE")) iret = LargestFreeOnHeap();        // THREAD FREE: the largest block a thread's record can
		                                                            // have, and its stack when the on-chip heap keeps too
		                                                            // little (Thread.c): the SDRAM heap's (the PicoMite's ed562ff)
		else if(lp) iret = ThreadLockOwner(getint(lp, 1, MAXLOCKS));
		else if(*tp) iret = ThreadState(getint(tp, 0, MAXTHREADS)); // THREAD n: 0 not running, 1 running or ready, 2 in
		else iret = ThreadNumber();                                 // PAUSE, 3 paused, 4 waiting
		rettype='I';
	} else if(checkstring(ep, "STACK LOW")){                        // the lowest the stack has reached since RUN (MMBasic.c)
		iret=(int64_t)StackLowest();
		rettype='I';
	} else if(checkstring(ep, "STACK FREE")){                       // (before STACK) the stack left before "Stack overflow"
		iret=(int64_t)((uint32_t)__get_MSP()) - (int64_t)StackFloor;   // (StackNearLimit): the running thread's pointer less
		rettype='I';                                                // its floor, the main program's or a thread's (the
	} else if(checkstring(ep, "STACK")){                            // PicoMite's ed562ff)
		iret=(int64_t)((uint32_t)__get_MSP());
		rettype='I';
	} else if(checkstring(ep, "WRITE PAGE")){
		iret=(int64_t)((uint32_t)PageTable[WritePage].address);
		rettype='I';
	} else if(checkstring(ep, "PROGRAM")){
		iret=(int64_t)((uint32_t)ProgMemory);
		rettype='I';
	} else if(checkstring(ep, "MAX PAGES")){
		iret= LastPage;
		rettype='I';
	} else if(checkstring(ep, "DRIVE")){
		sret[0] = DriveShown(); sret[1] = ':'; sret[2] = 0;         // A: or C: (or B:, OPTION PICOMITE's)
	} else if(checkstring(ep, "COMPILE")){                          // what OPTION COMPILE did at the last RUN (Stream.c)
		RBStatus(sret);
	} else if(checkstring(ep, "CURRENT")){
		if((tp = ProgName()) != NULL){
			if(tp[1] == ':') strcpy(sret, tp);                      // (with the drive it was loaded from)
			else { strcpy(sret,"A:/"); strcat(sret,&tp[1]); }       // (an image from before the drive was kept)
		} else strcpy(sret,"NONE");
	} else if(checkstring(ep, "PATH")){
		if((tp = ProgName()) != NULL){
			if(tp[1] == ':') strcpy(sret, tp);
			else { strcpy(sret,"A:/"); strcat(sret,&tp[1]); }
			int linelen = strlen(sret);
		    while (linelen > 0 && (sret[linelen - 1] !='/')) linelen--;
		    sret[linelen]=0;
		} else strcpy(sret,"NONE");
	} else if(checkstring(ep, "CODE SIZE")){
		char *p=(char *)ProgMemory;
		int i=0;
		int onezero=0;
		while(1){
			if(*p == 0)onezero++;
			else onezero=0;
			if(onezero==2)break;
			p++;
			i++;
		}
		iret=i;
		rettype='I';
	} else if(checkstring(ep, "VARCNT")){
		iret=(int64_t)(Globalvarcnt + Localvarcnt);                 // live counts: ERASE, CLEAR and a SUB's return lower them
		rettype='I';
	} else if(checkstring(ep, "MINHEAP")){
		iret=(int64_t)((uint32_t)minMMheap);
		rettype='I';
	} else if(checkstring(ep, "PSRAM SIZE")){                      // the PicoMite's PSRAM, in bytes: here the SDRAM, 8 MB on a G1
		iret = G1Hardware ? 8 * 1024 * 1024 : 32 * 1024 * 1024;    // and 32 MB on a G2 (Peter, 17 Oct); with OPTION PICOMITE
		if(PicoFlavour() != PICO_NONE) iret = SDRAMEXEC - SDRAMBASE;   // the heap's part of it, as MM.INFO(HEAP) less this is
		                                                            // the fast memory that is left
		rettype='I';
	} else if(checkstring(ep, "HEAPEND")){                          // the stack's floor (the PicoMite's heapend: MMBasic.c)
		iret=(int64_t)StackFloor;
		rettype='I';
	} else if(checkstring(ep, "HEAP")){
	    int nbr = 0;
	    unsigned char *addr;
	    for(addr = (unsigned char *)RAMEND -  RAMPAGESIZE; addr >= (unsigned char *)RAMBASE; addr -= RAMPAGESIZE){
	        if(!(MBitsGet(addr) & PUSED)) nbr++;
	    }
	    for(addr = (unsigned char *)SDRAMEXEC -  RAMPAGESIZE; addr >= (unsigned char *)SDRAMBASE; addr -= RAMPAGESIZE){   // (GetMemory's part)
	        if(!(SDBitsGet(addr) & PUSED)) nbr++;
	    }
		iret=(int64_t)nbr * RAMPAGESIZE;
		rettype='I';
	} else if(checkstring(ep, "IHEAP") || checkstring(ep, "HEAPI")){       // (HEAPI: Gerry's b14 name)
	    int nbr = 0;
	    unsigned char *addr;
	    for(addr = (unsigned char *)RAMEND -  RAMPAGESIZE; addr >= (unsigned char *)RAMBASE; addr -= RAMPAGESIZE){
	        if(!(MBitsGet(addr) & PUSED)) nbr++;
	    }
	   	iret=(int64_t)nbr * RAMPAGESIZE;
		rettype='I';
	} else if(checkstring(ep, "SHEAP") || checkstring(ep, "HEAPS")){       // (HEAPS: Gerry's b14 name)
	    int nbr = 0;
	    unsigned char *addr;
	    for(addr = (unsigned char *)SDRAMEXEC -  RAMPAGESIZE; addr >= (unsigned char *)SDRAMBASE; addr -= RAMPAGESIZE){   // (GetMemory's part)
	        if(!(SDBitsGet(addr) & PUSED)) nbr++;
	    }
		iret=(int64_t)nbr * RAMPAGESIZE;
		rettype='I';
	} else if(checkstring(ep, "BOOT COUNT")){                          // the PicoMite's: the starts so far (main.c, CountBoot)
		iret = BootCount;
		rettype='I';
	} else if(checkstring(ep, "RESET") || ((tp = checkstring(ep, "BOOT")) && !*tp)){   // what started the board: "Switch",
		strcpy(sret,bootcause);                                     // "Power-On", "Software" or "Brown-Out" (main.c); BOOT is the
		                                                            // PicoMite's name (its words are not used: Peter, 26 Oct)
		mymemset(bootcause,0,sizeof(bootcause));
	} else if((tp = checkstring(ep, "BBC BUFFER"))){                   // free slots in a PLAY BBC SOUND queue: of channel n, or the
		iret = BBCSoundFree(*tp ? getint(tp, 0, 3) : -1);           // emptiest of the four (the PicoMite's)
		rettype='I';
	} else if(checkstring(ep, "TRACK")){                                // the file playing (it read alist, NULL for a single file)
		if(CurrentlyPlaying == P_MP3 || CurrentlyPlaying == P_FLAC || CurrentlyPlaying == P_WAV || CurrentlyPlaying == P_MOD ||
		   CurrentlyPlaying == P_PAUSE_MP3 || CurrentlyPlaying == P_PAUSE_FLAC || CurrentlyPlaying == P_PAUSE_WAV || CurrentlyPlaying == P_PAUSE_MOD) strcpy(sret, WAVfilename);
		else if((CurrentlyPlaying == P_OPL || CurrentlyPlaying == P_PAUSE_OPL) && OPLTrack()) strcpy(sret, OPLTrack());   // (a file: OPL.c)
		else strcpy(sret,"OFF");
	} else if(checkstring(ep, "SOUND")){
		switch(audiofinished ? P_NOTHING : CurrentlyPlaying){      // the PicoMite's strings; TTS and DAC are the CMM2's own
		case P_NOTHING:strcpy(sret,"OFF");break;
		case P_PAUSE_TONE:strcpy(sret,"PAUSED TONE");break;
		case P_PAUSE_MP3:strcpy(sret,"PAUSED MP3");break;
		case P_PAUSE_WAV:strcpy(sret,"PAUSED WAV");break;
		case P_PAUSE_MOD:strcpy(sret,"PAUSED MOD");break;
		case P_PAUSE_SOUND:strcpy(sret,"PAUSED SOUND");break;
		case P_PAUSE_FLAC:strcpy(sret,"PAUSED FLAC");break;
		case P_TONE:strcpy(sret,"TONE");break;
		case P_WAV:strcpy(sret,"WAV");break;
		case P_MP3:strcpy(sret,"MP3");break;
		case P_MOD:strcpy(sret,"MOD");break;
		case P_TTS:case P_SPEECH:strcpy(sret,"TTS");break;
		case P_PAUSE_SPEECH:strcpy(sret,"PAUSED TTS");break;
		case P_FLAC:strcpy(sret,"FLAC");break;
		case P_DAC:strcpy(sret,"DAC");break;
		case P_SOUND:strcpy(sret,"SOUND");break;
		case P_ARRAY:strcpy(sret,"ARRAY");break;
		case P_PAUSE_ARRAY:strcpy(sret,"PAUSED ARRAY");break;
		case P_SAMPLE:strcpy(sret,"SAMPLE");break;
		case P_PAUSE_SAMPLE:strcpy(sret,"PAUSED SAMPLE");break;
		case P_BBC:strcpy(sret,"BBC");break;
		case P_PAUSE_BBC:strcpy(sret,"PAUSED BBC");break;
		case P_OPL:strcpy(sret,OPLSoundName());break;               // PLAY OPL and PLAY MIDI (OPL.c): "OPL" or "MIDI"
		case P_PAUSE_OPL:strcpy(sret,"PAUSED ");strcat(sret,OPLSoundName());break;
		default:strcpy(sret,"OFF");break;
		}
		if(PicoFlavour() == PICO_NONE) {                            // the CMM2's, as 6.00 gave them: "MODFILE", and a bare "PAUSED"
			if(strncmp(sret, "PAUSED", 6) == 0) sret[6] = 0;        // for any pause (Wolf3D, Gauntlet and Into the Darkness test
			else if(strcmp(sret, "MOD") == 0) strcpy(sret, "MODFILE");   // ="MODFILE"); the PicoMite's under OPTION PICOMITE
		}                                                           // (Peter, 1 Nov)
	} else if(checkstring(ep, "KEYBOARD")){                        // a USB keyboard; under OPTION PICOMITE the PicoMite's: the
		if(PicoFlavour() != PICO_NONE) strcpy(sret, OSK_IsProgramActive() ? "On" : "Off");   // on-screen keyboard's KEYBOARD ON
		else strcpy(sret,(keyboardseen? "Connected":"Not Connected"));

	} else if(checkstring(ep, "ID")){  //Unique ID 12 bytes
     	int i;
       char id_out[25];
       // Generate hex one nibble at a time
       for (i = 0; i<24; i++) {
          int nibble = (TM_ID_GetUnique8(i/2) >> (4 - 4*(i%2)) ) & 0xf;
          id_out[i] = (char)(nibble < 10 ? nibble + '0' : nibble + 'A' - 10);
       }
       id_out[i] = 0;
       strcpy(sret,id_out);

    } else if(checkstring(ep, "ID48")){  //Unique ID  48 bits
     	iret=(int64_t)getBoardSerial();
		targ=T_INT;
		return;

	} else if(checkstring(ep, "SDCARD")){
		if(!MDD_SDSPI_CardDetectState()) {
			int i=OptionFileErrorAbort;
			OptionFileErrorAbort=0;
			if(!InitSDCard())strcpy(sret,"Not present");
			else  strcpy(sret,"Ready");
			OptionFileErrorAbort=i;
		}
		else if((SDCardStat & (STA_NODISK | STA_NOINIT))==(STA_NODISK | STA_NOINIT)) strcpy(sret,"Not present");
		else if(!(SDCardStat & STA_NOINIT)) strcpy(sret,"Ready");
		else strcpy(sret,"Unused");
	} else if(checkstring(ep, "USBDRIVE")){                         // the C: drive, a USB flash drive, as SDCARD the SD card
		strcpy(sret, USBDriveReady() ? "Ready" : "Not present");   // (mounted now if it is there: FileIO.c)
	} else if(PicoInfo(ep)) return;                                 // (OPTION PICOMITE: the items only a PicoMite has)
	else error("Syntax");

    targ=T_INT;
	if(rettype=='S'){
		CtoM(sret);
		targ=T_STR;
	}
	if(rettype=='N')targ=T_NBR;
}

void cmd_watchdog(void) {
    int i;
    char *p;

    if(PicoFlavour() != PICO_NONE && (p = checkstring(cmdline, "HW"))) {   // the PicoMite's WATCHDOG HW t | HW OFF, under
        if(checkstring(p, "OFF") != NULL) WDTimer = 0;              // OPTION PICOMITE: this software watchdog, with the
        else WDTimer = getint(p, 1, 8331);                          // PicoMite's limit (Peter, 15 Nov 2026)
    } else if(checkstring(cmdline, "OFF") != NULL) {
        WDTimer = 0;
    } else {
        i = getinteger(cmdline);
        if(i < 1) error("Invalid argument");
        WDTimer = i;
    }
}


void fun_restart(void) {
    iret = WatchdogSet;
    targ = T_INT;
}

void cmd_cpu(void) {
    char *p;

//    while(!UARTTransmissionHasCompleted(UART1));                    // wait for the console UART to send whatever is in its buffer

    if((p = checkstring(cmdline, "RESTART"))) {
    	MMPrintString("\r\n");
        _excep_code = RESET_COMMAND;
    	while(ConsoleTxBufTail != ConsoleTxBufHead);
    	MM_Delay(10);
        SoftReset();                                                // this will restart the processor ? only works when not in debug
    } else if((p = checkstring(cmdline, "SLEEP"))) {                // the PicoMite's CPU SLEEP s: a PAUSE of s seconds here (Peter,
        char *pausetoken = CmdTokenPtr;                             // 26 Oct), interrupts and Ctrl-C as in a PAUSE
        MMFLOAT s = PauseGoesOn() ? 1 : getnumber(p);
        if(s <= 0) error("Invalid period");
        PauseFor(s * 1000, pausetoken);
    } else error("Syntax");
}


void cmd_cfunction(void) {
    char *p;
    CommandToken EndToken;
    EndToken = GetCommandValue("End DefineFont");           // this terminates a DefineFont
    if(cmdtoken == cmdCSUB) EndToken = GetCommandValue("End CSub");                 // this terminates a CSUB
    p = cmdline;
    while(*p != 0xff) {
        if(*p == 0) p++;                                            // if it is at the end of an element skip the zero marker
        if(*p == 0) error("Missing END declaration");               // end of the program
        if(*p == T_NEWLINE) p += T_NEWLINE_HDR;                     // skip over the line's header
        if(*p == T_LINENBR) p += 3;                                 // skip over the line number
        skipspace(p);
        if(*p == T_LABEL) {
            p += p[1] + 2;                                          // skip over the label
            skipspace(p);                                           // and any following spaces
        }
        if(commandtbl_at(p) == EndToken) {                          // found an END token
            nextstmt = p;
            skipelement(nextstmt);
            return;
        }
        p++;
    }
}




// utility function used by cmd_poke() to validate an address
unsigned int GetPokeAddr(char *p) {
    unsigned int i;
    i = getinteger(p);
    if(!POKERANGE(i)) error("Address");
    return i;
}



void cmd_poke(void) {
    char *p;
    void *pp;

	MonoDirty = 2;                                                  // (a 1-bit mode: a POKE to a page shows, Mono.c)
	if((p = checkstring(cmdline, "DISPLAY"))) {                     // the PicoMite's POKE DISPLAY VRES n: the height drawn on, for
		char *q;                                                    // every page (MM.VRES says it; a MODE or the program's end
		if((q = checkstring(p, "VRES"))) {                          // puts it back). HRES would change the length of a row here
			int n = getint(q, 0, 1200), full = ModeYres(VideoMode);
			if(n < 1) n = 1;
			if(n > full) n = full;
			for(int i = 0; i <= LastPage; i++) if(PageTable[i].address) PageTable[i].ymax = n;
			VRes = n;
			return;
		}
		if(checkstring(p, "HRES")) error("Not available on the Colour Maximite 2");
		error("Syntax");
	}
	getargs(&cmdline, 5, ",");
    if((p = checkstring(argv[0], "BYTE"))) {
    	if(argc != 3) error("Argument count");
    	uint32_t a=GetPokeAddr(p);
    	uint8_t *padd=(uint8_t *)(a);
        *padd = getinteger(argv[2]);
        padd = (uint8_t *)((uint32_t)padd & 0xFFFFFFE0);
        SCB_CleanDCache_by_Addr((uint32_t *)padd, 32);
        return;
    }

    if((p = checkstring(argv[0], "SHORT"))) {
    	if(argc != 3) error("Argument count");
    	uint32_t a=GetPokeAddr(p);
    	if(a % 2)error("Address not divisible by 2");
    	uint16_t *padd=(uint16_t *)(a);
        *padd = getinteger(argv[2]);
        padd = (uint16_t *)((uint32_t)padd & 0xFFFFFFE0);
        SCB_CleanDCache_by_Addr((uint32_t *)padd, 32);
        return;
    }

    if((p = checkstring(argv[0], "WORD"))) {
    	if(argc != 3) error("Argument count");
    	uint32_t a=GetPokeAddr(p);
    	if(a % 4)error("Address not divisible by 4");
    	uint32_t *padd=(uint32_t *)(a);
        *padd = getinteger(argv[2]);
        padd = (uint32_t *)((uint32_t)padd & 0xFFFFFFE0);
        SCB_CleanDCache_by_Addr((uint32_t *)padd, 32);
        return;
    }

    if((p = checkstring(argv[0], "INTEGER"))) {
    	if(argc != 3) error("Argument count");
    	uint32_t a=GetPokeAddr(p);
    	if(a % 8)error("Address not divisible by 8");
    	uint64_t *padd=(uint64_t *)(a);
    	*padd = getinteger(argv[2]);
        padd = (uint64_t *)((uint32_t)padd & 0xFFFFFFE0);
        SCB_CleanDCache_by_Addr((uint32_t *)padd, 32);
        return;
    }
    if((p = checkstring(argv[0], "FLOAT"))) {
    	if(argc != 3) error("Argument count");
    	uint32_t a=GetPokeAddr(p);
    	if(a % 8)error("Address not divisible by 8");
    	MMFLOAT *padd=(MMFLOAT *)(a);
    	*padd = getnumber(argv[2]);
        padd = (MMFLOAT *)((uint32_t)padd & 0xFFFFFFE0);
        SCB_CleanDCache_by_Addr((uint32_t *)padd, 32);
        return;
    }

    if(argc != 5) error("Argument count");

    // POKE VARTBL is gone with the single variable table; without this it would be read as POKE VAR TBL
    if(checkstring(argv[0], "VARTBL")) error("POKE VARTBL is not supported: use POKE VAR");
    if((p = checkstring(argv[0], "VAR"))) {
		pp = findvar(p, V_FIND | V_EMPTY_OK | V_NOFIND_ERR);
        if(VREC(VarIndex)->type & T_CONST) error("Cannot change a constant");
        unsigned int off = getinteger(argv[2]);                     // (in this order)
        *((char *)pp + off) = getinteger(argv[4]);
        return;
    }
    // the default is the old syntax of:   POKE hiaddr, loaddr, byte
    int hi = getinteger(argv[0]), lo = getinteger(argv[2]);         // (in this order)
    *(char *)((hi << 16) + lo) = getinteger(argv[4]);
}



// function to find a CFunction
// only used by fun_peek() below
unsigned int GetCFunAddr(int *ip, int i) {
    while(*ip != 0xffffffff) {
        if(*ip++ == (unsigned int)subfun[i]) {                      // if we have a match
            ip++;                                                   // step over the size word
            i = *ip++;                                              // get the offset
            return (unsigned int)(ip + i);                          // return the entry point
        }
        ip += (*ip + 4) / sizeof(unsigned int);
    }
    return 0;
}




// utility function used by fun_peek() to validate an address
unsigned int GetPeekAddr(char *p) {
    unsigned int i;
    i = getinteger(p);
    if(!PEEKRANGE(i)) error("Address");
    return i;
}


// PEEK(BP var), PEEK(SP var) and PEEK(WP var), the PicoMite's: the byte, short or word at the address in the integer
// variable var (or an element of an integer array), which then steps on by that size: a pointer walked through memory
static void PeekStep(char *p, int size, int argc) {
    int64_t *a;
    unsigned int addr;
    if(argc != 1) error("Syntax");
    a = findvar(p, V_FIND | V_NOFIND_ERR);
    if(!(VREC(VarIndex)->type & T_INT)) error("Not integer variable");
    if(VREC(VarIndex)->type & T_CONST) StandardError(22);
    addr = (unsigned int)*a;
    if(addr & (size - 1)) error(size == 4 ? "Not on word boundary" : "Not on short boundary");
    if(!PEEKRANGE(addr) || !PEEKRANGE(addr + size - 1)) error("Address");
    iret = size == 1 ? *(unsigned char *)addr : size == 2 ? *(unsigned short *)addr : *(unsigned int *)addr;
    *a += size;
    targ = T_INT;
}

// Will return a byte within the PIC32 virtual memory space.
void fun_peek(void) {
    char *p;
    void *pp;
	getargs(&ep, 3, ",");
    if((p = checkstring(argv[0], "BYTE")) || (p = checkstring(argv[0], "INT8"))){   // (INT8: the tokeniser's spelling of PEEK(BYTE)
        if(argc != 1) error("Syntax");
        iret = *(unsigned char *)GetPeekAddr(p);
        targ = T_INT;
        return;
        }
    if((p = checkstring(argv[0], "BP"))) { PeekStep(p, 1, argc); return; }
    if((p = checkstring(argv[0], "SP"))) { PeekStep(p, 2, argc); return; }
    if((p = checkstring(argv[0], "WP"))) { PeekStep(p, 4, argc); return; }

    if((p = checkstring(argv[0], "STEPPER"))) {                     // PEEK(STEPPER X|Y|Z|A|ACTIVE|STATUS|BUFFER): the
        extern bool stepper_query_position_mm(char axis, float *pos_mm);   // PicoMite's (stepper.c)
        extern int stepper_query_active(void);
        extern int stepper_query_status_bitmap(void);
        extern int stepper_query_buffer_free(void);
        float pos_mm = 0.0f;
        char axis = 0;
        if(argc != 1) error("Syntax");
        if(checkstring(p, "ACTIVE")) { iret = stepper_query_active(); targ = T_INT; return; }
        if(checkstring(p, "STATUS")) { iret = stepper_query_status_bitmap(); targ = T_INT; return; }
        if(checkstring(p, "BUFFER")) { iret = stepper_query_buffer_free(); targ = T_INT; return; }
        if(checkstring(p, "X")) axis = 'X';
        else if(checkstring(p, "Y")) axis = 'Y';
        else if(checkstring(p, "Z")) axis = 'Z';
        else if(checkstring(p, "A")) axis = 'A';
        else error("Expected X, Y, Z, A, ACTIVE, STATUS, or BUFFER");
        if(!stepper_query_position_mm(axis, &pos_mm)) error("Stepper axis not configured");
        fret = (MMFLOAT)pos_mm;
        targ = T_NBR;
        return;
    }

    if((p = checkstring(argv[0], "VARADDR"))){
        if(argc != 1) error("Syntax");
        pp = findvar(p, V_FIND | V_EMPTY_OK | V_NOFIND_ERR);
        iret = (unsigned int)pp;
        targ = T_INT;
        return;
        }

    if((p = checkstring(argv[0], "VARHEADER"))){
        if(argc != 1) error("Syntax");
        pp = findvar(p, V_FIND | V_EMPTY_OK | V_NOFIND_ERR);
        iret = (unsigned int)VREC(VarIndex);
        targ = T_INT;
        return;
        }

    if((p = checkstring(argv[0], "CFUNADDR"))){
    	int i,j;
        if(argc != 1) error("Syntax");
        i = FindSubFun(p, true);                                    // search for a function first
        if(i == -1) i = FindSubFun(p, false);                       // and if not found try for a subroutine
        if(i == -1 || commandtbl_at(subfun[i]) != cmdCSUB) error("Invalid argument");
        // search through program flash and the library looking for a match to the function being called
        if(InLibrary(subfun[i])) {                                  // a library CSUB: its record holds its token's offset
            char *save = subfun[i];
            subfun[i] = (char *)(subfun[i] - LibMemory);
            j = CFunctionLibrary ? GetCFunAddr((int *)CFunctionLibrary, i) : 0;
            subfun[i] = save;
        } else j = GetCFunAddr((int *)CFunctionFlash, i);
        if(!j) error("Internal fault 6(sorry)");
        iret = (unsigned int)j;                                     // return the entry point
        targ = T_INT;
        return;
    }

    if((p = checkstring(argv[0], "WORD"))){
        if(argc != 1) error("Syntax");
        iret = *(unsigned int *)(GetPeekAddr(p) & 0b11111111111111111111111111111100);
        targ = T_INT;
        return;
        }
    if((p = checkstring(argv[0], "SHORT"))){
        if(argc != 1) error("Syntax");
        iret = *(unsigned short *)(GetPeekAddr(p) & 0b11111111111111111111111111111110);
        targ = T_INT;
        return;
        }
    if((p = checkstring(argv[0], "INTEGER"))){
        if(argc != 1) error("Syntax");
        iret = *(uint64_t *)(GetPeekAddr(p) & 0xFFFFFFF8);
        targ = T_INT;
        return;
        }

    if((p = checkstring(argv[0], "FLOAT"))){
        if(argc != 1) error("Syntax");
        fret = *(MMFLOAT *)(GetPeekAddr(p) & 0xFFFFFFF8);
        targ = T_NBR;
        return;
        }

    if(argc != 3) error("Syntax");

    // PEEK(VARTBL is gone with the single variable table; without this it would be read as PEEK(VAR TBL
    if(checkstring(argv[0], "VARTBL")) error("PEEK(VARTBL is not supported: use PEEK(VARHEADER");
    if((checkstring(argv[0], "PROGMEM"))){
        iret = *((char *)ProgMemory + (int)getinteger(argv[2]));
        targ = T_INT;
        return;
    }


    if((p = checkstring(argv[0], "VAR"))){
		pp = findvar(p, V_FIND | V_EMPTY_OK | V_NOFIND_ERR);
        iret = *((char *)pp + (int)getinteger(argv[2]));
        targ = T_INT;
        return;
    }

    // default action is the old syntax of  b = PEEK(hiaddr, loaddr)
	int hi = getinteger(argv[0]), lo = getinteger(argv[2]);         // (in this order)
	iret = *(char *)((hi << 16) + lo);
    targ = T_INT;
}


// remove unnecessary text
void MIPS16 CrunchData(char **p, int c) {
    static char inquotes, lastch, incomment;

    if(c == '\n') c = '\r';                                         // CR is the end of line terminator
    if(c == 0  || c == '\r' ) {
        inquotes = false; incomment = false;                        // newline so reset our flags
        if(c) {
            if(lastch == '\r') return;                              // remove two newlines in a row (ie, empty lines)
            *((*p)++) = '\r';
        }
        lastch = '\r';
        return;
    }

    if(incomment) return;                                           // discard comments
    if(c == ' ' && lastch == '\r') return;                          // trim all spaces at the start of the line
    if(c == '"') inquotes = !inquotes;
    if(inquotes) {
        *((*p)++) = c;                                              // copy everything within quotes
        return;
    }
    if(c == '\'') {                                                 // skip everything following a comment
        incomment = true;
        return;
    }
    if(c == ' ' && (lastch == ' ' || lastch == ',')) {
        lastch = ' ';
        return;                                                     // remove more than one space or a space after a comma
    }
    *((*p)++) = lastch = c;
}

void MIPS16 cmd_autosave(void) {
    char *buf, *p, *r=NULL;
    char fname[256];
    int c,count=0,prevc = 0;
    int noecho = 0, append = false;
    uint64_t timeout;
    sendCRLF=3;
    int changemode=VideoMode;
    int changefont=gui_font;
    int pico = PicoFlavour() != PICO_NONE;                          // the PicoMite's: no file name is needed, and C (leave the
    if(CurrentLinePtr) error("Invalid in a program");              // comments out) is taken and changes nothing
    if((*cmdline == 0 || *cmdline == '\'') && !pico) {
    	error("Syntax");
    } else {
      	if(!InitSDCard()) return;
    	if((p = checkstring(cmdline, "APPEND"))) append = true;    // AUTOSAVE APPEND [N] file$: the text added to the file's
    	else p = cmdline;                                           // end (the PicoMite's adds it to the program in memory)
    	if((r = checkstring(p, "N"))) {  //G.A.
    	  noecho=true;
    	  p = r;
       	} else if(pico && (r = checkstring(p, "C"))) p = r;
    	skipspace(p);
    	if(pico && (*p == 0 || *p == '\'')) {                       // no name: A:/untitled.bas, and with APPEND the program's
    		r = GetTempStrMemory();                                 // own file
    		strcpy(r, append && ProgName() != NULL ? ProgName() : PICO_UNTITLED);
    	} else r = getFstring(p);
    	// open the file

    	if(strchr(r, '.') == NULL) strcat(r, ".BAS");
    	strcpy(fname,r);
        ClearProgram();                                                 // clear any leftovers from the previous program
        p = buf = GetTempMemory(EDIT_BUFFER_SIZE);
  	    if((uint32_t)PageTable[WritePage].address!=0x24000000){
  	    	setmode(1,DEFCOLOUR,0,0);
  	    }
  	    SetFont((6 << 4) | 1);
        ShowCursor(false);
        /////////////////////////////////////////////////////

        int first = true;
        int skip_initial_lf = (p == buf);
        uint64_t lastchartime = GetuSec(); // Initialize it!
        while((c = MMInkey()) != 0x1a && c != F1 && c!=F2 && c!=F6 ){       // while waiting for the end of text char: Ctrl-Z
                                                                            // as F1, as on the PicoMite (Jim, for MMEdit)
        	   //////////////////////////////
        	if(p == buf && c == '\n') continue;         // throw away an initial line feed which can follow the command
        	// Check timeout even when no character received
        	if (!first && GetuSec() - lastchartime > 100000)
        	{
        	  if (noecho)
        	  {
        	     MMPrintString("Enter ctrl-Z, F1, F2 or F6 to exit\r\n");
        	     noecho = false;
        	  }
        	}

        	// Early exit for no input
        	if (c == -1)
        	{
        	  if (count && GetuSec() - timeout > 100000)
        	    {
                 count = 0;
                }
                continue;
            }

           // Got a valid character - update timestamp and clear first flag
           lastchartime = GetuSec();
           first = false;

           // Handle initial LF
           if (skip_initial_lf && c == '\n')
           {
              skip_initial_lf = false;
              continue;
           }
           skip_initial_lf = false;

           ShowCursor(true);
           // if(p == buf && c == '\n') continue;                         // throw away an initial line feed which can follow the command

            if((p - buf) >= EDIT_BUFFER_SIZE - 3) error("Not enough memory");   // (an LF, this one, an LF at the end and the 0)
            if(IsPrint(c) || c == '\r' || c == '\n' || c == TAB) {
                if(c == TAB) c = ' ';
                if(prevc == '\r' && c != '\n') *p++ = '\n';         // a CR alone ends a line too: a terminal's fast paste (MMInkey
                                                                    // adds the LF only after 2 ms with nothing more), which was
                                                                    // saved as one line
               // if(!(c == '\r')){
                    *p++ = c;
               //     if(count++ > 240)error("Line length > 240");
               // }// insert the input into RAM
                {
                    ShowCursor(false);
                    // Echo logic
                     int should_echo = !(c == '\n' && prevc == '\r');
                     if (should_echo)
                      {
                          timeout = GetuSec();
                          if (!noecho)
                               MMputchar(c);
                           count++;
                      }
                      if (c == '\r')
                      {
                         count = 0;
                         if (!noecho)
                         {
                             MMputchar('\n');
                         }
                      }
                	//MMputchar(c);     // and echo it
                	//if(c=='\n'){
                	//	count=0;
                	//	MMputchar('\r');
                	//}
                }
                prevc = c;
            }
        }

        if(VideoMode!=changemode)setmode(changemode,DEFCOLOUR,0,0);
        if(gui_font!=changefont)SetFont(changefont);
        ShowCursor(false);
        if(prevc == '\r') *p++ = '\n';
        *p = 0;                                                         // terminate the string in RAM
        while(getConsole() != -1);                                      // clear any rubbish in the input

//        ClearSavedVars();                                               // clear any saved variables
    	int fnbr;
    	unsigned int nbr;
    	char *pm=buf;
    	if(!InitSDCard()) return;
    	fnbr = FindFreeFileNbr();
    	if(!BasicFileOpen(fname, fnbr, append ? FA_READ | FA_WRITE | FA_OPEN_APPEND : FA_WRITE | FA_CREATE_ALWAYS)) return;
    	if(append && f_size(FileTable[fnbr].fptr)) {                // (a last line with no ending is given one first)
    		char last = '\n';
    		FSIZE_t n = f_size(FileTable[fnbr].fptr);
    		f_lseek(FileTable[fnbr].fptr, n - 1);
    		f_read(FileTable[fnbr].fptr, &last, 1, &nbr);
    		f_lseek(FileTable[fnbr].fptr, n);
    		if(last != '\n') f_write(FileTable[fnbr].fptr, "\r\n", 2, &nbr);
    	}
    	while(*pm){
    		routinechecks(1);
    		f_write(FileTable[fnbr].fptr, pm, 1, &nbr);
    		pm++;
    	}
    	FileClose(fnbr);
    	PRet();MMPrintString("> Saved to SDcard");PRet();   //Let MMCC know we are done
	    char *q=&fname[strlen(fname)-4];
	    if(strcasecmp(q,".bas")!=0 || c==F6)return;
	  	SCB_CleanInvalidateDCache();
    	FileLoadProgram(fname,0);
		/*StartEditChar = */StartEditCharacter = 0;
    	if(c==F2){
		  	SCB_CleanInvalidateDCache();
 			SCB_CleanInvalidateDCache();
	        gui_fcolour = PromptFC;
	        gui_bcolour = PromptBC;
	        MX470Display(DISPLAY_CLS);                          // clear screen on the MX470 display only
	        MX470Cursor(0, 0);                                  // home the cursor
			ClearVars(0);
			SetFont(Option.DefaultFont);
	    	setterminal();
			reset_CLUT();
	  		strcpy(inpbuf,"RUN\r\n");
	  	    tokenise(true);                                             // turn into executable code
	  	    ExecuteProgram(tknbuf);                                     // execute the line straight away
			cleanend();
    	}
    }
}




//#endif


/***********************************************************************************************
interrupt check

The priority of interrupts (highest to low) is:
Touch (MM+ only)
CFunction Interrupt
ON KEY
I2C Slave Rx
I2C Slave Tx
COM1
COM2
COM3 (MM+ only)
COM4 (MM+ only)
GUI Int Down (MM+ only)
GUI Int Up (MM+ only)
WAV Finished (MM+ only)
IR Receive
I/O Pin Interrupts in order of definition
Tick Interrupts (1 to 4 in that order)

************************************************************************************************/

// check if an interrupt has occured and if so, set the next command to the interrupt routine
// will return true if interrupt detected or false if not
// An armed source without a signal of its own: the poll bit stays while one is (S1c; the PicoMite's). PID deadlines,
// CSUB INTERRUPT (a CSUB sets CSubComplete through a pointer) and interrupt pins are polled; every other source
// signals (IntSignal) where it becomes ready.
static int PolledSourceArmed(void) {
    int i;
    for(i = 1; i <= MAXPID; i++) if(PIDchannels[i].interrupt != NULL && PIDchannels[i].active) return 1;
    if(CSubInterrupt) return 1;
    for(i = 0; i < NBRINTERRUPTS; i++) if(inttbl[i].pin != 0) return 1;
    return 0;
}
// GUI CURSOR LINK MOUSE: the cursor to where the mouse is now. Between statements (check_interrupt), and while the
// console waits for a key (MMgetchar: at the prompt and in INPUT), where no statement runs: the PicoMite's follows
// the mouse at the prompt too (Peter, 18 Oct)
void CursorFollowMouse(void) {
	if(autocursor){                                                 // (wherever the mouse was moved, MOUSE SET too: the PicoMite's
		mouseupdated=0;                                             // CursorRefresh reads its position each time)
		int mouse=MouseOpenChannel();                               // (the mouse in use: a USB one is channel 2)
		if(mouse<0) mouse=3;
		int x=mousestruct[mouse].ax-xoffcursor, y=mousestruct[mouse].ay-yoffcursor;   // (the cursor's point at the mouse, as GUI CURSOR x, y puts it)
		if(x!=xcursor || y!=ycursor){                               // moved as GUI CLICK x, y moves it (GuiClickAt), whatever page
			if(cursoron){ hidecursor(1); showcursor(1, x, y); }     // is written: hidecursor(0) and showcursor(0) are the drawing
			xcursor=x;                                              // commands', which do nothing unless the program writes the
			ycursor=y;                                              // cursor's page (12 Dec 2026: in MODE n,12 a program writes
		}                                                           // page 0 and the cursor is on 1, so it never moved), and a
		                                                            // cursor GUI CURSOR HIDE hid is not shown again
	}
}

/* KEYBOARD ON  - draws the on-screen keyboard in the bottom reserved strip
                  and routes taps to the console RX path.
   KEYBOARD OFF - erases the OSK and stops routing.
   Requires OptionVResreserved > 0 (set via OPTION SCREEN KEYBOARD).
   Outside a running program the OSK is managed automatically by the prompt,
   so this command is intended for use inside RUNning code. (The PicoMite's, OSK.c.) */
void cmd_keyboard(void)
{
    char *tp;
    tp = checkstring(cmdline, "ON");
    if (tp)
    {
        checkend(tp);
        if (VideoColour == 1) error("Invalid for this screen mode");   // (no keyboard in MODE n,1: Peter, 27 Oct 2026)
        OSK_SetProgramActive(true);
        return;
    }
    tp = checkstring(cmdline, "OFF");
    if (tp)
    {
        checkend(tp);
        OSK_SetProgramActive(false);
        return;
    }
    error("Syntax");
}

/* check_interrupt is in three parts, for the threads to come (docs/Threads_Plan.md). IntScan finds a source that is due
   and uses nothing of the code that is running, so that any thread, and the scheduler with nothing to run, may call it.
   IntDispatch sends the running code to the source's routine. check_interrupt is the GUI's work and then the two in
   turn, as it always was. Neither part is inlined: one copy of each, for bank 1's room. */

// The routine of an interrupt that is due, or NULL. One signal is consumed (sources only ever add), or the scan is the
// one an armed source with no signal of its own asks for; with neither, nothing is looked at.
int BtMouse(void);                                                  // (a Bluetooth mouse: Src/net/bt/BTMite_cmm2.c)
__attribute__((noinline)) char *IntScan(void) {
	int i, v;
	char *intaddr;
    if(IntReady.count) {                                            // consume one signal (sources only ever add)
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        IntReady.count--;
        __set_PRIMASK(primask);
    } else if(!(IntReady.poll & INT_POLL_SCAN)) return NULL;

//Deal with the fast tick interrupt first
    for(int i=1;i<=MAXPID;i++){
        if(PIDchannels[i].interrupt!=NULL && Getuptime()>PIDchannels[i].timenext && PIDchannels[i].active && IntMay((char *)PIDchannels[i].interrupt)){
            PIDchannels[i].timenext=Getuptime()+(PIDchannels[i].PIDparams->T * 1000000);
            intaddr=(char *)PIDchannels[i].interrupt;
            return intaddr;
        }
    }
	if(TickInt[NBRSETTICKS] != NULL && TickTimer[NBRSETTICKS] && IntMay(TickInt[NBRSETTICKS])) {
		TickTimer[NBRSETTICKS]--;
		intaddr = TickInt[NBRSETTICKS];
		return intaddr;
	}

    // check for an  ON KEY loc  interrupt
    if(OnKeyGOSUB && kbhitConsole() && IntMay(OnKeyGOSUB)) {
        intaddr = OnKeyGOSUB;							            // set the next stmt to the interrupt location
		return intaddr;
    }
    {   // the network's: WEB TCP INTERRUPT, MQTT's, WEB UDP INTERRUPT (the PicoMite's, Src/net/WebMite_cmm2.c)
        extern char *WebInterrupt(void);
        char *a = WebInterrupt();
        if(a) { intaddr = a; return intaddr; }
    }
	// interrupt routines for the serial ports
    if(com1 || com2 || com3){
		if(com1_interrupt != NULL && SerialIntDue(1) && IntMay(com1_interrupt)) {// do we need to interrupt?
			intaddr = com1_interrupt;									// set the next stmt to the interrupt location
			return intaddr;
		}
		if(com1_TX_interrupt && com1_TX_complete && IntMay(com1_TX_interrupt)){
			intaddr=com1_TX_interrupt;
			com1_TX_complete=false;
			return intaddr;
		}
		if(com2_interrupt != NULL && SerialIntDue(2) && IntMay(com2_interrupt)) {// do we need to interrupt?
			intaddr = com2_interrupt;									// set the next stmt to the interrupt location
			return intaddr;
		}
		if(com2_TX_interrupt && com2_TX_complete && IntMay(com2_TX_interrupt)){
			intaddr=com2_TX_interrupt;
			com2_TX_complete=false;
			return intaddr;
		}
		if(com3_interrupt != NULL && SerialIntDue(3) && IntMay(com3_interrupt)) {// do we need to interrupt?
			intaddr = com3_interrupt;									// set the next stmt to the interrupt location
			return intaddr;
		}
		if(com3_TX_interrupt && com3_TX_complete && IntMay(com3_TX_interrupt)){
			intaddr=com3_TX_interrupt;
			com3_TX_complete=false;
			return intaddr;
		}
    }
    if((intaddr = CdcInterrupt()) != NULL) return intaddr;     // COM4-COM7, the USB serial devices
    if((intaddr = GamepadInterrupt()) != NULL) return intaddr; // GAMEPAD INTERRUPT ENABLE's (USBGamepad.c)
    if(gui_int_down && GuiIntDownVector && IntMay(GuiIntDownVector)) {                          // interrupt on pen down
        intaddr = GuiIntDownVector;                                 // get a pointer to the interrupt routine
        gui_int_down = false;
        return intaddr;
    }

    if(gui_int_up && GuiIntUpVector && IntMay(GuiIntUpVector)) {
        intaddr = GuiIntUpVector;                                   // get a pointer to the interrupt routine
        gui_int_up = false;
        return intaddr;
    }
    if(KeyInterrupt != NULL && Keycomplete && IntMay(KeyInterrupt)) {
		Keycomplete=false;
		intaddr = KeyInterrupt;									    // set the next stmt to the interrupt location
		return intaddr;
	}
    if(TTSDue() != NULL && IntMay(TTSDue())) {                      // a text of PLAY TTS has been said (TTS.c)
        intaddr = TTSDue();
        TTSTaken();
        return intaddr;
    }
    if(WAVInterrupt != NULL && WAVcomplete && IntMay(WAVInterrupt)) {
        WAVcomplete=false;
		intaddr = WAVInterrupt;									    // set the next stmt to the interrupt location
		WAVInterrupt = NULL;                                        // once: a later sound's end must not fire it again
		return intaddr;
	}
    if(EFFECTInterrupt != NULL && EFFECTcomplete && IntMay(EFFECTInterrupt)) {                 // PLAY EFFECT's end
        EFFECTcomplete=false;
		intaddr = EFFECTInterrupt;
		EFFECTInterrupt = NULL;
		return intaddr;
	}
    if(COLLISIONInterrupt != NULL && CollisionFound && IntMay(COLLISIONInterrupt)) {
        CollisionFound=false;
		intaddr = COLLISIONInterrupt;									    // set the next stmt to the interrupt location
		return intaddr;
	}
    if(STCollisionInterrupt != NULL && STCollisionFound && IntMay(STCollisionInterrupt)) {         // a sprite on a static object (the PicoMite's: sprites.c)
        STCollisionFound=false;
		intaddr = STCollisionInterrupt;
		return intaddr;
	}
    if(ADCInterrupt != NULL && ADCcomplete && IntMay(ADCInterrupt)){
 		ADCcomplete=false;
    	intaddr = ADCInterrupt;									    // set the next stmt to the interrupt location
    	return intaddr;
    }

    if(DACInterrupt != NULL && DACcomplete && IntMay((char *)DACInterrupt)){
 		DACcomplete=false;
    	intaddr = (char *)DACInterrupt;									    // set the next stmt to the interrupt location
    	return intaddr;
    }

    if(IrGotMsg && IrInterrupt != NULL && IntMay(IrInterrupt)) {
        IrGotMsg = false;
		intaddr = IrInterrupt;									    // set the next stmt to the interrupt location
		return intaddr;
	}

    if(FrameInterrupt != NULL && Framecomplete && IntMay(FrameInterrupt)){
 		Framecomplete=false;
    	intaddr = FrameInterrupt;									    // set the next stmt to the interrupt location
    	return intaddr;
    }
    if(Count5High!=lastCount5High && CountInterrupt && IntMay(CountInterrupt)){
    	intaddr=CountInterrupt;
    	lastCount5High=Count5High;
    	return intaddr;
    }
    if(nun1 || nun2 || nun3 || classic1 || classic2 || classic3){
		if(nun1Interruptz !=NULL && nun1foundz && IntMay(nun1Interruptz)){
			nun1foundz=0;
			intaddr=nun1Interruptz;
			return intaddr;
		}

		if(nun1Interruptc !=NULL && nun1foundc && IntMay(nun1Interruptc)){
			nun1foundc=0;
			intaddr=nun1Interruptc;
			return intaddr;
		}
		if(nun2Interruptz !=NULL && nun2foundz && IntMay(nun2Interruptz)){
			nun2foundz=0;
			intaddr=nun2Interruptz;
			return intaddr;
		}

		if(nun2Interruptc !=NULL && nun2foundc && IntMay(nun2Interruptc)){
			nun2foundc=0;
			intaddr=nun2Interruptc;
			return intaddr;
		}

		if(nun3Interruptz !=NULL && nun3foundz && IntMay(nun3Interruptz)){
			nun3foundz=0;
			intaddr=nun3Interruptz;
			return intaddr;
		}

		if(nun3Interruptc !=NULL && nun3foundc && IntMay(nun3Interruptc)){
			nun3foundc=0;
			intaddr=nun3Interruptc;
			return intaddr;
		}
    }

    if((mouse0 | mouse1 | mouse2 | mouse3) || UsbMouse || BtMouse()){   // a PS/2 or I2C mouse open, or a USB or Bluetooth
                                                                    // mouse: theirs set channel 2's flags and MOUSE INTERRUPT's
                                                                    // with no mouse2 (5 Dec 2026: their interrupts never ran;
                                                                    // written so that IntScan keeps its size, nothing moving)
		if(mouse0Interruptz !=NULL && mouse0foundz && IntMay(mouse0Interruptz)){
			mouse0foundz=0;
			intaddr=mouse0Interruptz;
			return intaddr;
		}

		if(mouse0Interruptu !=NULL && mouse0leftup && IntMay(mouse0Interruptu)){
			mouse0leftup=0;
			intaddr=mouse0Interruptu;
			return intaddr;
		}

		if(mouse0Interruptc !=NULL && mouse0foundc && IntMay(mouse0Interruptc)){
			mouse0foundc=0;
			intaddr=mouse0Interruptc;
			return intaddr;
		}

		if(mouse1Interruptz !=NULL && mouse1foundz && IntMay(mouse1Interruptz)){
			mouse1foundz=0;
			intaddr=mouse1Interruptz;
			return intaddr;
		}

		if(mouse1Interruptc !=NULL && mouse1foundc && IntMay(mouse1Interruptc)){
			mouse1foundc=0;
			intaddr=mouse1Interruptc;
			return intaddr;
		}
		if(mouse1Interruptu !=NULL && mouse1leftup && IntMay(mouse1Interruptu)){
			mouse1leftup=0;
			intaddr=mouse1Interruptu;
			return intaddr;
		}
		if(MouseIntAny !=NULL && MouseIntAnyFound && IntMay(MouseIntAny)){                // MOUSE INTERRUPT ENABLE (the PicoMite's): any button, a double click
			MouseIntAnyFound=0;
			intaddr=MouseIntAny;
			return intaddr;
		}
		if(mouse2Interruptz !=NULL && mouse2foundz && IntMay(mouse2Interruptz)){
			mouse2foundz=0;
			intaddr=mouse2Interruptz;
			return intaddr;
		}

		if(mouse2Interruptc !=NULL && mouse2foundc && IntMay(mouse2Interruptc)){
			mouse2foundc=0;
			intaddr=mouse2Interruptc;
			return intaddr;
		}

		if(mouse2Interruptu !=NULL && mouse2leftup && IntMay(mouse2Interruptu)){
			mouse2leftup=0;
			intaddr=mouse2Interruptu;
			return intaddr;
		}

		if(mouse3Interruptz !=NULL && mouse3foundz && IntMay(mouse3Interruptz)){
			mouse3foundz=0;
			intaddr=mouse3Interruptz;
			return intaddr;
		}

		if(mouse3Interruptc !=NULL && mouse3foundc && IntMay(mouse3Interruptc)){
			mouse3foundc=0;
			intaddr=mouse3Interruptc;
			return intaddr;
		}
		if(mouse3Interruptu !=NULL && mouse3leftup && IntMay(mouse3Interruptu)){
			mouse3leftup=0;
			intaddr=mouse3Interruptu;
			return intaddr;
		}

    }
    if(CSubInterrupt != NULL && CSubComplete && IntMay(CSubInterrupt)) {                     // a CSUB has finished (INTERRUPT)
        intaddr = CSubInterrupt;
        CSubComplete = 0;
        return intaddr;
    }
    for(i = 0; i < NBRINTERRUPTS; i++) {                            // scan through the interrupt table
		if(inttbl[i].pin != 0) {                                    // if this entry has an interrupt pin set
			v = ExtInp(inttbl[i].pin);								// get the current value of the pin
			// check if interrupt occured
			if((inttbl[i].lohi == T_HILO && v < inttbl[i].last) || (inttbl[i].lohi == T_LOHI && v > inttbl[i].last) || (inttbl[i].lohi == T_BOTH && v != inttbl[i].last)) {
				if(!IntMay(inttbl[i].intp)) continue;               // (its thread cannot take it now: the edge kept, Thread.c)
				intaddr = inttbl[i].intp;							// set the next stmt to the interrupt location
				inttbl[i].last = v;									// save the new pin value
				return intaddr;
			} else
				inttbl[i].last = v;									// no interrupt, just update the pin value
		}
	}
	// check if one of the tick interrupts is enabled and if it has occured
	for(i = 0; i < NBRSETTICKS; i++) {
    	if(TickInt[i] != NULL && TickTimer[i] > TickPeriod[i] && IntMay(TickInt[i])) {
    		// reset for the next tick but skip any ticks completely missed
    		while(TickTimer[i] > TickPeriod[i]) TickTimer[i] -= TickPeriod[i];
    		intaddr = TickInt[i];
    		return intaddr;
    	}
    }

    // no interrupt was found; the poll bit goes with the last source that needs it
    if((IntReady.poll & INT_POLL_SCAN) && !PolledSourceArmed()) IntReady.poll &= ~INT_POLL_SCAN;
	return NULL;
}

// The running code sent to the interrupt routine at intaddr (IntScan's): IRETURN brings it back
__attribute__((noinline)) void IntDispatch(char *intaddr) {
	static char rti[4];		// a dummy IRETURN statement: the token (up to two bytes) and zeros to end it
    LocalIndex++;                                                   // IRETURN will decrement this
    SaveOptionErrorSkip = OptionErrorSkip;                          // a count, IGNORE (-1) or RESTART
    SaveErrorSkipDepth = ErrorSkipDepth;
    OptionErrorSkip = 0;                                            // the interrupt SUB starts with a clean error state
    strncpy(SaveMMErrMsg, MMErrMsg, sizeof(SaveMMErrMsg) - 1);      // and the caller's is restored by IRETURN (Gerry's b14, as the PicoMite)
    SaveMMErrMsg[sizeof(SaveMMErrMsg) - 1] = 0;
    *ErrMsgWritable() = 0;
    SaveMMerrno = MMerrno;
    MMerrno = 0;
    SaveMMerrline = MMerrline;
    MMerrline = 0;
    InterruptReturn = nextstmt;                                     // for when IRETURN is executed
    // if the interrupt is pointing to a SUB token we need to call a subroutine
    if(commandtbl_at(intaddr) == cmdSUB) {
        memset(rti, 0, sizeof(rti));
        commandtbl_put(rti, cmdIRET);                               // setup a dummy IRETURN command
        if(gosubindex >= GosubLimit) error("Too many SUBs for interrupt");
        errorstack[gosubindex] = CurrentLinePtr;
        substack[gosubindex] = intaddr;                             // for STATIC: the interrupt SUB is the SUB running
    	gosubstack[gosubindex++] = rti;                             // return from the subroutine to the dummy IRETURN command
        LocalIndex++;                                               // return from the subroutine will decrement LocalIndex
        skipelement(intaddr);                                       // point to the body of the subroutine
    }

    nextstmt = intaddr;                                             // the next command will be in the interrupt routine
}

// the tick's bits, taken: read and cleared with interrupts off, so that a bit the tick sets meanwhile is not lost
static inline unsigned int IntTickTake(void) {
    unsigned int t = 0;
    if(IntReady.tick) {
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        t = IntReady.tick;
        IntReady.tick = 0;
        __set_PRIMASK(primask);
    }
    return t;
}

int check_interrupt(void) {
	char *intaddr;
	unsigned int tick = IntTickTake();                              // (the tick's call for the GUI: answered here)
	if(GUIactive && GUITimer1>=16){
		GuiPointer();                                               // (the pointer, once there is a mouse: linked to it, it follows
		GUITimer1=0;                                                // it as GUI CURSOR LINK MOUSE's does, below)
	}
	CursorFollowMouse();

    ProcessTouch();                                             // check GUI touch
    if(CheckGuiFlag) CheckGui();                                // This implements a LED flash

    if(ThreadFrameDue) {                                            // a frame has started, and a thread waits for it
        ThreadFrameDue = 0;
        tick |= INT_TICK_SLICE;
    }
    if((tick & INT_TICK_SLICE) && ThreadCount) ThreadSchedule();    // another thread's turn (Thread.c): back here when this
                                                                    // one's comes round, its state in the globals again
    if(!IntReady.any && !(ThreadCount && ThreadIntWaiting())) return 0;   // quick exit: nothing signalled, nothing to poll
    if(PrintScreenPending) PrintScreenNow();                        // OPTION PRINTSCREEN: Print Screen or Ctrl-\ while the
                                                                    // program runs (Console.c)
	if(InterruptReturn != NULL || CurrentLinePtr == NULL) return 0;	// skip if we are in an interrupt or in immediate mode
    if(ThreadCount) {                                               // threads: an interrupt runs in the thread that set it up
        if((intaddr = ThreadIntTake()) == NULL) {                   // (Thread.c): one handed to this one, or one found due,
            if((intaddr = IntScan()) == NULL) return 0;             // which another's is handed to; that thread runs now, and
            if(!ThreadIntHere(intaddr)) return 0;                   // this one goes on when its turn comes round
        }
    } else if((intaddr = IntScan()) == NULL) return 0;              // nothing signalled is due, and nothing polled
    IntDispatch(intaddr);
	return 1;
}


// get the address for a MMBasic interrupt
// this will handle a line number, a label or a subroutine
// all areas of MMBasic that can generate an interrupt use this function
char *GetIntAddressOf(char *p);
char *GetIntAddress(char *p) {
    char *r = GetIntAddressOf(p);
    ThreadIntOwn(r);                                                // (its interrupts run in this thread: Thread.c)
    return r;
}

char *GetIntAddressOf(char *p) {
    int i;
	if(isnamestart(*p)) {                                           // if it starts with a valid name char
    	i = FindSubFun(p, 0);                                       // try to find a matching subroutine
    	if(i == -1)
		    return findlabel(p);					                // if a subroutine was NOT found it must be a label
		else
		    return subfun[i];                                       // if a subroutine was found, return the address of the sub
	}

	return findline(getinteger(p), true);	                        // otherwise try for a line number
}
/* ---- cJSON's memory: a bump arena over the heap (the PicoMite's) ---------------------------------------------
   cJSON makes a small allocation for every node, key and string, and releases the whole tree at once, so its
   memory comes from blocks of the heap, handed out in turn and all freed together by json_arena_reset() (the free
   hook does nothing).  Before, it was newlib's malloc, one call per node and a recursive cJSON_Delete per call.
   The blocks are 64 KB here (the PicoMite's are 4 KB: the CMM2's heap is 24 MB). */
#define JSON_ARENA_BLOCK 0x10000
static void *json_arena_head = NULL;                                // the newest block: its first word links the one before
static char *json_arena_cur = NULL, *json_arena_end = NULL;

static void json_arena_reset(void) {
    void *b = json_arena_head;
    while(b) {
        void *prev = *(void **)b;
        FreeMemory(b);
        b = prev;
    }
    json_arena_head = NULL;
    json_arena_cur = json_arena_end = NULL;
}

// InitHeap: the heap has gone, and the arena's blocks with it: drop the chain (freeing them would free pages
// that now belong to something else)
void JsonArenaForget(void) {
    json_arena_head = NULL;
    json_arena_cur = json_arena_end = NULL;
}

static void *json_malloc_hook(size_t sz) {
    size_t n = (sz + 7u) & ~(size_t)7u;                             // every allocation 8-byte aligned
    if(json_arena_cur == NULL || json_arena_cur + n > json_arena_end) {
        size_t blk = n + 8;                                         // the block's first 8 bytes hold the link
        char *b;
        if(blk < JSON_ARENA_BLOCK) blk = JSON_ARENA_BLOCK;
        b = GetMemory(blk);                                         // ("Not enough memory": the next call frees the chain)
        *(void **)b = json_arena_head;
        json_arena_head = b;
        json_arena_cur = b + 8;
        json_arena_end = b + blk;
    }
    void *p = json_arena_cur;
    json_arena_cur += n;
    return p;
}

static void json_free_hook(void *ptr) { (void)ptr; }               // json_arena_reset() frees the lot

// JSON$(array%(), path$): the item at path$ ("a.b", "list[4].weather[0].description") in the JSON held as a long
// string in array%().  The PicoMite's (9749c83): the long string copied by its own length, at most the array's
// room; the result buffer taken before it is written; the path read before the parse, so an error in it cannot
// leave the arena allocated; a path that starts or ends with an index; the argument count, the path's buffers
// and a string over 255 checked; nesting limited to CJSON_NESTING_LIMIT 64 (CMakeLists.txt), inside the stack.
void fun_json(void){
    char *json_string = NULL;
    const cJSON *root = NULL;
    cJSON *parse;
    void *ptr1 = NULL;
    char *p, *a;
    int64_t *dest = NULL, slen, cap;
    MMFLOAT tempd;
    int i, j, k, len;
    char field[64], num[8];
    getargs(&ep, 3, ",");
    if(argc != 3) error("Argument count");
    a = GetTempStrMemory();                                         // the result (sret, set at the end, as the arguments change it)
    ptr1 = findvar(argv[0], V_FIND | V_EMPTY_OK);
    CHECK_STRUCT_MEMBER_ARRAY();
    if(VREC(VarIndex)->type & T_INT) {
        if(!DimIsEnd(VREC(VarIndex)->dimtbl[1])) error("Invalid variable");
        if(!DimIsRealArray(VREC(VarIndex)->dimtbl[0])) error("Argument 1 must be integer array");
        dest = (long long int *)ptr1;
        // a long string: its length in dest[0], its bytes (not terminated) after it, at most the array's room
        slen = dest[0];
        cap = (int64_t)(DimUpper(VREC(VarIndex)->dimtbl[0]) - OptionBase) * 8;
        if(slen < 0) slen = 0;
        if(slen > cap) slen = cap;
        json_string = GetTempMemory(slen + 1);
        memcpy(json_string, (char *)&dest[1], slen);
        json_string[slen] = 0;
    } else error("Argument 1 must be integer array");

    // the path first: an error here must not find the arena allocated
    p = getCstring(argv[2]);
    len = strlen(p);
    cJSON_Hooks json_hooks = {json_malloc_hook, json_free_hook};
    cJSON_InitHooks(&json_hooks);
    json_arena_reset();                                             // (anything an aborted call left)
    parse = cJSON_Parse(json_string);
    if(parse == NULL) {
        json_arena_reset();
        error("Invalid JSON data");
    }
    root = parse;
    /* Walk the path: keys separated by '.', each followed by any number of [index], in any order, so a path may
       start with an index (a document that is an array) or end with one.  A key is matched exactly, except the
       last one, which is matched regardless of case, as it always was.  A key or an index longer than its buffer,
       an empty [] or a missing ] is "Invalid JSON path".  (The PicoMite's, 9749c83.) */
    i = 0;
    while(i < len && root != NULL) {
        if(p[i] == '[') {
            k = 0;
            i++;
            while(i < len && p[i] != ']') {
                if(k >= (int)sizeof(num) - 1) { json_arena_reset(); error("Invalid JSON path"); }
                num[k++] = p[i++];
            }
            if(i >= len || k == 0) { json_arena_reset(); error("Invalid JSON path"); }   // no ] or an empty []
            num[k] = 0;
            i++;                                                    // past the ]
            root = cJSON_GetArrayItem(root, atoi(num));
        } else {
            if(p[i] == '.') i++;                                    // the separator before a key
            j = 0;
            while(i < len && p[i] != '.' && p[i] != '[') {
                if(j >= (int)sizeof(field) - 1) { json_arena_reset(); error("Invalid JSON path"); }
                field[j++] = p[i++];
            }
            field[j] = 0;
            if(j) root = (i >= len) ? cJSON_GetObjectItem(root, field) : cJSON_GetObjectItemCaseSensitive(root, field);
        }
    }

    if(cJSON_IsObject(root) || cJSON_IsInvalid(root)) {
        json_arena_reset();
        error("Not an item");
    }
    if(cJSON_IsNumber(root)) {
        tempd = root->valuedouble;
        if((MMFLOAT)((int64_t)tempd) == tempd) IntToStr(a, (int64_t)tempd, 10);
        else FloatToStr(a, tempd, 0, STR_AUTO_PRECISION, ' ');
        json_arena_reset();
        sret = CtoM(a);
        targ = T_STR;
        return;
    }
    if(cJSON_IsBool(root)) {
        int64_t tempint = root->valueint;
        json_arena_reset();
        strcpy(a, tempint ? "true" : "false");
        sret = CtoM(a);
        targ = T_STR;
        return;
    }
    if(cJSON_IsString(root)) {
        if(strlen(root->valuestring) > MAXSTRLEN) {                 // (it was copied into a 256-byte buffer first)
            json_arena_reset();
            error("String too long");
        }
        strcpy(a, root->valuestring);
        json_arena_reset();
        sret = CtoM(a);
        targ = T_STR;
        return;
    }
    json_arena_reset();                                             // null, an array, or no such item: ""
    targ = T_STR;
    sret = a;
}
