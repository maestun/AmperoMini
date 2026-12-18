/* Ampero Mini Full 9-Block DSP Engine (Host Multiplatform Emulation) */
#ifndef EMU_DSP_H_
#define EMU_DSP_H_

#include "ThirdParty/Strymon/BigSky/sky_cloud.h"
#include "ThirdParty/Strymon/BigSky/sky_banks.h"
#include "ThirdParty/Strymon/Shared/strymon.h"
#include <stdint.h>
#include "generated_dsp_registry.h"

#define EMU_SAMPLE_RATE    44100
#define EMU_BLOCK_FRAMES   64
#define EMU_USER_PRESETS   4
#define EMU_FACTORY_PRESETS 99
#define EMU_TOTAL_PRESETS  (EMU_USER_PRESETS + EMU_FACTORY_PRESETS)

typedef struct {
    char     label[8];         /* "U01".."U04", "P01".."P99" */
    char     name[24];
    uint16_t patch_vol;        /* 0..100 */
    uint16_t bpm;              /* 40..250 */
    uint8_t  order[EMU_NUM_BLOCKS]; /* Processing order: values 0..8 */
    uint16_t model[EMU_NUM_BLOCKS]; /* Active effect index per block */
    uint8_t  enabled[EMU_NUM_BLOCKS];
    uint16_t params[EMU_NUM_BLOCKS][EMU_MAX_PARAMS]; /* MCU-space values */
    /* EXP1 assignment */
    uint8_t  exp_mode;         /* 0 = Volume, 1 = Block Parameter */
    uint8_t  exp_block;        /* 0..8 */
    uint8_t  exp_param;        /* 0..14 */
    uint8_t  exp_min;          /* 0..100 % */
    uint8_t  exp_max;          /* 0..100 % */
} EmuPreset_t;

typedef struct {
    /* Active preset state */
    EmuPreset_t cur;
    int         cur_preset_idx;
    EmuPreset_t bank[EMU_TOTAL_PRESETS];
    int         factory_loaded;

    /* Per-block DSP converted knobs & dirty/re-init flags */
    uint16_t    dsp_knobs[EMU_NUM_BLOCKS][EMU_MAX_PARAMS];
    int         loaded_model[EMU_NUM_BLOCKS];
    uint8_t     bypass_type;
    uint16_t    tap_tempo_ms;

    /* Master / Hardware controls */
    float       input_gain;    /* 0.25 .. 4.0 */
    float       master_vol;    /* 0.0 .. 1.0 */
    float       exp_pedal;     /* 0.0 .. 1.0 (EXP1 / MIDI) */
    uint8_t     tuner_on;
    uint8_t     tuner_mute;
    uint8_t     global_bypass;

    /* Live Meters (0.0 .. 1.0) */
    float       meter_in;
    float       meter_out_l;
    float       meter_out_r;
    float       cpu_load_pct;

    /* Chromatic Tuner state */
    float       tuner_buf[4096];
    int         tuner_wr;
    int         tuner_hop;
    float       tuner_freq_hz;
    float       tuner_cents;   /* -50 .. +50 */
    char        tuner_note[8]; /* e.g. "E2", "A2", "D3", "---" */
    int         tuner_valid;

    /* Built-in DI Guitar Test Riff Synth (Karplus-Strong) */
    uint8_t     test_synth_on;
    uint32_t    synth_sample_cnt;
    /* Per-engine lifetime, including independent AU instances. */
    uint64_t sky_state[SKY_CLOUD_STATE_BYTES / sizeof(uint64_t)];
    uint64_t sky_memory[SKY_MAX_BYTES / sizeof(uint64_t)];
    uint64_t astra_state[9][ASTRA_STATE_BYTES / 8];
#if ASTRA_FX2_COUNT
    uint64_t fx2_astra[656384/8];
#endif
#if ASTRA_FX3_COUNT
    uint64_t fx3_astra[656384/8];
#endif
#if ASTRA_DLY_COUNT
    uint64_t cap_astra[6553600/8];
#endif
} EmuDspEngine_t;

/* Lifecycle */
void emu_dsp_init(EmuDspEngine_t *eng, const char *repo_root_hint);
void emu_dsp_load_preset(EmuDspEngine_t *eng, int preset_idx);
void emu_dsp_save_to_current_slot(EmuDspEngine_t *eng);

/* Block & Parameter mutation (updates DSP knobs & triggers effect init if model changed) */
void emu_dsp_set_block_model(EmuDspEngine_t *eng, int block, uint16_t model);
void emu_dsp_set_block_enabled(EmuDspEngine_t *eng, int block, uint8_t on);
void emu_dsp_set_param(EmuDspEngine_t *eng, int block, int param, uint16_t mcu_val);
void emu_dsp_move_block_in_chain(EmuDspEngine_t *eng, int chain_pos, int dir); /* dir = -1 or +1 */

/* Expression Pedal & MIDI control */
void emu_dsp_set_exp_pedal(EmuDspEngine_t *eng, float pos_0_1);
void emu_dsp_midi_cc(EmuDspEngine_t *eng, uint8_t cc, uint8_t val);
void emu_dsp_midi_pitch_bend(EmuDspEngine_t *eng, uint8_t lsb, uint8_t msb);
void emu_dsp_midi_pc(EmuDspEngine_t *eng, uint8_t pc);
void emu_dsp_tap_tempo(EmuDspEngine_t *eng, double now_sec);

/* Parameter scaling & UI string formatting */
uint16_t emu_mcu_to_dsp_param(int block, uint16_t model, int param, uint16_t mcu_val, const uint16_t *all_mcu_params);
void     emu_format_param_value(int block, uint16_t model, int param, uint16_t mcu_val, char *out, int out_sz);

/* Real-time 64-frame stereo float processing (in_lr / out_lr have 128 interleaved floats) */
void emu_dsp_process_64(EmuDspEngine_t *eng, const float *in_lr, float *out_lr);

/* Built-in Karplus-Strong polyphonic DI guitar riff generator (64 stereo frames) */
void emu_dsp_gen_test_riff(EmuDspEngine_t *eng, float *out_lr);

/* Headless self-test: runs every single one of the 329 effect slots and verifies finite audio */
int emu_dsp_self_test_all(EmuDspEngine_t *eng);

#endif /* EMU_DSP_H_ */
