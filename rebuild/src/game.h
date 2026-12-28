#pragma once
#include <stddef.h>
#include <so_util/so_util.h>
extern so_module so_mod;
#define APK_PATH DATA_PATH "game.apk"
unsigned char *apk_read(const char *name, size_t *size);
void audio_init(void); void audio_load(const char *p);
void audio_music(const char *p, int loop); int audio_effect(const char *p, int loop);
void audio_stop(int id); void audio_music_pause(int p); int audio_music_playing(void);
