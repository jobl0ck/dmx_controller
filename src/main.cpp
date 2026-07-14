#include <cstdint>
#include <hardware/gpio.h>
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

uint8_t universe[DMX_UNIVERSE_SIZE+1];

#define LED_PIN 18

int main() {
    stdio_init_all();
    
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    PIO pio = pio0;

    uint out_prgm_offset = pio_add_program(pio, &DmxOutput_program);
    uint in_prgm_offset = pio_add_program(pio, &DmxInput_program);

    DmxIO io;

    DmxIO::return_code result = io.begin(13, 15, 14, out_prgm_offset, in_prgm_offset, pio);

    printf("result: %d", result);
    
    bool status = false;

    while (1){
        puts("enter out");
        io.set_status(OUTPUT);
        puts("entered out");

        for (uint8_t i = 0; i < 0xf; i++) {
            puts("iter start");
            while(io.busy()) {tight_loop_contents();}
            memset(&universe[1], i, DMX_UNIVERSE_SIZE);
            puts("write");
            io.write((uint8_t*)&universe, DMX_UNIVERSE_SIZE+1);

            gpio_put(LED_PIN, status = !status);

            printf("Write %d\n", i);
        }

        puts("idle start");
        io.set_status(IDLE);
        sleep_ms(2000);

        /*

        uint8_t i = 0;

        while (true) {
            while(io.busy()) {tight_loop_contents();}

            memset(&universe[1], i++, DMX_UNIVERSE_SIZE);
            io.write((uint8_t*)&universe, DMX_UNIVERSE_SIZE+1);
            pico_set_led(i&1);
        }
        */

        puts("enter in");

        io.set_status(INPUT);

        puts("entered in");


        //uint8_t universe[DMX_UNIVERSE_SIZE+1] = {0};

        for (uint8_t i = 0; i < 0xf; i++) {
            puts("in iter");
            io.read((uint8_t*)&universe);
            
            printf("Received Universe: ");
            //for (int i = 0; i < sizeof(universe); i++) {
            //    printf("%02x", universe[i]);
            //}
            printf("%02x %02x %02x %02x %02x %ld", universe[0], universe[1], universe[2], universe[511], universe[512], io._last_packet_timestamp);
            printf("\n");

            //pico_set_led();
            gpio_put(LED_PIN, status = !status);
        }

        puts("idle start");
        io.set_status(IDLE);
        sleep_ms(2000);
    }

    return 0;
}