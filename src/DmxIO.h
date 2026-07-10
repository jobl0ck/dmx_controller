#ifndef DMX_IO_H
#define DMX_IO_H

#include <cstdint>
#include <hardware/pio.h>

#define DMX_UNIVERSE_SIZE 512
#define DMX_SM_FREQ 1000000

enum dmx_io_status {
    IDLE = 0,
    INPUT = 1,
    OUTPUT = 2
};

class DmxIO {

    uint _out_prgm_offset;
    uint _in_prgm_offset;
    uint _out_pin;
    uint _in_pin;
    uint _sm;
    PIO _pio;
    uint _dma;

    dmx_io_status _status = IDLE;

    void setup_output();
    void setup_input();

public:

    enum return_code {
        SUCCESS = 0,
        ERR_NO_SM_AVAILABLE = -1,
        ERR_INSUFFICIENT_PRGM_MEM = -2,
        ERR_NO_DMA_AVAILABLE = -3
    };

    return_code begin(uint out_pin, uint in_pin, uint out_prgm_offset, uint in_prgm_offset, PIO pio = pio0);

    dmx_io_status current_status() { return _status; }
    void set_status(dmx_io_status new_status);

    void write(uint8_t *universe, uint length);

    bool busy();

    void end();
};

#endif
