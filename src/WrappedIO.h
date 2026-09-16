#ifndef WRAPPED_IO_H
#define WRAPPED_IO_H

#include "DmxIO.h"
#include <cstdint>

using universe_buf = uint8_t[DMX_UNIVERSE_SIZE+1];

class WrappedIO {
    public:

    enum ErrorCode {
        SUCCESS = 0x00,
        INVALID_MODE_ID = 0x02,
        INVALID_UNIVERSE_MODE = 0x03,
        READ_TIMEOUT_REACHED = 0x04,
        OUTPUT_BUSY = 0x05,
        UNKNOWN_ERROR = 0xff,
    };

    enum IOMode {
        IDLE = 0x00,
        OUTPUT = 0x01,
        AUTO_INPUT = 0x02,
        MANUAL_INPUT = 0x03,
    };

    private:

    DmxIO _io;
    IOMode _current_mode;
    universe_buf _input_universe;

    public:

    ErrorCode begin(uint out_pin, uint in_pin, uint sw_pin, uint out_prgm_offset, uint in_prgm_offset, PIO pio = pio0);

    IOMode get_io_mode() {
        return _current_mode;
    }

    universe_buf* get_input_universe() {
        return &_input_universe;
    }

    ErrorCode change_mode(IOMode new_mode);

    ErrorCode send(universe_buf* buf);
    ErrorCode blocking_read(universe_buf* buf);

    ErrorCode blocking_wait_for_output();
};

void _callback(DmxIO* raw_io);

#endif