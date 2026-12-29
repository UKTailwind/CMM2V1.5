"""ippsim.py: a pretended AirPrint / IPP Everywhere printer, for trying printer.app and the printer check without paper.

    python ippsim.py [--port 631] [--bind ADDRESS] [--out DIR] [--path /ipp/print] [--plain-refused] [--cert FILE]
                     [--ipp11] [--gives-all] [--chunked] [--formats urf,pwg,jpeg] [--mono] [--one-side] [--busy N] [--slow SECONDS] [--as m252n]

It is written from RFC 8010 and 8011 (IPP), RFC 9112 (HTTP) and PWG 5100.14, and refuses whatever those do not allow, saying why
on its own screen: a real printer may only close the connection. Each job goes to DIR as job1.urf, job1.pwg...
"""
import argparse, os, re, socket, ssl, struct, sys, threading, time

INT, BOOL, ENUM, OCTETS, RES, RANGE = 0x21, 0x22, 0x23, 0x30, 0x32, 0x33
TEXT, NAME, KEYWORD, URI, CHARSET, LANG, MIME = 0x41, 0x42, 0x44, 0x45, 0x47, 0x48, 0x49
MIMES = {'urf': 'image/urf', 'pwg': 'image/pwg-raster', 'jpeg': 'image/jpeg', 'pdf': 'application/pdf'}


BOTH = 'na_letter_8.5x11in iso_a4_210x297mm'
REAL = {        # what two of TassyJim's printers answered, 29 December 2026 (the media cut down to the two that are printed on)
    'm252n': dict(model='HP Color LaserJet Pro M252n', formats='image/urf application/pdf application/postscript application/vnd.hp-PCL '
        'application/vnd.hp-PCLXL application/PCLm application/octet-stream image/jpeg', compression='none',
        job='copies finishings sides orientation-requested media print-quality printer-resolution output-bin media-col output-mode '
        'ipp-attribute-fidelity job-name page-ranges multiple-document-handling pdf-fit-to-page print-scaling print-color-mode '
        'print-content-optimize manual-duplex-sheet-count margins-pre-applied pclm-source-resolution', margins=[423],
        urf='V1.4 CP99 W8 OB10 PQ3-4-5 ADOBERGB24 DEVRGB24 DEVW8 SRGB24 IS1 MT1-2-3-5-12 RS600', quality=[4, 3], dpi=[600], sides='one-sided',
        scaling='auto auto-fit fill fit none', modes='auto auto-monochrome monochrome color'),
    'envy6400': dict(model='HP ENVY 6400 series', formats='application/vnd.hp-PCL image/jpeg image/urf image/pwg-raster application/PCLm '
        'application/octet-stream', compression='none deflate gzip',
        job='copies finishings finishings-col job-pages-per-set sides orientation-requested media print-quality printer-resolution output-bin '
        'media-col output-mode print-content-optimize pclm-source-resolution print-color-mode ipp-attribute-fidelity job-name page-ranges '
        'multiple-document-handling job-mandatory-attributes print-rendering-intent print-scaling', margins=[296, 0],
        urf='CP1 MT1-2-8-9-10-11 PQ3-4-5 RS300-600 SRGB24 OB9 OFU0 W8-16 DEVW8-16 DEVRGB24-48 ADOBERGB24-48 DM3 IS1 V1.5 FN3', quality=[3, 4, 5],
        dpi=[300, 600, 1200], sides='one-sided two-sided-short-edge two-sided-long-edge', scaling='auto auto-fit fill fit none',
        modes='auto auto-monochrome monochrome color process-monochrome', back='rotated',
        types='sgray_8 srgb_8 adobe-rgb_8 sgray_16 srgb_16 adobe-rgb_16 rgb_8 rgb_16', pwg_dpi=[300, 600]),
}


def real(name, was):
    """was, the simulated printer's attributes, with the real one's in place of those that it gave"""
    r = REAL[name]
    now = {'printer-make-and-model': r['model'], 'document-format-supported': r['formats'].split(), 'compression-supported': r['compression'].split(),
           'job-creation-attributes-supported': r['job'].split(), 'media-supported': BOTH.split(), 'urf-supported': r['urf'].split(),
           'print-quality-supported': r['quality'], 'printer-resolution-supported': [(d, d) for d in r['dpi']], 'sides-supported': r['sides'].split(),
           'print-scaling-supported': r['scaling'].split(), 'print-color-mode-supported': r['modes'].split()}
    now.update({'media-%s-margin-supported' % e: r['margins'] for e in ('left', 'right', 'top', 'bottom')})
    if 'types' in r:
        now.update({'pwg-raster-document-type-supported': r['types'].split(), 'pwg-raster-document-sheet-back': r['back'],
                    'pwg-raster-document-resolution-supported': [(d, d) for d in r['pwg_dpi']]})
    missing = set(now) - {n for n, _, _ in was}
    assert not missing, missing
    return [(n, t, now.get(n, v)) for n, t, v in was if n in now or not n.startswith('pwg-')]


class Bad(Exception):
    """(HTTP status or None, IPP status or None, why)"""


def args():
    p = argparse.ArgumentParser()
    p.add_argument('--port', type=int, default=631)
    p.add_argument('--bind', default='')
    p.add_argument('--out', default='.')
    p.add_argument('--path', default='/ipp/print')
    p.add_argument('--plain-refused', action='store_true', help='426 Upgrade Required unless the connection is encrypted')
    p.add_argument('--cert', help='a PEM file with a key and its certificate: encrypted connections are answered as well')
    p.add_argument('--ipp11', action='store_true', help='refuses IPP 2.0')
    p.add_argument('--gives-all', action='store_true', help='answers with every attribute, whatever was asked for')
    p.add_argument('--chunked', action='store_true', help='answers in chunks')
    p.add_argument('--formats', default='urf,pwg,jpeg')
    p.add_argument('--mono', action='store_true')
    p.add_argument('--one-side', action='store_true')
    p.add_argument('--back', type=int, default=1, help='how it wants the backs of sheets: 1 normal, 2 flipped, 3 rotated, 4 manual-tumble')
    p.add_argument('--early', type=int, help='answers a job with this HTTP status when 100 KB of it have come')
    p.add_argument('--dpi', type=int, default=600)
    p.add_argument('--media', default='iso_a4_210x297mm')
    p.add_argument('--busy', type=int, default=0, help='the first N jobs are refused as busy')
    p.add_argument('--slow', type=float, default=0, help='seconds between the reads of a job')
    p.add_argument('--as', dest='real', choices=sorted(REAL), help='a real printer, as it described itself to printer_check.ps1')
    return p.parse_args()


def attributes(a):
    fm = [MIMES[x] for x in a.formats.split(',')]
    r = [('charset-configured', CHARSET, 'utf-8'), ('charset-supported', CHARSET, 'utf-8'),
         ('printer-name', NAME, 'PRIVATE-NAME'), ('printer-uuid', URI, 'urn:uuid:PRIVATE-UUID'), ('printer-location', TEXT, 'PRIVATE-PLACE'),
         ('printer-uri-supported', URI, ['ipp://192.168.7.7:631' + a.path, 'ipps://192.168.7.7:631' + a.path]),
         ('uri-security-supported', KEYWORD, ['none', 'tls']), ('uri-authentication-supported', KEYWORD, ['none', 'none']),
         ('printer-make-and-model', TEXT, 'Simulated Printer 1'), ('printer-state', ENUM, 3), ('printer-state-reasons', KEYWORD, 'none'),
         ('printer-is-accepting-jobs', BOOL, True), ('queued-job-count', INT, 0),
         ('ipp-versions-supported', KEYWORD, ['1.1'] if a.ipp11 else ['1.0', '1.1', '2.0']),
         ('operations-supported', ENUM, [2, 4, 5, 6, 8, 9, 10, 11, 0x3b, 0x3c]),
         ('document-format-supported', MIME, ['application/octet-stream'] + fm), ('document-format-default', MIME, 'application/octet-stream'),
         ('compression-supported', KEYWORD, ['none', 'gzip']), ('media-default', KEYWORD, a.media), ('media-ready', KEYWORD, [a.media]),
         ('media-supported', KEYWORD, ['na_letter_8.5x11in', 'na_legal_8.5x14in', 'iso_a5_148x210mm', 'iso_a4_210x297mm']),
         ('media-type-supported', KEYWORD, ['stationery', 'photographic']),
         ('media-bottom-margin-supported', INT, [0, 500]), ('media-top-margin-supported', INT, [0, 300]),
         ('media-left-margin-supported', INT, [0, 340]), ('media-right-margin-supported', INT, [0, 340]),
         ('sides-supported', KEYWORD, ['one-sided'] + ([] if a.one_side else ['two-sided-long-edge', 'two-sided-short-edge'])),
         ('print-color-mode-supported', KEYWORD, ['monochrome', 'auto'] + ([] if a.mono else ['color'])),
         ('print-quality-supported', ENUM, [3, 4, 5]), ('print-scaling-supported', KEYWORD, ['auto', 'fit', 'none']), ('printer-resolution-supported', RES, [(a.dpi, a.dpi)]),
         ('job-creation-attributes-supported', KEYWORD, ['copies', 'media', 'media-col', 'sides', 'print-color-mode', 'print-quality', 'print-scaling'])]
    if 'urf' in a.formats:
        r += [('urf-supported', KEYWORD, ['V1.4', 'CP1', 'W8'] + ([] if a.mono else ['SRGB24']) + ['RS%d' % a.dpi, 'MT1-8-11', 'IS1', 'OB10', 'PQ3-4-5']
               + ([] if a.one_side else ['DM%d' % a.back]))]
    if 'pwg' in a.formats:
        r += [('pwg-raster-document-type-supported', KEYWORD, ['sgray_8'] + ([] if a.mono else ['srgb_8'])),
              ('pwg-raster-document-resolution-supported', RES, [(a.dpi, a.dpi)]), ('pwg-raster-document-sheet-back', KEYWORD, ['normal', 'flipped', 'rotated', 'manual-tumble'][a.back - 1])]
    return r


def value(tag, v):
    if tag in (INT, ENUM):
        return struct.pack('>i', v)
    if tag == BOOL:
        return bytes([v])
    if tag == RES:
        return struct.pack('>iib', v[0], v[1], 3)
    return v.encode('utf-8')


def attr(name, tag, vs):
    o = b''
    for i, v in enumerate(vs if isinstance(vs, list) else [vs]):
        n = name.encode() if i == 0 else b''
        d = value(tag, v)
        o += struct.pack('>BH', tag, len(n)) + n + struct.pack('>H', len(d)) + d
    return o


def collection(name):                           # media-col-default, as every real one has: what reads the answer must step over it
    m = lambda n, tag, v: struct.pack('>BHH', 0x4a, 0, len(n)) + n.encode() + struct.pack('>BHH', tag, 0, len(v)) + v
    size = m('media-size', 0x34, b'') + m('x-dimension', INT, struct.pack('>i', 21000)) + m('y-dimension', INT, struct.pack('>i', 29700)) + struct.pack('>BHH', 0x37, 0, 0)
    return struct.pack('>BH', 0x34, len(name)) + name.encode() + struct.pack('>H', 0) + size + m('media-type', KEYWORD, b'inside-a-collection') + struct.pack('>BHH', 0x37, 0, 0)


def parse(b):
    """an IPP request: version, operation, id, [(group tag, [(name, [(tag, value)])])], where the document begins"""
    if len(b) < 9:
        raise Bad(400, None, 'an IPP request of %d bytes' % len(b))
    ver, op, rid = b[0:2], *struct.unpack('>HI', b[2:8])
    if rid == 0:
        raise Bad(None, 0x0400, 'request-id 0')
    i, groups = 8, []
    while True:
        if i >= len(b):
            raise Bad(None, 0x0400, 'no end-of-attributes tag')
        t = b[i]
        i += 1
        if t == 3:
            return ver, op, rid, groups, i
        if t < 0x10:
            groups.append((t, []))
            continue
        if not groups:
            raise Bad(None, 0x0400, 'an attribute before any group')
        n, = struct.unpack('>H', b[i:i + 2])
        name = b[i + 2:i + 2 + n].decode()
        i += 2 + n
        n, = struct.unpack('>H', b[i:i + 2])
        v = b[i + 2:i + 2 + n]
        if len(v) != n:
            raise Bad(None, 0x0400, 'an attribute runs past the end')
        i += 2 + n
        at = groups[-1][1]
        if name:
            if name in [x for x, _ in at]:
                raise Bad(None, 0x0400, name + ' given twice')
            at.append((name, [(t, v)]))
        elif not at:
            raise Bad(None, 0x0400, 'a second value with no first')
        else:
            at[-1][1].append((t, v))


class Printer:
    def __init__(self, a):
        self.a, self.jobs, self.busy, self.lock = a, 0, a.busy, threading.Lock()
        self.attrs = attributes(a)
        if a.real:
            self.attrs = real(a.real, self.attrs)

    def say(self, *x):
        print(time.strftime('%H:%M:%S'), *x, flush=True)

    def ipp(self, body, target):
        ver, op, rid, groups, end = parse(body)
        reply = lambda st, more=b'', why=None: (ver if ver in (b'\1\1', b'\2\0') else b'\1\1') + struct.pack('>HI', st, rid) + b'\x01' + \
            attr('attributes-charset', CHARSET, 'utf-8') + attr('attributes-natural-language', LANG, 'en') + \
            (attr('status-message', TEXT, why) if why else b'') + more + b'\x03'
        try:
            if ver not in ((b'\1\0', b'\1\1') if self.a.ipp11 else (b'\1\0', b'\1\1', b'\2\0')):
                raise Bad(None, 0x0503, 'IPP version %d.%d' % tuple(ver))
            if not groups or groups[0][0] != 1:
                raise Bad(None, 0x0400, 'the operation group is not first')
            o = groups[0][1]
            if [n for n, _ in o[:2]] != ['attributes-charset', 'attributes-natural-language'] or o[0][1][0][0] != CHARSET or o[1][1][0][0] != LANG:
                raise Bad(None, 0x0400, 'attributes-charset and attributes-natural-language must be the first two')
            o = dict(o)
            if 'printer-uri' not in o or o['printer-uri'][0][0] != URI:
                raise Bad(None, 0x0400, 'no printer-uri')
            uri = o['printer-uri'][0][1].decode()
            if not re.fullmatch(r'ipps?://[^/]+' + re.escape(self.a.path), uri):
                raise Bad(None, 0x0406, 'printer-uri ' + uri)
            if op == 0x0b:
                want = [v.decode() for t, v in o.get('requested-attributes', [])]
                if any(t != KEYWORD for t, v in o.get('requested-attributes', [])):
                    raise Bad(None, 0x0400, 'requested-attributes must be keywords')
                if self.a.gives_all:
                    want = []
                known = [x for x in self.attrs if not want or 'all' in want or x[0] in want]
                more = b''.join(attr(*x) for x in known)
                if not want or 'all' in want:
                    more = more[:0] + collection('media-col-default') + more
                self.say('Get-Printer-Attributes: %d asked for, %d given' % (len(want), len(known)))
                return reply(0, b'\x04' + more)
            if op in (2, 4):
                return self.job(op, o, dict(groups[1][1]) if len(groups) > 1 and groups[1][0] == 2 else {}, groups, body[end:], reply)
            raise Bad(None, 0x0501, 'operation %#x' % op)
        except Bad as e:
            self.say('REFUSED %#06x: %s' % (e.args[1], e.args[2]))
            return reply(e.args[1], why=e.args[2])

    def job(self, op, o, j, groups, doc, reply):
        if len(groups) > 1 and [g[0] for g in groups] != [1, 2]:
            raise Bad(None, 0x0400, 'groups %s' % [g[0] for g in groups])
        fm = o['document-format'][0][1].decode() if 'document-format' in o else 'application/octet-stream'
        sup = {n: v if isinstance(v, list) else [v] for n, t, v in self.attrs}
        if fm not in sup['document-format-supported']:
            raise Bad(None, 0x040a, 'document-format ' + fm)
        for n, vs in j.items():
            t, v = vs[0]
            if n not in sup['job-creation-attributes-supported']:
                raise Bad(None, 0x040b, 'job attribute %s is not one of its' % n)
            if n in ('media', 'sides', 'print-color-mode', 'print-scaling') and (t != KEYWORD or v.decode() not in sup[n + '-supported']):
                raise Bad(None, 0x040b, '%s %r' % (n, v))
            if n == 'print-quality' and (t != ENUM or struct.unpack('>i', v)[0] not in (3, 4, 5)):
                raise Bad(None, 0x040b, 'print-quality %r' % v)
        shown = ', '.join('%s=%s' % (n, struct.unpack('>i', vs[0][1])[0] if vs[0][0] in (INT, ENUM) else vs[0][1].decode()) for n, vs in j.items())
        if op == 4:
            self.say('Validate-Job: %s; %s' % (fm, shown))
            return reply(0)
        with self.lock:
            if self.busy > 0:
                self.busy -= 1
                raise Bad(None, 0x0507, 'busy')
            self.jobs += 1
            n = self.jobs
        if not doc:
            raise Bad(None, 0x0400, 'Print-Job with no document')
        ext = {v: k for k, v in MIMES.items()}.get(fm, 'bin')
        with open(os.path.join(self.a.out, 'job%d.%s' % (n, ext)), 'wb') as f:
            f.write(doc)
        self.say('Print-Job %d: %s, %d bytes; %s' % (n, fm, len(doc), shown))
        return reply(0, b'\x02' + attr('job-id', INT, n) + attr('job-uri', URI, 'ipp://x%s/%d' % (self.a.path, n)) + attr('job-state', ENUM, 5) +
                     attr('job-state-reasons', KEYWORD, 'none'))

    def client(self, s, who):
        try:
            s.settimeout(60)
            enc = s.recv(1, socket.MSG_PEEK) == b'\x16'
            if enc:
                if not self.a.cert:
                    self.say('an encrypted connection: closed, as this printer takes none')
                    return
                c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
                c.load_cert_chain(self.a.cert)
                s = c.wrap_socket(s, server_side=True)
            f = s.makefile('rb')
            while self.request(s, f, enc):
                pass
        except (OSError, ssl.SSLError) as e:
            self.say('connection lost: %r' % e)
        finally:
            s.close()

    def request(self, s, f, enc):
        line = f.readline(4096)
        if not line:
            return False
        code, why, body = 200, 'OK', b''
        extra = ''
        keep = True
        try:
            m = re.fullmatch(rb'(\S+) (\S+) HTTP/1\.1\r\n', line)
            if not m:
                raise Bad(400, None, 'request line %r' % line)
            h = {}
            while True:
                l = f.readline(8192)
                if l == b'\r\n':
                    break
                k = re.fullmatch(rb'([!#$%&\'*+.^_`|~0-9A-Za-z-]+):[ \t]*(.*?)[ \t]*\r\n', l)
                if not k:
                    raise Bad(400, None, 'header %r' % l)
                h[k[1].decode().lower()] = k[2].decode()
            keep = h.get('connection', '').lower() != 'close'
            if 'host' not in h:
                raise Bad(400, None, 'no Host')
            if self.a.plain_refused and not enc:
                extra = 'Upgrade: TLS/1.2, HTTP/1.1\r\n'
                keep = False
                raise Bad(426, None, 'plain connection refused')
            if m[1] != b'POST':
                raise Bad(405, None, m[1].decode())
            if m[2].decode() != self.a.path:
                raise Bad(404, None, 'path ' + m[2].decode())
            if h.get('content-type', '').lower() != 'application/ipp':
                raise Bad(415, None, 'Content-Type ' + h.get('content-type', '(none)'))
            if h.get('expect', '').lower() == '100-continue':
                s.sendall(b'HTTP/1.1 100 Continue\r\n\r\n')
            if 'transfer-encoding' in h:
                if h['transfer-encoding'].lower() != 'chunked' or 'content-length' in h:
                    raise Bad(400, None, 'Transfer-Encoding ' + h['transfer-encoding'])
                body, ch = [], 0
                while True:
                    l = f.readline(64)
                    if not re.fullmatch(rb'[0-9A-Fa-f]{1,8}\r\n', l):
                        raise Bad(400, None, 'chunk size %r' % l)
                    n = int(l, 16)
                    if n == 0:
                        if f.readline(8) != b'\r\n':
                            raise Bad(400, None, 'after the last chunk')
                        break
                    d = f.read(n)
                    if len(d) != n:
                        raise Bad(400, None, 'cut short in a chunk')
                    if f.read(2) != b'\r\n':
                        raise Bad(400, None, 'no new line after a chunk')
                    body.append(d)
                    ch += 1
                    if self.a.early and sum(map(len, body)) > 100000:
                        raise Bad(self.a.early, None, 'refused part way')
                    if self.a.slow:
                        time.sleep(self.a.slow)
                body = b''.join(body)
            elif 'content-length' in h:
                n, d = int(h['content-length']), []
                while n:
                    x = f.read(min(n, 65536))
                    if not x:
                        raise Bad(400, None, 'cut short: %d bytes missing' % n)
                    d.append(x)
                    n -= len(x)
                    if self.a.slow:
                        time.sleep(self.a.slow)
                body = b''.join(d)
            else:
                raise Bad(411, None, 'neither Content-Length nor chunks')
            body = self.ipp(body, m[2].decode())
        except Bad as e:
            code, why, body = e.args[0] or 400, 'Refused', b''
            keep = False
            self.say('HTTP %d: %s' % (code, e.args[2]))
        head = 'HTTP/1.1 %d %s\r\n%sServer: ippsim\r\nContent-Type: application/ipp\r\nConnection: %s\r\n' % (code, why, extra, 'keep-alive' if keep else 'close')
        if self.a.chunked and body:
            s.sendall(head.encode() + b'Transfer-Encoding: chunked\r\n\r\n')
            for i in range(0, len(body), 700):
                s.sendall(b'%X\r\n' % len(body[i:i + 700]) + body[i:i + 700] + b'\r\n')
            s.sendall(b'0\r\n\r\n')
        else:
            s.sendall(head.encode() + b'Content-Length: %d\r\n\r\n' % len(body) + body)
        return keep


def main():
    a = args()
    os.makedirs(a.out, exist_ok=True)
    p = Printer(a)
    s = socket.create_server((a.bind, a.port), backlog=8)
    p.say('a simulated printer on port %d, path %s' % (a.port, a.path))
    while True:
        c, who = s.accept()
        threading.Thread(target=p.client, args=(c, who), daemon=True).start()


if __name__ == '__main__':
    main()
