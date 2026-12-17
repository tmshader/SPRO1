#pragma once
#include <Arduino.h>
#include <avr/pgmspace.h>

// Timing & Game Rules
constexpr uint8_t SWITCH_CONFIRM_SECONDS          = 3;
constexpr uint8_t TIMED_GAMEMODE_LOW_SECONDS      = 30;
constexpr uint8_t TIMED_GAMEMODE_START_SECONDS    = 120;
constexpr uint8_t TIMED_GAMEMODE_BONUS_SECONDS    = 10;
constexpr uint8_t TIMED_GAMEMODE_PENALTY_SECONDS  = 10;
constexpr uint8_t BUTTON_DEBOUNCE_MS              = 30;
constexpr uint8_t SWITCH_DEBOUNCE_MS              = 40;

constexpr uint32_t I2C_CLOCK_HZ = 100000;

constexpr bool GLOBAL_MUSIC_ENABLED = true;

// I2C Expander Addresses & Interrupt Pins
constexpr uint8_t BTN1_ADDRESS = 0x38;
constexpr uint8_t BTN2_ADDRESS = 0x3B;
constexpr uint8_t BTN1_INT_PIN = 2;
constexpr uint8_t BTN2_INT_PIN = 3;

constexpr uint8_t LED1_ADDRESS = 0x39;
constexpr uint8_t LED2_ADDRESS = 0x3A;

// Direct GPIO Pins
constexpr uint8_t BUZZER1_PIN = 5;
constexpr uint8_t BUZZER2_PIN = 6;
constexpr uint8_t SWITCH_PIN  = 8;
constexpr uint8_t LED_R_PIN   = 11;
constexpr uint8_t LED_G_PIN   = 10;
constexpr uint8_t LED_B_PIN   = 9;

// RTTTL Melodies & SFX
const char SFX_STARTUP_CH1[] PROGMEM = "Startup1:d=16,o=5,b=180:c,e,g,c6,8p,g,8c6";
const char SFX_STARTUP_CH2[] PROGMEM = "Startup2:d=16,o=4,b=180:c,e,g,c5,8p,g,8e5";

const char SFX_BEEP[]        PROGMEM = "Beep:d=16,o=6,b=140:c";

const char SFX_CONFIRM_CH1[] PROGMEM = "Confirm1:d=16,o=6,b=160:c,e,g";
const char SFX_CONFIRM_CH2[] PROGMEM = "Confirm2:d=16,o=5,b=160:c,c,e";

const char SFX_CANCEL_CH1[]  PROGMEM = "Cancel1:d=16,o=5,b=160:g,c";
const char SFX_CANCEL_CH2[]  PROGMEM = "Cancel2:d=16,o=4,b=160:g,e";

const char SFX_CORRECT_CH1[] PROGMEM = "Correct1:d=16,o=6,b=180:e,g#,b,8e7";
const char SFX_CORRECT_CH2[] PROGMEM = "Correct2:d=16,o=5,b=180:e,e,g#,8b";

const char SFX_WRONG_CH1[]   PROGMEM = "Wrong1:d=16,o=4,b=140:g#,8d";
const char SFX_WRONG_CH2[]   PROGMEM = "Wrong2:d=16,o=4,b=140:d5,8g#";

const char SFX_TIMEOUT_CH1[] PROGMEM = "TimeOut1:d=8,o=5,b=140:d,c#,c,4b4";
const char SFX_TIMEOUT_CH2[] PROGMEM = "TimeOut2:d=8,o=4,b=140:f,e,d#,4d";

const char SFX_LOWTIME_CH1[] PROGMEM =
	"LowTime1:d=16,o=5,b=170:"
	"a,p,e,p,c6,p,e,p,b,p,e,p,c6,p,e,p,"
	"a,p,e,p,d6,p,e,p,c6,p,b,p,a,p,g#,p";

const char SFX_LOWTIME_CH2[] PROGMEM =
	"LowTime2:d=16,o=4,b=170:"
	"a,p,e,p,a,p,e,p,g#,p,e,p,a,p,e,p,"
	"f,p,c,p,f,p,c,p,e,p,e,p,e,p,e,p";

const char SFX_MUSIC_CH1[] PROGMEM =
	"Music1:d=8,o=5,b=125:"
	"a,e,c6,e,b,e,c6,e,"
	"a,e,d6,e,c6,b,a,g,"
	"f,c,a,c,g,d,b,d,"
	"e,b,g#,b,e,b,g#,e";

const char SFX_MUSIC_CH2[] PROGMEM =
	"Music2:d=8,o=4,b=125:"
	"a,e,a,e,a,e,a,e,"
	"a,e,a,e,a,g,f,e,"
	"f,c,f,c,g,d,g,d,"
	"e,b,e,b,e,b,e,b";