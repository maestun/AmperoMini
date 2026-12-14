/* Ampero Mini Authentic Hardware + Touchscreen SDL3 UI
 * Recreates the Hotone Ampero Mini chassis, 7 skin themes, 9-block reorderable signal chain,
 * Home/Edit/CTRL-EXP/Tuner/Preset Browser screens, rotary knobs, A/B footswitches, and EXP pedal. */

#include "emu_ui.h"
#include "emu_cab_ir.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

typedef struct { uint8_t r, g, b, a; } Col_t;

/* 7 Authentic Ampero Mini Chassis & Accent Skin Themes */
typedef struct {
    const char *name;
    Col_t chassis;
    Col_t chassis_hi;
    Col_t accent;
} SkinTheme_t;

static const SkinTheme_t kSkins[8] = {
    { "Vanilla",       { 44, 46, 52, 255 }, { 64, 67, 75, 255 }, { 236, 178,  72, 255 } },
    { "Orange",        { 66, 38, 24, 255 }, { 92, 54, 34, 255 }, { 255, 128,  42, 255 } },
    { "Marigold",      { 62, 52, 22, 255 }, { 88, 74, 32, 255 }, { 248, 200,  48, 255 } },
    { "Matcha",        { 32, 52, 42, 255 }, { 48, 76, 62, 255 }, { 104, 212, 138, 255 } },
    { "Ocean",         { 24, 44, 64, 255 }, { 38, 66, 94, 255 }, {  64, 186, 255, 255 } },
    { "Purple",        { 46, 32, 64, 255 }, { 68, 48, 94, 255 }, { 184, 118, 255, 255 } },
    { "Crimson",       { 64, 26, 34, 255 }, { 92, 38, 50, 255 }, { 255,  86, 106, 255 } },
    { "Pinkgold",      { 58, 36, 46, 255 }, { 86, 54, 68, 255 }, { 198, 123, 150, 255 } },
};

/* Per-block Ampero Mini signal-chain colors */
static const Col_t kBlockCols[EMU_NUM_BLOCKS] = {
    {  52, 198, 218, 255 }, /* FX1:  Cyan */
    { 242, 148,  44, 255 }, /* FX2:  Amber */
    { 226,  64,  76, 255 }, /* AMP:  Crimson */
    {  62, 186, 152, 255 }, /* NR:   Teal */
    { 224, 186,  64, 255 }, /* CAB:  Gold */
    {  82, 206, 102, 255 }, /* EQ:   Emerald */
    { 176, 104, 244, 255 }, /* FX3:  Violet */
    {  72, 146, 248, 255 }, /* DLY:  Sky Blue */
    { 118, 126, 252, 255 }, /* REVB: Indigo */
};

/* Layout constants */
#define TOPBAR_H    54.0f
#define CHASSIS_X   20.0f
#define CHASSIS_Y   66.0f
#define CHASSIS_W   940.0f
#define CHASSIS_H   656.0f

#define SCR_X       58.0f
#define SCR_Y       136.0f
#define SCR_W       864.0f
#define SCR_H       468.0f

#define EXP_X       980.0f
#define EXP_Y       66.0f
#define EXP_W       180.0f
#define EXP_H       656.0f

/* ============================================================================
 * 2D Drawing Primitives (SDL3 Hardware-Accelerated)
 * ============================================================================ */

static void set_col(SDL_Renderer *r, Col_t c) { SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a); }

static void fill_rect(SDL_Renderer *r, float x, float y, float w, float h, Col_t c) {
    SDL_FRect rc = { x, y, w, h };
    set_col(r, c);
    SDL_RenderFillRect(r, &rc);
}

static void stroke_rect(SDL_Renderer *r, float x, float y, float w, float h, Col_t c) {
    SDL_FRect rc = { x, y, w, h };
    set_col(r, c);
    SDL_RenderRect(r, &rc);
}

static void fill_circle(SDL_Renderer *r, float cx, float cy, float rad, Col_t c) {
    const int segs = 28;
    SDL_Vertex verts[30];
    int idx[84];
    SDL_FColor fc = { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f };
    verts[0].position.x = cx; verts[0].position.y = cy; verts[0].color = fc;
    for (int i = 0; i <= segs; i++) {
        float ang = 2.0f * M_PI_F * (float)i / (float)segs;
        verts[i + 1].position.x = cx + cosf(ang) * rad;
        verts[i + 1].position.y = cy + sinf(ang) * rad;
        verts[i + 1].color = fc;
    }
    for (int i = 0; i < segs; i++) {
        idx[3 * i + 0] = 0;
        idx[3 * i + 1] = i + 1;
        idx[3 * i + 2] = i + 2;
    }
    SDL_RenderGeometry(r, NULL, verts, segs + 2, idx, segs * 3);
}

static void draw_arc(SDL_Renderer *r, float cx, float cy, float rad, float a0_deg, float a1_deg, float thickness, Col_t c) {
    int steps = 28;
    if (a1_deg <= a0_deg + 0.5f) return;
    SDL_FColor fc = { c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f };
    float r_in = rad - thickness * 0.5f;
    float r_out = rad + thickness * 0.5f;
    for (int i = 0; i < steps; i++) {
        float t0 = (float)i / (float)steps;
        float t1 = (float)(i + 1) / (float)steps;
        float a0 = (a0_deg + (a1_deg - a0_deg) * t0) * (M_PI_F / 180.0f);
        float a1 = (a0_deg + (a1_deg - a0_deg) * t1) * (M_PI_F / 180.0f);
        SDL_Vertex v[4] = {
            {{ cx + cosf(a0)*r_in,  cy + sinf(a0)*r_in  }, fc, {0,0}},
            {{ cx + cosf(a0)*r_out, cy + sinf(a0)*r_out }, fc, {0,0}},
            {{ cx + cosf(a1)*r_out, cy + sinf(a1)*r_out }, fc, {0,0}},
            {{ cx + cosf(a1)*r_in,  cy + sinf(a1)*r_in  }, fc, {0,0}},
        };
        int id[6] = { 0, 1, 2, 0, 2, 3 };
        SDL_RenderGeometry(r, NULL, v, 4, id, 6);
    }
}

static void draw_text(SDL_Renderer *r, float x, float y, float scale, Col_t c, const char *txt) {
    if (!txt || !txt[0]) return;
    float sx = 1.0f, sy = 1.0f;
    SDL_GetRenderScale(r, &sx, &sy);
    SDL_SetRenderScale(r, sx * scale, sy * scale);
    set_col(r, c);
    SDL_RenderDebugText(r, x / scale, y / scale, txt);
    SDL_SetRenderScale(r, sx, sy);
}

static void draw_text_centered(SDL_Renderer *r, float cx, float y, float scale, Col_t c, const char *txt) {
    if (!txt || !txt[0]) return;
    float w = (float)strlen(txt) * 8.0f * scale;
    draw_text(r, cx - w * 0.5f, y, scale, c, txt);
}

static int pt_in(float mx, float my, float x, float y, float w, float h) {
    return (mx >= x && mx <= x + w && my >= y && my <= y + h);
}

static void draw_button(SDL_Renderer *r, float x, float y, float w, float h,
                        const char *lbl, Col_t bg, Col_t border, Col_t fg, float scale) {
    fill_rect(r, x, y, w, h, bg);
    stroke_rect(r, x, y, w, h, border);
    draw_text_centered(r, x + w * 0.5f, y + (h - 8.0f * scale) * 0.5f, scale, fg, lbl);
}

static void draw_rotary_knob(SDL_Renderer *r, float cx, float cy, float rad, float norm01,
                             Col_t accent, const char *label, const char *val_str) {
    if (norm01 < 0.0f) norm01 = 0.0f;
    if (norm01 > 1.0f) norm01 = 1.0f;
    /* Outer track arc: 135 deg -> 405 deg (270 deg sweep) */
    draw_arc(r, cx, cy, rad + 6.0f, 135.0f, 405.0f, 4.0f, (Col_t){ 50, 54, 64, 255 });
    draw_arc(r, cx, cy, rad + 6.0f, 135.0f, 135.0f + 270.0f * norm01, 4.5f, accent);

    /* Metallic knob cap */
    fill_circle(r, cx, cy, rad, (Col_t){ 28, 30, 36, 255 });
    fill_circle(r, cx, cy, rad - 3.0f, (Col_t){ 46, 50, 58, 255 });
    fill_circle(r, cx, cy, rad - 7.0f, (Col_t){ 34, 37, 44, 255 });

    /* Pointer line */
    float ang = (135.0f + 270.0f * norm01) * (M_PI_F / 180.0f);
    set_col(r, (Col_t){ 245, 248, 255, 255 });
    SDL_RenderLine(r, cx + cosf(ang) * (rad * 0.25f), cy + sinf(ang) * (rad * 0.25f),
                      cx + cosf(ang) * (rad - 2.0f),  cy + sinf(ang) * (rad - 2.0f));
    fill_circle(r, cx + cosf(ang) * (rad - 5.0f), cy + sinf(ang) * (rad - 5.0f), 2.3f, accent);

    if (label)   draw_text_centered(r, cx, cy - rad - 22.0f, 1.15f, (Col_t){ 210, 216, 228, 255 }, label);
    if (val_str) draw_text_centered(r, cx, cy + rad + 12.0f, 1.15f, accent, val_str);
}

/* Helper: open native macOS file picker dialog (returns 1 if user picked a file) */
static int pick_wav_file_dialog(char *out_path, size_t out_sz) {
#ifdef __APPLE__
    FILE *fp = popen(
        "osascript -e 'POSIX path of (choose file of type {\"wav\",\"public.audio\"} with prompt \"Select WAV audio or IR file\")' 2>/dev/null",
        "r");
    if (!fp) return 0;
    if (fgets(out_path, (int)out_sz, fp)) {
        size_t len = strlen(out_path);
        while (len > 0 && (out_path[len - 1] == '\n' || out_path[len - 1] == '\r')) {
            out_path[--len] = '\0';
        }
        pclose(fp);
        return (len > 0);
    }
    pclose(fp);
#else
    (void)out_path; (void)out_sz;
#endif
    return 0;
}

/* ============================================================================
 * UI Lifecycle & Toast
 * ============================================================================ */

void emu_ui_init(EmuUiState_t *ui) {
    memset(ui, 0, sizeof(*ui));
    ui->screen = UI_SCREEN_HOME;
    ui->skin_idx = 0;
    ui->selected_block = 0; /* FX1 (Poly Whammy in U01!) */
    emu_ui_toast(ui, "Ampero Mini Emulator ready — click DI RIFF or LIVE IN to play!");
}

void emu_ui_toast(EmuUiState_t *ui, const char *msg) {
    snprintf(ui->toast, sizeof(ui->toast), "%.127s", msg ? msg : "");
    ui->toast_until_ms = SDL_GetTicks() + 3600U;
}

/* Knob layout geometry on EDIT screen */
static void get_edit_knob_pos(int idx, int total, float *cx, float *cy) {
    int cols = (total <= 5) ? total : ((total <= 10) ? 5 : 8);
    if (cols < 1) cols = 1;
    int row = idx / cols;
    int col = idx % cols;
    int row_cnt = (row == 0) ? ((total < cols) ? total : cols) : (total - cols);
    if (row_cnt < 1) row_cnt = 1;
    float usable_w = SCR_W - 60.0f;
    float spacing = usable_w / (float)row_cnt;
    if (spacing > 155.0f) spacing = 155.0f;
    float start_x = SCR_X + SCR_W * 0.5f - spacing * (float)(row_cnt - 1) * 0.5f;
    *cx = start_x + (float)col * spacing;
    *cy = (total <= 5) ? (SCR_Y + 260.0f) : (SCR_Y + 206.0f + (float)row * 134.0f);
}

/* ============================================================================
 * Event Handling (Mouse, Scroll, Drag, Keyboard, Drag-and-Drop WAV)
 * ============================================================================ */

void emu_ui_handle_event(EmuUiState_t *ui, EmuAudioHost_t *ah, const SDL_Event *ev) {
    EmuDspEngine_t *dsp = ah->dsp;

    /* Drag-and-drop WAV file onto window */
    if (ev->type == SDL_EVENT_DROP_FILE && ev->drop.data) {
        const char *path = ev->drop.data;
        if (ui->screen == UI_SCREEN_EDIT && ui->selected_block == 4 && dsp->cur.model[4] >= 60) {
            int uslot = (int)dsp->cur.model[4] - 60;
            SDL_LockMutex(ah->lock);
            int rc = emu_cab_load_user_wav(uslot, path);
            if (rc == 0) emu_cab_select_slot((int)dsp->cur.model[4]);
            SDL_UnlockMutex(ah->lock);
            emu_ui_toast(ui, rc == 0 ? "Loaded custom WAV into User IR slot!" : "Failed to load IR WAV");
        } else {
            int rc = emu_audio_load_wav(ah, path);
            emu_ui_toast(ui, rc == 0 ? "Loaded WAV track — playing through Ampero Mini!" : "Could not decode WAV file");
        }
        return;
    }

    /* Keyboard shortcuts */
    if (ev->type == SDL_EVENT_KEY_DOWN) {
        SDL_Keycode k = ev->key.key;
        SDL_LockMutex(ah->lock);
        if (k == SDLK_LEFT)  emu_dsp_load_preset(dsp, dsp->cur_preset_idx - 1);
        if (k == SDLK_RIGHT) emu_dsp_load_preset(dsp, dsp->cur_preset_idx + 1);
        if (k == SDLK_SPACE) {
            if (ah->source == EMU_SRC_WAV) ah->wav_playing = !ah->wav_playing;
            else { ah->source = EMU_SRC_SYNTH; dsp->test_synth_on = !dsp->test_synth_on; }
        }
        if (k == SDLK_T) {
            ui->screen = (ui->screen == UI_SCREEN_TUNER) ? UI_SCREEN_HOME : UI_SCREEN_TUNER;
            dsp->tuner_on = (ui->screen == UI_SCREEN_TUNER) ? 1 : 0;
        }
        if (k == SDLK_B) dsp->global_bypass = !dsp->global_bypass;
        if (k == SDLK_1) { ui->screen = UI_SCREEN_HOME; dsp->tuner_on = 0; }
        if (k == SDLK_2) { ui->screen = UI_SCREEN_EDIT; dsp->tuner_on = 0; }
        if (k == SDLK_3) { ui->screen = UI_SCREEN_EXP;  dsp->tuner_on = 0; }
        if (k == SDLK_4) { ui->screen = UI_SCREEN_PRESETS; dsp->tuner_on = 0; }
        SDL_UnlockMutex(ah->lock);
        return;
    }

    if (ev->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        ui->drag_kind = 0;
        return;
    }

    /* Mouse Drag Motion */
    if (ev->type == SDL_EVENT_MOUSE_MOTION && ui->drag_kind != 0) {
        float dy = ui->drag_start_y - ev->motion.y;
        SDL_LockMutex(ah->lock);
        if (ui->drag_kind == 1) { /* Edit screen knob */
            int b = ui->selected_block;
            int p = ui->drag_param;
            uint16_t m = dsp->cur.model[b];
            uint16_t mx = g_emu_block_effects[b][m].param_max[p];
            float nv = ui->drag_start_val + (dy / 160.0f) * (float)mx;
            if (nv < 0.0f) nv = 0.0f;
            if (nv > (float)mx) nv = (float)mx;
            emu_dsp_set_param(dsp, b, p, (uint16_t)lroundf(nv));
        } else if (ui->drag_kind == 2) { /* Expression Pedal */
            float pos = 1.0f - ((ev->motion.y - (EXP_Y + 90.0f)) / 420.0f);
            emu_dsp_set_exp_pedal(dsp, pos);
        } else if (ui->drag_kind == 3) { /* Master Volume knob */
            float v = ui->drag_start_val + dy / 160.0f;
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            dsp->master_vol = v;
        } else if (ui->drag_kind == 4) { /* Input Gain slider */
            float v = ui->drag_start_val + dy / 100.0f;
            if (v < 0.25f) v = 0.25f;
            if (v > 4.0f)  v = 4.0f;
            dsp->input_gain = v;
        } else if (ui->drag_kind == 5) { /* Patch Vol bar */
            float v = ui->drag_start_val + dy / 120.0f * 100.0f;
            if (v < 0.0f) v = 0.0f;
            if (v > 100.0f) v = 100.0f;
            dsp->cur.patch_vol = (uint16_t)lroundf(v);
        } else if (ui->drag_kind == 6) { /* Model list scrollbar */
            int b = ui->selected_block;
            int total_rows = ((int)g_emu_block_effect_counts[b] + 2) / 3;
            float view_h = 340.0f;
            float max_sc = fmaxf(0.0f, (float)total_rows * 34.0f - view_h);
            float t = (ev->motion.y - (SCR_Y + 52.0f)) / view_h;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            ui->model_scroll_target = ui->model_scroll_y = t * max_sc;
        } else if (ui->drag_kind == 7) { /* Preset list scrollbar */
            int total_rows = (EMU_TOTAL_PRESETS + 3) / 4;
            float view_h = 348.0f;
            float max_sc = fmaxf(0.0f, (float)total_rows * 38.0f - view_h);
            float t = (ev->motion.y - (SCR_Y + 52.0f)) / view_h;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            ui->preset_scroll_target = ui->preset_scroll_y = t * max_sc;
        }
        SDL_UnlockMutex(ah->lock);
        return;
    }

    /* Mouse Wheel over EXP pedal, Model list, Preset list, or Knobs */
    if (ev->type == SDL_EVENT_MOUSE_WHEEL) {
        float mx = ev->wheel.mouse_x, my = ev->wheel.mouse_y;
        float wy = ev->wheel.y;
        if (ui->model_list_open && pt_in(mx, my, SCR_X, SCR_Y, SCR_W, SCR_H)) {
            int b = ui->selected_block;
            int total_rows = ((int)g_emu_block_effect_counts[b] + 2) / 3;
            float max_sc = fmaxf(0.0f, (float)total_rows * 34.0f - 340.0f);
            ui->model_scroll_target -= wy * 44.0f;
            if (ui->model_scroll_target < 0.0f) ui->model_scroll_target = 0.0f;
            if (ui->model_scroll_target > max_sc) ui->model_scroll_target = max_sc;
            return;
        }
        if (ui->screen == UI_SCREEN_PRESETS && pt_in(mx, my, SCR_X, SCR_Y, SCR_W, SCR_H)) {
            int total_rows = (EMU_TOTAL_PRESETS + 3) / 4;
            float max_sc = fmaxf(0.0f, (float)total_rows * 38.0f - 348.0f);
            ui->preset_scroll_target -= wy * 48.0f;
            if (ui->preset_scroll_target < 0.0f) ui->preset_scroll_target = 0.0f;
            if (ui->preset_scroll_target > max_sc) ui->preset_scroll_target = max_sc;
            return;
        }
        if (pt_in(mx, my, EXP_X, EXP_Y, EXP_W, EXP_H)) {
            SDL_LockMutex(ah->lock);
            emu_dsp_set_exp_pedal(dsp, dsp->exp_pedal + wy * 0.04f);
            SDL_UnlockMutex(ah->lock);
            return;
        }
        if (ui->screen == UI_SCREEN_EDIT && !ui->model_list_open) {
            int b = ui->selected_block;
            uint16_t m = dsp->cur.model[b];
            const EmuEffectDesc_t *d = &g_emu_block_effects[b][m];
            for (int p = 0; p < d->num_params; p++) {
                float kx, ky;
                get_edit_knob_pos(p, d->num_params, &kx, &ky);
                if (hypotf(mx - kx, my - ky) < 42.0f) {
                    int step = (d->param_max[p] > 200) ? 15 : 1;
                    int nv = (int)dsp->cur.params[b][p] + (wy > 0 ? step : -step);
                    if (nv < 0) nv = 0;
                    if (nv > (int)d->param_max[p]) nv = (int)d->param_max[p];
                    SDL_LockMutex(ah->lock);
                    emu_dsp_set_param(dsp, b, p, (uint16_t)nv);
                    SDL_UnlockMutex(ah->lock);
                    return;
                }
            }
        }
        return;
    }

    if (ev->type != SDL_EVENT_MOUSE_BUTTON_DOWN) return;
    float mx = ev->button.x;
    float my = ev->button.y;
    int rclick = (ev->button.button == SDL_BUTTON_RIGHT);

    /* ---- 1. Top Audio / MIDI Host Bar ---- */
    if (my < TOPBAR_H) {
        if (pt_in(mx, my, 16, 10, 96, 34)) { /* DI RIFF */
            SDL_LockMutex(ah->lock);
            if (ah->source == EMU_SRC_SYNTH) dsp->test_synth_on = !dsp->test_synth_on;
            else { ah->source = EMU_SRC_SYNTH; dsp->test_synth_on = 1; }
            SDL_UnlockMutex(ah->lock);
            emu_ui_toast(ui, dsp->test_synth_on ? "DI Guitar Riff Synth ON" : "DI Guitar Riff Synth PAUSED");
            return;
        }
        if (pt_in(mx, my, 118, 10, 92, 34)) { /* LIVE IN */
            if (!ah->in_stream) emu_audio_select_input(ah, ah->in_dev_idx);
            SDL_LockMutex(ah->lock);
            ah->source = EMU_SRC_LIVE;
            dsp->test_synth_on = 0;
            SDL_UnlockMutex(ah->lock);
            emu_ui_toast(ui, ah->in_stream ? "Live Sound Card Input active" : "No audio input stream available");
            return;
        }
        if (pt_in(mx, my, 216, 10, 96, 34)) { /* LOAD WAV */
            char path[512] = {0};
            if (pick_wav_file_dialog(path, sizeof(path))) {
                int rc = emu_audio_load_wav(ah, path);
                emu_ui_toast(ui, rc == 0 ? "WAV loaded & playing!" : "Failed to load WAV");
            } else {
                emu_ui_toast(ui, "Tip: drag & drop any .WAV file onto this window!");
            }
            return;
        }
        if (pt_in(mx, my, 318, 10, 62, 34)) { /* PLAY/PAUSE WAV */
            SDL_LockMutex(ah->lock);
            if (ah->wav_samples) { ah->source = EMU_SRC_WAV; ah->wav_playing = !ah->wav_playing; }
            SDL_UnlockMutex(ah->lock);
            return;
        }
        if (pt_in(mx, my, 392, 10, 210, 34)) { /* Cycle Input Device */
            emu_audio_refresh_devices(ah);
            int nxt = (ah->in_dev_idx + 1) % (ah->in_dev_count > 0 ? ah->in_dev_count : 1);
            emu_audio_select_input(ah, nxt);
            emu_ui_toast(ui, ah->in_devs[ah->in_dev_idx].name);
            return;
        }
        if (pt_in(mx, my, 608, 10, 56, 34)) { /* Ch1 / Ch2 / L+R */
            SDL_LockMutex(ah->lock);
            ah->live_mono_ch = (ah->live_mono_ch + 1) % 3;
            SDL_UnlockMutex(ah->lock);
            return;
        }
        if (pt_in(mx, my, 670, 10, 210, 34)) { /* Cycle Output Device */
            emu_audio_refresh_devices(ah);
            int nxt = (ah->out_dev_idx + 1) % (ah->out_dev_count > 0 ? ah->out_dev_count : 1);
            emu_audio_select_output(ah, nxt);
            emu_ui_toast(ui, ah->out_devs[ah->out_dev_idx].name);
            return;
        }
        if (pt_in(mx, my, 888, 10, 100, 34)) { /* Input Gain drag */
            ui->drag_kind = 4; ui->drag_start_y = my; ui->drag_start_val = dsp->input_gain;
            return;
        }
        return;
    }

    /* ---- 2. Expression Pedal Panel (Right Side) ---- */
    if (pt_in(mx, my, EXP_X, EXP_Y, EXP_W, EXP_H)) {
        if (pt_in(mx, my, EXP_X + 16, EXP_Y + 580, 46, 32)) {
            SDL_LockMutex(ah->lock); emu_dsp_set_exp_pedal(dsp, 0.0f); SDL_UnlockMutex(ah->lock); return;
        }
        if (pt_in(mx, my, EXP_X + 67, EXP_Y + 580, 46, 32)) {
            SDL_LockMutex(ah->lock); emu_dsp_set_exp_pedal(dsp, 0.5f); SDL_UnlockMutex(ah->lock); return;
        }
        if (pt_in(mx, my, EXP_X + 118, EXP_Y + 580, 46, 32)) {
            SDL_LockMutex(ah->lock); emu_dsp_set_exp_pedal(dsp, 1.0f); SDL_UnlockMutex(ah->lock); return;
        }
        if (pt_in(mx, my, EXP_X + 16, EXP_Y + 80, EXP_W - 32, 460)) {
            ui->drag_kind = 2;
            float pos = 1.0f - ((my - (EXP_Y + 90.0f)) / 420.0f);
            SDL_LockMutex(ah->lock); emu_dsp_set_exp_pedal(dsp, pos); SDL_UnlockMutex(ah->lock);
            return;
        }
        return;
    }

    /* ---- 3. Hardware Chassis Controls (Volume knob, Bypass, Footswitches A & B) ---- */
    if (hypotf(mx - (CHASSIS_X + CHASSIS_W - 64.0f), my - (CHASSIS_Y + 36.0f)) < 26.0f) {
        ui->drag_kind = 3; ui->drag_start_y = my; ui->drag_start_val = dsp->master_vol;
        return;
    }
    if (pt_in(mx, my, CHASSIS_X + CHASSIS_W - 180.0f, CHASSIS_Y + 18.0f, 78.0f, 32.0f)) {
        SDL_LockMutex(ah->lock); dsp->global_bypass = !dsp->global_bypass; SDL_UnlockMutex(ah->lock);
        emu_ui_toast(ui, dsp->global_bypass ? "Global True Bypass ON" : "Effects Active");
        return;
    }
    /* Footswitch A (Patch -) */
    if (hypotf(mx - (CHASSIS_X + 240.0f), my - (CHASSIS_Y + CHASSIS_H - 54.0f)) < 38.0f) {
        SDL_LockMutex(ah->lock); emu_dsp_load_preset(dsp, dsp->cur_preset_idx - 1); SDL_UnlockMutex(ah->lock);
        return;
    }
    /* Footswitch B (Patch +) */
    if (hypotf(mx - (CHASSIS_X + CHASSIS_W - 240.0f), my - (CHASSIS_Y + CHASSIS_H - 54.0f)) < 38.0f) {
        SDL_LockMutex(ah->lock); emu_dsp_load_preset(dsp, dsp->cur_preset_idx + 1); SDL_UnlockMutex(ah->lock);
        return;
    }
    /* Center A+B TUNER / TAP buttons */
    if (pt_in(mx, my, CHASSIS_X + CHASSIS_W * 0.5f - 108.0f, CHASSIS_Y + CHASSIS_H - 72.0f, 96.0f, 36.0f)) {
        ui->screen = (ui->screen == UI_SCREEN_TUNER) ? UI_SCREEN_HOME : UI_SCREEN_TUNER;
        SDL_LockMutex(ah->lock); dsp->tuner_on = (ui->screen == UI_SCREEN_TUNER) ? 1 : 0; SDL_UnlockMutex(ah->lock);
        return;
    }
    if (pt_in(mx, my, CHASSIS_X + CHASSIS_W * 0.5f + 12.0f, CHASSIS_Y + CHASSIS_H - 72.0f, 96.0f, 36.0f)) {
        SDL_LockMutex(ah->lock); emu_dsp_tap_tempo(dsp, (double)SDL_GetTicks() * 0.001); SDL_UnlockMutex(ah->lock);
        return;
    }

    /* ---- 4. Touchscreen Bottom Navigation Bar ---- */
    float nav_y = SCR_Y + SCR_H - 44.0f;
    if (pt_in(mx, my, SCR_X, nav_y, SCR_W, 44.0f)) {
        float bw = SCR_W / 6.0f;
        int tab = (int)((mx - SCR_X) / bw);
        ui->model_list_open = 0;
        if (tab == 0) { ui->screen = UI_SCREEN_HOME;    SDL_LockMutex(ah->lock); dsp->tuner_on = 0; SDL_UnlockMutex(ah->lock); }
        if (tab == 1) { ui->screen = UI_SCREEN_EDIT;    SDL_LockMutex(ah->lock); dsp->tuner_on = 0; SDL_UnlockMutex(ah->lock); }
        if (tab == 2) { ui->screen = UI_SCREEN_EXP;     SDL_LockMutex(ah->lock); dsp->tuner_on = 0; SDL_UnlockMutex(ah->lock); }
        if (tab == 3) { ui->screen = UI_SCREEN_TUNER;   SDL_LockMutex(ah->lock); dsp->tuner_on = 1; SDL_UnlockMutex(ah->lock); }
        if (tab == 4) { ui->screen = UI_SCREEN_PRESETS; SDL_LockMutex(ah->lock); dsp->tuner_on = 0; SDL_UnlockMutex(ah->lock); }
        if (tab == 5) { ui->skin_idx = (ui->skin_idx + 1) % 8; emu_ui_toast(ui, kSkins[ui->skin_idx].name); }
        return;
    }

    /* ---- 5. Touchscreen Body Interaction ---- */
    if (!pt_in(mx, my, SCR_X, SCR_Y, SCR_W, SCR_H - 44.0f)) return;

    /* Model Picker Overlay on EDIT screen */
    if (ui->model_list_open) {
        if (pt_in(mx, my, SCR_X + SCR_W - 96, SCR_Y + 12, 82, 30)) {
            ui->model_list_open = 0;
            return;
        }
        int b = ui->selected_block;
        uint16_t cnt = g_emu_block_effect_counts[b];
        int cols = 3;
        float view_h = 340.0f;
        float sb_x = SCR_X + SCR_W - 26.0f;
        float gx = SCR_X + 18.0f, gy = SCR_Y + 52.0f;
        float cw = (sb_x - 6.0f - gx) / (float)cols;
        float rh = 34.0f;
        if (pt_in(mx, my, sb_x - 4.0f, gy, 18.0f, view_h)) {
            ui->drag_kind = 6;
            int total_rows = ((int)cnt + cols - 1) / cols;
            float max_sc = fmaxf(0.0f, (float)total_rows * rh - view_h);
            float t = (my - gy) / view_h;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            ui->model_scroll_target = ui->model_scroll_y = t * max_sc;
            return;
        }
        if (mx >= gx && mx < sb_x - 4.0f && my >= gy && my < gy + view_h) {
            int c = (int)((mx - gx) / cw);
            int r = (int)((my - gy + ui->model_scroll_y) / rh);
            if (c >= 0 && c < cols && r >= 0) {
                int idx = r * cols + c;
                if (idx >= 0 && idx < (int)cnt) {
                    SDL_LockMutex(ah->lock);
                    emu_dsp_set_block_model(dsp, b, (uint16_t)idx);
                    emu_dsp_set_block_enabled(dsp, b, 1);
                    SDL_UnlockMutex(ah->lock);
                    ui->model_list_open = 0;
                }
            }
        }
        return;
    }

    if (ui->screen == UI_SCREEN_HOME) {
        /* Patch < and > arrows */
        if (pt_in(mx, my, SCR_X + 18, SCR_Y + 20, 44, 58)) {
            SDL_LockMutex(ah->lock); emu_dsp_load_preset(dsp, dsp->cur_preset_idx - 1); SDL_UnlockMutex(ah->lock);
            return;
        }
        if (pt_in(mx, my, SCR_X + 510, SCR_Y + 20, 44, 58)) {
            SDL_LockMutex(ah->lock); emu_dsp_load_preset(dsp, dsp->cur_preset_idx + 1); SDL_UnlockMutex(ah->lock);
            return;
        }
        /* Patch Name -> Preset Browser */
        if (pt_in(mx, my, SCR_X + 68, SCR_Y + 20, 436, 58)) {
            ui->screen = UI_SCREEN_PRESETS;
            return;
        }
        /* Patch Vol drag */
        if (pt_in(mx, my, SCR_X + 572, SCR_Y + 20, 128, 58)) {
            ui->drag_kind = 5; ui->drag_start_y = my; ui->drag_start_val = (float)dsp->cur.patch_vol;
            return;
        }
        /* Save Preset button */
        if (pt_in(mx, my, SCR_X + 714, SCR_Y + 20, 132, 58)) {
            SDL_LockMutex(ah->lock); emu_dsp_save_to_current_slot(dsp); SDL_UnlockMutex(ah->lock);
            emu_ui_toast(ui, "Saved edits to current preset slot");
            return;
        }
        /* 9-Block Signal Chain tiles */
        float tile_w = 84.0f, gap = 8.0f;
        float start_x = SCR_X + (SCR_W - (9 * tile_w + 8 * gap)) * 0.5f;
        float tile_y = SCR_Y + 132.0f, tile_h = 106.0f;
        for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
            float tx = start_x + (float)pos * (tile_w + gap);
            if (pt_in(mx, my, tx, tile_y, tile_w, tile_h)) {
                int b = dsp->cur.order[pos];
                if (rclick || my < tile_y + 26.0f) {
                    SDL_LockMutex(ah->lock);
                    emu_dsp_set_block_enabled(dsp, b, !dsp->cur.enabled[b]);
                    SDL_UnlockMutex(ah->lock);
                } else {
                    ui->selected_block = b;
                    ui->screen = UI_SCREEN_EDIT;
                }
                return;
            }
        }
    } else if (ui->screen == UI_SCREEN_EDIT) {
        /* Top 9-block strip */
        float tile_w = 84.0f, gap = 8.0f;
        float start_x = SCR_X + (SCR_W - (9 * tile_w + 8 * gap)) * 0.5f;
        int sel_chain_pos = 0;
        for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
            int b = dsp->cur.order[pos];
            if (b == ui->selected_block) sel_chain_pos = pos;
            float tx = start_x + (float)pos * (tile_w + gap);
            if (pt_in(mx, my, tx, SCR_Y + 10.0f, tile_w, 46.0f)) {
                if (rclick) {
                    SDL_LockMutex(ah->lock); emu_dsp_set_block_enabled(dsp, b, !dsp->cur.enabled[b]); SDL_UnlockMutex(ah->lock);
                } else {
                    ui->selected_block = b;
                }
                return;
            }
        }
        int b = ui->selected_block;
        uint16_t cnt = g_emu_block_effect_counts[b];
        /* Block ON/OFF toggle */
        if (pt_in(mx, my, SCR_X + 18, SCR_Y + 68, 86, 36)) {
            SDL_LockMutex(ah->lock); emu_dsp_set_block_enabled(dsp, b, !dsp->cur.enabled[b]); SDL_UnlockMutex(ah->lock);
            return;
        }
        /* Reorder chain < and > */
        if (pt_in(mx, my, SCR_X + 112, SCR_Y + 68, 44, 36)) {
            SDL_LockMutex(ah->lock); emu_dsp_move_block_in_chain(dsp, sel_chain_pos, -1); SDL_UnlockMutex(ah->lock);
            return;
        }
        if (pt_in(mx, my, SCR_X + 160, SCR_Y + 68, 44, 36)) {
            SDL_LockMutex(ah->lock); emu_dsp_move_block_in_chain(dsp, sel_chain_pos, +1); SDL_UnlockMutex(ah->lock);
            return;
        }
        /* Model < and > and LIST */
        if (pt_in(mx, my, SCR_X + 220, SCR_Y + 68, 46, 36)) {
            uint16_t nm = (dsp->cur.model[b] == 0) ? (uint16_t)(cnt - 1) : (uint16_t)(dsp->cur.model[b] - 1);
            SDL_LockMutex(ah->lock); emu_dsp_set_block_model(dsp, b, nm); SDL_UnlockMutex(ah->lock);
            return;
        }
        if (pt_in(mx, my, SCR_X + 672, SCR_Y + 68, 46, 36)) {
            uint16_t nm = (uint16_t)((dsp->cur.model[b] + 1) % cnt);
            SDL_LockMutex(ah->lock); emu_dsp_set_block_model(dsp, b, nm); SDL_UnlockMutex(ah->lock);
            return;
        }
        if (pt_in(mx, my, SCR_X + 270, SCR_Y + 68, 398, 36) || pt_in(mx, my, SCR_X + 726, SCR_Y + 68, 120, 36)) {
            ui->model_list_open = 1;
            int total_rows = ((int)cnt + 2) / 3;
            float max_sc = fmaxf(0.0f, (float)total_rows * 34.0f - 340.0f);
            float target = ((float)(dsp->cur.model[b] / 3) * 34.0f) - 120.0f;
            if (target < 0.0f) target = 0.0f;
            if (target > max_sc) target = max_sc;
            ui->model_scroll_y = ui->model_scroll_target = target;
            return;
        }
        /* Rotary Knobs hit test */
        uint16_t m = dsp->cur.model[b];
        const EmuEffectDesc_t *d = &g_emu_block_effects[b][m];
        for (int p = 0; p < d->num_params; p++) {
            float kx, ky;
            get_edit_knob_pos(p, d->num_params, &kx, &ky);
            if (hypotf(mx - kx, my - ky) < 38.0f) {
                if (d->param_max[p] == 1U) {
                    SDL_LockMutex(ah->lock);
                    emu_dsp_set_param(dsp, b, p, dsp->cur.params[b][p] ? 0U : 1U);
                    SDL_UnlockMutex(ah->lock);
                } else if (ev->button.clicks >= 2) {
                    SDL_LockMutex(ah->lock);
                    emu_dsp_set_param(dsp, b, p, d->param_defaults[p]);
                    SDL_UnlockMutex(ah->lock);
                } else {
                    ui->drag_kind = 1;
                    ui->drag_param = p;
                    ui->drag_start_y = my;
                    ui->drag_start_val = (float)dsp->cur.params[b][p];
                }
                return;
            }
        }
    } else if (ui->screen == UI_SCREEN_EXP) {
        if (pt_in(mx, my, SCR_X + 60, SCR_Y + 80, 180, 44)) {
            SDL_LockMutex(ah->lock); dsp->cur.exp_mode = 0; SDL_UnlockMutex(ah->lock); return;
        }
        if (pt_in(mx, my, SCR_X + 260, SCR_Y + 80, 220, 44)) {
            SDL_LockMutex(ah->lock); dsp->cur.exp_mode = 1; SDL_UnlockMutex(ah->lock); return;
        }
        if (pt_in(mx, my, SCR_X + 60, SCR_Y + 170, 260, 44)) {
            SDL_LockMutex(ah->lock);
            dsp->cur.exp_block = (uint8_t)((dsp->cur.exp_block + 1) % EMU_NUM_BLOCKS);
            dsp->cur.exp_param = 0;
            SDL_UnlockMutex(ah->lock);
            return;
        }
        if (pt_in(mx, my, SCR_X + 340, SCR_Y + 170, 320, 44)) {
            SDL_LockMutex(ah->lock);
            int b = dsp->cur.exp_block;
            int np = g_emu_block_effects[b][dsp->cur.model[b]].num_params;
            if (np > 0) dsp->cur.exp_param = (uint8_t)((dsp->cur.exp_param + 1) % np);
            SDL_UnlockMutex(ah->lock);
            return;
        }
        if (pt_in(mx, my, SCR_X + 60, SCR_Y + 260, 260, 44)) {
            SDL_LockMutex(ah->lock);
            /* Quick-Assign to active Poly Whammy */
            if (dsp->cur.model[0] == 60) { dsp->cur.exp_mode = 1; dsp->cur.exp_block = 0; dsp->cur.exp_param = 0; }
            else if (dsp->cur.model[1] == 60) { dsp->cur.exp_mode = 1; dsp->cur.exp_block = 1; dsp->cur.exp_param = 0; }
            else if (dsp->cur.model[6] == 31) { dsp->cur.exp_mode = 1; dsp->cur.exp_block = 6; dsp->cur.exp_param = 0; }
            else {
                emu_dsp_set_block_model(dsp, 0, 60);
                emu_dsp_set_block_enabled(dsp, 0, 1);
                dsp->cur.exp_mode = 1; dsp->cur.exp_block = 0; dsp->cur.exp_param = 0;
            }
            dsp->cur.exp_min = 0; dsp->cur.exp_max = 100;
            SDL_UnlockMutex(ah->lock);
            emu_ui_toast(ui, "EXP1 linked to Poly Whammy Position!");
            return;
        }
    } else if (ui->screen == UI_SCREEN_TUNER) {
        if (pt_in(mx, my, SCR_X + SCR_W * 0.5f - 100, SCR_Y + 340, 200, 44)) {
            SDL_LockMutex(ah->lock); dsp->tuner_mute = !dsp->tuner_mute; SDL_UnlockMutex(ah->lock);
            return;
        }
    } else if (ui->screen == UI_SCREEN_PRESETS) {
        int cols = 4;
        float view_h = 348.0f;
        float sb_x = SCR_X + SCR_W - 24.0f;
        float gx = SCR_X + 18.0f, gy = SCR_Y + 52.0f;
        float cw = (sb_x - 6.0f - gx) / (float)cols;
        float rh = 38.0f;
        if (pt_in(mx, my, sb_x - 4.0f, gy, 18.0f, view_h)) {
            ui->drag_kind = 7;
            int total_rows = (EMU_TOTAL_PRESETS + cols - 1) / cols;
            float max_sc = fmaxf(0.0f, (float)total_rows * rh - view_h);
            float t = (my - gy) / view_h;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            ui->preset_scroll_target = ui->preset_scroll_y = t * max_sc;
            return;
        }
        if (mx >= gx && mx < sb_x - 4.0f && my >= gy && my < gy + view_h) {
            int c = (int)((mx - gx) / cw);
            int r = (int)((my - gy + ui->preset_scroll_y) / rh);
            if (c >= 0 && c < cols && r >= 0) {
                int idx = r * cols + c;
                if (idx >= 0 && idx < EMU_TOTAL_PRESETS) {
                    SDL_LockMutex(ah->lock); emu_dsp_load_preset(dsp, idx); SDL_UnlockMutex(ah->lock);
                    ui->screen = UI_SCREEN_HOME;
                }
            }
        }
    }
}

/* ============================================================================
 * Rendering: Top Bar, Chassis, Touchscreen (5 Screens), Footswitches, EXP Pedal
 * ============================================================================ */

static void draw_vu_bar(SDL_Renderer *r, float x, float y, float w, float h, float level, const char *lbl) {
    draw_text(r, x, y - 14.0f, 1.0f, (Col_t){ 165, 174, 190, 255 }, lbl);
    fill_rect(r, x, y, w, h, (Col_t){ 22, 24, 30, 255 });
    stroke_rect(r, x, y, w, h, (Col_t){ 56, 62, 74, 255 });
    float db_norm = (level > 1e-4f) ? (1.0f + log10f(level) * 0.5f) : 0.0f;
    if (db_norm < 0.0f) db_norm = 0.0f;
    if (db_norm > 1.0f) db_norm = 1.0f;
    int segs = 24;
    float sw = (w - 4.0f) / (float)segs;
    int lit = (int)(db_norm * (float)segs + 0.5f);
    for (int i = 0; i < lit; i++) {
        Col_t c = (i < 16) ? (Col_t){ 56, 214, 112, 255 }
                : ((i < 21) ? (Col_t){ 246, 200, 56, 255 } : (Col_t){ 242, 68, 72, 255 });
        fill_rect(r, x + 2.0f + (float)i * sw, y + 2.0f, sw - 2.0f, h - 4.0f, c);
    }
}

void emu_ui_render(EmuUiState_t *ui, EmuAudioHost_t *ah, SDL_Renderer *r) {
    EmuDspEngine_t *dsp = ah->dsp;
    const SkinTheme_t *sk = &kSkins[ui->skin_idx];
    char buf[128];

    /* Background desk surface */
    fill_rect(r, 0, 0, EMU_WIN_W, EMU_WIN_H, (Col_t){ 14, 16, 20, 255 });

    /* ---- 1. Top Audio / MIDI Host Control Bar ---- */
    fill_rect(r, 0, 0, EMU_WIN_W, TOPBAR_H, (Col_t){ 22, 25, 32, 255 });
    fill_rect(r, 0, TOPBAR_H - 1.0f, EMU_WIN_W, 1.0f, (Col_t){ 50, 56, 68, 255 });

    Col_t active_bg = { 34, 92, 68, 255 };
    Col_t idle_bg   = { 34, 38, 48, 255 };
    Col_t brd       = { 76, 84, 98, 255 };
    Col_t white     = { 240, 244, 252, 255 };

    draw_button(r, 16, 10, 96, 34,
                (ah->source == EMU_SRC_SYNTH && dsp->test_synth_on) ? "DI RIFF *" : "DI RIFF",
                (ah->source == EMU_SRC_SYNTH && dsp->test_synth_on) ? active_bg : idle_bg,
                (ah->source == EMU_SRC_SYNTH && dsp->test_synth_on) ? sk->accent : brd, white, 1.15f);
    draw_button(r, 118, 10, 92, 34,
                (ah->source == EMU_SRC_LIVE) ? "LIVE IN *" : "LIVE IN",
                (ah->source == EMU_SRC_LIVE) ? (Col_t){ 110, 42, 46, 255 } : idle_bg,
                (ah->source == EMU_SRC_LIVE) ? (Col_t){ 255, 92, 92, 255 } : brd, white, 1.15f);
    draw_button(r, 216, 10, 96, 34, "LOAD WAV",
                (ah->source == EMU_SRC_WAV) ? (Col_t){ 42, 66, 110, 255 } : idle_bg, brd, white, 1.15f);
    draw_button(r, 318, 10, 62, 34, ah->wav_playing ? "PAUSE" : "PLAY",
                idle_bg, brd, white, 1.1f);

    snprintf(buf, sizeof(buf), "IN: %.18s", ah->in_dev_count ? ah->in_devs[ah->in_dev_idx].name : "None");
    draw_button(r, 392, 10, 210, 34, buf, idle_bg, brd, (Col_t){ 200, 210, 224, 255 }, 1.05f);

    const char *ch_lbl = (ah->live_mono_ch == 1) ? "CH1" : ((ah->live_mono_ch == 2) ? "CH2" : "L+R");
    draw_button(r, 608, 10, 56, 34, ch_lbl, idle_bg, brd, sk->accent, 1.1f);

    snprintf(buf, sizeof(buf), "OUT: %.17s", ah->out_dev_count ? ah->out_devs[ah->out_dev_idx].name : "None");
    draw_button(r, 670, 10, 210, 34, buf, idle_bg, brd, (Col_t){ 200, 210, 224, 255 }, 1.05f);

    snprintf(buf, sizeof(buf), "IN %.0f%%", dsp->input_gain * 100.0f);
    draw_button(r, 888, 10, 100, 34, buf, idle_bg, brd, white, 1.05f);

    snprintf(buf, sizeof(buf), "DSP %4.1f%% | MIDI:%d", dsp->cpu_load_pct, ah->midi_sources);
    draw_text(r, 998, 20, 1.05f, (Col_t){ 165, 180, 200, 255 }, buf);

    /* ---- 2. Ampero Mini Hardware Enclosure ---- */
    fill_rect(r, CHASSIS_X, CHASSIS_Y, CHASSIS_W, CHASSIS_H, sk->chassis);
    stroke_rect(r, CHASSIS_X, CHASSIS_Y, CHASSIS_W, CHASSIS_H, sk->chassis_hi);
    stroke_rect(r, CHASSIS_X + 2, CHASSIS_Y + 2, CHASSIS_W - 4, CHASSIS_H - 4, (Col_t){ 20, 22, 26, 255 });

    /* Brand Header */
    draw_text(r, CHASSIS_X + 38, CHASSIS_Y + 18, 1.6f, sk->accent, "HOTONE");
    draw_text(r, CHASSIS_X + 148, CHASSIS_Y + 20, 1.45f, white, "AMPERO MINI");
    draw_text(r, CHASSIS_X + 308, CHASSIS_Y + 25, 1.05f, (Col_t){ 170, 178, 192, 255 }, "MACOS DSP EMULATOR  V2.2");

    /* Global Bypass button + Master Volume physical knob */
    draw_button(r, CHASSIS_X + CHASSIS_W - 180.0f, CHASSIS_Y + 18.0f, 78.0f, 32.0f,
                dsp->global_bypass ? "BYPASS" : "ACTIVE",
                dsp->global_bypass ? (Col_t){ 140, 36, 40, 255 } : (Col_t){ 32, 92, 58, 255 },
                sk->accent, white, 1.1f);
    snprintf(buf, sizeof(buf), "VOL %d", (int)lroundf(dsp->master_vol * 100.0f));
    draw_rotary_knob(r, CHASSIS_X + CHASSIS_W - 64.0f, CHASSIS_Y + 34.0f, 18.0f, dsp->master_vol, sk->accent, NULL, NULL);
    draw_text(r, CHASSIS_X + CHASSIS_W - 92.0f, CHASSIS_Y + 56.0f, 0.95f, (Col_t){ 210, 216, 226, 255 }, buf);

    /* ---- 3. Central Virtual Touchscreen Bezel & Surface ---- */
    fill_rect(r, SCR_X - 10, SCR_Y - 10, SCR_W + 20, SCR_H + 20, (Col_t){ 8, 9, 12, 255 });
    stroke_rect(r, SCR_X - 10, SCR_Y - 10, SCR_W + 20, SCR_H + 20, (Col_t){ 70, 76, 88, 255 });
    fill_rect(r, SCR_X, SCR_Y, SCR_W, SCR_H, (Col_t){ 16, 18, 24, 255 });

    /* Lock DSP snapshot while reading fields for rendering */
    SDL_LockMutex(ah->lock);

    if (ui->screen == UI_SCREEN_HOME) {
        /* Patch Header Bar */
        draw_button(r, SCR_X + 18, SCR_Y + 20, 44, 58, "<", (Col_t){ 28, 32, 42, 255 }, brd, white, 2.0f);
        fill_rect(r, SCR_X + 68, SCR_Y + 20, 436, 58, (Col_t){ 24, 27, 36, 255 });
        stroke_rect(r, SCR_X + 68, SCR_Y + 20, 436, 58, sk->accent);
        draw_text(r, SCR_X + 82, SCR_Y + 30, 3.2f, sk->accent, dsp->cur.label);
        draw_text(r, SCR_X + 182, SCR_Y + 36, 2.0f, white, dsp->cur.name);
        draw_button(r, SCR_X + 510, SCR_Y + 20, 44, 58, ">", (Col_t){ 28, 32, 42, 255 }, brd, white, 2.0f);

        /* Patch Vol & Save */
        fill_rect(r, SCR_X + 572, SCR_Y + 20, 128, 58, (Col_t){ 24, 27, 36, 255 });
        stroke_rect(r, SCR_X + 572, SCR_Y + 20, 128, 58, brd);
        snprintf(buf, sizeof(buf), "PATCH %u", (unsigned)dsp->cur.patch_vol);
        draw_text_centered(r, SCR_X + 636, SCR_Y + 28, 1.15f, (Col_t){ 185, 194, 210, 255 }, buf);
        fill_rect(r, SCR_X + 584, SCR_Y + 52, 104, 12, (Col_t){ 14, 16, 20, 255 });
        fill_rect(r, SCR_X + 584, SCR_Y + 52, 104.0f * (dsp->cur.patch_vol / 100.0f), 12, sk->accent);

        snprintf(buf, sizeof(buf), "SAVE | %u BPM", (unsigned)dsp->cur.bpm);
        draw_button(r, SCR_X + 714, SCR_Y + 20, 132, 58, buf, (Col_t){ 30, 36, 48, 255 }, brd, white, 1.15f);

        /* Signal Chain Label */
        draw_text(r, SCR_X + 20, SCR_Y + 102, 1.15f, (Col_t){ 150, 160, 178, 255 },
                  "SIGNAL CHAIN  (click block to edit, click LED or right-click to bypass)");

        /* Connecting line behind the 9 blocks */
        fill_rect(r, SCR_X + 44, SCR_Y + 182, SCR_W - 88, 4, (Col_t){ 72, 80, 96, 255 });

        float tile_w = 84.0f, gap = 8.0f;
        float start_x = SCR_X + (SCR_W - (9 * tile_w + 8 * gap)) * 0.5f;
        float tile_y = SCR_Y + 132.0f, tile_h = 106.0f;
        for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
            int b = dsp->cur.order[pos];
            int on = dsp->cur.enabled[b];
            Col_t bc = kBlockCols[b];
            Col_t bg = on ? (Col_t){ (uint8_t)(bc.r/4), (uint8_t)(bc.g/4), (uint8_t)(bc.b/4), 255 }
                          : (Col_t){ 26, 29, 36, 255 };
            Col_t bd = on ? bc : (Col_t){ 62, 68, 78, 255 };
            float tx = start_x + (float)pos * (tile_w + gap);

            fill_rect(r, tx, tile_y, tile_w, tile_h, bg);
            stroke_rect(r, tx, tile_y, tile_w, tile_h, bd);
            if (b == ui->selected_block) {
                stroke_rect(r, tx - 2, tile_y - 2, tile_w + 4, tile_h + 4, white);
            }
            /* Top LED bar */
            fill_rect(r, tx + 16, tile_y + 8, tile_w - 32, 7, on ? bc : (Col_t){ 48, 52, 60, 255 });
            /* Block Name */
            draw_text_centered(r, tx + tile_w * 0.5f, tile_y + 34, 1.65f, on ? white : (Col_t){ 120, 128, 142, 255 }, g_emu_block_names[b]);
            /* Active Model short name */
            const char *mname = g_emu_block_effects[b][dsp->cur.model[b]].name;
            char short_nm[12];
            snprintf(short_nm, sizeof(short_nm), "%.9s", mname);
            draw_text_centered(r, tx + tile_w * 0.5f, tile_y + 72, 1.0f, on ? (Col_t){ 224, 232, 244, 255 } : (Col_t){ 96, 102, 114, 255 }, short_nm);
        }

        /* Live Meters & Active Info Box */
        draw_vu_bar(r, SCR_X + 24,  SCR_Y + 286, 250, 22, dsp->meter_in,    "INPUT LEVEL");
        draw_vu_bar(r, SCR_X + 306, SCR_Y + 286, 250, 22, dsp->meter_out_l, "OUTPUT LEFT");
        draw_vu_bar(r, SCR_X + 588, SCR_Y + 286, 250, 22, dsp->meter_out_r, "OUTPUT RIGHT");

        /* Status / Quick Info card */
        fill_rect(r, SCR_X + 24, SCR_Y + 332, SCR_W - 48, 72, (Col_t){ 22, 25, 34, 255 });
        stroke_rect(r, SCR_X + 24, SCR_Y + 332, SCR_W - 48, 72, (Col_t){ 54, 60, 74, 255 });
        if (dsp->cur.exp_mode == 1) {
            int eb = dsp->cur.exp_block, ep = dsp->cur.exp_param;
            const EmuEffectDesc_t *ed = &g_emu_block_effects[eb][dsp->cur.model[eb]];
            snprintf(buf, sizeof(buf), "EXP1 -> %s (%s) : %s = %d%%",
                     g_emu_block_names[eb], ed->name,
                     (ep < ed->num_params) ? ed->param_names[ep] : "-", (int)lroundf(dsp->exp_pedal * 100.0f));
        } else {
            snprintf(buf, sizeof(buf), "EXP1 -> Master Volume (%d%%)", (int)lroundf(dsp->exp_pedal * 100.0f));
        }
        draw_text(r, SCR_X + 40, SCR_Y + 346, 1.25f, sk->accent, buf);
        snprintf(buf, sizeof(buf), "SOURCE: %s  |  WAV: %s  |  MIDI: %s  |  Keys: Left/Right=Patch, Space=Play, B=Bypass, T=Tuner",
                 (ah->source == EMU_SRC_LIVE) ? "LIVE SOUND CARD" : ((ah->source == EMU_SRC_WAV) ? "WAV FILE" : "DI GUITAR RIFF"),
                 ah->wav_filename[0] ? ah->wav_filename : "(drop .wav)", ah->midi_last_msg);
        draw_text(r, SCR_X + 40, SCR_Y + 374, 1.0f, (Col_t){ 172, 182, 200, 255 }, buf);

    } else if (ui->screen == UI_SCREEN_EDIT) {
        /* Top 9-block strip */
        float tile_w = 84.0f, gap = 8.0f;
        float start_x = SCR_X + (SCR_W - (9 * tile_w + 8 * gap)) * 0.5f;
        for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
            int b = dsp->cur.order[pos];
            int on = dsp->cur.enabled[b];
            Col_t bc = kBlockCols[b];
            float tx = start_x + (float)pos * (tile_w + gap);
            fill_rect(r, tx, SCR_Y + 10.0f, tile_w, 46.0f,
                      (b == ui->selected_block) ? (Col_t){ (uint8_t)(bc.r/3), (uint8_t)(bc.g/3), (uint8_t)(bc.b/3), 255 }
                                                : (Col_t){ 24, 27, 34, 255 });
            stroke_rect(r, tx, SCR_Y + 10.0f, tile_w, 46.0f, (b == ui->selected_block) ? white : (on ? bc : brd));
            fill_rect(r, tx + 22, SCR_Y + 15.0f, tile_w - 44, 5.0f, on ? bc : (Col_t){ 50, 54, 62, 255 });
            draw_text_centered(r, tx + tile_w * 0.5f, SCR_Y + 28.0f, 1.3f, on ? white : (Col_t){ 120, 128, 140, 255 }, g_emu_block_names[b]);
        }

        int b = ui->selected_block;
        uint16_t m = dsp->cur.model[b];
        uint16_t cnt = g_emu_block_effect_counts[b];
        const EmuEffectDesc_t *d = &g_emu_block_effects[b][m];
        Col_t bc = kBlockCols[b];

        /* Control Bar: ON/OFF, Chain < >, Model < Name > LIST */
        draw_button(r, SCR_X + 18, SCR_Y + 68, 86, 36, dsp->cur.enabled[b] ? "ON" : "OFF",
                    dsp->cur.enabled[b] ? (Col_t){ 32, 102, 62, 255 } : (Col_t){ 74, 30, 34, 255 }, bc, white, 1.3f);
        draw_button(r, SCR_X + 112, SCR_Y + 68, 44, 36, "<<", idle_bg, brd, white, 1.2f);
        draw_button(r, SCR_X + 160, SCR_Y + 68, 44, 36, ">>", idle_bg, brd, white, 1.2f);

        draw_button(r, SCR_X + 220, SCR_Y + 68, 46, 36, "<", idle_bg, bc, white, 1.5f);
        snprintf(buf, sizeof(buf), "%s  (%u/%u)%s",
                 (b == 4) ? emu_cab_get_slot_name((int)m) : d->name,
                 (unsigned)(m + 1), (unsigned)cnt, d->is_custom ? "  [CUSTOM]" : "");
        draw_button(r, SCR_X + 270, SCR_Y + 68, 398, 36, buf, (Col_t){ 24, 28, 38, 255 }, bc, white, 1.35f);
        draw_button(r, SCR_X + 672, SCR_Y + 68, 46, 36, ">", idle_bg, bc, white, 1.5f);
        draw_button(r, SCR_X + 726, SCR_Y + 68, 120, 36, "ALL MODELS", (Col_t){ 34, 40, 54, 255 }, sk->accent, white, 1.15f);

        /* Rotary Knobs Grid */
        for (int p = 0; p < d->num_params; p++) {
            float kx, ky;
            get_edit_knob_pos(p, d->num_params, &kx, &ky);
            uint16_t val = dsp->cur.params[b][p];
            uint16_t mxv = d->param_max[p] ? d->param_max[p] : 100U;
            float norm = (float)val / (float)mxv;
            char vstr[32];
            emu_format_param_value(b, m, p, val, vstr, sizeof(vstr));
            float rad = (d->num_params <= 10) ? 30.0f : 22.0f;
            draw_rotary_knob(r, kx, ky, rad, norm, bc, d->param_names[p], vstr);
        }

        /* Model Picker Overlay (pixel-smooth clipped scrolling + scrollbar) */
        if (ui->model_list_open) {
            float diff = ui->model_scroll_target - ui->model_scroll_y;
            ui->model_scroll_y = (fabsf(diff) < 0.25f) ? ui->model_scroll_target : (ui->model_scroll_y + diff * 0.30f);

            fill_rect(r, SCR_X + 8, SCR_Y + 8, SCR_W - 16, SCR_H - 56, (Col_t){ 14, 16, 22, 245 });
            stroke_rect(r, SCR_X + 8, SCR_Y + 8, SCR_W - 16, SCR_H - 56, bc);
            snprintf(buf, sizeof(buf), "SELECT %s MODEL (%u total) — scroll / drag bar to browse", g_emu_block_names[b], (unsigned)cnt);
            draw_text(r, SCR_X + 24, SCR_Y + 20, 1.3f, bc, buf);
            draw_button(r, SCR_X + SCR_W - 96, SCR_Y + 12, 82, 30, "CLOSE", (Col_t){ 90, 32, 36, 255 }, brd, white, 1.15f);

            int cols = 3;
            int total_rows = ((int)cnt + cols - 1) / cols;
            float view_h = 340.0f;
            float sb_x = SCR_X + SCR_W - 26.0f;
            float gx = SCR_X + 18.0f, gy = SCR_Y + 52.0f;
            float cw = (sb_x - 6.0f - gx) / (float)cols;
            float rh = 34.0f;
            float content_h = (float)total_rows * rh;
            float max_sc = fmaxf(0.0f, content_h - view_h);
            if (ui->model_scroll_y > max_sc) ui->model_scroll_y = max_sc;
            if (ui->model_scroll_y < 0.0f) ui->model_scroll_y = 0.0f;

            SDL_Rect clip = { (int)gx, (int)gy, (int)(sb_x - 4.0f - gx), (int)view_h };
            SDL_SetRenderClipRect(r, &clip);
            int first_row = (int)(ui->model_scroll_y / rh);
            int last_row  = (int)((ui->model_scroll_y + view_h) / rh) + 1;
            if (first_row < 0) first_row = 0;
            if (last_row > total_rows) last_row = total_rows;
            for (int r_i = first_row; r_i < last_row; r_i++) {
                float ry = gy + (float)r_i * rh - ui->model_scroll_y;
                for (int c_i = 0; c_i < cols; c_i++) {
                    int idx = r_i * cols + c_i;
                    if (idx >= (int)cnt) continue;
                    const char *nm = (b == 4) ? emu_cab_get_slot_name(idx) : g_emu_block_effects[b][idx].name;
                    snprintf(buf, sizeof(buf), "%02d %s", idx + 1, nm);
                    Col_t ibg = (idx == (int)m) ? (Col_t){ (uint8_t)(bc.r/3), (uint8_t)(bc.g/3), (uint8_t)(bc.b/3), 255 }
                                                : (Col_t){ 24, 28, 36, 255 };
                    draw_button(r, gx + c_i * cw + 2, ry + 2, cw - 6, rh - 4, buf,
                                ibg, (idx == (int)m) ? white : (Col_t){ 48, 54, 66, 255 }, white, 1.05f);
                }
            }
            SDL_SetRenderClipRect(r, NULL);

            /* Scrollbar track & thumb */
            fill_rect(r, sb_x, gy, 10.0f, view_h, (Col_t){ 26, 30, 38, 255 });
            if (max_sc > 1.0f) {
                float thumb_h = fmaxf(28.0f, view_h * (view_h / content_h));
                float thumb_y = gy + (ui->model_scroll_y / max_sc) * (view_h - thumb_h);
                fill_rect(r, sb_x + 1.0f, thumb_y, 8.0f, thumb_h, bc);
            }
        }

    } else if (ui->screen == UI_SCREEN_EXP) {
        draw_text(r, SCR_X + 36, SCR_Y + 26, 1.8f, sk->accent, "CTRL / EXP1 PEDAL ASSIGNMENT");
        draw_button(r, SCR_X + 60, SCR_Y + 80, 180, 44, "MODE: VOLUME",
                    dsp->cur.exp_mode == 0 ? active_bg : idle_bg, sk->accent, white, 1.25f);
        draw_button(r, SCR_X + 260, SCR_Y + 80, 220, 44, "MODE: PARAMETER",
                    dsp->cur.exp_mode == 1 ? active_bg : idle_bg, sk->accent, white, 1.25f);

        int eb = dsp->cur.exp_block, ep = dsp->cur.exp_param;
        const EmuEffectDesc_t *ed = &g_emu_block_effects[eb][dsp->cur.model[eb]];
        snprintf(buf, sizeof(buf), "BLOCK: %s (%s)", g_emu_block_names[eb], ed->name);
        draw_button(r, SCR_X + 60, SCR_Y + 170, 260, 44, buf, idle_bg, kBlockCols[eb], white, 1.15f);

        snprintf(buf, sizeof(buf), "PARAM: %s", (ep < ed->num_params) ? ed->param_names[ep] : "None");
        draw_button(r, SCR_X + 340, SCR_Y + 170, 320, 44, buf, idle_bg, kBlockCols[eb], white, 1.15f);

        draw_button(r, SCR_X + 60, SCR_Y + 260, 260, 44, "QUICK-LINK POLY WHAMMY",
                    (Col_t){ 36, 70, 108, 255 }, sk->accent, white, 1.15f);

        draw_text(r, SCR_X + 60, SCR_Y + 332, 1.1f, (Col_t){ 176, 188, 206, 255 },
                  "MIDI Control: CC #11 = EXP1 | CC #93 = Direct Poly Whammy | Pitch Bend = Direct Poly Whammy");
        draw_text(r, SCR_X + 60, SCR_Y + 358, 1.1f, (Col_t){ 176, 188, 206, 255 },
                  "PC 0..102 = Preset Recall | CC 48..56 = Block Bypass | CC 102+105..119 = Block Params");

    } else if (ui->screen == UI_SCREEN_TUNER) {
        draw_text_centered(r, SCR_X + SCR_W * 0.5f, SCR_Y + 24, 1.8f, sk->accent, "CHROMATIC TUNER  (A4 = 440 Hz)");
        Col_t note_col = (dsp->tuner_valid && fabsf(dsp->tuner_cents) < 4.5f)
                       ? (Col_t){ 62, 232, 128, 255 } : white;
        draw_text_centered(r, SCR_X + SCR_W * 0.5f, SCR_Y + 84, 7.0f, note_col, dsp->tuner_note);
        if (dsp->tuner_valid) {
            snprintf(buf, sizeof(buf), "%.1f Hz  (%+.1f cents)", dsp->tuner_freq_hz, dsp->tuner_cents);
        } else {
            snprintf(buf, sizeof(buf), "Play a single string...");
        }
        draw_text_centered(r, SCR_X + SCR_W * 0.5f, SCR_Y + 178, 1.5f, (Col_t){ 185, 196, 214, 255 }, buf);

        /* 21-LED Tuning Meter */
        int segs = 21;
        float sw = 32.0f, sx = SCR_X + (SCR_W - segs * sw) * 0.5f;
        int cur_seg = dsp->tuner_valid ? (10 + (int)lroundf(dsp->tuner_cents / 5.0f)) : -1;
        if (cur_seg < 0 && dsp->tuner_valid) cur_seg = 0;
        if (cur_seg >= segs) cur_seg = segs - 1;
        for (int i = 0; i < segs; i++) {
            int is_ctr = (i == 10);
            int lit = (i == cur_seg);
            Col_t c = lit ? (is_ctr ? (Col_t){ 56, 238, 124, 255 } : (Col_t){ 248, 86, 86, 255 })
                          : (is_ctr ? (Col_t){ 36, 76, 52, 255 }   : (Col_t){ 34, 38, 48, 255 });
            fill_rect(r, sx + i * sw + 3, SCR_Y + 236, sw - 6, is_ctr ? 52 : 34, c);
        }
        draw_button(r, SCR_X + SCR_W * 0.5f - 100, SCR_Y + 340, 200, 44,
                    dsp->tuner_mute ? "OUTPUT: MUTE" : "OUTPUT: THRU",
                    dsp->tuner_mute ? (Col_t){ 108, 36, 40, 255 } : active_bg, sk->accent, white, 1.25f);

    } else if (ui->screen == UI_SCREEN_PRESETS) {
        float diff = ui->preset_scroll_target - ui->preset_scroll_y;
        ui->preset_scroll_y = (fabsf(diff) < 0.25f) ? ui->preset_scroll_target : (ui->preset_scroll_y + diff * 0.30f);

        snprintf(buf, sizeof(buf), "PRESET BANK (%d total: U01-U04 Custom + P01-P99 Factory) — scroll / drag bar to browse", EMU_TOTAL_PRESETS);
        draw_text(r, SCR_X + 20, SCR_Y + 18, 1.25f, sk->accent, buf);
        int cols = 4;
        int total_rows = (EMU_TOTAL_PRESETS + cols - 1) / cols;
        float view_h = 348.0f;
        float sb_x = SCR_X + SCR_W - 24.0f;
        float gx = SCR_X + 18.0f, gy = SCR_Y + 52.0f;
        float cw = (sb_x - 6.0f - gx) / (float)cols;
        float rh = 38.0f;
        float content_h = (float)total_rows * rh;
        float max_sc = fmaxf(0.0f, content_h - view_h);
        if (ui->preset_scroll_y > max_sc) ui->preset_scroll_y = max_sc;
        if (ui->preset_scroll_y < 0.0f) ui->preset_scroll_y = 0.0f;

        SDL_Rect clip = { (int)gx, (int)gy, (int)(sb_x - 4.0f - gx), (int)view_h };
        SDL_SetRenderClipRect(r, &clip);
        int first_row = (int)(ui->preset_scroll_y / rh);
        int last_row  = (int)((ui->preset_scroll_y + view_h) / rh) + 1;
        if (first_row < 0) first_row = 0;
        if (last_row > total_rows) last_row = total_rows;
        for (int r_i = first_row; r_i < last_row; r_i++) {
            float ry = gy + (float)r_i * rh - ui->preset_scroll_y;
            for (int c_i = 0; c_i < cols; c_i++) {
                int idx = r_i * cols + c_i;
                if (idx >= EMU_TOTAL_PRESETS) continue;
                snprintf(buf, sizeof(buf), "%s %.15s", dsp->bank[idx].label, dsp->bank[idx].name);
                Col_t pbg = (idx == dsp->cur_preset_idx) ? (Col_t){ 54, 72, 108, 255 } : (Col_t){ 24, 28, 36, 255 };
                Col_t pbd = (idx < EMU_USER_PRESETS) ? sk->accent : (Col_t){ 52, 58, 70, 255 };
                draw_button(r, gx + c_i * cw + 2, ry + 2, cw - 6, rh - 4, buf, pbg, pbd, white, 1.05f);
            }
        }
        SDL_SetRenderClipRect(r, NULL);

        /* Scrollbar track & thumb */
        fill_rect(r, sb_x, gy, 10.0f, view_h, (Col_t){ 26, 30, 38, 255 });
        if (max_sc > 1.0f) {
            float thumb_h = fmaxf(28.0f, view_h * (view_h / content_h));
            float thumb_y = gy + (ui->preset_scroll_y / max_sc) * (view_h - thumb_h);
            fill_rect(r, sb_x + 1.0f, thumb_y, 8.0f, thumb_h, sk->accent);
        }
    }

    SDL_UnlockMutex(ah->lock);

    /* ---- 4. Touchscreen Bottom Navigation Bar ---- */
    float nav_y = SCR_Y + SCR_H - 44.0f;
    float bw = SCR_W / 6.0f;
    const char *nav_lbls[6] = { "HOME", "EDIT", "CTRL / EXP", "TUNER", "PRESETS", sk->name };
    for (int i = 0; i < 6; i++) {
        int active = ((int)ui->screen == i);
        draw_button(r, SCR_X + i * bw, nav_y, bw, 44.0f, nav_lbls[i],
                    active ? (Col_t){ 40, 48, 66, 255 } : (Col_t){ 20, 22, 30, 255 },
                    active ? sk->accent : (Col_t){ 44, 48, 60, 255 },
                    active ? sk->accent : white, 1.25f);
    }

    /* ---- 5. Dual Hardware Stompbox Footswitches (A / B) ---- */
    float fs_y = CHASSIS_Y + CHASSIS_H - 54.0f;
    float fsa_x = CHASSIS_X + 240.0f, fsb_x = CHASSIS_X + CHASSIS_W - 240.0f;

    /* Footswitch A */
    fill_circle(r, fsa_x, fs_y, 38.0f, sk->accent);
    fill_circle(r, fsa_x, fs_y, 32.0f, (Col_t){ 54, 58, 66, 255 });
    fill_circle(r, fsa_x, fs_y, 24.0f, (Col_t){ 176, 182, 194, 255 });
    fill_circle(r, fsa_x, fs_y, 16.0f, (Col_t){ 214, 220, 232, 255 });
    draw_text_centered(r, fsa_x, fs_y - 54.0f, 1.2f, white, "PATCH -");

    /* Footswitch B */
    fill_circle(r, fsb_x, fs_y, 38.0f, sk->accent);
    fill_circle(r, fsb_x, fs_y, 32.0f, (Col_t){ 54, 58, 66, 255 });
    fill_circle(r, fsb_x, fs_y, 24.0f, (Col_t){ 176, 182, 194, 255 });
    fill_circle(r, fsb_x, fs_y, 16.0f, (Col_t){ 214, 220, 232, 255 });
    draw_text_centered(r, fsb_x, fs_y - 54.0f, 1.2f, white, "PATCH +");

    /* Center TUNER & TAP buttons */
    draw_button(r, CHASSIS_X + CHASSIS_W * 0.5f - 108.0f, CHASSIS_Y + CHASSIS_H - 72.0f, 96.0f, 36.0f,
                "A+B TUNER", dsp->tuner_on ? active_bg : idle_bg, sk->accent, white, 1.1f);
    draw_button(r, CHASSIS_X + CHASSIS_W * 0.5f + 12.0f, CHASSIS_Y + CHASSIS_H - 72.0f, 96.0f, 36.0f,
                "TAP TEMPO", idle_bg, sk->accent, white, 1.1f);

    /* ---- 6. Interactive Expression Pedal (Right Side) ---- */
    fill_rect(r, EXP_X, EXP_Y, EXP_W, EXP_H, (Col_t){ 28, 30, 38, 255 });
    stroke_rect(r, EXP_X, EXP_Y, EXP_W, EXP_H, sk->chassis_hi);
    draw_text_centered(r, EXP_X + EXP_W * 0.5f, EXP_Y + 18, 1.4f, sk->accent, "EXP 1");
    draw_text_centered(r, EXP_X + EXP_W * 0.5f, EXP_Y + 42, 1.0f, (Col_t){ 165, 174, 190, 255 }, "WHAMMY / PEDAL");

    /* Pedal well & treadle */
    float px = EXP_X + 24.0f, py = EXP_Y + 76.0f, pw = EXP_W - 48.0f, ph = 446.0f;
    fill_rect(r, px, py, pw, ph, (Col_t){ 14, 16, 20, 255 });
    stroke_rect(r, px, py, pw, ph, (Col_t){ 62, 68, 80, 255 });

    /* Glowing fill proportional to pedal travel */
    float fill_h = ph * dsp->exp_pedal;
    fill_rect(r, px + 4, py + ph - fill_h, pw - 8, fill_h, (Col_t){ (uint8_t)(sk->accent.r/3), (uint8_t)(sk->accent.g/3), (uint8_t)(sk->accent.b/3), 255 });

    /* Textured rubber treadle grip bars */
    for (int i = 0; i < 16; i++) {
        float gy = py + 18.0f + (float)i * 26.0f;
        fill_rect(r, px + 14, gy, pw - 28, 8.0f, (Col_t){ 42, 46, 56, 255 });
    }
    /* Active position indicator handle */
    float hy = py + ph - fill_h;
    if (hy < py + 8) hy = py + 8;
    if (hy > py + ph - 8) hy = py + ph - 8;
    fill_rect(r, px - 4, hy - 8, pw + 8, 16, sk->accent);
    stroke_rect(r, px - 4, hy - 8, pw + 8, 16, white);

    snprintf(buf, sizeof(buf), "%d%%", (int)lroundf(dsp->exp_pedal * 100.0f));
    draw_text_centered(r, EXP_X + EXP_W * 0.5f, EXP_Y + 538, 2.0f, white, buf);
    draw_button(r, EXP_X + 16,  EXP_Y + 580, 46, 32, "0%",   idle_bg, brd, white, 1.1f);
    draw_button(r, EXP_X + 67,  EXP_Y + 580, 46, 32, "50%",  idle_bg, brd, white, 1.1f);
    draw_button(r, EXP_X + 118, EXP_Y + 580, 46, 32, "100%", idle_bg, brd, white, 1.1f);
    draw_text_centered(r, EXP_X + EXP_W * 0.5f, EXP_Y + 626, 0.95f, (Col_t){ 150, 160, 178, 255 }, "Drag / Scroll / MIDI");

    /* ---- 7. Toast Banner ---- */
    if (ui->toast[0] && SDL_GetTicks() < ui->toast_until_ms) {
        float tw = (float)strlen(ui->toast) * 9.5f + 32.0f;
        if (tw > 820.0f) tw = 820.0f;
        float tx = SCR_X + (SCR_W - tw) * 0.5f;
        fill_rect(r, tx, SCR_Y + SCR_H - 86.0f, tw, 32.0f, (Col_t){ 20, 24, 34, 240 });
        stroke_rect(r, tx, SCR_Y + SCR_H - 86.0f, tw, 32.0f, sk->accent);
        draw_text_centered(r, tx + tw * 0.5f, SCR_Y + SCR_H - 76.0f, 1.15f, white, ui->toast);
    }
}
