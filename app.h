#ifndef APP_H
#define APP_H

#ifndef __ANDROID__
#include <gtk/gtk.h>
#endif
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#define SAMPLE_RATE 44100
#define BUFFER_FRAMES 512
#define NUM_TRACKS 4
#define MAX_SUBS 16
#define PI 3.14159265358979323846

typedef enum { LANG_IT = 0, LANG_EN = 1 } AppLang;

typedef enum { GENDER_MALE = 0, GENDER_FEMALE = 1 } VoiceGender;

typedef enum {
    SOUND_BEEP = 0,
    SOUND_WOODBLOCK = 1,
    SOUND_COWBELL = 2,
    SOUND_HIHAT = 3,
    SOUND_CLAVE = 4,
    SOUND_RIMSHOT = 5,
    SOUND_TOM = 6,
    SOUND_MARACA = 7,
    SOUND_COUNT = 8
} TrackSound;

typedef enum {
    BEAT_GHOST = 0,
    BEAT_NORMAL = 1,
    BEAT_ACCENT = 2,
    BEAT_STRONG = 3,
    BEAT_MUTE = 4,
    BEAT_STATE_COUNT = 5
} BeatState;

typedef struct {
    int16_t *samples;
    int length;
} VoiceClip;

typedef struct {
    atomic_int subdivisions;
    atomic_bool enabled;
    atomic_int current_beat;
    atomic_int volume;
    atomic_int sound_type;
    atomic_int beat_states[MAX_SUBS];

    bool half_beat_triggered;
    int click_samples_left;
    int click_total_samples;
    double click_phase;
    double click_phase2;
    double current_freq;
    double current_gain_mult;
    uint32_t noise_seed;

    const VoiceClip *active_voice;
    int voice_pos;

    double base_freq;
    double r;
    double g;
    double b;
} Track;

typedef struct {
    atomic_bool running;
    atomic_int bpm;
    atomic_int ui_lang;
    atomic_int voice_lang;
    atomic_int voice_gender;
    atomic_bool voice_enabled;
    atomic_bool voice_and_enabled;
    atomic_int voice_volume;
    atomic_bool circular_view;

    /* Parametri Training */
    atomic_bool training_enabled;
    atomic_int training_target_bpm;
    atomic_int training_step_bpm;
    atomic_int training_bars;
    int training_bar_counter;

    uint64_t cycle_pos;
    Track tracks[NUM_TRACKS];
    #ifndef __ANDROID__
    GtkWidget *drawing_area;
#endif

    VoiceClip numbers[MAX_SUBS];
    VoiceClip word_e;
} AppState;

extern AppState app;

/* voice.c */
void reload_voices(void);
void free_voices(void);

/* audio.c */
bool audio_start(void);
void audio_stop(void);

#ifndef __ANDROID__
/* visualizer.c */
gboolean on_draw_visualizer(GtkWidget *widget, cairo_t *cr, gpointer data);
gboolean on_visualizer_button_press(GtkWidget *widget, GdkEventButton *event, gpointer data);

/* ui.c */
void activate_ui(GtkApplication *gtk_app, gpointer user_data);

#endif

/* config.c */
void load_config(void);
void save_config(void);

#endif
