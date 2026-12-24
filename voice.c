#include "app.h"
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#define POPEN(cmd) _popen((cmd), "rb")
#define PCLOSE(fp) _pclose(fp)
#define NULL_DEV "NUL"
#else
#define POPEN(cmd) popen((cmd), "r")
#define PCLOSE(fp) pclose(fp)
#define NULL_DEV "/dev/null"
#endif

static const char *ITALIAN_NUMS[MAX_SUBS] = {"uno",     "due",         "tre",      "quattro", "cinque", "sei",
                                             "sette",   "otto",        "nove",     "dieci",   "undici", "dodici",
                                             "tredici", "quattordici", "quindici", "sedici"};

static const char *ENGLISH_NUMS[MAX_SUBS] = {"one",      "two",      "three",   "four",   "five",   "six",
                                             "seven",    "eight",    "nine",    "ten",    "eleven", "twelve",
                                             "thirteen", "fourteen", "fifteen", "sixteen"};

static VoiceClip synthesize_word(const char *word, const char *voice_arg) {
    VoiceClip clip = {NULL, 0};
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "espeak-ng -v %s -s 230 -a 180 --stdout \"%s\" 2>%s", voice_arg, word, NULL_DEV);

    FILE *fp = POPEN(cmd);
    if (!fp)
        return clip;

    uint8_t header[44];
    if (fread(header, 1, 44, fp) < 44) {
        PCLOSE(fp);
        return clip;
    }

    int capacity = SAMPLE_RATE;
    clip.samples = malloc(capacity * sizeof(int16_t));
    int16_t raw;
    int count = 0;

    while (fread(&raw, sizeof(int16_t), 1, fp) == 1) {
        if (count + 2 >= capacity) {
            capacity *= 2;
            clip.samples = realloc(clip.samples, capacity * sizeof(int16_t));
        }
        clip.samples[count++] = raw;
        clip.samples[count++] = raw;
    }
    PCLOSE(fp);

    while (count > 0 && abs(clip.samples[count - 1]) < 300) {
        count--;
    }
    clip.length = count;
    return clip;
}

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
    free_voices();

    int lang = atomic_load(&app.voice_lang);
    int gender = atomic_load(&app.voice_gender);

    const char *voice_arg;
    if (lang == LANG_EN) {
        voice_arg = (gender == GENDER_FEMALE) ? "en+f3" : "en";
    } else {
        voice_arg = (gender == GENDER_FEMALE) ? "it+f3" : "it";
    }

    const char **num_list = (lang == LANG_EN) ? ENGLISH_NUMS : ITALIAN_NUMS;
    const char *and_word = (lang == LANG_EN) ? "and" : "e";

    for (int i = 0; i < MAX_SUBS; i++) {
        app.numbers[i] = synthesize_word(num_list[i], voice_arg);
    }
    app.word_e = synthesize_word(and_word, voice_arg);
}
