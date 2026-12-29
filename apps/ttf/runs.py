"""runs.py PORT SECONDS "command" "RUN ..." ... : a MODE is held SECONDS or more; each RUN is read until DONE or an error, and what is WRONG shown"""
import re
import sys
import time
import serial
s = serial.Serial()
s.port, s.baudrate, s.timeout, s.dtr, s.rts = sys.argv[1], 115200, 0.1, False, False
s.open()
hold = float(sys.argv[2])
def until(sec, done=None):
    b = b''
    t = q = time.time()
    while time.time() - t < sec:
        d = s.read(4096)
        if d:
            b += d
            q = time.time()
        elif time.time() - q > 0.5 and b.rstrip(b' ').endswith(b'>') and (done is None or done in b or b'Error' in b):
            return b, True
    return b, False
s.write(b'\r')
until(3)
mode = 0
for c in sys.argv[3:]:
    if re.match('MODE|OPTION DEFAULT MODE|RUN .*,', c.upper()):
        time.sleep(max(0, mode + hold - time.time()))
        mode = time.time()
    s.write(c.encode() + b'\r')
    b, ok = until(90, b'DONE' if c.upper().startswith('RUN') else None)
    t = re.sub(r'\x1b(\[[?0-9;]*[a-zA-Z]|[78])', '', b.decode('latin-1')).replace('\r', '')
    if re.match('RUN .*,', c.upper()):                             # (the program's own mode: the default one is back)
        mode = time.time()
    keep = [l for l in t.split('\n') if re.search(r'WRONG|right|Error| ms|late$|^\*', l)] if c.upper().startswith('RUN') else t.split('\n')[1:-1]
    print(c, '|', ' / '.join(keep)[:1500], '' if ok else ' *** NO PROMPT', flush=True)
    if re.match('MODE|OPTION DEFAULT MODE', c.upper()):
        time.sleep(3)
time.sleep(max(0, mode + hold - time.time()))
