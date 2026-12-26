"""demand.py: boot floppies that keep an ST busy, for the speed test (st_cmm2.c, -floppy).

    python apps/atarist/host/demand.py OUTDIR       writes regs.st, sprites.st, lines.st, spectrum.st and bars.st (720 KB each)

Each disk's boot sector takes the machine over in low resolution at 50 Hz, its screen at $40000, and (but for bars) never waits for anything:

  regs      4-cycle instructions between registers alone: as many instructions a frame as a 68000 can do
  sprites   masked and shifted 16-line sprites at pseudo-random places, a subroutine a line: what a game's 68000 does
  lines     sprites, with an HBL interrupt that writes 8 of the 16 colours on every line
  bars      a still picture to look at: colours 0 to 15 and 0 to 3 again as upright bars 16 pixels wide, 1 to 8 of them of
            another colour on every line by the HBL interrupt, the same in every frame. This one waits, in STOP
  spectrum  writes the palette without a pause, a colour every few pixels, as a Spectrum 512 picture's viewer does

The frames the program has seen are counted at $3FF00 by its VBL handler. MIT License, as esp32ste."""
import os, struct, sys

PATTERN, SCREEN, VBLS = 0x20000, 0x40000, 0x3FF00
PALETTE = [0x000, 0x700, 0x070, 0x007, 0x770, 0x077, 0x707, 0x777, 0x333, 0x300, 0x030, 0x003, 0x330, 0x033, 0x303, 0x555]


class Code:
    """68000 words, labels, and PC-relative displacements filled in at the end"""
    def __init__(self):
        self.words, self.labels, self.fix = [], {}, []

    def w(self, *v):
        self.words += [x & 0xFFFF for x in v]

    def wl(self, op, v):                        # an opcode, then a long
        self.w(op, v >> 16, v)

    def label(self, name):
        self.labels[name] = 2 * len(self.words)

    def short(self, op, name):                  # Bcc.S, BSR.S
        self.fix.append((True, len(self.words), name))
        self.w(op)

    def far(self, op, name):                    # DBcc, LEA (d16,PC), Bcc.W: the displacement's word after
        self.w(op)
        self.fix.append((False, len(self.words), name))
        self.w(0)

    def bytes(self):
        for short, i, name in self.fix:
            d = self.labels[name] - 2 * i
            if short:
                d -= 2
                assert d and -128 <= d < 128, name
                self.words[i] |= d & 0xFF
            else:
                self.words[i] = d & 0xFFFF
        return b''.join(struct.pack('>H', x) for x in self.words)


def program(kind):
    c = Code()
    c.w(0x46FC, 0x2700)                         # move.w #$2700,sr
    c.wl(0x41F9, 0xFF8240)                      # lea $ff8240,a0
    c.far(0x43FA, 'palette')                    # lea palette(pc),a1
    c.w(0x7007)                                 # moveq #7,d0
    c.label('pal')
    c.w(0x20D9)                                 # move.l (a1)+,(a0)+
    c.far(0x51C8, 'pal')                        # dbra d0,pal
    for reg, v in ((0xFF8260, 0), (0xFF820A, 2), (0xFF8201, SCREEN >> 16), (0xFF8203, (SCREEN >> 8) & 0xFF)):
        c.w(0x13FC, v)                          # move.b #v,reg
        c.w(reg >> 16, reg)
    c.wl(0x42B9, VBLS)                          # clr.l VBLS
    c.wl(0x41F9, PATTERN)                       # lea PATTERN,a0
    c.wl(0x43F9, SCREEN)                        # lea SCREEN,a1
    c.w(0x343C, 15999)                          # move.w #15999,d2
    c.w(0x303C, 0x1234)                         # move.w #$1234,d0
    c.label('fill')
    c.w(0x30C0, 0x32C0)                         # move.w d0,(a0)+ ; move.w d0,(a1)+
    c.w(0xD07C, 0x9E37)                         # add.w #$9e37,d0
    c.far(0x51CA, 'fill')                       # dbra d2,fill
    if kind == 'bars':                          # group g of each line: colour g's four planes
        for reg in (0xFFFA07, 0xFFFA09):        # move.b #0,reg: none of the MFP's interrupts (the TOS's 200 Hz clock would
            c.w(0x13FC, 0, reg >> 16, reg)      # take an HBL's place, and move the lines' colours after it)
        c.wl(0x43F9, SCREEN)                    # lea SCREEN,a1
        c.w(0x343C, 199)                        # move.w #199,d2
        c.label('barline')
        c.w(0x7000, 0x7800, 0x7A00)             # moveq #0,d0 (the group) ; moveq #0,d4 ; moveq #0,d5
        c.label('group')
        c.w(0x3200, 0x7603)                     # move.w d0,d1 ; moveq #3,d3
        c.label('plane')
        c.w(0xE249)                             # lsr.w #1,d1 (the plane's bit into X)
        c.w(0x9945, 0x32C4)                     # subx.w d5,d4 ; move.w d4,(a1)+ (d4 = d5 = 0 before: 0 or $ffff)
        c.w(0x7800)                             # moveq #0,d4
        c.far(0x51CB, 'plane')                  # dbra d3,plane
        c.w(0x5240, 0x0C40, 20)                 # addq.w #1,d0 ; cmp.w #20,d0
        c.short(0x6600, 'group')                # bne.s group
        c.far(0x51CA, 'barline')                # dbra d2,barline
    c.far(0x41FA, 'vbl')                        # lea vbl(pc),a0
    c.w(0x21C8, 0x0070)                         # move.l a0,$70.w
    c.far(0x41FA, 'hbl')                        # lea hbl(pc),a0
    c.w(0x21C8, 0x0068)                         # move.l a0,$68.w
    c.wl(0x4DF9, PATTERN)                       # lea PATTERN,a6 (the HBL's colours)
    c.w(0x46FC, 0x2100 if kind in ('lines', 'bars') else 0x2300)      # move.w #,sr: HBL (2) too, or VBL (4) and the MFP (6)
    c.w(0x7C01)                                 # moveq #1,d6
    if kind == 'bars':
        c.label('main')
        c.w(0x4E72, 0x2100)                     # stop #$2100 (each interrupt then comes at the same place in its line)
        c.short(0x6000, 'main')                 # bra.s main
    elif kind == 'regs':
        c.label('main')
        c.w(0x303C, 499)                        # move.w #499,d0
        c.label('loop')
        for i in range(6):                      # add.w d1,d2 ; eor.w d2,d3 ; sub.w d3,d4 ; and.w d4,d5 ; move.w d5,d1 ; addq.w #1,d2
            c.w(0xD441, 0xB543, 0x9843, 0xCA44, 0x3205, 0x5242)
        c.far(0x51C8, 'loop')                   # dbra d0,loop
        c.short(0x6000, 'main')                 # bra.s main
    elif kind == 'spectrum':
        c.label('main')
        c.wl(0x41F9, PATTERN)                   # lea PATTERN,a0
        c.w(0x303C, 799)                        # move.w #799,d0
        c.label('loop')
        c.w(0x43F8, 0x8240)                     # lea $ffff8240.w,a1
        c.w(*[0x22D8] * 8)                      # move.l (a0)+,(a1)+ (8 of them: the whole palette)
        c.far(0x51C8, 'loop')                   # dbra d0,loop
        c.short(0x6000, 'main')                 # bra.s main
    else:
        c.wl(0x47F9, SCREEN)                    # lea SCREEN,a3
        c.label('sprite')
        c.w(0xCCFC, 0x4E35)                     # mulu #$4e35,d6
        c.w(0x5246)                             # addq.w #1,d6
        c.w(0x3006)                             # move.w d6,d0
        c.w(0xC07C, 0x7FF8)                     # and.w #$7ff8,d0 (the last ones run past the screen: free RAM)
        c.w(0x43F3, 0x0000)                     # lea 0(a3,d0.w),a1
        c.wl(0x41F9, PATTERN + 0x100)           # lea PATTERN+$100,a0
        c.w(0x3606)                             # move.w d6,d3
        c.w(0xC67C, 15)                         # and.w #15,d3
        c.w(0x780F)                             # moveq #15,d4
        c.label('row')
        c.short(0x6100, 'group')                # bsr.s group
        c.w(0x43E9, 152)                        # lea 152(a1),a1
        c.far(0x51CC, 'row')                    # dbra d4,row
        c.short(0x6000, 'sprite')               # bra.s sprite
        c.label('group')
        for i in range(2):
            c.w(0x2018)                         # move.l (a0)+,d0
            c.w(0xE6B8)                         # ror.l d3,d0
            c.w(0x2200)                         # move.l d0,d1
            c.w(0x4681)                         # not.l d1
            c.w(0xC291)                         # and.l (a1),d1
            c.w(0xBD81)                         # eor.l d6,d1 (this sprite's own bits: d0's would only ever set bits, and the
                                                # screen fill with colour 15)
            c.w(0x22C1)                         # move.l d1,(a1)+
        c.w(0x4A40)                             # tst.w d0
        c.short(0x6700, 'zero')                 # beq.s zero
        c.w(0x5242)                             # addq.w #1,d2
        c.label('zero')
        c.w(0x4E75)                             # rts
    c.label('vbl')
    c.wl(0x52B9, VBLS)                          # addq.l #1,VBLS
    c.wl(0x4DF9, PATTERN)                       # lea PATTERN,a6
    c.w(0x4E73)                                 # rte
    c.label('hbl')
    for reg in (0x8242, 0x8246, 0x824A, 0x824E):
        c.w(0x21DE, reg)                        # move.l (a6)+,reg.w
    c.w(0x4E73)                                 # rte
    c.label('palette')
    c.w(*PALETTE)
    return c.bytes()


def disk(kind, path):
    code = program(kind)
    s = bytearray(512)
    s[0:2] = b'\x60\x1C'                        # bra.s $1e
    s[2:8] = b'DEMAND'
    s[8:11] = b'\x20\x26\x12'
    s[11:30] = struct.pack('<HBHBHHBHHHH', 512, 2, 1, 2, 112, 1440, 0xF9, 5, 9, 2, 0)
    assert len(code) <= 480, len(code)
    s[30:30 + len(code)] = code
    s[510:512] = struct.pack('>H', (0x1234 - sum(struct.unpack('>255H', bytes(s[:510])))) & 0xFFFF)     # (bootable)
    d = bytearray(737280)
    d[0:512] = s
    for fat in (1, 6):
        d[fat * 512:fat * 512 + 3] = b'\xF9\xFF\xFF'
    with open(path, 'wb') as f:
        f.write(d)
    print('%s: %d bytes of code' % (path, len(code)))


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    os.makedirs(sys.argv[1], exist_ok=True)
    for k in ('regs', 'sprites', 'lines', 'spectrum', 'bars'):
        disk(k, os.path.join(sys.argv[1], k + '.st'))
