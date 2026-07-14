#include "DmxIO.h"

#include "DmxOutput.pio.h"
#include "DmxInput.pio.h"
#include "hardware/pio.h"
#include "hardware/dma.h"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <hardware/clocks.h>
#include <hardware/gpio.h>
#include <hardware/irq.h>
#include <hardware/pio_instructions.h>
#include <hardware/regs/intctrl.h>
#include <hardware/structs/clocks.h>
#include <hardware/structs/dma.h>
#include <pico/platform/common.h>
#include <pico/time.h>
#include <pico/types.h>

#define NUM_DMA_CHANS 12
volatile DmxIO* active_ios[NUM_DMA_CHANS] = {nullptr};

DmxIO::return_code DmxIO::begin(uint out_pin, uint in_pin, uint sw_pin, uint out_prgm_offset, uint in_prgm_offset, PIO pio) {
    int sm = pio_claim_unused_sm(pio, false);
    if (sm == -1) {
        return ERR_NO_SM_AVAILABLE;
    }

    int dma = dma_claim_unused_channel(true);
    if (dma == -1) {
        return ERR_NO_DMA_AVAILABLE;
    }

    active_ios[dma] = this;

    gpio_init(sw_pin);
    gpio_set_dir(sw_pin, GPIO_OUT);

    _out_pin = out_pin;
    _in_pin = in_pin;
    _sw_pin = sw_pin;
    _out_prgm_offset = out_prgm_offset;
    _in_prgm_offset  = in_prgm_offset;
    _pio = pio;
    _sm = sm;
    _dma = dma;
    _buf = nullptr;
    _cb = nullptr;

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
    gpio_put(_sw_pin, true);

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

    dma_channel_set_irq0_enabled(_dma, false);
    irq_set_enabled(DMA_IRQ_0, false);
    dma_hw->ints0 = 1u << _dma;
    dma_channel_abort(_dma);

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
    if (_status != OUTPUT) {
        //puts("not out");
        return false;
    }

    if (dma_channel_is_busy(_dma)) {
        //puts("dma busy");
        return true;
    }

    //puts("tx fifo");
    return !pio_sm_is_tx_fifo_empty(_pio, _sm);
}

void DmxIO::setup_input() {
    gpio_put(_sw_pin, false);

    dma_channel_abort(_dma);
    _buf = nullptr;

    pio_sm_set_consecutive_pindirs(_pio, _sm, _in_pin, 1, false);
    pio_gpio_init(_pio, _in_pin);
    gpio_pull_up(_in_pin);

    pio_sm_config sm_conf = DmxInput_program_get_default_config(_in_prgm_offset);
    sm_config_set_in_pins(&sm_conf, _in_pin);
    sm_config_set_jmp_pin(&sm_conf, _in_pin);

    sm_config_set_in_shift(&sm_conf, true, false, 8);
    sm_config_set_fifo_join(&sm_conf, PIO_FIFO_JOIN_RX);

    uint clk_div = clock_get_hz(clk_sys) / DMX_SM_FREQ;
    sm_config_set_clkdiv(&sm_conf, clk_div);

    pio_sm_init(_pio, _sm, _in_prgm_offset, &sm_conf);
}

void DmxIO::read(volatile uint8_t *buffer) {
    if (_status != INPUT) {
        return;
    }

    if (_buf == nullptr) {
        read_async(buffer);
    }

    unsigned long start = _last_packet_timestamp;
    while (_last_packet_timestamp == start) {
        tight_loop_contents();
    }
}

void dmxinput_dma_handler() {
    printf("DMA INTERUPT!!!");
    for (int i = 0; i < NUM_DMA_CHANS; i++) {
        if (active_ios[i] != nullptr && (dma_hw->ints0 & (1u<<i))) {
            dma_hw->ints0 = 1u << i;
            volatile DmxIO* instance = active_ios[i];
            dma_channel_set_write_addr(i, instance->_buf, true);
            pio_sm_exec(instance->_pio, instance->_sm, pio_encode_jmp(instance->_in_prgm_offset));
            pio_sm_clear_fifos(instance->_pio, instance->_sm);

            instance->_last_packet_timestamp = to_ms_since_boot(get_absolute_time());

            // trigger callback if it exists
            if (instance->_cb != nullptr) {
                (*(instance->_cb))((DmxIO*)instance);
            }
        }
    }
}

void DmxIO::read_async(volatile uint8_t *buffer, void (*inputUpdatedCallback)(DmxIO*)) {
    _buf = buffer;
    if (inputUpdatedCallback != nullptr) {
        _cb = inputUpdatedCallback;
    }

    pio_sm_set_enabled(_pio, _sm, false);

    pio_sm_restart(_pio, _sm);

    dma_channel_config cfg = dma_channel_get_default_config(_dma);

    channel_config_set_transfer_data_size(&cfg, DMA_SIZE_8);
    channel_config_set_read_increment(&cfg, false);
    channel_config_set_write_increment(&cfg, true);

    channel_config_set_dreq(&cfg, pio_get_dreq(_pio, _sm, false));

    dma_channel_configure(
        _dma,
        &cfg,
        NULL,
        &_pio->rxf[_sm],
        DMX_UNIVERSE_SIZE+1,
        false
    );

    dma_channel_set_irq0_enabled(_dma, true);
    irq_set_exclusive_handler(DMA_IRQ_0, dmxinput_dma_handler);
    irq_set_enabled(DMA_IRQ_0, true);

    dma_channel_set_write_addr(_dma, buffer, true);
    pio_sm_exec(_pio, _sm, pio_encode_jmp(_in_prgm_offset));
    pio_sm_clear_fifos(_pio, _sm);

    _last_packet_timestamp = to_ms_since_boot(get_absolute_time());

    pio_sm_set_enabled(_pio, _sm, true);
}

void DmxIO::end() {
    pio_sm_set_enabled(_pio, _sm, false);
    dma_channel_unclaim(_dma);
    pio_sm_unclaim(_pio, _sm);

    active_ios[_dma] = nullptr;
    _buf = nullptr;
}