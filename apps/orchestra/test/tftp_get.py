"""tftp_get.py ADDRESS NAME FILE: a file fetched from a CMM2 or PicoMite by TFTP. MIT License, as cmm2img.h."""
import socket, struct, sys

host, name, path = sys.argv[1:4]
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.settimeout(2)
to, send, want, out = (host, 69), struct.pack('>H', 1) + name.encode() + b'\0octet\0', 1, b''
while True:
    for tries in range(6):
        s.sendto(send, to)
        try:
            r, to = s.recvfrom(1024)
            op, n = struct.unpack('>HH', r[:4])
            if op == 5:
                sys.exit('refused: ' + r[4:].decode('latin-1').strip('\0'))
            if op == 3 and n == want & 0xFFFF:
                break
        except socket.timeout:
            pass
    else:
        sys.exit('no answer at block %d' % want)
    out += r[4:]
    send = struct.pack('>HH', 4, n)
    want += 1
    if len(r) < 516:
        s.sendto(send, to)
        break
open(path, 'wb').write(out)
print(name, len(out), 'bytes')
