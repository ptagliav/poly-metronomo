#include "../../../../app.h"
#include <jni.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

AppState app;

static const double TRACK_FREQS[NUM_TRACKS] = {523.25, 659.25, 783.99, 987.77};
static const double TRACK_COLORS[NUM_TRACKS][3] = {
    {0.90, 0.30, 0.30},
    {0.25, 0.75, 0.45},
    {0.25, 0.55, 0.95},
    {0.95, 0.70, 0.20}
};

static bool initialized = false;

void free_voices(void) {
    for (int i = 0; i < MAX_SUBS; i++) {
        free(app.numbers[i].samples);
        app.numbers[i].samples = NULL;
        app.numbers[i].length = 0;
    }
    free(app.word_e.samples);
    app.word_e.samples = NULL;
    app.word_e.length = 0;
}

void reload_voices(void) {
}

JNIEXPORT void JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeInit(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    if (initialized)
        return;

    atomic_init(&app.running, false);
    atomic_init(&app.bpm, 80);
    atomic_init(&app.ui_lang, LANG_IT);
    atomic_init(&app.voice_lang, LANG_IT);
    atomic_init(&app.voice_gender, GENDER_MALE);
    atomic_init(&app.voice_enabled, true);
    atomic_init(&app.voice_and_enabled, false);
    atomic_init(&app.voice_volume, 85);
    atomic_init(&app.circular_view, true);

    atomic_init(&app.training_enabled, false);
    atomic_init(&app.training_target_bpm, 140);
    atomic_init(&app.training_step_bpm, 5);
    atomic_init(&app.training_bars, 4);
    app.training_bar_counter = 0;
    app.cycle_pos = 0;

    int default_subs[NUM_TRACKS] = {4, 3, 5, 7};
    bool default_enabled[NUM_TRACKS] = {true, true, false, false};

    for (int t = 0; t < NUM_TRACKS; t++) {
        Track *tr = &app.tracks[t];
        atomic_init(&tr->subdivisions, default_subs[t]);
        atomic_init(&tr->enabled, default_enabled[t]);
        atomic_init(&tr->current_beat, -1);
        atomic_init(&tr->volume, 80);
        atomic_init(&tr->sound_type, (t == 0) ? SOUND_WOODBLOCK : SOUND_BEEP);

        for (int b = 0; b < MAX_SUBS; b++) {
            atomic_init(&tr->beat_states[b], (b == 0) ? BEAT_ACCENT : BEAT_NORMAL);
        }

        tr->half_beat_triggered = false;
        tr->click_samples_left = 0;
        tr->click_total_samples = 0;
        tr->click_phase = 0.0;
        tr->click_phase2 = 0.0;
        tr->current_freq = TRACK_FREQS[t];
        tr->current_gain_mult = 1.0;
        tr->noise_seed = (uint32_t)(12345 + t * 997);
        tr->active_voice = NULL;
        tr->voice_pos = 0;

        tr->base_freq = TRACK_FREQS[t];
        tr->r = TRACK_COLORS[t][0];
        tr->g = TRACK_COLORS[t][1];
        tr->b = TRACK_COLORS[t][2];
    }

    for (int i = 0; i < MAX_SUBS; i++) {
        app.numbers[i].samples = NULL;
        app.numbers[i].length = 0;
    }
    app.word_e.samples = NULL;
    app.word_e.length = 0;

    initialized = true;
}

JNIEXPORT jboolean JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeStart(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    app.cycle_pos = 0;
    app.training_bar_counter = 0;
    for (int t = 0; t < NUM_TRACKS; t++) {
        atomic_store(&app.tracks[t].current_beat, -1);
        app.tracks[t].half_beat_triggered = false;
        app.tracks[t].active_voice = NULL;
    }
    atomic_store(&app.running, true);
    if (!audio_start()) {
        atomic_store(&app.running, false);
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeStop(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    atomic_store(&app.running, false);
    audio_stop();
    app.cycle_pos = 0;
    for (int t = 0; t < NUM_TRACKS; t++) {
        atomic_store(&app.tracks[t].current_beat, -1);
        app.tracks[t].active_voice = NULL;
    }
}

JNIEXPORT void JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeSetBpm(JNIEnv *env, jobject thiz, jint bpm) {
    (void)env;
    (void)thiz;
    if (bpm < 20) bpm = 20;
    if (bpm > 300) bpm = 300;
    atomic_store(&app.bpm, bpm);
}

JNIEXPORT jint JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeGetBpm(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return atomic_load(&app.bpm);
}

JNIEXPORT jboolean JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeIsRunning(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return atomic_load(&app.running) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeSetTrack(JNIEnv *env, jobject thiz,
                                                   jint track, jboolean enabled,
                                                   jint subs, jint sound, jint volume) {
    (void)env;
    (void)thiz;
    if (track < 0 || track >= NUM_TRACKS)
        return;

    if (subs < 1) subs = 1;
    if (subs > MAX_SUBS) subs = MAX_SUBS;
    if (sound < 0) sound = 0;
    if (sound >= SOUND_COUNT) sound = SOUND_BEEP;
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;

    Track *tr = &app.tracks[track];
    atomic_store(&tr->enabled, enabled == JNI_TRUE);
    atomic_store(&tr->subdivisions, subs);
    atomic_store(&tr->sound_type, sound);
    atomic_store(&tr->volume, volume);
}

JNIEXPORT jint JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeCycleBeatState(JNIEnv *env, jobject thiz,
                                                         jint track, jint beat) {
    (void)env;
    (void)thiz;
    if (track < 0 || track >= NUM_TRACKS || beat < 0 || beat >= MAX_SUBS)
        return BEAT_NORMAL;

    int cur = atomic_load(&app.tracks[track].beat_states[beat]);
    int next = (cur + 1) % BEAT_STATE_COUNT;
    atomic_store(&app.tracks[track].beat_states[beat], next);
    return next;
}

JNIEXPORT void JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeSetVoiceOptions(JNIEnv *env, jobject thiz,
                                                          jboolean enabled, jboolean and_enabled,
                                                          jint volume) {
    (void)env;
    (void)thiz;
    if (volume < 0) volume = 0;
    if (volume > 150) volume = 150;
    atomic_store(&app.voice_enabled, enabled == JNI_TRUE);
    atomic_store(&app.voice_and_enabled, and_enabled == JNI_TRUE);
    atomic_store(&app.voice_volume, volume);
}

JNIEXPORT void JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeSetTraining(JNIEnv *env, jobject thiz,
                                                      jboolean enabled, jint target_bpm,
                                                      jint step_bpm, jint bars) {
    (void)env;
    (void)thiz;
    atomic_store(&app.training_enabled, enabled == JNI_TRUE);
    atomic_store(&app.training_target_bpm, target_bpm);
    atomic_store(&app.training_step_bpm, step_bpm);
    atomic_store(&app.training_bars, bars < 1 ? 1 : bars);
    app.training_bar_counter = 0;
}

JNIEXPORT void JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeLoadVoiceSample(JNIEnv *env, jobject thiz,
                                                          jint index, jshortArray pcm_data) {
    (void)thiz;
    if (index < 0 || index > MAX_SUBS)
        return;

    bool was_running = atomic_load(&app.running);
    if (was_running) {
        for (int t = 0; t < NUM_TRACKS; t++) {
            app.tracks[t].active_voice = NULL;
        }
    }

    VoiceClip *target = (index == MAX_SUBS) ? &app.word_e : &app.numbers[index];
    int16_t *old_ptr = target->samples;
    target->samples = NULL;
    target->length = 0;
    free(old_ptr);

    if (!pcm_data)
        return;

    jsize len = (*env)->GetArrayLength(env, pcm_data);
    if (len <= 0)
        return;

    int16_t *buf = (int16_t *)malloc((size_t)len * sizeof(int16_t));
    if (!buf)
        return;

    (*env)->GetShortArrayRegion(env, pcm_data, 0, len, buf);

    int trimmed = (int)len;
    while (trimmed > 0 && abs(buf[trimmed - 1]) < 300) {
        trimmed--;
    }

    target->samples = buf;
    target->length = trimmed;
}

JNIEXPORT void JNICALL
Java_com_ptagliav_polym_PolymEngine_nativeGetVisualState(JNIEnv *env, jobject thiz,
jfloatArray out_state) {
(void)thiz;
if (!out_state)
return;
jsize len = (*env)->GetArrayLength(env, out_state);
if (len < 2 + NUM_TRACKS * 19)
return;
float buf[2 + NUM_TRACKS * 19];
int bpm = atomic_load(&app.bpm);
if (bpm < 1) bpm = 1;
int master_subs = atomic_load(&app.tracks[0].subdivisions);
if (master_subs < 1) master_subs = 1;
uint64_t cycle_samples = (uint64_t)llround((((double)SAMPLE_RATE * 60.0) / (double)bpm) * (double)master_subs);
if (cycle_samples < 1) cycle_samples = 1;
float progress = 0.0f;
if (atomic_load(&app.running)) {
progress = (float)((double)app.cycle_pos / (double)cycle_samples);
if (progress < 0.0f) progress = 0.0f;
if (progress > 1.0f) progress = 1.0f;
}
buf[0] = progress;
buf[1] = (float)bpm;
for (int t = 0; t < NUM_TRACKS; t++) {
int off = 2 + t * 19;
Track *tr = &app.tracks[t];
buf[off + 0] = atomic_load(&tr->enabled) ? 1.0f : 0.0f;
buf[off + 1] = (float)atomic_load(&tr->subdivisions);
buf[off + 2] = (float)atomic_load(&tr->current_beat);
for (int b = 0; b < MAX_SUBS; b++) {
buf[off + 3 + b] = (float)atomic_load(&tr->beat_states[b]);
}
}
(*env)->SetFloatArrayRegion(env, out_state, 0, 2 + NUM_TRACKS * 19, buf);
}
