#include "config.hpp"
#include "audio.hpp"
#include "io.hpp"
#include <TickTwo.h>
#include <anyrtttl.h>

// Switch Debounce
static bool raw_switch_state;
static bool stable_switch_state;
static uint32_t last_switch_change_ms = 0;
static bool rng_seeded_from_input = false;

// Game State
enum class GameState : uint8_t { PLAYING, FEEDBACK_WAIT, SWITCH_CONFIRMING, GAME_OVER };

static GameState game_state = GameState::PLAYING;
static GameState pre_switch_state = GameState::PLAYING;
static bool is_timed_gamemode;

static uint8_t remaining_confirm_seconds;
static uint16_t score;
static uint16_t current_round;
static uint8_t current_country;
static uint16_t remaining_time;

static char feedback_text[21] = "                    ";

// Timer Callbacks
static void on_game_tick();
static void on_confirm_tick();
static void on_feedback_done();

static TickTwo gameTimer(on_game_tick, 1000);
static TickTwo confirmTimer(on_confirm_tick, 1000, SWITCH_CONFIRM_SECONDS);
static TickTwo feedbackTimer(on_feedback_done, 1000, 1);

// Helpers
static void reseed_rng_once() {
	if (!rng_seeded_from_input) {
		rng_seeded_from_input = true;
		randomSeed((uint32_t)random() ^ micros() ^ (uint32_t)analogRead(A0));
	}
}

static void clear_feedback() {
	memset(feedback_text, ' ', 20);
	feedback_text[20] = '\0';
}

static void redraw_game() {
	lcd_draw_game_state(is_timed_gamemode, current_round, score, remaining_time, feedback_text);
}

static void pick_new_country() {
	uint8_t next = random(0, 16);
	while (next == current_country) {
		next = random(0, 16);
	}
	current_country = next;

	io_show_country_led(current_country);
}

static void init_state() {
	lcd_clear();
	io_clear_country_leds();
	io_set_rgb(false, false, false);
	io_reset_buttons();

	feedbackTimer.stop();
	clear_feedback();

	game_state = GameState::PLAYING;

	score = 0;
	current_round = 1;
	current_country = 255;
	remaining_time = TIMED_GAMEMODE_START_SECONDS;

	pick_new_country();

	if (is_timed_gamemode) {
		gameTimer.start();
	} else {
		gameTimer.stop();
	}

	redraw_game();
}

static void trigger_game_over() {
	game_state = GameState::GAME_OVER;
	gameTimer.stop();
	feedbackTimer.stop();
	clear_feedback();

	io_set_rgb(true, false, false);
	io_clear_country_leds();

	pause_music();
	play_melody(SFX_TIMEOUT_CH1, SFX_TIMEOUT_CH2);
	lcd_show_game_over(score);
}

// Helper to center any <= 20-char message cleanly inside feedback_text[21]
static void set_centered_feedback(const char* text) {
	memset(feedback_text, ' ', 20);
	feedback_text[20] = '\0';

	size_t len = strlen(text);
	if (len > 20) len = 20;

	uint8_t left_pad = (20 - len) / 2;
	memcpy(feedback_text + left_pad, text, len);
}

static void handle_answer(uint8_t pressed_btn) {
	bool is_correct = (pressed_btn == current_country);

	if (!is_timed_gamemode) {
		if (is_correct) score++;
		io_set_rgb(!is_correct, is_correct, false);
		play_melody(is_correct ? SFX_CORRECT_CH1 : SFX_WRONG_CH1, is_correct ? SFX_CORRECT_CH2 : SFX_WRONG_CH2);

		game_state = GameState::FEEDBACK_WAIT;
		set_centered_feedback(is_correct ? "CORRECT!" : "WRONG!");
	} else {
		if (is_correct) {
			score++;

			if (remaining_time <= UINT16_MAX - TIMED_GAMEMODE_BONUS_SECONDS) {
				remaining_time += TIMED_GAMEMODE_BONUS_SECONDS;
			} else {
				remaining_time = UINT16_MAX;
			}
		} else {
			remaining_time = (remaining_time > TIMED_GAMEMODE_PENALTY_SECONDS) ? (remaining_time - TIMED_GAMEMODE_PENALTY_SECONDS) : 0;

			if (remaining_time == 0) {
				trigger_game_over();
				return;
			}
		}

		io_set_rgb(!is_correct, is_correct, false);
		play_melody(is_correct ? SFX_CORRECT_CH1 : SFX_WRONG_CH1, is_correct ? SFX_CORRECT_CH2 : SFX_WRONG_CH2);

		current_round++;
		pick_new_country();

		char raw_msg[21];
		if (is_correct) {
			snprintf(raw_msg, sizeof(raw_msg), "CORRECT! (+%us)", TIMED_GAMEMODE_BONUS_SECONDS);
		} else {
			snprintf(raw_msg, sizeof(raw_msg), "WRONG! (-%us)", TIMED_GAMEMODE_PENALTY_SECONDS);
		}

		set_centered_feedback(raw_msg);
	}

	redraw_game();
	feedbackTimer.stop();
	feedbackTimer.start();
}

// Timer Handlers
static void on_game_tick() {
	if (remaining_time > 0) {
		remaining_time--;
	}

	if (remaining_time == 0) {
		trigger_game_over();
	} else {
		redraw_game();
	}
}

static void enter_switch_confirm() {
	pre_switch_state = game_state;
	game_state = GameState::SWITCH_CONFIRMING;

	feedbackTimer.stop();
	clear_feedback();
	io_set_rgb(false, false, false);

	if (is_timed_gamemode && pre_switch_state != GameState::GAME_OVER) {
		gameTimer.pause();
	}

	remaining_confirm_seconds = SWITCH_CONFIRM_SECONDS;
	confirmTimer.start();

	pause_music();
	lcd_clear();
	play_melody(SFX_BEEP);
	lcd_draw_countdown(remaining_confirm_seconds);
}

static void cancel_switch_confirm() {
	confirmTimer.stop();
	game_state = pre_switch_state;

	if (game_state == GameState::GAME_OVER) {
		play_melody(SFX_CANCEL_CH1, SFX_CANCEL_CH2);
		io_set_rgb(true, false, false);
		lcd_show_game_over(score);
		return;
	}

	if (game_state == GameState::FEEDBACK_WAIT) {
		game_state = GameState::PLAYING;
		current_round++;
		pick_new_country();
	}

	if (is_timed_gamemode) {
		gameTimer.resume();
	}

	play_melody(SFX_CANCEL_CH1, SFX_CANCEL_CH2);
	resume_music();
	lcd_clear();
	redraw_game();
}

static void on_confirm_tick() {
	if (remaining_confirm_seconds > 1) {
		remaining_confirm_seconds--;
		play_melody(SFX_BEEP);
		lcd_draw_countdown(remaining_confirm_seconds);
		return;
	}

	remaining_confirm_seconds = 0;
	is_timed_gamemode = stable_switch_state;
	play_melody(SFX_CONFIRM_CH1, SFX_CONFIRM_CH2);
	resume_music();
	init_state();
}

static void on_feedback_done() {
	if (game_state == GameState::SWITCH_CONFIRMING || game_state == GameState::GAME_OVER) {
		return;
	}

	io_set_rgb(false, false, false);
	clear_feedback();

	if (!is_timed_gamemode) {
		game_state = GameState::PLAYING;
		current_round++;
		pick_new_country();
	}

	redraw_game();
}

// Arduino Entry Points
void setup() {
	randomSeed(analogRead(A0) ^ micros());

	if (!io_init()) {
		io_set_rgb(true, false, true);
		delay(250);
		io_set_rgb(false, false, false);
	}

	audio_init();

	pinMode(SWITCH_PIN, INPUT_PULLUP);
	raw_switch_state = digitalRead(SWITCH_PIN);
	stable_switch_state = raw_switch_state;
	last_switch_change_ms = millis();
	is_timed_gamemode = stable_switch_state;

	lcd_show_welcome();
	play_startup_blocking();
	delay(1000);

	init_state();
}

void loop() {
	gameTimer.update();
	confirmTimer.update();
	feedbackTimer.update();

	bool is_low_time = is_timed_gamemode && (remaining_time <= TIMED_GAMEMODE_LOW_SECONDS) && (remaining_time > 0);
	audio_update(is_low_time);

	io_recover_on_disconnect();

	// Gamemode Rocker Switch Check
	bool reading = digitalRead(SWITCH_PIN);
	uint32_t now = millis();
	if (reading != raw_switch_state) {
		raw_switch_state = reading;
		last_switch_change_ms = now;
	}

	if ((now - last_switch_change_ms >= SWITCH_DEBOUNCE_MS) && (raw_switch_state != stable_switch_state)) {
		stable_switch_state = raw_switch_state;
		reseed_rng_once();

		if (stable_switch_state != is_timed_gamemode) {
			enter_switch_confirm();
		} else {
			cancel_switch_confirm();
		}
	}

	// Button Input Handling
	int8_t pressed = io_poll_button_press();
	if (pressed < 0) return;

	reseed_rng_once();

	if (game_state == GameState::SWITCH_CONFIRMING || game_state == GameState::FEEDBACK_WAIT) {
		return;
	}

	if (game_state == GameState::GAME_OVER) {
		if (!is_audio_playing()) {
			resume_music();
			init_state();
		}
		return;
	}

	handle_answer((uint8_t)pressed);
}