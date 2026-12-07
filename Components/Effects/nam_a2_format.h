/*
 * NAM A2 Lite (.nama2) 二进制捕获格式定义、CRC-32 及 FP16 转换辅助函数。
 * Shared binary format (.nama2), CRC-32, and IEEE 754 fp16->fp32 helpers for MainDSP, MainMCU, and host tools.
 */

#ifndef __NAM_A2_FORMAT_H
#define __NAM_A2_FORMAT_H

#include <stdint.h>

#define NAM_A2_MAGIC                 0x32414D4EU /* 'NMA2' little-endian */
#define NAM_A2_FORMAT_VERSION        1U
#define NAM_A2_MAX_SLOTS             8U
#define NAM_A2_SLOT_BYTES            (32U * 1024U)
#define NAM_A2_NAME_LEN              32U

#define NAM_A2_MAX_ARRAYS            4U
#define NAM_A2_MAX_LAYERS_PER_ARRAY  12U
#define NAM_A2_MAX_CHANNELS          16U
#define NAM_A2_MAX_BOTTLENECK        16U
#define NAM_A2_MAX_KERNEL            5U
#define NAM_A2_MAX_DILATION          512U
#define NAM_A2_MAX_WEIGHTS           16000U
#define NAM_A2_RING_POOL_FLOATS      32768U

/* AMP module index layout: 0..54 built-in, 55..59 legacy Sound Clone, 60..67 NAM A2 Lite */
#define AMP_CLONE_BASE               55U
#define AMP_NAM_A2_BASE              60U
#define AMP_NAM_A2_COUNT             NAM_A2_MAX_SLOTS

/* Header flags */
#define NAM_A2_FLAG_FP16_WEIGHTS     (1U << 0)
#define NAM_A2_FLAG_RESAMPLE_48K     (1U << 1)

/* Portable C99 compile-time assertion (compatible with GCC and Keil ARMCC5) */
#define NAM_A2_STATIC_ASSERT(name, cond) typedef char nam_a2_static_assert_##name[(cond) ? 1 : -1]

/* Activation IDs (matches NAM v0.5 / v0.6 / A2 WaveNet activations) */
typedef enum
{
	NAM_ACT_TANH       = 0,
	NAM_ACT_HARDTANH   = 1,
	NAM_ACT_FASTTANH   = 2,
	NAM_ACT_RELU       = 3,
	NAM_ACT_LEAKY_RELU = 4,
	NAM_ACT_SILU       = 5,
	NAM_ACT_SIGMOID    = 6,
	NAM_ACT_HARDSWISH  = 7,
	NAM_ACT_GELU       = 8,
	NAM_ACT_IDENTITY   = 9
} NamA2Activation_t;

/* 48-byte layer-array descriptor (little-endian, naturally 4-byte aligned) */
typedef struct
{
	uint16_t input_size;
	uint16_t condition_size;
	uint16_t channels;
	uint16_t bottleneck;
	uint16_t head_size;
	uint16_t kernel_size;
	uint8_t  num_layers;
	uint8_t  activation;
	uint8_t  gated;
	uint8_t  head_bias;
	uint8_t  layer1x1_active;
	uint8_t  head1x1_active;
	uint8_t  groups_input;
	uint8_t  reserved;
	float    leaky_slope;
	uint16_t dilations[NAM_A2_MAX_LAYERS_PER_ARRAY];
} NamA2LayerArrayDesc_t;

/* 264-byte file header (72 B fixed + 4 * 48 B layer-array descriptors) */
typedef struct
{
	uint32_t magic;
	uint16_t format_ver;
	uint16_t flags;
	char     name[NAM_A2_NAME_LEN];
	uint32_t sample_rate;
	float    input_gain;
	float    output_gain;
	float    head_scale;
	uint8_t  num_arrays;
	uint8_t  reserved[3];
	uint32_t num_weights;
	uint32_t payload_bytes;
	uint32_t crc32; /* IEEE CRC-32 computed with this field set to 0 */
	NamA2LayerArrayDesc_t arrays[NAM_A2_MAX_ARRAYS];
} NamA2Header_t;

#define NAM_A2_HEADER_SIZE   264U
#define NAM_A2_CRC_OFFSET    68U

NAM_A2_STATIC_ASSERT(array_desc_size, sizeof(NamA2LayerArrayDesc_t) == 48U);
NAM_A2_STATIC_ASSERT(header_size, sizeof(NamA2Header_t) == NAM_A2_HEADER_SIZE);

/* Pure software IEEE 802.3 CRC-32 (zero table RAM footprint) */
static inline uint32_t nam_a2_crc32_update(uint32_t crc, const uint8_t *data, uint32_t len)
{
	uint32_t i;
	uint32_t b;
	crc = ~crc;
	for (i = 0; i < len; i++)
	{
		crc ^= (uint32_t)data[i];
		for (b = 0; b < 8U; b++)
		{
			crc = (crc >> 1) ^ (0xEDB88320U & (0U - (crc & 1U)));
		}
	}
	return ~crc;
}

static inline uint32_t nam_a2_compute_blob_crc32(const uint8_t *blob, uint32_t total_len)
{
	static const uint8_t zero4[4] = {0, 0, 0, 0};
	uint32_t crc = 0U;
	if (total_len < NAM_A2_HEADER_SIZE)
	{
		return 0U;
	}
	crc = nam_a2_crc32_update(crc, blob, NAM_A2_CRC_OFFSET);
	crc = nam_a2_crc32_update(crc, zero4, 4U);
	crc = nam_a2_crc32_update(crc, blob + NAM_A2_CRC_OFFSET + 4U, total_len - (NAM_A2_CRC_OFFSET + 4U));
	return crc;
}

/* Exact IEEE 754 binary16 (fp16) -> binary32 (fp32) conversion */
static inline float nam_a2_fp16_to_fp32(uint16_t h)
{
	uint32_t sign = ((uint32_t)(h & 0x8000U)) << 16;
	uint32_t exp  = (uint32_t)((h >> 10) & 0x1FU);
	uint32_t mant = (uint32_t)(h & 0x03FFU);
	union { uint32_t u; float f; } out;

	if (exp == 0U)
	{
		if (mant == 0U)
		{
			out.u = sign;
		}
		else
		{
			/* Subnormal fp16 -> normalized fp32 */
			exp = 1U;
			while ((mant & 0x0400U) == 0U)
			{
				mant <<= 1;
				exp--;
			}
			mant &= 0x03FFU;
			out.u = sign | ((exp + (127U - 15U)) << 23) | (mant << 13);
		}
	}
	else if (exp == 31U)
	{
		out.u = sign | 0x7F800000U | (mant << 13);
	}
	else
	{
		out.u = sign | ((exp + (127U - 15U)) << 23) | (mant << 13);
	}
	return out.f;
}

/* Compute exact expected fp32 weight count from header descriptors */
static inline uint32_t nam_a2_expected_weights(const NamA2Header_t *hdr)
{
	uint32_t total = 0U;
	uint8_t a;
	if (!hdr || (hdr->num_arrays == 0U) || (hdr->num_arrays > NAM_A2_MAX_ARRAYS))
	{
		return 0U;
	}
	for (a = 0; a < hdr->num_arrays; a++)
	{
		const NamA2LayerArrayDesc_t *arr = &hdr->arrays[a];
		uint32_t c = arr->channels;
		uint32_t b = arr->bottleneck ? arr->bottleneck : c;
		uint32_t g = arr->groups_input ? arr->groups_input : 1U;
		uint32_t conv_out = arr->gated ? (2U * b) : b;
		uint32_t per_layer = 0U;

		if ((c == 0U) || (c > NAM_A2_MAX_CHANNELS) ||
		    (b == 0U) || (b > NAM_A2_MAX_BOTTLENECK) ||
		    (arr->kernel_size == 0U) || (arr->kernel_size > NAM_A2_MAX_KERNEL) ||
		    (arr->num_layers == 0U) || (arr->num_layers > NAM_A2_MAX_LAYERS_PER_ARRAY) ||
		    (arr->input_size == 0U) || (arr->input_size > NAM_A2_MAX_CHANNELS) ||
		    (arr->condition_size == 0U) || (arr->condition_size > NAM_A2_MAX_CHANNELS) ||
		    (arr->head_size == 0U) || (arr->head_size > NAM_A2_MAX_CHANNELS) ||
		    ((c % g) != 0U) || ((conv_out % g) != 0U))
		{
			return 0U;
		}

		/* rechannel: [C x input_size] (no bias) */
		total += c * (uint32_t)arr->input_size;

		/* per-layer: conv [conv_out x (C/g) x K] + bias[conv_out] + input_mixin [conv_out x cond_size] */
		per_layer += conv_out * (c / g) * (uint32_t)arr->kernel_size + conv_out;
		per_layer += conv_out * (uint32_t)arr->condition_size;
		if (arr->layer1x1_active)
		{
			per_layer += c * b + c;
		}
		if (arr->head1x1_active)
		{
			per_layer += (uint32_t)arr->head_size * b + (uint32_t)arr->head_size;
		}
		total += per_layer * (uint32_t)arr->num_layers;

		/* head_rechannel: [head_size x head_in] + optional bias (when head1x1 not active, head_in = b) */
		if (!arr->head1x1_active)
		{
			total += (uint32_t)arr->head_size * b;
			if (arr->head_bias)
			{
				total += (uint32_t)arr->head_size;
			}
		}
	}
	return total;
}

#endif
