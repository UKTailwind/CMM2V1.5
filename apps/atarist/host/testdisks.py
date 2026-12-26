"""testdisks.py: floppies that test an ST's disks and its input, through its own TOS (Atari's or EmuTOS).

    python apps/atarist/host/testdisks.py OUTDIR            writes files.st, work.st, input.st and sound.st (720 KB each)
    python apps/atarist/host/testdisks.py check A.st [B.st]  after the test: what the ST wrote on files.st (and work.st in B:)
    python apps/atarist/host/testdisks.py folder DIR        writes a new folder to be drive C:
    python apps/atarist/host/testdisks.py checkfolder DIR   after the test: what the ST wrote there
    python apps/atarist/host/testdisks.py dim IN.st OUT.dim [used]  the disk as FastCopy Pro's image: all its sectors, or the used ones

files.st  its AUTO program reads A:\\IN.DAT (60,000 bytes), writes it to A:\\OUT.DAT and B:\\OUT.DAT, reads both back and compares, makes the
          folder A:\\NEW with a file in it, and deletes A:\\OLD.DAT. It says what went right, then waits for a key
input.st  its AUTO program shows the keyboard, each key lit while it is down, the mouse's position and buttons and both joysticks, from the
          bytes the keyboard's processor sends
folder    its AUTO program, from drive C:, reads, writes, seeks, lists, renames and deletes files there, makes and removes folders, asks for the
          room left, and starts another program, which has an address to be relocated and gives back 42. Each right is an R in RESULT.TXT
sound.st  its AUTO program says what it plays, and plays it: a scale, the three channels, noise, envelopes, and a sound from samples, put into
          the volume register by Timer A 12,800 times a second. A key plays it again

MIT License, as esp32ste."""
import math, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from demand import Code


def in_dat():                                   # 60,000 bytes that no fault leaves right by chance
    x, out = 12345, bytearray()
    for i in range(30000):
        x = (x * 1103515245 + 12345) & 0x7FFFFFFF
        out += struct.pack('>H', x >> 12 & 0xFFFF)
    return bytes(out)


class Prog(Code):
    """a TOS program: calls, strings"""
    def __init__(self):
        super().__init__()
        self.strings = []

    def pea(self, text):
        name = 's%d' % len(self.strings)
        self.strings.append((name, text))
        self.far(0x487A, name)                  # pea name(pc)

    def call(self, trap, fn, *args):            # each a string, ('w', v), ('l', v), or a word of code ('op', v...)
        size = 2
        for a in reversed(args):
            if isinstance(a, str):
                self.pea(a); size += 4
            elif a[0] == 'w':
                self.w(0x3F3C, a[1]); size += 2             # move.w #v,-(sp)
            elif a[0] == 'l':
                self.wl(0x2F3C, a[1]); size += 4            # move.l #v,-(sp)
            else:
                self.w(*a[2:]); size += a[1]                # ('op', bytes pushed, words)
        self.w(0x3F3C, fn, 0x4E40 | trap)       # move.w #fn,-(sp) ; trap #n
        self.w(0x4FEF, size)                    # lea size(sp),sp

    def say(self, text):
        self.call(1, 9, text)                   # Cconws

    def prg(self):
        for name, text in self.strings:
            self.label(name)
            b = text.encode('latin-1') + b'\0'
            b += b'\0' * (len(b) & 1)
            self.w(*struct.unpack('>%dH' % (len(b) // 2), b))
        t = self.bytes()
        return struct.pack('>HIIIIIIH', 0x601A, len(t), 0, 0, 0, 0, 0, 1) + t               # (1: nothing to relocate)


D7W = ('op', 2, 0x3F07)                         # move.w d7,-(sp): the file's handle
BUF, BACK, SIZE = 0x50000, 0x68000, 60000


def files_prg():
    c = Prog()

    def result(ok, bad, test=0x6B00):           # after a call: d0 < 0 (bmi) is a fault
        c.w(0x4A80)                             # tst.l d0
        n = len(c.words)
        c.far(test, 'bad%d' % n)
        c.say(ok + ': right\r\n')
        c.far(0x6000, 'on%d' % n)
        c.label('bad%d' % n)
        c.say(bad + ': WRONG\r\n')
        c.label('on%d' % n)

    c.say('\x1bEReading and writing files\r\n\r\n')
    c.call(1, 0x3D, 'A:\\IN.DAT', ('w', 0))     # Fopen
    c.w(0x3E00)                                 # move.w d0,d7
    c.call(1, 0x3F, D7W, ('l', SIZE + 100), ('l', BUF))      # Fread
    c.wl(0x0480, SIZE)                          # subi.l #SIZE,d0
    result('A:\\IN.DAT read', 'A:\\IN.DAT', 0x6600)
    c.call(1, 0x3E, D7W)                        # Fclose
    for where in ('A:\\OUT.DAT', 'B:\\OUT.DAT'):
        c.call(1, 0x3C, where, ('w', 0))        # Fcreate
        c.w(0x3E00, 0x4A80)                     # move.w d0,d7 ; tst.l d0
        c.far(0x6A00, 'made' + where[0])        # bpl made
        c.say(where + ' cannot be made\r\n')
        c.far(0x6000, 'next' + where[0])
        c.label('made' + where[0])
        c.call(1, 0x40, D7W, ('l', SIZE), ('l', BUF))        # Fwrite
        c.wl(0x0480, SIZE)
        result(where + ' written', where + ' written', 0x6600)
        c.call(1, 0x3E, D7W)
        c.call(1, 0x3D, where, ('w', 0))
        c.w(0x3E00)
        c.call(1, 0x3F, D7W, ('l', SIZE), ('l', BACK))
        c.call(1, 0x3E, D7W)
        c.wl(0x41F9, BUF)                       # lea BUF,a0
        c.wl(0x43F9, BACK)                      # lea BACK,a1
        c.w(0x323C, SIZE // 4 - 1)              # move.w #n,d1
        c.w(0x7000)                             # moveq #0,d0
        lab = 'cmp' + where[0]
        c.label(lab)
        c.w(0x2418, 0x9499, 0x8082)             # move.l (a0)+,d2 ; sub.l (a1)+,d2 ; or.l d2,d0
        c.far(0x51C9, lab)                      # dbra d1,cmp
        c.wl(0x42B9, BACK)                      # clr.l BACK
        result(where + ' read back', where + ' read back', 0x6600)
        c.label('next' + where[0])
    c.call(1, 0x39, 'A:\\NEW')                  # Dcreate
    result('A:\\NEW made', 'A:\\NEW made')
    c.call(1, 0x3C, 'A:\\NEW\\NOTE.TXT', ('w', 0))
    c.w(0x3E00, 0x4A80)
    c.far(0x6B00, 'nonote')                     # bmi nonote
    c.call(1, 0x40, D7W, ('l', 13), 'From the ST\r\n')
    result('A:\\NEW\\NOTE.TXT written', 'A:\\NEW\\NOTE.TXT written')
    c.call(1, 0x3E, D7W)
    c.label('nonote')
    c.call(1, 0x41, 'A:\\OLD.DAT')              # Fdelete
    result('A:\\OLD.DAT deleted', 'A:\\OLD.DAT deleted')
    c.say('\r\nDone. Press a key')
    c.call(1, 8)                                # Cnecin
    c.w(0x4267, 0x4E41)                         # Pterm0
    return c.prg()


def child_prg():                                # Cconws of a string by its absolute address, which the loader must relocate; Pterm(42)
    code = struct.pack('>HIHHHH', 0x4879, 0x18, 0x3F3C, 9, 0x4E41, 0x5C8F) + struct.pack('>HHHHH', 0x3F3C, 42, 0x3F3C, 0x4C, 0x4E41) + b'The child\r\n\0'
    return struct.pack('>HIIIIIIH', 0x601A, len(code), 0, 0, 0, 0, 0, 0) + code + struct.pack('>IB', 2, 0)


LONG = 'A long name, with commas.text'
RESULTS = 28                                    # the program's checks


def folder_prg():
    c = Prog()
    D5W = ('op', 2, 0x3F05)                     # move.w d5,-(sp): RESULT.TXT's handle

    def result(what, want=None):                # after a call: d0 < 0 is a fault, or anything but want
        n = len(c.words)
        if want is None:
            c.w(0x4A80); c.far(0x6B00, 'bad%d' % n)                                             # tst.l d0 ; bmi
        else:
            c.wl(0x0C80, want & 0xFFFFFFFF); c.far(0x6600, 'bad%d' % n)                         # cmpi.l #want,d0 ; bne
        c.call(1, 0x40, D5W, ('l', 1), 'R')
        c.far(0x6000, 'on%d' % n)
        c.label('bad%d' % n)
        c.say(what + ': WRONG\r\n')
        c.call(1, 0x40, D5W, ('l', 1), 'w')
        c.label('on%d' % n)

    c.w(0x2A6F, 4, 0x4FED, 0x4000)              # movea.l 4(sp),a5 (the basepage) ; lea $4000(a5),sp
    c.say('\x1bEDrive C:\r\n\r\n')
    c.call(1, 0x3C, 'C:\\RESULT.TXT', ('w', 0))
    c.w(0x3A00)                                 # move.w d0,d5
    c.call(1, 0x4A, ('w', 0), ('op', 4, 0x2F0D), ('l', 0x4000)); result('Mshrink', 0)
    c.call(1, 0x19); result('Dgetdrv', 2)
    c.call(1, 0x3D, 'IN.DAT', ('w', 0)); c.w(0x3E00); result('Fopen IN.DAT')
    c.call(1, 0x3F, D7W, ('l', SIZE + 100), ('l', BUF)); result('Fread', SIZE)
    c.call(1, 0x42, ('l', 50000), D7W, ('w', 0)); result('Fseek', 50000)
    c.call(1, 0x3F, D7W, ('l', 4), ('l', BACK))
    c.wl(0x2039, BACK); result('the bytes there', struct.unpack('>i', in_dat()[50000:50004])[0])                # move.l BACK,d0
    c.call(1, 0x42, ('l', 0xFFFFFFFE), D7W, ('w', 2)); result('Fseek from the end', SIZE - 2)
    c.call(1, 0x3E, D7W); result('Fclose', 0)
    c.call(1, 0x3C, 'C:\\OUT.DAT', ('w', 0)); c.w(0x3E00); result('Fcreate')
    c.call(1, 0x40, D7W, ('l', SIZE), ('l', BUF)); result('Fwrite', SIZE)
    c.call(1, 0x3E, D7W)
    c.call(1, 0x3D, '\\OUT.DAT', ('w', 2)); c.w(0x3E00)
    c.call(1, 0x42, ('l', 1000), D7W, ('w', 0))
    c.call(1, 0x40, D7W, ('l', 4), 'HERE'); result('Fwrite in the middle', 4)
    c.call(1, 0x3E, D7W)
    c.call(1, 0x39, 'C:\\NEW'); result('Dcreate', 0)
    c.call(1, 0x39, 'C:\\NEW\\IN'); result('Dcreate in it', 0)
    c.call(1, 0x3B, '\\NEW\\IN'); result('Dsetpath', 0)
    c.call(1, 0x3C, 'NOTE.TXT', ('w', 0)); c.w(0x3E00); result('Fcreate there')
    c.call(1, 0x40, D7W, ('l', 13), 'From the ST\r\n'); result('Fwrite there', 13)
    c.call(1, 0x3E, D7W)
    c.call(1, 0x47, ('l', BUF), ('w', 0))
    c.wl(0x2039, BUF); result('Dgetpath', struct.unpack('>I', b'\\NEW')[0])
    c.call(1, 0x3B, '\\'); result('Dsetpath back', 0)
    c.call(1, 0x41, 'OLD.DAT'); result('Fdelete', 0)
    c.call(1, 0x3D, 'OLD.DAT', ('w', 0)); result('Fopen of none', -33)
    c.call(1, 0x3A, 'C:\\EMPTY'); result('Ddelete', 0)
    c.call(1, 0x56, ('w', 0), 'C:\\SUB\\OLD.NAM', 'C:\\SUB\\NEW.NAM'); result('Frename', 0)
    c.w(0x7C00)                                 # moveq #0,d6: a folder's files counted
    c.call(1, 0x4E, 'C:\\SUB\\*.*', ('w', 0))
    c.label('more')
    c.w(0x4A80); c.far(0x6B00, 'listed'); c.w(0x5286)                                           # tst.l d0 ; bmi ; addq.l #1,d6
    c.call(1, 0x4F); c.far(0x6000, 'more')
    c.label('listed')
    c.w(0x2006); result('Fsfirst and Fsnext', 3)                                                # move.l d6,d0
    c.call(1, 0x3D, 'SUB\\ALONGNAM.TEX', ('w', 0)); c.w(0x3E00); result('Fopen of a long name')
    c.call(1, 0x3F, D7W, ('l', 100), ('l', BUF)); result('Fread of it', 9)
    c.call(1, 0x3E, D7W)
    c.call(1, 0x36, ('l', BUF), ('w', 3)); result('Dfree', 0)
    c.wl(0x2039, BUF); c.w(0x5380); result('some room')                                         # subq.l #1,d0
    c.call(1, 0x4B, ('w', 0), 'C:\\SUB\\CHILD.TOS', '', ('l', 0)); result('Pexec', 42)
    c.call(1, 0x3E, D5W)
    c.say('\r\nDone. Press a key')
    c.call(1, 8)
    c.w(0x4267, 0x4E41)
    return c.prg()


def folder_files():
    return {'IN.DAT': in_dat(), 'OLD.DAT': b'old' * 1000, 'AUTO/FOLDER.PRG': folder_prg(), 'SUB/CHILD.TOS': child_prg(), 'SUB/OLD.NAM': b'renamed',
            'SUB/' + LONG: b'long name'}


def folder(path):
    for n, b in folder_files().items():
        os.makedirs(os.path.dirname(os.path.join(path, n)), exist_ok=True)
        with open(os.path.join(path, n), 'wb') as f:
            f.write(b)
    os.makedirs(os.path.join(path, 'EMPTY'), exist_ok=True)


def check_folder(path):
    want = folder_files()
    del want['OLD.DAT'], want['SUB/OLD.NAM']
    want.update({'SUB/NEW.NAM': b'renamed', 'OUT.DAT': in_dat()[:1000] + b'HERE' + in_dat()[1004:], 'NEW/IN/NOTE.TXT': b'From the ST\r\n'})
    have = {}
    for d, dirs, files in os.walk(path):
        for f in files:
            n = os.path.relpath(os.path.join(d, f), path).replace(os.sep, '/')
            have[n] = open(os.path.join(d, f), 'rb').read()
    marks = have.pop('RESULT.TXT', b'none').decode()
    wrong = [n for n in sorted(set(want) | set(have)) if want.get(n) != have.get(n)] + (['EMPTY'] if os.path.exists(os.path.join(path, 'EMPTY')) else [])
    good = not wrong and set(marks) == {'R'} and len(marks) == RESULTS
    print('%s: %s (%s)' % (path, 'all right' if good else 'WRONG: ' + ', '.join(wrong), marks))
    return good


def dim(image, out, used=False):
    """an image of a disk made by disk(), or of any FAT12 disk, as FastCopy Pro's"""
    d = open(image, 'rb').read()
    bps, spc, res, nfat, root, total, _, spf, spt, sides = struct.unpack_from('<HBHBHHBHHH', d, 11)
    if len(d) > 512 * spt * sides * 86: sides = 2       # (a one-sided disk in an image of both: the file says more than its boot sector)
    tracks = len(d) // (512 * spt * sides)
    fat2, data = res + spf, res + nfat * spf + root // 16
    clusters = (total - data) // spc
    h = struct.pack('>HBBHBBBBBBBB9H', 0x4242, 1, used, 0, sides - 1, 0, spt, 0, 0, 0, tracks - 1, 0, bps, spc, bps * spc, root // 16, spf, fat2, data, clusters, 0)
    assert len(h) == 32
    b = d
    if used:
        fat = lambda i: (struct.unpack_from('<H', d, fat2 * 512 + i * 3 // 2)[0] >> (4 if i & 1 else 0)) & 0xFFF
        at = lambda c: (data + (c - 2) * spc) * 512
        b = d[:data * 512] + b''.join(d[at(c):at(c + 1)] for c in range(2, clusters + 2) if fat(c) and not 0xFF0 <= fat(c) < 0xFF8)
    open(out, 'wb').write(h + b)
    print('%s: %d bytes' % (out, 32 + len(b)))


# the ST's keyboard as text in 40 columns: the row, then (scancode, column, label)
KEYS = [
    (4, [(0x3B + i, 5 + 3 * i, 'F%d' % ((i + 1) % 10)) for i in range(10)]),
    (6, [(0x01, 0, 'Es')] + [(0x02 + i, 3 + 2 * i, ch) for i, ch in enumerate('1234567890-=')] + [(0x29, 27, '`'), (0x0E, 29, 'Bs'),
        (0x62, 32, 'Help'), (0x61, 37, 'Un')]),
    (8, [(0x0F, 0, 'Tab')] + [(0x10 + i, 4 + 2 * i, ch) for i, ch in enumerate('QWERTYUIOP[]')] + [(0x53, 29, 'De'), (0x52, 32, 'In'), (0x48, 35, '^'),
        (0x47, 37, 'Hm')]),
    (10, [(0x1D, 0, 'Ctrl')] + [(0x1E + i, 5 + 2 * i, ch) for i, ch in enumerate('ASDFGHJKL;\'')] + [(0x1C, 27, 'Ret'), (0x2B, 31, '#'), (0x4B, 33, '<'),
        (0x50, 35, 'v'), (0x4D, 37, '>')]),
    (12, [(0x2A, 0, 'Shft'), (0x60, 5, '\\')] + [(0x2C + i, 7 + 2 * i, ch) for i, ch in enumerate('ZXCVBNM,./')] + [(0x36, 27, 'Shft')]),
    (14, [(0x38, 5, 'Alt'), (0x39, 10, '    Space    '), (0x3A, 25, 'Caps')]),
    (16, [(0x63 + i, 4 + 2 * i, ch) for i, ch in enumerate('()/*')] + [(0x67 + i, 13 + 2 * i, ch) for i, ch in enumerate('789456123')] +
         [(0x70, 31, '0'), (0x71, 33, '.'), (0x4A, 35, '-'), (0x4E, 37, '+')]),
    (17, [(0x72, 4, 'Enter (the keypad\'s)')]),
]
PORTS = [(19, 0, 'Mouse x'), (19, 14, 'y'), (20, 0, 'Buttons'), (22, 0, 'Joystick 1'), (23, 0, 'Joystick 0')]
JOY = [(0, 12, 'Up'), (1, 15, 'Down'), (2, 20, 'Left'), (3, 25, 'Right'), (7, 31, 'Fire')]
RING, TAIL = 0x50000, 0x50400                   # the interrupt's bytes, 1024; where the reader is


def input_prg():
    c = Prog()
    at = lambda row, col: '\x1bY%c%c' % (32 + row, 32 + col)
    c.say('\x1bE\x1bf Keys light while they are down. Mouse\r\n and joysticks below.')
    for row, keys in KEYS:
        c.say(''.join(at(row, col) + s for _, col, s in keys))
    c.say(''.join(at(*p[:2]) + p[2] for p in PORTS) + at(20, 12) + 'Left' + at(20, 18) + 'Right')
    c.say(''.join(at(r, col) + s for r in (22, 23) for _, col, s in JOY))
    c.w(0x42A7, 0x3F3C, 0x20, 0x4E41, 0x5C8F)   # clr.l -(sp) ; Super ; addq.l #6,sp
    c.wl(0x4BF9, RING)                          # lea RING,a5: the reader (a6 is the TOS's)
    c.wl(0x23FC, RING); c.w(TAIL >> 16, TAIL & 0xFFFF)      # move.l #RING,TAIL: the interrupt's place
    c.w(0x46FC, 0x2700)                         # move.w #$2700,sr
    c.far(0x41FA, 'acia')                       # lea acia(pc),a0
    c.w(0x21C8, 0x0118)                         # move.l a0,$118.w
    c.w(0x46FC, 0x2300)                         # move.w #$2300,sr
    c.w(0x7800, 0x7A00)                         # moveq #0,d4 ; moveq #0,d5: the mouse's x and y

    c.label('main')
    c.far(0x6100, 'next')                       # bsr next: a byte in d0
    c.w(0x0C40, 0x00F8)                         # cmp.w #$f8,d0
    c.far(0x6500, 'key')                        # blo key
    c.w(0x0C40, 0x00FC)
    c.far(0x6500, 'mouse')                      # blo mouse
    c.w(0x0C40, 0x00FE)
    c.far(0x6500, 'main')                       # blo main (the clock's or a joystick's answer: none asked for)
    # a joystick's: d3 its row
    c.w(0x7616 + 1)                             # moveq #23,d3 ($fe: port 0)
    c.w(0x0C40, 0x00FE)
    c.short(0x6700, 'port')                     # beq.s port
    c.w(0x7616)                                 # moveq #22,d3
    c.label('port')
    c.far(0x6100, 'next')
    c.w(0x3E00)                                 # move.w d0,d7: its bits
    for bit, col, s in JOY:
        c.w(0x3403, 0x323C, col)                # move.w d3,d2 ; move.w #col,d1
        c.w(0x0807, bit)                        # btst #bit,d7
        c.far(0x6100, 'video')                  # bsr video: inverse if the Z flag is clear
        c.say(s)
    c.far(0x6000, 'main')

    c.label('mouse')
    c.w(0x3E00)                                 # move.w d0,d7: its buttons
    c.far(0x6100, 'next')
    c.w(0x4880, 0xD840)                         # ext.w d0 ; add.w d0,d4
    c.far(0x6100, 'next')
    c.w(0x4880, 0xDA40)                         # ext.w d0 ; add.w d0,d5
    for col, reg in ((8, 4), (16, 5)):
        c.w(0x7413, 0x7200 | col, 0xB040)       # moveq #19,d2 ; moveq #col,d1 ; cmp.w d0,d0 (Z: plain)
        c.far(0x6100, 'video')
        c.w(0x3C00 | reg)                       # move.w dN,d6
        c.far(0x6100, 'number')
    for bit, col, s in ((1, 12, 'Left'), (0, 18, 'Right')):
        c.w(0x7414, 0x7200 | col, 0x0807, bit)  # moveq #20,d2 ; moveq #col,d1 ; btst #bit,d7
        c.far(0x6100, 'video')
        c.say(s)
    c.far(0x6000, 'main')

    c.label('key')                              # d0: the scancode, bit 7 set as it goes up
    c.w(0x3E00)                                 # move.w d0,d7
    c.w(0x0247, 0x007F)                         # and.w #$7f,d7
    c.w(0x3C00)                                 # move.w d0,d6
    c.far(0x47FA, 'table')                      # lea table(pc),a3
    c.label('find')
    c.w(0x301B)                                 # move.w (a3)+,d0
    c.far(0x6B00, 'main')                       # bmi main: not one of them
    c.w(0x321B, 0x341B, 0x361B)                 # move.w (a3)+,d1 ; d2 ; d3: the column, the row, its label's place
    c.w(0xB047)                                 # cmp.w d7,d0
    c.short(0x6600, 'find')                     # bne.s find
    c.w(0x0A46, 0x0080, 0x0806, 7)              # eor.w #$80,d6 ; btst #7,d6 (down: not Z)
    c.far(0x6100, 'video')
    c.far(0x47FA, 'table')
    c.w(0x4873, 0x3000)                         # pea 0(a3,d3.w)
    c.w(0x3F3C, 9, 0x4E41, 0x5C8F)              # Cconws ; addq.l #6,sp
    c.far(0x6000, 'main')

    c.label('next')                             # the next byte from the interrupt's ring into d0
    c.wl(0xBBF9, TAIL)                          # cmpa.l TAIL,a5
    c.short(0x6700, 'next')                     # beq.s next
    c.w(0x7000, 0x101D)                         # moveq #0,d0 ; move.b (a5)+,d0
    c.wl(0xBBFC, RING + 1024)                   # cmpa.l #RING+1024,a5
    c.short(0x6600, 'nextx')                    # bne.s
    c.wl(0x4BF9, RING)
    c.label('nextx')
    c.w(0x4E75)

    c.label('video')                            # the cursor to row d2, column d1; inverse if Z is clear
    c.w(0x40C0)                                 # move sr,d0
    c.w(0x48E7, 0x1F00)                         # movem.l d3-d7,-(sp)
    c.w(0x3600)                                 # move.w d0,d3
    c.far(0x41FA, 'where')                      # lea where(pc),a0
    c.w(0x0601, 32, 0x0602, 32)                 # add.b #32,d1 ; add.b #32,d2
    c.w(0x1142, 2, 0x1141, 3)                   # move.b d2,2(a0) ; move.b d1,3(a0)
    c.w(0x117C, ord('q'), 5)                    # move.b #'q',5(a0)
    c.w(0x0803, 2)                              # btst #2,d3 (Z)
    c.short(0x6600, 'plain')                    # bne.s plain
    c.w(0x117C, ord('p'), 5)
    c.label('plain')
    c.w(0x4850, 0x3F3C, 9, 0x4E41, 0x5C8F)      # pea (a0) ; Cconws
    c.w(0x4CDF, 0x00F8)                         # movem.l (sp)+,d3-d7
    c.w(0x4E75)

    c.label('number')                           # d6 as a sign and four digits
    c.far(0x41FA, 'digits')
    c.w(0x10BC, ord('+'))                       # move.b #'+',(a0)
    c.w(0x4A46)                                 # tst.w d6
    c.short(0x6A00, 'positive')                 # bpl.s
    c.w(0x4446, 0x10BC, ord('-'))               # neg.w d6 ; move.b #'-',(a0)
    c.label('positive')
    c.w(0x7203)                                 # moveq #3,d1
    c.label('digit')
    c.w(0x48C6, 0x8DFC, 10)                     # ext.l d6 ; divs #10,d6
    c.w(0x2006, 0x4840, 0x0600, 48)             # move.l d6,d0 ; swap d0 ; add.b #'0',d0
    c.w(0x1180, 0x1001)                         # move.b d0,1(a0,d1.w)
    c.far(0x51C9, 'digit')
    c.w(0x4850, 0x3F3C, 9, 0x4E41, 0x5C8F)
    c.w(0x4E75)

    c.label('acia')                             # the ACIAs' interrupt: the keyboard's byte into the ring
    c.w(0x48E7, 0x8080)                         # movem.l d0/a0,-(sp)
    c.w(0x1038, 0xFC00)                         # move.b $fffffc00.w,d0
    c.w(0x0800, 0)                              # btst #0,d0
    c.short(0x6700, 'none')                     # beq.s none
    c.wl(0x2079, TAIL)                          # movea.l TAIL,a0
    c.w(0x10F8, 0xFC02)                         # move.b $fffffc02.w,(a0)+
    c.wl(0xB1FC, RING + 1024)                   # cmpa.l #,a0
    c.short(0x6600, 'store')
    c.wl(0x41F9, RING)
    c.label('store')
    c.wl(0x23C8, TAIL)                          # move.l a0,TAIL
    c.label('none')
    c.w(0x08B8, 6, 0xFA11)                      # bclr #6,$fffffa11.w: the MFP's in-service bit
    c.w(0x4CDF, 0x0101)                         # movem.l (sp)+,d0/a0
    c.w(0x4E73)
    c.label('where')
    c.w(0x1B59, 0x2020, 0x1B71, 0)              # ESC Y row col ESC q
    c.label('digits')
    c.w(0x2B30, 0x3030, 0x3000)
    # the keys: scancode, column, row, the label's offset from the table; then -1; then the labels
    c.label('table')
    keys = [(code, col, row, s) for row, r in KEYS for code, col, s in r]
    off, labels = 8 * len(keys) + 2, b''
    for code, col, row, s in keys:
        c.w(code, col, row, off + len(labels))
        labels += s.encode() + b'\0'
    c.w(0xFFFF)
    labels += b'\0' * (len(labels) & 1)
    c.w(*struct.unpack('>%dH' % (len(labels) // 2), labels))
    return c.prg()


# ---- the sound chip ----
NOTE = {n: 440 * 2 ** ((i - 9) / 12) for i, n in enumerate('C c D d E F f G g A a B'.split())}       # C4 to B4
tp = lambda hz: round(2005312 / 16 / hz)        # a tone's period: the chip's clock is a quarter of the ST's 8,021,247 Hz
LEVEL = [0, 57, 81, 115, 163, 231, 326, 461, 652, 921, 1303, 1842, 2604, 3683, 5207, 8191]      # its 16 volumes, as esp32ste's psg.c has them


def tune():
    """(what to say, the registers' writes and waits): a word 0xRRVV writes VV to register RR, 0xFEnn waits for nn VBLs, 0xFFFF ends it"""
    def tone(ch, hz):
        return [ch * 2 << 8 | tp(hz) & 255, ch * 2 + 1 << 8 | tp(hz) >> 8]
    vol = lambda ch, v: [8 + ch << 8 | v]
    mix = lambda on: [0x0700 | 0xC0 | 0x3F & ~on]                   # on: bits 0-2 tones, 3-5 noise
    wait = lambda n: [0xFE00 | n]
    quiet = mix(0) + vol(0, 0) + vol(1, 0) + vol(2, 0)
    t = []
    s = mix(1) + vol(0, 13)
    for n, o in zip('CDEFGABC', [1] * 7 + [2]):
        s += tone(0, NOTE[n] * o) + wait(15)
    t.append(('A scale, C to C', s + quiet + wait(20)))
    s = []
    for ch, n in enumerate('CEG'):
        s += tone(ch, NOTE[n]) + vol(ch, 12) + mix(1 << ch) + wait(25)
    t.append(('C, E, G: a channel each, then all', s + mix(7) + wait(60) + quiet + wait(20)))
    s = mix(1) + tone(0, 440)
    for v in range(15, 0, -1):
        s += vol(0, v) + wait(6)
    t.append(('A at each volume, from the loudest', s + quiet + wait(20)))
    s = mix(8) + vol(0, 12)
    for n in (31, 16, 6, 1):
        s += [0x0600 | n] + wait(25)
    t.append(('Noise, from dark to bright', s + quiet + wait(20)))
    s = mix(1) + vol(0, 16) + [0x0B00, 0x0C00 | 40]                 # 40 x 256 ticks a step: 1.3 s
    for n in 'GEC':
        s += tone(0, NOTE[n]) + [0x0D00] + wait(35)
    t.append(('Three notes that die away (envelope 0)', s + wait(40) + quiet + wait(20)))
    s = mix(0) + vol(0, 16)
    for n in 'CDEFGABC':                                            # the envelope itself as the wave: a saw, two octaves down
        e = round(2005312 / 256 / (NOTE[n] / 4))
        s += [0x0B00 | e & 255, 0x0C00 | e >> 8, 0x0D00 | 8] + wait(12)
    t.append(('A buzzing bass (envelope 8)', s + quiet + wait(20)))
    return t


def samples():
    """12,800 a second: a 440 Hz sine that dies away, then three drum beats, each as the nearest of the 16 volumes"""
    w = [math.sin(2 * math.pi * 440 * i / 12800) * math.exp(-i / 6000) for i in range(12800)]
    for k in range(3):
        ph = 0
        for i in range(5120):
            ph += (60 + 180 * math.exp(-i / 500)) / 12800
            w.append(math.sin(2 * math.pi * ph) * math.exp(-i / 1500))
    return bytes(min(range(16), key=lambda v: abs(LEVEL[v] - 4096 * (1 + x))) for x in w) + b'\0\0'


def sound_prg():
    c = Prog()
    AT, END = 0x50000, 0x50004                  # the samples' place now, and their end
    c.w(0x42A7, 0x3F3C, 0x20, 0x4E41, 0x5C8F)   # clr.l -(sp) ; Super ; addq.l #6,sp
    c.label('again')
    c.say('\x1bE\x1bfThe sound chip\r\n\r\n')
    parts = tune()
    for i, (text, _) in enumerate(parts):
        c.say(text + '\r\n')
        c.far(0x47FA, 'tune%d' % i)             # lea tune(pc),a3
        c.far(0x6100, 'play')
    c.say('A sampled sound: a note, then a drum\r\n')
    c.far(0x41FA, 'samples')
    c.wl(0x23C8, AT)                            # move.l a0,AT
    c.wl(0x23FC, 0); c.w(END >> 16, END & 0xFFFF)               # (filled in below)
    c.wl(0xD1FC, len(samples()))                # adda.l #,a0
    c.wl(0x23C8, END)
    c.far(0x41FA, 'timer')
    c.w(0x21C8, 0x0134)                         # move.l a0,$134.w: Timer A's
    c.w(0x11FC, 0x07, 0x8800, 0x11FC, 0xFF, 0x8802)             # register 7: every channel a steady level, as its volume says
    c.w(0x11FC, 0x00, 0xFA19)                   # move.b #0,$fffffa19.w: stopped
    c.w(0x08B8, 5, 0xFA15)                      # bclr #5,$fffffa15.w: no 200 Hz timer, whose handler takes longer than a sample
    c.w(0x11FC, 48, 0xFA1F)                     # 2,457,600 / 4 / 48: 12,800 a second
    c.w(0x08F8, 5, 0xFA07, 0x08F8, 5, 0xFA13)   # bset #5: enabled, let through
    c.w(0x11FC, 0x01, 0xFA19)                   # started: / 4
    c.label('wait')
    c.w(0x3F3C, 37, 0x4E4E, 0x548F)             # Vsync ; addq.l #2,sp
    c.w(0x4A38, 0xFA19)                         # tst.b $fffffa19.w
    c.far(0x6600, 'wait')                       # bne: until it has stopped itself
    c.w(0x08F8, 5, 0xFA15)
    c.say('\r\nDone. A key plays it again')
    c.call(1, 8)                                # Cnecin
    c.far(0x6000, 'again')

    c.label('play')                             # a3: the words
    c.w(0x3C1B)                                 # move.w (a3)+,d6
    c.far(0x6B00, 'special')                    # bmi
    c.w(0x3006, 0xE048)                         # move.w d6,d0 ; lsr.w #8,d0
    c.w(0x11C0, 0x8800, 0x11C6, 0x8802)         # move.b d0,$ffff8800.w ; move.b d6,$ffff8802.w
    c.far(0x6000, 'play')
    c.label('special')
    c.w(0x0C46, 0xFFFF)                         # cmp.w #$ffff,d6
    c.far(0x6700, 'played')
    c.w(0x0246, 0x00FF)                         # and.w #$ff,d6
    c.label('vbls')
    c.w(0x3F3C, 37, 0x4E4E, 0x548F)
    c.w(0x5346)                                 # subq.w #1,d6
    c.far(0x6600, 'vbls')
    c.far(0x6000, 'play')
    c.label('played')
    c.w(0x4E75)

    c.label('timer')                            # the next sample into register 8
    c.w(0x2F08)                                 # move.l a0,-(sp)
    c.wl(0x2079, AT)                            # movea.l AT,a0
    c.w(0x11FC, 0x08, 0x8800, 0x11D8, 0x8802)   # move.b #8,$ffff8800.w ; move.b (a0)+,$ffff8802.w
    c.wl(0x23C8, AT)
    c.wl(0xB1F9, END)                           # cmpa.l END,a0
    c.short(0x6500, 'more')                     # blo.s
    c.w(0x11FC, 0x00, 0xFA19)
    c.label('more')
    c.w(0x08B8, 5, 0xFA0F)                      # bclr #5,$fffffa0f.w: the MFP's in-service bit
    c.w(0x205F, 0x4E73)                         # movea.l (sp)+,a0 ; rte
    for i, (_, words) in enumerate(parts):
        c.label('tune%d' % i)
        c.w(*words, 0xFFFF)
    b = samples()
    c.label('samples')
    c.w(*struct.unpack('>%dH' % (len(b) // 2), b))
    return c.prg()


# ---- a 720 KB disk as TOS formats it: FAT12, clusters of 2 sectors, a root of 112 entries ----
def disk(path, files, title=b'STTEST'):
    d = bytearray(737280)
    d[0:11] = b'\0\0' + title + b'\x20\x26\x25'
    d[11:30] = struct.pack('<HBHBHHBHHHH', 512, 2, 1, 2, 112, 1440, 0xF9, 5, 9, 2, 0)
    fat = [0xFF9, 0xFFF]
    data = 18 * 512                             # 1 + 2 x 5 + 7 sectors

    def store(b):                               # a file's bytes into new clusters: the first one's number
        n = max(1, -(-len(b) // 1024))
        first = len(fat)
        fat.extend([first + i + 1 for i in range(n - 1)] + [0xFFF])
        at = data + (first - 2) * 1024
        d[at:at + len(b)] = b
        return first

    def entry(name, attr, first, size):
        stem, _, ext = name.partition('.')
        return struct.pack('<8s3sB10sHHHI', stem.ljust(8).encode(), ext.ljust(3).encode(), attr, b'\0' * 10, 0x6000, 0x5D99, first, size)
    folders, root = {}, b''
    for name, b in files:
        if '\\' in name:
            folders.setdefault(name.split('\\')[0], []).append((name.split('\\')[1], b))
    for name, b in files:
        if '\\' not in name:
            root += entry(name, 0x20, store(b), len(b))
    for name, inside in folders.items():
        first = len(fat)
        store(b'\0' * 1024)
        t = entry('', 0x10, first, 0) + entry('', 0x10, 0, 0)
        t = b'.          ' + t[11:32] + b'..         ' + t[43:]
        for n, b in inside:
            t += entry(n, 0x20, store(b), len(b))
        d[data + (first - 2) * 1024:data + (first - 2) * 1024 + len(t)] = t
        root += entry(name, 0x10, first, 0)
    d[11 * 512:11 * 512 + len(root)] = root
    f = bytearray(5 * 512)
    for i, v in enumerate(fat):
        o = i * 3 // 2
        if i & 1:
            f[o] |= (v & 15) << 4; f[o + 1] = v >> 4
        else:
            f[o] = v & 0xFF; f[o + 1] |= v >> 8
    d[512:512 + len(f)] = d[6 * 512:6 * 512 + len(f)] = f
    with open(path, 'wb') as out:
        out.write(d)


def tree(path):
    """a disk's files: {name: bytes}, its folders' names with None; the two FATs must be the same"""
    d = open(path, 'rb').read()
    assert d[512:6 * 512] == d[6 * 512:11 * 512], '%s: its two FATs differ' % path
    fat = lambda i: (struct.unpack_from('<H', d, 512 + i * 3 // 2)[0] >> (4 if i & 1 else 0)) & 0xFFF

    def chain(c):
        b = b''
        while 2 <= c < 0xFF0:
            b += d[18 * 512 + (c - 2) * 1024:18 * 512 + (c - 1) * 1024]
            c = fat(c)
        return b
    out = {}

    def walk(b, pre):
        for i in range(0, len(b), 32):
            e = b[i:i + 32]
            if e[0] in (0, 0xE5) or e[11] == 8 or e[0:1] == b'.':
                continue
            name = pre + e[0:8].decode('latin-1').strip() + ('.' + e[8:11].decode('latin-1').strip() if e[8:11].strip() else '')
            first, size = struct.unpack('<HI', e[26:32])
            if e[11] & 0x10:
                out[name] = None
                walk(chain(first), name + '\\')
            else:
                out[name] = chain(first)[:size]
    walk(d[11 * 512:18 * 512], '')
    return out


def check(a, b=None):
    t, good = tree(a), True
    want = [('IN.DAT', t.get('IN.DAT') == in_dat()), ('OUT.DAT', t.get('OUT.DAT') == in_dat()), ('NEW', 'NEW' in t and t['NEW'] is None),
            ('NEW\\NOTE.TXT', t.get('NEW\\NOTE.TXT') == b'From the ST\r\n'), ('OLD.DAT gone', 'OLD.DAT' not in t)]
    if b:
        want.append(('B: OUT.DAT', tree(b).get('OUT.DAT') == in_dat()))
    for name, ok in want:
        good &= ok
    print('%s: %s' % (a, 'all right' if good else 'WRONG: ' + ', '.join(n for n, ok in want if not ok)))
    return good


if __name__ == '__main__':
    if len(sys.argv) > 2 and sys.argv[1] == 'check':
        sys.exit(not check(*sys.argv[2:4]))
    if len(sys.argv) == 3 and sys.argv[1] == 'folder':
        sys.exit(folder(sys.argv[2]))
    if len(sys.argv) == 3 and sys.argv[1] == 'checkfolder':
        sys.exit(not check_folder(sys.argv[2]))
    if len(sys.argv) > 3 and sys.argv[1] == 'dim':
        sys.exit(dim(sys.argv[2], sys.argv[3], 'used' in sys.argv[4:]))
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    os.makedirs(sys.argv[1], exist_ok=True)
    o = lambda n: os.path.join(sys.argv[1], n)
    disk(o('files.st'), [('IN.DAT', in_dat()), ('OLD.DAT', b'old' * 1000), ('AUTO\\FILES.PRG', files_prg())])
    disk(o('work.st'), [('README.TXT', b'The second drive\r\n')])
    disk(o('input.st'), [('AUTO\\INPUT.PRG', input_prg())])
    disk(o('sound.st'), [('AUTO\\SOUND.PRG', sound_prg())])
    print('files.st, work.st, input.st, sound.st in ' + sys.argv[1])
