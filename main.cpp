#include "bme280.h"
#include "inky_screen.h"
#include "pms5003.h"

#include "hardware/i2c.h"
#include "hardware/uart.h"
#include "pico/stdlib.h"

#include <cstdint>
#include <cstdio>

// Raspberry Pi Pico 2 W: GP6 = I2C1 SDA, GP7 = I2C1 SCL
constexpr unsigned SDA_PIN = 6;
constexpr unsigned SCL_PIN = 7;
constexpr unsigned I2C_BAUD = 100'000;
constexpr double ALTITUDE_M = 120.0; // Wroclaw, Poland (~120 m n.p.m.)

// PMS5003: sensor RX -> GP0 (UART0 TX), sensor TX -> GP1 (UART0 RX).
constexpr unsigned PMS_TX_PIN = 0;
constexpr unsigned PMS_RX_PIN = 1;
constexpr unsigned PMS_BAUD = 9600;

// Przyciski Inky Pack: A=GP12, B=GP13, C=GP14
constexpr unsigned BTN_A_PIN = 12;
constexpr unsigned BTN_B_PIN = 13;
constexpr unsigned BTN_C_PIN = 14;

constexpr uint64_t BME_RETRY_INTERVAL_US = 5'000'000;
constexpr uint64_t REPORT_INTERVAL_US = 2'000'000;
constexpr uint64_t SCREEN_INTERVAL_US = 60'000'000; // e-paper: 60 s
constexpr uint64_t INITIAL_SCREEN_DELAY_US = 3'000'000;

int main() {
    stdio_init_all();
    sleep_ms(2000);
    printf("START: Pico 2 W + BME280 + PMS5003 + Inky Pack\n");

    InkyScreen screen(BTN_A_PIN, BTN_B_PIN, BTN_C_PIN);
    screen.init();

    Bme280 bme(i2c1, SDA_PIN, SCL_PIN, I2C_BAUD, ALTITUDE_M);
    bme.init();

    Pms5003 pms(uart0, PMS_TX_PIN, PMS_RX_PIN, PMS_BAUD);
    pms.init();
    printf("PMS5003: UART0 GP0/GP1, start stabilizacji 30 s\n");

    const uint64_t started_us = time_us_64();
    uint64_t next_report_us = started_us;
    uint64_t next_bme_retry_us = started_us;
    uint64_t next_screen_us = started_us + INITIAL_SCREEN_DELAY_US;

    while (true) {
        pms.poll();

        uint64_t now = time_us_64();
        const bool redraw_now = screen.poll_buttons(now);

        if (!bme.connected() && now >= next_bme_retry_us) {
            if (bme.connect()) {
                printf("BME280 znaleziony: I2C 0x%02X (GP6/GP7)\n", bme.address());
            } else {
                printf("BME280 nie odpowiada - sprawdz SDA GP6 / SCL GP7\n");
            }
            next_bme_retry_us = time_us_64() + BME_RETRY_INTERVAL_US;
            now = time_us_64();
        }

        if (now >= next_report_us) {
            next_report_us = now + REPORT_INTERVAL_US;
            if (bme.measure()) {
                const auto &r = bme.reading();
                printf("Temp %.2f C | RH %.2f %% | p %.2f hPa\n",
                       r.temperature_c, r.humidity_pct, r.pressure_hpa);
            } else {
                printf("BME280: brak pomiaru\n");
            }
            if (pms.has_reading(now)) {
                const auto &dust = pms.reading();
                printf("PM1.0 %u | PM2.5 %u | PM10 %u ug/m3\n",
                       unsigned(dust.pm1_0), unsigned(dust.pm2_5), unsigned(dust.pm10));
            } else {
                printf("PMS5003: brak aktualnych danych (stabilizacja lub komunikacja)\n");
            }
        }

        if (redraw_now || now >= next_screen_us) {
            printf("Odswiezam ekran Inky (widok %c)...\n", static_cast<char>(screen.view()));
            screen.draw(bme.has_reading(), bme.reading(), pms.has_reading(now), pms.reading());
            next_screen_us = time_us_64() + SCREEN_INTERVAL_US;
        }

        sleep_ms(1);
    }
}
