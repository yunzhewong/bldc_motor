#include <bsp/board_api.h>
#include <pico/stdio.h>

#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/watchdog.h"
#include "math.h"
#include "pico/bootrom.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include "tusb.h"
#include "tusb_config.h"
#include "usb.h"

#define MESSAGE_SIZE 5
#define NUMBER_OF_MESSAGES 800
#define SEND_BUFFER_SIZE (MESSAGE_SIZE * NUMBER_OF_MESSAGES)

#define READINGS_IN_BUFFER (SEND_BUFFER_SIZE / 2)

USBConnection usb_connection = USBConnection(0);
USBConnection debug_connection = USBConnection(1);

int chan1;
int chan2;

uint8_t buf1[SEND_BUFFER_SIZE];
uint8_t buf2[SEND_BUFFER_SIZE];

volatile uint8_t* completed_buffer;

void update(uint8_t& read_reset) {
    tud_task();
    watchdog_update();
    usb_connection.read(&read_reset, 1);
}

void dma_irq_handler() {
    if (dma_channel_get_irq0_status(chan1)) {
        dma_channel_acknowledge_irq0(chan1);
        dma_channel_set_write_addr(chan1, buf1, false);
        completed_buffer = buf1;
    } else if (dma_channel_get_irq0_status(chan2)) {
        dma_channel_acknowledge_irq0(chan2);
        dma_channel_set_write_addr(chan2, buf2, false);
        completed_buffer = buf2;
    }
}

void start_adc_dma() {
    dma_channel_set_write_addr(chan1, buf1, false);
    dma_channel_set_write_addr(chan2, buf2, false);
    adc_run(true);
    dma_channel_start(chan1);
}

void stop_adc_dma() {
    adc_run(false);
    adc_fifo_drain();
    dma_channel_abort(chan1);
    dma_channel_abort(chan2);
}

void blocking_send(uint8_t* ptr, uint32_t length) {
    uint32_t written = 0;
    while (written < length) {
        uint32_t avail = usb_connection.writeable_bytes();
        if (avail == 0) {
            tud_task();  // service USB, free up TX buffer
            continue;
        }
        uint32_t chunk = MIN(avail, length - written);
        written += usb_connection.write(ptr + written, chunk);
    }
    usb_connection.flush();
}

uint8_t crc8(const uint8_t* data, size_t len) {
    uint8_t crc = 0xFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;  // CRC-8/SMBUS polynomial
            else
                crc <<= 1;
        }
    }
    return crc;
}

int main() {
    stdio_init_all();
    tud_init(BOARD_TUD_RHPORT);
    watchdog_enable(2000, true);

    uint32_t data;
    uint8_t read;

    while (to_ms_since_boot(get_absolute_time()) < 1000) {
        update(read);
    }

    adc_init();
    adc_gpio_init(26);
    adc_gpio_init(27);
    adc_set_round_robin(0b0011);
    adc_select_input(0);
    adc_set_clkdiv((96 * 2) - 1);

    adc_fifo_setup(true,   // enable FIFO
                   true,   // enable DMA request
                   1,      // threshold — DREQ fired when ≥1 sample available
                   false,  // no error bit
                   false   // full 12-bit (true = shift to 8-bit)
    );

    chan1 = dma_claim_unused_channel(true);
    chan2 = dma_claim_unused_channel(true);

    dma_channel_config_t c1 = dma_channel_get_default_config(chan1);
    channel_config_set_transfer_data_size(&c1, DMA_SIZE_16);
    channel_config_set_read_increment(&c1, false);
    channel_config_set_write_increment(&c1, true);
    channel_config_set_dreq(&c1, DREQ_ADC);
    channel_config_set_chain_to(&c1, chan2);
    dma_channel_configure(chan1, &c1, buf1, &adc_hw->fifo, READINGS_IN_BUFFER, false);
    dma_channel_set_irq0_enabled(chan1, true);

    dma_channel_config_t c2 = dma_channel_get_default_config(chan2);
    channel_config_set_transfer_data_size(&c2, DMA_SIZE_16);
    channel_config_set_read_increment(&c2, false);
    channel_config_set_write_increment(&c2, true);
    channel_config_set_dreq(&c2, DREQ_ADC);
    channel_config_set_chain_to(&c2, chan1);
    dma_channel_configure(chan2, &c2, buf2, &adc_hw->fifo, READINGS_IN_BUFFER, false);
    dma_channel_set_irq0_enabled(chan2, true);

    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq_handler);
    irq_set_enabled(DMA_IRQ_0, true);

    start_adc_dma();

    bool connected;
    uint8_t delimiter = 0xFF;
    uint8_t counter = 0;

    while (1) {
        update(read);
        if (read == 'q') {
            stop_adc_dma();
        }
        if (read == 'e') {
            start_adc_dma();
        }
        if (usb_connection.is_connected() && !connected) {
            usb_connection.clear();
            connected = true;
        } else if (connected && !usb_connection.is_connected()) {
            connected = false;
        }

        if (connected) {
            if (completed_buffer != NULL) {
                blocking_send(&delimiter, 1);
                blocking_send(&counter, 1);
                blocking_send((uint8_t*)completed_buffer, SEND_BUFFER_SIZE);
                uint8_t crc = crc8((uint8_t*)completed_buffer, SEND_BUFFER_SIZE);
                blocking_send(&crc, 1);
                completed_buffer = NULL;
                counter += 1;
            }
        }
    }
}