#include "app.h"
#include <glib/gstdio.h>
#include <stdio.h>

static char *get_config_path(void) {
    const char *config_dir = g_get_user_config_dir();
    char *app_dir = g_build_filename(config_dir, "polymetronome", NULL);
    g_mkdir_with_parents(app_dir, 0755);
    char *file_path = g_build_filename(app_dir, "config.ini", NULL);
    g_free(app_dir);
    return file_path;
}

void load_config(void) {
    char *path = get_config_path();
    GKeyFile *kf = g_key_file_new();

    if (g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL)) {
        if (g_key_file_has_key(kf, "General", "bpm", NULL))
            atomic_store(&app.bpm, g_key_file_get_integer(kf, "General", "bpm", NULL));
        if (g_key_file_has_key(kf, "General", "ui_lang", NULL))
            atomic_store(&app.ui_lang, g_key_file_get_integer(kf, "General", "ui_lang", NULL));
        if (g_key_file_has_key(kf, "General", "voice_lang", NULL))
            atomic_store(&app.voice_lang, g_key_file_get_integer(kf, "General", "voice_lang", NULL));
        if (g_key_file_has_key(kf, "General", "voice_gender", NULL))
            atomic_store(&app.voice_gender, g_key_file_get_integer(kf, "General", "voice_gender", NULL));
        if (g_key_file_has_key(kf, "General", "voice_enabled", NULL))
            atomic_store(&app.voice_enabled, g_key_file_get_boolean(kf, "General", "voice_enabled", NULL));
        if (g_key_file_has_key(kf, "General", "voice_and_enabled", NULL))
            atomic_store(&app.voice_and_enabled, g_key_file_get_boolean(kf, "General", "voice_and_enabled", NULL));
        if (g_key_file_has_key(kf, "General", "voice_volume", NULL))
            atomic_store(&app.voice_volume, g_key_file_get_integer(kf, "General", "voice_volume", NULL));
        if (g_key_file_has_key(kf, "General", "circular_view", NULL))
            atomic_store(&app.circular_view, g_key_file_get_boolean(kf, "General", "circular_view", NULL));

        if (g_key_file_has_key(kf, "Training", "enabled", NULL))
            atomic_store(&app.training_enabled, g_key_file_get_boolean(kf, "Training", "enabled", NULL));
        if (g_key_file_has_key(kf, "Training", "target_bpm", NULL))
            atomic_store(&app.training_target_bpm, g_key_file_get_integer(kf, "Training", "target_bpm", NULL));
        if (g_key_file_has_key(kf, "Training", "step_bpm", NULL))
            atomic_store(&app.training_step_bpm, g_key_file_get_integer(kf, "Training", "step_bpm", NULL));
        if (g_key_file_has_key(kf, "Training", "bars", NULL))
            atomic_store(&app.training_bars, g_key_file_get_integer(kf, "Training", "bars", NULL));

        for (int i = 0; i < NUM_TRACKS; i++) {
            char group[32];
            snprintf(group, sizeof(group), "Track_%d", i);
            if (g_key_file_has_key(kf, group, "enabled", NULL))
                atomic_store(&app.tracks[i].enabled, g_key_file_get_boolean(kf, group, "enabled", NULL));
            if (g_key_file_has_key(kf, group, "subdivisions", NULL))
                atomic_store(&app.tracks[i].subdivisions, g_key_file_get_integer(kf, group, "subdivisions", NULL));
            if (g_key_file_has_key(kf, group, "volume", NULL))
                atomic_store(&app.tracks[i].volume, g_key_file_get_integer(kf, group, "volume", NULL));
            if (g_key_file_has_key(kf, group, "sound_type", NULL)) {
                int s = g_key_file_get_integer(kf, group, "sound_type", NULL);
                if (s >= 0 && s < SOUND_COUNT)
                    atomic_store(&app.tracks[i].sound_type, s);
            }
            gsize len = 0;
            gint *states = g_key_file_get_integer_list(kf, group, "beat_states", &len, NULL);
            if (states) {
                for (gsize b = 0; b < len && b < MAX_SUBS; b++) {
                    if (states[b] >= 0 && states[b] < BEAT_STATE_COUNT) {
                        atomic_store(&app.tracks[i].beat_states[b], states[b]);
                    }
                }
                g_free(states);
            }
        }
    }

    g_key_file_free(kf);
    g_free(path);
}

void save_config(void) {
    char *path = get_config_path();
    GKeyFile *kf = g_key_file_new();

    g_key_file_set_integer(kf, "General", "bpm", atomic_load(&app.bpm));
    g_key_file_set_integer(kf, "General", "ui_lang", atomic_load(&app.ui_lang));
    g_key_file_set_integer(kf, "General", "voice_lang", atomic_load(&app.voice_lang));
    g_key_file_set_integer(kf, "General", "voice_gender", atomic_load(&app.voice_gender));
    g_key_file_set_boolean(kf, "General", "voice_enabled", atomic_load(&app.voice_enabled));
    g_key_file_set_boolean(kf, "General", "voice_and_enabled", atomic_load(&app.voice_and_enabled));
    g_key_file_set_integer(kf, "General", "voice_volume", atomic_load(&app.voice_volume));
    g_key_file_set_boolean(kf, "General", "circular_view", atomic_load(&app.circular_view));

    g_key_file_set_boolean(kf, "Training", "enabled", atomic_load(&app.training_enabled));
    g_key_file_set_integer(kf, "Training", "target_bpm", atomic_load(&app.training_target_bpm));
    g_key_file_set_integer(kf, "Training", "step_bpm", atomic_load(&app.training_step_bpm));
    g_key_file_set_integer(kf, "Training", "bars", atomic_load(&app.training_bars));

    for (int i = 0; i < NUM_TRACKS; i++) {
        char group[32];
        snprintf(group, sizeof(group), "Track_%d", i);
        g_key_file_set_boolean(kf, group, "enabled", atomic_load(&app.tracks[i].enabled));
        g_key_file_set_integer(kf, group, "subdivisions", atomic_load(&app.tracks[i].subdivisions));
        g_key_file_set_integer(kf, group, "volume", atomic_load(&app.tracks[i].volume));
        g_key_file_set_integer(kf, group, "sound_type", atomic_load(&app.tracks[i].sound_type));

        gint states[MAX_SUBS];
        for (int b = 0; b < MAX_SUBS; b++) {
            states[b] = atomic_load(&app.tracks[i].beat_states[b]);
        }
        g_key_file_set_integer_list(kf, group, "beat_states", states, MAX_SUBS);
    }

    g_key_file_save_to_file(kf, path, NULL);
    g_key_file_free(kf);
    g_free(path);
}
