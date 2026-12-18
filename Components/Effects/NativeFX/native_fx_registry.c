/*
 * 原生多实例 DSP 效果虚表注册表。
 * Unified EffectVTable_t registry for all multi-instance native C effects on MainDSP.
 */

#include "native_fx_registry.h"
#include "ThirdParty/Custom/FDNReverb/FDNReverb.h"
#include "ThirdParty/Custom/DualTapeDelay/DualTapeDelay.h"
#include "ThirdParty/Custom/AsymmetricOverdrive/AsymmetricOverdrive.h"
#include "ThirdParty/Custom/ParametricEQ/ParametricEQ.h"
#include "ThirdParty/Custom/NoiseGate/NoiseGate.h"
#include "ThirdParty/Zoom/MS-70CDR/StonePha/stone_pha.h"
#include "ThirdParty/Zoom/MS-70CDR/RackComp/zoom_rack_comp.h"
#include "ThirdParty/Zoom/MS-70CDR/Vibrato/zoom_vibrato.h"
#include "ThirdParty/Zoom/MS-70CDR/PitchShft/zoom_pitch_shft.h"
#include "ThirdParty/Zoom/MS-70CDR/LoFiDelay/zoom_lofi_delay.h"
#include "ThirdParty/Custom/PolyWhammy/poly_whammy.h"
#include "ThirdParty/Custom/DualBarberpolePhaser/barber_pha.h"
#include "ThirdParty/Strymon/BigSky/sky_cloud.h"
#include "ThirdParty/Strymon/BigSky/sky_banks.h"
#include "ThirdParty/Strymon/Shared/strymon.h"

#ifndef NATIVE_FX_HOST_TEST
#include "cabinet_ir.h"
#include "nam_a2_engine.h"
#endif

/* ---------------- Multi-instance Stone Pha VTable adapter ---------------- */
static void stone_pha_native_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                                  volatile uint16_t *knob, uint16_t *tap_tempo)
{
	StonePhaState_t *st = (StonePhaState_t *)state;
	uint16_t rate  = knob ? knob[0] : 85U;
	uint16_t color = knob ? knob[1] : 0U;
	uint16_t blend = knob ? knob[2] : 255U;
	(void)sdram_buf;
	(void)sdram_bytes;
	(void)tap_tempo;
	if (!st) return;
	stone_pha_reset(st, rate, color, blend);
}

static void stone_pha_native_process(void *state, float *data, uint16_t frame_size,
                                     volatile uint16_t *knob, uint8_t *bypass_type,
                                     uint8_t *module_switch, uint16_t *tap_tempo,
                                     uint16_t *ext_param)
{
	StonePhaState_t *st = (StonePhaState_t *)state;
	uint16_t rate    = knob ? knob[0] : 85U;
	uint16_t color   = knob ? knob[1] : 0U;
	uint16_t blend   = knob ? knob[2] : 255U;
	uint8_t  enabled = module_switch ? (*module_switch != 0U) : 1U;
	(void)bypass_type;
	(void)tap_tempo;
	(void)ext_param;
	if (!st || !data) return;
	stone_pha_process_block(st, data, frame_size, rate, color, blend, enabled);
}

#ifndef NATIVE_FX_HOST_TEST
/* ---------------- NAM A2 Lite VTable adapter (works in any slot) ---------------- */
static void nam_a2_native_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                               volatile uint16_t *knob, uint16_t *tap_tempo)
{
	(void)state;
	(void)sdram_buf;
	(void)sdram_bytes;
	nam_a2_algor_init(knob, tap_tempo);
}

static void nam_a2_native_process(void *state, float *data, uint16_t frame_size,
                                  volatile uint16_t *knob, uint8_t *bypass_type,
                                  uint8_t *module_switch, uint16_t *tap_tempo,
                                  uint16_t *ext_param)
{
	(void)state;
	nam_a2_algor_process(data, frame_size, knob, bypass_type, module_switch, tap_tempo, ext_param);
}
#endif

static const EffectVTable_t s_native_fx_table[] = {
	/* FX1: Poly Whammy (4096-pt phase-locked polyphonic pitch shifter) */
	{
		EXT_CAT_FX1, FX1_NATIVE_POLY_WHAMMY_ID,
		(uint32_t)sizeof(PolyWhammyState_t), (uint32_t)sizeof(PolyWhammySdram_t), 22U,
		poly_whammy_init, poly_whammy_process
	},
	/* FX1: Native 2x Oversampled Overdrive */
	{
		EXT_CAT_FX1, FX1_NATIVE_OD_ID,
		(uint32_t)sizeof(NativeDriveState_t), 0U, 4U,
		native_od_init, native_od_process
	},
	/* FX1: Zoom MS-70CDR Stone Pha (Small Stone 4-stage OTA phaser) */
	{
		EXT_CAT_FX1, FX1_NATIVE_STONE_PHA_ID,
		(uint32_t)sizeof(StonePhaState_t), 0U, 3U,
		stone_pha_native_init, stone_pha_native_process
	},
	/* FX1: Dual Barberpole Phaser (Meris Polymoon-inspired) */
	{
		EXT_CAT_FX1, FX1_NATIVE_BARBER_PHA_ID,
		(uint32_t)sizeof(BarberPhaState_t), 0U, 3U,
		barber_pha_init, barber_pha_process
	},
	/* FX1: Zoom MS-70CDR Pitch SHFT */
	{
		EXT_CAT_FX1, FX1_NATIVE_Z_PITCH_ID,
		(uint32_t)sizeof(ZoomPitchShftState_t), ZOOM_PITCH_SDRAM_BYTES, 4U,
		zoom_pitch_shft_init, zoom_pitch_shft_process
	},
	/* FX1: Zoom MS-70CDR Vibrato */
	{
		EXT_CAT_FX1, FX1_NATIVE_Z_VIBRATO_ID,
		(uint32_t)sizeof(ZoomVibratoState_t), ZOOM_VIBRATO_SDRAM_BYTES, 3U,
		zoom_vibrato_init, zoom_vibrato_process
	},
	/* FX1: Zoom MS-70CDR RackComp */
	{
		EXT_CAT_FX1, FX1_NATIVE_Z_RACKCOMP_ID,
		(uint32_t)sizeof(ZoomRackCompState_t), 0U, 2U,
		zoom_rack_comp_init, zoom_rack_comp_process
	},
	/* FX2: Poly Whammy (4096-pt phase-locked polyphonic pitch shifter) */
	{
		EXT_CAT_FX2, FX2_NATIVE_POLY_WHAMMY_ID,
		(uint32_t)sizeof(PolyWhammyState_t), (uint32_t)sizeof(PolyWhammySdram_t), 22U,
		poly_whammy_init, poly_whammy_process
	},
	/* FX2: Native 2x Oversampled Overdrive */
	{
		EXT_CAT_FX2, FX2_NATIVE_OD_ID,
		(uint32_t)sizeof(NativeDriveState_t), 0U, 4U,
		native_od_init, native_od_process
	},
	/* FX2: Zoom MS-70CDR Stone Pha (Small Stone 4-stage OTA phaser) */
	{
		EXT_CAT_FX2, FX2_NATIVE_STONE_PHA_ID,
		(uint32_t)sizeof(StonePhaState_t), 0U, 3U,
		stone_pha_native_init, stone_pha_native_process
	},
	/* FX2: Dual Barberpole Phaser (Meris Polymoon-inspired) */
	{
		EXT_CAT_FX2, FX2_NATIVE_BARBER_PHA_ID,
		(uint32_t)sizeof(BarberPhaState_t), 0U, 3U,
		barber_pha_init, barber_pha_process
	},
	/* FX2: Zoom MS-70CDR Pitch SHFT */
	{
		EXT_CAT_FX2, FX2_NATIVE_Z_PITCH_ID,
		(uint32_t)sizeof(ZoomPitchShftState_t), ZOOM_PITCH_SDRAM_BYTES, 4U,
		zoom_pitch_shft_init, zoom_pitch_shft_process
	},
	/* FX2: Zoom MS-70CDR Vibrato */
	{
		EXT_CAT_FX2, FX2_NATIVE_Z_VIBRATO_ID,
		(uint32_t)sizeof(ZoomVibratoState_t), ZOOM_VIBRATO_SDRAM_BYTES, 3U,
		zoom_vibrato_init, zoom_vibrato_process
	},
	/* FX2: Zoom MS-70CDR RackComp */
	{
		EXT_CAT_FX2, FX2_NATIVE_Z_RACKCOMP_ID,
		(uint32_t)sizeof(ZoomRackCompState_t), 0U, 2U,
		zoom_rack_comp_init, zoom_rack_comp_process
	},
	/* NR: Native Noise Gate */
	{
		EXT_CAT_NR, NR_NATIVE_GATE_ID,
		(uint32_t)sizeof(NativeGateState_t), 0U, 2U,
		native_gate_init, native_gate_process
	},
	/* EQ: Native 4-Band Stereo Parametric EQ */
	{
		EXT_CAT_EQ, EQ_NATIVE_PEQ_ID,
		(uint32_t)sizeof(NativePeqState_t), 0U, 2U,
		native_peq_init, native_peq_process
	},
	/* FX3/MOD: Zoom MS-70CDR Stone Pha (Small Stone 4-stage OTA phaser) */
	{
		EXT_CAT_FX3, FX3_NATIVE_STONE_PHA_ID,
		(uint32_t)sizeof(StonePhaState_t), 0U, 3U,
		stone_pha_native_init, stone_pha_native_process
	},
	/* FX3/MOD: Poly Whammy (phase-locked polyphonic pitch shifter) */
	{
		EXT_CAT_FX3, FX3_NATIVE_POLY_WHAMMY_ID,
		(uint32_t)sizeof(PolyWhammyState_t), (uint32_t)sizeof(PolyWhammySdram_t), 22U,
		poly_whammy_init, poly_whammy_process
	},
	/* FX3/MOD: Dual Barberpole Phaser (Meris Polymoon-inspired) */
	{
		EXT_CAT_FX3, FX3_NATIVE_BARBER_PHA_ID,
		(uint32_t)sizeof(BarberPhaState_t), 0U, 3U,
		barber_pha_init, barber_pha_process
	},
	/* FX3/MOD: Zoom MS-70CDR Pitch SHFT */
	{
		EXT_CAT_FX3, FX3_NATIVE_Z_PITCH_ID,
		(uint32_t)sizeof(ZoomPitchShftState_t), ZOOM_PITCH_SDRAM_BYTES, 4U,
		zoom_pitch_shft_init, zoom_pitch_shft_process
	},
	/* FX3/MOD: Zoom MS-70CDR Vibrato */
	{
		EXT_CAT_FX3, FX3_NATIVE_Z_VIBRATO_ID,
		(uint32_t)sizeof(ZoomVibratoState_t), ZOOM_VIBRATO_SDRAM_BYTES, 3U,
		zoom_vibrato_init, zoom_vibrato_process
	},
	/* DLY: Native Stereo Dual Tape Delay */
	{
		EXT_CAT_DLY, DLY_NATIVE_TAPE_ID,
		(uint32_t)sizeof(NativeDelayState_t), NATIVE_DLY_SDRAM_BYTES, 5U,
		native_dly_tape_init, native_dly_tape_process
	},
	/* DLY: Zoom MS-70CDR Lo-Fi Delay */
	{
		EXT_CAT_DLY, DLY_NATIVE_Z_LOFI_ID,
		(uint32_t)sizeof(ZoomLoFiDelayState_t), ZOOM_LOFI_DLY_SDRAM_BYTES, 6U,
		zoom_lofi_delay_init, zoom_lofi_delay_process
	},
	/* REVB: Native 8-ch Hadamard FDN Plate Reverb */
	{
		EXT_CAT_REVB, REVB_NATIVE_PLATE_ID,
		(uint32_t)sizeof(NativeReverbState_t), NATIVE_REVB_PLATE_SDRAM_BYTES, 7U,
		native_revb_plate_init, native_revb_process
	},
	/* REVB: Native 8-ch Hadamard FDN Shimmer Reverb */
	{
		EXT_CAT_REVB, REVB_NATIVE_SHIMMER_ID,
		(uint32_t)sizeof(NativeReverbState_t), NATIVE_REVB_SHIMMER_SDRAM_BYTES, 10U,
		native_revb_shimmer_init, native_revb_process
	},
#if USE_SKY_CLOUD
	{
		EXT_CAT_REVB, REVB_NATIVE_SKY_CLOUD_ID,
		SKY_CLOUD_STATE_BYTES, SKY_CLOUD_BYTES, SKY_CLOUD_CPU_PCT,
		sky_cloud_init, sky_cloud_process
	},
#endif
#define SKY_ENTRY(name, i, extra) \
    { EXT_CAT_REVB, ASTRA_SKY_ID_##name, SKY_STATE_BYTES, SKY_BYTES(extra), \
      SKY_BANK_CPU_PCT, sky_##name##_init, sky_banks_process },
    SKY_MODELS(SKY_ENTRY)
#undef SKY_ENTRY
#define ASTRA_ENTRY(key,b,i,code,bytes,cost) { b,i,ASTRA_STATE_BYTES,bytes,cost,astra_##key,astra_process },
    ASTRA_MODELS(ASTRA_ENTRY)
#undef ASTRA_ENTRY
#ifndef NATIVE_FX_HOST_TEST
	/* CAB: Native Multi-Instance Partitioned FFT Cabinet IR (all 70 models) */
	{
		EXT_CAT_CAB, 0xFFFFU,
		(uint32_t)sizeof(CabIrState_t), (uint32_t)sizeof(CabIrSdram_t), 8U,
		cabinet_ir_native_init, cabinet_ir_native_process
	},
	/* AMP: NAM A2 Lite (uses dedicated AMP_SDRAM/AMP_RAM neural arena; works in any slot) */
	{
		EXT_CAT_AMP, AMP_NATIVE_NAM_A2_BASE,
		0U, 0U, 28U,
		nam_a2_native_init, nam_a2_native_process
	},
#endif
};

const EffectVTable_t *NativeFxLookup(uint8_t category, uint16_t effect_id)
{
	uint32_t i;
	uint32_t count = (uint32_t)(sizeof(s_native_fx_table) / sizeof(s_native_fx_table[0]));

	for (i = 0U; i < count; i++)
	{
		const EffectVTable_t *vt = &s_native_fx_table[i];
		if (vt->category != category)
		{
			continue;
		}
		if ((vt->effect_id == effect_id) || (vt->effect_id == 0xFFFFU))
		{
			return vt;
		}
		if ((category == EXT_CAT_AMP) &&
		    (vt->effect_id == AMP_NATIVE_NAM_A2_BASE) &&
		    (effect_id >= AMP_NATIVE_NAM_A2_BASE) && (effect_id < AMP_NATIVE_NAM_A2_END))
		{
			return vt;
		}
	}
	return NULL;
}
