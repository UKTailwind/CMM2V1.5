/* mixfast.c: mix.c again under other names, for the ITCM and the AXI RAM (build.py --axi=mixfast
   --itcm=mixfast:fast_mix,fast_voice_add; a G2 or G3 only). MIT License, as cmm2img.h. */
#define voice_add fast_voice_add
#define mix       fast_mix
#define vo        fast_vo
#include "mix.c"
int fast_here = 1;                                                  /* (mkimage wants the AXI part to hold some data) */
