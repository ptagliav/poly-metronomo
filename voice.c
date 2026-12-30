#include "app.h"
#include <espeak-ng/speak_lib.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *ITALIAN_NUMS[MAX_SUBS] = {
    "uno",     "due",         "tre",      "quattro", "cinque", "sei",
    "sette",   "otto",        "nove",     "dieci",   "undici", "dodici",
    "tredici", "quattordici", "quindici", "sedici"};

static const char *ENGLISH_NUMS[MAX_SUBS] = {
    "one",      "two",      "three",   "four",   "five",   "six",
    "seven",    "eight",    "nine",    "ten",    "eleven", "twelve",
    "thirteen", "fourteen", "fifteen", "sixteen"};

typedef struct {
  int16_t *samples;
  int count;
  int capacity;
} SynthBuffer;

static SynthBuffer current_buf = {NULL, 0, 0};
static bool espeak_ready = false;

static int synth_callback(short *wav, int numsamples, espeak_EVENT *events) {
  (void)events;
  if (!wav || numsamples <= 0)
    return 0;

  int needed = current_buf.count + (numsamples * 2);
  if (needed >= current_buf.capacity) {
    while (current_buf.capacity <= needed) {
      current_buf.capacity =
          (current_buf.capacity == 0) ? SAMPLE_RATE : current_buf.capacity * 2;
    }
    int16_t *tmp =
        realloc(current_buf.samples, current_buf.capacity * sizeof(int16_t));
    if (!tmp)
      return 1;
    current_buf.samples = tmp;
  }

  for (int i = 0; i < numsamples; i++) {
    current_buf.samples[current_buf.count++] = wav[i];
    current_buf.samples[current_buf.count++] = wav[i];
  }
  return 0;
}

static bool ensure_espeak_init(void) {
  if (espeak_ready)
    return true;

  const char *data_path = getenv("ESPEAK_DATA_PATH");
  int res = espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 500, data_path, 0);
  if (res == EE_INTERNAL_ERROR)
    return false;

  espeak_SetSynthCallback(synth_callback);
  espeak_ready = true;
  return true;
}

static VoiceClip synthesize_word(const char *word) {
  VoiceClip clip = {NULL, 0};
  if (!ensure_espeak_init())
    return clip;

  current_buf.capacity = SAMPLE_RATE;
  current_buf.samples = malloc(current_buf.capacity * sizeof(int16_t));
  current_buf.count = 0;
  if (!current_buf.samples)
    return clip;

  espeak_SetParameter(espeakRATE, 230, 0);
  espeak_SetParameter(espeakVOLUME, 180, 0);

  espeak_Synth(word, strlen(word) + 1, 0, POS_CHARACTER, 0, espeakCHARS_UTF8,
               NULL, NULL);
  espeak_Synchronize();

  int count = current_buf.count;
  while (count > 0 && abs(current_buf.samples[count - 1]) < 300) {
    count--;
  }

  clip.samples = current_buf.samples;
  clip.length = count;

  current_buf.samples = NULL;
  current_buf.count = 0;
  current_buf.capacity = 0;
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
  if (!ensure_espeak_init())
    return;

  int lang = atomic_load(&app.voice_lang);
  int gender = atomic_load(&app.voice_gender);

  const char *voice_arg;
  if (lang == LANG_EN) {
    voice_arg = (gender == GENDER_FEMALE) ? "en+f3" : "en";
  } else {
    voice_arg = (gender == GENDER_FEMALE) ? "it+f3" : "it";
  }

  espeak_SetVoiceByName(voice_arg);

  const char **num_list = (lang == LANG_EN) ? ENGLISH_NUMS : ITALIAN_NUMS;
  const char *and_word = (lang == LANG_EN) ? "and" : "e";

  for (int i = 0; i < MAX_SUBS; i++) {
    app.numbers[i] = synthesize_word(num_list[i]);
  }
  app.word_e = synthesize_word(and_word);
}
