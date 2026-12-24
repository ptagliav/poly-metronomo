#include "app.h"
#include <math.h>
#include <stdio.h>

static void draw_beat_node(cairo_t *cr, double x, double y, Track *tr, int b_state, bool is_active) {
    if (b_state == BEAT_MUTE) {
        double radius = 10.0;
        cairo_arc(cr, x, y, radius, 0, 2 * PI);
        cairo_set_source_rgba(cr, 0.18, 0.19, 0.22, 0.95);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, tr->r, tr->g, tr->b, is_active ? 0.65 : 0.3);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.4);
        cairo_set_line_width(cr, 1.2);
        cairo_move_to(cr, x - 4.0, y - 4.0);
        cairo_line_to(cr, x + 4.0, y + 4.0);
        cairo_move_to(cr, x + 4.0, y - 4.0);
        cairo_line_to(cr, x - 4.0, y + 4.0);
        cairo_stroke(cr);
        return;
    }

    double radius = 10.0;
    double base_alpha = 0.30;
    if (b_state == BEAT_GHOST) {
        radius = 7.0;
        base_alpha = 0.20;
    } else if (b_state == BEAT_ACCENT) {
        radius = 13.0;
        base_alpha = 0.50;
    } else if (b_state == BEAT_STRONG) {
        radius = 15.5;
        base_alpha = 0.70;
    }

    if (is_active)
        radius += 4.0;

    cairo_arc(cr, x, y, radius, 0, 2 * PI);
    if (is_active) {
        cairo_set_source_rgb(cr, tr->r, tr->g, tr->b);
    } else {
        cairo_set_source_rgba(cr, tr->r, tr->g, tr->b, base_alpha);
    }
    cairo_fill_preserve(cr);

    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, is_active ? 0.95 : (b_state >= BEAT_ACCENT ? 0.6 : 0.25));
    cairo_set_line_width(cr, (b_state >= BEAT_ACCENT) ? 2.0 : 1.3);
    cairo_stroke(cr);

    if (b_state >= BEAT_ACCENT) {
        cairo_arc(cr, x, y, radius + 3.5, 0, 2 * PI);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, is_active ? 0.85 : 0.35);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);
    }

    if (b_state == BEAT_STRONG) {
        cairo_arc(cr, x, y, radius + 6.5, 0, 2 * PI);
        cairo_set_source_rgba(cr, tr->r, tr->g, tr->b, is_active ? 0.95 : 0.5);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);
    }
}

static void draw_circular_view(cairo_t *cr, guint width, guint height, int visible_count, bool is_en) {
    double cx = width / 2.0;
    double cy = height / 2.0;
    double max_radius = (fmin((double)width, (double)height) / 2.0) - 34.0;
    if (max_radius < 40.0)
        max_radius = 40.0;

    double min_radius = max_radius * 0.32;
    double ring_step = (visible_count > 1) ? (max_radius - min_radius) / (visible_count - 1) : 0.0;

    int master_bpm = atomic_load(&app.bpm);
    if (master_bpm < 1)
        master_bpm = 1;
    int master_subs = atomic_load(&app.tracks[0].subdivisions);
    if (master_subs < 1)
        master_subs = 1;
    bool running = atomic_load(&app.running);

    uint64_t cycle_samples =
        (uint64_t)llround((((double)SAMPLE_RATE * 60.0) / (double)master_bpm) * (double)master_subs);
    if (cycle_samples < 1)
        cycle_samples = 1;
    double phase = running ? ((double)app.cycle_pos / (double)cycle_samples) : 0.0;
    double hand_angle = -PI / 2.0 + phase * 2.0 * PI;

    int visible_idx = 0;
    for (int t = 0; t < NUM_TRACKS; t++) {
        Track *tr = &app.tracks[t];
        if (!atomic_load(&tr->enabled))
            continue;

        double radius = max_radius - (visible_idx * ring_step);
        int subs = atomic_load(&tr->subdivisions);

        double track_bpm = (double)master_bpm * ((double)subs / (double)master_subs);
        char info[64];
        snprintf(info, sizeof(info), is_en ? "T%d: %.1f BPM (%d beats)" : "T%d: %.1f BPM (%d click)", t + 1, track_bpm,
                 subs);
        cairo_set_source_rgb(cr, tr->r, tr->g, tr->b);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.5);
        cairo_move_to(cr, 16.0, 22.0 + visible_idx * 18.0);
        cairo_show_text(cr, info);

        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, radius, 0, 2 * PI);
        cairo_set_source_rgba(cr, tr->r, tr->g, tr->b, 0.18);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);

        if (subs >= 2) {
            for (int b = 0; b < subs; b++) {
                double angle = -PI / 2.0 + (2.0 * PI * b) / (double)subs;
                double px = cx + cos(angle) * radius;
                double py = cy + sin(angle) * radius;
                if (b == 0)
                    cairo_move_to(cr, px, py);
                else
                    cairo_line_to(cr, px, py);
            }
            cairo_close_path(cr);
            cairo_set_source_rgba(cr, tr->r, tr->g, tr->b, 0.08);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, tr->r, tr->g, tr->b, 0.45);
            cairo_set_line_width(cr, 2.0);
            cairo_stroke(cr);
        }

        visible_idx++;
    }

    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, running ? 0.75 : 0.25);
    cairo_set_line_width(cr, 2.0);
    cairo_move_to(cr, cx, cy);
    cairo_line_to(cr, cx + cos(hand_angle) * (max_radius + 14.0), cy + sin(hand_angle) * (max_radius + 14.0));
    cairo_stroke(cr);

    cairo_arc(cr, cx, cy, 4.5, 0, 2 * PI);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.85);
    cairo_fill(cr);

    visible_idx = 0;
    for (int t = 0; t < NUM_TRACKS; t++) {
        Track *tr = &app.tracks[t];
        if (!atomic_load(&tr->enabled))
            continue;

        double radius = max_radius - (visible_idx * ring_step);
        int subs = atomic_load(&tr->subdivisions);
        int active_beat = atomic_load(&tr->current_beat);

        for (int b = 0; b < subs; b++) {
            double angle = -PI / 2.0 + (2.0 * PI * b) / (double)subs;
            double px = cx + cos(angle) * radius;
            double py = cy + sin(angle) * radius;
            bool is_active = (running && b == active_beat);
            int b_state = atomic_load(&tr->beat_states[b]);

            draw_beat_node(cr, px, py, tr, b_state, is_active);
        }
        visible_idx++;
    }
}

static void draw_linear_view(cairo_t *cr, guint width, guint height, int visible_count, bool is_en) {
    double row_height = (double)height / visible_count;
    int master_bpm = atomic_load(&app.bpm);
    int master_subs = atomic_load(&app.tracks[0].subdivisions);
    if (master_subs < 1)
        master_subs = 1;
    int visible_idx = 0;

    for (int t = 0; t < NUM_TRACKS; t++) {
        Track *tr = &app.tracks[t];
        if (!atomic_load(&tr->enabled))
            continue;

        int subs = atomic_load(&tr->subdivisions);
        int active_beat = atomic_load(&tr->current_beat);
        bool running = atomic_load(&app.running);

        double y_center = (visible_idx + 0.5) * row_height;
        visible_idx++;

        double margin_x = 30.0;
        double usable_w = width - (margin_x * 2);

        double track_bpm = (double)master_bpm * ((double)subs / (double)master_subs);
        char info[64];
        snprintf(info, sizeof(info), is_en ? "T%d: %.1f BPM (%d beats)" : "T%d: %.1f BPM (%d click)", t + 1, track_bpm,
                 subs);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.7);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.0);
        cairo_move_to(cr, margin_x, y_center - 24.0);
        cairo_show_text(cr, info);

        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.08);
        cairo_set_line_width(cr, 2.0);
        cairo_move_to(cr, margin_x, y_center);
        cairo_line_to(cr, width - margin_x, y_center);
        cairo_stroke(cr);

        for (int b = 0; b < subs; b++) {
            double x = (subs == 1) ? (width / 2.0) : margin_x + (usable_w * b) / (subs - 1);
            bool is_active = (running && b == active_beat);
            int b_state = atomic_load(&tr->beat_states[b]);

            draw_beat_node(cr, x, y_center, tr, b_state, is_active);
        }
    }
}

gboolean on_draw_visualizer(GtkWidget *widget, cairo_t *cr, gpointer data) {
    (void)data;
    guint width = gtk_widget_get_allocated_width(widget);
    guint height = gtk_widget_get_allocated_height(widget);
    bool is_en = (atomic_load(&app.ui_lang) == LANG_EN);

    cairo_set_source_rgb(cr, 0.12, 0.13, 0.15);
    cairo_paint(cr);

    int visible_count = 0;
    for (int t = 0; t < NUM_TRACKS; t++) {
        if (atomic_load(&app.tracks[t].enabled))
            visible_count++;
    }

    if (visible_count == 0) {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.4);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, 14.0);
        cairo_move_to(cr, (width / 2.0) - 80.0, height / 2.0);
        cairo_show_text(cr, is_en ? "No active tracks" : "Nessuna traccia attiva");
        return FALSE;
    }

    if (atomic_load(&app.circular_view)) {
        draw_circular_view(cr, width, height, visible_count, is_en);
    } else {
        draw_linear_view(cr, width, height, visible_count, is_en);
    }

    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.35);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 10.0);
    cairo_move_to(cr, width - 335.0, height - 8.0);
    cairo_show_text(cr, is_en ? "Click nodes: Ghost -> Normal -> Accent -> Strong -> Mute"
                              : "Click pallini: Ghost -> Normale -> Accento -> Forte -> Mute");

    return FALSE;
}

gboolean on_visualizer_button_press(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)data;
    if (event->button != GDK_BUTTON_PRIMARY)
        return FALSE;

    guint width = gtk_widget_get_allocated_width(widget);
    guint height = gtk_widget_get_allocated_height(widget);

    int visible_count = 0;
    for (int t = 0; t < NUM_TRACKS; t++) {
        if (atomic_load(&app.tracks[t].enabled))
            visible_count++;
    }
    if (visible_count == 0)
        return FALSE;

    bool is_circular = atomic_load(&app.circular_view);

    if (is_circular) {
        double cx = width / 2.0;
        double cy = height / 2.0;
        double max_radius = (fmin((double)width, (double)height) / 2.0) - 34.0;
        if (max_radius < 40.0)
            max_radius = 40.0;
        double min_radius = max_radius * 0.32;
        double ring_step = (visible_count > 1) ? (max_radius - min_radius) / (visible_count - 1) : 0.0;
        int visible_idx = 0;
        for (int t = 0; t < NUM_TRACKS; t++) {
            Track *tr = &app.tracks[t];
            if (!atomic_load(&tr->enabled))
                continue;
            double radius = max_radius - (visible_idx * ring_step);
            visible_idx++;
            int subs = atomic_load(&tr->subdivisions);
            for (int b = 0; b < subs; b++) {
                double angle = -PI / 2.0 + (2.0 * PI * b) / (double)subs;
                double px = cx + cos(angle) * radius;
                double py = cy + sin(angle) * radius;
                double dx = event->x - px;
                double dy = event->y - py;
                if ((dx * dx + dy * dy) <= (20.0 * 20.0)) {
                    int cur = atomic_load(&tr->beat_states[b]);
                    atomic_store(&tr->beat_states[b], (cur + 1) % BEAT_STATE_COUNT);
                    gtk_widget_queue_draw(widget);
                    return TRUE;
                }
            }
        }
    } else {
        double row_height = (double)height / visible_count;
        int visible_idx = 0;
        for (int t = 0; t < NUM_TRACKS; t++) {
            Track *tr = &app.tracks[t];
            if (!atomic_load(&tr->enabled))
                continue;
            double y_center = (visible_idx + 0.5) * row_height;
            visible_idx++;
            int subs = atomic_load(&tr->subdivisions);
            double margin_x = 30.0;
            double usable_w = width - (margin_x * 2);
            for (int b = 0; b < subs; b++) {
                double x = (subs == 1) ? (width / 2.0) : margin_x + (usable_w * b) / (subs - 1);
                double dx = event->x - x;
                double dy = event->y - y_center;
                if ((dx * dx + dy * dy) <= (22.0 * 22.0)) {
                    int cur = atomic_load(&tr->beat_states[b]);
                    atomic_store(&tr->beat_states[b], (cur + 1) % BEAT_STATE_COUNT);
                    gtk_widget_queue_draw(widget);
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}
