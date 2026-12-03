#include "inky_screen.h"
#include <cstdio>

void InkyScreen::Button::init() {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_up(pin);
    prev_state = gpio_get(pin);
}

bool InkyScreen::Button::clicked(uint64_t now_us) {
    const bool curr = gpio_get(pin); // aktywny niski stan (pull-up)
    bool triggered = false;
    if (prev_state && !curr && (now_us - last_press_us >= DEBOUNCE_US)) {
        triggered = true;
        last_press_us = now_us;
    }
    prev_state = curr;
    return triggered;
}

InkyScreen::InkyScreen(unsigned btn_a_pin, unsigned btn_b_pin, unsigned btn_c_pin)
    : inky_(WIDTH, HEIGHT, pimoroni::ROTATE_0),
      graphics_(inky_.width, inky_.height, nullptr),
      buttons_{{
          {btn_a_pin, View::Welcome, "Przycisk A -> widok 'A' (powitalny)"},
          {btn_b_pin, View::AirQuality, "Przycisk B -> widok 'B' (jakosc powietrza)"},
          {btn_c_pin, View::Weather, "Przycisk C -> widok 'C' (temp/RH/cisnienie)"},
      }} {}

void InkyScreen::init() {
    for (Button &btn : buttons_)
        btn.init();
}

bool InkyScreen::poll_buttons(uint64_t now_us) {
    bool changed = false;
    for (Button &btn : buttons_) {
        if (btn.clicked(now_us)) {
            view_ = btn.view;
            changed = true;
            printf("%s\n", btn.log_message);
        }
    }
    return changed;
}

void InkyScreen::draw(bool have_bme, const Bme280Reading &bme,
                      bool have_dust, const Pms5003Reading &dust) {
    graphics_.set_pen(0);
    graphics_.clear();
    graphics_.set_pen(15);
    graphics_.set_font("bitmap8");

    switch (view_) {
        case View::Welcome:
            draw_welcome();
            break;
        case View::AirQuality:
            draw_air_quality(have_dust, dust);
            break;
        case View::Weather:
            draw_weather(have_bme, bme);
            break;
    }

    inky_.update(&graphics_);
}

void InkyScreen::draw_welcome() {
    // Srodek dla 296 px:
    // "STACJA POGODOWA" (15 znakow * 8 px = 120 px) -> (296 - 120) / 2 = 88
    // "Dzien dobry!" (12 znakow * 8 px = 96 px) -> (296 - 96) / 2 = 100
    graphics_.text("STACJA POGODOWA", {88, 38}, 220, 2.0f);
    graphics_.text("Dzien dobry!", {100, 64}, 200, 2.0f);

    // Po lewej: proste sloneczko (srodek w x = 36, y = 54)
    const int sx = 36, sy = 54;
    graphics_.line({sx - 7, sy - 7}, {sx + 7, sy - 7});
    graphics_.line({sx + 7, sy - 7}, {sx + 7, sy + 7});
    graphics_.line({sx + 7, sy + 7}, {sx - 7, sy + 7});
    graphics_.line({sx - 7, sy + 7}, {sx - 7, sy - 7});
    // promienie sloneczka
    graphics_.line({sx, sy - 16}, {sx, sy - 10});
    graphics_.line({sx, sy + 10}, {sx, sy + 16});
    graphics_.line({sx - 16, sy}, {sx - 10, sy});
    graphics_.line({sx + 10, sy}, {sx + 16, sy});
    graphics_.line({sx - 12, sy - 12}, {sx - 9, sy - 9});
    graphics_.line({sx + 9, sy - 9}, {sx + 12, sy - 12});
    graphics_.line({sx - 12, sy + 12}, {sx - 9, sy + 9});
    graphics_.line({sx + 9, sy + 9}, {sx + 12, sy + 12});

    // Po prawej: prosty platek sniegu (srodek w x = 260, y = 54)
    const int fx = 260, fy = 54;
    graphics_.line({fx, fy - 15}, {fx, fy + 15});
    graphics_.line({fx - 15, fy}, {fx + 15, fy});
    graphics_.line({fx - 11, fy - 11}, {fx + 11, fy + 11});
    graphics_.line({fx - 11, fy + 11}, {fx + 11, fy - 11});
    // drobne grotki na ramionach platka
    graphics_.line({fx - 3, fy - 12}, {fx, fy - 9});
    graphics_.line({fx + 3, fy - 12}, {fx, fy - 9});
    graphics_.line({fx - 3, fy + 12}, {fx, fy + 9});
    graphics_.line({fx + 3, fy + 12}, {fx, fy + 9});
    graphics_.line({fx - 12, fy - 3}, {fx - 9, fy});
    graphics_.line({fx - 12, fy + 3}, {fx - 9, fy});
    graphics_.line({fx + 12, fy - 3}, {fx + 9, fy});
    graphics_.line({fx + 12, fy + 3}, {fx + 9, fy});
}

void InkyScreen::draw_air_quality(
    bool have_dust,
    const Pms5003Reading &dust
) {
    graphics_.text("JAKOSC POWIETRZA", {12, 5}, 272, 1.0f);
    graphics_.line({8, 24}, {288, 24});

    if (have_dust) {
        char value[32];

        graphics_.text("PM1.0", {14, 33}, 100, 1.0f);
        snprintf(value, sizeof(value), "%u ug/m3",
                 unsigned(dust.pm1_0));
        graphics_.text(value, {154, 31}, 130, 1.2f);

        graphics_.line({12, 53}, {284, 53});

        graphics_.text("PM2.5", {14, 60}, 100, 1.0f);
        snprintf(value, sizeof(value), "%u ug/m3",
                 unsigned(dust.pm2_5));
        graphics_.text(value, {154, 58}, 130, 1.2f);

        graphics_.line({12, 80}, {284, 80});

        graphics_.text("PM10", {14, 87}, 100, 1.0f);
        snprintf(value, sizeof(value), "%u ug/m3",
                 unsigned(dust.pm10));
        graphics_.text(value, {154, 85}, 130, 1.2f);

    } else {
        graphics_.text("BRAK DANYCH Z PMS5003",
                       {14, 52}, 270, 1.0f);
        graphics_.text("Sprawdz polaczenie UART",
                       {14, 74}, 270, 0.8f);

        graphics_.line({8, 108}, {288, 108});
        graphics_.text("STATUS: BRAK ODCZYTU",
                       {12, 112}, 270, 0.8f);
    }
}

void InkyScreen::draw_weather(
    bool have_bme,
    const Bme280Reading &bme
) {
    graphics_.text("PARAMETRY OTOCZENIA", {12, 5}, 272, 1.0f);
    graphics_.line({8, 24}, {288, 24});

    if (have_bme) {
        char value[32];

        graphics_.text("Temperatura", {14, 33}, 130, 1.0f);
        snprintf(value, sizeof(value), "%.1f C",
                 bme.temperature_c);
        graphics_.text(value, {164, 31}, 120, 1.2f);

        graphics_.line({12, 53}, {284, 53});

        graphics_.text("Wilgotnosc", {14, 60}, 130, 1.0f);
        snprintf(value, sizeof(value), "%.1f %%",
                 bme.humidity_pct);
        graphics_.text(value, {164, 58}, 120, 1.2f);

        graphics_.line({12, 80}, {284, 80});

        graphics_.text("Cisnienie", {14, 87}, 130, 1.0f);
        snprintf(value, sizeof(value), "%.0f hPa",
                 bme.pressure_hpa);
        graphics_.text(value, {164, 85}, 120, 1.2f);

    } else {
        graphics_.text("BRAK ODCZYTU Z BME280",
                       {14, 52}, 270, 1.0f);
        graphics_.text("Sprawdz polaczenie I2C",
                       {14, 74}, 270, 0.8f);

        graphics_.line({8, 108}, {288, 108});
        graphics_.text("STATUS: BRAK ODCZYTU",
                       {12, 112}, 270, 0.8f);
    }
}
