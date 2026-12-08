/*
 * Common definitions and shared MainDSP lookup-table declarations for
 * decompiled Ampero Mini DSP effect plugins (extracted from ADSP_Algor.bin).
 *
 * Matches the ABI and runtime environment of MainDSP/Audio/global.h &
 * MainDSP/Config/config.h (44.1 kHz stereo interleaved float frames).
 */

#ifndef DECOMPILED_EFFECT_COMMON_H_
#define DECOMPILED_EFFECT_COMMON_H_

#include <math.h>
#include <stdint.h>
#include <string.h>

#ifndef FS
#define FS 44100.0f
#endif

#ifndef PI
#define PI 3.1415926535f
#endif

#ifndef uchar
#define uchar uint8_t
#endif

/* Standard Ampero Mini DSP plugin entry-point signatures */
typedef void (*decompiled_algor_init_t)(uint16_t *knob, uint16_t *tapTempo);
typedef void (*decompiled_algor_process_t)(float *data,
                                           uint16_t frameSize,
                                           uint16_t *knob,
                                           uchar *bypassType,
                                           uchar *moduleSwitch,
                                           uint16_t *tapTempo,
                                           uint16_t *extParam);

/* Shared curve & filter coefficient tables from MainDSP/Audio/global.c */
extern const float d255; /* 1.0f / 255.0f = 0.0039215686f */
extern const float pow0_1[256];
extern const float pow1_5[256];
extern const float pow2[256];
extern const float pow2_5[256];
extern const float pow3[256];
extern const float pow4[256];
extern const float pow5[256];
extern const float pow6[256];
extern const float A25[256];
extern const float B25[256];
extern const float C25[256];
extern const float volumeline[256];

/* Oversampling & anti-aliasing filter tables from MainDSP/Audio/global.c */
extern const float numAntiAliasing2x15k[6];
extern const float denAntiAliasing2x15k[6];
extern const float numAntiAliasing2x18k[6];
extern const float denAntiAliasing2x18k[6];
extern const float numAntiAliasing4x15k[6];
extern const float denAntiAliasing4x15k[6];
extern const float numAntiAliasing4x18k[6];
extern const float denAntiAliasing4x18k[6];
extern const float coeffAntiAliasing2x15k[40];
extern const float coeffAntiAliasing2x18k[40];
extern const float coeffAntiAliasing4x15k[40];
extern const float coeffAntiAliasing4x18k[40];
extern const float numNl1[2];
extern const float denNl1[1];
extern const float numNl2[3];
extern const float denNl2[2];
extern const float numNl3[4];
extern const float denNl3[3];
extern const float numInDe[3];
extern const float denInDe[2];
extern const float numOutDe[3];
extern const float denOutDe[2];
extern const float gNl15k8X;
extern const float gNl12k8X;
extern const float gNl15k16X;
extern const float gNl12k16X;
extern const float denNl15k8X[2];
extern const float denNl12k8X[2];
extern const float denNl15k16X[2];
extern const float denNl12k16X[2];
extern const float numHpf0[3];
extern const float denHpf0[2];
extern const float denHpf1[2];
extern const float denHpf2[2];
extern const float numInt14K[8][5];
extern const float numInt15K[8][5];
extern const float numInt18K[8][5];
extern const float numDec14K[20];
extern const float numDec15K[20];
extern const float numDec18K[20];

#endif /* DECOMPILED_EFFECT_COMMON_H_ */
