#include <bsp/board_api.h>
#include <pico/stdio.h>

#include "math.h"
#include "tusb.h"
#include "tusb_config.h"
#include "hardware/watchdog.h"
#include "usb.h"
#include "pico/stdlib.h"

#define DIRECTION_PIN 0
#define SPEED_PIN 1

USBConnection usb_connection = USBConnection(0);
USBConnection debug_connection = USBConnection(1);

void update(uint8_t& read_reset) {
    tud_task();
    watchdog_update();
    usb_connection.read(&read_reset, 1);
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

    gpio_init(DIRECTION_PIN);
    gpio_init(SPEED_PIN);

    gpio_set_dir(DIRECTION_PIN, GPIO_OUT);
    gpio_set_dir(SPEED_PIN, GPIO_OUT);


    uint32_t count = 0; 

    while (1) {
        update(read);
        gpio_put(DIRECTION_PIN, 0);
        gpio_put(SPEED_PIN, 0);

        // if (count < 500) {
        //     gpio_put(DIRECTION_PIN, 0);
        //     gpio_put(SPEED_PIN, 0);
        // } else if (count < 1000) {
        //     gpio_put(DIRECTION_PIN, 0);
        //     gpio_put(SPEED_PIN, 1);
        // } else if (count < 1500) {
        //     gpio_put(DIRECTION_PIN, 1);
        //     gpio_put(SPEED_PIN, 1);
        // } else if (count < 2000) {
        //     gpio_put(DIRECTION_PIN, 1);
        //     gpio_put(SPEED_PIN, 0);
        // } else {
        //     count = 0;
        // }
        count++;
        sleep_ms(1);


    }
}