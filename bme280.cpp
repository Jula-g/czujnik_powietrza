#include "bme280.h"

#include "pico/stdlib.h"

#include <cmath>
#include <initializer_list>

namespace {

uint16_t u16le(const uint8_t *b) {
    return static_cast<uint16_t>(b[0] | (static_cast<uint16_t>(b[1]) << 8));
}

int16_t s16le(const uint8_t *b) {
    return static_cast<int16_t>(u16le(b));
}

int16_t signed12(uint16_t value) {
    return static_cast<int16_t>((value & 0x800) ? static_cast<int>(value) - 4096 : value);
}

}

Bme280::Bme280(i2c_inst_t *i2c, unsigned sda_pin, unsigned scl_pin,
               unsigned baud, double altitude_m)
    : i2c_(i2c), sda_pin_(sda_pin), scl_pin_(scl_pin),
      baud_(baud), altitude_m_(altitude_m) {}

void Bme280::init() {
    i2c_init(i2c_, baud_);
    gpio_set_function(sda_pin_, GPIO_FUNC_I2C);
    gpio_set_function(scl_pin_, GPIO_FUNC_I2C);
    gpio_pull_up(sda_pin_);
    gpio_pull_up(scl_pin_);
}

bool Bme280::connect() {
    for (uint8_t candidate : {static_cast<uint8_t>(0x76), static_cast<uint8_t>(0x77)}) {
        uint8_t chip_id = 0;
        if (!read_registers(candidate, 0xD0, &chip_id, 1) || chip_id != 0x60)
            continue;
        if (!write_register(candidate, 0xE0, 0xB6))
            continue;
        sleep_ms(20);

        Calibration cal{};
        if (!read_calibration(candidate, cal))
            continue;
        if (!write_register(candidate, 0xF2, 0x01) ||
            !write_register(candidate, 0xF5, 0x00) ||
            !write_register(candidate, 0xF4, 0x27))
            continue;

        address_ = candidate;
        cal_ = cal;
        return true;
    }
    return false;
}

bool Bme280::measure() {
    if (!address_) {
        has_reading_ = false;
        return false;
    }

    uint8_t data[8] = {};
    if (!read_registers(address_, 0xF7, data, sizeof(data))) {
        has_reading_ = false;
        return false;
    }

    const int adc_p = (static_cast<int>(data[0]) << 12) |
                      (static_cast<int>(data[1]) << 4) | (data[2] >> 4);
    const int adc_t = (static_cast<int>(data[3]) << 12) |
                      (static_cast<int>(data[4]) << 4) | (data[5] >> 4);
    const int adc_h = (static_cast<int>(data[6]) << 8) | data[7];

    Bme280Reading out{};
    if (!compensate(adc_p, adc_t, adc_h, out)) {
        has_reading_ = false;
        return false;
    }

    reading_ = out;
    has_reading_ = true;
    return true;
}

bool Bme280::read_registers(uint8_t address, uint8_t reg, uint8_t *data, std::size_t length) {
    if (i2c_write_blocking(i2c_, address, &reg, 1, true) != 1)
        return false;
    return i2c_read_blocking(i2c_, address, data, length, false) == static_cast<int>(length);
}

bool Bme280::write_register(uint8_t address, uint8_t reg, uint8_t value) {
    uint8_t data[2] = {reg, value};
    return i2c_write_blocking(i2c_, address, data, 2, false) == 2;
}

bool Bme280::read_calibration(uint8_t address, Calibration &cal) {
    uint8_t a[26] = {}, h[7] = {};
    if (!read_registers(address, 0x88, a, sizeof(a)) ||
        !read_registers(address, 0xE1, h, sizeof(h)))
        return false;

    cal.t1 = u16le(a + 0);
    cal.t2 = s16le(a + 2);
    cal.t3 = s16le(a + 4);
    cal.p1 = u16le(a + 6);
    cal.p2 = s16le(a + 8);
    cal.p3 = s16le(a + 10);
    cal.p4 = s16le(a + 12);
    cal.p5 = s16le(a + 14);
    cal.p6 = s16le(a + 16);
    cal.p7 = s16le(a + 18);
    cal.p8 = s16le(a + 20);
    cal.p9 = s16le(a + 22);
    cal.h1 = a[25];
    cal.h2 = s16le(h);
    cal.h3 = h[2];
    cal.h4 = signed12((static_cast<uint16_t>(h[3]) << 4) | (h[4] & 0x0f));
    cal.h5 = signed12((static_cast<uint16_t>(h[5]) << 4) | (h[4] >> 4));
    cal.h6 = static_cast<int8_t>(h[6]);
    return cal.t1 != 0 && cal.p1 != 0;
}

bool Bme280::compensate(int adc_p, int adc_t, int adc_h, Bme280Reading &out) const {
    if (adc_t == 0x80000 || adc_p == 0x80000)
        return false;

    const double v1 = (adc_t / 16384.0 - cal_.t1 / 1024.0) * cal_.t2;
    const double v2 = std::pow(adc_t / 131072.0 - cal_.t1 / 8192.0, 2) * cal_.t3;
    const double t_fine = v1 + v2;
    out.temperature_c = t_fine / 5120.0;

    double p1 = t_fine / 2.0 - 64000.0;
    double p2 = p1 * p1 * cal_.p6 / 32768.0;
    p2 = p2 + p1 * cal_.p5 * 2.0;
    p2 = p2 / 4.0 + cal_.p4 * 65536.0;
    p1 = (cal_.p3 * p1 * p1 / 524288.0 + cal_.p2 * p1) / 524288.0;
    p1 = (1.0 + p1 / 32768.0) * cal_.p1;
    if (p1 == 0.0)
        return false;
    double p = 1048576.0 - adc_p;
    p = (p - p2 / 4096.0) * 6250.0 / p1;
    p1 = cal_.p9 * p * p / 2147483648.0;
    p2 = p * cal_.p8 / 32768.0;
    p = p + (p1 + p2 + cal_.p7) / 16.0;
    const double temp_k = out.temperature_c + 273.15;
    const double sea_level_base = 1.0 + 0.0065 * altitude_m_ / temp_k;
    if (temp_k <= 0.0 || sea_level_base <= 0.0)
        return false;
    // Reduce station pressure to sea level (hypsometric formula).
    // shortcut: uses local sensor temp (indoor temp adds ~1 hPa winter bias); pass outdoor temp if needed
    out.pressure_hpa = (p / 100.0) * std::pow(sea_level_base, 5.25588);

    double h = t_fine - 76800.0;
    h = (adc_h - (cal_.h4 * 64.0 + cal_.h5 / 16384.0 * h)) *
        (cal_.h2 / 65536.0 * (1.0 + cal_.h6 / 67108864.0 * h *
                              (1.0 + cal_.h3 / 67108864.0 * h)));
    h *= (1.0 - cal_.h1 * h / 524288.0);
    out.humidity_pct = h < 0.0 ? 0.0 : (h > 100.0 ? 100.0 : h);
    return out.pressure_hpa > 0.0 && std::isfinite(out.pressure_hpa);
}
