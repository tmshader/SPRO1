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