#include <pico/assert.h>
#include <pico/stdio.h>
#include <pico/time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "DmxIO.h"
#include "pico/stdlib.h"
#include "hardware/pio.h"

#include "DmxOutput.pio.h"
#include "DmxInput.pio.h"

int main() {
    stdio_init_all();

    PIO pio = pio0;

    uint out_prgm_offset = pio_add_program(pio, &DmxOutput_program);
    uint in_prgm_offset = pio_add_program(pio, &DmxInput_program);

    DmxIO io = DmxIO();

    io.begin(0, 1, out_prgm_offset, in_prgm_offset);

    uint8_t universe[DMX_UNIVERSE_SIZE+1];
    memset(&universe, 0, DMX_UNIVERSE_SIZE+1);

    io.set_status(OUTPUT);

    uint8_t i = 0;

    while (true) {
        while(io.busy()) {tight_loop_contents();}

        //memset(&universe[1], i++, DMX_UNIVERSE_SIZE);
        io.write((uint8_t*)&universe, DMX_UNIVERSE_SIZE+1);
    }

    return 0;
}