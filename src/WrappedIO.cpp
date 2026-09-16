#include "WrappedIO.h"
#include "DmxIO.h"
#include <cstdint>
#include <hardware/dma.h>
#include <pico/platform/common.h>
#include <pico/time.h>

using ErrorCode = WrappedIO::ErrorCode;
using IOMode = WrappedIO::IOMode;

#define NUM_DMA_CHANS 12
volatile WrappedIO* active_wrapped_ios[NUM_DMA_CHANS] = {nullptr};

ErrorCode WrappedIO::begin(uint out_pin, uint in_pin, uint sw_pin, uint out_prgm_offset, uint in_prgm_offset, PIO pio) {
    DmxIO::return_code res = _io.begin(out_pin, in_pin, sw_pin, out_prgm_offset, in_prgm_offset);

    if (res != DmxIO::SUCCESS) {
        return UNKNOWN_ERROR;
    }
    
    return SUCCESS;
}

void _callback(DmxIO* raw_io) {
    WrappedIO* wrapped = (WrappedIO*)active_wrapped_ios[raw_io->_dma];
    if (wrapped->get_io_mode() != WrappedIO::AUTO_INPUT) return;

    raw_io->read_async((uint8_t*)wrapped->get_input_universe());
}

ErrorCode WrappedIO::change_mode(IOMode new_mode) {
    if (new_mode == _current_mode) {
        return SUCCESS;
    }

    _current_mode = new_mode;

    switch (_current_mode) {
    case IDLE:
        _io.set_status(dmx_io_status::IDLE);
        break;
    case OUTPUT:
        _io.set_status(dmx_io_status::OUTPUT);
        break;
    case AUTO_INPUT:
        _io.set_status(dmx_io_status::INPUT);
        _io.read_async(_input_universe);
        break;
    case MANUAL_INPUT:
        _io.set_status(dmx_io_status::INPUT);
        break;
    default:
        return INVALID_MODE_ID;
    }
    return SUCCESS;
}
ErrorCode WrappedIO::send(universe_buf* buf) {
    if (_current_mode != OUTPUT) {
        return INVALID_UNIVERSE_MODE;
    }

    if (_io.busy()) {
        return OUTPUT_BUSY;
    }

    _io.write((uint8_t*)buf, DMX_UNIVERSE_SIZE+1);
    return SUCCESS;
}

ErrorCode WrappedIO::blocking_read(universe_buf* buf) {
    if (_current_mode != MANUAL_INPUT) {
        return INVALID_UNIVERSE_MODE;
    }

    // due to timeout functionality, we cannot use the normal implementation

    _io.read_async((uint8_t*) buf);
    unsigned long start_ms = to_ms_since_boot(get_absolute_time());

    unsigned long start_packet_time = _io._last_packet_timestamp;
    while (_io._last_packet_timestamp == start_packet_time) {
        tight_loop_contents();
        if (to_ms_since_boot(get_absolute_time()) - start_ms > 500) {
            //dma_channel_abort(_io._dma); // this could be bricking something maybe?
            return READ_TIMEOUT_REACHED; // timout after 500ms
        }
    }
    
    return SUCCESS;
}

ErrorCode WrappedIO::blocking_wait_for_output() {
    if (_current_mode != OUTPUT) {
        return INVALID_UNIVERSE_MODE;
    }

    unsigned long start = to_ms_since_boot(get_absolute_time());

    while (_io.busy()) {
        tight_loop_contents();
        if (to_ms_since_boot(get_absolute_time()) - start > 500) {
            return READ_TIMEOUT_REACHED;
        }
    }

    return SUCCESS;
}
