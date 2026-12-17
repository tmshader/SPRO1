#include "audio.hpp"
#include "config.hpp"
#include <Tone.h>
#include <anyrtttl.h>
#include <TickTwo.h>

static Tone buzzer1;
static Tone buzzer2;

static anyrtttl::rtttl_context_t ctx1;
static anyrtttl::rtttl_context_t ctx2;

enum class AudioMode : uint8_t { IDLE, PLAYING_SFX, PLAYING_MUSIC };

static AudioMode audio_mode = AudioMode::IDLE;
static bool music_enabled = true;
static bool music_cooldown_active = false;
static bool playing_low_time_track = false;

static void on_music_cooldown_done() {
	music_cooldown_active = false;
}

static TickTwo musicCooldownTimer(on_music_cooldown_done, 1000, 1);

static void start_music_cooldown() {
	music_cooldown_active = true;
	musicCooldownTimer.stop();
	musicCooldownTimer.start();
}

static void route_tone(byte pin, unsigned int frequency, unsigned long duration) {
	if (pin == BUZZER1_PIN) {
		buzzer1.play(frequency);
	} else if (pin == BUZZER2_PIN) {
		buzzer2.play(frequency);
	}
}

static void route_noTone(byte pin) {
	if (pin == BUZZER1_PIN) {
		buzzer1.stop();
	} else if (pin == BUZZER2_PIN) {
		buzzer2.stop();
	}
}

static bool any_channel_playing() {
	return anyrtttl::nonblocking::isPlaying(ctx1) || anyrtttl::nonblocking::isPlaying(ctx2);
}

static void stop_both_channels() {
	anyrtttl::nonblocking::stop(ctx1);
	anyrtttl::nonblocking::stop(ctx2);
}

void audio_init() {
	pinMode(BUZZER1_PIN, OUTPUT);
	pinMode(BUZZER2_PIN, OUTPUT);

	buzzer1.begin(BUZZER1_PIN);
	buzzer2.begin(BUZZER2_PIN);

	anyrtttl::initContext(ctx1);
	anyrtttl::initContext(ctx2);

	anyrtttl::setToneFunction(&route_tone);
	anyrtttl::setNoToneFunction(&route_noTone);
}

void play_startup_blocking() {
	stop_both_channels();

	anyrtttl::nonblocking::begin_P(ctx1, BUZZER1_PIN, SFX_STARTUP_CH1);
	anyrtttl::nonblocking::begin_P(ctx2, BUZZER2_PIN, SFX_STARTUP_CH2);

	while (any_channel_playing()) {
		anyrtttl::nonblocking::play(ctx1);
		anyrtttl::nonblocking::play(ctx2);
		yield();
	}
}

void audio_update(bool is_low_time) {
	musicCooldownTimer.update();
	anyrtttl::nonblocking::play(ctx1);
	anyrtttl::nonblocking::play(ctx2);

	bool playing = any_channel_playing();

	if (audio_mode == AudioMode::PLAYING_SFX && !playing) {
		audio_mode = AudioMode::IDLE;

		if (music_enabled) {
			start_music_cooldown();
		}
	}

	if (audio_mode == AudioMode::PLAYING_MUSIC && is_low_time && !playing_low_time_track) {
		stop_both_channels();
		audio_mode = AudioMode::IDLE;
		playing = false;
	}

	if (audio_mode == AudioMode::PLAYING_MUSIC && !playing) {
		audio_mode = AudioMode::IDLE;
	}

#ifndef DISABLE_GLOBAL_MUSIC
	if (music_enabled && !music_cooldown_active && audio_mode == AudioMode::IDLE) {
		playing_low_time_track = is_low_time;
		audio_mode = AudioMode::PLAYING_MUSIC;

		anyrtttl::nonblocking::begin_P(ctx1, BUZZER1_PIN, is_low_time ? SFX_LOWTIME_CH1 : SFX_MUSIC_CH1);
		anyrtttl::nonblocking::begin_P(ctx2, BUZZER2_PIN, is_low_time ? SFX_LOWTIME_CH2 : SFX_MUSIC_CH2);
	}
#endif
}

void play_melody(const char* melody_ch1, const char* melody_ch2) {
	stop_both_channels();

	if (melody_ch1 != nullptr) {
		anyrtttl::nonblocking::begin_P(ctx1, BUZZER1_PIN, melody_ch1);
	}

	if (melody_ch2 != nullptr) {
		anyrtttl::nonblocking::begin_P(ctx2, BUZZER2_PIN, melody_ch2);
	}

	audio_mode = AudioMode::PLAYING_SFX;
	musicCooldownTimer.stop();
	music_cooldown_active = false;
}

void stop_melody() {
	stop_both_channels();
	audio_mode = AudioMode::IDLE;
}

bool is_audio_playing() {
	return any_channel_playing();
}

void pause_music() {
	music_enabled = false;
	musicCooldownTimer.stop();
	music_cooldown_active = false;

	if (audio_mode == AudioMode::PLAYING_MUSIC) {
		stop_both_channels();
		audio_mode = AudioMode::IDLE;
	}
}

void resume_music() {
	music_enabled = true;

	if (audio_mode == AudioMode::IDLE) {
		start_music_cooldown();
	}
}