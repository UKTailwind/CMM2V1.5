"""tftp_put.py ADDRESS FILE [NAME]: a file sent to a CMM2 or PicoMite by TFTP (its server is on while the Wi-Fi is joined), for
a PC without a TFTP client. MIT License, as cmm2img.h."""
import os, socket, struct, sys, time

host, path = sys.argv[1:3]
name = sys.argv[3] if len(sys.argv) > 3 else os.path.basename(path)
data = open(path, 'rb').read()
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.settimeout(1.5)
to, sent = (host, 69), struct.pack('>H', 2) + name.encode() + b'\0octet\0'
block, t0 = 0, time.time()
last = len(data) // 512 + 1
while block <= last:
    for tries in range(8):
        s.sendto(sent, to)
        try:
            while True:
                r, peer = s.recvfrom(1024)
                op, n = struct.unpack('>HH', r[:4])
                if op == 5:
                    sys.exit('refused: ' + r[4:].decode('latin-1').strip('\0'))
                if op == 4 and n == block & 0xFFFF:
                    break
            to = peer
            break
        except socket.timeout:
            pass
    else:
        sys.exit('no answer at block %d of %d' % (block, last))
    block += 1
    sent = struct.pack('>HH', 3, block & 0xFFFF) + data[(block - 1) * 512:block * 512]
print('%s: %d bytes in %.1f s' % (name, len(data), time.time() - t0))
