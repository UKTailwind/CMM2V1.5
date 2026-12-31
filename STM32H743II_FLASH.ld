/*
*****************************************************************************
**

**  File        : LinkerScript.ld
**
**  Abstract    : Linker script for STM32H743ZITx Device with
**                2048KByte FLASH, 128KByte RAM
**
**                Set heap size, stack size and stack location according
**                to application requirements.
**
**                Set memory bank area and size if external memory is used.
**
**  Target      : STMicroelectronics STM32
**
**
**  Distribution: The file is distributed as is, without any warranty
**                of any kind.
**
**  (c)Copyright Ac6.
**  You may use this file as-is or modify it according to the needs of your
**  project. Distribution of this file (unmodified or modified) is not
**  permitted. Ac6 permit registered System Workbench for MCU users the
**  rights to distribute the assembled, compiled & linked contents of this
**  file as part of an application binary file, provided that it is built
**  using the System Workbench for MCU toolchain.
**
*****************************************************************************
*/

/* Entry Point */
ENTRY(Reset_Handler)

/* Highest address of the user mode stack */
_estack = 0x20020000-0x10;    /* end of RAM */
/* Generate a link error if heap and stack don't fit into RAM */
_Min_Heap_Size = 0x100;      /* required amount of heap  */
_Min_Stack_Size = 0x4800; /* required amount of stack */

/* Specify the memory areas */
MEMORY
{
DTCMRAM (rw)    : ORIGIN = 0x20000000, LENGTH = 128K
AXIRAM (rw)     : ORIGIN = 0x24000000, LENGTH = 512K
RAM_D2 (rw)     : ORIGIN = 0x30000000, LENGTH = 288K
RAM_D3 (rw)     : ORIGIN = 0x38000000, LENGTH = 64K
ITCMRAM (xrw)   : ORIGIN = 0x00000000, LENGTH = 64K
FLASH (rx)      : ORIGIN = 0x08000000, LENGTH = 1024K
/* with .extra in sector 7 (see .extra below), in place of the line above:
FLASH (rx)      : ORIGIN = 0x08000000, LENGTH = 896K
FLASH7 (rx)	    : ORIGIN = 0x080E0000, LENGTH = 128K
*/
FLASHB2 (rx)    : ORIGIN = 0x08100000, LENGTH = 256K   /* bank 2 sectors 0-1: firmware too (.bank2 below; sector 1 since
                                                          2 Nov 2026, for the loader and the OPL synth) */
FLASHOPT (rx)   : ORIGIN = 0x08141000, LENGTH = 124K   /* sector 2: the options (its first 4 KB, written by SaveOptions:
                                                          flash.c), then mmbrun, run in place (.xip below): right after
                                                          the firmware, so the one .bin has it (Peter, 4 Nov 2026) */
NETFLASH (rx)   : ORIGIN = 0x08160000, LENGTH = 512K   /* sectors 3-6: the network (.net below). V8 gave them to the
                                                          firmware when the program left the flash (Peter, 8 Nov 2026) */
FLASHLIB (r)    : ORIGIN = 0x081E0000, LENGTH = 128K   /* sector 7: the library, written by LIBRARY SAVE */
/*RAM_D5 (rw)     : ORIGIN = 0x38800000, LENGTH = 4K*/
}

/* Define output sections */
SECTIONS
{
  /* The startup code goes first into FLASH */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector)) /* Startup code */
    . = ALIGN(4);
  } >ITCMRAM AT> FLASH
  
   /* used by the startup to initialize data */
  _siDTCMData = LOADADDR(.DTCMData);

.DTCMData : {
  . = ALIGN(4);
  _sDTCMData = .;        /* create a global symbol at DTCMData start */
   . = ALIGN(4);
  *stm32h7xx_it.o (.data .data*)
  *stm32h7xx_it.c.obj (.data .data*)
   . = ALIGN(4);
   _eDTCMData = .;        /* create a global symbol at DTCMData end */
   } >DTCMRAM AT> FLASH
 
 /* Uninitialized DTCM data section */
. = ALIGN(4);

.DTCMbss : {
  . = ALIGN(4);
  _sDTCMbss = .;        /* create a global symbol at DTCMbss start */
   . = ALIGN(4);
   _eDTCMbss = .;        /* create a global symbol at DTCMbss end */
   } >DTCMRAM
   
/* used by the startup to initialize data */
  _siITCM = LOADADDR(.ITCMSection);

  /* .net: the network (docs/Web_Plan.md, step 2) in bank 2's sectors 3 to 6: cyw43-driver with the CYW43439's
     firmware blob, lwIP, mbedTLS and the CMM2's port, file by file. Bank 2's rule (below) holds for it: nothing an
     interrupt runs is here, and ProcessWeb is not called while a bank 2 sector is erased or written. Like .bank2, it
     comes before .text, which would otherwise take these files' sections. The .bin runs on to its end; only
     sector 7, the library, is left out. */
  .net :
  {
    . = ALIGN(4);
    *Third_Party/cyw43-driver/*(.text .text* .rodata .rodata*)
    *Third_Party/lwip/*(.text .text* .rodata .rodata*)
    *Third_Party/mbedtls/*(.text .text* .rodata .rodata*)
    *Src/net/*(.text .text* .rodata .rodata*)
    *Third_Party/libnsgif/*(.text .text* .rodata .rodata*)  /* LOAD GIF and its decoder (24 Dec 2026): from statements and */
    *Src/Gif.o(.text .text* .rodata .rodata*)               /* the full routine checks, as ProcessWeb is. Bank 1 is full */
    *Src/Gif.c.obj(.text .text* .rodata .rodata*)
    *Src/TTS.o(.text .text* .rodata .rodata*)               /* PLAY TTS by its module (26 Dec 2026): as LOAD GIF's */
    *Src/TTS.c.obj(.text .text* .rodata .rodata*)
    *Src/Lpt.o(.text .text* .rodata .rodata*)               /* OPEN "LPT1:" (28 Dec 2026): statements */
    *Src/Lpt.c.obj(.text .text* .rodata .rodata*)
    *Src/TTF.o(.text .text* .rodata .rodata*)               /* TrueType fonts by their module (29 Dec 2026): as PLAY TTS's */
    *Src/TTF.c.obj(.text .text* .rodata .rodata*)
    *Src/upng.o(.text .text* .rodata .rodata*)              /* LOAD PNG's decoder (31 Dec 2026: bank 1 was full): statements */
    *Src/upng.c.obj(.text .text* .rodata .rodata*)
    *Third_Party/btstack/*(.text .text* .rodata .rodata*)   /* Bluetooth (docs/Bluetooth_Plan.md); Src/net/bt is Src/net */
    . = ALIGN(4);
    _enet = .;
  } >NETFLASH

  /* .bank2: bank 2 sectors 0 and 1, right after bank 1, so the firmware is still one block (one .bin, which ends in
     these sectors and never reaches the program's). Only code that runs in the foreground goes here, named file by file:
     the bank's sectors are erased and written for a program, the library and the options, and a fetch from the bank
     waits until that is done (up to a second or two for an erase), so nothing an interrupt or routinechecks() runs
     may be here. It comes before .text, which would otherwise take these files' sections (the first output section
     that matches an input section gets it). The flash writer refuses this sector (flash.c, FlashWriteInit). */
  .bank2 :
  {
    . = ALIGN(4);
    *FileManager.o(.text .text* .rodata .rodata*)        /* FM */
    *FileManager.c.obj(.text .text* .rodata .rodata*)
    *Editor.o(.text .text* .rodata .rodata*)             /* the editor (the PicoMite's: EDIT) */
    *Editor.c.obj(.text .text* .rodata .rodata*)
    *Mono.o(.text .text* .rodata .rodata*)               /* MODE n,1's drawing and TILE (its merge is in ITCM: Rgb121.c) */
    *Mono.c.obj(.text .text* .rodata .rodata*)
    *Ray.o(.text .text* .rodata .rodata*)                /* RAY, the raycaster */
    *Ray.c.obj(.text .text* .rodata .rodata*)
    *Astro.o(.text .text* .rodata .rodata*)              /* STAR, ASTRO, LOCATION and SLEW */
    *Astro.c.obj(.text .text* .rodata .rodata*)
    *MS7210.o(.text .text* .rodata .rodata*)             /* the G3's HDMI chip: start-up and setmode only */
    *MS7210.c.obj(.text .text* .rodata .rodata*)
    *libm.a:libm_a-sf_tan.o(.text .text* .rodata .rodata*)  /* and the libm that only RAY uses: tanf, floorf */
    *libm.a:libm_a-kf_tan.o(.text .text* .rodata .rodata*)
    *libm.a:libm_a-ef_rem_pio2.o(.text .text* .rodata .rodata*)
    *libm.a:libm_a-kf_rem_pio2.o(.text .text* .rodata .rodata*)
    *libm.a:libm_a-sf_floor.o(.text .text* .rodata .rodata*)
    *libm.a:libm_a-w_acos.o(.text .text* .rodata .rodata*)  /* acos, which only a loaded program calls (cmm2_libm) */
    *libm.a:libm_a-e_acos.o(.text .text* .rodata .rodata*)
    *stepper.o(.text .text* .rodata .rodata*)            /* STEPPER and TMC22xx (its 200 kHz tick is in ITCM: .itcm) */
    *stepper.c.obj(.text .text* .rodata .rodata*)
    *SQL.o(.text .text* .rodata .rodata*)                /* SQL and SQL( (the module's side in the firmware) */
    *SQL.c.obj(.text .text* .rodata .rodata*)
    *User.o(.text .text* .rodata .rodata*)               /* USER and USER( (a USER module's side in the firmware) */
    *User.c.obj(.text .text* .rodata .rodata*)
    *Thread.o(.text .text* .rodata .rodata*)             /* THREAD: threads for a BASIC program (docs/Threads_Plan.md) */
    *Thread.c.obj(.text .text* .rodata .rodata*)
    *turtle.o(.text .text* .rodata .rodata*)             /* TURTLE (15 Nov 2026, Peter: bank 1 had 88 bytes left) */
    *turtle.c.obj(.text .text* .rodata .rodata*)
    *Src/Draw.o(.text.cmd_3D .text.fun_3D .text.display3d .text.diagnose3d .text.depthsort .text.q_rotate .text.normalise .text.T_Mult .text.T_Invert .text.Free3DMemory .text.closeall3d)   /* DRAW3D and DRAW3D(: Draw.c's 3D, the same day */
    *Src/Draw.c.obj(.text.cmd_3D .text.fun_3D .text.display3d .text.diagnose3d .text.depthsort .text.q_rotate .text.normalise .text.T_Mult .text.T_Invert .text.Free3DMemory .text.closeall3d)
    *BmpDecoder.o(.text .text* .rodata .rodata*)         /* LOAD BMP's decoder (26 Oct 2026: bank 1 was full) */
    *BmpDecoder.c.obj(.text .text* .rodata .rodata*)
    *PngEncoder.o(.text .text* .rodata .rodata*)
    *PngEncoder.c.obj(.text .text* .rodata .rodata*)
    *picojpeg.o(.text .text* .rodata .rodata*)           /* LOAD JPG's decoder (12 Nov 2026: V7's bank 1 was over) */
    *picojpeg.c.obj(.text .text* .rodata .rodata*)
    *cJSON.o(.text .text* .rodata .rodata*)              /* JSON$( (31 Dec 2026) */
    *cJSON.c.obj(.text .text* .rodata .rodata*)
    *OSK.o(.text .text* .rodata .rodata*)                /* the on-screen keyboard (the PicoMite's: OSK.c); the 1 mS tick */
    *OSK.c.obj(.text .text* .rodata .rodata*)            /* reads only its osk_state, which is in RAM (27 Oct 2026: for its
                                                            room UiMouse.c, EDIT's and FM's mouse, went back to bank 1) */
    *Clock.o(.text .text* .rodata .rodata*)              /* the clock in UTC, OPTION TIMEZONE (9 Dec 2026): foreground */
    *Clock.c.obj(.text .text* .rodata .rodata*)
    *Zone.o(.text .text* .rodata .rodata*)               /* the zone and its rule, out of Clock.c (10 Dec 2026): foreground */
    *Zone.c.obj(.text .text* .rodata .rodata*)
    *Loader.o(.text .text* .rodata .rodata*)             /* loadable programs (G2): RUN "x.app" and its services */
    *Loader.c.obj(.text .text* .rodata .rodata*)
    *OPL.o(.text .text* .rodata .rodata*)                /* PLAY OPL: refilled in checkWAVinput, between statements */
    *OPL.c.obj(.text .text* .rodata .rodata*)
    *OPLData.o(.text .text* .rodata .rodata*)            /* PLAY MIDI's GENMIDI bank and test tune (Freedoom, BSD-3) */
    *OPLData.c.obj(.text .text* .rodata .rodata*)
    *OPLChip.cpp.obj(.text .text* .rodata .rodata*)      /* the OPL3 synth: ymfm (BSD-3, Src/ymfm) behind C */
    *ymfm_*.cpp.obj(.text .text* .rodata .rodata*)
    *(.bank2 .bank2.*)                                   /* anything marked __attribute__((section(".bank2"))) */
    . = ALIGN(4);
    _ebank2 = .;
  } >FLASHB2

  /* .xip: mmbrun, the C compiler's runtime with the BASIC runtime (MmbrunImage.c), the one that runs C and translated
     BASIC programs alike (Peter, 4 Nov 2026), in bank 2's sector 2 after the options' 4 KB, right after the firmware so
     that the one .bin has it, at the address it was linked for (cmm2img.h CMM2XIP_FLASH, the SDK's xip.ld), where the
     loader runs it in place. SaveOptions keeps it, the sector held in RAM while it is erased (flash.c). Writing the .bin
     erases the options (OPTION DISK SAVE before, OPTION DISK LOAD after) */
  .xip 0x08141000 :
  {
    KEEP(*(.xip))
  } >FLASHOPT

  /* .xip2: after it, what OPTION PICOMITE's statements do (Src/PicoExtra.c: bank 1, .bank2 and .net were full). As mmbrun,
     it is kept in RAM while SaveOptions erases the sector, so nothing an interrupt, routinechecks() or the start-up runs
     may be here, nor what writes the flash */
  .xip2 :
  {
    . = ALIGN(4);
    *Src/PicoExtra.o(.text .text* .rodata .rodata*)
    *Src/PicoExtra.c.obj(.text .text* .rodata .rodata*)
    *Src/ZModem.o(.text .text* .rodata .rodata*)         /* ZMODEM: statements, and their room is wanted in bank 1 */
    *Src/ZModem.c.obj(.text .text* .rodata .rodata*)
    *(.xip2 .xip2.*)                                     /* anything marked __attribute__((section(".xip2"))) */
    . = ALIGN(4);
  } >FLASHOPT


  /* The program code and other data goes into FLASH */
  .text :
  {
   . = ALIGN(4);
    *(.cspace)         /* the CSUB CallTable: must stay first so it keeps its fixed address (ARMCFunctions.h) */
    /* Code destined for ITCM (see .ITCMSection below) must be kept out of here: the linker gives an
       input section to the FIRST output section whose pattern matches it, and .text comes first.
       Both the CubeIDE (*.o) and CMake (*.c.obj) object names are listed. */
    EXCLUDE_FILE(*stm32h7xx_it.o *stm32h7xx_it.c.obj *Timers.o *Timers.c.obj *stm32h7xx_hal_ltdc.o *stm32h7xx_hal_ltdc.c.obj *stm32h7xx_hal_hcd.o *stm32h7xx_hal_hcd.c.obj) *(.text)    /* .text sections (code) */
    EXCLUDE_FILE(*stm32h7xx_it.o *stm32h7xx_it.c.obj *Timers.o *Timers.c.obj *stm32h7xx_hal_ltdc.o *stm32h7xx_hal_ltdc.c.obj *stm32h7xx_hal_hcd.o *stm32h7xx_hal_hcd.c.obj) *(.text*)   /* .text* sections (code) */
    KEEP(*(.extra))    /* the code marked .extra, in .text for now: see .extra below */
    *(.glue_7)         /* glue arm to thumb code */
    *(.glue_7t)        /* glue thumb to arm code */
    *(.eh_frame)

    KEEP (*(.init))
    KEEP (*(.fini))

    . = ALIGN(4);
    _etext = .;        /* define a global symbols at end of code */
  } >FLASH

/* .extra: the code marked __attribute__((section(".extra"))) (MATHS.c, OtherDisplays.c) had bank 1's sector 7
   to itself, because with everything in .text the system was unstable, which seemed to be the ST USB host
   stack's doing.  That stack has gone, so it is in .text again (15 Oct 2026), on trial.  To put it back in
   sector 7: FLASH 896K and FLASH7 in MEMORY above, delete the KEEP(*(.extra)) line in .text, and uncomment this.
.extra :
{
    . = ALIGN(4);
    KEEP(*(.extra))
    . = ALIGN(4);
    _etext7 = .;
} >FLASH7
*/
 
  /* Zero-wait-state code: the interrupt handlers, the timers, and the LTDC and USB host HAL.
     Copied from flash by the startup code (LoopCopyITCMInit).  CMake names objects *.c.obj,
     CubeIDE named them *.o, so both forms are matched. */
  .ITCMSection : {

   . = ALIGN(4);
   _sITCM = .;        /* create a global symbol at ITCM start */

    *stm32h7xx_it.o (.text .text*)
    *stm32h7xx_it.c.obj (.text .text*)
   *stm32h7xx_it.o (.rodata .rodata*)
   *stm32h7xx_it.c.obj (.rodata .rodata*)
   *Timers.o (.text .text*)
   *Timers.c.obj (.text .text*)
   *Timers.o (.rodata .rodata*)
   *Timers.c.obj (.rodata .rodata*)
   *stm32h7xx_hal_ltdc.o (.text .text*)
   *stm32h7xx_hal_ltdc.c.obj (.text .text*)
   *stm32h7xx_hal_hcd.o (.text .text*)
   *stm32h7xx_hal_hcd.c.obj (.text .text*)
   *(.itcm .itcm.*)   /* functions marked ITCM_CODE (Configuration.h): .text's patterns do not take these */

   . = ALIGN(4);
    _eITCM = .;        /* create a global symbol at ITCM end */

 } >ITCMRAM AT> FLASH
  /* the ITCM from 0xA000 up is the loadable programs' (tools/sdk/app.ld's .itcm, the Amiga app's hot code): the
     firmware's own ITCM code must stay below it (V8, 10 Nov 2026) */
  ASSERT(_eITCM <= 0xA000, "the firmware's ITCM code reaches 0xA000, which the loadable programs use")
  
  /* Constant data goes into FLASH */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)         /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)        /* .rodata* sections (constants, strings, etc.) */
    . = ALIGN(4);
  } >FLASH

  .ARM.extab   : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM : {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH

  .preinit_array     :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } >FLASH
  .init_array :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
  } >FLASH
  .fini_array :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } >FLASH

  /* The radio's data and bss (the network and Bluetooth: cyw43-driver, lwIP, mbedTLS, BTstack, Src/net): 32 KB of D2 RAM
     above the MMBasic heap's RAMEND (Memory.h), 16 Nov 2026 (docs/Bluetooth_Plan.md: with Bluetooth they did not fit in
     the DTCM). The same address on every generation, and no loadable program uses it. Its load image is in the network's flash
     (NETFLASH, after .net): bank 1 is full. Not set up by the startup code:
     main() does it first thing (RadioDataInit), and a G1 again after lending the network its display memory
     (WebGiveBack). It comes before .data and .bss, which would otherwise take these files' sections. */
  .radio 0x30038000 :
  {
    . = ALIGN(4);
    _snetdata = .;
    *Third_Party/cyw43-driver/*(.data .data*)
    *Third_Party/lwip/*(.data .data*)
    *Third_Party/mbedtls/*(.data .data*)
    *Third_Party/btstack/*(.data .data*)
    *Src/net/*(EXCLUDE_FILE(*USBBluetooth*) .data EXCLUDE_FILE(*USBBluetooth*) .data*)
    . = ALIGN(4);
    _enetdata = .;
  } >RAM_D2 AT> NETFLASH
  .radiobss (NOLOAD) :                    /* (apart, so its zeros take no flash) */
  {
    . = ALIGN(4);
    _snetbss = .;
    *Third_Party/cyw43-driver/*(.bss .bss* COMMON)
    *Third_Party/lwip/*(.bss .bss* COMMON)
    *Third_Party/mbedtls/*(.bss .bss* COMMON)
    *Third_Party/btstack/*(.bss .bss* COMMON)
    *Src/net/*(EXCLUDE_FILE(*USBBluetooth*) .bss EXCLUDE_FILE(*USBBluetooth*) .bss* COMMON)   /* (a USB dongle's
                                                stay as TinyUSB's do, when a G1's WebGiveBack sets the rest again) */
    . = ALIGN(4);
    _enetbss = .;
  } >RAM_D2
  _sinetdata = LOADADDR(.radio);
  /* .d2bss: what is seldom used, out of DTCM for the stack, in the rest of those 32 KB (31 Dec 2026: OPTION PICOMITE's
     tables and the command history).  Zeroed by main() with the radio's, but not again by WebGiveBack. */
  .d2bss (NOLOAD) :
  {
    . = ALIGN(8);
    _sd2bss = .;
    *(.d2bss)
    . = ALIGN(4);
    _ed2bss = .;
  } >RAM_D2
  ASSERT(_ed2bss <= 0x30040000, "the radio's data and bss, with .d2bss, overflow their 32 KB of D2 RAM into FUNBASE (Memory.h)")

  /* used by the startup to initialize data */
  _sidata = LOADADDR(.data);

  /* Initialized data sections goes into RAM, load LMA copy after code */
  .data : 
  {
    . = ALIGN(4);
    _sdata = .;        /* create a global symbol at data start */
    *(.data)           /* .data sections */
    *(.data*)          /* .data* sections */

    . = ALIGN(4);
    _edata = .;        /* define a global symbol at data end */
  } >DTCMRAM AT> FLASH

  /* noisetable and blitbuff, out of DTCM for the stack (Peter, 21 Oct 2026): the 18 KB of D2 RAM at FUNBASE that the
     function table left (Memory.h: tbuff follows at FUNEND).  Neither loaded nor zeroed: main() sets them up. */
  .d2free 0x30040000 (NOLOAD) :
  {
    *(.d2free)
    . = ALIGN(4);
    _e_d2free = .;
  } >RAM_D2
  ASSERT(_e_d2free <= 0x30040000 + 36 * 513, "the D2 RAM at FUNBASE overflows into tbuff (Memory.h FUNEND)")

   .my_section (NOLOAD):
  {
    . = ALIGN(4);
    _s_my_section = .;       
    *(.my_section)
    . = ALIGN(4) ;
    _e_my_section = .; 
  } > DTCMRAM
  
  /* Uninitialized data section */
  . = ALIGN(4);
  .bss :
  {
    /* This is used by the startup in order to initialize the .bss secion */
    _sbss = .;         /* define a global symbol at bss start */
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)

    . = ALIGN(4);
    _ebss = .;         /* define a global symbol at bss end */
    __bss_end__ = _ebss;
  } >DTCMRAM

  /* User_heap_stack section, used to check that there is enough RAM left */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
    _e_endheap = .; 
  } >DTCMRAM

/*
  .backup (NOLOAD):
  {
    . = ALIGN(4);
    _s_backup = .;       
    *(.backup)
    . = ALIGN(4) ;
    _e_backup = .; 
  } > RAM_D5*/

  /* Remove information from the standard libraries */
  /DISCARD/ :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }

  .ARM.attributes 0 : { *(.ARM.attributes) }
}

