#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "game.h"
#include "unzip.h"
#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"

static pthread_mutex_t apk_lock = PTHREAD_MUTEX_INITIALIZER, mix_lock = PTHREAD_MUTEX_INITIALIZER;
unsigned char *apk_read(const char *name, size_t *size) {
    unsigned char *d = NULL; unz_file_info info;
    pthread_mutex_lock(&apk_lock);
    unzFile z = unzOpen(APK_PATH);
    if (z && unzLocateFile(z, name, 1) == UNZ_OK && unzOpenCurrentFile(z) == UNZ_OK) {
        unzGetCurrentFileInfo(z, &info, 0, 0, 0, 0, 0, 0);
        d = malloc(info.uncompressed_size);
        if (d) *size = unzReadCurrentFile(z, d, info.uncompressed_size);
        unzCloseCurrentFile(z);
    }
    if (z) unzClose(z);
    pthread_mutex_unlock(&apk_lock);
    return d;
}

typedef struct { char name[96]; short *pcm; unsigned frames, ch, rate; } Sound;
typedef struct { Sound *s; double pos; int loop, id, paused; } Voice;
static Sound bank[48]; static int nbank, next_id = 1;
static Voice voices[9];   /* 0 = music */

static Sound *get(const char *p) {
    if (!strncmp(p, "assets/", 7)) p += 7;
    for (int i = 0; i < nbank; i++) if (!strcmp(bank[i].name, p)) return &bank[i];
    char full[128]; snprintf(full, sizeof full, "assets/%s", p);
    size_t n; unsigned char *d = apk_read(full, &n);
    if (!d || nbank >= 48) { free(d); return NULL; }
    Sound s = {0}; snprintf(s.name, sizeof s.name, "%s", p);
    if (n > 4 && !memcmp(d, "RIFF", 4)) {
        drwav_uint64 f; s.pcm = drwav_open_memory_and_read_pcm_frames_s16(d, n, &s.ch, &s.rate, &f, NULL); s.frames = f;
    } else {
        drmp3_config c; drmp3_uint64 f; s.pcm = drmp3_open_memory_and_read_pcm_frames_s16(d, n, &c, &f, NULL);
        s.frames = f; s.ch = c.channels; s.rate = c.sampleRate;
    }
    free(d);
    if (!s.pcm) return NULL;
    bank[nbank] = s; return &bank[nbank++];
}
void audio_load(const char *p) { get(p); }
static void start(int v, Sound *s, int loop, int id) {
    pthread_mutex_lock(&mix_lock);
    voices[v] = (Voice){s, 0, loop, id, 0};
    pthread_mutex_unlock(&mix_lock);
}
void audio_music(const char *p, int loop) { start(0, get(p), loop, 0); }
int audio_effect(const char *p, int loop) {
    Sound *s = get(p); int v = 1;
    while (v < 8 && voices[v].s) v++;
    int id = next_id++; start(v, s, loop, id); return id;
}
void audio_stop(int id) {
    for (int v = 0; v < 9; v++) if (id < 0 ? v > 0 : id == 0 ? v == 0 : voices[v].id == id) voices[v].s = NULL;
}
void audio_music_pause(int p) { voices[0].paused = p; }
int audio_music_playing(void) { return voices[0].s && !voices[0].paused; }

static void *mixer(void *arg) {
    int port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, 1024, 44100, SCE_AUDIO_OUT_MODE_STEREO);
    static short out[2][2048]; int b = 0;
    for (;; b ^= 1) {
        pthread_mutex_lock(&mix_lock);
        for (int i = 0; i < 1024; i++) {
            int l = 0, r = 0;
            for (int v = 0; v < 9; v++) {
                Voice *o = &voices[v]; Sound *s = o->s;
                if (!s || o->paused) continue;
                if (o->pos >= s->frames) { if (o->loop && s->frames) o->pos = 0; else { o->s = NULL; continue; } }
                unsigned f = (unsigned)o->pos;
                l += s->pcm[f * s->ch]; r += s->pcm[f * s->ch + (s->ch > 1)];
                o->pos += s->rate / 44100.0;
            }
            out[b][i * 2] = l > 32767 ? 32767 : l < -32768 ? -32768 : l;
            out[b][i * 2 + 1] = r > 32767 ? 32767 : r < -32768 ? -32768 : r;
        }
        pthread_mutex_unlock(&mix_lock);
        sceAudioOutOutput(port, out[b]);
    }
    return NULL;
}
void audio_init(void) { pthread_t t; pthread_create(&t, NULL, mixer, NULL); }
