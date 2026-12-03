#pragma once

#include "bme280.h"
#include "pms5003.h"
#include "drivers/uc8151/uc8151.hpp"
#include "libraries/pico_graphics/pico_graphics.hpp"

#include <array>
#include <cstdint>

class InkyScreen {
public:
    enum class View : char { Welcome = 'A', AirQuality = 'B', Weather = 'C' };

    static constexpr unsigned WIDTH = 296;
    static constexpr unsigned HEIGHT = 128;
    static constexpr uint64_t DEBOUNCE_US = 200'000;

    InkyScreen(unsigned btn_a_pin, unsigned btn_b_pin, unsigned btn_c_pin);

    void init();
    bool poll_buttons(uint64_t now_us);
    void draw(bool have_bme, const Bme280Reading &bme,
              bool have_dust, const Pms5003Reading &dust);

    View view() const { return view_; }

private:
    struct Button {
        unsigned pin;
        View view;
        const char *log_message;
        bool prev_state = true;
        uint64_t last_press_us = 0;

        void init();
        bool clicked(uint64_t now_us);
    };

    void draw_welcome();
    void draw_air_quality(bool have_dust, const Pms5003Reading &dust);
    void draw_weather(bool have_bme, const Bme280Reading &bme);

    // Pico Inky Pack PIM634: 296 x 128, UC8151, SPI0 on GP17-21/26.
    // Declaration order matters: graphics_ reads inky_.width and inky_.height.
    pimoroni::UC8151 inky_;
    pimoroni::PicoGraphics_Pen1BitY graphics_;
    std::array<Button, 3> buttons_;
    View view_ = View::Welcome;
};
