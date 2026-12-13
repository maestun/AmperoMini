/* Ampero Mini Authentic Hardware + 480x320 Touchscreen SDL3 UI */
#ifndef EMU_UI_H_
#define EMU_UI_H_

#include <SDL3/SDL.h>
#include "emu_dsp.h"
#include "emu_audio.h"

#define EMU_WIN_W 1180
#define EMU_WIN_H 740

typedef enum {
    UI_SCREEN_HOME    = 0,
    UI_SCREEN_EDIT    = 1,
    UI_SCREEN_EXP     = 2,
    UI_SCREEN_TUNER   = 3,
    UI_SCREEN_PRESETS = 4,
} EmuUiScreen_t;

typedef struct {
    EmuUiScreen_t screen;
    int           skin_idx;         /* 0..6 matching Ampero Mini 7 skin themes */
    int           selected_block;   /* 0..8 */
    int           model_list_open;  /* 1 = show scrollable model picker overlay */
    float         model_scroll_y;
    float         model_scroll_target;
    float         preset_scroll_y;
    float         preset_scroll_target;

    /* Active mouse drag state */
    int           drag_kind;        /* 0=none, 1=knob, 2=exp, 3=master_vol, 4=in_gain, 5=patch_vol, 6=model_sb, 7=preset_sb */
    int           drag_param;
    float         drag_start_y;
    float         drag_start_val;

    /* Toast status notification */
    char          toast[128];
    uint64_t      toast_until_ms;
} EmuUiState_t;

void emu_ui_init(EmuUiState_t *ui);
void emu_ui_toast(EmuUiState_t *ui, const char *msg);
void emu_ui_handle_event(EmuUiState_t *ui, EmuAudioHost_t *ah, const SDL_Event *ev);
void emu_ui_render(EmuUiState_t *ui, EmuAudioHost_t *ah, SDL_Renderer *ren);

#endif /* EMU_UI_H_ */
