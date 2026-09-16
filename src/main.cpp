#include <cstdint>
#include <hardware/gpio.h>
#include <pico/assert.h>
#include <pico/stdio.h>
#include <pico/time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "DmxIO.h"
#include "WrappedIO.h"
#include "pico/stdlib.h"
#include "hardware/pio.h"

#include "DmxOutput.pio.h"
#include "DmxInput.pio.h"

uint8_t universe[DMX_UNIVERSE_SIZE+1];

#define LED_PIN 18

WrappedIO ios[4];

enum ErrorCode {
    SUCCESS = 0x00,
    INVALID_PACKET_ID = 0x01,
    INVALID_MODE_ID = 0x02,
    INVALID_UNIVERSE_MODE = 0x03,
    READ_TIMEOUT_REACHED = 0x04,
    OUTPUT_BUSY = 0x05,
    INVALID_UNIVERSE_ID = 0x06,
    UNKNOWN_ERROR = 0xff,
};

ErrorCode cmd_loop() {
    uint8_t command = stdio_getchar();
    uint8_t universe_id = stdio_getchar();

    if (universe_id > 1){
        return INVALID_UNIVERSE_ID;
    }

    WrappedIO::ErrorCode res;
    WrappedIO::IOMode mode;
    universe_buf buf = {0};

    switch (command) {
    case 0xff:
        mode = (WrappedIO::IOMode)(stdio_getchar());

        res = ios[universe_id].change_mode(mode);
        if (res != WrappedIO::SUCCESS) {
            return (ErrorCode)res;
        }
        putchar(0);
        break;
    case 0x01:
        fread(&buf, 1, sizeof(buf), stdin);

        res = ios[universe_id].send(&buf);
        if (res != WrappedIO::SUCCESS) {
            return (ErrorCode)res;
        }
        putchar(0);
        break;
    case 0x02:
        if (ios[universe_id].get_io_mode() == WrappedIO::MANUAL_INPUT) {
            res = ios[universe_id].blocking_read(&buf);
            
            if (res != WrappedIO::SUCCESS) {
                return (ErrorCode)res;
            }

            putchar(0);
            fwrite(&buf, 1, sizeof(buf), stdout);
        } else {
            putchar(0);
            fwrite(ios[universe_id].get_input_universe(), 1, sizeof(universe_buf), stdout);
        }
        break;
    case 0x03:
        res = ios[universe_id].blocking_wait_for_output();
            
        if (res != WrappedIO::SUCCESS) {
            return (ErrorCode)res;
        }

        putchar(0);
    }

    return SUCCESS;
}

int main() {
    stdio_init_all();
    
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    PIO pio = pio0;

    uint out_prgm_offset = pio_add_program(pio, &DmxOutput_program);
    uint in_prgm_offset = pio_add_program(pio, &DmxInput_program);

    // initialize ios

    ios[0].begin(13, 15, 14, out_prgm_offset, in_prgm_offset, pio);
    // TODO: other ios

    // now start handling commands
    bool led = true;

    while (1) {
        ErrorCode code = cmd_loop();
        
        if (code != SUCCESS) {
            putchar((uint8_t)code);
        }

        fflush(stdout);

        gpio_put(LED_PIN, led);
        led = !led;
    }

    return 0;
}