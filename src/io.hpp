#pragma once
#include <Arduino.h>

bool io_init();
void io_recover_on_disconnect();
void io_reset_buttons();

// Returns 0..15 on a newly debounced press, or -1 if no new press occurred
int8_t io_poll_button_press();

void io_show_country_led(uint8_t country);
void io_clear_country_leds();
void io_set_rgb(bool r, bool g, bool b);

// LCD Screens
void lcd_clear();
void lcd_show_welcome();
void lcd_draw_countdown(uint8_t seconds_left);
void lcd_draw_game_state(bool is_timed, uint16_t round, uint16_t score, uint16_t remaining_time, const char* feedback);
void lcd_show_game_over(uint16_t final_score);