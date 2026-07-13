#include "DmxIO.h"

#include "DmxOutput.pio.h"
#include "DmxInput.pio.h"
#include "hardware/pio.h"
#include "hardware/dma.h"
#include <cstdint>
#include <hardware/clocks.h>
#include <hardware/pio_instructions.h>
#include <hardware/structs/clocks.h>
#include <pico/types.h>

DmxIO::return_code DmxIO::begin(uint out_pin, uint in_pin, uint out_prgm_offset, uint in_prgm_offset, PIO pio) {
    int sm = pio_claim_unused_sm(pio, false);
    if (sm == -1) {
        return ERR_NO_SM_AVAILABLE;
    }

    int dma = dma_claim_unused_channel(false);
    if (dma == -1) {
        return ERR_NO_DMA_AVAILABLE;
    }

    _out_pin = out_pin;
    _in_pin = in_pin;
    _out_prgm_offset = out_prgm_offset;
    _in_prgm_offset  = in_prgm_offset;
    _pio = pio;
    _sm = sm;
    _dma = dma;

    return SUCCESS;
}

void DmxIO::set_status(dmx_io_status new_status) {
    if (new_status == _status) {
        return;
    }

    switch (new_status) {
        case IDLE:
            pio_sm_set_enabled(_pio, _sm, false);
            break;
        case OUTPUT:
            setup_output();
            break;
        case INPUT:
            setup_input();
            break;
    }

    _status = new_status;
}

void DmxIO::setup_output() {

    // setup pio

    pio_sm_set_pins_with_mask(_pio, _sm, 1u << _out_pin, 1u << _out_pin);
    pio_sm_set_pindirs_with_mask(_pio, _sm, 1u << _out_pin, 1u << _out_pin);
    pio_gpio_init(_pio, _out_pin);

    pio_sm_config sm_conf = DmxOutput_program_get_default_config(_out_prgm_offset);

    sm_config_set_out_pins(&sm_conf, _out_pin, 1);
    sm_config_set_sideset_pins(&sm_conf, _out_pin);

    uint clk_div = clock_get_hz(clk_sys) / DMX_SM_FREQ;
    sm_config_set_clkdiv(&sm_conf, clk_div);

    pio_sm_init(_pio, _sm, _out_prgm_offset, &sm_conf);
    pio_sm_set_enabled(_pio, _sm, true);

    // setup dma channel

    dma_channel_config dma_conf = dma_channel_get_default_config(_dma);

    channel_config_set_transfer_data_size(&dma_conf, DMA_SIZE_8);

    channel_config_set_dreq(&dma_conf, pio_get_dreq(_pio, _sm, true));

    dma_channel_set_write_addr(_dma, &_pio->txf[_sm], false);

    dma_channel_set_config(_dma, &dma_conf, false);
}

void DmxIO::write(uint8_t *universe, uint length) {
    if (_status != OUTPUT) {
        return;
    }

    pio_sm_set_enabled(_pio, _sm, false);

    pio_sm_restart(_pio, _sm);

    pio_sm_exec(_pio, _sm, pio_encode_jmp(_out_prgm_offset));

    pio_sm_set_enabled(_pio, _sm, true);

    dma_channel_transfer_from_buffer_now(_dma, universe, length);
}

bool DmxIO::busy() {
    if (dma_channel_is_busy(_dma))
        return true;

    return !pio_sm_is_tx_fifo_empty(_pio, _sm);
}

void DmxIO::setup_input() {

}

void DmxIO::end() {
    pio_sm_set_enabled(_pio, _sm, false);
    dma_channel_unclaim(_dma);
    pio_sm_unclaim(_pio, _sm);
}