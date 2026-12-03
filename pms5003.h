#pragma once

#include "hardware/uart.h"

#include <cstddef>
#include <cstdint>

struct Pms5003Reading {
    // Mass concentrations for atmospheric air in ug/m3.
    uint16_t pm1_0 = 0;
    uint16_t pm2_5 = 0;
    uint16_t pm10 = 0;
};

class Pms5003Parser {
public:
    bool push(uint8_t byte, Pms5003Reading &reading) {
        // Keep a sliding window so noise or a lost byte cannot lose framing
        // permanently, even if a new header starts inside a damaged frame.
        if (used_ == sizeof(frame_)) {
            for (std::size_t i = 1; i < sizeof(frame_); ++i)
                frame_[i - 1] = frame_[i];
            --used_;
        }
        frame_[used_++] = byte;

        if (used_ != sizeof(frame_) || frame_[0] != 0x42 || frame_[1] != 0x4D ||
            u16be(frame_ + 2) != 28)
            return false;

        uint16_t checksum = 0;
        for (std::size_t i = 0; i < sizeof(frame_) - 2; ++i)
            checksum += frame_[i];
        if (checksum != u16be(frame_ + 30))
            return false;

        reading = {u16be(frame_ + 10), u16be(frame_ + 12), u16be(frame_ + 14)};
        used_ = 0;
        return true;
    }

private:
    static uint16_t u16be(const uint8_t *bytes) {
        return static_cast<uint16_t>((static_cast<uint16_t>(bytes[0]) << 8) | bytes[1]);
    }

    uint8_t frame_[32]{};
    std::size_t used_ = 0;
};

class Pms5003 {
public:
    static constexpr uint64_t WARMUP_US = 30'000'000;
    static constexpr uint64_t TIMEOUT_US = 10'000'000;

    Pms5003(uart_inst_t *uart, unsigned tx_pin, unsigned rx_pin, unsigned baud = 9600);

    void init();
    void poll();
    bool has_reading(uint64_t now_us) const;
    const Pms5003Reading &reading() const { return reading_; }

private:
    void send_command(uint8_t command, uint16_t value);

    uart_inst_t *uart_;
    unsigned tx_pin_;
    unsigned rx_pin_;
    unsigned baud_;
    Pms5003Parser parser_{};
    Pms5003Reading reading_{};
    uint64_t started_us_ = 0;
    uint64_t last_reading_us_ = 0;
    bool warmed_up_ = false;
};
