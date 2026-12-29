"""Capture MFRC522 responses with and without Wi-Fi, then listen for cards."""
from linkbox import Link,time
link=Link()
port=link.port
def send(line):
 port.write((line+'\n').encode())
def capture(seconds):
 end=time.time()+seconds
 while time.time()<end:
  msg=port.readline().decode('utf8','replace').strip()
  if msg:print(time.strftime('%H:%M:%S'),msg,flush=True)
try:
 send('trace')
 capture(4)
 send('wifi off')
 capture(3)
 send('reset rf')
 capture(4)
 send('wifi on')
 capture(2)
 send('quiet')
 send('list')
 capture(.5)
finally:port.close()
