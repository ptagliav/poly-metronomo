#define MINIAUDIO_IMPLEMENTATION
#ifdef __ANDROID__
#include <android/log.h>
#define LOG_ERR(...) __android_log_print(ANDROID_LOG_ERROR, "PolymAudio", __VA_ARGS__)
#else
#define LOG_ERR(...) g_printerr(__VA_ARGS__)
#endif

#include "app.h"
#include "miniaudio.h"
#include <math.h>

static ma_device audio_device;
static bool device_initialized = false;

static double next_white_noise(Track *tr) {
    tr->noise_seed = tr->noise_seed * 1664525u + 1013904223u;
    return ((double)(tr->noise_seed >> 8) / 8388608.0) - 1.0;
}

static double render_track_sound(Track *tr) {
    if (tr->click_samples_left <= 0)
        return 0.0;

    int snd = atomic_load(&tr->sound_type);
    double progress = 1.0 - ((double)tr->click_samples_left / (double)tr->click_total_samples);
    double rem = (double)tr->click_samples_left / (double)tr->click_total_samples;
    double out = 0.0;

    switch (snd) {
    case SOUND_WOODBLOCK: {
        double env = pow(rem, 2.5);
        double freq = tr->current_freq * (1.0 + 0.45 * exp(-progress * 18.0));
        double norm_p = fmod(tr->click_phase / (2.0 * PI), 1.0);
        double tri = 4.0 * fabs(norm_p - 0.5) - 1.0;
        out = tri * env;
        tr->click_phase += (2.0 * PI * freq) / SAMPLE_RATE;
        break;
    }
    case SOUND_COWBELL: {
        double env = pow(rem, 1.8);
        double s1 = sin(tr->click_phase);
        double s2 = sin(tr->click_phase2);
        double raw = tanh((s1 + s2) * 1.4);
        out = raw * env * 0.85;
        tr->click_phase += (2.0 * PI * tr->current_freq) / SAMPLE_RATE;
        tr->click_phase2 += (2.0 * PI * (tr->current_freq * 1.48)) / SAMPLE_RATE;
        break;
    }
    case SOUND_HIHAT: {
        double env = pow(rem, 3.5);
        double white = next_white_noise(tr);
        double body = sin(tr->click_phase) * exp(-progress * 25.0) * 0.4;
        out = (white * 0.8 + body) * env;
        tr->click_phase += (2.0 * PI * tr->current_freq) / SAMPLE_RATE;
        break;
    }
    case SOUND_CLAVE: {
        double env = pow(rem, 2.2);
        double f1 = tr->current_freq * 2.2;
        double f2 = tr->current_freq * 3.45;
        double sig = sin(tr->click_phase) * 0.75 + sin(tr->click_phase2) * 0.35;
        out = sig * env;
        tr->click_phase += (2.0 * PI * f1) / SAMPLE_RATE;
        tr->click_phase2 += (2.0 * PI * f2) / SAMPLE_RATE;
        break;
    }
    case SOUND_RIMSHOT: {
        double tone_env = exp(-progress * 30.0);
        double noise_env = pow(rem, 2.8);
        double tone = tanh(sin(tr->click_phase) * 2.0) * tone_env;
        double noise = next_white_noise(tr) * noise_env * 0.65;
        out = (tone * 0.7 + noise);
        tr->click_phase += (2.0 * PI * (tr->current_freq * 0.75)) / SAMPLE_RATE;
        break;
    }
    case SOUND_TOM: {
        double env = pow(rem, 1.5);
        double pitch_drop = 1.0 + 0.65 * exp(-progress * 12.0);
        double freq = (tr->current_freq * 0.32) * pitch_drop;
        out = sin(tr->click_phase) * env * 1.25;
        tr->click_phase += (2.0 * PI * freq) / SAMPLE_RATE;
        break;
    }
    case SOUND_MARACA: {
        double attack = (progress < 0.25) ? (progress / 0.25) : 1.0;
        double decay = pow(rem, 2.0);
        double white = next_white_noise(tr);
        out = white * attack * decay * 0.9;
        break;
    }
    case SOUND_BEEP:
    default: {
        double env = rem * rem;
        out = sin(tr->click_phase) * env;
        tr->click_phase += (2.0 * PI * tr->current_freq) / SAMPLE_RATE;
        break;
    }
    }

    tr->click_samples_left--;
    return out;
}

static void generate_audio_block(int16_t *buffer, int frames) {
    if (!atomic_load(&app.running)) {
        for (int i = 0; i < frames; i++)
            buffer[i] = 0;
        return;
    }

    int bpm = atomic_load(&app.bpm);
    if (bpm < 1)
        bpm = 1;

    int master_subs = atomic_load(&app.tracks[0].subdivisions);
    if (master_subs < 1)
        master_subs = 1;

    uint64_t cycle_samples = (uint64_t)llround((((double)SAMPLE_RATE * 60.0) / (double)bpm) * (double)master_subs);
    if (cycle_samples < 1)
        cycle_samples = 1;

    bool voice_on = atomic_load(&app.voice_enabled);
    bool and_on = atomic_load(&app.voice_and_enabled);
    double voice_gain = atomic_load(&app.voice_volume) / 100.0;

    for (int i = 0; i < frames; i++) {
        double mixed_sample = 0.0;

        if (app.cycle_pos >= cycle_samples) {
            app.cycle_pos = 0;
        }
        uint64_t pos = app.cycle_pos;

        for (int t = 0; t < NUM_TRACKS; t++) {
            Track *tr = &app.tracks[t];
            if (!atomic_load(&tr->enabled)) {
                tr->active_voice = NULL;
                atomic_store(&tr->current_beat, -1);
                continue;
            }

            uint64_t subs = (uint64_t)atomic_load(&tr->subdivisions);
            if (subs < 1)
                subs = 1;

            uint64_t scaled = pos * subs;
            int new_beat = (int)(scaled / cycle_samples);
            uint64_t rem_in_beat = scaled % cycle_samples;

            int prev_beat = atomic_load(&tr->current_beat);

            if (new_beat != prev_beat || pos == 0) {
                atomic_store(&tr->current_beat, new_beat);

                int b_state = atomic_load(&tr->beat_states[new_beat]);
                tr->half_beat_triggered = false;

                if (b_state == BEAT_MUTE) {
                    tr->click_samples_left = 0;
                    tr->active_voice = NULL;
                } else {
                    int snd = atomic_load(&tr->sound_type);
                    double dur_sec = 0.045;
                    if (snd == SOUND_COWBELL)
                        dur_sec = 0.075;
                    else if (snd == SOUND_TOM)
                        dur_sec = 0.110;
                    else if (snd == SOUND_MARACA)
                        dur_sec = 0.060;
                    else if (snd == SOUND_HIHAT || snd == SOUND_CLAVE)
                        dur_sec = 0.035;

                    tr->click_total_samples = (int)(SAMPLE_RATE * dur_sec);
                    tr->click_samples_left = tr->click_total_samples;
                    tr->click_phase = 0.0;
                    tr->click_phase2 = 0.0;

                    switch (b_state) {
                    case BEAT_GHOST:
                        tr->current_freq = tr->base_freq * 0.88;
                        tr->current_gain_mult = 0.35;
                        break;
                    case BEAT_ACCENT:
                        tr->current_freq = tr->base_freq * 1.35;
                        tr->current_gain_mult = 1.25;
                        break;
                    case BEAT_STRONG:
                        tr->current_freq = tr->base_freq * 1.65;
                        tr->current_gain_mult = 1.60;
                        break;
                    case BEAT_NORMAL:
                    default:
                        tr->current_freq = tr->base_freq;
                        tr->current_gain_mult = 0.85;
                        break;
                    }

                    if (t == 0 && voice_on && new_beat < MAX_SUBS && app.numbers[new_beat].samples) {
                        tr->active_voice = &app.numbers[new_beat];
                        tr->voice_pos = 0;
                    }
                }
            }

            if (t == 0 && voice_on && and_on && !tr->half_beat_triggered && (rem_in_beat * 2 >= cycle_samples)) {
                tr->half_beat_triggered = true;
                if (new_beat >= 0 && new_beat < MAX_SUBS && atomic_load(&tr->beat_states[new_beat]) != BEAT_MUTE &&
                    app.word_e.samples) {
                    tr->active_voice = &app.word_e;
                    tr->voice_pos = 0;
                }
            }

            if (tr->click_samples_left > 0) {
                double tr_gain = atomic_load(&tr->volume) / 100.0;
                double base_click_vol = (t == 0 && voice_on) ? 0.25 : 0.42;
                mixed_sample += render_track_sound(tr) * base_click_vol * tr_gain * tr->current_gain_mult;
            }

            if (tr->active_voice && tr->voice_pos < tr->active_voice->length) {
                double v_sample = (double)tr->active_voice->samples[tr->voice_pos++] / 32768.0;
                mixed_sample += v_sample * voice_gain;
            }
        }

        app.cycle_pos++;
        if (app.cycle_pos >= cycle_samples) {
            app.cycle_pos = 0;

            if (atomic_load(&app.training_enabled)) {
                int target = atomic_load(&app.training_target_bpm);
                int step = atomic_load(&app.training_step_bpm);
                int bars_req = atomic_load(&app.training_bars);
                if (bars_req < 1)
                    bars_req = 1;

                if (bpm < target && step > 0) {
                    app.training_bar_counter++;
                    if (app.training_bar_counter >= bars_req) {
                        app.training_bar_counter = 0;
                        int next_bpm = bpm + step;
                        if (next_bpm > target)
                            next_bpm = target;
                        if (next_bpm > 300)
                            next_bpm = 300;
                        atomic_store(&app.bpm, next_bpm);
                        bpm = next_bpm;
                        cycle_samples =
                            (uint64_t)llround((((double)SAMPLE_RATE * 60.0) / (double)bpm) * (double)master_subs);
                        if (cycle_samples < 1)
                            cycle_samples = 1;
                    }
                }
            }
        }

        if (mixed_sample > 1.0)
            mixed_sample = 1.0;
        if (mixed_sample < -1.0)
            mixed_sample = -1.0;
        buffer[i] = (int16_t)(mixed_sample * 32767.0);
    }
}

static void data_callback(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 frameCount) {
    (void)pDevice;
    (void)pInput;
    generate_audio_block((int16_t *)pOutput, (int)frameCount);
}

bool audio_start(void) {
    if (device_initialized)
        return true;

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_s16;
    config.playback.channels = 1;
    config.sampleRate = SAMPLE_RATE;
    config.periodSizeInFrames = BUFFER_FRAMES;
    config.dataCallback = data_callback;
    if (ma_device_init(NULL, &config, &audio_device) != MA_SUCCESS) {
        LOG_ERR("Errore inizializzazione dispositivo audio\n");
        return false;
    }
    if (ma_device_start(&audio_device) != MA_SUCCESS) {
        ma_device_uninit(&audio_device);
        LOG_ERR("Errore avvio stream audio\n");
        return false;
    }
    device_initialized = true;
    return true;
}
void audio_stop(void) {
    if (device_initialized) {
        ma_device_uninit(&audio_device);
        device_initialized = false;
    }
}
