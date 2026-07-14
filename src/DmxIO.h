#ifndef DMX_IO_H
#define DMX_IO_H

#include <cstddef>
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
    uint _out_pin;
    uint _in_pin;
    uint _sw_pin;

    dmx_io_status _status = IDLE;

    void setup_output();
    void setup_input();

public:

    // props for dma interupt to access
    volatile uint _in_prgm_offset;
    volatile uint8_t *_buf;
    volatile uint _sm;
    volatile PIO _pio;
    volatile uint _dma;
    volatile unsigned long _last_packet_timestamp=0;
    void (*_cb)(DmxIO*);

    enum return_code {
        SUCCESS = 0,
        ERR_NO_SM_AVAILABLE = -1,
        ERR_NO_DMA_AVAILABLE = -2
    };

    return_code begin(uint out_pin, uint in_pin, uint sw_pin, uint out_prgm_offset, uint in_prgm_offset, PIO pio = pio0);

    dmx_io_status current_status() { return _status; }
    void set_status(dmx_io_status new_status);

    void write(uint8_t *universe, uint length);

    bool busy();

    void read(volatile uint8_t *buffer);

    void read_async(volatile uint8_t *buffer, void (*inputUpdatedCallback)(DmxIO*) = nullptr);

    void end();
};

#endif
