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

void io_init() {
	Wire.begin();
	Wire.setClock(100000);

	lcd.begin();
	lcd.backlight(true);
	lcd.clear_display();

	pinMode(LED_R_PIN, OUTPUT);
	pinMode(LED_G_PIN, OUTPUT);
	pinMode(LED_B_PIN, OUTPUT);
	io_set_rgb(false, false, false);

	io_led1.begin();
	io_led2.begin();
	io_btn1.begin();
	io_btn2.begin();
	io_clear_country_leds();

	pinMode(BTN1_INT_PIN, INPUT_PULLUP);
	pinMode(BTN2_INT_PIN, INPUT_PULLUP);
	attachInterrupt(digitalPinToInterrupt(BTN1_INT_PIN), btn_interrupt, FALLING);
	attachInterrupt(digitalPinToInterrupt(BTN2_INT_PIN), btn_interrupt, FALLING);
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
	uint8_t mask1 = 0b11111111;
	uint8_t mask2 = 0b11111111;

	if (country < 8) {
		mask1 &= ~(1 << country);
	} else if (country < 16) {
		mask2 &= ~(1 << (country - 8));
	}

	io_led1.port_output(mask1);
	io_led2.port_output(mask2);
}

void io_clear_country_leds() {
	io_led1.port_output(0b11111111);
	io_led2.port_output(0b11111111);
}

void io_set_rgb(bool r, bool g, bool b) {
	digitalWrite(LED_R_PIN, r);
	digitalWrite(LED_G_PIN, g);
	digitalWrite(LED_B_PIN, b);
}

void lcd_clear() {
	lcd.clear_display();
}

void lcd_show_welcome() {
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
	lcd.set_cursor(0, 0);
	lcd.print(!is_timed ? "Normal         " : "Time trials    ");

	char round_buf[6];
	snprintf(round_buf, sizeof(round_buf), "%5u", round);
	lcd.set_cursor(15, 0);
	lcd.print(round_buf);

	lcd.set_cursor(0, 1);
	lcd.print(feedback);

	if (!is_timed) {
		lcd.set_cursor(0, 2);
		lcd.print("                    ");
	}

	lcd.set_cursor(0, is_timed ? 2 : 3);
	lcd.print("Score:         ");

	char score_buf[6];
	snprintf(score_buf, sizeof(score_buf), "%5u", score);
	lcd.set_cursor(15, is_timed ? 2 : 3);
	lcd.print(score_buf);

	if (is_timed) {
		lcd.set_cursor(0, 3);
		lcd.print("Remaining time:");

		char time_buf[6];
		snprintf(time_buf, sizeof(time_buf), "%5u", remaining_time);
		lcd.set_cursor(15, 3);
		lcd.print(time_buf);
	}
}

void lcd_show_game_over(uint16_t final_score) {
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