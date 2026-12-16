#include "audio.hpp"
#include "config.hpp"
#include <Tone.h>
#include <anyrtttl.h>
#include <TickTwo.h>

static Tone buzzer1;
static Tone buzzer2;

static bool music_enabled = true;
static bool music_cooldown_active = false;

static void on_music_cooldown_done() {
	music_cooldown_active = false;
}

static TickTwo musicCooldownTimer(on_music_cooldown_done, 1000, 1);

static void dual_buzzer_play(byte pin, unsigned int frequency, unsigned long duration) {
	buzzer1.play(frequency);
	buzzer2.play(frequency);
}

static void dual_buzzer_stop(byte pin) {
	buzzer1.stop();
	buzzer2.stop();
}

void audio_init() {
	pinMode(BUZZER1_PIN, OUTPUT);
	pinMode(BUZZER2_PIN, OUTPUT);

	buzzer1.begin(BUZZER1_PIN);
	buzzer2.begin(BUZZER2_PIN);

	anyrtttl::setToneFunction(&dual_buzzer_play);
	anyrtttl::setNoToneFunction(&dual_buzzer_stop);
}

void audio_update(bool is_low_time) {
	musicCooldownTimer.update();
	anyrtttl::nonblocking::play();

	if (GLOBAL_MUSIC_ENABLED && music_enabled && !music_cooldown_active && !anyrtttl::nonblocking::isPlaying()) {
		anyrtttl::nonblocking::begin_P(BUZZER1_PIN, is_low_time ? SFX_LOWTIME : SFX_MUSIC);
	}
}

void play_melody(const char* melody) {
	anyrtttl::nonblocking::stop();
	anyrtttl::nonblocking::begin_P(BUZZER1_PIN, melody);

	if (music_enabled) {
		music_cooldown_active = true;
		musicCooldownTimer.stop();
		musicCooldownTimer.start();
	}
}

void stop_melody() {
	anyrtttl::nonblocking::stop();
}

bool is_audio_playing() {
	return anyrtttl::nonblocking::isPlaying();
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
	musicCooldownTimer.stop();
	musicCooldownTimer.start();
}