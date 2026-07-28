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
        printf("\xbb");
        break;
    case 0x01:
        fread(&buf, 1, sizeof(buf), stdin);

        res = ios[universe_id].send(&buf);
        if (res != WrappedIO::SUCCESS) {
            return (ErrorCode)res;
        }
        printf("\xbb");
        break;
    case 0x02:
        res = ios[universe_id].blocking_read(&buf);
        
        if (res != WrappedIO::SUCCESS) {
            return (ErrorCode)res;
        }

        printf("\xbb");
        fwrite(&buf, 1, sizeof(buf), stdout);
        break;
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

    DmxIO io;

    DmxIO::return_code result = io.begin(13, 15, 14, out_prgm_offset, in_prgm_offset, pio);

    // initialize ios

    ios[0].begin(13, 15, 14, out_prgm_offset, in_prgm_offset);
    // TODO: other ios

    // now start handling commands
    while (1) {
        switch(ErrorCode code = cmd_loop()) {
        case SUCCESS:
            continue;
        default:
            putchar(0xaa);
            putchar((uint8_t)code);
        }
        fflush(stdout);
    }

    return 0;
}