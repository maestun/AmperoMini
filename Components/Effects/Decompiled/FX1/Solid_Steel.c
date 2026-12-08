/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Solid Steel (internal: SolidSteel)
 * Primary slot: FX1[33] (size 6520B)
 *   ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: 0x80780000 (unused)
 *   init: 0x00023A85 | process: 0x00023D71
 * Alternate slots:
 *   FX2_DRV[12] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x00029E85, proc=0x0002A171, 6520B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constant (PLUGIN+0x1028 = 0x3B808081 = 1.0f / 255.0f) */
static const float kInv255 = 1.0f / 255.0f;

/*
 * DTCM state layout (FX1_RAM base 0x20016C00, 444 bytes / 111 floats):
 *   +0x000 s_hpfA1          (-0.9997733f, 1st-order DC-block HPF feedback coeff)
 *   +0x004 s_preA1          (-0.9528902f, 1st-order pre-gain shelf feedback coeff)
 *   +0x008 s_wsCurIn        (current waveshaper input sample = preOut * 1.3f)
 *   +0x00C s_wsPrevIn       (previous waveshaper input sample for 4x linear upsampling)
 *   +0x010 s_targetGain     (A25[knob[0]])
 *   +0x014 s_curGain        (cached Gain for lazy pre-gain filter updates)
 *   +0x018 s_targetTone     (B25[knob[1]])
 *   +0x01C s_curTone        (cached Tone for lazy tone filter updates)
 *   +0x020 s_targetMode     ((float)knob[3], 0/1/2 EQ mode)
 *   +0x024 s_curMode        (initialized Mode value)
 *   +0x028 s_targetBlend    ((float)knob[4] / 255.0f, dry/wet blend)
 *   +0x02C s_curBlend       (block-slewed Blend, ±0.005/block)
 *   +0x030 s_targetVol      (A25[knob[2]], output volume)
 *   +0x034 s_curVol         (block-slewed Volume, ±0.005/block)
 *   +0x038 s_hpfX[2]        (DC-block HPF input delay line)
 *   +0x040 s_hpfY[2]        (DC-block HPF output delay line)
 *   +0x048 s_hpfB[2]        (DC-block HPF feedforward coeffs: {0.9998866f, -0.9998866f})
 *   +0x050 s_preX[2]        (pre-gain high-shelf input delay line)
 *   +0x058 s_preY[2]        (pre-gain high-shelf output delay line)
 *   +0x060 s_preB[2]        (pre-gain high-shelf feedforward coeffs)
 *   +0x068 s_mode1A[2]      (Mode 1 biquad feedback coeffs: a1, a2)
 *   +0x070 s_mode2aA[2]     (Mode 2 stage A biquad feedback coeffs: a1, a2)
 *   +0x078 s_mode2bA[2]     (Mode 2 stage B biquad feedback coeffs: a1, a2)
 *   +0x080 s_toneX[3]       (Tone biquad input delay line)
 *   +0x08C s_toneY[3]       (Tone biquad output delay line)
 *   +0x098 s_toneB[3]       (Tone biquad feedforward coeffs)
 *   +0x0A4 s_toneA[3]       (Tone biquad feedback coeffs, a0 unnormalized)
 *   +0x0B0 s_mode1X[3]      (Mode 1 biquad input delay line)
 *   +0x0BC s_mode1Y[3]      (Mode 1 biquad output delay line)
 *   +0x0C8 s_mode1B[3]      (Mode 1 biquad feedforward coeffs)
 *   +0x0D4 s_mode2aX[3]     (Mode 2 stage A biquad input delay line)
 *   +0x0E0 s_mode2aY[3]     (Mode 2 stage A biquad output delay line)
 *   +0x0EC s_mode2aB[3]     (Mode 2 stage A biquad feedforward coeffs)
 *   +0x0F8 s_mode2bX[3]     (Mode 2 stage B biquad input delay line)
 *   +0x104 s_mode2bY[3]     (Mode 2 stage B biquad output delay line)
 *   +0x110 s_mode2bB[3]     (Mode 2 stage B biquad feedforward coeffs)
 *   +0x11C s_aaBuf[40]      (4x anti-aliasing 40-tap FIR delay line)
 */
static float s_hpfA1;
static float s_preA1;
static float s_wsCurIn;
static float s_wsPrevIn;

static float s_targetGain;
static float s_curGain;
static float s_targetTone;
static float s_curTone;
static float s_targetMode;
static float s_curMode;
static float s_targetBlend;
static float s_curBlend;
static float s_targetVol;
static float s_curVol;

static float s_hpfX[2];
static float s_hpfY[2];
static float s_hpfB[2];

static float s_preX[2];
static float s_preY[2];
static float s_preB[2];

static float s_mode1A[2];
static float s_mode2aA[2];
static float s_mode2bA[2];

static float s_toneX[3];
static float s_toneY[3];
static float s_toneB[3];
static float s_toneA[3];

static float s_mode1X[3];
static float s_mode1Y[3];
static float s_mode1B[3];

static float s_mode2aX[3];
static float s_mode2aY[3];
static float s_mode2aB[3];

static float s_mode2bX[3];
static float s_mode2bY[3];
static float s_mode2bB[3];

static float s_aaBuf[40];

static float solid_steel_slew(float current, float target, float step)
{
    if (current == target) {
        return target;
    }
    if (target > current) {
        current += step;
        if (current > target) {
            current = target;
        }
    } else {
        current -= step;
        if (current < target) {
            current = target;
        }
    }
    return current;
}

static void solid_steel_update_pregain(float gain)
{
    s_preB[0] = 1.976445f + 207.7543f * gain;
    s_preB[1] = -1.929335f - 207.7543f * gain;
    s_preA1   = -0.9528902f;
}

static void solid_steel_update_tone(float tone)
{
    float t2 = tone * tone;

    s_toneB[0] =  0.101833f * t2 - 0.101833f * tone - 0.004531166f;
    s_toneB[1] = -0.004276182f;
    s_toneB[2] = -0.101833f * t2 + 0.101833f * tone + 0.0002549845f;

    s_toneA[0] =  t2 - 0.9490835f * tone - 0.09541255f;
    s_toneA[1] = -1.796334f * t2 + 1.796334f * tone + 0.03793767f;
    s_toneA[2] =  0.796334f * t2 - 0.8472505f * tone + 0.04892252f;
}

static float solid_steel_iir1(float in, const float b[2], float a1, float x[2], float y[2])
{
    x[0] = in;
    y[0] = x[0] * b[0] + x[1] * b[1] - y[1] * a1;
    x[1] = x[0];
    y[1] = y[0];
    return y[0];
}

static float solid_steel_biquad_norm(float in,
                                     const float b[3],
                                     const float a[2],
                                     float x[3],
                                     float y[3])
{
    x[0] = in;
    y[0] = x[0] * b[0]
         + x[1] * b[1]
         + x[2] * b[2]
         - y[1] * a[0]
         - y[2] * a[1];

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

/*
 * 6-segment asymmetric rational/polynomial waveshaper with gain-dependent
 * crossfade between low-gain (yA) and high-gain (yB) static transfer curves.
 */
static float solid_steel_waveshape(float x, float wA, float wB)
{
    float ax = (x < 0.0f) ? -x : x;
    float yA = 0.0f;
    float yB = 0.0f;

    if (x < -10.0f) {
        float u = ax * 0.05f;
        float r = ax / (ax + 20.0f);
        yA = -1.2265f - 0.023848f * u + 0.0007149f * u * u
             - 0.46049f * r + 0.14868f * r * r;
        yB = -0.93159f - 0.019057f * u + 0.00069736f * u * u
             - 0.44222f * r + 0.13554f * r * r;
    } else if (x < -0.8f) {
        float u = ax * 0.1f;
        float r = ax / (1.0f + 3.0f * ax);
        yA = 5.3947f - 0.41938f * u + 0.16498f * u * u
             - 42.1935f * r + 68.223f * r * r;
        yB = 1.1116f - 0.20523f * u + 0.068381f * u * u
             - 10.9477f * r + 14.2768f * r * r;
    } else if (x < 0.0f) {
        float x2 = x * x;
        float x3 = x2 * x;
        yA = -0.0869f * x3 - 0.0746f * x2 + 0.9825f * x;
        yB = -0.5812f * x3 - 0.3721f * x2 + 0.9304f * x;
    } else if (x < 0.4f) {
        float x2 = x * x;
        float x3 = x2 * x;
        yA = -0.6352f * x3 + 0.2686f * x2 + 0.9699f * x;
        yB = -2.3592f * x3 + 0.5737f * x2 + 0.9577f * x;
    } else if (x < 8.0f) {
        float u = ax * 0.1f;
        float r = ax / (ax + 0.1f);
        yA = -3.5658f + 0.16876f * u - 0.08061f * u * u
             + 8.0192f * r - 3.8539f * r * r;
        yB = -0.71018f + 0.14449f * u - 0.067693f * u * u
             + 1.7467f * r - 0.57407f * r * r;
    } else {
        float u = ax * 0.05f;
        float r = ax / (ax + 2.0f);
        yA = 1.1889f + 0.014235f * u - 0.00051829f * u * u
             - 1.4948f * r + 1.0644f * r * r;
        yB = 1.0441f + 0.012023f * u - 0.00051962f * u * u
             - 1.5038f * r + 1.0668f * r * r;
    }

    return wB * yB + wA * yA;
}

void Solid_Steel_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_curGain  = A25[knob[0]];
    s_curTone  = B25[knob[1]];
    s_curVol   = A25[knob[2]];
    s_curMode  = (float)knob[3];
    s_curBlend = (float)knob[4] * kInv255;

    s_wsCurIn  = 0.0f;
    s_wsPrevIn = 0.0f;

    /* Clear all filter delay lines */
    s_hpfX[0] = 0.0f; s_hpfX[1] = 0.0f;
    s_hpfY[0] = 0.0f; s_hpfY[1] = 0.0f;
    s_preX[0] = 0.0f; s_preX[1] = 0.0f;
    s_preY[0] = 0.0f; s_preY[1] = 0.0f;

    for (int i = 0; i < 3; i++) {
        s_toneX[i]   = 0.0f; s_toneY[i]   = 0.0f;
        s_mode1X[i]  = 0.0f; s_mode1Y[i]  = 0.0f;
        s_mode2aX[i] = 0.0f; s_mode2aY[i] = 0.0f;
        s_mode2bX[i] = 0.0f; s_mode2bY[i] = 0.0f;
    }
    memset(s_aaBuf, 0, sizeof(s_aaBuf));

    /* Stage 1: Input DC-blocking HPF (~1.6 Hz) */
    s_hpfB[0] =  0.9998866f;
    s_hpfB[1] = -0.9998866f;
    s_hpfA1   = -0.9997733f;

    /* Stage 2: Gain-controlled 1st-order high-shelf pre-amplifier */
    solid_steel_update_pregain(s_curGain);

    /* Stage 4: Tone passive-style biquad */
    solid_steel_update_tone(s_curTone);

    /* Stage 5: Fixed Mode 1 & Mode 2 post-EQ biquad coefficients */
    s_mode1B[0]  =  0.975f;
    s_mode1B[1]  = -1.8957f;
    s_mode1B[2]  =  0.9301f;
    s_mode1A[0]  = -1.8957f;
    s_mode1A[1]  =  0.9052f;

    s_mode2aB[0] =  0.9976f;
    s_mode2aB[1] = -1.9823f;
    s_mode2aB[2] =  0.9862f;
    s_mode2aA[0] = -1.9823f;
    s_mode2aA[1] =  0.9839f;

    s_mode2bB[0] =  1.1477f;
    s_mode2bB[1] = -1.5254f;
    s_mode2bB[2] =  0.5179f;
    s_mode2bA[0] = -1.5254f;
    s_mode2bA[1] =  0.6656f;
}

void Solid_Steel_process(float *data,
                         uint16_t frameSize,
                         uint16_t *knob,
                         uchar *bypassType,
                         uchar *moduleSwitch,
                         uint16_t *tapTempo,
                         uint16_t *extParam)
{
    (void)bypassType;
    (void)tapTempo;
    (void)extParam;

    const float kBlockSlew = 0.005f;
    float wetOut = 0.0f;

    s_targetGain  = A25[knob[0]];
    s_targetTone  = B25[knob[1]];
    s_targetVol   = A25[knob[2]];
    s_targetMode  = (float)knob[3];
    s_targetBlend = (float)knob[4] * kInv255;

    /* Block-rate slew limiting for Volume and Blend */
    s_curVol   = solid_steel_slew(s_curVol, s_targetVol, kBlockSlew);
    s_curBlend = solid_steel_slew(s_curBlend, s_targetBlend, kBlockSlew);

    if ((int16_t)frameSize <= 0) {
        return;
    }

    float dryWeight = 1.0f - s_curBlend;

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch != 0) {
            float in = data[i];

            /* Lazy coefficient updates when Gain or Tone change */
            if (s_curGain != s_targetGain) {
                s_curGain = s_targetGain;
                solid_steel_update_pregain(s_curGain);
            }
            if (s_curTone != s_targetTone) {
                s_curTone = s_targetTone;
                solid_steel_update_tone(s_curTone);
            }

            /* Stage 1: Input DC-blocking HPF (also tapped as clean Blend signal) */
            float hpfOut = solid_steel_iir1(in, s_hpfB, s_hpfA1, s_hpfX, s_hpfY);

            /* Stage 2: Pre-gain 1st-order high-shelf boost + 1.3x drive scale */
            float preOut = solid_steel_iir1(hpfOut, s_preB, s_preA1, s_preX, s_preY);
            s_wsCurIn = preOut * 1.3f;

            /* Stage 3: 4x linear upsampling + gain-interpolated waveshaper */
            float g    = s_curGain;
            float invG = 1.0f / (1.0f + 10.0f * g);
            float wA   = 0.28669f - 0.50126f * g + 0.15087f * g * g
                         + 0.71538f * invG - 0.002069f * invG * invG;
            float wB   = 1.0f - wA;

            float step = (s_wsCurIn - s_wsPrevIn) / 3.0f;
            float up[4];
            up[0] = s_wsPrevIn;
            up[1] = s_wsPrevIn + step;
            up[2] = s_wsPrevIn + 2.0f * step;
            up[3] = s_wsPrevIn + 3.0f * step;

            float wsOut[4];
            for (int k = 0; k < 4; k++) {
                wsOut[k] = solid_steel_waveshape(up[k], wA, wB);
            }

            /* 4x anti-aliasing 40-tap FIR decimation filter (15 kHz cutoff) */
            memmove(&s_aaBuf[4], &s_aaBuf[0], 36 * sizeof(float));
            s_aaBuf[3] = wsOut[0];
            s_aaBuf[2] = wsOut[1];
            s_aaBuf[1] = wsOut[2];
            s_aaBuf[0] = wsOut[3];

            float decimated = 0.0f;
            for (int k = 39; k >= 0; k--) {
                decimated += coeffAntiAliasing4x15k[k] * s_aaBuf[k];
            }
            s_wsPrevIn = s_wsCurIn;

            /* Stage 4: Tone biquad (unnormalized a0) */
            s_toneX[0] = decimated;
            float toneAcc = s_toneX[0] * s_toneB[0]
                          + s_toneX[1] * s_toneB[1]
                          + s_toneX[2] * s_toneB[2]
                          - s_toneY[1] * s_toneA[1]
                          - s_toneY[2] * s_toneA[2];
            s_toneY[0] = toneAcc / s_toneA[0];
            s_toneX[2] = s_toneX[1];
            s_toneX[1] = s_toneX[0];
            s_toneY[2] = s_toneY[1];
            s_toneY[1] = s_toneY[0];
            float toneOut = s_toneY[0];

            /* Stage 5: Mode post-EQ selector (0 = Flat, 1 = Mid Scoop, 2 = Low Dip + Presence) */
            if (s_targetMode == 0.0f) {
                wetOut = toneOut;
            } else if (s_targetMode == 1.0f) {
                wetOut = solid_steel_biquad_norm(toneOut, s_mode1B, s_mode1A, s_mode1X, s_mode1Y);
            } else if (s_targetMode == 2.0f) {
                float m2a = solid_steel_biquad_norm(toneOut, s_mode2aB, s_mode2aA, s_mode2aX, s_mode2aY);
                float m2b = solid_steel_biquad_norm(m2a, s_mode2bB, s_mode2bA, s_mode2bX, s_mode2bY);
                wetOut = m2b * 0.8f;
            }

            /* Stage 6: Clean/Wet Blend + Output Scaling & Volume (mono-to-stereo) */
            float mixed = (hpfOut * 4.0f) * dryWeight + wetOut * s_curBlend;
            float out   = (mixed * 0.8f) * s_curVol;

            data[i]     = out;
            data[i + 1] = out;
        }
    }
}
