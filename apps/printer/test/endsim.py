"""endsim.py: a pretended AirPrint printer that takes every job, and ends its answer to it (and the connection) in the way asked for, for
trying how printer.app closes. It has a small receive buffer and reads slowly, as a printer does whose memory is full.

    python endsim.py MODE [--port 6331] [--bind ADDRESS] [--jobs N] [--slow-after BYTES]

What is answered, and when:
  after     when the whole job has been read, then closed: the ordinary way
  plain     as soon as the job begins, in one piece (Content-Length)
  chunked   as soon as the job begins, in one chunk, with its end
  late      as chunked, but the end (the 0 chunk) comes 0.1 s later in a packet of its own
  late5     as late, 5 s later
  done      as late, when the whole job has been read
  slow      as done, with a second between its reads once --slow-after bytes have come: its memory is full, and it prints
  mid       as slow, but the end comes 2 s after the slow reads begin, with some of the job still unread
  split     as late, and the last new line 0.3 s after the 0
  open      as plain, but the connection is never closed from this side
  nofin     as done, but closed without the end
  half      as done, but closed after the 0, without the empty line
  silent    the end never comes, the job is all read, and the connection is kept
  broke     the job all read, then a reset without the end
  reset     answered in full when the whole job has been read, then the connection is reset
  cut       half of the end's chunk, then a reset, with the job unread
  hang      the end never comes, and nothing more is read
Each job is said to be whole or not, and how the connection ended.
"""
import argparse, os, re, socket, struct, threading, time

p = argparse.ArgumentParser()
p.add_argument('mode'); p.add_argument('--port', type=int, default=6331); p.add_argument('--bind', default=''); p.add_argument('--jobs', type=int, default=1)
p.add_argument('--slow-after', type=int, default=1435000)
a = p.parse_args()
MODE = a.mode


def attr(tag, name, value):
    return bytes([tag]) + struct.pack('>H', len(name)) + name + struct.pack('>H', len(value)) + value


HEAD = b'\2\0\0\0\0\0\0\1\1' + attr(0x47, b'attributes-charset', b'utf-8') + attr(0x48, b'attributes-natural-language', b'en')
PRINTER = HEAD + b'\4' + attr(0x41, b'printer-make-and-model', b'Endsim') + attr(0x49, b'document-format-supported', b'image/urf') + \
    b''.join(attr(0x44, b'' if i else b'urf-supported', w) for i, w in enumerate((b'W8', b'SRGB24', b'RS300', b'DM1'))) + \
    attr(0x44, b'media-supported', b'iso_a4_210x297mm') + b'\3'
JOB = HEAD + b'\2' + attr(0x21, b'job-id', b'\0\0\0\1') + b'\3'
HTTP = b'HTTP/1.1 200 OK\r\nContent-Type: application/ipp\r\n'


def whole(body):
    return HTTP + b'Content-Length: %d\r\n\r\n' % len(body) + body


def begun(body):
    return HTTP + b'Transfer-Encoding: chunked\r\n\r\n%X\r\n' % len(body) + body + b'\r\n'


def reset(s):
    s.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack('hh' if os.name == 'nt' else 'ii', 1, 0))
    s.close()


def later(s, wait, what):
    def go():
        time.sleep(wait)
        try:
            s.sendall(what)
        except OSError:
            pass
    threading.Thread(target=go, daemon=True).start()


def serve(s):
    """one connection: True if it was a job"""
    s.settimeout(60)
    d, job, end, over = bytearray(), None, 'closed by the app', False
    told = False
    try:
        while True:
            b = s.recv(4096)
            if not b:
                break
            d += b
            i = d.find(b'\r\n\r\n')
            if job is None and i > 0 and len(d) > i + 30:
                op = re.search(rb'(?:\x02\x00|\x01\x01)\x00([\x02\x0b])', d[i + 4:])
                job = op[1] == b'\2'
                t0 = time.time()
                if job and MODE in ('plain', 'open'):
                    s.sendall(whole(JOB))
                elif job and MODE == 'chunked':
                    s.sendall(begun(JOB) + b'0\r\n\r\n')
                elif job and MODE != 'after' and MODE != 'reset':
                    s.sendall(begun(JOB))
                    if MODE in ('late', 'late5'):
                        later(s, 5 if MODE == 'late5' else 0.1, b'0\r\n\r\n')
                    if MODE == 'split':
                        later(s, 0.1, b'0\r\n')
                        later(s, 0.4, b'\r\n')
                    if MODE == 'hang':
                        time.sleep(45)
                        end, over = 'left hanging', True
                        break
            if job and MODE == 'cut' and len(d) > 300000:
                s.sendall(b'0')
                time.sleep(0.2)
                end, over = 'reset by the printer', True
                reset(s)
                break
            if d.endswith(b'\r\n0\r\n\r\n') and not over:
                over = True
                if not job or MODE in ('after', 'reset'):
                    s.sendall(whole(JOB if job else PRINTER))
                if job and MODE in ('done', 'slow'):
                    s.sendall(b'0\r\n\r\n')
                if job and MODE == 'half':
                    s.sendall(b'0\r\n')
                if job and MODE in ('reset', 'broke'):
                    time.sleep(0.05)
                    end = 'reset by the printer'
                    reset(s)
                    break
                if job and MODE in ('split', 'late5'):
                    time.sleep(0.6 if MODE == 'split' else max(0, 5.2 - (time.time() - t0)))
                if MODE not in ('open', 'silent'):
                    try:
                        s.shutdown(socket.SHUT_WR)
                    except OSError:
                        end = 'closed by the app before the answer had ended'
                        break
            if job and MODE == 'mid' and len(d) > a.slow_after and not over and not told:
                told = True
                later(s, 2, b'0\r\n\r\n')
            if job:
                time.sleep(1 if MODE in ('slow', 'mid') and len(d) > a.slow_after else 0.02)
    except ConnectionResetError:
        end = 'RESET by the app'
    except socket.timeout:
        end = 'nothing more for 60 s'
    if job:
        ok = d.endswith(b'\r\n0\r\n\r\n')
        print('%-8s %d bytes, %s, %s' % (MODE, len(d), 'whole' if ok else 'ITS END IS MISSING', end), flush=True)
    return bool(job)


l = socket.socket()
l.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
l.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 8192)
l.bind((a.bind, a.port))
l.listen(4)
l.settimeout(120)
while a.jobs > 0:
    c, _ = l.accept()
    a.jobs -= serve(c)
