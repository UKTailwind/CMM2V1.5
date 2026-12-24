# libnsgif in the CMM2 firmware

NetSurf's GIF decoder (COPYING: MIT), from git://git.netsurf-browser.org/libnsgif.git at
b9e3b0aadce374cce45c34feb55ad73a3381ff98, the commit the browser app has (apps/browser). LOAD GIF uses it (Src/Gif.c).

Taken: src/gif.c, src/lzw.c, src/lzw.h and include/nsgif.h. Changed in gif.c only, each place marked CMM2:

- the routine checks are called for each row decoded, and as a whole picture is copied or filled, so sound goes on
- a transparent pixel with nothing under it is opaque black, as LOAD GIF has always drawn it (it was 0, transparent)
- so is a pixel past the end of its colour table (it was what an earlier table had there)
- an interlaced frame that goes over the bottom edge has its rows in their places (a fault of libnsgif's)
- a GIF of 640x480, 800x600 and the like keeps the size its file gives (it took its first frame's)

Its memory is MMBasic's heap: Inc/Gif.h, which CMakeLists.txt makes the first include of these files, sends malloc,
calloc, realloc and free there. tests/host/gif_host.c tests it on a PC.
