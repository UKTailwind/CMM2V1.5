"""run.py PORT "RUN ..." SECONDS: the command at the prompt, then the console until DONE or an error's prompt"""
import serial, sys, time
s = serial.Serial(); s.port = sys.argv[1]; s.baudrate = 115200; s.timeout = 0.2; s.dtr = False; s.rts = False; s.open()
s.write(b'\r'); time.sleep(0.5); s.reset_input_buffer(); s.write(sys.argv[2].encode() + b'\r'); b = b''; t = time.time(); q = t
while time.time() - t < float(sys.argv[3]):
    d = s.read(4096); b += d
    if d: q = time.time()
    if (b'DONE' in b or b'Error' in b) and time.time() - q > 1 or b.rstrip().endswith(b'>') and time.time() - q > 2 and time.time() - t > 3: break
print('%.0f s' % (time.time() - t)); sys.stdout.reconfigure(encoding='utf-8'); print(b.decode('latin-1').replace('\r', '')[-6000:])
