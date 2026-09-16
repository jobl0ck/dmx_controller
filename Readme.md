# dmx controller

Firmware for my custom dmx hardware.

## Building

1. clone the repo recursively for submodules
2. activate the nix shell or get the packages it downloads yourself
3. `mkdir build && cd build`
4. `cmake -B . ../`
5. `make`
6. enjoy!

## Usb Protocol

(TODO: research widely supported dmx interface with simmilar featureset to emulate for stuff like qlc+)

the current protocol expects the usb host to controll dmx timing. sending at 40hz is recommended.

### Packets

#### Set IO Mode

0xff + universe_id + mode_id

ids are:
- 0x00: idle
- 0x01: output
- 0x02: auto input
- 0x03: manual input

#### Send Universe

0x01 + universe_id + universe with start code

#### Read Universe

0x02 + universe_id

when in auto input mode, this immediately responds with the current buffer contents
when in manual input mode, this causes a blocking read and responds with the read buffer. This should be only used minimally for example for RDM stuff. The blocking read has a 500ms timeout.
the returned buffer is always 513 bytes large

#### Wait for not busy

0x03 + universe_id

blocking wait until the universe is not considered to be busy / writing data
this is to be used for rdm transfers only.
it has a timout of 500ms as well.

#### Success Response

0x00 + payload

the payload depends on the sent packet. the payload may be zero bytes long.

#### Error Response

error_code

Error codes:
- 0x01 Invalid Packet id / malformed packet
- 0x02 Invalid Mode
- 0x03 Invalid Universe Mode (reading in non input mode, writing in non output mode)
- 0x04 Read Timeout reached
- 0x05 Output Busy
- 0x06 Invalid Universe Id
- 0xff Unknown Error

## Credit

pio files taken from [jostlowe/Pico-DMX](https://github.com/jostlowe/Pico-DMX)