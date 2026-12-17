#pragma once
#include <Arduino.h>

void audio_init();
void audio_update(bool is_low_time);

void play_startup_blocking();
void play_melody(const char* melody_ch1, const char* melody_ch2 = nullptr);
void stop_melody();
bool is_audio_playing();

void pause_music();
void resume_music();