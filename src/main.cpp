#include <bsp/board_api.h>
#include <pico/stdio.h>

#include "math.h"
#include "tusb.h"
#include "tusb_config.h"
#include "hardware/watchdog.h"
#include "usb.h"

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

    while (1) {
        update(read);
        usb_connection.print("Hello!\n");
    }
}