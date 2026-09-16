import serial
from enum import Enum
import time
import struct

class Error(Enum):
    InvalidPacketID = 0x01
    InvalidMode = 0x02
    InvalidUniverseMode = 0x03
    ReadTimeoutReached = 0x04
    OutputBusy = 0x05
    InvalidUniverseId = 0x06
    UnknownError = 0xff

s = serial.Serial("/dev/ttyACM0")

def send_cmd_payload(payload : bytes):
    s.write(payload)

    resp_code = s.read(1)[0]
    if resp_code == 0x00:
        #print("success")
        return
    else:
        raise ValueError(f"ERROR: {Error(resp_code)}")
        return

send_cmd_payload(b"\xff\x00\x01")

def hsv_to_rgb( h:float, s:float, v:float, a:float ) -> tuple:
    if s:
        if h == 1.0: h = 0.0
        i = int(h*6.0); f = h*6.0 - i
        
        w = v * (1.0 - s)
        q = v * (1.0 - s * f)
        t = v * (1.0 - s * (1.0 - f))
        
        if i==0: return (v, t, w, a)
        if i==1: return (q, v, w, a)
        if i==2: return (w, v, t, a)
        if i==3: return (w, q, v, a)
        if i==4: return (t, w, v, a)
        if i==5: return (v, w, q, a)
    else: return (v, v, v, a)

i = 0

class Universe():
    data = [0]*512

    def set_rgb(self, base, r, g, b):
        self.data[base] = r
        self.data[base+1] = g
        self.data[base+2] = b
    
    def set_rgbd(self, base, r, g, b):
        self.data[base] = 0xff
        self.data[base+1] = r
        self.data[base+2] = g
        self.data[base+3] = b

    def send(self):
        send_cmd_payload(b"\x01\x00\x00" + bytes(self.data))

uni = Universe()


rgb_channels = [x for x in range(0, 6*10, 6)]
rgbd_channels = [x for x in range(99, 99+4*10, 4)]

uni.data[217-1] = 0xff

try:
    while True:
        i = i + 1
        r, g, b, _ = hsv_to_rgb((i/(40*4)) % 1, 1, 1, 1)
        r, g, b = int(r*255), int(g*255), int(b*255)

        #if i & 1:
        #    r = 0xff
        #    g = 0xff
        #    b = 0xff
        #else:
        #    r = 0
        #    g = 0
        #    b = 0
        for c in rgb_channels:
            uni.set_rgb(c, r, g, b)
        for c in rgbd_channels:
            uni.set_rgbd(c, r, g, b)

        uni.send()
        time.sleep(1/40)
except KeyboardInterrupt:
    uni.data = [0]*512
    time.sleep(1/40)
    uni.send()
    s.close()