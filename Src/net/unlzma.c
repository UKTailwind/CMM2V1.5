/* unlzma.c: a decoder for LZMA, as raw data (no header) of a known size, for the CYW43439's firmware (cyw43_fw_cmm2.c):
   125 KB of the flash where deflate took 146 (17 December 2026, room for a USB Bluetooth dongle). Written from the LZMA
   specification (Igor Pavlov, public domain). Small rather than quick: 232 KB in a few tens of ms at 480 MHz. */
#include <stdint.h>
#include <string.h>
#include "unlzma.h"

#define TOP (1u << 24)
#define STATES 12
#define POS_MAX 16                              // (pb at most 4)
// the probabilities, one array: where each kind's begin
#define IS_MATCH 0
#define IS_REP (IS_MATCH + STATES * POS_MAX)
#define IS_REP0 (IS_REP + STATES)
#define IS_REP1 (IS_REP0 + STATES)
#define IS_REP2 (IS_REP1 + STATES)
#define IS_REP0_LONG (IS_REP2 + STATES)
#define POS_SLOT (IS_REP0_LONG + STATES * POS_MAX)
#define SPEC_POS (POS_SLOT + 4 * 64)
#define ALIGN (SPEC_POS + 115)
#define LEN (ALIGN + 16)
#define LEN_SIZE (2 + 2 * POS_MAX * 8 + 256)
#define REP_LEN (LEN + LEN_SIZE)
#define LITERAL (REP_LEN + LEN_SIZE)            // (UNLZMA_PROBS: this, and 0x300 << (lc + lp) more)
_Static_assert(LITERAL == UNLZMA_PROBS_FIXED, "unlzma.h's UNLZMA_PROBS_FIXED");

typedef struct {
    const uint8_t *in, *end;
    uint32_t range, code;
    uint16_t *p;
    int bad;
} rc_t;

static void norm(rc_t *r) {
    if (r->range < TOP) {
        r->range <<= 8;
        r->code <<= 8;
        if (r->in < r->end) r->code |= *r->in++;
        else r->bad = 1;
    }
}

static uint32_t bit(rc_t *r, uint32_t at) {
    uint16_t *p = r->p + at;
    norm(r);
    uint32_t bound = (r->range >> 11) * *p;
    if (r->code < bound) {
        r->range = bound;
        *p += (2048 - *p) >> 5;
        return 0;
    }
    r->range -= bound;
    r->code -= bound;
    *p -= *p >> 5;
    return 1;
}

static uint32_t tree(rc_t *r, uint32_t at, int bits) {
    uint32_t m = 1;
    for (int i = 0; i < bits; i++) m = m << 1 | bit(r, at + m);
    return m - (1u << bits);
}

static uint32_t tree_back(rc_t *r, uint32_t at, int bits) {    // (the lowest bit first)
    uint32_t m = 1, v = 0;
    for (int i = 0; i < bits; i++) {
        uint32_t b = bit(r, at + m);
        m = m << 1 | b;
        v |= b << i;
    }
    return v;
}

static uint32_t length(rc_t *r, uint32_t at, uint32_t pos) {
    if (!bit(r, at)) return tree(r, at + 2 + pos * 8, 3);
    if (!bit(r, at + 1)) return 8 + tree(r, at + 2 + POS_MAX * 8 + pos * 8, 3);
    return 16 + tree(r, at + 2 + 2 * POS_MAX * 8, 8);
}

int unlzma(uint8_t *out, uint32_t size, const uint8_t *in, uint32_t n, int lc, int lp, int pb, uint16_t *probs) {
    rc_t r = {in + 5, in + n, 0xFFFFFFFFu, 0, probs, 0};
    uint32_t at = 0, state = 0, rep0 = 0, rep1 = 0, rep2 = 0, rep3 = 0, posmask = (1u << pb) - 1;
    if (n < 5 || in[0] != 0) return -1;
    for (int i = 1; i < 5; i++) r.code = r.code << 8 | in[i];
    for (uint32_t i = 0; i < UNLZMA_PROBS(lc, lp); i++) probs[i] = 1024;
    while (at < size && !r.bad) {
        uint32_t pos = at & posmask, len;
        if (!bit(&r, IS_MATCH + state * POS_MAX + pos)) {       // a literal
            uint32_t prev = at ? out[at - 1] : 0, m = 1;
            uint32_t lit = LITERAL + 0x300u * (((at & ((1u << lp) - 1)) << lc) + (prev >> (8 - lc)));
            if (state >= 7) {
                uint32_t match = out[at - rep0 - 1];
                do {
                    uint32_t mb = match >> 7 & 1, b;
                    match <<= 1;
                    b = bit(&r, lit + ((1 + mb) << 8) + m);
                    m = m << 1 | b;
                    if (mb != b) break;
                } while (m < 0x100);
            }
            while (m < 0x100) m = m << 1 | bit(&r, lit + m);
            out[at++] = (uint8_t)m;
            state = state < 4 ? 0 : state < 10 ? state - 3 : state - 6;
            continue;
        }
        if (bit(&r, IS_REP + state)) {                          // one of the last four distances again
            if (at == 0) return -1;
            if (!bit(&r, IS_REP0 + state)) {
                if (!bit(&r, IS_REP0_LONG + state * POS_MAX + pos)) {
                    state = state < 7 ? 9 : 11;
                    if (rep0 >= at) return -1;
                    out[at] = out[at - rep0 - 1];
                    at++;
                    continue;
                }
            } else {
                uint32_t d;
                if (!bit(&r, IS_REP1 + state)) d = rep1;
                else {
                    if (!bit(&r, IS_REP2 + state)) d = rep2;
                    else {
                        d = rep3;
                        rep3 = rep2;
                    }
                    rep2 = rep1;
                }
                rep1 = rep0;
                rep0 = d;
            }
            len = length(&r, REP_LEN, pos);
            state = state < 7 ? 8 : 11;
        } else {                                                // a distance of its own
            rep3 = rep2;
            rep2 = rep1;
            rep1 = rep0;
            len = length(&r, LEN, pos);
            state = state < 7 ? 7 : 10;
            uint32_t slot = tree(&r, POS_SLOT + (len > 3 ? 3 : len) * 64, 6);
            rep0 = slot;
            if (slot >= 4) {
                int direct = (int)(slot >> 1) - 1;
                rep0 = (2 | (slot & 1)) << direct;
                if (slot < 14) rep0 += tree_back(&r, SPEC_POS + rep0 - slot, direct);
                else {
                    uint32_t v = 0;
                    for (int i = direct - 4; i > 0; i--) {
                        norm(&r);
                        r.range >>= 1;
                        uint32_t t = r.code >= r.range;
                        if (t) r.code -= r.range;
                        v = v << 1 | t;
                    }
                    rep0 += (v << 4) + tree_back(&r, ALIGN, 4);
                }
            }
            if (rep0 == 0xFFFFFFFFu) break;                     // the end marker
        }
        len += 2;
        if (rep0 >= at || len > size - at) return -1;
        while (len--) {
            out[at] = out[at - rep0 - 1];
            at++;
        }
    }
    return at == size && !r.bad ? 0 : -1;
}

/* xz's ARM-Thumb filter undone: the packer made each BL's distance an address, the same for every call of a function,
   which packs better */
void unthumb(uint8_t *b, uint32_t size) {
    for (uint32_t i = 0; i + 4 <= size; i += 2)
        if ((b[i + 1] & 0xF8) == 0xF0 && (b[i + 3] & 0xF8) == 0xF8) {
            uint32_t v = (uint32_t)(b[i + 1] & 7) << 19 | (uint32_t)b[i] << 11 | (uint32_t)(b[i + 3] & 7) << 8 | b[i + 2];
            v = ((v << 1) - (i + 4)) >> 1;
            b[i + 1] = 0xF0 | (v >> 19 & 7);
            b[i] = (uint8_t)(v >> 11);
            b[i + 3] = 0xF8 | (v >> 8 & 7);
            b[i + 2] = (uint8_t)v;
            i += 2;
        }
}
