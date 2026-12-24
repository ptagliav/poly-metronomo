#include "app.h"
#include <gdk/gdkkeysyms.h>
#include <stdio.h>

static GtkWidget *main_window = NULL;
static GtkWidget *btn_start_global = NULL;
static GtkWidget *left_menu_panel = NULL;
static GtkWidget *spin_bpm_global = NULL;
static GtkWidget *btn_settings_global = NULL;
static GtkWidget *btn_tap_global = NULL;
static GtkWidget *chk_voice_global = NULL;
static GtkWidget *sw_circ_global = NULL;
static GtkWidget *chk_tracks_global[NUM_TRACKS] = {NULL};

static GtkWidget *lbl_circ_global = NULL;
static GtkWidget *lbl_trn_global = NULL;
static GtkWidget *lbl_target_global = NULL;
static GtkWidget *lbl_step_global = NULL;
static GtkWidget *lbl_bars_global = NULL;
static GtkWidget *lbl_ui_lang_global = NULL;
static GtkWidget *lbl_voice_lang_global = NULL;
static GtkWidget *lbl_gender_global = NULL;
static GtkWidget *combo_gender_global = NULL;
static GtkWidget *chk_and_global = NULL;
static GtkWidget *lbl_vol_global[NUM_TRACKS] = {NULL};
static GtkWidget *lbl_vvol_global = NULL;

static void update_ui_language(void) {
    bool is_en = (atomic_load(&app.ui_lang) == LANG_EN);

    if (main_window) {
        gtk_window_set_title(GTK_WINDOW(main_window),
                             is_en ? "Polym - Vocal Polymetronome" : "Polym - Polimetronomo Vocale");
    }
    if (btn_settings_global) {
        gtk_button_set_label(GTK_BUTTON(btn_settings_global), is_en ? "Settings [I]" : "Impostazioni [I]");
    }
    if (btn_tap_global) {
        gtk_button_set_label(GTK_BUTTON(btn_tap_global), "Tap [T]");
        gtk_widget_set_tooltip_text(btn_tap_global, is_en ? "Click in rhythm or press [T] to detect BPM"
                                                          : "Clicca a tempo o premi [T] per rilevare i BPM");
    }
    if (btn_start_global) {
        gtk_widget_set_tooltip_text(btn_start_global, is_en ? "Start / Stop [Space]" : "Avvia / Ferma [Spazio]");
    }
    if (chk_voice_global) {
        gtk_button_set_label(GTK_BUTTON(chk_voice_global), is_en ? "Voice [V]" : "Voce [V]");
    }
    if (left_menu_panel) {
        gtk_frame_set_label(GTK_FRAME(left_menu_panel), is_en ? "Settings Menu" : "Menu Impostazioni");
    }
    if (lbl_circ_global) {
        gtk_label_set_text(GTK_LABEL(lbl_circ_global), is_en ? "Circular View [C]:" : "Vista Circolare [C]:");
    }
    if (lbl_trn_global) {
        gtk_label_set_text(GTK_LABEL(lbl_trn_global), "Training:");
    }
    if (lbl_target_global) {
        gtk_label_set_text(GTK_LABEL(lbl_target_global), is_en ? "Target BPM:" : "BPM Target:");
    }
    if (lbl_step_global) {
        gtk_label_set_text(GTK_LABEL(lbl_step_global), is_en ? "Increment (+):" : "Incremento (+):");
    }
    if (lbl_bars_global) {
        gtk_label_set_text(GTK_LABEL(lbl_bars_global), is_en ? "Every N cycles:" : "Ogni N cicli:");
    }
    if (lbl_ui_lang_global) {
        gtk_label_set_text(GTK_LABEL(lbl_ui_lang_global), is_en ? "UI Language:" : "Lingua Interfaccia:");
    }
    if (lbl_voice_lang_global) {
        gtk_label_set_text(GTK_LABEL(lbl_voice_lang_global), is_en ? "Voice Language:" : "Lingua Voce:");
    }
    if (lbl_gender_global) {
        gtk_label_set_text(GTK_LABEL(lbl_gender_global), is_en ? "Voice Timbre:" : "Timbro Voce:");
    }
    if (combo_gender_global) {
        int active_g = gtk_combo_box_get_active(GTK_COMBO_BOX(combo_gender_global));
        gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(combo_gender_global));
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_gender_global), is_en ? "Male" : "Maschile");
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_gender_global), is_en ? "Female" : "Femminile");
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo_gender_global), active_g >= 0 ? active_g : 0);
    }
    if (chk_and_global) {
        gtk_button_set_label(GTK_BUTTON(chk_and_global), is_en ? "Eighths ('e' / 'and')" : "Ottavi ('e' / 'and')");
    }

    for (int i = 0; i < NUM_TRACKS; i++) {
        if (chk_tracks_global[i]) {
            char label[48];
            if (i == 0) {
                snprintf(label, sizeof(label), is_en ? "Track 1 (Voice)" : "Traccia 1 (Voce) [1]");
            } else {
                snprintf(label, sizeof(label), is_en ? "Track %d [%d]" : "Traccia %d [%d]", i + 1, i + 1);
            }
            gtk_button_set_label(GTK_BUTTON(chk_tracks_global[i]), label);
        }
        if (lbl_vol_global[i]) {
            gtk_label_set_text(GTK_LABEL(lbl_vol_global[i]), is_en ? "Click Volume:" : "Volume Click:");
        }
    }
    if (lbl_vvol_global) {
        gtk_label_set_text(GTK_LABEL(lbl_vvol_global), is_en ? "Voice Volume:" : "Volume Voce:");
    }
    if (app.drawing_area) {
        gtk_widget_queue_draw(app.drawing_area);
    }
}

static void apply_custom_css(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    const char *css =
        "button.btn-stopped { background-image: none; background-color: #f4a6a6; color: #1a1a1a; font-weight: bold; }"
        "button.btn-stopped:hover { background-color: #f08e8e; }"
        "button.btn-running { background-image: none; background-color: #a6f4b8; color: #1a1a1a; font-weight: bold; }"
        "button.btn-running:hover { background-color: #8eeea4; }";

    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}

static void update_start_button_style(bool running) {
    if (!btn_start_global)
        return;
    GtkStyleContext *ctx = gtk_widget_get_style_context(btn_start_global);
    if (running) {
        gtk_style_context_remove_class(ctx, "btn-stopped");
        gtk_style_context_add_class(ctx, "btn-running");
        gtk_button_set_label(GTK_BUTTON(btn_start_global), "Stop");
    } else {
        gtk_style_context_remove_class(ctx, "btn-running");
        gtk_style_context_add_class(ctx, "btn-stopped");
        gtk_button_set_label(GTK_BUTTON(btn_start_global), "Start");
    }
}

static gboolean on_ui_refresh(gpointer data) {
    (void)data;
    if (spin_bpm_global && GTK_IS_SPIN_BUTTON(spin_bpm_global)) {
        int cur_atomic_bpm = atomic_load(&app.bpm);
        int cur_spin_bpm = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_bpm_global));
        if (cur_atomic_bpm != cur_spin_bpm) {
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_bpm_global), cur_atomic_bpm);
        }
    }
    if (app.drawing_area && GTK_IS_WIDGET(app.drawing_area)) {
        gtk_widget_queue_draw(app.drawing_area);
    }
    return G_SOURCE_CONTINUE;
}

static void start_audio(void) {
    app.cycle_pos = 0;
    app.training_bar_counter = 0;
    for (int i = 0; i < NUM_TRACKS; i++) {
        app.tracks[i].click_samples_left = 0;
        app.tracks[i].active_voice = NULL;
        atomic_store(&app.tracks[i].current_beat, -1);
    }
    atomic_store(&app.running, true);
    audio_start();
}

static void stop_audio(void) {
    atomic_store(&app.running, false);
    audio_stop();
}

static void on_toggle_settings_clicked(GtkToggleButton *btn, gpointer data) {
    (void)data;
    if (left_menu_panel) {
        gtk_widget_set_visible(left_menu_panel, gtk_toggle_button_get_active(btn));
    }
}

static void on_start_stop_clicked(GtkToggleButton *btn, gpointer data) {
    (void)data;
    bool active = gtk_toggle_button_get_active(btn);
    update_start_button_style(active);
    if (active)
        start_audio();
    else
        stop_audio();
}

static void trigger_tap_tempo(void) {
    static gint64 tap_times[5] = {0};
    static int tap_count = 0;

    gint64 now = g_get_monotonic_time();

    if (tap_count > 0 && (now - tap_times[tap_count - 1]) > 2000000) {
        tap_count = 0;
    }

    if (tap_count < 5) {
        tap_times[tap_count++] = now;
    } else {
        for (int i = 1; i < 5; i++)
            tap_times[i - 1] = tap_times[i];
        tap_times[4] = now;
    }

    if (tap_count >= 2) {
        gint64 total_delta = tap_times[tap_count - 1] - tap_times[0];
        double avg_sec = (double)total_delta / (double)(tap_count - 1) / 1000000.0;
        if (avg_sec > 0.0) {
            int new_bpm = (int)(60.0 / avg_sec + 0.5);
            if (new_bpm < 20)
                new_bpm = 20;
            if (new_bpm > 300)
                new_bpm = 300;
            atomic_store(&app.bpm, new_bpm);
            if (spin_bpm_global) {
                gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_bpm_global), new_bpm);
            }
        }
    }
}

static void on_tap_tempo_clicked(GtkButton *btn, gpointer data) {
    (void)btn;
    (void)data;
    trigger_tap_tempo();
}

static gboolean on_circular_view_switched(GtkSwitch *sw, gboolean state, gpointer data) {
    (void)sw;
    (void)data;
    atomic_store(&app.circular_view, state);
    if (app.drawing_area)
        gtk_widget_queue_draw(app.drawing_area);
    return FALSE;
}

static gboolean on_training_switched(GtkSwitch *sw, gboolean state, gpointer data) {
    (void)sw;
    (void)data;
    app.training_bar_counter = 0;
    atomic_store(&app.training_enabled, state);
    return FALSE;
}

static void on_training_target_changed(GtkSpinButton *spin, gpointer data) {
    (void)data;
    atomic_store(&app.training_target_bpm, gtk_spin_button_get_value_as_int(spin));
}

static void on_training_step_changed(GtkSpinButton *spin, gpointer data) {
    (void)data;
    atomic_store(&app.training_step_bpm, gtk_spin_button_get_value_as_int(spin));
}

static void on_training_bars_changed(GtkSpinButton *spin, gpointer data) {
    (void)data;
    atomic_store(&app.training_bars, gtk_spin_button_get_value_as_int(spin));
}

static void on_ui_lang_changed(GtkComboBox *combo, gpointer data) {
    (void)data;
    int val = gtk_combo_box_get_active(combo);
    if (val < 0)
        return;
    atomic_store(&app.ui_lang, val);
    update_ui_language();
}
static void on_voice_profile_changed(GtkComboBox *combo, gpointer data) {
    int type = GPOINTER_TO_INT(data);
    int val = gtk_combo_box_get_active(combo);
    if (val < 0)
        return;
    if (type == 0) {
        atomic_store(&app.voice_lang, val);
    } else {
        atomic_store(&app.voice_gender, val);
    }
    bool was_running = atomic_load(&app.running);
    if (was_running)
        stop_audio();
    reload_voices();
    if (was_running)
        start_audio();
}
static void on_bpm_changed(GtkSpinButton *spin, gpointer data) {
    (void)data;
    atomic_store(&app.bpm, gtk_spin_button_get_value_as_int(spin));
}
static void on_voice_toggled(GtkToggleButton *btn, gpointer data) {
    (void)data;
    atomic_store(&app.voice_enabled, gtk_toggle_button_get_active(btn));
}
static void on_and_toggled(GtkToggleButton *btn, gpointer data) {
    (void)data;
    atomic_store(&app.voice_and_enabled, gtk_toggle_button_get_active(btn));
}
static void on_sub_changed(GtkSpinButton *spin, gpointer data) {
    atomic_store(&app.tracks[GPOINTER_TO_INT(data)].subdivisions, gtk_spin_button_get_value_as_int(spin));
}
static void on_track_toggled(GtkToggleButton *check, gpointer data) {
    atomic_store(&app.tracks[GPOINTER_TO_INT(data)].enabled, gtk_toggle_button_get_active(check));
    if (app.drawing_area)
        gtk_widget_queue_draw(app.drawing_area);
}
static void on_track_sound_changed(GtkComboBox *combo, gpointer data) {
    int track_idx = GPOINTER_TO_INT(data);
    atomic_store(&app.tracks[track_idx].sound_type, gtk_combo_box_get_active(combo));
}
static void on_track_vol_changed(GtkRange *range, gpointer data) {
    atomic_store(&app.tracks[GPOINTER_TO_INT(data)].volume, (int)gtk_range_get_value(range));
}
static void on_voice_vol_changed(GtkRange *range, gpointer data) {
    (void)data;
    atomic_store(&app.voice_volume, (int)gtk_range_get_value(range));
}
static void adjust_bpm_by(int delta) {
    int cur = atomic_load(&app.bpm);
    int next = cur + delta;
    if (next < 20)
        next = 20;
    if (next > 300)
        next = 300;
    atomic_store(&app.bpm, next);
    if (spin_bpm_global) {
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_bpm_global), next);
    }
}
static gboolean on_window_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)data;
    GtkWidget *focused = gtk_window_get_focus(GTK_WINDOW(widget));
    if (focused && GTK_IS_ENTRY(focused)) {
        if (event->keyval == GDK_KEY_Escape) {
            gtk_window_set_focus(GTK_WINDOW(widget), NULL);
            return TRUE;
        }
        return FALSE;
    }
    int step = (event->state & GDK_SHIFT_MASK) ? 5 : 1;
    switch (event->keyval) {
    case GDK_KEY_space:
        if (btn_start_global) {
            bool cur = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(btn_start_global));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(btn_start_global), !cur);
        }
        return TRUE;
    case GDK_KEY_t:
    case GDK_KEY_T:
        trigger_tap_tempo();
        return TRUE;
    case GDK_KEY_Up:
    case GDK_KEY_plus:
    case GDK_KEY_KP_Add:
        adjust_bpm_by(step);
        return TRUE;
    case GDK_KEY_Down:
    case GDK_KEY_minus:
    case GDK_KEY_KP_Subtract:
        adjust_bpm_by(-step);
        return TRUE;
    case GDK_KEY_1:
    case GDK_KEY_KP_1:
        if (chk_tracks_global[0]) {
            bool cur = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(chk_tracks_global[0]));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk_tracks_global[0]), !cur);
        }
        return TRUE;
    case GDK_KEY_2:
    case GDK_KEY_KP_2:
        if (chk_tracks_global[1]) {
            bool cur = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(chk_tracks_global[1]));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk_tracks_global[1]), !cur);
        }
        return TRUE;
    case GDK_KEY_3:
    case GDK_KEY_KP_3:
        if (chk_tracks_global[2]) {
            bool cur = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(chk_tracks_global[2]));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk_tracks_global[2]), !cur);
        }
        return TRUE;
    case GDK_KEY_4:
    case GDK_KEY_KP_4:
        if (chk_tracks_global[3]) {
            bool cur = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(chk_tracks_global[3]));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk_tracks_global[3]), !cur);
        }
        return TRUE;
    case GDK_KEY_v:
    case GDK_KEY_V:
        if (chk_voice_global) {
            bool cur = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(chk_voice_global));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk_voice_global), !cur);
        }
        return TRUE;
    case GDK_KEY_c:
    case GDK_KEY_C:
        if (sw_circ_global) {
            bool cur = gtk_switch_get_active(GTK_SWITCH(sw_circ_global));
            gtk_switch_set_active(GTK_SWITCH(sw_circ_global), !cur);
        }
        return TRUE;
    case GDK_KEY_i:
    case GDK_KEY_I:
        if (btn_settings_global) {
            bool cur = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(btn_settings_global));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(btn_settings_global), !cur);
        }
        return TRUE;
    default:
        return FALSE;
    }
}
static void on_window_destroy(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    stop_audio();
    save_config();
    free_voices();
}
static GtkWidget *build_left_menu(void) {
    GtkWidget *frame = gtk_frame_new("Menu Impostazioni");
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 7);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);
    gtk_widget_set_size_request(box, 195, -1);
    gtk_container_add(GTK_CONTAINER(frame), box);
    /* Switch Vista Circolare */
    GtkWidget *circ_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    lbl_circ_global = gtk_label_new("Vista Circolare [C]:");
    gtk_widget_set_halign(lbl_circ_global, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(circ_box), lbl_circ_global, TRUE, TRUE, 0);
    sw_circ_global = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(sw_circ_global), atomic_load(&app.circular_view));
    g_signal_connect(sw_circ_global, "state-set", G_CALLBACK(on_circular_view_switched), NULL);
    gtk_box_pack_end(GTK_BOX(circ_box), sw_circ_global, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), circ_box, FALSE, FALSE, 1);
    /* Lingua Interfaccia (UI) */
    lbl_ui_lang_global = gtk_label_new("Lingua Interfaccia:");
    gtk_widget_set_halign(lbl_ui_lang_global, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box), lbl_ui_lang_global, FALSE, FALSE, 0);
    GtkWidget *combo_ui_lang = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_ui_lang), "Italiano (IT)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_ui_lang), "English (EN)");
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_ui_lang), atomic_load(&app.ui_lang));
    g_signal_connect(combo_ui_lang, "changed", G_CALLBACK(on_ui_lang_changed), NULL);
    gtk_box_pack_start(GTK_BOX(box), combo_ui_lang, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);
    /* === SEZIONE TRAINING === */
    GtkWidget *trn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    lbl_trn_global = gtk_label_new("Training:");
    gtk_widget_set_halign(lbl_trn_global, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(trn_box), lbl_trn_global, TRUE, TRUE, 0);
    GtkWidget *sw_trn = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(sw_trn), atomic_load(&app.training_enabled));
    g_signal_connect(sw_trn, "state-set", G_CALLBACK(on_training_switched), NULL);
    gtk_box_pack_end(GTK_BOX(trn_box), sw_trn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), trn_box, FALSE, FALSE, 1);
    GtkWidget *row_target = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    lbl_target_global = gtk_label_new("BPM Target:");
    gtk_widget_set_halign(lbl_target_global, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(row_target), lbl_target_global, TRUE, TRUE, 0);
    GtkWidget *spin_target = gtk_spin_button_new_with_range(20, 300, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_target), atomic_load(&app.training_target_bpm));
    g_signal_connect(spin_target, "value-changed", G_CALLBACK(on_training_target_changed), NULL);
    gtk_box_pack_end(GTK_BOX(row_target), spin_target, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), row_target, FALSE, FALSE, 0);
    GtkWidget *row_step = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    lbl_step_global = gtk_label_new("Incremento (+):");
    gtk_widget_set_halign(lbl_step_global, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(row_step), lbl_step_global, TRUE, TRUE, 0);
    GtkWidget *spin_step = gtk_spin_button_new_with_range(1, 50, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_step), atomic_load(&app.training_step_bpm));
    g_signal_connect(spin_step, "value-changed", G_CALLBACK(on_training_step_changed), NULL);
    gtk_box_pack_end(GTK_BOX(row_step), spin_step, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), row_step, FALSE, FALSE, 0);
    GtkWidget *row_bars = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    lbl_bars_global = gtk_label_new("Ogni N cicli:");
    gtk_widget_set_halign(lbl_bars_global, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(row_bars), lbl_bars_global, TRUE, TRUE, 0);
    GtkWidget *spin_bars = gtk_spin_button_new_with_range(1, 64, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_bars), atomic_load(&app.training_bars));
    g_signal_connect(spin_bars, "value-changed", G_CALLBACK(on_training_bars_changed), NULL);
    gtk_box_pack_end(GTK_BOX(row_bars), spin_bars, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), row_bars, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);
    /* === IMPOSTAZIONI VOCE === */
    lbl_voice_lang_global = gtk_label_new("Lingua Voce:");
    gtk_widget_set_halign(lbl_voice_lang_global, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box), lbl_voice_lang_global, FALSE, FALSE, 0);
    GtkWidget *combo_voice_lang = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_voice_lang), "Italiano (IT)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_voice_lang), "English (EN)");
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_voice_lang), atomic_load(&app.voice_lang));
    g_signal_connect(combo_voice_lang, "changed", G_CALLBACK(on_voice_profile_changed), GINT_TO_POINTER(0));
    gtk_box_pack_start(GTK_BOX(box), combo_voice_lang, FALSE, FALSE, 0);
    lbl_gender_global = gtk_label_new("Timbro Voce:");
    gtk_widget_set_halign(lbl_gender_global, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box), lbl_gender_global, FALSE, FALSE, 0);
    combo_gender_global = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_gender_global), "Maschile");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_gender_global), "Femminile");
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_gender_global), atomic_load(&app.voice_gender));
    g_signal_connect(combo_gender_global, "changed", G_CALLBACK(on_voice_profile_changed), GINT_TO_POINTER(1));
    gtk_box_pack_start(GTK_BOX(box), combo_gender_global, FALSE, FALSE, 0);
    chk_and_global = gtk_check_button_new_with_label("Ottavi ('e' / 'and')");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk_and_global), atomic_load(&app.voice_and_enabled));
    g_signal_connect(chk_and_global, "toggled", G_CALLBACK(on_and_toggled), NULL);
    gtk_box_pack_start(GTK_BOX(box), chk_and_global, FALSE, FALSE, 4);
    return frame;
}
static GtkWidget *build_tracks_panel(void) {
    GtkWidget *tracks_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(tracks_box), TRUE);
    const char *sound_names[SOUND_COUNT] = {"Beep (Sinusoide)", "Woodblock",      "Cowbell",
                                            "Hi-Hat / Click",   "Clave",          "Rimshot",
                                            "Tom / Bongo",      "Maraca / Shaker"};
    for (int i = 0; i < NUM_TRACKS; i++) {
        GtkWidget *t_frame = gtk_frame_new(NULL);
        gtk_box_pack_start(GTK_BOX(tracks_box), t_frame, TRUE, TRUE, 0);
        GtkWidget *t_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        gtk_container_set_border_width(GTK_CONTAINER(t_box), 8);
        gtk_container_add(GTK_CONTAINER(t_frame), t_box);
        GtkWidget *chk = gtk_check_button_new_with_label("");
        chk_tracks_global[i] = chk;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk), atomic_load(&app.tracks[i].enabled));
        g_signal_connect(chk, "toggled", G_CALLBACK(on_track_toggled), GINT_TO_POINTER(i));
        gtk_box_pack_start(GTK_BOX(t_box), chk, FALSE, FALSE, 0);
        GtkWidget *spin_sub = gtk_spin_button_new_with_range(1, 16, 1);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_sub), atomic_load(&app.tracks[i].subdivisions));
        g_signal_connect(spin_sub, "value-changed", G_CALLBACK(on_sub_changed), GINT_TO_POINTER(i));
        gtk_box_pack_start(GTK_BOX(t_box), spin_sub, FALSE, FALSE, 0);
        GtkWidget *combo_sound = gtk_combo_box_text_new();
        for (int s = 0; s < SOUND_COUNT; s++) {
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_sound), sound_names[s]);
        }
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo_sound), atomic_load(&app.tracks[i].sound_type));
        g_signal_connect(combo_sound, "changed", G_CALLBACK(on_track_sound_changed), GINT_TO_POINTER(i));
        gtk_box_pack_start(GTK_BOX(t_box), combo_sound, FALSE, FALSE, 0);
        lbl_vol_global[i] = gtk_label_new("Volume Click:");
        gtk_widget_set_halign(lbl_vol_global[i], GTK_ALIGN_START);
        gtk_box_pack_start(GTK_BOX(t_box), lbl_vol_global[i], FALSE, FALSE, 0);
        GtkWidget *scale_vol = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
        gtk_scale_set_value_pos(GTK_SCALE(scale_vol), GTK_POS_RIGHT);
        gtk_range_set_value(GTK_RANGE(scale_vol), atomic_load(&app.tracks[i].volume));
        g_signal_connect(scale_vol, "value-changed", G_CALLBACK(on_track_vol_changed), GINT_TO_POINTER(i));
        gtk_box_pack_start(GTK_BOX(t_box), scale_vol, FALSE, FALSE, 0);
        if (i == 0) {
            lbl_vvol_global = gtk_label_new("Volume Voce:");
            gtk_widget_set_halign(lbl_vvol_global, GTK_ALIGN_START);
            gtk_box_pack_start(GTK_BOX(t_box), lbl_vvol_global, FALSE, FALSE, 0);
            GtkWidget *scale_vvol = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
            gtk_scale_set_value_pos(GTK_SCALE(scale_vvol), GTK_POS_RIGHT);
            gtk_range_set_value(GTK_RANGE(scale_vvol), atomic_load(&app.voice_volume));
            g_signal_connect(scale_vvol, "value-changed", G_CALLBACK(on_voice_vol_changed), NULL);
            gtk_box_pack_start(GTK_BOX(t_box), scale_vvol, FALSE, FALSE, 0);
        }
    }
    return tracks_box;
}
void activate_ui(GtkApplication *gtk_app, gpointer user_data) {
    (void)user_data;
    apply_custom_css();
    main_window = gtk_application_window_new(gtk_app);
    gtk_window_set_icon_name(GTK_WINDOW(main_window), "polym");
    gtk_window_set_default_size(GTK_WINDOW(main_window), 960, 680);
    g_signal_connect(main_window, "destroy", G_CALLBACK(on_window_destroy), NULL);
    g_signal_connect(main_window, "key-press-event", G_CALLBACK(on_window_key_press), NULL);
    GtkWidget *root_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(root_vbox), 12);
    gtk_container_add(GTK_CONTAINER(main_window), root_vbox);
    GtkWidget *top_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(root_vbox), top_box, FALSE, FALSE, 0);
    btn_settings_global = gtk_toggle_button_new_with_label("Impostazioni [I]");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(btn_settings_global), TRUE);
    g_signal_connect(btn_settings_global, "toggled", G_CALLBACK(on_toggle_settings_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(top_box), btn_settings_global, FALSE, FALSE, 0);
    btn_start_global = gtk_toggle_button_new_with_label("Start");
    gtk_widget_set_size_request(btn_start_global, 100, 36);
    update_start_button_style(false);
    g_signal_connect(btn_start_global, "toggled", G_CALLBACK(on_start_stop_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(top_box), btn_start_global, FALSE, FALSE, 0);
    GtkWidget *lbl_bpm = gtk_label_new("BPM [↑/↓]:");
    gtk_box_pack_start(GTK_BOX(top_box), lbl_bpm, FALSE, FALSE, 4);
    spin_bpm_global = gtk_spin_button_new_with_range(20, 300, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_bpm_global), atomic_load(&app.bpm));
    g_signal_connect(spin_bpm_global, "value-changed", G_CALLBACK(on_bpm_changed), NULL);
    gtk_box_pack_start(GTK_BOX(top_box), spin_bpm_global, FALSE, FALSE, 0);
    btn_tap_global = gtk_button_new_with_label("Tap [T]");
    g_signal_connect(btn_tap_global, "clicked", G_CALLBACK(on_tap_tempo_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(top_box), btn_tap_global, FALSE, FALSE, 0);
    chk_voice_global = gtk_check_button_new_with_label("Voce [V]");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk_voice_global), atomic_load(&app.voice_enabled));
    g_signal_connect(chk_voice_global, "toggled", G_CALLBACK(on_voice_toggled), NULL);
    gtk_box_pack_start(GTK_BOX(top_box), chk_voice_global, FALSE, FALSE, 8);
    GtkWidget *body_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_pack_start(GTK_BOX(root_vbox), body_hbox, TRUE, TRUE, 0);
    left_menu_panel = build_left_menu();
    gtk_box_pack_start(GTK_BOX(body_hbox), left_menu_panel, FALSE, FALSE, 0);
    GtkWidget *right_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_box_pack_start(GTK_BOX(body_hbox), right_vbox, TRUE, TRUE, 0);
    app.drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(app.drawing_area, -1, 300);
    gtk_widget_add_events(app.drawing_area, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(app.drawing_area, "draw", G_CALLBACK(on_draw_visualizer), NULL);
    g_signal_connect(app.drawing_area, "button-press-event", G_CALLBACK(on_visualizer_button_press), NULL);
    gtk_box_pack_start(GTK_BOX(right_vbox), app.drawing_area, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(right_vbox), build_tracks_panel(), FALSE, FALSE, 0);
    update_ui_language();
    g_timeout_add(16, on_ui_refresh, NULL);
    gtk_widget_show_all(main_window);
    gtk_widget_grab_focus(app.drawing_area);
}
