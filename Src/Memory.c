/***************************************************************************
CMM2 MMBasic
Memory.c
This module manages all RAM memory allocation for MMBasic.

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



**************************************************************************************************************************

NOTE:
  In the PIC32 the following variables are set by the linker:

      (unsigned char *)&_stack         This is the virtual address of the top of the stack and unless some RAM functions are
                                       defined it is also the top of the RAM.  In this case its value is 0xA0020000.

      (unsigned char *)&_splim         This is the virtual address of the top of the heap and represents the start of free
                                       and unallocated memory.

      (unsigned char *)&_heap          This is the virtual address of the top of the memory allocated by the compiler (static
                                       variables, etc)

      (unsigned int)&_min_stack_size   This is the number of bytes allocated to the stack.  No run time checking is performed
                                       and this value is only used by the linker to warn if memory is over allocated.


  The RAM memory map looks like this:

  |--------------------|    <<<   0xA0002000  (Top of RAM)
  |  Functions in RAM  |
  |--------------------|    <<<   (unsigned char *)&_stack
  |                    |
  | Stack (grows down) |
  |                    |
  |--------------------|    <<<   (unsigned char *)&_stack - (unsigned int)&_min_stack_size
  |                    |
  |                    |
  |     Free RAM       |
  |                    |
  |                    |
  |--------------------|   <<<   (unsigned char *)&_splim
  |                    |
  | Heap (if allocated)|
  |                    |
  |--------------------|   <<<   (unsigned char *)&_heap
  |                    |
  |                    |
  |                    |
  |  Static RAM Vars   |
  |                    |
  |                    |
  |                    |
  |--------------------|    <<<   0xA0000000


  The variables must be defined to the C Compiler before using them.  Eg:
      extern unsigned int _stack;
      extern unsigned int _splim;
      extern unsigned int _heap;
      extern unsigned int _min_stack_size;


************************************************************************************************************************/



				// the pre Harmony peripheral libraries

#define INCLUDE_FUNCTION_DEFINES

#include "MMBasic_Includes.h"
#include "Hardware_Includes.h"
#include "Ray.h"



// memory parameters for this chip
// ===============================
// The following settings will allow MMBasic to use all the free memory on the PIC32.  If you need some RAM for
// other purposes you can declare the space needed as a static variable -or- allocate space to the heap (which
// will reduce the memory available to MMBasic) -or- change the definition of RAMEND.
// NOTE: MMBasic does not use the heap.  It has its own heap which is allocated out of its own memory space.

// The virtual address that MMBasic can start using memory.  This must be rounded up to RAMPAGESIZE.
// MMBasic uses just over 5K for static variables so, in the simple case, RAMBASE could be set to 0xA001800.
// However, the PIC32 C compiler provides us with a convenient marker (see diagram above).


// (the running thread's own, as the stacks of Commands.c: Thread.c)
volatile char *StrTmp_main[MAXTEMPSTRINGS];                                  // used to track temporary string space on the heap
volatile char StrTmpLocalIndex_main[MAXTEMPSTRINGS];                         // used to track the LocalIndex for each temporary string space on the heap
volatile char **StrTmp = StrTmp_main;
volatile char *StrTmpLocalIndex = StrTmpLocalIndex_main;
int TempLimit = MAXTEMPSTRINGS;

//unsigned char *VarTableTop;                                         // this is the top of the RAM table

unsigned int MBitsGet(void *addr);
void MBitsSet(void *addr, int bits);
//void *getheap(int size);
//unsigned int SBitsGet(void *addr);
//void SBitsSet(void *addr, int bits);
//void *getSheap(int size);
unsigned int SDBitsGet(void *addr);
void SDBitsSet(void *addr, int bits);
//void *getSDRAM(int size);
unsigned int UsedHeap(void);
void *GetStringMemory(void);
//void heapstats(char *m1);
int TempMemoryIsChanged = false;						            // used to prevent unnecessary scanning of strtmp[]
int StrTmpIndex = 0;                                                // index to the next unallocated slot in strtmp[]
//unsigned int   __attribute__ ((aligned (8))) smap[16]; //16*16*256 = 64Kbyte of memory
unsigned int *SDmap=(unsigned int *)0x30000000; //space for 16Mbyte of memory (Memory.h SDMAP_SIZE)
_Static_assert((0xD1780000 - 0x100 - 0xD0800000) / RAMPAGESIZE / PAGESPERWORD * 4 + 4 <= SDMAP_SIZE,
               "a G2's SDRAM heap needs a larger page map than SDMAP_SIZE (the in-place runtime's RAM is above it)");
unsigned int __attribute__ ((aligned (8))) mmap[65];// 64*16*256 = 256Kbyes of memory
extern unsigned int GetPokeAddr(char *p);
extern unsigned int GetPeekAddr(char *p);
#define ASMMAX 6400 // maximum number of bytes that can be copied or set by assembler routines
#define MAXCPY 3200 // tuned maximum number of bytes to copy using ZCOPY
uint8_t *tbuff=(uint8_t *)FUNEND; // buffer in fast memory for SDRAM to SDRAM copies
void *minMMheap;
uint32_t RAMBASE = 0x30008000;
// every page of the on-chip heap below this is in use (or it is below RAMBASE): where the bottom-up searches start
static unsigned char *RamLowFree = NULL;
#define RAMLOWFREE() ((RamLowFree > (unsigned char *)RAMBASE) ? RamLowFree : (unsigned char *)RAMBASE)
// and every page from this one up is in use (NULL: from RAMEND): where the top-down search for the variables' strings
// and small arrays starts (GetStringMemoryBottom), so a LOCAL string no longer walks past every global's page (23 Oct
// 2026: with 400 global strings, 20,000 LOCAL a$ took 44% longer, 90% compiled)
static unsigned char *RamHighFree = NULL;
#define RAMHIGHFREE() ((RamHighFree != NULL && RamHighFree < (unsigned char *)RAMEND) ? RamHighFree : (unsigned char *)RAMEND)
// the on-chip heap that the variables' strings leave for what must be on-chip (GetInternalMemory: the audio buffers,
// the files' descriptors, the temporaries): above the lowest free page by this much, or the strings go to SDRAM
#define RAMSTRINGRESERVE (64 * 1024)
// the SDRAM heap's: every page from this one up to SDRAMEXEC is in use (NULL: none), where GetMemory's top-down search
// starts, so a new block no longer walks past every block made before it (the variables' strings and arrays there)
static unsigned char *SdHighFree = NULL;
#define SDHIGHFREE() ((SdHighFree != NULL && SdHighFree < (unsigned char *)SDRAMEXEC) ? SdHighFree : (unsigned char *)SDRAMEXEC)
extern int CheckEmpty(char *p);
/***********************************************************************************************************************
 MMBasic commands
************************************************************************************************************************/
//__attribute__((section(".fastcode")))
//void cmd_memory(void)
//{
// PIntH(&cmd_memory);PRet();
  //chprintf(chp, "addr of fun2 is 0x%x", (uint32_t) &testITCMfun2);
//}


//__attribute__((section(".fastcode")))
//void  cmd_memory(void) {
void MIPS16 cmd_memory(void) {
#if !defined(LITE)
	char *p,*tp;
    tp = checkstring(cmdline, "PACK");
    if(tp){
        getargs(&tp,7,",");
        if(argc!=7)error("Syntax");
        int i,n=getinteger(argv[4]);
        if(n<=0)return;
        int size=getint(argv[6],1,32);
        if(!(size==1 || size==4 || size==8 || size==16 || size==32))error((char *)"Invalid size");
        int sourcesize,destinationsize;
        void *top=NULL;
        uint64_t *from=NULL;
        if(CheckEmpty((char *)argv[0])){
            sourcesize=parseintegerarray(argv[0],(int64_t **)&from, 1,1,NULL,false, NULL);
            if(sourcesize<n)error("Source array too small");
        } else from=(uint64_t *)GetPokeAddr(argv[0]);
        if(CheckEmpty((char *)argv[2])){
            destinationsize=parseintegerarray(argv[2],(int64_t **)&top, 2,1,NULL,true, NULL);
            if(destinationsize*64/size<n)error("Destination array too small");
        } else top=(void *)GetPokeAddr(argv[2]);
        if((uint32_t)from % 8)error("Source address not divisible by 8");
        if(size==1){
            uint8_t *to=(uint8_t *)top;
            for(i=0;i<n;i++){
                int s= i % 8;
                if(s==0)*to=0;
                *to |= ((*from++) & 0x1)<<s;
                if(s==7)to++;
           }
        } else if(size==4){
            uint8_t *to=(uint8_t *)top;
            for(i=0;i<n;i++){
                if((i & 1) == 0){
                    *to=(*from++) & 0xF;
                } else {
                    *to |= ((*from++) & 0xF)<<4;
                    to++;
                }
           }
        } else if(size==8){
            uint8_t *to=(uint8_t *)top;
            while(n--){
            *to++=(uint8_t)*from++;
            }
        } else if(size==16){
            uint16_t *to=(uint16_t *)top;
            if((uint32_t)to % 2)error("Destination address not divisible by 2");
            while(n--){
            *to++=(uint16_t)*from++;
            }
        } else if(size==32){
            uint32_t *to=(uint32_t *)top;
            if((uint32_t)to % 4)error("Destination address not divisible by 4");
            while(n--){
            *to++=(uint32_t)*from++;
            }
        }
        return;
    }
    tp = checkstring(cmdline, "PRINT");
    if(tp){
        char *fromp=NULL;
        int sourcesize;
        int64_t *aint;
        getargs(&tp,5,",");
        if(!(argc==5))error("Syntax");
	    if(*argv[0] == '#') argv[0]++;
		int fnbr = getint(argv[0],1,MAXOPENFILES);	// get the number
        int n=getinteger(argv[2]);
        if(CheckEmpty((char *)argv[4])){
            sourcesize=parseintegerarray(argv[4],&aint,3,1,NULL,false, NULL);
            if(sourcesize*8<n)error("Source array too small");
            fromp=(char *)aint;
        } else {
            fromp=(char *)GetPeekAddr(argv[4]);
        }
        if (FileTable[fnbr].com > MAXCOMPORTS)
        {
            FilePutStr(n, fromp, fnbr);
        }
        else error("File % not open",fnbr);
        return;
    }
    tp = checkstring(cmdline, "INPUT");
    if(tp){
        char *fromp=NULL;
        int sourcesize;
        int64_t *aint;
        getargs(&tp,5,",");
        if(!(argc==5))error("Syntax");
	    if(*argv[0] == '#') argv[0]++;
		int fnbr = getint(argv[0],1,MAXOPENFILES);	// get the number
        int n=getinteger(argv[2]);
        if(CheckEmpty((char *)argv[4])){
            sourcesize=parseintegerarray(argv[4],&aint,3,1,NULL,false, NULL);
            if(sourcesize*8<n)error("Source array too small");
            fromp=(char *)aint;
        } else {
            fromp=(char *)GetPokeAddr(argv[4]);
        }
        if (FileTable[fnbr].com > MAXCOMPORTS)
        {
            {
                unsigned int got = 0;                               // (byte by byte it stopped a byte early at the end: the PicoMite's 6.02.01RC9)
                FileGetData(fnbr, fromp, n, &got);
                if(got != (unsigned int)n) error("End of file");
            }
        }
        else error("File % not open",fnbr);
        return;
    }
    tp = checkstring(cmdline, "UNPACK");
    if(tp){
        getargs(&tp,7,",");
        if(argc!=7)error("Syntax");
        int i,n=getinteger(argv[4]);
        if(n<=0)return;
        int size=getint(argv[6],1,32);
        if(!(size==1 || size==4 || size==8 || size==16 || size==32))error((char *)"Invalid size");
        int sourcesize,destinationsize;
        uint64_t *to=NULL;
        void *fromp=NULL;
        if(CheckEmpty((char *)argv[0])){
            sourcesize=parseintegerarray(argv[0],(int64_t **)&fromp, 1,1,NULL,false, NULL);
            if(sourcesize*64/size<n)error("Source array too small");
        } else {
            fromp=(void*)GetPokeAddr(argv[0]);
        }
        if(CheckEmpty((char *)argv[2])){
            destinationsize=parseintegerarray(argv[2],(int64_t **)&to, 2,1,NULL,true, NULL);
            if(n>destinationsize)error("Destination array too small");
        } else to=(uint64_t *)GetPokeAddr(argv[2]);
        if((uint32_t)to % 8)error("Source address not divisible by 8");
        if(size==1){
            uint8_t *from=(uint8_t *)fromp;
            for(i=0;i<n;i++){
                int s= i % 8;
                *to++ = ((*from & (1<<s)) ? 1 : 0);
                if(s==7)from++;
           }

        } else if(size==4){
            uint8_t *from=(uint8_t *)fromp;
            for(i=0;i<n;i++){
                if((i & 1) == 0){
                    *to++=(*from) & 0xF;
                } else {
                    *to++ = (*from) >> 4;
                    from++;
                }
           }
        } else if(size==8){
            uint8_t *from=(uint8_t *)fromp;
            while(n--){
            *to++=(uint64_t)*from++;
            }
        } else if(size==16){
            uint16_t *from=(uint16_t *)fromp;
            if((uint32_t)from % 2)error("Source address not divisible by 2");
            while(n--){
            *to++=(uint64_t)*from++;
            }
        } else if(size==32){
            uint32_t *from=(uint32_t *)fromp;
            if((uint32_t)from % 4)error("Source address not divisible by 4");
            while(n--){
            *to++=(uint64_t)*from++;
            }
        }
        return;
    }
    tp = checkstring(cmdline, "COPY");
    if(tp){
    	if((p = checkstring(tp, "INTEGER"))) {
    		int stepin=1, stepout=1;
        	getargs(&p,9,",");
        	if(argc<5)error("Syntax");
        	int n=getinteger(argv[4]);
        	if(n<=0)return;
         	uint64_t *from=(uint64_t *)GetPokeAddr(argv[0]);
         	uint64_t *to=(uint64_t *)GetPokeAddr(argv[2]);
        	if((uint32_t)from % 8)error("Address not divisible by 8");
        	if((uint32_t)to % 8)error("Address not divisible by 8");
        	if(argc>=7 && *argv[6])stepin=getint(argv[6],0,0xFFFF);
        	if(argc==9)stepout=getint(argv[8],0,0xFFFF);
        	if(stepin==1 && stepout==1)mycopy(to, from, n*8);
        	else{
            	while(n--){
            		*to=*from;
            		to+=stepout;
            		from+=stepin;
            	}
        	}
    		return;
    	}
    	if((p = checkstring(tp, "FLOAT"))) {
    		int stepin=1, stepout=1;
        	getargs(&p,9,","); //assume byte
        	if(argc<5)error("Syntax");
        	int n=getinteger(argv[4]);
        	if(n<=0)return;
        	MMFLOAT *from=(MMFLOAT *)GetPokeAddr(argv[0]);
        	MMFLOAT *to=(MMFLOAT *)GetPokeAddr(argv[2]);
        	if((uint32_t)from % 8)error("Address not divisible by 8");
        	if((uint32_t)to % 8)error("Address not divisible by 8");
        	if(argc>=7 && *argv[6])stepin=getint(argv[6],0,0xFFFF);
        	if(argc==9)stepout=getint(argv[8],0,0xFFFF);
        	if(n<=0)return;
        	if(stepin==1 && stepout==1)mycopy(to, from, n*8);
        	else{
            	while(n--){
            		*to=*from;
            		to+=stepout;
            		from+=stepin;
            	}
        	}
    		return;
    	}
    	getargs(&tp,9,",");
    	if(argc!=5 && !(argc>5 && PicoFlavour() != PICO_NONE))error("Syntax");
    	char *from=(char *)GetPeekAddr(argv[0]);
    	char *to=(char *)GetPokeAddr(argv[2]);
    	int n=getinteger(argv[4]);
    	if(argc>5){                                                 // the PicoMite's steps in and out for bytes
    		int stepin=1, stepout=1;
    		if(argc>=7 && *argv[6])stepin=getint(argv[6],0,0xFFFF);
    		if(argc==9)stepout=getint(argv[8],0,0xFFFF);
    		if(n<=0)return;
    		if(stepin!=1 || stepout!=1){
    			if(from<to){                                        // (from the end, as they may overlap)
    				from+=(n-1)*stepin;
    				to+=(n-1)*stepout;
    				stepin=-stepin;
    				stepout=-stepout;
    			}
    			while(n--){
    				*to=*from;
    				to+=stepout;
    				from+=stepin;
    			}
    			return;
    		}
    	}
    	mycopy(to, from, n);
    	return;
    }
    tp = checkstring(cmdline, "SET");
    if(tp){
    	char *p;
    	if((p = checkstring(tp, "BYTE"))) {
        	getargs(&p,5,","); //assume byte
        	if(argc!=5)error("Syntax");
         	char *to=(char *)GetPokeAddr(argv[0]);
         	int val=getint(argv[2],0,255);
        	int n=getinteger(argv[4]);
        	if(n<=0)return;
        	mymemset(to, val, n);
    		return;
    	}
    	if((p = checkstring(tp, "SHORT"))) {
        	getargs(&p,5,","); //assume byte
        	if(argc!=5)error("Syntax");
         	char *to=(char *)GetPokeAddr(argv[0]);
        	if((uint32_t)to % 2)error("Address not divisible by 2");
        	char *q=(char *)to;
        	union {
        		uint8_t c[4];
    			uint16_t a[2];
    			uint32_t b;
    		}data;
    		data.a[0]=getint(argv[2],0,65535);
    		data.a[1]=data.a[0];
        	int n=getinteger(argv[4]);
        	if(n<=0)return;
        	if((uint32_t)to & 3){ //get to word boundary
        		*q++=data.c[0];
        		*q++=data.c[1];
        		n--;
        	}
        	while(n>ASMMAX/2){
        		myset(q,data.b,ASMMAX);
        		n-=ASMMAX/2;
        		q+=ASMMAX;
        	}
        	if(n>1){
        		myset(q,data.b,n<<1);
        	}
        	if(n & 1){
        		q+=((n>>1)<<1);
        		*q++=data.c[0];
        		*q++=data.c[1];
        	}
    		return;
    	}
    	if((p = checkstring(tp, "WORD"))) {
        	getargs(&p,5,",");
        	if(argc!=5)error("Syntax");
         	char *to=(char *)GetPokeAddr(argv[0]);
        	if((uint32_t)to % 4)error("Address not divisible by 4");
        	char *q=(char *)to;
        	uint32_t data;
    		data=getinteger(argv[2]) & 0xFFFFFFFF;
        	int n=getinteger(argv[4]);
        	if(n<=0)return;
        	while(n>ASMMAX/4){
        		myset(q,data,ASMMAX);
        		n-=ASMMAX/4;
        		q+=ASMMAX;
        	}
        	if(n)myset(q,data,n<<2);
    		return;
    	}
    	if((p = checkstring(tp, "INTEGER"))) {
    		int stepin=1;
        	getargs(&p,7,",");
        	if(argc<5)error("Syntax");
         	uint64_t *to=(uint64_t *)GetPokeAddr(argv[0]);
        	if((uint32_t)to % 8)error("Address not divisible by 8");
        	int64_t data;
    		data=getinteger(argv[2]);
        	int n=getinteger(argv[4]);
        	if(argc==7)stepin=getint(argv[6],0,0xFFFF);
        	if(n<=0)return;
        	if(stepin==1)while(n--)*to++=data;
        	else{
            	while(n--){
            		*to=data;
            		to+=stepin;
            	}
        	}
    		return;
    	}
    	if((p = checkstring(tp, "FLOAT"))) {
    		int stepin=1;
        	getargs(&p,7,","); //assume byte
        	if(argc<5)error("Syntax");
        	MMFLOAT *to=(MMFLOAT *)GetPokeAddr(argv[0]);
        	if((uint32_t)to % 8)error("Address not divisible by 8");
        	MMFLOAT data;
    		data=getnumber(argv[2]);
        	int n=getinteger(argv[4]);
           	if(argc==7)stepin=getint(argv[6],0,0xFFFF);
        	if(n<=0)return;
        	if(stepin==1)while(n--)*to++=data;
        	else{
            	while(n--){
            		*to=data;
            		to+=stepin;
            	}
        	}
    		return;
    	}
    	getargs(&tp,5,","); //assume byte
    	if(argc!=5)error("Syntax");
     	char *to=(char *)GetPokeAddr(argv[0]);
     	int val=getint(argv[2],0,255);
    	int n=getinteger(argv[4]);
    	if(n<=0)return;
    	mymemset(to, val, n);
    	return;
    }
    int i, j, var, nbr, vsize, VarCnt;
    int ProgramSize, ProgramPercent, VarSize, VarPercent, GeneralSize, GeneralPercent, SavedVarSize, SavedVarSizeK, SavedVarPercent, SavedVarCnt;
    int CFunctSize, CFunctSizeK, CFunctNbr, CFunctPercent, FontSize, FontSizeK, FontNbr, FontPercent;
    unsigned int CurrentRAM, *pint;
	OutputRedirect(cmdline);                                        // MEMORY #n
	SCB_CleanInvalidateDCache();
    CurrentRAM = ((unsigned int)RAMEND - (unsigned int)RAMBASE) + ((unsigned int)SDRAMEXEC - (unsigned int)SDRAMBASE) ;   // (not the executable window)

    // calculate the space allocated to variables on the heap
    for(i = VarCnt = vsize = var = 0; var < MAXVARS; var++) {
        if(VREC(var)->type == T_NOTYPE || VREC(var)->type == T_BLOCKED) continue;   // (a blocked slot is no variable)
        VarCnt++;  vsize += sizeof(struct s_vartbl);
        if(VREC(var)->val.s == NULL) continue;
        if(VREC(var)->type & T_PTR) continue;
        nbr = DimUpper(VREC(var)->dimtbl[0]) + 1 - OptionBase;
        if(DimIsAllocated(VREC(var)->dimtbl[0])) {
            for(j = 1; j < MAXDIM && !DimIsEnd(VREC(var)->dimtbl[j]); j++)
                nbr *= (DimUpper(VREC(var)->dimtbl[j]) + 1 - OptionBase);
            if(VREC(var)->type & T_NBR)
                i += MRoundUp(nbr * sizeof(MMFLOAT));
            else if(VREC(var)->type & T_INT)
                i += MRoundUp(nbr * sizeof(long long int));
            else if(VREC(var)->type & T_STRUCT)
                i += VREC(var)->size < g_structcnt ? MRoundUp(nbr * g_structtbl[VREC(var)->size]->total_size) : 0;
            else
                i += MRoundUp(nbr * (VREC(var)->size + 1));
        } else if(VREC(var)->type & T_STR)
            i += STRINGSIZE;
        else if((VREC(var)->type & T_STRUCT) && VREC(var)->size < g_structcnt)
            i += MRoundUp(g_structtbl[VREC(var)->size]->total_size);
    }
    VarSize = (vsize + i + 512)/1024;                               // this is the memory allocated to variables
    VarPercent = ((vsize + i) * 100)/CurrentRAM;
    if(VarCnt && VarSize == 0) VarPercent = VarSize = 1;            // adjust if it is zero and we have some variables
    i = UsedHeap() - i - VarChunkBytes();                           // (the globals' records are counted above, not as General)
    if(i < 0) i = 0;
    GeneralSize = (i + 512)/1024; GeneralPercent = (i * 100)/CurrentRAM;
    // count the space used by saved variables (in flash)
    p = (char *)SAVED_VAR_RAM_ADDR;
    SavedVarCnt = 0;
    while(!(*p == 0 || *p == 0xff)) {
        unsigned char type, array;
        SavedVarCnt++;
        type = *p++;
        array = type & 0x80;  type &= 0x7f;                         // set array to true if it is an array
        if(!(type==T_INT || type==T_STR || type==T_NBR)){
        	ClearSavedVars();
        	SavedVarCnt=0;
        	break;
        }
        p += strlen(p) + 1;
        if(array)
            p += (p[0] | p[1] << 8 | p[2] << 16| p[3] << 24) + 4;
        else {
            if(type &  T_NBR)
                p += sizeof(MMFLOAT);
            else if(type &  T_INT)
                p += sizeof(long long int);
            else
                p += *p + 1;
        }
    }
    SavedVarSize = p - (char *)SAVED_VAR_RAM_ADDR;
    SavedVarSizeK = (SavedVarSize + 512) / 1024;
    SavedVarPercent = (SavedVarSize * 100) / (PROG_FLASH_SIZE + SAVED_VAR_RAM_SIZE);
    if(SavedVarCnt && SavedVarSizeK == 0) SavedVarPercent = SavedVarSizeK = 1;        // adjust if it is zero and we have some variables

    // count the space used by CFunctions, CSubs and fonts
    CFunctSize = CFunctNbr = FontSize = FontNbr = 0;
    pint = (unsigned int *)CFunctionFlash;
    while(*pint != 0xffffffff) {
        if(*pint <FONT_TABLE_SIZE) {
            pint++;
            FontNbr++;
            FontSize += *pint + 8;
        } else {
            pint++;
            CFunctNbr++;
            CFunctSize += *pint + 8;
        }
        pint += (*pint + 4) / sizeof(unsigned int);
    }
    CFunctPercent = (CFunctSize * 100) /  (PROG_FLASH_SIZE + SAVED_VAR_RAM_SIZE);
    CFunctSizeK = (CFunctSize + 512) / 1024;
    if(CFunctNbr && CFunctSizeK == 0) CFunctPercent = CFunctSizeK = 1;              // adjust if it is zero and we have some functions
    FontPercent = (FontSize * 100) /  (PROG_FLASH_SIZE + SAVED_VAR_RAM_SIZE);
    FontSizeK = (FontSize + 512) / 1024;
    if(FontNbr && FontSizeK == 0) FontPercent = FontSizeK = 1;                      // adjust if it is zero and we have some functions

    // count the number of lines in the program
    p = (char *)ProgMemory;
    i = 0;
    while(*p != 0xff) {                                             // skip if program memory is erased
        if(*p == 0) p++;                                            // if it is at the end of an element skip the zero marker
        if(*p == 0) break;                                          // end of the program or module
        if(*p == T_NEWLINE) {
            if(LHDR_LINE(p) || LHDR_FILE(p) == 1) i++;              // count the line (not an #INCLUDE file's name line)
            p += T_NEWLINE_HDR;                                     // skip over the line's header
        }
        if(*p == T_LINENBR) p += 3;                                 // skip over the line number
        skipspace(p);
        if(p[0] == T_LABEL) p += p[1] + 2;                          // skip over the label
        while(*p) p++;                                              // look for the zero marking the start of an element
    }
    if(SymTabProg != NULL) p = (char *)SymTabProg + SymTabProg->size;  // the symbol table is the program's too (Symbols.h)
    ProgramSize = ((p - ProgMemory) + 512)/1024;
    ProgramPercent = ((p - ProgMemory) * 100)/(PROG_FLASH_SIZE + SAVED_VAR_RAM_SIZE);
    if(ProgramPercent > 100) ProgramPercent = 100;
    if(i && ProgramSize == 0) ProgramPercent = ProgramSize = 1;                                        // adjust if it is zero and we have some lines

    MMPrintString("Program:\r\n");
    IntToStrPad(inpbuf, ProgramSize, ' ', 4, 10); strcat(inpbuf, "K (");
    IntToStrPad(inpbuf + strlen(inpbuf), ProgramPercent, ' ', 2, 10); strcat(inpbuf, "%) Program (");
    IntToStr(inpbuf + strlen(inpbuf), i, 10); strcat(inpbuf, " lines)\r\n");
	MMPrintString(inpbuf);

    if(CFunctNbr) {
        IntToStrPad(inpbuf, CFunctSizeK, ' ', 4, 10); strcat(inpbuf, "K (");
        IntToStrPad(inpbuf + strlen(inpbuf), CFunctPercent, ' ', 2, 10); strcat(inpbuf, "%) "); MMPrintString(inpbuf);
        IntToStr(inpbuf, CFunctNbr, 10); strcat(inpbuf, " Embedded C Routine"); strcat(inpbuf, CFunctNbr == 1 ? "\r\n":"s\r\n");
        MMPrintString(inpbuf);
    }

    if(FontNbr) {
        IntToStrPad(inpbuf, FontSizeK, ' ', 4, 10); strcat(inpbuf, "K (");
        IntToStrPad(inpbuf + strlen(inpbuf), FontPercent, ' ', 2, 10); strcat(inpbuf, "%) "); MMPrintString(inpbuf);
        IntToStr(inpbuf, FontNbr, 10); strcat(inpbuf, " Embedded Fonts"); strcat(inpbuf, FontNbr == 1 ? "\r\n":"s\r\n");
        MMPrintString(inpbuf);
    }

    if(SavedVarCnt) {
        IntToStrPad(inpbuf, SavedVarSizeK, ' ', 4, 10); strcat(inpbuf, "K (");
        IntToStrPad(inpbuf + strlen(inpbuf), SavedVarPercent, ' ', 2, 10); strcat(inpbuf, "%)");
        IntToStrPad(inpbuf + strlen(inpbuf), SavedVarCnt, ' ', 2, 10); strcat(inpbuf, " Saved Variable"); strcat(inpbuf, SavedVarCnt == 1 ? " (":"s (");
        IntToStr(inpbuf + strlen(inpbuf), SavedVarSize, 10); strcat(inpbuf, " bytes)\r\n");
        MMPrintString(inpbuf);
    }

    IntToStrPad(inpbuf, ((PROG_FLASH_SIZE + SAVED_VAR_RAM_SIZE) + 512)/1024 - ProgramSize - CFunctSizeK - FontSizeK - SavedVarSizeK , ' ', 4, 10); strcat(inpbuf, "K (");
    IntToStrPad(inpbuf + strlen(inpbuf), 100 - ProgramPercent - CFunctPercent - FontPercent - SavedVarPercent , ' ', 2, 10); strcat(inpbuf, "%) Free\r\n");
	MMPrintString(inpbuf);

    if(LibPresent()) {                                              // the library (Library.c), as the PicoMite reports it
        int maxk = 128, libk, libpc, lines = 0;
        int len = LibraryImageValid((unsigned char *)LibMemory, maxk * 1024);
        for(p = LibMemory; *p == T_NEWLINE; p = NextLine(p)) if(LHDR_LINE(p)) lines++;
        libk = (len + 512) / 1024;
        if(libk == 0) libk = 1;
        libpc = libk * 100 / maxk;
        if(libpc == 0) libpc = 1;
        MMPrintString("\r\nLibrary:\r\n");
        IntToStrPad(inpbuf, libk, ' ', 4, 10); strcat(inpbuf, "K (");
        IntToStrPad(inpbuf + strlen(inpbuf), libpc, ' ', 2, 10); strcat(inpbuf, "%) Library (");
        IntToStr(inpbuf + strlen(inpbuf), lines, 10);
        strcat(inpbuf, RamLibMemory != NULL ? " lines, in RAM)\r\n" : " lines, in flash)\r\n");
        MMPrintString(inpbuf);
        IntToStrPad(inpbuf, maxk - libk, ' ', 4, 10); strcat(inpbuf, "K (");
        IntToStrPad(inpbuf + strlen(inpbuf), 100 - libpc, ' ', 2, 10); strcat(inpbuf, "%) Free\r\n");
        MMPrintString(inpbuf);
    }

    MMPrintString("\r\nData:\r\n");
    IntToStrPad(inpbuf, VarSize, ' ', 4, 10); strcat(inpbuf, "K (");
    IntToStrPad(inpbuf + strlen(inpbuf), VarPercent, ' ', 2, 10); strcat(inpbuf, "%) ");
    IntToStr(inpbuf + strlen(inpbuf), VarCnt, 10); strcat(inpbuf, " Variable"); strcat(inpbuf, VarCnt == 1 ? "\r\n":"s\r\n");
	MMPrintString(inpbuf);

    IntToStrPad(inpbuf, GeneralSize, ' ', 4, 10); strcat(inpbuf, "K (");
    IntToStrPad(inpbuf + strlen(inpbuf), GeneralPercent, ' ', 2, 10); strcat(inpbuf, "%) General\r\n");
	MMPrintString(inpbuf);

    IntToStrPad(inpbuf, (CurrentRAM + 512)/1024 - VarSize - GeneralSize, ' ', 4, 10); strcat(inpbuf, "K (");
    IntToStrPad(inpbuf + strlen(inpbuf), 100 - VarPercent - GeneralPercent, ' ', 2, 10); strcat(inpbuf, "%) Free\r\n");
	MMPrintString(inpbuf);
    {   // the program's threads, run from a program (Thread.c): their stacks and records, part of General and the
        int tk, tn = ThreadMemory(&tk);                             // on-chip heap
        if(tn) {
            IntToStrPad(inpbuf, tk, ' ', 4, 10);
            strcat(inpbuf, "K      ");
            IntToStr(inpbuf + strlen(inpbuf), tn, 10);
            strcat(inpbuf, tn == 1 ? " Thread (its stack and the records)\r\n" : " Threads (their stacks and the records)\r\n");
            MMPrintString(inpbuf);
        }
    }
    ConsoleRedirect = 0;
#else
    // count the number of lines in the program
    char *p = ProgMemory;
	while(*p != 0xff) {                                             // skip if program memory is erased
        if(*p == 0) p++;                                            // if it is at the end of an element skip the zero marker
        if(*p == 0) break;                                          // end of the program or module
        if(*p == T_NEWLINE) p += T_NEWLINE_HDR;                     // skip over the line's header
        if(*p == T_LINENBR) p += 3;                                 // skip over the line number
		skipspace(p);
		if(p[0] == T_LABEL) p += p[1] + 2;							// skip over the label
		while(*p) p++;												// look for the zero marking the start of an element
    }
    IntToStr(inpbuf, ((Option.ProgFlashSize - (p - ProgMemory)) + 512)/1024, 10);
    MMPrintString(inpbuf); MMPrintString("K free flash");
#endif
}



/***********************************************************************************************************************
 Public memory management functions
************************************************************************************************************************/

/* all memory allocation (except for the heap) is made by m_alloc()
   memory layout used by MMBasic:

          |------MMBasic Heap -|    <<<   This is the end of the RAM allocated to MMBasic (defined as RAMEND)
          |                    |
          |    Variable Data   |
          |(allocated downward)|
          |         \/         |
          | -----------------  |  vartbl is hashed and not in heap.
          |         /\         |
          |   Temporary Memory |
          | (allocated upwards)|
          |--------------------|   <<<   RAMBASE
                                         This is the start of the RAM allocated to MMBasic (defined as RAMBASE)

   m_alloc(size) is called when the program is running and whenever the variable table needs to be expanded

   Separately calls are made to GetMemory() and FreeMemory() to allocate or free space on the heap (which grows downward
   towards the variable table).  While the program is running an out of memory situation will occur when the space between
   the heap (growing downwards) and the variable table (growing up) reaches zero.

*/
/* The copies and fills (rewritten 17 Oct: Peter). One copy, copy_any, behind every old name, and one fill, myset,
   behind mymemset. Forward (as before: no caller overlaps a later part of its source), any size, any alignment, any
   memory, and never an unaligned word access, which the M7 allows but slowly, and more slowly still into SDRAM over
   the FMC. The destination is brought to a word boundary a byte at a time; a source then in step is copied a word
   at a time; one out of step is read a word at a time and shifted into place. From 64 bytes a word copy is an
   8-register LDM/STM loop, except into SDRAM below 4 KB, where four single stores at a time beat the bursts (measured
   17 Oct, cycles for 256 bytes: D2 to D2 113 against 150, D2 to SDRAM 255 against 424). copy_words (the FPU's
   128-byte transfers) was no faster than the LDM/STM loop at any size, and saving s16-s31 cost it 107 cycles a call:
   it has gone. The entry points are in ITCM with the cores, so a caller there reaches them without a veneer.
   Both in SDRAM, a large copy goes through tbuff (on-chip) a block at a time: reading a
   block and then writing it turns the SDRAM's bus round less often. */

// k words, eight a time by LDM/STM, then one a time
static void ITCM_CODE __attribute__((noinline, naked)) copy_ldm8(uint32_t *wd, const uint32_t *ws, int k) {
    __asm volatile(
        "push {r4-r10}\n"
        "1: subs r2, #8\n"
        "blt 2f\n"
        "ldm r1!, {r3-r10}\n"
        "stm r0!, {r3-r10}\n"
        "b 1b\n"
        "2: adds r2, #8\n"
        "beq 4f\n"
        "3: ldr r3, [r1], #4\n"
        "str r3, [r0], #4\n"
        "subs r2, #1\n"
        "bne 3b\n"
        "4: pop {r4-r10}\n"
        "bx lr\n");
}

// the copy itself: no blocks through tbuff, no routinechecks
static void ITCM_CODE __attribute__((optimize("no-tree-loop-distribute-patterns"))) copy_core(uint8_t *d, const uint8_t *s, int n) {   // (its loops must not become calls to memcpy: that is this)
    int w;
    if(n < 16) {
        while(n-- > 0) *d++ = *s++;
        return;
    }
    while((uint32_t)d & 3) {                                        // the destination to a word boundary
        *d++ = *s++;
        n--;
    }
    w = n >> 2;
    if(((uint32_t)s & 3) == 0) {                                    // the source in step: word for word
        if(w >= 16 && ((uint32_t)d < 0xC0000000 || w >= 1024)) copy_ldm8((uint32_t *)d, (const uint32_t *)s, w);
        else {
            uint32_t *wd = (uint32_t *)d;
            const uint32_t *ws = (const uint32_t *)s;
            int k = w;
            while(k >= 4) {
                uint32_t a = ws[0], b = ws[1], c = ws[2], e = ws[3];
                wd[0] = a; wd[1] = b; wd[2] = c; wd[3] = e;
                ws += 4; wd += 4; k -= 4;
            }
            while(k--) *wd++ = *ws++;
        }
    } else {                                                        // out of step: whole words read, shifted into place
        int sh = ((uint32_t)s & 3) * 8;                             // (the last word read holds the last byte wanted)
        const uint32_t *ws = (const uint32_t *)((uint32_t)s & ~3);
        uint32_t *wd = (uint32_t *)d, cur = *ws++;
        for(int k = w; k > 0; k--) {
            uint32_t nxt = *ws++;
            *wd++ = (cur >> sh) | (nxt << (32 - sh));
            cur = nxt;
        }
    }
    d += w << 2;
    s += w << 2;
    n &= 3;
    while(n--) *d++ = *s++;
}

// a copy; checks (mycopy's) sees to the audio and USB between the blocks of a large one from SDRAM to SDRAM, which a
// copy made from inside them must not (mycopysafe's: the audio's own buffers)
static void ITCM_CODE copy_any(void *out, const void *in, int n, int checks) {
    uint8_t *d = (uint8_t *)out;
    const uint8_t *s = (const uint8_t *)in;
    if(n <= 0 || d == s) return;
    if(n >= 256 && ((uint32_t)d & 0x80000000) && ((uint32_t)s & 0x80000000)) {
        uint8_t *t = tbuff + ((uint32_t)d & 3);                     // in step with the destination: the writes word for word
        while(n > 0) {
            int k = n > TBUFFSIZE - 4 ? TBUFFSIZE - 4 : n;
            copy_core(t, s, k);
            copy_core(d, t, k);
            d += k; s += k; n -= k;
            if(checks) routinechecks(1);
        }
        return;
    }
    copy_core(d, s, n);
}

void ITCM_CODE mycopy(void *out, const void *in, int n) {
    copy_any(out, in, n, 1);
}

void ITCM_CODE mycopysafe(void *out, const void *in, int n) {
    copy_any(out, in, n, 0);
}

// (assember.S's was the loopless copy: the same, without the blocks through tbuff)
void ITCM_CODE mycpy(void *out, const void *in, int n) {
    copy_core((uint8_t *)out, (const uint8_t *)in, n);
}

// a row for PageCopy's moves (docopy): whole words, then the audio and USB seen to
void ITCM_CODE zcopy(void *out, const void *in, int n) {
    copy_any(out, in, n & ~3, 0);
    routinechecks(1);
}

// n bytes of the 32-bit pattern v, its bytes in order from out (a byte four times, a halfword twice, a 32-bit
// colour): the head a byte at a time, then aligned words of the pattern turned to keep its phase
void ITCM_CODE __attribute__((optimize("no-tree-loop-distribute-patterns"))) myset(void *out, uint32_t v, int n) {
    uint8_t *d = (uint8_t *)out;
    uint32_t *wd;
    int w;
    while(((uint32_t)d & 3) && n > 0) {
        *d++ = v;
        v = (v >> 8) | (v << 24);
        n--;
    }
    if(n <= 0) return;
    wd = (uint32_t *)d;
    w = n >> 2;
    while(w >= 8) {
        wd[0] = v; wd[1] = v; wd[2] = v; wd[3] = v; wd[4] = v; wd[5] = v; wd[6] = v; wd[7] = v;
        wd += 8; w -= 8;
    }
    while(w--) *wd++ = v;
    d = (uint8_t *)wd;
    n &= 3;
    while(n--) {
        *d++ = v;
        v = (v >> 8) | (v << 24);
    }
}

void ITCM_CODE mymemset(void *out, uint32_t in, int n) {
    myset(out, (in & 0xFF) * 0x01010101u, n);
}

// the C library's names, which GCC also calls for a structure's copy: newlib-nano's are byte loops. These are reentrant
// and never call routinechecks, so an interrupt, FatFs or the C library may use them anywhere.
void * ITCM_CODE memcpy(void *d, const void *s, size_t n) {
    copy_core((uint8_t *)d, (const uint8_t *)s, (int)n);
    return d;
}

void * ITCM_CODE memset(void *d, int c, size_t n) {
    myset(d, (c & 0xFF) * 0x01010101u, (int)n);
    return d;
}

// overlapping: forward when the destination is below the source (or clear of it), else back from the end
void * ITCM_CODE __attribute__((optimize("no-tree-loop-distribute-patterns"))) memmove(void *d, const void *s, size_t n) {
    uint8_t *dp = (uint8_t *)d;
    const uint8_t *sp = (const uint8_t *)s;
    if(dp <= sp || dp >= sp + n) copy_core(dp, sp, (int)n);
    else {
        dp += n; sp += n;
        while(n--) *--dp = *--sp;
    }
    return d;
}







void m_alloc(int size) {
    // every time the variable table is increased this must be called to verify that enough memory is free
    vartbl = (struct s_vartbl *)SRAMBASE;                           // the locals' records,
    slotrec = (struct s_vartbl **)SLOTRECBASE;   // then each variable number's record
    memset(vartbl,0,SRAMEND-SRAMBASE);
    VarChunksForget();                                              // the globals' records went with the heap
    /*    VarTableTop = (unsigned char *)vartbl + MRoundUp(size);
    if(SBitsGet(VarTableTop) & PUSED) {
        LocalIndex = 0;
        ClearTempMemory();                                          // hopefully this will give us enough memory to print the prompt
        error("Not enough variable memory");
    }*/
}


// Get a temporary buffer of any size, returns a pointer to the buffer
// The space only lasts for the length of the command or in the case of a sub/fun until it has exited.
// A pointer to the space is also saved in strtmp[] so that the memory can be automatically freed at the end of the command
// StrTmpLocalIndex[] is used to track the sub/fun nesting level at which it was created
void *GetTempMemory(int NbrBytes) {
    if(StrTmpIndex >= TempLimit) error("Not enough temporary memory");
    StrTmpLocalIndex[StrTmpIndex] = LocalIndex;
    StrTmp[StrTmpIndex] = (NbrBytes > 8192 ? GetMemory(NbrBytes) :GetInternalMemory(NbrBytes));
   // StrTmp[StrTmpIndex] = (NbrBytes > 8192 ? GetMemory(NbrBytes) :GetSystemMemory(NbrBytes)); //Get from bottom up

    TempMemoryIsChanged = true;
    return (void *)StrTmp[StrTmpIndex++];
}


// GetTempMemory's, but NULL when the heap has no room (or the list of temporary blocks is full) instead of the error:
// a block whose failure the caller reports once it has tidied up (LOAD JPG's coefficient store for a progressive
// file, with the file open). From the SDRAM heap whatever its size; freed with the others at the command's end.
void *GetTempMemoryNull(size_t NbrBytes) {
    void *p;
    if(StrTmpIndex >= TempLimit) return NULL;
    if((p = GetMemoryNull(NbrBytes)) == NULL) return NULL;
    StrTmpLocalIndex[StrTmpIndex] = LocalIndex;
    StrTmp[StrTmpIndex++] = p;
    TempMemoryIsChanged = true;
    return p;
}


// get a temporary string buffer
// this is used by many BASIC string functions.  The space only lasts for the length of the command.
void *GetTempStrMemory(void) {
    if(StrTmpIndex >= TempLimit) error("Not enough temporary string memory");
    StrTmpLocalIndex[StrTmpIndex] = LocalIndex;
    StrTmp[StrTmpIndex] = GetStringMemory();
    TempMemoryIsChanged = true;
    return (void *)StrTmp[StrTmpIndex++];
}

// clear any temporary string spaces (these last for just the life of a command) and return the memory to the heap
// this will not clear memory allocated with a local index less than LocalIndex, sub/funs will increment LocalIndex
// and this prevents the automatic use of ClearTempMemory from clearing memory allocated before calling the sub/fun
void ClearTempMemory(void) {
    TempMemoryIsChanged = false;
    while(StrTmpIndex > 0) {
        if(StrTmpLocalIndex[StrTmpIndex - 1] >= LocalIndex) {
            StrTmpIndex--;
            FreeMemory((char *)StrTmp[StrTmpIndex]);
            StrTmp[StrTmpIndex] = NULL;
        } else
            break;
    }
}



/* the temporary memory got since TempMemoryMark() freed: what a piece of C code took for itself, where nothing clears
   it for a while (the editor's and the file manager's Print Screen: ScreenShot) or nothing may (a running program's,
   whose statement's temporary memory is still in use) */
int TempMemoryMark(void) {
    return StrTmpIndex;
}
void ClearTempMemoryTo(int mark) {
    while(StrTmpIndex > mark) {
        StrTmpIndex--;
        FreeMemorySafe((void *)&StrTmp[StrTmpIndex]);
    }
}

void ClearSpecificTempMemory(void *addr) {
    int i;
    for(i = 0; i < StrTmpIndex; i++) {
        if(StrTmp[i] == addr) {
            FreeMemorySafe((void *)&addr);
            StrTmp[i] = NULL;
            StrTmpIndex--;
            while(i < StrTmpIndex) {
                StrTmp[i] = StrTmp[i + 1];
                StrTmpLocalIndex[i] = StrTmpLocalIndex[i + 1];
                i++;
            }
            return;
        }
    }
}


int MemSize(void *addr){ //returns the amount of heap memory allocated to an address
    int i=0;
    int bits;
        if(addr >= (void *)RAMBASE && addr < (void *)RAMEND){
            do {
            	bits = MBitsGet(addr);
            	addr += RAMPAGESIZE;
            	i+=RAMPAGESIZE;
            } while(bits != (PUSED | PLAST));
        } else if(addr >= (void *)SDRAMBASE && addr < (void *)SDRAMEND){
            do {
            	bits = SDBitsGet(addr);
            	addr += RAMPAGESIZE;
            	i+=RAMPAGESIZE;
            } while(bits != (PUSED | PLAST));
        }
    return i;
}

void FreeSDMemory(void *addr) {
    int bits;
    if(!(SDBitsGet(addr) & PUSED)) return;                          // not in use: freed already (a stale pointer after
                                                                    // a heap wipe). Walking on from it would free every
                                                                    // page up to the next block's last, which could be a
                                                                    // block kept above the heap (Bluetooth's, the network's)
    do {
        bits = SDBitsGet(addr);
        SDBitsSet(addr, 0);
        addr += RAMPAGESIZE;
    } while(bits != (PUSED | PLAST));
    if(SdHighFree != NULL && (unsigned char *)addr > SdHighFree) SdHighFree = (unsigned char *)addr;   // (one above it)
}

void FreeOMemory(void *addr) {
    int bits;
    if(!(MBitsGet(addr) & PUSED)) return;                           // not in use: freed already (as FreeSDMemory)
    if((unsigned char *)addr < RamLowFree) RamLowFree = (unsigned char *)addr;    // (a free page below the hint)
    do {
        bits = MBitsGet(addr);
        MBitsSet(addr, 0);
        addr += RAMPAGESIZE;
    } while(bits != (PUSED | PLAST));
    if(RamHighFree != NULL && (unsigned char *)addr > RamHighFree) RamHighFree = (unsigned char *)addr;   // (one above it)
}

void FreeMemory(void *addr) {
        if(addr >= (void *)RAMBASE && addr < (void *)RAMEND) {FreeOMemory(addr);return;}
        if(addr >= (void *)SDRAMBASE && addr < (void *)SDRAMEND){FreeSDMemory(addr);return;}
}
void FreeMemorySafe(void **addr){
	if(*addr!=NULL){
        if(*addr >= (void *)RAMBASE && *addr < (void *)RAMEND) {FreeOMemory(*addr);*addr=NULL;}
        if(*addr >= (void *)SDRAMBASE && *addr < (void *)SDRAMEND){FreeSDMemory(*addr);*addr=NULL;}
	}
}


// the block at addr, size bytes, in use again after the maps were cleared (HeapWipe)
static void HeapMark(void *addr, int size) {
    int k, pages = size / RAMPAGESIZE, inram = (addr >= (void *)RAMBASE && addr < (void *)RAMEND);
    if(!inram && !(addr >= (void *)SDRAMBASE && addr < (void *)SDRAMEND)) return;
    for(k = 0; k < pages; k++) {
        int bits = (k == pages - 1) ? (PUSED | PLAST) : PUSED;
        if(inram) MBitsSet(addr + k * RAMPAGESIZE, bits);
        else SDBitsSet(addr + k * RAMPAGESIZE, bits);
    }
    if(!inram && addr < minMMheap) minMMheap = addr;
}

// size bytes of the SDRAM heap at a fixed place marked used, if they are all free: 1, or 0 if any is in use (Bluetooth's
// block, when a USB dongle is plugged in: WebMite_cmm2.c's BtService)
int HeapTake(void *addr, int size) {
    for(int k = 0; k < size; k += RAMPAGESIZE) if(SDBitsGet((char *)addr + k) & PUSED) return 0;
    HeapMark(addr, size);
    return 1;
}

// the tables made for the program in ProgMemory forgotten: a heap wipe took their blocks, or ProgMemory is another
// program now (SlotProgramLeave, ImageSlots.c: their blocks go with the next wipe)
void ProgramCachesForget(void) {
    SubLayoutForget();                                              // the SUBs' parameter layouts (P6 F1)
    IfTableForget();                                                // the IF jump table
    NameIndexForget();                                              // the index of SUBs, FUNCTIONs and labels
    StructTableForget();                                            // the TYPE table
    SymBindForget();                                                // the symbols' bindings
    ProfileForget();                                                // OPTION PROFILING's counters
}

// both heaps' maps cleared, but for the n blocks keep[i] of size[i] bytes (MemSize's, read before), and everything
// that lived in the heap forgotten. The list may itself be in the heap: it is read before anything is allocated.
uint32_t HeapGen = 0;                                               // HeapWipe's count: a block kept across statements (the
                                                                    // sprites' output buffer) knows when it has gone
static void HeapWipe(void **keep, int *size, int n) {
    extern void stepper_close_subsystem(void);
    extern void StepperForgetRetired(void);
    extern void LoaderModuleForget(void);
    HeapGen++;
    LoaderModuleForget();                                           // a module in this heap (Loader.c: SQL's SQLite) gone
                                                                    // first, its database closed while its code is there
    if(LoadedFont) LoadedFontSet(NULL);                             // LOAD FONT's font 8 (Draw.c)
    extern void picomite_tls_heap_wipe(void);
    picomite_tls_heap_wipe();                                       // WEB's TLS: its config, a CA bundle and its sessions are
                                                                    // mbedTLS's, in this heap (Src/net/picomite/WiFi.c, the
                                                                    // PicoMite's; EDIT and FM wipe it too, past WebClearIO)
    stepper_close_subsystem();                                      // the stepper's buffers are in this heap and its 100 kHz
    StepperForgetRetired();                                         // tick reads them: off and freed while the map is valid,
                                                                    // so RUN, NEW, a load or CHAIN never leave it running on
                                                                    // wiped memory (the PicoMite's InitHeap)
    void *slot[MAXIMAGESLOTS];
    int i, slotsize[MAXIMAGESLOTS], nslots = RamSlotBlocks(slot, slotsize);   // the RAM slots stay (ImageSlots.c): their sizes
    BBCSoundRelease();                                              // read now. PLAY BBC's state block is in this heap: freed while the map is valid
    memset(SDmap,0x00,SDMAP_SIZE);
    memset(mmap,0x00,sizeof(mmap));
    for(i = 0; i < TempLimit; i++) StrTmp[i] = NULL;
    MBitsSet((unsigned char *)RAMEND, PUSED | PLAST);
//    SBitsSet((unsigned char *)SRAMEND, PUSED | PLAST);
    SDBitsSet((unsigned char *)SDRAMEND, PUSED | PLAST);
    StrTmpIndex = TempMemoryIsChanged = 0;
    minMMheap=(void *)SDRAMEND;
    RamLowFree = RamHighFree = SdHighFree = NULL;                   // (every page free: from RAMBASE up, from the tops down)
    for(i = 0; i < n; i++) HeapMark(keep[i], size[i]);
    for(i = 0; i < nslots; i++) HeapMark(slot[i], slotsize[i]);
    {   // the network block, OPTION WIFI's on a G2 or G3: lwIP's heap, which outlives RUN and NEW (Src/net/WebMite_cmm2.c)
        extern int WebBlockInHeap(void **addr, int *size);
        void *a; int s;
        if(WebBlockInHeap(&a, &s)) HeapMark(a, s);
        extern int BtBlockInHeap(void **addr, int *size);           // and Bluetooth's block (OPTION RADIO's), on every
        if(BtBlockInHeap(&a, &s)) HeapMark(a, s);                   // generation: its heap (Inc/net/bt_heap.h)
    }
    ProgramCachesForget();                                          // the tables made for the program were in the heap
    JsonArenaForget();                                              // and so was JSON$'s parse arena
    g_myrand = NULL;                                                // and MATH(RAND)'s generator
    ImageSlotsForget();                                             // and the image slots (ImageSlots.c)
    TileMapForget();                                                // and the tilemaps (TileMap.c)
    RayForget();                                                    // and the raycaster (Ray.c)
    TurtleForget();                                                 // and what the shown turtle stands on (turtle.c)
}

void InitHeap(void) {
    HeapWipe(NULL, NULL, 0);
    m_alloc(0);                                                     // and the variables' records with it
}

// CHAIN: the heap wiped, but for the blocks the globals own (InitHeapKeepGlobals, MMBasic.c); the variables'
// records are not touched
void InitHeapKeeping(void **keep, int *size, int n) {
    HeapWipe(keep, size, n);
}

void *ReAllocMemory(void *addr, size_t msize){
	int size=MemSize(addr);
	if(msize<=size)return addr;
	void *newaddr=GetMemory(msize);
	if(addr!=NULL && size!=0){
//		MMPrintString("Increase SDRAM Heap ");PInt(size);PIntComma(msize);PRet();
		mycopysafe(newaddr,addr,MemSize(addr));
		FreeMemorySafe((void *)&addr);

	}
	return newaddr;
}
void *ReAllocInternalMemory(void *addr, size_t msize){
	int size=MemSize(addr);
	if(msize<=size)return addr;
	void *newaddr=GetInternalMemory(msize);
	if(addr!=NULL && size!=0){
//		MMPrintString("Increase Internal Heap ");PInt(size);PIntComma(msize);PRet();MM_Delay(1000);
		mycopysafe(newaddr,addr,MemSize(addr));
		FreeMemorySafe((void *)&addr);

	}
	return newaddr;
}

/***********************************************************************************************************************
 Private memory management functions
************************************************************************************************************************/


unsigned int MBitsGet(void *addr) {
    unsigned int i, *p;
    addr = (void *)((uint32_t)addr - (uint32_t)RAMBASE);
    p = (void *)&mmap[((unsigned int)addr/RAMPAGESIZE) / PAGESPERWORD];        // point to the word in the memory map
    i = ((((unsigned int)addr/RAMPAGESIZE)) & (PAGESPERWORD - 1)) * PAGEBITS; // get the position of the bits in the word
    return (*p >> i) & ((1 << PAGEBITS) -1);
}


unsigned int SDBitsGet(void *addr) {
    unsigned int i, *p;
    addr = (void *)((uint32_t)addr - (uint32_t)SDRAMBASE);
    p = (void *)&SDmap[((unsigned int)addr/RAMPAGESIZE) / PAGESPERWORD];        // point to the word in the memory map
    i = ((((unsigned int)addr/RAMPAGESIZE)) & (PAGESPERWORD - 1)) * PAGEBITS; // get the position of the bits in the word
    return (*p >> i) & ((1 << PAGEBITS) -1);
}

void MBitsSet(void *addr, int bits) {
    unsigned int i, *p;
    addr = (void *)((uint32_t)addr - (uint32_t)RAMBASE);
    p = (void *)&mmap[((unsigned int)addr/RAMPAGESIZE) / PAGESPERWORD];        // point to the word in the memory map
    i = ((((unsigned int)addr/RAMPAGESIZE)) & (PAGESPERWORD - 1)) * PAGEBITS; // get the position of the bits in the word
    *p = (bits << i) | (*p & (~(((1 << PAGEBITS) -1) << i)));
}

void SDBitsSet(void *addr, int bits) {
    unsigned int i, *p;
    addr = (void *)((uint32_t)addr - (uint32_t)SDRAMBASE);
    p = (void *)&SDmap[((unsigned int)addr/RAMPAGESIZE) / PAGESPERWORD];        // point to the word in the memory map
    i = ((((unsigned int)addr/RAMPAGESIZE)) & (PAGESPERWORD - 1)) * PAGEBITS; // get the position of the bits in the word
    *p = (bits << i) | (*p & (~(((1 << PAGEBITS) -1) << i)));
}

// GetMemory's search, which returns NULL when the SDRAM heap has no room (GetMemoryNull) instead of the error
void *GetMemoryNull(size_t size){
    extern unsigned char *SbrkFloor(void);                          // (syscalls.c: newlib's arena is below it)
    uint64_t *i;
    unsigned int j, n, k;
    unsigned char *addr, *topfree = NULL, *floor = SbrkFloor();     // (the first free page the search meets)
    if(!size)size=1;
    j = n = k = (size + RAMPAGESIZE - 1)/RAMPAGESIZE;                         // nbr of pages rounded up
    for(addr = SDHIGHFREE() -  RAMPAGESIZE; addr >= floor; addr -= RAMPAGESIZE) {   // (below the executable window, above malloc's arena)
        if(!(SDBitsGet(addr) & PUSED)) {
            if(topfree == NULL) topfree = addr;
            if(--n == 0) {                                          // found a free slot
                j--;
                SdHighFree = (topfree == addr + j * RAMPAGESIZE) ? addr : topfree + RAMPAGESIZE;   // (from it up all used now)
                SDBitsSet(addr + (j * RAMPAGESIZE), PUSED | PLAST);     // show that this is used and the last in the chain of pages
                while(j--) SDBitsSet(addr + (j * RAMPAGESIZE), PUSED);  // set the other pages to show that they are used
                i=(uint64_t *)addr;
                while(k--){
                	i=clearpage((void *)i);
                }
                SCB_CleanInvalidateDCache_by_Addr((uint32_t *)addr, size);
                if((uint32_t)addr<(uint32_t)minMMheap)minMMheap=(void *)addr;
                return (void *)addr;
            }
        } else
            n = j;                                                  // not enough space here so reset our count
    }
    return NULL;                                                    // out of memory
}
void *GetMemory(size_t size){
    void *addr = GetMemoryNull(size);
    if(addr != NULL) return addr;
    // out of memory: the PicoMite's message, with the size (its standard error 48)
    StandardErrorParam(48, (int)size);
    return NULL;                                                    // keep the compiler happy
}

// heap memory code can run from: in the executable window at the top of the SDRAM heap (SDRAMEXEC), first fit from its
// bottom, zeroed; freed by FreeMemory as any other block.  Its code must be cleaned out of the D-cache before it runs.
void *GetExecMemory(size_t size){
    unsigned int j, n, k;
    unsigned char *addr, *start = NULL;
    uint64_t *i;
    if(!size)size=1;
    j = n = k = (size + RAMPAGESIZE - 1)/RAMPAGESIZE;
    for(addr = (unsigned char *)SDRAMEXEC; addr < (unsigned char *)SDRAMEND; addr += RAMPAGESIZE) {
        if(SDBitsGet(addr) & PUSED) { n = j; start = NULL; continue; }
        if(start == NULL) start = addr;
        if(--n == 0) {
            j--;
            SDBitsSet(start + (j * RAMPAGESIZE), PUSED | PLAST);
            while(j--) SDBitsSet(start + (j * RAMPAGESIZE), PUSED);
            i = (uint64_t *)start;
            while(k--) i = clearpage((void *)i);
            SCB_CleanInvalidateDCache_by_Addr((uint32_t *)start, size);
            return (void *)start;
        }
    }
    error("Not enough executable memory");
    return NULL;
}
/*
void *GetInternalMemory(size_t size){
    uint64_t *i;
    unsigned int j, n, k;
    unsigned char *addr;
    if(!size)size=1;
    j = n = k = (size + RAMPAGESIZE - 1)/RAMPAGESIZE;                         // nbr of pages rounded up
    for(addr = (unsigned char *)RAMEND -  RAMPAGESIZE; addr > (unsigned char *)RAMBASE; addr -= RAMPAGESIZE) {
        if(!(MBitsGet(addr) & PUSED)) {
            if(--n == 0) {                                          // found a free slot
                j--;
                MBitsSet(addr + (j * RAMPAGESIZE), PUSED | PLAST);     // show that this is used and the last in the chain of pages
                while(j--) MBitsSet(addr + (j * RAMPAGESIZE), PUSED);  // set the other pages to show that they are used
                i=(uint64_t *)addr;
                while(k--){
                	i=clearpage((void *)i);
                }
                SCB_CleanInvalidateDCache_by_Addr((uint32_t *)addr, size);
                return (void *)addr;
            }
        } else
            n = j;                                                  // not enough space here so reset our count
    }
    // out of memory
    error("Not enough internal memory");
    return NULL;                                                    // keep the compiler happy
}
*/

// GetInternalMemory below, but NULL when the on-chip heap has no room (the variables' chunks then use SDRAM)
// (from the bottom hint, as GetInternalMemory: it was from RAMBASE, past every used page, for each SUB and FUNCTION
// call's arguments)
void *GetInternalMemoryNull(size_t size) {
    int n=0, k;
    unsigned char *addr, *lowfree = NULL;                           // (the first free page the search meets)
    k= (size + RAMPAGESIZE - 1)/RAMPAGESIZE;                         // nbr of pages rounded up
    for(addr = RAMLOWFREE(); addr < (unsigned char *)RAMEND - RAMPAGESIZE; addr += RAMPAGESIZE) {
        if(!(MBitsGet(addr) & PUSED)) {
            if(lowfree == NULL) lowfree = addr;
            if(++n == k) {                                          // found a free slot
                k--;
                RamLowFree = (lowfree == addr - k * RAMPAGESIZE) ? addr + RAMPAGESIZE : lowfree;   // (below it all used now)
                MBitsSet(addr , PUSED | PLAST);                     // show that this is used and the last in the chain of pages
                while(k--){
                    addr-=RAMPAGESIZE;
                    MBitsSet(addr,PUSED);
                }
                mymemset(addr , 0, size);                           // zero the memory
                SCB_CleanInvalidateDCache_by_Addr((uint32_t *)addr, size);
                return (void *)addr;
            }
        } else n = 0;                                               // not enough space here so reset our count
    }
    return NULL;
}

// Performance enhancement from Picomites.
// gets memory from the bottom up, does not need to jump any allocated variables.
void *GetInternalMemory(size_t size) {
	//uint64_t *i;
    int n=0, k;
    unsigned char *addr;
   // TestStackOverflow();
    k= (size + RAMPAGESIZE - 1)/RAMPAGESIZE;                         // nbr of pages rounded up
    unsigned char *lowfree = NULL;                                  // the first free page the search meets
    for(addr = RAMLOWFREE(); addr < (unsigned char *)RAMEND - RAMPAGESIZE; addr += RAMPAGESIZE) {
        if(!(MBitsGet(addr) & PUSED)) {
            if(lowfree == NULL) lowfree = addr;
            if(++n == k) {                                          // found a free slot
                k--;
                //i=(uint64_t *)addr;
                RamLowFree = (lowfree == addr - k * RAMPAGESIZE) ? addr + RAMPAGESIZE : lowfree;   // (below it all used now)
                MBitsSet(addr , PUSED | PLAST);     // show that this is used and the last in the chain of pages
                  while(k--){
                    addr-=RAMPAGESIZE;
                    MBitsSet(addr,PUSED);
                  }
                mymemset(addr , 0, size);                              // zero the memory
                SCB_CleanInvalidateDCache_by_Addr((uint32_t *)addr, size);
                return (void *)addr;
            }
        } else n = 0;                                               // not enough space here so reset our count
    }
    ClearTempMemory();                                               // hopefully this will give us enough to print the prompt
    error("Not enough internal memory");
    return NULL;                                                    // keep the compiler happy
}

// Performance enhancement from Picomites.
// gets memory from the bottom up, does not need to jump any allocated variables.
/*
void *GetSystemMemory(int size) {
	int n=0, k;
    unsigned char *addr;
   // TestStackOverflow();
    k= (size + RAMPAGESIZE - 1)/RAMPAGESIZE;                         // nbr of pages rounded up
    for(addr = (unsigned char *)RAMBASE; addr < (unsigned char *)RAMEND - RAMPAGESIZE; addr += RAMPAGESIZE) {
        if(!(MBitsGet(addr) & PUSED)) {
            if(++n == k) {                                          // found a free slot
                k--;
                MBitsSet(addr , PUSED | PLAST);     // show that this is used and the last in the chain of pages
                  while(k--){
                	addr-=RAMPAGESIZE;
                    MBitsSet(addr,PUSED);
                  }
                mymemset(addr , 0, size);                              // zero the memory
                return (void *)addr;
            }
        } else n = 0;                                               // not enough space here so reset our count
    }
    ClearTempMemory();                                               // hopefully this will give us enough to print the prompt
    error("Not enough internal memory");
    return NULL;                                                    // keep the compiler happy
}
*/

//Performance enhancement from Picomites.
//Get temporary memory from Bottom of the HEAP
void *GetStringMemory(void) { //routine to get a single page of memory from Bottom UP !!!
    uint64_t *i;
    unsigned char *addr;
   // for(addr = (unsigned char *)RAMEND -  RAMPAGESIZE; addr > (unsigned char *)RAMBASE; addr -= RAMPAGESIZE) {
   	for(addr = RAMLOWFREE(); addr < (unsigned char *)RAMEND - RAMPAGESIZE; addr += RAMPAGESIZE) {
        if(!(MBitsGet(addr) & PUSED)) {
            RamLowFree = addr + RAMPAGESIZE;                        // (every page below it is in use now)
            MBitsSet(addr , PUSED | PLAST);     // show that this is used and the last in the chain of pages
            i=(uint64_t *)addr;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
            return (void *)addr;
        }
    }
    return GetMemory(RAMPAGESIZE);                                  // (the on-chip heap full: SDRAM, zeroed)
}

//Performance enhancement from Picomites.
// Put variable data at the Bottom of the heap,so GetInternalMemory search from Top does not need to jump over it.
// From the top hint down to RAMSTRINGRESERVE above the lowest free page, and then from SDRAM: the variables' strings
// and small arrays were on-chip only, so about 800 of them filled it ("Not enough String memory", 23 MB of SDRAM free)
void *GetStringMemoryBottom(void) { //routine to get a single page of memory from Top - Used for Variables
    uint64_t *i;
    unsigned char *addr, *floor = RAMLOWFREE() + RAMSTRINGRESERVE;
    for(addr = RAMHIGHFREE() -  RAMPAGESIZE; addr >= floor; addr -= RAMPAGESIZE) {
        if(!(MBitsGet(addr) & PUSED)) {
            RamHighFree = addr;                                     // (every page from it up is in use now)
            MBitsSet(addr , PUSED | PLAST);     // show that this is used and the last in the chain of pages
            i=(uint64_t *)addr;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
        	*i++ = 0;
            return (void *)addr;
        }
    }
    return GetMemory(RAMPAGESIZE);                                  // (SDRAM, zeroed)
}

uint32_t MinHeap(void){
	unsigned char *addr;
    for(addr = (unsigned char *)SDRAMBASE ; addr < (unsigned char *)SDRAMEND; addr += RAMPAGESIZE)
        if((SDBitsGet(addr) & PUSED)) break;
    return (uint32_t)addr-RAMPAGESIZE;
}
int FreeSpaceOnHeap(void) {
    unsigned int nbr;
    unsigned char *addr;
    nbr = 0;
//    for(addr = (unsigned char *)RAMEND -  RAMPAGESIZE; addr > (unsigned char *)RAMBASE; addr -= RAMPAGESIZE)
//        if(!(MBitsGet(addr) & PUSED)) nbr++;
    for(addr = (unsigned char *)SDRAMEXEC -  RAMPAGESIZE; addr >= (unsigned char *)SDRAMBASE; addr -= RAMPAGESIZE)   // (GetMemory's part)
        if(!(SDBitsGet(addr) & PUSED)) nbr++;
    return nbr * RAMPAGESIZE;
}

// the largest run of free pages in GetMemory's part of the heap, in bytes: the most one GetMemory can have (a loadable
// program's room on a G1, Loader.c; MM.INFO(THREAD FREE)). Down to SbrkFloor, as GetMemoryNull searches: newlib's
// arena grows up from SDRAMBASE and the page map knows nothing of it, so below its top malloc's pages showed as free
// and a G1's loadable program was offered a room GetMemoryNull could not give
int LargestFreeOnHeap(void) {
    extern unsigned char *SbrkFloor(void);                          // (syscalls.c)
    unsigned int run = 0, best = 0;
    unsigned char *addr, *floor = SbrkFloor();
    for(addr = (unsigned char *)SDRAMEXEC -  RAMPAGESIZE; addr >= floor; addr -= RAMPAGESIZE) {
        if(SDBitsGet(addr) & PUSED) run = 0;
        else if(++run > best) best = run;
    }
    return best * RAMPAGESIZE;
}

// minMMheap, the low mark malloc's arena may grow to (syscalls.c), put back after a large block is freed: to was (the
// mark before it was taken), or to the lowest page still in use if that is lower
void HeapLowMark(void *was) {
    unsigned char *addr;
    for(addr = (unsigned char *)SDRAMBASE; addr < (unsigned char *)was; addr += RAMPAGESIZE)
        if(SDBitsGet(addr) & PUSED) break;
    minMMheap = addr;
}

// a G1's loadable program built --vram in one area, as a G2's (Loader.c, 3 Nov 2026): the display memory and the heap's
// bottom above it. HeapBottomFree: the bytes free from SDRAMBASE up; HeapClaimBottom: size bytes from SDRAMBASE taken as
// one block (FreeMemory gives it back), or NULL if a page of them is in use. In bank 2 (the linker script's .bank2),
// as the loader is: bank 1 is full
int __attribute__((section(".bank2"))) HeapBottomFree(void) {
    unsigned char *addr;
    for(addr = (unsigned char *)SDRAMBASE; addr < (unsigned char *)SDRAMEXEC; addr += RAMPAGESIZE)
        if(SDBitsGet(addr) & PUSED) break;
    return addr - (unsigned char *)SDRAMBASE;
}
void * __attribute__((section(".bank2"))) HeapClaimBottom(int size) {
    size = (size / RAMPAGESIZE) * RAMPAGESIZE;
    if(size <= 0 || size > HeapBottomFree()) return NULL;
    HeapMark((void *)SDRAMBASE, size);
    return (void *)SDRAMBASE;
}


unsigned int UsedHeap(void) {
    unsigned int nbr;
    unsigned char *addr;
    nbr = 0;
//    for(addr = (unsigned char *)RAMEND -  RAMPAGESIZE; addr > (unsigned char *)RAMBASE; addr -= RAMPAGESIZE)
//        if((MBitsGet(addr) & PUSED)) nbr++;
    for(addr = (unsigned char *)SDRAMEND -  RAMPAGESIZE; addr >= (unsigned char *)SDRAMBASE; addr -= RAMPAGESIZE)
        if((SDBitsGet(addr) & PUSED)) nbr++;
    return nbr * RAMPAGESIZE;
}





