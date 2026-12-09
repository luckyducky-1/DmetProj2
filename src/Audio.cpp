#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "Audio.h"

#include <filesystem>
#include <iostream>
#include <string>

#ifndef PROJECT_ROOT
#define PROJECT_ROOT "."
#endif

static const int SOUND_COUNT = 5;

static ma_engine g_engine;
static bool      g_audioReady = false;
static ma_sound  g_sounds[SOUND_COUNT];
static bool      g_loaded[SOUND_COUNT] = {};

//req: one sound file per effect, in assets/sounds (.mp3 or .wav)
static const char* SOUND_NAMES[SOUND_COUNT] = {
    "step",    // SND_STEP   - player walking
    "bump",    // SND_BUMP   - hitting a boundary
    "scene",   // SND_SCENE  - switching scenes
    "view",    // SND_VIEW   - changing camera view
    "horror"   // SND_HORROR - horror toggle
};

// long clips are cut after this many milliseconds so they never pile up
static const int MAX_MS[SOUND_COUNT] = { 450, 800, 1200, 500, 3000 };

void initAudio()
{
    if (ma_engine_init(NULL, &g_engine) != MA_SUCCESS) {
        std::cout << "Audio: could not start (game runs without sound)" << std::endl;
        return;
    }
    g_audioReady = true;

    for (int i = 0; i < SOUND_COUNT; i++) {
        std::string base = std::string(PROJECT_ROOT) + "/assets/sounds/" + SOUND_NAMES[i];
        for (const char* ext : { ".mp3", ".wav" }) {
            std::string path = base + ext;
            if (!std::filesystem::exists(path)) continue;
            if (ma_sound_init_from_file(&g_engine, path.c_str(), 0, NULL, NULL, &g_sounds[i]) == MA_SUCCESS)
                g_loaded[i] = true;
            break;
        }
        if (!g_loaded[i])
            std::cout << "Audio: missing sound " << SOUND_NAMES[i] << std::endl;
    }
}

void playSound(SoundId id)
{
    if (!g_audioReady || !g_loaded[id]) return;

    ma_sound& s = g_sounds[id];
    ma_sound_set_looping(&s, MA_FALSE);
    ma_sound_stop(&s);
    ma_sound_seek_to_pcm_frame(&s, 0);
    ma_sound_set_stop_time_in_milliseconds(&s, ma_engine_get_time_in_milliseconds(&g_engine) + MAX_MS[id]);
    ma_sound_start(&s);
}

//req: horror sound keeps looping until the horror effect is turned off
void loopSound(SoundId id)
{
    if (!g_audioReady || !g_loaded[id]) return;

    ma_sound& s = g_sounds[id];
    ma_sound_stop(&s);
    ma_sound_seek_to_pcm_frame(&s, 0);
    ma_sound_set_stop_time_in_pcm_frames(&s, ~(ma_uint64)0);  // never stop by itself
    ma_sound_set_looping(&s, MA_TRUE);
    ma_sound_start(&s);
}

void stopSound(SoundId id)
{
    if (!g_audioReady || !g_loaded[id]) return;

    ma_sound_set_looping(&g_sounds[id], MA_FALSE);
    ma_sound_stop(&g_sounds[id]);
}

void destroyAudio()
{
    if (!g_audioReady) return;
    for (int i = 0; i < SOUND_COUNT; i++)
        if (g_loaded[i]) ma_sound_uninit(&g_sounds[i]);
    ma_engine_uninit(&g_engine);
    g_audioReady = false;
}
