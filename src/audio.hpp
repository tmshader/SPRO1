#pragma once
#include <Arduino.h>

void audio_init();
void audio_update(bool is_low_time);

void play_melody(const char* melody);
void stop_melody();
bool is_audio_playing();

void pause_music();
void resume_music();