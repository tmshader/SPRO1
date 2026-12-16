#pragma once

#include <Wire.h>
#include <Arduino.h>
#include <avr/pgmspace.h>

#include <TickTwo.h>

#include <jm_PCF8574.h>
#include <jm_LCM2004A_I2C.h>

#include <Tone.h>
#include <anyrtttl.h>

constexpr uint8_t SWITCH_CONFIRM_SECONDS = 3;

constexpr uint8_t TIMED_GAMEMODE_LOW_SECONDS = 30;
constexpr uint8_t TIMED_GAMEMODE_START_SECONDS = 120;
constexpr uint8_t TIMED_GAMEMODE_BONUS_SECONDS = 10;
constexpr uint8_t TIMED_GAMEMODE_PENALTY_SECONDS = 10;

constexpr uint8_t BTN1_ADDRESS = 0x38;
constexpr uint8_t BTN2_ADDRESS = 0x3B;

constexpr uint8_t BTN1_INT_PIN = 2;
constexpr uint8_t BTN2_INT_PIN = 3;

constexpr uint8_t LED1_ADDRESS = 0x39;
constexpr uint8_t LED2_ADDRESS = 0x3A;

constexpr uint8_t BUZZER1_PIN = 5;
constexpr uint8_t BUZZER2_PIN = 6;

constexpr uint8_t SWITCH_PIN = 8;

constexpr uint8_t LED_R_PIN = 11;
constexpr uint8_t LED_G_PIN = 10;
constexpr uint8_t LED_B_PIN = 9;

const char SFX_STARTUP[] PROGMEM = "Startup:d=16,o=5,b=180:c,e,g,c6,8p,g,8c6";

const char SFX_BEEP[]    PROGMEM = "Beep:d=16,o=6,b=140:c";
const char SFX_CONFIRM[] PROGMEM = "Confirm:d=16,o=6,b=160:c,e,g";
const char SFX_CANCEL[]  PROGMEM = "Cancel:d=16,o=5,b=160:g,c";

const char SFX_CORRECT[] PROGMEM = "Correct:d=16,o=6,b=180:e,g#,b,8e7";
const char SFX_WRONG[]   PROGMEM = "Wrong:d=16,o=4,b=140:g#,8d";
const char SFX_TIMEOUT[] PROGMEM = "TimeOut:d=8,o=5,b=140:d,c#,c,4b4";

const char SFX_LOWTIME[] PROGMEM =
  "LowTime:d=16,o=5,b=170:"
  "a,p,e,p,c6,p,e,p,b,p,e,p,c6,p,e,p,"
  "a,p,e,p,d6,p,e,p,c6,p,b,p,a,p,g#,p";

const char SFX_MUSIC[] PROGMEM =
  "Music:d=8,o=5,b=125:"
  "a,e,c6,e,b,e,c6,e,"
  "a,e,d6,e,c6,b,a,g,"
  "f,c,a,c,g,d,b,d,"
  "e,b,g#,b,e,b,g#,e";

void btn_interrupt();
void init_state();

void draw_countdown();
void draw_game_state();

void on_game_tick();
void on_confirm_tick();

void on_feedback_done();
void on_music_cooldown_done();

void game_loop();
void game_over();

void show_country_led(uint8_t country);
void pick_new_country();

int8_t read_button_state();
void handle_answer(uint8_t pressed_btn);

// Buzzer helper functions
void dual_buzzer_play(byte pin, unsigned int frequency, unsigned long duration);
void dual_buzzer_stop(byte pin);
void play_melody(const char* melody);
void pause_music();
void resume_music();

void set_rgb(bool r, bool g, bool b);


/*

Button configuration:

L   R
6   5
7   4
0   3
1   2
2   1
3   0
4   7
5   6

*/