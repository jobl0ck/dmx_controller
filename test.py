import serial
from enum import Enum
import time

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
    if resp_code == 0xbb:
        print("success")
        return
    elif resp_code == 0xaa:
        print(f"ERROR: {Error(s.read(1)[0])}")
        return
    else:
        print("invalid response code:", resp_code)

send_cmd_payload(b"\xff\x00\x01")

while True:
    send_cmd_payload(b"\x01\x00\x00\xff\x00\xff" + b"\x00"*509)
    time.sleep(1/40)

s.close()