#include "main.hpp"

jm_LCM2004A_I2C lcd;

jm_PCF8574 io_btn1(BTN1_ADDRESS);
jm_PCF8574 io_btn2(BTN2_ADDRESS);

jm_PCF8574 io_led1(LED1_ADDRESS);
jm_PCF8574 io_led2(LED2_ADDRESS);

Tone buzzer1;
Tone buzzer2;

volatile bool button_state_changed = false;

bool is_timed_gamemode;
bool last_switch_state;

bool music_enabled = true;
bool music_cooldown_active = false;

bool is_game_over = false;
bool waiting_for_next_round = false;

bool button_released = true;
uint32_t last_button_event_ms = 0;

const char* feedback_text = "                    ";

uint8_t remaining_confirm_seconds = SWITCH_CONFIRM_SECONDS;

TickTwo gameTimer(on_game_tick, 1000);
TickTwo confirmTimer(on_confirm_tick, 1000, 3);

TickTwo feedbackTimer(on_feedback_done, 1000, 1);
TickTwo musicCooldownTimer(on_music_cooldown_done, 1000, 1);

uint8_t intro_state = 0;

uint8_t score = 0;
uint8_t current_round = 1;
uint8_t current_country = -1;
uint16_t remaining_time = TIMED_GAMEMODE_START_SECONDS;

void setup() {
	Serial.begin(9600);

	Wire.begin();
	Wire.setClock(400000);
	
	lcd.begin();
	lcd.backlight(true);
	lcd.clear_display();

	pinMode(LED_R_PIN, OUTPUT);
	pinMode(LED_G_PIN, OUTPUT);
	pinMode(LED_B_PIN, OUTPUT);
	set_rgb(false, false, false);

	pinMode(BUZZER1_PIN, OUTPUT);
	pinMode(BUZZER2_PIN, OUTPUT);

	buzzer1.begin(BUZZER1_PIN);
	buzzer2.begin(BUZZER2_PIN);
	anyrtttl::setToneFunction(&dual_buzzer_play);
	anyrtttl::setNoToneFunction(&dual_buzzer_stop);

	pinMode(SWITCH_PIN, INPUT_PULLUP);
	last_switch_state = digitalRead(SWITCH_PIN);
	is_timed_gamemode = last_switch_state;

	io_led1.begin();
	io_led2.begin();
	io_btn1.begin();
	io_btn2.begin();

	io_led1.port_mode(OUTPUT);
	io_led2.port_mode(OUTPUT);

	io_btn1.port_mode(INPUT_PULLUP);
	io_btn2.port_mode(INPUT_PULLUP);

	pinMode(BTN1_INT_PIN, INPUT_PULLUP);
	pinMode(BTN2_INT_PIN, INPUT_PULLUP);
	attachInterrupt(digitalPinToInterrupt(BTN1_INT_PIN), btn_interrupt, FALLING);
	attachInterrupt(digitalPinToInterrupt(BTN2_INT_PIN), btn_interrupt, FALLING);

	lcd.set_cursor(5, 1);
	lcd.print("Welcome to");
	lcd.set_cursor(2, 2);
	lcd.print("Country Matcher!");

	anyrtttl::blocking::play_P(BUZZER1_PIN, SFX_STARTUP);
	delay(1000);

	init_state();
}

void loop() {
	gameTimer.update();
	confirmTimer.update();

	feedbackTimer.update();
	musicCooldownTimer.update();

	anyrtttl::nonblocking::play();

	bool current_switch_state = digitalRead(SWITCH_PIN);

	if (current_switch_state != last_switch_state) {
		last_switch_state = current_switch_state;

		if (current_switch_state != is_timed_gamemode) {
			remaining_confirm_seconds = SWITCH_CONFIRM_SECONDS;
			confirmTimer.start();
			
			if (is_timed_gamemode && !is_game_over) {
				gameTimer.pause();
			}

			pause_music();
			lcd.clear_display();
			draw_countdown();
		} else {
			if (is_timed_gamemode && !is_game_over) {
				gameTimer.resume();
			}
			
			confirmTimer.stop();
			play_melody(SFX_CANCEL);
			resume_music();
			lcd.clear_display();
			draw_game_state();
		}
	}

	if (music_enabled && !music_cooldown_active && !anyrtttl::nonblocking::isPlaying()) {
		if (is_timed_gamemode && remaining_time <= TIMED_GAMEMODE_LOW_SECONDS && remaining_time > 0) {
			anyrtttl::nonblocking::begin_P(BUZZER1_PIN, SFX_LOWTIME);
		} else {
			anyrtttl::nonblocking::begin_P(BUZZER1_PIN, SFX_MUSIC);
		}
	}

	game_loop();
}

void btn_interrupt() {
	button_state_changed = true;
}

void init_state() {
	lcd.clear_display();

	io_led1.port_output(0b11111111);
	io_led2.port_output(0b11111111);

	feedbackTimer.stop();
	feedback_text = "                    ";

	waiting_for_next_round = false;
	is_game_over = false;
	set_rgb(false, false, false);

	randomSeed(analogRead(A0) ^ micros());

	intro_state = 0;

	score = 0;
	current_round = 1;
	current_country = -1;
	remaining_time = TIMED_GAMEMODE_START_SECONDS;

	io_btn1.port_input();
	io_btn2.port_input();

	button_released = true;
	button_state_changed = false;

	pick_new_country();

	if (is_timed_gamemode) {
		gameTimer.start();
	} else {
		gameTimer.stop();
	}

	draw_game_state();
}

void on_game_tick() {
	if (remaining_time > 0) {
		remaining_time--;
	}

	/*if (remaining_time == (TIMED_GAMEMODE_LOW_SECONDS - 1) && music_enabled && !music_cooldown_active) {
		anyrtttl::nonblocking::stop();
	}*/

	if (remaining_time == 0) {
		game_over();
	} else {
		draw_game_state();
	}
}

void on_confirm_tick() {
	remaining_confirm_seconds--;
	draw_countdown();

	if (remaining_confirm_seconds <= 0) {
		is_timed_gamemode = digitalRead(SWITCH_PIN);
		play_melody(SFX_CONFIRM);
		resume_music();
		init_state();
	}
}

void on_feedback_done() {
	set_rgb(false, false, false);
	feedback_text = "                    ";

	if (!is_timed_gamemode) {
		waiting_for_next_round = false;
		current_round++;
		pick_new_country();
		draw_game_state();
	} else if (!is_game_over) {
		lcd.set_cursor(0, 1);
		lcd.print(feedback_text);
	}
}

void on_music_cooldown_done() {
	music_cooldown_active = false;
}

void draw_countdown() {
	// lcd.clear_display();

	if (remaining_confirm_seconds > 0) {
		play_melody(SFX_BEEP);
	}

	lcd.set_cursor(0, 1);
	lcd.print(" Switching gamemode ");

	char countdown_buf[20 + 1];
  	snprintf(countdown_buf, sizeof(countdown_buf), "        in %-9d", remaining_confirm_seconds);
	lcd.set_cursor(0, 2);
	lcd.print(countdown_buf);
}

void draw_game_state() {
	// lcd.clear_display();

	lcd.set_cursor(0, 0);
	lcd.print(!is_timed_gamemode ? "Normal         " : "Time trials    ");

	char round_buf[5 + 1]; // +1 for null terminator
  	snprintf(round_buf, sizeof(round_buf), "%5d", current_round);
	lcd.set_cursor(20 - 5, 0);
	lcd.print(round_buf);

	lcd.set_cursor(0, 1);
	lcd.print(feedback_text);

	if (!is_timed_gamemode) {
		lcd.set_cursor(0, 2);
		lcd.print("                    ");
	}

	lcd.set_cursor(0, is_timed_gamemode ? 2 : 3);
	lcd.print("Score:         ");

	char score_buf[5 + 1];
  	snprintf(score_buf, sizeof(score_buf), "%5d", score);
	lcd.set_cursor(20 - 5, is_timed_gamemode ? 2 : 3);
	lcd.print(score_buf);

	if (is_timed_gamemode) {
		lcd.set_cursor(0, 3);
		lcd.print("Remaining time:");

		char time_buf[5 + 1];
  		snprintf(time_buf, sizeof(time_buf), "%5d", remaining_time);
		lcd.set_cursor(20 - 5, 3);
		lcd.print(time_buf);
	}
}

void game_loop() {
	if (button_state_changed) {
		button_state_changed = false;

		uint32_t now = millis();
		int8_t pressed = read_button_state();

		if (pressed < 0) {
			button_released = true;
			last_button_event_ms = now;
			return;
		}

		if (!button_released || (now - last_button_event_ms < 35)) {
			return;
		}

		button_released = false;
		last_button_event_ms = now;

		if (confirmTimer.state() || waiting_for_next_round) return;

		if (is_game_over) {
			resume_music();
			init_state();
			return;
		}

		handle_answer((uint8_t)pressed);
	}
}

void game_over() {
	is_game_over = true;
	waiting_for_next_round = false;
	gameTimer.stop();
	feedbackTimer.stop();
	feedback_text = "                    ";
	set_rgb(true, false, false);
	io_led1.port_output(0b11111111);
	io_led2.port_output(0b11111111);

	pause_music();
	play_melody(SFX_TIMEOUT);

	lcd.clear_display();
	lcd.set_cursor(5, 0);
	lcd.print("TIME'S UP!");

	char score_buf[21];
	snprintf(score_buf, sizeof(score_buf), "Final Score: %d", score);
	lcd.set_cursor(2, 2);
	lcd.print(score_buf);

	lcd.set_cursor(1, 3);
	lcd.print("Press any button");
}

void show_country_led(uint8_t country) {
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

void pick_new_country() {
	uint8_t new_country = random(0, 16);

	while (new_country == current_country) {
		new_country = random(0, 16);
	}

	current_country = new_country;

	Serial.println("New country: " + String(current_country));

	show_country_led(current_country);
}

int8_t read_button_state() {
	uint8_t btn1_state = ~io_btn1.port_input();
	uint8_t btn2_state = ~io_btn2.port_input();

	for (uint8_t i = 0; i < 8; i++) {
		if (btn1_state & (1 << i)) {
			return i;
		}
	}

	for (uint8_t i = 0; i < 8; i++) {
		if (btn2_state & (1 << i)) {
			return i + 8;
		}
	}

	return -1;
}

void handle_answer(uint8_t pressed_btn) {
	bool is_correct = (pressed_btn == current_country);

	Serial.println("Button pressed: " + String(pressed_btn) + " | Correct: " + String(current_country) + " | Result: " + (is_correct ? "Correct" : "Wrong"));

	if (is_correct) {
		score++;
		set_rgb(false, true, false);
		play_melody(SFX_CORRECT);
	} else {
		set_rgb(true, false, false);
		play_melody(SFX_WRONG);
	}

	if (!is_timed_gamemode) {
		waiting_for_next_round = true;
		feedback_text = is_correct ? "      CORRECT!      " : "       WRONG!       ";
		draw_game_state();
		feedbackTimer.stop();
		feedbackTimer.start();
	} else {
		if (is_correct) {
			remaining_time += TIMED_GAMEMODE_BONUS_SECONDS;
		} else {
			remaining_time = (remaining_time > TIMED_GAMEMODE_PENALTY_SECONDS) ? (remaining_time - TIMED_GAMEMODE_PENALTY_SECONDS) : 0;
		}

		if (remaining_time == 0) {
			game_over();
			return;
		}

		current_round++;
		pick_new_country();
		feedback_text = is_correct ? "  CORRECT! (+10s)   " : "   WRONG! (-10s)    ";
		draw_game_state();

		feedbackTimer.stop();
		feedbackTimer.start();
	}
}

void dual_buzzer_play(byte pin, unsigned int frequency, unsigned long duration) {
  buzzer1.play(frequency, duration);
  buzzer2.play(frequency, duration);
}

void dual_buzzer_stop(byte pin) {
  buzzer1.stop();
  buzzer2.stop();
}

void play_melody(const char* melody) {
  anyrtttl::nonblocking::stop();
  anyrtttl::nonblocking::begin_P(BUZZER1_PIN, melody);

  if (music_enabled) {
	music_cooldown_active = true;
	musicCooldownTimer.start();
  }
}

void pause_music() {
	music_enabled = false;
	music_cooldown_active = true;
	musicCooldownTimer.stop();
	anyrtttl::nonblocking::stop();
}

void resume_music() {
	music_enabled = true;
	music_cooldown_active = true;
	musicCooldownTimer.start();
}

void set_rgb(bool r, bool g, bool b) {
	digitalWrite(LED_R_PIN, r);
	digitalWrite(LED_G_PIN, g);
	digitalWrite(LED_B_PIN, b);
}