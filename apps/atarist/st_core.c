/* st_core.c: the machine's busiest files compiled as one, so that gcc can put a register's write, its place in the line and
   the picture's record of it into one function: buspos.c first, which has Musashi's state. MIT License, as esp32ste. */
#include "buspos.c"
#include "mem.c"
#include "io.c"
#include "video.c"
#include "st.c"
#include "mfp.c"
