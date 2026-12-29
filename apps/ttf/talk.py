"""talk.py PORT SECONDS "command" ["wait for" "send"] ... : a program's run, typing send + Enter when it has written wait for"""
import re, sys, time, serial
s = serial.Serial(); s.port, s.baudrate, s.timeout, s.dtr, s.rts = sys.argv[1], 115200, 0.1, False, False; s.open()
s.write(b'\r'); time.sleep(0.4); s.reset_input_buffer(); s.write(sys.argv[3].encode() + b'\r')
pairs = list(zip(sys.argv[4::2], sys.argv[5::2])); b = b''; t = q = time.time(); at = 0
while time.time() - t < float(sys.argv[2]):
    d = s.read(4096); b += d
    if d: q = time.time()
    if pairs and pairs[0][0].encode() in b[at:]:
        time.sleep(0.2); at = len(b); s.write(pairs.pop(0)[1].encode().decode('unicode_escape').encode('latin-1') + b'\r')
    if (b'DONE' in b or b'Error' in b) and b.rstrip().endswith(b'>') and time.time() - q > 0.7: break
print(re.sub(r'\x1b(\[[?0-9;]*[a-zA-Z]|[78])', '', b.decode('latin-1')).replace('\r', '')[-1500:])
