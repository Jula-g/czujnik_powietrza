#include "pms5003.h"

#include "pico/stdlib.h"

Pms5003::Pms5003(uart_inst_t *uart, unsigned tx_pin, unsigned rx_pin, unsigned baud)
    : uart_(uart), tx_pin_(tx_pin), rx_pin_(rx_pin), baud_(baud) {}

void Pms5003::init() {
    gpio_set_function(tx_pin_, GPIO_FUNC_UART);
    gpio_set_function(rx_pin_, GPIO_FUNC_UART);
    uart_init(uart_, baud_);
    uart_set_hw_flow(uart_, false, false);
    uart_set_format(uart_, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart_, true);

    send_command(0xE4, 1); // Wake up the fan and laser.
    sleep_ms(100);
    send_command(0xE1, 1); // Active mode: send measurement frames automatically.
    started_us_ = time_us_64();
}

void Pms5003::poll() {
    while (uart_is_readable(uart_)) {
        if (parser_.push(static_cast<uint8_t>(uart_getc(uart_)), reading_)) {
            last_reading_us_ = time_us_64();
            warmed_up_ = (last_reading_us_ - started_us_) >= WARMUP_US;
        }
    }
}

bool Pms5003::has_reading(uint64_t now_us) const {
    return warmed_up_ && (now_us <= last_reading_us_ || (now_us - last_reading_us_) < TIMEOUT_US);
}

void Pms5003::send_command(uint8_t command, uint16_t value) {
    uint8_t data[7] = {0x42, 0x4D, command,
                       static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value), 0, 0};
    uint16_t checksum = 0;
    for (unsigned i = 0; i < 5; ++i)
        checksum += data[i];
    data[5] = static_cast<uint8_t>(checksum >> 8);
    data[6] = static_cast<uint8_t>(checksum);
    uart_write_blocking(uart_, data, sizeof(data));
    uart_tx_wait_blocking(uart_);
}
