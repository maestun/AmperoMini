/* Ampero Mini Full 9-Block DSP Engine (Host Multiplatform Emulation) */
#include "emu_dsp.h"
#include "emu_cab_ir.h"
#include "ext_slots.h"
#include "ThirdParty/Strymon/Shared/metadata.h"
#include "../../Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.h"
#include "../../Components/Effects/ThirdParty/Custom/DualBarberpolePhaser/barber_pha.h"
#include "../../Components/Effects/ThirdParty/Zoom/MS-70CDR/StonePha/stone_pha.h"
#include "../../Components/Effects/ThirdParty/Zoom/MS-70CDR/RackComp/zoom_rack_comp.h"
#include "../../Components/Effects/ThirdParty/Zoom/MS-70CDR/Vibrato/zoom_vibrato.h"
#include "../../Components/Effects/ThirdParty/Zoom/MS-70CDR/PitchShft/zoom_pitch_shft.h"
#include "../../Components/Effects/ThirdParty/Zoom/MS-70CDR/LoFiDelay/zoom_lofi_delay.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

/* ============================================================================
 * Native Custom Effect Host Wrappers (Poly Whammy FX1/FX2/FX3, Stone Pha, NAM)
 * ============================================================================ */

static PolyWhammyState_t g_pw_st[3];
static PolyWhammySdram_t g_pw_sd[3];
static StonePhaState_t       g_stone_st[3];
static BarberPhaState_t      g_barber_st[3];
static ZoomPitchShftState_t  g_zpitch_st[3];
static float                 g_zpitch_sd[3][2U * ZOOM_PITCH_BUF_LEN];
static ZoomVibratoState_t    g_zvib_st[3];
static float                 g_zvib_sd[3][2U * ZOOM_VIBRATO_BUF_LEN];
static ZoomRackCompState_t   g_zcomp_st[2];
static ZoomLoFiDelayState_t  g_zlofi_st;
static float                 g_zlofi_sd[ZOOM_LOFI_DLY_BUF_LEN];

void emu_poly_whammy_fx1_init(uint16_t *knob, uint16_t *tapTempo) {
    poly_whammy_init(&g_pw_st[0], &g_pw_sd[0], sizeof(g_pw_sd[0]), knob, tapTempo);
}
void emu_poly_whammy_fx1_process(float *data, uint16_t frameSize, uint16_t *knob,
                                 uint8_t *bypassType, uint8_t *moduleSwitch,
                                 uint16_t *tapTempo, uint16_t *extParam) {
    poly_whammy_process(&g_pw_st[0], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_poly_whammy_fx2_init(uint16_t *knob, uint16_t *tapTempo) {
    poly_whammy_init(&g_pw_st[1], &g_pw_sd[1], sizeof(g_pw_sd[1]), knob, tapTempo);
}
void emu_poly_whammy_fx2_process(float *data, uint16_t frameSize, uint16_t *knob,
                                 uint8_t *bypassType, uint8_t *moduleSwitch,
                                 uint16_t *tapTempo, uint16_t *extParam) {
    poly_whammy_process(&g_pw_st[1], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_poly_whammy_fx3_init(uint16_t *knob, uint16_t *tapTempo) {
    poly_whammy_init(&g_pw_st[2], &g_pw_sd[2], sizeof(g_pw_sd[2]), knob, tapTempo);
}
void emu_poly_whammy_fx3_process(float *data, uint16_t frameSize, uint16_t *knob,
                                 uint8_t *bypassType, uint8_t *moduleSwitch,
                                 uint16_t *tapTempo, uint16_t *extParam) {
    poly_whammy_process(&g_pw_st[2], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_stone_pha_fx1_init(uint16_t *knob, uint16_t *tapTempo) {
    (void)tapTempo;
    stone_pha_reset(&g_stone_st[0], knob ? knob[0] : 128U, knob ? knob[1] : 0U, knob ? knob[2] : 255U);
}
void emu_stone_pha_fx1_process(float *data, uint16_t frameSize, uint16_t *knob,
                               uint8_t *bypassType, uint8_t *moduleSwitch,
                               uint16_t *tapTempo, uint16_t *extParam) {
    (void)bypassType; (void)tapTempo; (void)extParam;
    uint8_t en = moduleSwitch ? (*moduleSwitch != 0U) : 1U;
    stone_pha_process_block(&g_stone_st[0], data, frameSize,
                            knob ? knob[0] : 128U, knob ? knob[1] : 0U,
                            knob ? knob[2] : 255U, en);
}

void emu_stone_pha_fx2_init(uint16_t *knob, uint16_t *tapTempo) {
    (void)tapTempo;
    stone_pha_reset(&g_stone_st[1], knob ? knob[0] : 128U, knob ? knob[1] : 0U, knob ? knob[2] : 255U);
}
void emu_stone_pha_fx2_process(float *data, uint16_t frameSize, uint16_t *knob,
                               uint8_t *bypassType, uint8_t *moduleSwitch,
                               uint16_t *tapTempo, uint16_t *extParam) {
    (void)bypassType; (void)tapTempo; (void)extParam;
    uint8_t en = moduleSwitch ? (*moduleSwitch != 0U) : 1U;
    stone_pha_process_block(&g_stone_st[1], data, frameSize,
                            knob ? knob[0] : 128U, knob ? knob[1] : 0U,
                            knob ? knob[2] : 255U, en);
}

void emu_stone_pha_init(uint16_t *knob, uint16_t *tapTempo) {
    (void)tapTempo;
    stone_pha_reset(&g_stone_st[2], knob ? knob[0] : 128U, knob ? knob[1] : 0U, knob ? knob[2] : 255U);
}
void emu_stone_pha_process(float *data, uint16_t frameSize, uint16_t *knob,
                           uint8_t *bypassType, uint8_t *moduleSwitch,
                           uint16_t *tapTempo, uint16_t *extParam) {
    (void)bypassType; (void)tapTempo; (void)extParam;
    uint8_t en = moduleSwitch ? (*moduleSwitch != 0U) : 1U;
    stone_pha_process_block(&g_stone_st[2], data, frameSize,
                            knob ? knob[0] : 128U, knob ? knob[1] : 0U,
                            knob ? knob[2] : 255U, en);
}

void emu_barber_pha_fx1_init(uint16_t *knob, uint16_t *tapTempo) {
    barber_pha_init(&g_barber_st[0], NULL, 0U, knob, tapTempo);
}
void emu_barber_pha_fx1_process(float *data, uint16_t frameSize, uint16_t *knob,
                                uint8_t *bypassType, uint8_t *moduleSwitch,
                                uint16_t *tapTempo, uint16_t *extParam) {
    barber_pha_process(&g_barber_st[0], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_barber_pha_fx2_init(uint16_t *knob, uint16_t *tapTempo) {
    barber_pha_init(&g_barber_st[1], NULL, 0U, knob, tapTempo);
}
void emu_barber_pha_fx2_process(float *data, uint16_t frameSize, uint16_t *knob,
                                uint8_t *bypassType, uint8_t *moduleSwitch,
                                uint16_t *tapTempo, uint16_t *extParam) {
    barber_pha_process(&g_barber_st[1], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_barber_pha_fx3_init(uint16_t *knob, uint16_t *tapTempo) {
    barber_pha_init(&g_barber_st[2], NULL, 0U, knob, tapTempo);
}
void emu_barber_pha_fx3_process(float *data, uint16_t frameSize, uint16_t *knob,
                                uint8_t *bypassType, uint8_t *moduleSwitch,
                                uint16_t *tapTempo, uint16_t *extParam) {
    barber_pha_process(&g_barber_st[2], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_z_pitch_fx1_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_pitch_shft_init(&g_zpitch_st[0], g_zpitch_sd[0], sizeof(g_zpitch_sd[0]), knob, tapTempo);
}
void emu_z_pitch_fx1_process(float *data, uint16_t frameSize, uint16_t *knob,
                             uint8_t *bypassType, uint8_t *moduleSwitch,
                             uint16_t *tapTempo, uint16_t *extParam) {
    zoom_pitch_shft_process(&g_zpitch_st[0], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}
void emu_z_pitch_fx2_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_pitch_shft_init(&g_zpitch_st[1], g_zpitch_sd[1], sizeof(g_zpitch_sd[1]), knob, tapTempo);
}
void emu_z_pitch_fx2_process(float *data, uint16_t frameSize, uint16_t *knob,
                             uint8_t *bypassType, uint8_t *moduleSwitch,
                             uint16_t *tapTempo, uint16_t *extParam) {
    zoom_pitch_shft_process(&g_zpitch_st[1], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}
void emu_z_pitch_fx3_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_pitch_shft_init(&g_zpitch_st[2], g_zpitch_sd[2], sizeof(g_zpitch_sd[2]), knob, tapTempo);
}
void emu_z_pitch_fx3_process(float *data, uint16_t frameSize, uint16_t *knob,
                             uint8_t *bypassType, uint8_t *moduleSwitch,
                             uint16_t *tapTempo, uint16_t *extParam) {
    zoom_pitch_shft_process(&g_zpitch_st[2], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_z_vibrato_fx1_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_vibrato_init(&g_zvib_st[0], g_zvib_sd[0], sizeof(g_zvib_sd[0]), knob, tapTempo);
}
void emu_z_vibrato_fx1_process(float *data, uint16_t frameSize, uint16_t *knob,
                               uint8_t *bypassType, uint8_t *moduleSwitch,
                               uint16_t *tapTempo, uint16_t *extParam) {
    zoom_vibrato_process(&g_zvib_st[0], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}
void emu_z_vibrato_fx2_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_vibrato_init(&g_zvib_st[1], g_zvib_sd[1], sizeof(g_zvib_sd[1]), knob, tapTempo);
}
void emu_z_vibrato_fx2_process(float *data, uint16_t frameSize, uint16_t *knob,
                               uint8_t *bypassType, uint8_t *moduleSwitch,
                               uint16_t *tapTempo, uint16_t *extParam) {
    zoom_vibrato_process(&g_zvib_st[1], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}
void emu_z_vibrato_fx3_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_vibrato_init(&g_zvib_st[2], g_zvib_sd[2], sizeof(g_zvib_sd[2]), knob, tapTempo);
}
void emu_z_vibrato_fx3_process(float *data, uint16_t frameSize, uint16_t *knob,
                               uint8_t *bypassType, uint8_t *moduleSwitch,
                               uint16_t *tapTempo, uint16_t *extParam) {
    zoom_vibrato_process(&g_zvib_st[2], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_z_rackcomp_fx1_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_rack_comp_init(&g_zcomp_st[0], NULL, 0U, knob, tapTempo);
}
void emu_z_rackcomp_fx1_process(float *data, uint16_t frameSize, uint16_t *knob,
                                uint8_t *bypassType, uint8_t *moduleSwitch,
                                uint16_t *tapTempo, uint16_t *extParam) {
    zoom_rack_comp_process(&g_zcomp_st[0], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}
void emu_z_rackcomp_fx2_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_rack_comp_init(&g_zcomp_st[1], NULL, 0U, knob, tapTempo);
}
void emu_z_rackcomp_fx2_process(float *data, uint16_t frameSize, uint16_t *knob,
                                uint8_t *bypassType, uint8_t *moduleSwitch,
                                uint16_t *tapTempo, uint16_t *extParam) {
    zoom_rack_comp_process(&g_zcomp_st[1], data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

void emu_z_lofi_dly_init(uint16_t *knob, uint16_t *tapTempo) {
    zoom_lofi_delay_init(&g_zlofi_st, g_zlofi_sd, sizeof(g_zlofi_sd), knob, tapTempo);
}
void emu_z_lofi_dly_process(float *data, uint16_t frameSize, uint16_t *knob,
                            uint8_t *bypassType, uint8_t *moduleSwitch,
                            uint16_t *tapTempo, uint16_t *extParam) {
    zoom_lofi_delay_process(&g_zlofi_st, data, frameSize, knob, bypassType, moduleSwitch, tapTempo, extParam);
}

/* Warm tube-preamp fallback for empty NAM A2 Lite slots (knobs: Gain, Vol, Bass, Mid, Treb) */
static float s_nam_lp_b = 0.0f, s_nam_lp_t = 0.0f;
void emu_nam_a2_init(uint16_t *knob, uint16_t *tapTempo) {
    (void)knob; (void)tapTempo;
    s_nam_lp_b = 0.0f; s_nam_lp_t = 0.0f;
}
void emu_nam_a2_process(float *data, uint16_t frameSize, uint16_t *knob,
                        uint8_t *bypassType, uint8_t *moduleSwitch,
                        uint16_t *tapTempo, uint16_t *extParam) {
    (void)bypassType; (void)tapTempo; (void)extParam;
    if (moduleSwitch && !(*moduleSwitch)) return;
    float gain = 1.0f + 12.0f * ((float)knob[0] / 255.0f);
    float vol  = 0.25f + 1.5f * ((float)knob[1] / 255.0f);
    float bass = ((float)knob[2] / 255.0f - 0.5f) * 1.0f;
    float treb = ((float)knob[4] / 255.0f - 0.5f) * 1.0f;
    for (uint16_t i = 0; i < frameSize; i += 2) {
        float x = data[i] * gain;
        float y = tanhf(x + 0.12f * x * x * (x > 0.0f ? 1.0f : -1.0f));
        s_nam_lp_b += 0.03f * (y - s_nam_lp_b);
        s_nam_lp_t += 0.35f * (y - s_nam_lp_t);
        float out = (y + bass * s_nam_lp_b + treb * (y - s_nam_lp_t)) * vol * 0.65f;
        data[i] = data[i + 1] = out;
    }
}

void emu_bypass_init(uint16_t *knob, uint16_t *tapTempo) { (void)knob; (void)tapTempo; }
void emu_bypass_process(float *data, uint16_t frameSize, uint16_t *knob,
                        uint8_t *bypassType, uint8_t *moduleSwitch,
                        uint16_t *tapTempo, uint16_t *extParam) {
    (void)data; (void)frameSize; (void)knob; (void)bypassType;
    (void)moduleSwitch; (void)tapTempo; (void)extParam;
}

/* ============================================================================
 * MCU -> DSP Parameter Conversion & Display Formatting
 * ============================================================================ */

uint16_t emu_mcu_to_dsp_param(int block, uint16_t model, int param, uint16_t val, const uint16_t *all_mcu_params)
{
    if (block < 0 || block >= EMU_NUM_BLOCKS) return val;
    if (model >= g_emu_block_effect_counts[block]) return val;
    const EmuEffectDesc_t *desc = &g_emu_block_effects[block][model];
    if (param < 0 || param >= desc->num_params) return val;

    /* Special non-linear / physical-unit mappings matching algorithmParaNameConstData.c */
    if (block == 5 && model == 4) { /* Para EQ */
        if (param == 0) return (uint16_t)(((400 - 50) * val) / 35 + 50);
        if (param == 1) return (uint16_t)(val + 1);
        if (param == 3) return (val <= 80) ? (uint16_t)(val == 80 ? 1000 : (val * 10 + 200)) : (uint16_t)(100 * val - 7000);
        if (param == 6) return (uint16_t)(((10000 - 1000) * val) / 90 + 1000);
        if (param == 9) return (uint16_t)(((16000 - 5000) * val) / 110 + 5000);
    }
    if (block == 7 && model <= 16 && param == 2) { /* Stock Delay Time */
        int sync_p = -1;
        if (model <= 7) sync_p = 3;
        else if (model == 8 || model == 10 || model == 13) sync_p = 5;
        else if (model == 11 || model == 12 || model == 14 || model == 15) sync_p = 6;
        else if (model == 16) sync_p = 9;
        uint16_t sync_on = (sync_p >= 0 && all_mcu_params) ? all_mcu_params[sync_p] : 0U;
        if (sync_on == 0U) {
            return (uint16_t)(val + 20U);
        }
        return val;
    }
    if ((block == 0 && model == 51) || (block == 1 && model == 51) || (block == 6 && model == 28)) {
        if (param == 0) return (uint16_t)(val + 80U); /* Sweller Attack ms */
    }
    /* Barber Pha: when Sync (param 4) == 1, Rate (param 0) is raw Subdivision index 0..10 */
    if (((block == 0 && model == 63) || (block == 1 && model == 63) || (block == 6 && model == 32)) && param == 0) {
        if (all_mcu_params && all_mcu_params[4] != 0U) {
            return (val > 10U) ? 10U : val;
        }
    }
    if (block == 4) { /* IR Cab Low Cut / Hi Cut */
        if (param == 5) return (val == 0U) ? 19U : (uint16_t)(val * 5U + 20U);
        if (param == 6) return (val >= 1801U) ? 20001U : (uint16_t)(val * 10U + 2000U);
    }

    uint16_t maxv = desc->param_max[param];
    if (maxv == 100U) {
        return (uint16_t)((val * 255U) / 100U);
    }
    return val;
}

void emu_format_param_value(int block, uint16_t model, int param, uint16_t val, char *out, int out_sz)
{
    static const char *const kMicNames[11] = {
        "Off", "Dyn57", "Dyn58", "Dyn421", "Dyn16", "Dyn112", "Dyn609",
        "Con67", "Con87A", "ConU87", "Rib121"
    };
    if (block < 0 || block >= EMU_NUM_BLOCKS || model >= g_emu_block_effect_counts[block]) {
        snprintf(out, (size_t)out_sz, "%u", (unsigned)val);
        return;
    }
    const EmuEffectDesc_t *desc = &g_emu_block_effects[block][model];
    if (param < 0 || param >= desc->num_params) {
        snprintf(out, (size_t)out_sz, "%u", (unsigned)val);
        return;
    }

    if (AstraCost(block,model)) {
        const char *label=AstraLabel(block,model,param,val);
        if(label)snprintf(out,(size_t)out_sz,"%s",label);
        else snprintf(out,(size_t)out_sz,"%u",(unsigned)val);
        return;
    }
    if (block == EXT_CAT_REVB && (model == REVB_NATIVE_SKY_CLOUD_ID || SkyBankId(model))) {
        const char *choice = sky_choice(model, param, val);
        if (choice) {
            snprintf(out, (size_t)out_sz, "%s", choice);
            return;
        }
        if (param == 1) {
            snprintf(out, (size_t)out_sz, "%u ms", (unsigned)val);
            return;
        }
        if (param == 2 && desc->num_params > 3) {
            float t = (val * 255U / 100U) / 255.f;
            snprintf(out, (size_t)out_sz, "%.2f s", model == REVB_NATIVE_SKY_CLOUD_ID ? 1.f + 49.f * t * t : .2f + 18.8f * t * t);
            return;
        }
    }

    /* Poly Whammy special displays */
    if ((block == 0 && model == 60) || (block == 1 && model == 60) || (block == 6 && model == 31)) {
        if (param == 1) {
            if (val >= 49U) { snprintf(out, (size_t)out_sz, "Dive"); return; }
            int st = (int)val - 24;
            snprintf(out, (size_t)out_sz, "%+d st", st);
            return;
        }
        if (param == 2) {
            int st = (int)val - 24;
            snprintf(out, (size_t)out_sz, "%+d st", st);
            return;
        }
        if (param == 3) {
            int ct = (int)val - 50;
            snprintf(out, (size_t)out_sz, "%+d ct", ct);
            return;
        }
    }
    /* Stock Pitch Shift */
    if ((block == 0 || block == 1) && model == 53 && param == 0) {
        snprintf(out, (size_t)out_sz, "%+d st", (int)val - 24);
        return;
    }
    /* Stone Pha Color */
    if (((block == 0 && model == 62) || (block == 1 && model == 62) || (block == 6 && model == 30)) && param == 1) {
        snprintf(out, (size_t)out_sz, "%u", (unsigned)(val + 1U));
        return;
    }
    /* Barber Pha Rate (0.10..2.00 Hz) & Mode (Dual/Up/Down) */
    if ((block == 0 && model == 63) || (block == 1 && model == 63) || (block == 6 && model == 32)) {
        if (param == 0) {
            uint8_t tmp[12];
            barber_pha_format_rate_hz(val, tmp);
            snprintf(out, (size_t)out_sz, "%s", (const char *)tmp);
            return;
        }
        if (param == 2) {
            static const char *const kBarberModes[3] = { "Dual", "Up", "Down" };
            snprintf(out, (size_t)out_sz, "%s", kBarberModes[val <= 2U ? val : 0U]);
            return;
        }
    }
    /* Zoom MS-70CDR Pitch SHFT */
    if ((block == 0 && model == 64) || (block == 1 && model == 64) || (block == 6 && model == 33)) {
        if (param == 0) {
            static const char *const kZShift[26] = {
                "-12","-11","-10","-9","-8","-7","-6","-5","-4","-3","-2","-1",
                "0","+1","+2","+3","+4","+5","+6","+7","+8","+9","+10","+11","+12","+24"
            };
            snprintf(out, (size_t)out_sz, "%s st", kZShift[val <= 25U ? val : 25U]);
            return;
        }
        if (param == 3) {
            snprintf(out, (size_t)out_sz, "%+d ct", (int)val - 25);
            return;
        }
    }
    /* Zoom MS-70CDR RackComp (Ratio & Attack display 1..10) */
    if ((block == 0 && model == 66) || (block == 1 && model == 66)) {
        if (param == 1 || param == 3) {
            snprintf(out, (size_t)out_sz, "%u", (unsigned)(val + 1U));
            return;
        }
    }
    /* Zoom MS-70CDR Lo-Fi Delay */
    if (block == 7 && model == 18) {
        if (param == 3) {
            static const char *const kZSmpl[15] = {
                "1/128","1/64","1/32","1/24","1/12","1/10","1/9","1/8",
                "1/7","1/6","1/5","1/4","1/3","1/2","1/1"
            };
            snprintf(out, (size_t)out_sz, "%s", kZSmpl[val <= 14U ? val : 14U]);
            return;
        }
        if (param == 4) {
            static const char *const kZBits[21] = {
                "4","4.5","5","5.5","6","6.5","7","7.5","8","9",
                "10","11","12","13","14","15","16","18","20","24","32"
            };
            snprintf(out, (size_t)out_sz, "%s", kZBits[val <= 20U ? val : 20U]);
            return;
        }
        if (param == 7) {
            if (val == 0U) snprintf(out, (size_t)out_sz, "OFF");
            else snprintf(out, (size_t)out_sz, "%u", (unsigned)val);
            return;
        }
        if (param == 8) {
            static const char *const kZVinyl[19] = {
                "OFF","D:1","D:2","D:3","D:4","D:5","D:6","D:7","D:8","D:9",
                "S:1","S:2","S:3","S:4","S:5","S:6","S:7","S:8","S:9"
            };
            snprintf(out, (size_t)out_sz, "%s", kZVinyl[val <= 18U ? val : 18U]);
            return;
        }
    }
    /* Cab IR */
    if (block == 4) {
        if (param == 0) {
            snprintf(out, (size_t)out_sz, "%s", kMicNames[val <= 10U ? val : 0U]);
            return;
        }
        if (param == 5) {
            if (val == 0U) snprintf(out, (size_t)out_sz, "Off");
            else snprintf(out, (size_t)out_sz, "%u Hz", (unsigned)(val * 5U + 20U));
            return;
        }
        if (param == 6) {
            if (val >= 1801U) snprintf(out, (size_t)out_sz, "Off");
            else snprintf(out, (size_t)out_sz, "%u Hz", (unsigned)(val * 10U + 2000U));
            return;
        }
    }
    /* Delay Time ms */
    if (block == 7 && param == 2 && desc->param_max[param] >= 280U) {
        snprintf(out, (size_t)out_sz, "%u ms", (unsigned)(val + 20U));
        return;
    }
    /* On/Off toggle params */
    if (desc->param_max[param] == 1U) {
        snprintf(out, (size_t)out_sz, "%s", val ? "ON" : "OFF");
        return;
    }
    snprintf(out, (size_t)out_sz, "%u", (unsigned)val);
}

/* ============================================================================
 * Factory Preset Bank Loader (Tools/Bin/SysBank.bin) + Showcase User Presets
 * ============================================================================ */

static uint16_t rd_u16_le(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t rd_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void init_blank_preset(EmuPreset_t *p, const char *label, const char *name)
{
    memset(p, 0, sizeof(*p));
    snprintf(p->label, sizeof(p->label), "%s", label);
    snprintf(p->name, sizeof(p->name), "%s", name);
    p->patch_vol = 60;
    p->bpm = 120;
    for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
        p->order[b] = (uint8_t)b;
        p->model[b] = 0;
        p->enabled[b] = 0;
        const EmuEffectDesc_t *d = &g_emu_block_effects[b][0];
        for (int k = 0; k < d->num_params; k++) p->params[b][k] = d->param_defaults[k];
    }
    p->exp_mode = 0;
    p->exp_min = 0;
    p->exp_max = 100;
}

static void preset_set_block(EmuPreset_t *p, int block, uint16_t model, uint8_t en)
{
    if (block < 0 || block >= EMU_NUM_BLOCKS) return;
    if (model >= g_emu_block_effect_counts[block]) model = 0;
    p->model[block] = model;
    p->enabled[block] = en;
    const EmuEffectDesc_t *d = &g_emu_block_effects[block][model];
    for (int k = 0; k < d->num_params; k++) p->params[block][k] = d->param_defaults[k];
}

static void build_user_showcase_presets(EmuDspEngine_t *eng)
{
    /* U01: Poly Whammy +12 Lead (EXP pedal sweeps Heel 0 -> Toe +12 st) */
    EmuPreset_t *p = &eng->bank[0];
    init_blank_preset(p, "U01", "Poly Whammy +12");
    p->patch_vol = 65;
    preset_set_block(p, 0, 60, 1); /* FX1: Poly Whammy */
    p->params[0][0] = 100; /* Position = 100% (toe down +12 st immediately; EXP sweeps 0..100) */
    p->params[0][1] = 36;  /* Shift = +12 st */
    p->params[0][2] = 24;  /* Heel = 0 st */
    p->params[0][4] = 100; /* Mix = 100% */
    preset_set_block(p, 2, 25, 1); /* AMP: Marshell 800 */
    preset_set_block(p, 3, 0,  1); /* NR: Smart Gate */
    p->params[3][0] = 25;
    preset_set_block(p, 4, 24, 1); /* CAB: 4x12 Factory IR */
    preset_set_block(p, 7, 2,  1); /* DLY: Pure Eko */
    p->params[7][0] = 22;
    preset_set_block(p, 8, 3,  1); /* REVB: Plate */
    p->params[8][0] = 25;
    p->exp_mode = 1; p->exp_block = 0; p->exp_param = 0; p->exp_min = 0; p->exp_max = 100;

    /* U02: Poly Drop -6 st (Static -6 semitone polyphonic drop tuning) */
    p = &eng->bank[1];
    init_blank_preset(p, "U02", "Poly Drop -6 st");
    p->patch_vol = 65;
    preset_set_block(p, 0, 60, 1); /* FX1: Poly Whammy */
    p->params[0][0] = 100; /* Position = 100% */
    p->params[0][1] = 18;  /* Shift = -6 st (24 - 6) */
    p->params[0][2] = 24;  /* Heel = 0 st */
    p->params[0][4] = 100; /* Mix = 100% */
    p->params[0][5] = 75;  /* Tone = 75 */
    preset_set_block(p, 1, 0,  1); /* FX2: Green Drive boost */
    p->params[1][0] = 25; p->params[1][1] = 65; p->params[1][2] = 65;
    preset_set_block(p, 2, 43, 1); /* AMP: Rector Dual M */
    preset_set_block(p, 3, 1,  1); /* NR: Fast Gate */
    p->params[3][0] = 35;
    preset_set_block(p, 4, 26, 1); /* CAB: 4x12 */
    preset_set_block(p, 8, 0,  1); /* REVB: Room */
    p->params[8][0] = 18;
    p->exp_mode = 1; p->exp_block = 0; p->exp_param = 0; p->exp_min = 0; p->exp_max = 100;

    /* U03: Dive Bomb Metal (EXP sweeps 0 -> -4 octaves slack-string mute) */
    p = &eng->bank[2];
    init_blank_preset(p, "U03", "Dive Bomb Metal");
    p->patch_vol = 65;
    preset_set_block(p, 0, 60, 1); /* FX1: Poly Whammy */
    p->params[0][0] = 0;   /* Start at Heel (unison) ready to dive! */
    p->params[0][1] = 49;  /* Shift = Dive Bomb */
    p->params[0][4] = 100;
    preset_set_block(p, 2, 36, 1); /* AMP: Eddie 51 */
    preset_set_block(p, 3, 1,  1); /* NR: Fast Gate */
    p->params[3][0] = 30;
    preset_set_block(p, 4, 25, 1); /* CAB: 4x12 */
    preset_set_block(p, 8, 1,  1); /* REVB: Hall */
    p->params[8][0] = 22;
    p->exp_mode = 1; p->exp_block = 0; p->exp_param = 0; p->exp_min = 0; p->exp_max = 100;

    /* U04: Stone Pha Clean (Zoom MS-70CDR Small Stone + Black Twin + Spring) */
    p = &eng->bank[3];
    init_blank_preset(p, "U04", "Stone Pha Clean");
    p->patch_vol = 68;
    preset_set_block(p, 2, 2,  1); /* AMP: Black Twin */
    preset_set_block(p, 4, 8,  1); /* CAB: 2x12 */
    preset_set_block(p, 6, 30, 1); /* FX3: Stone Pha */
    p->params[6][0] = 45; p->params[6][1] = 1; p->params[6][2] = 100; /* Color 2, Blend 100% */
    preset_set_block(p, 7, 3,  1); /* DLY: Analog Eko */
    p->params[7][0] = 26;
    preset_set_block(p, 8, 4,  1); /* REVB: Spring */
    p->params[8][0] = 32;
    p->exp_mode = 0; p->exp_min = 0; p->exp_max = 100;
}

static int load_factory_bank_bin(EmuDspEngine_t *eng, const char *bank_path)
{
    FILE *fp = bank_path ? fopen(bank_path, "rb") : NULL;
    if (!fp) return 0;

    uint8_t raw[556];
    int loaded = 0;
    for (int i = 0; i < EMU_FACTORY_PRESETS; i++) {
        if (fread(raw, 1, sizeof(raw), fp) != sizeof(raw)) break;
        EmuPreset_t *p = &eng->bank[EMU_USER_PRESETS + i];
        char lbl[8];
        snprintf(lbl, sizeof(lbl), "P%02d", i + 1);
        char nm[20];
        memcpy(nm, raw, 19);
        nm[19] = '\0';
        if (nm[0] == '\0' || (uint8_t)nm[0] == 0xFF) snprintf(nm, sizeof(nm), "Factory %02d", i + 1);
        init_blank_preset(p, lbl, nm);

        /* Unpack exact PresetPara_t layout (see Tools/bank_tool.py) */
        /* 0..18: name, 19: vol_pos, 20..21: patch_vol */
        p->patch_vol = rd_u16_le(raw + 20);
        if (p->patch_vol > 100) p->patch_vol = 60;

        /* 22..45: algor_process_sequence[12] (u16), 46..69: load_algor_encode[12] (u16) */
        uint8_t used[EMU_NUM_BLOCKS] = {0};
        int out_pos = 0;
        for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
            uint16_t seq = rd_u16_le(raw + 22 + b * 2);
            if (seq < EMU_NUM_BLOCKS && !used[seq]) {
                p->order[out_pos++] = (uint8_t)seq;
                used[seq] = 1;
            }
        }
        for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
            if (!used[b] && out_pos < EMU_NUM_BLOCKS) p->order[out_pos++] = (uint8_t)b;
        }

        for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
            uint16_t enc = rd_u16_le(raw + 46 + b * 2);
            p->model[b] = emu_decode_algor_id((uint8_t)b, enc);
        }

        /* 70..429: algor_preset_para[12][15] (u16) */
        for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
            const EmuEffectDesc_t *d = &g_emu_block_effects[b][p->model[b]];
            for (int k = 0; k < EMU_MAX_PARAMS; k++) {
                uint16_t v = rd_u16_le(raw + 70 + (b * 15 + k) * 2);
                if (k < d->num_params && v > d->param_max[k]) v = d->param_defaults[k];
                p->params[b][k] = v;
            }
        }

        /* 430..441: algor_off_on[12] (u8) */
        for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
            p->enabled[b] = raw[430 + b] ? 1U : 0U;
        }

        /* 442..445: exp_target[2] (u16) */
        uint16_t exp0_tgt = rd_u16_le(raw + 442);
        p->exp_mode = (exp0_tgt == 1U) ? 1U : 0U;
        p->exp_block = (raw[446] < EMU_NUM_BLOCKS) ? raw[446] : 0U;
        p->exp_param = (raw[462] < EMU_MAX_PARAMS) ? raw[462] : 0U;
        p->exp_min = (raw[476] <= 100) ? raw[476] : 0;
        p->exp_max = (raw[484] <= 100) ? raw[484] : 100;

        /* 530..533: tap_tempo_ms (u32) */
        uint32_t tap_ms = rd_u32_le(raw + 530);
        if (tap_ms >= 240 && tap_ms <= 1500) {
            p->bpm = (uint16_t)(60000U / tap_ms);
        } else {
            p->bpm = 120;
        }
        loaded++;
    }
    fclose(fp);
    return loaded;
}

/* ============================================================================
 * Engine Init, Preset Load, Parameter Control
 * ============================================================================ */

static void sync_block_knobs(EmuDspEngine_t *eng, int b)
{
    uint16_t m = eng->cur.model[b];
    const EmuEffectDesc_t *d = &g_emu_block_effects[b][m];
    for (int k = 0; k < EMU_MAX_PARAMS; k++) {
        if (k < d->num_params) {
            eng->dsp_knobs[b][k] = emu_mcu_to_dsp_param(b, m, k, eng->cur.params[b][k], eng->cur.params[b]);
        } else {
            eng->dsp_knobs[b][k] = 0U;
        }
    }
}

static void init_block_dsp(EmuDspEngine_t *eng, int b)
{
    uint16_t m = eng->cur.model[b];
    if (m >= g_emu_block_effect_counts[b]) m = 0;
    sync_block_knobs(eng, b);
    if (b == 4) {
        emu_cab_select_slot((int)m);
    }
    const EmuEffectDesc_t *d = &g_emu_block_effects[b][m];
    if (AstraCost(b,m)) {
        void *mem = eng->sky_memory;
#if ASTRA_FX2_COUNT
        if(b==1)mem=eng->fx2_astra;
#endif
#if ASTRA_FX3_COUNT
        if(b==6)mem=eng->fx3_astra;
#endif
#if ASTRA_DLY_COUNT
        if(b==7)mem=eng->cap_astra;
#endif
#define BIND(key,block,idx,code,n,cost) if (b==block && m==idx) astra_##key(eng->astra_state[b],mem,n,eng->dsp_knobs[b],&eng->tap_tempo_ms);
        ASTRA_MODELS(BIND)
#undef BIND
        (void)mem;
    } else if (b == EXT_CAT_REVB && m == REVB_NATIVE_SKY_CLOUD_ID) {
        sky_cloud_init(eng->sky_state, eng->sky_memory, sizeof eng->sky_memory,
                       eng->dsp_knobs[b], &eng->tap_tempo_ms);
    } else if (b == EXT_CAT_REVB && SkyBankId(m)) {
        sky_inits[m-REVB_NATIVE_SKY_FIRST](eng->sky_state, eng->sky_memory, sizeof eng->sky_memory,
                                          eng->dsp_knobs[b], &eng->tap_tempo_ms);
    } else if (d->fn_init) {
        d->fn_init(eng->dsp_knobs[b], &eng->tap_tempo_ms);
    }
    eng->loaded_model[b] = (int)m;
}

void emu_dsp_init(EmuDspEngine_t *eng, const char *repo_root_hint)
{
    memset(eng, 0, sizeof(*eng));
    eng->input_gain   = 1.0f;
    eng->master_vol   = 0.78f;
    eng->exp_pedal    = 1.0f;
    eng->tap_tempo_ms = 500;
    snprintf(eng->tuner_note, sizeof(eng->tuner_note), "---");
    for (int b = 0; b < EMU_NUM_BLOCKS; b++) eng->loaded_model[b] = -1;

    /* Locate Tools/Bin/SysWavIR.bin and Tools/Bin/SysBank.bin */
    char ir_path[512], bank_path[512];
    const char *bases[3] = { repo_root_hint ? repo_root_hint : ".", "..", "." };
    int ir_ok = 0, bank_ok = 0;
    for (int i = 0; i < 3; i++) {
        if (!ir_ok) {
            snprintf(ir_path, sizeof(ir_path), "%s/Tools/Bin/SysWavIR.bin", bases[i]);
            if (emu_cab_load_factory_bank(ir_path) > 0) ir_ok = 1;
        }
        if (!bank_ok) {
            snprintf(bank_path, sizeof(bank_path), "%s/Tools/Bin/SysBank.bin", bases[i]);
            int n = load_factory_bank_bin(eng, bank_path);
            if (n > 0) { eng->factory_loaded = n; bank_ok = 1; }
        }
    }
    if (!ir_ok) emu_cab_load_factory_bank(NULL);
    if (!bank_ok) {
        for (int i = 0; i < EMU_FACTORY_PRESETS; i++) {
            char lbl[8], nm[24];
            snprintf(lbl, sizeof(lbl), "P%02d", i + 1);
            snprintf(nm, sizeof(nm), "Factory %02d", i + 1);
            init_blank_preset(&eng->bank[EMU_USER_PRESETS + i], lbl, nm);
        }
    }

    build_user_showcase_presets(eng);
    emu_dsp_load_preset(eng, 0);
}

void emu_dsp_load_preset(EmuDspEngine_t *eng, int preset_idx)
{
    if (preset_idx < 0) preset_idx = EMU_TOTAL_PRESETS - 1;
    if (preset_idx >= EMU_TOTAL_PRESETS) preset_idx = 0;
    eng->cur_preset_idx = preset_idx;
    eng->cur = eng->bank[preset_idx];
    eng->tap_tempo_ms = (eng->cur.bpm >= 40) ? (uint16_t)(60000U / eng->cur.bpm) : 500U;

    /* Sync initial EXP position with preset if Poly Whammy is targeted */
    if (eng->cur.exp_mode == 1 && eng->cur.exp_block < EMU_NUM_BLOCKS && eng->cur.exp_param < EMU_MAX_PARAMS) {
        const EmuEffectDesc_t *d = &g_emu_block_effects[eng->cur.exp_block][eng->cur.model[eng->cur.exp_block]];
        uint16_t mx = d->param_max[eng->cur.exp_param];
        eng->exp_pedal = (mx > 0) ? ((float)eng->cur.params[eng->cur.exp_block][eng->cur.exp_param] / (float)mx) : 1.0f;
    }

    for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
        init_block_dsp(eng, b);
    }
}

void emu_dsp_save_to_current_slot(EmuDspEngine_t *eng)
{
    if (eng->cur_preset_idx >= 0 && eng->cur_preset_idx < EMU_TOTAL_PRESETS) {
        eng->bank[eng->cur_preset_idx] = eng->cur;
    }
}

void emu_dsp_set_block_model(EmuDspEngine_t *eng, int block, uint16_t model)
{
    if (block < 0 || block >= EMU_NUM_BLOCKS) return;
    if (model >= g_emu_block_effect_counts[block]) model = 0;
    eng->cur.model[block] = model;
    const EmuEffectDesc_t *d = &g_emu_block_effects[block][model];
    for (int k = 0; k < EMU_MAX_PARAMS; k++) {
        eng->cur.params[block][k] = (k < d->num_params) ? d->param_defaults[k] : 0U;
    }
    init_block_dsp(eng, block);
}

void emu_dsp_set_block_enabled(EmuDspEngine_t *eng, int block, uint8_t on)
{
    if (block < 0 || block >= EMU_NUM_BLOCKS) return;
    eng->cur.enabled[block] = on ? 1U : 0U;
}

void emu_dsp_set_param(EmuDspEngine_t *eng, int block, int param, uint16_t mcu_val)
{
    if (block < 0 || block >= EMU_NUM_BLOCKS) return;
    uint16_t m = eng->cur.model[block];
    const EmuEffectDesc_t *d = &g_emu_block_effects[block][m];
    if (param < 0 || param >= d->num_params) return;
    if (mcu_val > d->param_max[param]) mcu_val = d->param_max[param];
    eng->cur.params[block][param] = mcu_val;
    sync_block_knobs(eng, block);
}

void emu_dsp_move_block_in_chain(EmuDspEngine_t *eng, int chain_pos, int dir)
{
    int nxt = chain_pos + dir;
    if (chain_pos < 0 || chain_pos >= EMU_NUM_BLOCKS) return;
    if (nxt < 0 || nxt >= EMU_NUM_BLOCKS) return;
    uint8_t tmp = eng->cur.order[chain_pos];
    eng->cur.order[chain_pos] = eng->cur.order[nxt];
    eng->cur.order[nxt] = tmp;
}

/* ============================================================================
 * Expression Pedal & MIDI Control
 * ============================================================================ */

void emu_dsp_set_exp_pedal(EmuDspEngine_t *eng, float pos_0_1)
{
    if (pos_0_1 < 0.0f) pos_0_1 = 0.0f;
    if (pos_0_1 > 1.0f) pos_0_1 = 1.0f;
    eng->exp_pedal = pos_0_1;

    if (eng->cur.exp_mode == 1 && eng->cur.exp_block < EMU_NUM_BLOCKS) {
        int b = eng->cur.exp_block;
        int p = eng->cur.exp_param;
        const EmuEffectDesc_t *d = &g_emu_block_effects[b][eng->cur.model[b]];
        if (p < d->num_params) {
            float lo = (float)eng->cur.exp_min * 0.01f * (float)d->param_max[p];
            float hi = (float)eng->cur.exp_max * 0.01f * (float)d->param_max[p];
            uint16_t v = (uint16_t)lroundf(lo + (hi - lo) * pos_0_1);
            emu_dsp_set_param(eng, b, p, v);
        }
    }
}

static void set_all_poly_whammy_pos(EmuDspEngine_t *eng, uint16_t pos_0_100)
{
    if (pos_0_100 > 100U) pos_0_100 = 100U;
    eng->exp_pedal = (float)pos_0_100 * 0.01f;
    if (eng->cur.model[0] == 60U) emu_dsp_set_param(eng, 0, 0, pos_0_100);
    if (eng->cur.model[1] == 60U) emu_dsp_set_param(eng, 1, 0, pos_0_100);
    if (eng->cur.model[6] == 31U) emu_dsp_set_param(eng, 6, 0, pos_0_100);
}

static uint8_t s_midi_sel_block = 0;

void emu_dsp_midi_cc(EmuDspEngine_t *eng, uint8_t cc, uint8_t val)
{
    if (cc == 11U) { /* EXP1 */
        emu_dsp_set_exp_pedal(eng, (float)val / 127.0f);
    } else if (cc == 93U) { /* MIDI_CC_WHAMMY_PEDAL */
        uint16_t pos = (uint16_t)(((uint32_t)val * 100U + 63U) / 127U);
        set_all_poly_whammy_pos(eng, pos);
    } else if (cc >= 48U && cc <= 56U) {
        emu_dsp_set_block_enabled(eng, (int)(cc - 48U), val >= 64U ? 1U : 0U);
    } else if (cc == 102U && val < EMU_NUM_BLOCKS) {
        s_midi_sel_block = val;
    } else if (cc == 103U && val < g_emu_block_effect_counts[s_midi_sel_block]) {
        emu_dsp_set_block_model(eng, s_midi_sel_block, val);
    } else if (cc == 104U) {
        emu_dsp_set_block_enabled(eng, s_midi_sel_block, val >= 64U ? 1U : 0U);
    } else if (cc >= 105U && cc <= 119U) {
        int p = (int)(cc - 105U);
        const EmuEffectDesc_t *d = &g_emu_block_effects[s_midi_sel_block][eng->cur.model[s_midi_sel_block]];
        if (p < d->num_params) {
            uint16_t v = (uint16_t)(((uint32_t)val * d->param_max[p] + 63U) / 127U);
            emu_dsp_set_param(eng, s_midi_sel_block, p, v);
        }
    }
}

void emu_dsp_midi_pitch_bend(EmuDspEngine_t *eng, uint8_t lsb, uint8_t msb)
{
    uint32_t pb14 = ((uint32_t)(msb & 0x7FU) << 7) | (uint32_t)(lsb & 0x7FU);
    uint16_t pos = (uint16_t)((pb14 * 100U + 8191U) / 16383U);
    set_all_poly_whammy_pos(eng, pos);
}

void emu_dsp_midi_pc(EmuDspEngine_t *eng, uint8_t pc)
{
    int idx = (int)pc;
    if (idx < EMU_TOTAL_PRESETS) emu_dsp_load_preset(eng, idx);
}

static double s_last_tap_sec = -10.0;
void emu_dsp_tap_tempo(EmuDspEngine_t *eng, double now_sec)
{
    double dt = now_sec - s_last_tap_sec;
    s_last_tap_sec = now_sec;
    if (dt >= 0.24 && dt <= 1.50) {
        uint16_t bpm = (uint16_t)lround(60.0 / dt);
        if (bpm < 40) bpm = 40;
        if (bpm > 250) bpm = 250;
        eng->cur.bpm = bpm;
        eng->tap_tempo_ms = (uint16_t)(60000U / bpm);
    }
}

/* ============================================================================
 * Chromatic Guitar Tuner (YIN Difference Function on 2048 samples)
 * ============================================================================ */

static void update_tuner(EmuDspEngine_t *eng)
{
    static const char *const kNotes[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    const int W = 1024;
    const int min_lag = 36;   /* ~1225 Hz */
    const int max_lag = 820;  /* ~53.7 Hz (low A1 / B0 bass) */

    /* Copy newest 2048 samples linearly */
    float x[2048];
    int base = (eng->tuner_wr - 2048) & 4095;
    float energy = 0.0f;
    for (int i = 0; i < 2048; i++) {
        x[i] = eng->tuner_buf[(base + i) & 4095];
        energy += x[i] * x[i];
    }
    if (energy < 0.0004f) {
        eng->tuner_valid = 0;
        snprintf(eng->tuner_note, sizeof(eng->tuner_note), "---");
        eng->tuner_cents = 0.0f;
        return;
    }

    /* YIN cumulative mean normalized difference */
    float d[824];
    float cmnd[824];
    float running = 0.0f;
    d[0] = 0.0f; cmnd[0] = 1.0f;
    int best_lag = -1;
    for (int tau = 1; tau <= max_lag; tau++) {
        float sum = 0.0f;
        for (int j = 0; j < W; j++) {
            float diff = x[j] - x[j + tau];
            sum += diff * diff;
        }
        d[tau] = sum;
        running += sum;
        cmnd[tau] = (running > 1e-12f) ? (sum * (float)tau / running) : 1.0f;
        if (tau >= min_lag && best_lag < 0 && cmnd[tau] < 0.15f) {
            while (tau + 1 <= max_lag && cmnd[tau + 1] < cmnd[tau]) {
                tau++;
                float s2 = 0.0f;
                for (int j = 0; j < W; j++) {
                    float diff = x[j] - x[j + tau];
                    s2 += diff * diff;
                }
                d[tau] = s2; running += s2;
                cmnd[tau] = (running > 1e-12f) ? (s2 * (float)tau / running) : 1.0f;
            }
            best_lag = tau;
            break;
        }
    }

    if (best_lag < min_lag || best_lag >= max_lag) {
        eng->tuner_valid = 0;
        return;
    }

    /* Parabolic interpolation */
    float a = cmnd[best_lag - 1], b = cmnd[best_lag], c = cmnd[best_lag + 1];
    float denom = (a - 2.0f * b + c);
    float shift = (fabsf(denom) > 1e-9f) ? (0.5f * (a - c) / denom) : 0.0f;
    if (shift < -0.5f) shift = -0.5f;
    if (shift >  0.5f) shift =  0.5f;
    float freq = (float)EMU_SAMPLE_RATE / ((float)best_lag + shift);

    float midi_f = 69.0f + 12.0f * log2f(freq / 440.0f);
    int midi_n = (int)lroundf(midi_f);
    float cents = (midi_f - (float)midi_n) * 100.0f;
    int note_idx = ((midi_n % 12) + 12) % 12;
    int oct = (midi_n / 12) - 1;

    eng->tuner_freq_hz = freq;
    eng->tuner_cents   = cents;
    eng->tuner_valid   = 1;
    snprintf(eng->tuner_note, sizeof(eng->tuner_note), "%s%d", kNotes[note_idx], oct);
}

/* ============================================================================
 * Built-in Polyphonic DI Guitar Test Synth (6-string Karplus-Strong Riff)
 * ============================================================================ */

typedef struct {
    float buf[600];
    int   len;
    int   idx;
    float lp;
    int   active;
} KsString_t;

static KsString_t s_ks[6];
static uint32_t   s_ks_rng = 0x12345678U;
static int        s_ks_step = -1;

static float ks_rand(void) {
    s_ks_rng = s_ks_rng * 1664525U + 1013904223U;
    return ((float)((int32_t)(s_ks_rng >> 8)) / 8388608.0f) - 1.0f;
}

static void ks_pluck(int voice, float freq_hz, float vel) {
    if (voice < 0 || voice >= 6) return;
    int len = (int)lroundf((float)EMU_SAMPLE_RATE / freq_hz);
    if (len < 20) len = 20;
    if (len >= 598) len = 598;
    s_ks[voice].len = len;
    s_ks[voice].idx = 0;
    s_ks[voice].lp  = 0.0f;
    s_ks[voice].active = 1;
    float prev = 0.0f;
    for (int i = 0; i < len; i++) {
        float w = ks_rand() * vel;
        prev = 0.5f * w + 0.5f * prev;
        s_ks[voice].buf[i] = prev;
    }
}

void emu_dsp_gen_test_riff(EmuDspEngine_t *eng, float *out_lr)
{
    /* Musical 8-step guitar progression: E5 chord, G#3/B3 arpeggio, A5, B5 */
    static const float kRiff[8][3] = {
        { 164.81f, 246.94f, 329.63f }, /* E5 power chord */
        { 207.65f, 0.0f,    0.0f    }, /* G#3 */
        { 246.94f, 0.0f,    0.0f    }, /* B3 */
        { 329.63f, 246.94f, 164.81f }, /* E major ring */
        { 110.00f, 164.81f, 220.00f }, /* A5 chord */
        { 277.18f, 0.0f,    0.0f    }, /* C#4 */
        { 123.47f, 185.00f, 246.94f }, /* B5 chord */
        { 164.81f, 207.65f, 246.94f }, /* E major triad (polyphonic chord test!) */
    };
    const uint32_t step_samples = 22050U; /* 0.5 sec per step */

    for (int i = 0; i < EMU_BLOCK_FRAMES; i++) {
        uint32_t sc = eng->synth_sample_cnt++;
        int step = (int)((sc / step_samples) % 8U);
        if (step != s_ks_step) {
            s_ks_step = step;
            for (int v = 0; v < 3; v++) {
                if (kRiff[step][v] > 10.0f) {
                    ks_pluck((step * 2 + v) % 6, kRiff[step][v], 0.38f);
                }
            }
        }
        float sum = 0.0f;
        for (int v = 0; v < 6; v++) {
            if (!s_ks[v].active) continue;
            int idx = s_ks[v].idx;
            int nxt = (idx + 1) % s_ks[v].len;
            float y = 0.4985f * (s_ks[v].buf[idx] + s_ks[v].buf[nxt]);
            s_ks[v].buf[idx] = y;
            s_ks[v].idx = nxt;
            sum += y;
        }
        out_lr[2 * i]     = sum;
        out_lr[2 * i + 1] = sum;
    }
}

/* ============================================================================
 * Real-Time 64-Frame Stereo Audio Processing Pipeline
 * ============================================================================ */

void emu_dsp_process_64(EmuDspEngine_t *eng, const float *in_lr, float *out_lr)
{
    float buf[EMU_BLOCK_FRAMES * 2];
    float in_peak = 0.0f;

    /* 1. Input Gain + Tuner feed */
    for (int i = 0; i < EMU_BLOCK_FRAMES; i++) {
        float l = in_lr[2 * i]     * eng->input_gain;
        float r = in_lr[2 * i + 1] * eng->input_gain;
        buf[2 * i]     = l;
        buf[2 * i + 1] = r;
        float a = fmaxf(fabsf(l), fabsf(r));
        if (a > in_peak) in_peak = a;

        eng->tuner_buf[eng->tuner_wr] = 0.5f * (l + r);
        eng->tuner_wr = (eng->tuner_wr + 1) & 4095;
    }
    eng->meter_in = (in_peak > eng->meter_in) ? in_peak : (eng->meter_in * 0.96f);

    if (eng->tuner_on) {
        eng->tuner_hop += EMU_BLOCK_FRAMES;
        if (eng->tuner_hop >= 1024) {
            eng->tuner_hop = 0;
            update_tuner(eng);
        }
        if (eng->tuner_mute) {
            memset(out_lr, 0, sizeof(buf));
            eng->meter_out_l *= 0.90f;
            eng->meter_out_r *= 0.90f;
            return;
        }
    }

    /* 2. Run 9-block chain in user-configured order */
    if (!eng->global_bypass) {
        for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
            int b = eng->cur.order[pos];
            if (b < 0 || b >= EMU_NUM_BLOCKS) continue;
            uint16_t m = eng->cur.model[b];
            if (m >= g_emu_block_effect_counts[b]) continue;
            const EmuEffectDesc_t *d = &g_emu_block_effects[b][m];
            int sky = b == EXT_CAT_REVB && m == REVB_NATIVE_SKY_CLOUD_ID;
            int bank = b == EXT_CAT_REVB && SkyBankId(m);
            int astra = AstraCost(b,m);
            if (!astra && !sky && !bank && !d->fn_process) continue;

            uint8_t sw = eng->cur.enabled[b];
            /* For non-trail effects, skip cleanly when disabled; Delay/Reverb still run for Trails */
            if (!sw && b != 7 && b != 8) continue;

            if (astra) {
#if ASTRA_FX2_COUNT || ASTRA_FX3_COUNT || ASTRA_DLY_COUNT || USE_FLINT_SPRING || USE_FLINT_PLATE || USE_FLINT_HALL
                astra_process(eng->astra_state[b],buf,EMU_BLOCK_FRAMES*2,eng->dsp_knobs[b],&eng->bypass_type,&sw,&eng->tap_tempo_ms,NULL);
#endif
            } else if (sky)
                sky_cloud_process(eng->sky_state, buf, EMU_BLOCK_FRAMES * 2, eng->dsp_knobs[b],
                                  &eng->bypass_type, &sw, &eng->tap_tempo_ms, NULL);
            else if (bank)
                sky_banks_process(eng->sky_state, buf, EMU_BLOCK_FRAMES * 2, eng->dsp_knobs[b],
                                  &eng->bypass_type, &sw, &eng->tap_tempo_ms, NULL);
            else
                d->fn_process(buf, (uint16_t)(EMU_BLOCK_FRAMES * 2),
                          eng->dsp_knobs[b], &eng->bypass_type, &sw,
                          &eng->tap_tempo_ms, NULL);

            /* Safety NaN/Inf sanitizer between blocks */
            for (int i = 0; i < EMU_BLOCK_FRAMES * 2; i++) {
                if (!isfinite(buf[i])) buf[i] = 0.0f;
                else if (buf[i] > 4.0f) buf[i] = 4.0f;
                else if (buf[i] < -4.0f) buf[i] = -4.0f;
            }
        }
    }

    /* 3. Patch Volume + Master Volume + EXP Volume mode + Soft Output Limiter */
    float exp_vol = (eng->cur.exp_mode == 0)
                  ? ((float)eng->cur.exp_min * 0.01f + ((float)(eng->cur.exp_max - eng->cur.exp_min) * 0.01f) * eng->exp_pedal)
                  : 1.0f;
    float pvol = ((float)eng->cur.patch_vol / 60.0f);
    float gain = pvol * eng->master_vol * exp_vol;

    float pk_l = 0.0f, pk_r = 0.0f;
    for (int i = 0; i < EMU_BLOCK_FRAMES; i++) {
        float l = buf[2 * i]     * gain;
        float r = buf[2 * i + 1] * gain;
        /* Soft safety limiter above +/-0.95 to protect host speakers */
        if (fabsf(l) > 0.95f) l = 0.95f * tanhf(l / 0.95f);
        if (fabsf(r) > 0.95f) r = 0.95f * tanhf(r / 0.95f);
        out_lr[2 * i]     = l;
        out_lr[2 * i + 1] = r;
        if (fabsf(l) > pk_l) pk_l = fabsf(l);
        if (fabsf(r) > pk_r) pk_r = fabsf(r);
    }
    eng->meter_out_l = (pk_l > eng->meter_out_l) ? pk_l : (eng->meter_out_l * 0.96f);
    eng->meter_out_r = (pk_r > eng->meter_out_r) ? pk_r : (eng->meter_out_r * 0.96f);
}

/* ============================================================================
 * Self-Test: Exercises ALL 329 Effect Slots across all 9 Blocks
 * ============================================================================ */

int emu_dsp_self_test_all(EmuDspEngine_t *eng)
{
    int tested = 0;
    int failed = 0;
    float in_lr[EMU_BLOCK_FRAMES * 2];
    float out_lr[EMU_BLOCK_FRAMES * 2];

    for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
        uint16_t cnt = g_emu_block_effect_counts[b];
        for (uint16_t m = 0; m < cnt; m++) {
            /* Disable all blocks except (b, m) */
            for (int ob = 0; ob < EMU_NUM_BLOCKS; ob++) eng->cur.enabled[ob] = 0;
            emu_dsp_set_block_model(eng, b, m);
            emu_dsp_set_block_enabled(eng, b, 1);

            int ok = 1;
            for (int blk = 0; blk < 16; blk++) {
                for (int i = 0; i < EMU_BLOCK_FRAMES; i++) {
                    int n = blk * EMU_BLOCK_FRAMES + i;
                    float s = 0.3f * sinf(2.0f * M_PI_F * 220.0f * (float)n / 44100.0f)
                            + 0.2f * sinf(2.0f * M_PI_F * 440.0f * (float)n / 44100.0f);
                    in_lr[2 * i] = in_lr[2 * i + 1] = s;
                }
                emu_dsp_process_64(eng, in_lr, out_lr);
                for (int i = 0; i < EMU_BLOCK_FRAMES * 2; i++) {
                    if (!isfinite(out_lr[i])) { ok = 0; break; }
                }
                if (!ok) break;
            }
#if ASTRA_FX2_COUNT || ASTRA_FX3_COUNT || ASTRA_DLY_COUNT || USE_FLINT_SPRING || USE_FLINT_PLATE || USE_FLINT_HALL
            if(AstraCost(b,m)&&!astra_ok(eng->astra_state[b]))ok=0;
#endif
            if (b == EXT_CAT_REVB && (m == REVB_NATIVE_SKY_CLOUD_ID || SkyBankId(m))) {
                /* The default 35 ms pre-delay exceeds the 16-block smoke test. */
                memset(in_lr, 0, sizeof in_lr);
                float tail = 0.f;
                for (int blk = 0; blk < 512; ++blk) {
                    emu_dsp_process_64(eng, in_lr, out_lr);
                    for (int i = 0; i < EMU_BLOCK_FRAMES * 2; ++i) {
                        if (!isfinite(out_lr[i])) ok = 0;
                        if (blk > 100) tail += fabsf(out_lr[i]);
                    }
                }
                if (!(tail > 1e-5f)) ok = 0;
                if (SkyBankId(m) && !sky_banks_ok(eng->sky_state)) ok = 0;
            }
            if (!ok) {
                fprintf(stderr, "SELF-TEST FAIL: block %s[%u] (%s)\n",
                        g_emu_block_names[b], (unsigned)m, g_emu_block_effects[b][m].name);
                failed++;
            }
            tested++;
        }
    }
    emu_dsp_load_preset(eng, 0);
    printf("Self-test complete: %d/%d effect slots passed (failed=%d, factory presets=%d)\n",
           tested - failed, tested, failed, eng->factory_loaded);
    return failed;
}
