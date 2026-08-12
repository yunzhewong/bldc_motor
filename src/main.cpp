#include <bsp/board_api.h>
#include <pico/stdio.h>

#include "math.h"
#include "tusb.h"
#include "tusb_config.h"
#include "hardware/watchdog.h"
#include "hardware/pwm.h"
#include "usb.h"
#include "pico/stdlib.h"

#define DIRECTION_PIN 0
#define SPEED_PIN 1

#define PWM_CYCLES 5000 // clock is 125Mhz, 5000cycles = 25Khz

USBConnection usb_connection = USBConnection(0);
USBConnection debug_connection = USBConnection(1);

class Direction {
    private:
      int pin;

    public:
      Direction(int pin): pin(pin) {
        gpio_init(this->pin);
        gpio_set_dir(this->pin, GPIO_OUT);
      }

      void forward() {
        gpio_put(this->pin, 0);
      }

      void reverse() {
        gpio_put(this->pin, 1);
      }
};

class Speed {
    private:
      int pin;
      int slice;
      int cycles;

    public:
      Speed(int pin, int cycles) {
        this->pin = pin;
        this->slice = pwm_gpio_to_slice_num(this->pin);
        this->cycles = cycles;
        gpio_set_function(this->pin, GPIO_FUNC_PWM);
        pwm_set_clkdiv(this->slice, 1.0f);
        pwm_set_wrap(this->slice, cycles - 1);
        pwm_set_gpio_level(this->pin, 0);
        pwm_set_enabled(this->slice, true);
      }

      void set_speed_counts(int count) {
        if (count < 0) count = 0;
        if (count > this->cycles) count = this->cycles;
        pwm_set_gpio_level(this->pin, count);
      }

      void set_speed_percent(double percent) {
        int counts = (int)(percent * this->cycles);
        this->set_speed_counts(counts);
      }
};

class BLDCMotor {
  private:
    Direction direction;
    Speed speed;

  public:
    BLDCMotor(int direction_pin, int speed_pin, int cycles): direction(direction_pin), speed(speed_pin, cycles) {
        this->direction.forward();
        this->speed.set_speed_percent(1);
    }

    void set_velocity_percent(double percent) {
        double magnitude = fabs(percent);
        if (percent > 0) {
            this->direction.forward();
        } else {
            this->direction.reverse();
        }
        this->speed.set_speed_percent(magnitude);
    }
};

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


    uint32_t count = 0; 
    BLDCMotor motor = BLDCMotor(DIRECTION_PIN, SPEED_PIN, PWM_CYCLES);
    while (1) {
        update(read);
        gpio_put(SPEED_PIN, 0);

        double velocity_percent = ((double)count - 2000) / 2000; 
        usb_connection.print("%lf\n", velocity_percent);
        motor.set_velocity_percent(0);
        // motor.set_velocity_percent(velocity_percent);
        
        count++;
        if (count > 4000) {
            count = 0;
        }
        sleep_ms(1);
    }
}