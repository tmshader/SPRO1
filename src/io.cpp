#include "io.hpp"
#include "config.hpp"
#include <Wire.h>
#include <jm_PCF8574.h>
#include <jm_LCM2004A_I2C.h>

static jm_LCM2004A_I2C lcd;
static jm_PCF8574 io_btn1(BTN1_ADDRESS);
static jm_PCF8574 io_btn2(BTN2_ADDRESS);
static jm_PCF8574 io_led1(LED1_ADDRESS);
static jm_PCF8574 io_led2(LED2_ADDRESS);

static uint8_t current_led1_mask = 0xFF;
static uint8_t current_led2_mask = 0xFF;

static bool is_lcd_cache_valid = false;
static bool lcd_cached_is_timed = false;
static uint16_t lcd_cached_round = 0;
static uint16_t lcd_cached_score = 0;
static uint16_t lcd_cached_remaining_time = 0;
static char lcd_cached_feedback[21] = "";

static volatile bool button_state_changed = false;
static uint16_t prev_btn_mask = 0;
static uint32_t last_btn_poll_ms = 0;

static void btn_interrupt() {
	button_state_changed = true;
}

static int16_t read_raw_button_mask() {
	uint8_t btn1_state = ~io_btn1.port_input();
	uint8_t btn2_state = ~io_btn2.port_input();

	return (uint16_t)btn1_state | ((uint16_t)btn2_state << 8);
}

bool io_init() {
	Wire.begin();
	Wire.setClock(I2C_CLOCK_HZ);
	Wire.setWireTimeout(25000, true);

	bool ok = true;

	ok &= lcd.begin();
	lcd.backlight(true);
	lcd.clear_display();
	is_lcd_cache_valid = false;

	pinMode(LED_R_PIN, OUTPUT);
	pinMode(LED_G_PIN, OUTPUT);
	pinMode(LED_B_PIN, OUTPUT);
	io_set_rgb(false, false, false);

	ok &= io_led1.begin();
	ok &= io_led2.begin();
	ok &= io_btn1.begin();
	ok &= io_btn2.begin();
	io_clear_country_leds();

	pinMode(BTN1_INT_PIN, INPUT_PULLUP);
	pinMode(BTN2_INT_PIN, INPUT_PULLUP);
	attachInterrupt(digitalPinToInterrupt(BTN1_INT_PIN), btn_interrupt, FALLING);
	attachInterrupt(digitalPinToInterrupt(BTN2_INT_PIN), btn_interrupt, FALLING);

	return ok;
}

void io_recover_on_disconnect() {
	static uint32_t last_recover_ms = 0;
	uint32_t now = millis();
	if (now - last_recover_ms < 500) return;
	last_recover_ms = now;

	if (!io_btn1.connected()) {
		io_btn1.begin();
		button_state_changed = true;
	}

	if (!io_btn2.connected()) {
		io_btn2.begin();
		button_state_changed = true;
	}

	if (!io_led1.connected()) {
		io_led1.begin(0xFF, current_led1_mask);
	}

	if (!io_led2.connected()) {
		io_led2.begin(0xFF, current_led2_mask);
	}
}

void io_reset_buttons() {
	prev_btn_mask = read_raw_button_mask();
	button_state_changed = false;
	last_btn_poll_ms = millis();
}

int8_t io_poll_button_press() {
	if (!button_state_changed) return -1;

	uint32_t now = millis();
	if (now - last_btn_poll_ms < BUTTON_DEBOUNCE_MS) return -1;

	button_state_changed = false;
	last_btn_poll_ms = now;

	uint16_t current_mask = read_raw_button_mask();
	uint16_t newly_pressed = current_mask & ~prev_btn_mask;
	prev_btn_mask = current_mask;

	for (uint8_t i = 0; i < 16; i++) {
		if (newly_pressed & (1u << i)) {
			return (int8_t)i;
		}
	}

	return -1;
}

void io_show_country_led(uint8_t country) {
	current_led1_mask = 0b11111111;
	current_led2_mask = 0b11111111;

	if (country < 8) {
		current_led1_mask &= ~(1 << country);
	} else if (country < 16) {
		current_led2_mask &= ~(1 << (country - 8));
	}

	io_led1.port_output(current_led1_mask);
	io_led2.port_output(current_led2_mask);
}

void io_clear_country_leds() {
	current_led1_mask = 0b11111111;
	current_led2_mask = 0b11111111;
	io_led1.port_output(current_led1_mask);
	io_led2.port_output(current_led2_mask);
}

void io_set_rgb(bool r, bool g, bool b) {
	digitalWrite(LED_R_PIN, r);
	digitalWrite(LED_G_PIN, g);
	digitalWrite(LED_B_PIN, b);
}

void lcd_clear() {
	lcd.clear_display();
	is_lcd_cache_valid = false;
}

void lcd_show_welcome() {
	is_lcd_cache_valid = false;

	lcd.set_cursor(5, 1);
	lcd.print("Welcome to");
	lcd.set_cursor(2, 2);
	lcd.print("Country Matcher!");
}

void lcd_draw_countdown(uint8_t seconds_left) {
	lcd.set_cursor(0, 1);
	lcd.print(" Switching gamemode ");

	char buf[21];
	snprintf(buf, sizeof(buf), "        in %-9u", seconds_left);
	lcd.set_cursor(0, 2);
	lcd.print(buf);
}

void lcd_draw_game_state(bool is_timed, uint16_t round, uint16_t score, uint16_t remaining_time, const char* feedback) {
	char buf[6];

	if (!is_lcd_cache_valid || lcd_cached_is_timed != is_timed) {
		lcd.set_cursor(0, 0);
		lcd.print(!is_timed ? "Normal         " : "Time trials    ");

		if (!is_timed) {
			lcd.set_cursor(0, 2);
			lcd.print("                    ");
		} else {
			lcd.set_cursor(0, 3);
			lcd.print("Remaining time:");
		}

		lcd.set_cursor(0, is_timed ? 2 : 3);
		lcd.print("Score:         ");
	}

	if (!is_lcd_cache_valid || lcd_cached_is_timed != is_timed || lcd_cached_round != round) {
		snprintf(buf, sizeof(buf), "%5u", round);
		lcd.set_cursor(15, 0);
		lcd.print(buf);
	}

	if (!is_lcd_cache_valid || strncmp(lcd_cached_feedback, feedback, 20) != 0) {
		lcd.set_cursor(0, 1);
		lcd.print(feedback);
		strncpy(lcd_cached_feedback, feedback, 20);
		lcd_cached_feedback[20] = '\0';
	}

	if (!is_lcd_cache_valid || lcd_cached_is_timed != is_timed || lcd_cached_score != score) {
		snprintf(buf, sizeof(buf), "%5u", score);
		lcd.set_cursor(15, is_timed ? 2 : 3);
		lcd.print(buf);
	}

	if (is_timed && (!is_lcd_cache_valid || lcd_cached_is_timed != is_timed || lcd_cached_remaining_time != remaining_time)) {
		snprintf(buf, sizeof(buf), "%5u", remaining_time);
		lcd.set_cursor(15, 3);
		lcd.print(buf);
	}

	is_lcd_cache_valid = true;
	lcd_cached_is_timed = is_timed;
	lcd_cached_round = round;
	lcd_cached_score = score;
	lcd_cached_remaining_time = remaining_time;
}

void lcd_show_game_over(uint16_t final_score) {
	is_lcd_cache_valid = false;

	lcd.clear_display();
	lcd.set_cursor(5, 0);
	lcd.print("TIME'S UP!");

	char score_buf[21];
	snprintf(score_buf, sizeof(score_buf), "Final Score: %u", final_score);
	lcd.set_cursor((20 - strlen(score_buf)) / 2, 2);
	lcd.print(score_buf);

	lcd.set_cursor(2, 3);
	lcd.print("Press any button");
}