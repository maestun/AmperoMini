/*
 * NAM A2 Lite 原生 C/FPU 实时推理引擎接口。
 * Native C/FPU real-time inference engine API for Neural Amp Modeler A2 Lite captures.
 */

#ifndef __NAM_A2_ENGINE_H
#define __NAM_A2_ENGINE_H

#include <stdint.h>
#include "nam_a2_format.h"

#define NAM_A2_BLOCK_SIZE   64U
#define NAM_A2_UP_MAX_BLOCK 72U
#define NAM_A2_SDRAM_REQ    (248U * 1024U)
#define NAM_A2_DTCM_REQ     (6U * 1024U)

typedef struct
{
	float b0, b1, b2, a1, a2;
	float z1, z2;
} NamA2Biquad_t;

typedef struct
{
	uint32_t ring_offset;   /* float offset inside ring_pool */
	uint32_t ring_mask;     /* power-of-2 ring length - 1 */
	uint32_t write_pos;
	uint32_t w_conv;        /* float offsets inside weights[] */
	uint32_t b_conv;
	uint32_t w_mixin;
	uint32_t w_1x1;
	uint32_t b_1x1;
	uint32_t w_head1x1;
	uint32_t b_head1x1;
} NamA2LayerRuntime_t;

typedef struct
{
	uint32_t w_rechannel;
	uint32_t w_head_rechannel;
	uint32_t b_head_rechannel;
	NamA2LayerRuntime_t layers[NAM_A2_MAX_LAYERS_PER_ARRAY];
} NamA2ArrayRuntime_t;

typedef struct
{
	uint8_t  raw_staging[NAM_A2_SLOT_BYTES]; /* 32 KB SPI staging buffer */
	float    weights[NAM_A2_MAX_WEIGHTS];    /* 64 KB expanded fp32 weights */
	float    ring_pool[NAM_A2_RING_POOL_FLOATS]; /* 128 KB causal conv ring buffers */
	float    head_accum[NAM_A2_MAX_CHANNELS * NAM_A2_BLOCK_SIZE];     /* 4 KB */
	float    arr_head_sum[NAM_A2_MAX_BOTTLENECK * NAM_A2_BLOCK_SIZE]; /* 4 KB */
	float    conv_buf[2U * NAM_A2_MAX_BOTTLENECK * NAM_A2_BLOCK_SIZE];/* 8 KB */
	float    layer_next[NAM_A2_MAX_CHANNELS * NAM_A2_BLOCK_SIZE];     /* 4 KB */
	NamA2Header_t       hdr;
	NamA2ArrayRuntime_t arrays[NAM_A2_MAX_ARRAYS];
	uint32_t raw_expected_len;
	volatile uint8_t model_loaded;
	uint8_t  loaded_slot;
	uint8_t  reserved[2];
} NamA2SdramArena_t;

typedef struct
{
	float x_buf[NAM_A2_MAX_CHANNELS * NAM_A2_BLOCK_SIZE]; /* 4096 B hot block buffer */
	float cond_buf[NAM_A2_BLOCK_SIZE];                    /*  256 B */
	float src_up_buf[NAM_A2_UP_MAX_BLOCK];                /*  288 B 44.1->48 kHz scratch */
	float src_dn_buf[NAM_A2_UP_MAX_BLOCK];                /*  288 B 48->44.1 kHz scratch */
	float src_in_hist[4];                                 /*   16 B cubic-Hermite up history */
	float src_out_hist[4];                                /*   16 B cubic-Hermite down history */
	float src_dn_fifo[4];                                 /*   16 B 0..1 sample rational phase FIFO */
	uint16_t src_up_num;                                  /*    2 B exact mod-160 up phase */
	uint16_t src_dn_num;                                  /*    2 B exact mod-147 down phase */
	uint8_t  src_dn_fifo_len;                             /*    1 B */
	uint8_t  src_pad[3];                                  /*    3 B */
	NamA2Biquad_t eq_bass;                                /*   28 B */
	NamA2Biquad_t eq_mid;                                 /*   28 B */
	NamA2Biquad_t eq_treble;                              /*   28 B */
	float gate_env;
	float gate_gain;
	float cached_in_gain;
	float cached_out_gain;
	float cached_gate_thresh;
	uint16_t last_eq_knob[3];
	uint16_t last_gain_knob;
	uint16_t last_vol_knob;
	uint16_t last_gate_knob;
} NamA2DtcmArena_t;

NAM_A2_STATIC_ASSERT(sdram_arena_fits_256k, sizeof(NamA2SdramArena_t) <= (256U * 1024U));
NAM_A2_STATIC_ASSERT(dtcm_arena_fits_6k, sizeof(NamA2DtcmArena_t) <= (6U * 1024U));

typedef struct
{
	NamA2SdramArena_t *sdram;
	NamA2DtcmArena_t  *dtcm;
} NamA2Engine_t;

/* Core engine API (usable on MainDSP and host unit tests) */
int  nam_a2_engine_bind(NamA2Engine_t *eng, void *sdram_buf, uint32_t sdram_bytes,
                        void *dtcm_buf, uint32_t dtcm_bytes);
void nam_a2_engine_reset_state(NamA2Engine_t *eng);
int  nam_a2_engine_load(NamA2Engine_t *eng, const uint8_t *blob, uint32_t len);
void nam_a2_engine_process_mono(NamA2Engine_t *eng, const float *in, float *out,
                                uint32_t num_samples, const uint16_t *knobs);

/* MainDSP integration hooks (bound to AMP_SDRAM_Memory + AMP_Memory) */
#ifndef NAM_A2_HOST_TEST
void nam_a2_dsp_init_arena(void);
void nam_a2_dsp_stage_begin(uint32_t total_len);
void nam_a2_dsp_stage_chunk(uint16_t chunk_idx, const uint8_t *data, uint32_t chunk_bytes);
int  nam_a2_dsp_stage_commit(uint8_t slot_id);
void nam_a2_dsp_invalidate(void);
void nam_a2_algor_init(volatile uint16_t *knob, uint16_t *tapTempo);
void nam_a2_algor_process(float *data, uint16_t frameSize, volatile uint16_t *knob,
                          unsigned char *bypassType, unsigned char *moduleSwitch,
                          uint16_t *tapTempo, uint16_t *extParam);
#endif

#endif
