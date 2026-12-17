# board.py PORT BAUD FILE.app[,ARGS[/ARGS...]] ...: each program sent to a CMM2's A:/ by ZMODEM, run once with each ARGS, and
# deleted. From the repository's folder, with PYTHONIOENCODING=utf-8. Ask Peter first: it types at the board's prompt
import os, sys, time, serial
sys.path.insert(0, os.path.join('tools'))
import zmodem_pc
port, baud = sys.argv[1], int(sys.argv[2])
s = serial.Serial(port, baud, timeout=0.05)
def talk(line, quiet, most):
    s.reset_input_buffer(); s.write(line.encode() + b'\r')
    out, end, last = b'', time.time() + most, time.time()
    while time.time() < end:
        n = s.in_waiting
        if n: out += s.read(n); last = time.time()
        elif time.time() - last > quiet and out.rstrip().endswith(b'>'): break
        else: time.sleep(0.02)
    return out.decode('latin-1')
for f in sys.argv[3:]:
    f, _, args = f.partition(',')
    print(talk('ZMODEM RECEIVE "A:/%s"' % os.path.basename(f), 99, 1.5))
    try: zmodem_pc.send(s, baud, [f], 32768)
    except BaseException: s.write(b'\x18' * 10); raise
    time.sleep(1)
    for a in args.split('/') if args else ['']:
        print(talk('RUN "A:/%s"%s' % (os.path.basename(f), ', ' + a if a else ''), 12, 150))
    print(talk('KILL "A:/%s"' % os.path.basename(f), 0.5, 5))
s.close()
