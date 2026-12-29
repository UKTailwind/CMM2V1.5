"""rawsim.py: a pretended printer on port 9100, which takes a job as it is, for trying printer.app without paper.

    python rawsim.py [--port 9100] [--out DIR] [--end take|reset|refuse|close|early] [--after BYTES] [--wait SECONDS]

What it does with each connection:
    take     takes everything until the other end closes, as a printer does (the default)
    reset    takes what comes, and once nothing has come for --wait seconds (0.2) resets the connection
    refuse   resets the connection as soon as it is made
    early    resets it once it has had --after bytes (4096; 1: at the first that comes)
    close    the same, but closes its side in the ordinary way
Each job goes to DIR as job1.raw, job2.raw..., and a line says how long it was, how it ended and when.
"""
import argparse, os, socket, struct, time


def reset(c):
    c.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack('hh' if os.name == 'nt' else 'ii', 1, 0))
    c.close()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--port', type=int, default=9100)
    p.add_argument('--out', default='.')
    p.add_argument('--end', default='take', choices=['take', 'reset', 'refuse', 'close', 'early'])
    p.add_argument('--after', type=int, default=4096)
    p.add_argument('--wait', type=float, default=0.2)
    a = p.parse_args()
    s = socket.socket()
    s.bind(('', a.port))
    s.listen(4)
    print('port %d, %s' % (a.port, a.end), flush=True)
    n = 0
    while True:
        c, who = s.accept()
        n += 1
        began, last, job, how = time.time(), time.time(), b'', 'closed by the other end'
        if a.end == 'refuse':
            reset(c)
            print('job %d: reset as it was made' % n, flush=True)
            continue
        c.settimeout(a.wait if a.end in ('reset', 'close') else 60)
        while True:
            try:
                d = c.recv(65536)
            except socket.timeout:
                if a.end == 'take' or not job:
                    how = 'nothing for a minute' if a.end == 'take' else None
                    if how:
                        break
                    continue
                if a.end == 'close':
                    c.shutdown(socket.SHUT_WR)
                    how = 'closed here first'
                    c.settimeout(10)
                    try:
                        while c.recv(65536):
                            pass
                    except OSError:
                        pass
                    break
                reset(c)
                how = 'reset here'
                break
            except OSError as e:
                how = 'failed: %s' % e
                break
            if not d:
                break
            job += d
            last = time.time()
            if a.end == 'early' and len(job) >= a.after:
                reset(c)
                how = 'reset here, early'
                break
        c.close()
        open(os.path.join(a.out, 'job%d.raw' % n), 'wb').write(job)
        print('job %d: %d bytes in %.2f s, then %.2f s, %s' % (n, len(job), last - began, time.time() - last, how), flush=True)


if __name__ == '__main__':
    main()
