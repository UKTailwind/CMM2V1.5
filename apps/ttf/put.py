"""put.py IP file ... : files to A:/ttf on a CMM2 by TFTP, read back and compared; get:NAME reads A:/ttf/NAME to out/"""
import os
import sys
import time
sys.path.insert(0, 'D:/Dropbox/PicoMite/mmbasic-conformance/tools')
import peer
ip = sys.argv[1]
for f in sys.argv[2:]:
    get = f.startswith('get:')
    n = 'A:/ttf/' + os.path.basename(f[4:] if get else f)
    def rd():
        r = peer.tftp_get(ip, n)
        return r[0] if isinstance(r, tuple) else r
    t = time.time()
    if get:
        d = rd()
        open('out/' + f[4:], 'wb').write(d)
        print('got', n, len(d))
    else:
        d = open(f, 'rb').read()
        peer.tftp_put(ip, n, d)
        assert rd() == d, n
        print('put', n, len(d), 'read back the same, %.0f s' % (time.time() - t))
