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
print("modesetting")
send_cmd_payload(b"\xff\x00\x03")
print("reading")

while True:
    send_cmd_payload(b"\x02\x00")

    print(s.read(513))