/* st_576p.c: 720 x 576 at 50 Hz for the Atari ST, a rate no MODE of firmware 8.00.00 has (docs/Atari_ST_Plan.md). MIT License, as esp32ste.

   CEA-861's 576p, 864 x 625 at 27.000 MHz with both syncs low, set over MODE 1's page by the program itself, as apps/amiga and apps/bbc do.
   PLL3, the pixel clock, is 8 MHz x 81 / 24, its input as MODE 1 has it. The display's layer is cut to 720 x 576 of the page's 800 x 600, its
   lines as far apart as they were, so the firmware's TEXT and BOX go where they should. The firmware's frame interrupt stays at MODE 1's line
   624, 576p's last, 45 lines (1.4 ms) before the picture's first. All of it is put back at the end. */
#include "st_cmm2.h"
#define R(a) (*(volatile uint32_t *)(a))
#define LTDC_SSCR     R(0x50001008u)
#define LTDC_BPCR     R(0x5000100Cu)
#define LTDC_AWCR     R(0x50001010u)
#define LTDC_TWCR     R(0x50001014u)
#define LTDC_GCR      R(0x50001018u)
#define LTDC_SRCR     R(0x50001024u)
#define LTDC_CPSR     R(0x50001044u)
#define LTDC_L1WHPCR  R(0x50001088u)
#define LTDC_L1WVPCR  R(0x5000108Cu)
#define LTDC_L1CFBLR  R(0x500010B0u)
#define LTDC_L1CFBLNR R(0x500010B4u)
#define RCC_CR        R(0x58024400u)
#define RCC_PLL3DIVR  R(0x58024440u)

static struct { uint32_t sscr, bpcr, awcr, twcr, gcr, divr, whpcr, wvpcr, cfblr, cfblnr; } was;
static bool set;

static bool pll3_set(uint32_t divr) {           /* PLL3 off, its dividers, on again (as ltdc.c's PLL3_Config) */
    RCC_CR &= ~(1u << 28);
    for(int i = 0; RCC_CR & (1u << 29); i++) if(i > 1000000) return false;
    RCC_PLL3DIVR = divr;
    RCC_CR |= 1u << 28;
    for(int i = 0; !(RCC_CR & (1u << 29)); i++) if(i > 1000000) return false;
    return true;
}
static void blank_wait(void) {                  /* (the display's line past the picture, or 40 ms) */
    const uint64_t end = cmm2->micros() + 40000;
    while(cmm2->micros() < end && (LTDC_CPSR & 0xFFFF) <= (LTDC_AWCR & 0x7FF)) { }
}

bool screen_576p(cmm2_video *v) {
    enum { HS = 64, HBP = 68, W = 720, HFP = 12, VS = 5, VBP = 39, H = 576, VFP = 5 };
    const uint32_t x0 = HS + HBP, y0 = VS + VBP;
    was.sscr = LTDC_SSCR; was.bpcr = LTDC_BPCR; was.awcr = LTDC_AWCR; was.twcr = LTDC_TWCR; was.gcr = LTDC_GCR; was.divr = RCC_PLL3DIVR;
    was.whpcr = LTDC_L1WHPCR; was.wvpcr = LTDC_L1WVPCR; was.cfblr = LTDC_L1CFBLR; was.cfblnr = LTDC_L1CFBLNR;
    blank_wait();
    if(!pll3_set((was.divr & ~(0x1FFu | 0x7Fu << 24)) | (81 - 1) | (24 - 1) << 24)) { pll3_set(was.divr); return false; }
    LTDC_SSCR = (HS - 1) << 16 | (VS - 1);
    LTDC_BPCR = (x0 - 1) << 16 | (y0 - 1);
    LTDC_AWCR = (x0 + W - 1) << 16 | (y0 + H - 1);
    LTDC_TWCR = (x0 + W + HFP - 1) << 16 | (y0 + H + VFP - 1);
    LTDC_GCR &= ~(3u << 30);                    /* (both syncs low) */
    LTDC_L1WHPCR = (x0 + W - 1) << 16 | x0;
    LTDC_L1WVPCR = (y0 + H - 1) << 16 | y0;
    LTDC_L1CFBLR = v->pitch << 16 | (W * 2 + 7);
    LTDC_L1CFBLNR = H;
    LTDC_SRCR = 1;                              /* (the layer's: now) */
    v->width = W; v->height = H;
    set = true;
    return true;
}
void screen_back(void) {
    if(!set) return;
    set = false;
    blank_wait();
    pll3_set(was.divr);
    LTDC_SSCR = was.sscr; LTDC_BPCR = was.bpcr; LTDC_AWCR = was.awcr; LTDC_TWCR = was.twcr; LTDC_GCR = was.gcr;
    LTDC_L1WHPCR = was.whpcr; LTDC_L1WVPCR = was.wvpcr; LTDC_L1CFBLR = was.cfblr; LTDC_L1CFBLNR = was.cfblnr;
    LTDC_SRCR = 1;
}
