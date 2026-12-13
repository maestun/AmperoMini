/* Hotone Ampero Mini Multiplatform Desktop Emulator (macOS / Linux / Windows)
 * Runs all 151 decompiled stock C99 DSP effects + Poly Whammy + Stone Pha + 60 Factory Cab IRs
 * + 99 Factory Presets with real-time sound card audio I/O, WAV playback/render, and CoreMIDI. */

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emu_dsp.h"
#include "emu_audio.h"
#include "emu_ui.h"

static EmuDspEngine_t g_dsp;
static EmuAudioHost_t g_audio;
static EmuUiState_t   g_ui;

static void print_usage(const char *prog) {
    printf("Hotone Ampero Mini Multiplatform Emulator (V2.2 DSP)\n");
    printf("Usage: %s [options]\n", prog);
    printf("  --preset <N>            Load preset index 0..%d (0..3=U01..U04, 4..102=P01..P99)\n", EMU_TOTAL_PRESETS - 1);
    printf("  --wav <file.wav>        Load and play WAV file on startup\n");
    printf("  --live                  Start directly in real-time sound card input mode\n");
    printf("  --render <in> <out>     Offline headless render of <in.wav> to <out.wav>\n");
    printf("  --self-test             Run headless DSP self-test across all 329 effect slots\n");
    printf("  --help                  Show this message\n");
}

int main(int argc, char **argv)
{
    int preset_idx = 0;
    int self_test = 0;
    int start_live = 0;
    const char *startup_wav = NULL;
    const char *render_in = NULL;
    const char *render_out = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--self-test") == 0) {
            self_test = 1;
        } else if (strcmp(argv[i], "--live") == 0) {
            start_live = 1;
        } else if (strcmp(argv[i], "--preset") == 0 && i + 1 < argc) {
            preset_idx = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--wav") == 0 && i + 1 < argc) {
            startup_wav = argv[++i];
        } else if (strcmp(argv[i], "--render") == 0 && i + 2 < argc) {
            render_in  = argv[++i];
            render_out = argv[++i];
        }
    }

    /* Initialize DSP engine + Factory IRs + Factory Presets */
    emu_dsp_init(&g_dsp, ".");
    if (preset_idx >= 0 && preset_idx < EMU_TOTAL_PRESETS) {
        emu_dsp_load_preset(&g_dsp, preset_idx);
    }

    if (self_test) {
        int fails = emu_dsp_self_test_all(&g_dsp);
        return (fails == 0) ? 0 : 1;
    }

    if (render_in && render_out) {
        printf("Rendering '%s' -> '%s' using preset %s (%s)...\n",
               render_in, render_out, g_dsp.cur.label, g_dsp.cur.name);
        int rc = emu_audio_render_wav(&g_dsp, render_in, render_out);
        if (rc == 0) printf("Render complete: %s\n", render_out);
        return (rc == 0) ? 0 : 1;
    }

    /* Interactive SDL3 GUI + Real-Time Audio + CoreMIDI */
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow(
        "Hotone Ampero Mini — Desktop DSP Emulator",
        EMU_WIN_W, EMU_WIN_H,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, NULL);
    if (!ren) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderLogicalPresentation(ren, EMU_WIN_W, EMU_WIN_H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderVSync(ren, 1);

    emu_ui_init(&g_ui);
    emu_audio_init(&g_audio, &g_dsp);

    if (startup_wav) {
        if (emu_audio_load_wav(&g_audio, startup_wav) == 0) {
            emu_ui_toast(&g_ui, "Loaded startup WAV file");
        }
    } else if (start_live) {
        emu_audio_select_input(&g_audio, 0);
        g_audio.source = EMU_SRC_LIVE;
        emu_ui_toast(&g_ui, "Live Sound Card Input active");
    }

    int running = 1;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) {
                running = 0;
            } else {
                SDL_ConvertEventToRenderCoordinates(ren, &ev);
                emu_ui_handle_event(&g_ui, &g_audio, &ev);
            }
        }

        emu_ui_render(&g_ui, &g_audio, ren);
        SDL_RenderPresent(ren);
        SDL_Delay(8);
    }

    emu_audio_shutdown(&g_audio);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
