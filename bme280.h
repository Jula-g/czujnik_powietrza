#pragma once

#include "hardware/i2c.h"

#include <cstddef>
#include <cstdint>

struct Bme280Reading {
    double temperature_c = 0.0;
    double humidity_pct = 0.0;
    double pressure_hpa = 0.0;
};

class Bme280 {
public:
    Bme280(i2c_inst_t *i2c, unsigned sda_pin, unsigned scl_pin,
           unsigned baud = 100'000, double altitude_m = 0.0);

    void init();
    bool connect();
    bool measure();

    bool connected() const { return address_ != 0; }
    uint8_t address() const { return address_; }
    bool has_reading() const { return has_reading_; }
    const Bme280Reading &reading() const { return reading_; }

private:
    struct Calibration {
        uint16_t t1, p1;
        int16_t t2, t3;
        int16_t p2, p3, p4, p5, p6, p7, p8, p9;
        uint8_t h1, h3;
        int16_t h2, h4, h5;
        int8_t h6;
    };

    bool read_registers(uint8_t address, uint8_t reg, uint8_t *data, std::size_t length);
    bool write_register(uint8_t address, uint8_t reg, uint8_t value);
    bool read_calibration(uint8_t address, Calibration &cal);
    bool compensate(int adc_p, int adc_t, int adc_h, Bme280Reading &out) const;

    i2c_inst_t *i2c_;
    unsigned sda_pin_;
    unsigned scl_pin_;
    unsigned baud_;
    double altitude_m_;
    uint8_t address_ = 0;
    Calibration cal_{};
    Bme280Reading reading_{};
    bool has_reading_ = false;
};
