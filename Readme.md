# dmx controller

Firmware for my custom dmx hardware.

## Building

1. clone the repo recursively for submodules
2. activate the nix shell or get the packages it downloads yourself
3. `mkdir build && cd build`
4. `cmake -B . ../`
5. `make`
6. enjoy!

## Credit

pio files taken from [jostlowe/Pico-DMX](https://github.com/jostlowe/Pico-DMX)