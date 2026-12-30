#ifdef _WIN32
#include <windows.h>
#endif

#include "app.h"

AppState app;

static const double TRACK_FREQS[NUM_TRACKS] = {523.25, 659.25, 783.99, 987.77};
static const double TRACK_COLORS[NUM_TRACKS][3] = {{0.90, 0.30, 0.30},
                                                   {0.25, 0.75, 0.45},
                                                   {0.25, 0.55, 0.95},
                                                   {0.95, 0.70, 0.20}};

int main(int argc, char **argv) {

  C #ifdef _WIN32 _putenv("GDK_BACKEND=win32");
  char exe_path[MAX_PATH];
  if (GetModuleFileNameA(NULL, exe_path, MAX_PATH)) {
    char *last_slash = strrchr(exe_path, '\\');
    if (last_slash)
      *last_slash = '\0';
    char env_buf[MAX_PATH + 32];
    snprintf(env_buf, sizeof(env_buf), "ESPEAK_DATA_PATH=%s\\espeak-ng-data",
             exe_path);
    _putenv(env_buf);
  }
#endif

  atomic_init(&app.running, false);
  atomic_init(&app.bpm, 80);
  atomic_init(&app.ui_lang, LANG_IT);
  atomic_init(&app.voice_lang, LANG_IT);
  atomic_init(&app.voice_gender, GENDER_MALE);
  atomic_init(&app.voice_enabled, true);
  atomic_init(&app.voice_and_enabled, true);
  atomic_init(&app.voice_volume, 85);
  atomic_init(&app.circular_view, true);

  atomic_init(&app.training_enabled, false);
  atomic_init(&app.training_target_bpm, 140);
  atomic_init(&app.training_step_bpm, 5);
  atomic_init(&app.training_bars, 4);
  app.training_bar_counter = 0;

  int default_subs[NUM_TRACKS] = {4, 3, 5, 7};
  int default_sounds[NUM_TRACKS] = {SOUND_TOM, SOUND_CLAVE, SOUND_COWBELL,
                                    SOUND_MARACA};

  for (int i = 0; i < NUM_TRACKS; i++) {
    atomic_init(&app.tracks[i].subdivisions, default_subs[i]);
    atomic_init(&app.tracks[i].enabled, i < 2);
    atomic_init(&app.tracks[i].current_beat, -1);
    atomic_init(&app.tracks[i].volume, 80);
    atomic_init(&app.tracks[i].sound_type, default_sounds[i]);
    for (int b = 0; b < MAX_SUBS; b++) {
      atomic_init(&app.tracks[i].beat_states[b],
                  (b == 0) ? BEAT_ACCENT : BEAT_NORMAL);
    }
    app.tracks[i].base_freq = TRACK_FREQS[i];
    app.tracks[i].noise_seed = 12345 + i * 7919;
    app.tracks[i].r = TRACK_COLORS[i][0];
    app.tracks[i].g = TRACK_COLORS[i][1];
    app.tracks[i].b = TRACK_COLORS[i][2];
  }

  load_config();
  reload_voices();

#if GLIB_CHECK_VERSION(2, 74, 0)
  GtkApplication *gtk_app =
      gtk_application_new("org.paolo.polym", G_APPLICATION_DEFAULT_FLAGS);
#else
  GtkApplication *gtk_app =
      gtk_application_new("org.paolo.polym", G_APPLICATION_FLAGS_NONE);
#endif
  g_signal_connect(gtk_app, "activate", G_CALLBACK(activate_ui), NULL);
  int status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
  g_object_unref(gtk_app);

  return status;
}
