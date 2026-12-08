/*
 * Effect:  Sweetie (internal: Sweetie)
 * Slot:    DLY[0] (ITCM=0x00045400, DTCM=0x20020800, SDRAM=0x80420000)
 * Entries: init=0x00045685, process=0x000457E9 (5172 bytes)
 *
 * Faithful C99 decompilation of the Ampero Mini ARM Cortex-M7 DSP plugin.
 * Warm analog-style delay (mono-in / dual-mono-out when active or trailing)
 * featuring complementary input/output voicing biquads, a 265 Hz feedback
 * HPF, 3rd-order pre-delay LPF, 4.0 s SDRAM delay line, a 4x oversampled
 * rational-polynomial soft-clipping waveshaper decimated by the shared 40-tap
 * FIR `coeffAntiAliasing4x15k`, a delay-time-dependent dynamic LPF, and
 * 3rd+2nd order post-delay reconstruction LPFs.
 */

#include "../decompiled_effect_common.h"

#define SWEETIE_MAX_DELAY_SAMPLES 176400     /* 4.0 s @ 44.1 kHz */
#define SWEETIE_MIN_DELAY_SAMPLES 882.0f     /* 20 ms @ 44.1 kHz */
#define SWEETIE_DELAY_SPAN        175518.0f  /* 176400 - 882 */
#define SWEETIE_SMOOTH_COEFF      0.00022676f
#define SWEETIE_RAMP_STEP         0.0005f

/* Custom 256-entry feedback curve from PLUGIN+0xF24 (0x00046324) */
static const float s_fbCurve[256] = {
    0.0f, 0.0f, 0.0f, 0.001753f, 0.003506f, 0.005259f, 0.007012f, 0.008765f,
    0.010518f, 0.012271f, 0.014024f, 0.015777f, 0.01753f, 0.019283f, 0.021036f, 0.022789f,
    0.024542f, 0.026295f, 0.028048f, 0.029801f, 0.031554f, 0.033307f, 0.03506f, 0.036813f,
    0.038566f, 0.040319f, 0.042072f, 0.043825f, 0.045578f, 0.047331f, 0.049084f, 0.050837f,
    0.05259f, 0.054343f, 0.056096f, 0.057849f, 0.059602f, 0.061355f, 0.063108f, 0.064861f,
    0.066614f, 0.068367f, 0.07012f, 0.071873f, 0.073626f, 0.075379f, 0.077133f, 0.078886f,
    0.080639f, 0.082392f, 0.084145f, 0.085899f, 0.087652f, 0.089405f, 0.091159f, 0.092912f,
    0.094666f, 0.096419f, 0.098173f, 0.099927f, 0.10168f, 0.103434f, 0.105188f, 0.106943f,
    0.108697f, 0.110451f, 0.112206f, 0.11396f, 0.115715f, 0.11747f, 0.119225f, 0.12098f,
    0.122736f, 0.124492f, 0.126248f, 0.128004f, 0.129761f, 0.131518f, 0.133275f, 0.135032f,
    0.13679f, 0.138549f, 0.140307f, 0.142067f, 0.143826f, 0.145586f, 0.147347f, 0.149108f,
    0.15087f, 0.152633f, 0.154396f, 0.15616f, 0.157925f, 0.15969f, 0.161457f, 0.163224f,
    0.164992f, 0.166761f, 0.168531f, 0.170303f, 0.172075f, 0.173849f, 0.175624f, 0.177401f,
    0.179179f, 0.180958f, 0.182739f, 0.184522f, 0.186306f, 0.188093f, 0.189881f, 0.191671f,
    0.193463f, 0.195258f, 0.197054f, 0.198854f, 0.200655f, 0.20246f, 0.204267f, 0.206077f,
    0.20789f, 0.209706f, 0.211525f, 0.213348f, 0.215174f, 0.217004f, 0.218838f, 0.220676f,
    0.222518f, 0.224364f, 0.226215f, 0.228071f, 0.229931f, 0.231797f, 0.233668f, 0.235544f,
    0.237426f, 0.239314f, 0.241208f, 0.243108f, 0.245015f, 0.246929f, 0.24885f, 0.250778f,
    0.252714f, 0.254658f, 0.25661f, 0.258571f, 0.26054f, 0.262518f, 0.264506f, 0.266503f,
    0.268511f, 0.270529f, 0.272557f, 0.274597f, 0.276648f, 0.278711f, 0.280786f, 0.282874f,
    0.284975f, 0.287089f, 0.289217f, 0.29136f, 0.293517f, 0.29569f, 0.297878f, 0.300083f,
    0.302304f, 0.304543f, 0.306799f, 0.309074f, 0.311367f, 0.31368f, 0.316013f, 0.318366f,
    0.320741f, 0.323137f, 0.325556f, 0.327998f, 0.330464f, 0.332954f, 0.335469f, 0.33801f,
    0.340578f, 0.343173f, 0.345796f, 0.348448f, 0.35113f, 0.353842f, 0.356585f, 0.35936f,
    0.362169f, 0.365011f, 0.367888f, 0.370801f, 0.37375f, 0.376737f, 0.379762f, 0.382827f,
    0.385933f, 0.38908f, 0.392269f, 0.395503f, 0.398781f, 0.402106f, 0.405477f, 0.408897f,
    0.412367f, 0.415887f, 0.419459f, 0.423084f, 0.426764f, 0.4305f, 0.434292f, 0.438144f,
    0.442055f, 0.446028f, 0.450064f, 0.454163f, 0.458329f, 0.462562f, 0.466864f, 0.471236f,
    0.475681f, 0.480199f, 0.484792f, 0.489463f, 0.494213f, 0.499043f, 0.503955f, 0.508952f,
    0.514035f, 0.519206f, 0.524467f, 0.52982f, 0.535266f, 0.540809f, 0.54645f, 0.55219f,
    0.558033f, 0.563981f, 0.570035f, 0.576198f, 0.582472f, 0.588859f, 0.595363f, 0.601985f,
    0.608727f, 0.615592f, 0.622584f, 0.629703f, 0.636954f, 0.644338f, 0.88f, 0.88f
};

/* Embedded filter coefficient tables */
static const float s_postBqA[2]   = { -1.4685533f,   0.794468284f };                                   /* 0x00046314 */
static const float s_dynLpfB[2]   = {  0.0865037143f, 0.0865037143f };                                 /* 0x0004631C */
static const float s_preIir3B[4]  = {  0.00535022933f, 0.0160506889f, 0.0160506889f, 0.00535022933f }; /* 0x00046724 */
static const float s_preIir3A[3]  = { -2.2307899f,    1.71432924f,  -0.440737456f };                   /* 0x00046734 */
static const float s_postIir3B[4] = {  0.00894797221f, 0.0268439166f, 0.0268439166f, 0.00894797221f }; /* 0x00046740 */
static const float s_postIir3A[3] = { -1.75839269f,   0.81797874f,   0.011997764f };                   /* 0x00046750 */
static const float s_postBqB[3]   = {  0.0814787298f, 0.16295746f,   0.0814787298f };                  /* 0x0004675C */

/*
 * DTCM state layout (original base DLY_RAM = 0x20020800):
 *   +0x00  stateFlag0       (uint8_t)
 *   +0x01  cleared          (uint8_t)
 *   +0x04  writeIdx         (int32_t)
 *   +0x08  readIdx          (int32_t)
 *   +0x0C  delayOut         (float)
 *   +0x10  delayTarget      (float)
 *   +0x14  delayCur         (float)
 *   +0x18  initConst18      (float, 1.0f)
 *   +0x1C  initConst1C      (float, 1.0f)
 *   +0x20  mixTarget        (float)
 *   +0x24  mixCur           (float)
 *   +0x28  fbTarget         (float)
 *   +0x2C  fbCur            (float)
 *   +0x30  timeTarget       (float)
 *   +0x34  timeCur          (float)
 *   +0x38  syncTarget       (float)
 *   +0x3C  syncCur          (float)
 *   +0x40  trailTarget      (float)
 *   +0x44  trailCur         (float)
 *   +0x48  rampTarget       (float)
 *   +0x4C  rampGain         (float)
 *   +0x50  reserved50       (float, 0.0f)
 *   +0x54  shaperDrive      (float, 1.5f)
 *   +0x58  shaperPostGain   (float, 1.0f)
 *   +0x5C  shaperCurIn      (float)
 *   +0x60  shaperPrevIn     (float)
 *   +0x64  dynLpfA[2]       (float[2])
 *   +0x6C  dynLpfX[2]       (float[2])
 *   +0x74  dynLpfY[2]       (float[2])
 *   +0x8C  fbHpfX[2]        (float[2])
 *   +0x94  fbHpfY[2]        (float[2])
 *   +0x9C  inBqX[3]         (float[3])
 *   +0xA8  inBqY[3]         (float[3])
 *   +0xB4  preIir3X[4]      (float[4])
 *   +0xC4  preIir3Y[4]      (float[4])
 *   +0xD4  postIir3X[4]     (float[4])
 *   +0xE4  postIir3Y[4]     (float[4])
 *   +0xF4  postBqX[3]       (float[3])
 *   +0x100 postBqY[3]       (float[3])
 *   +0x10C outBqX[3]        (float[3])
 *   +0x118 outBqY[3]        (float[3])
 *   +0x124 firBuf[40]       (float[40])
 */
static uint8_t s_stateFlag0;
static uint8_t s_cleared;
static int32_t s_writeIdx;
static int32_t s_readIdx;
static float   s_delayOut;
static float   s_delayTarget;
static float   s_delayCur;
static float   s_initConst18;
static float   s_initConst1C;
static float   s_mixTarget;
static float   s_mixCur;
static float   s_fbTarget;
static float   s_fbCur;
static float   s_timeTarget;
static float   s_timeCur;
static float   s_syncTarget;
static float   s_syncCur;
static float   s_trailTarget;
static float   s_trailCur;
static float   s_rampTarget;
static float   s_rampGain;
static float   s_reserved50;
static float   s_shaperDrive;
static float   s_shaperPostGain;
static float   s_shaperCurIn;
static float   s_shaperPrevIn;

static float s_dynLpfA[2];
static float s_dynLpfX[2];
static float s_dynLpfY[2];
static float s_fbHpfX[2];
static float s_fbHpfY[2];
static float s_inBqX[3];
static float s_inBqY[3];
static float s_preIir3X[4];
static float s_preIir3Y[4];
static float s_postIir3X[4];
static float s_postIir3Y[4];
static float s_postBqX[3];
static float s_postBqY[3];
static float s_outBqX[3];
static float s_outBqY[3];
static float s_firBuf[40];

/* SDRAM mono circular delay buffer (original base DLY_SDRAM = 0x80420000, 0x000AC440 bytes) */
static float s_delayBuf[SWEETIE_MAX_DELAY_SAMPLES];

/* sub_00046150: Convert Time/Sync/TapTempo into clamped delay length in samples */
static float sweetie_calc_delay_samples(int32_t sync, int32_t timeParam, uint16_t tapTempo)
{
    float samples;

    if (sync == 1) {
        float mult = 1.0f;
        switch (timeParam) {
            case 0:  mult = 4.0f;          break;
            case 1:  mult = 2.0f;          break;
            case 2:  mult = 3.0f;          break;
            case 3:  mult = 1.33333325f;   break;
            case 4:  mult = 1.0f;          break;
            case 5:  mult = 1.5f;          break;
            case 6:  mult = 0.666666687f;  break;
            case 7:  mult = 0.5f;          break;
            case 8:  mult = 0.75f;         break;
            case 9:  mult = 0.333333313f;  break;
            case 10: mult = 0.25f;         break;
            default: mult = 1.0f;          break;
        }
        samples = ((float)tapTempo * 44.1f) * mult;
    } else {
        samples = (float)timeParam * 44.1f;
    }

    if (samples > (float)SWEETIE_MAX_DELAY_SAMPLES) {
        return (float)SWEETIE_MAX_DELAY_SAMPLES;
    }
    if (samples < SWEETIE_MIN_DELAY_SAMPLES) {
        return SWEETIE_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* Odd-symmetric rational-polynomial soft clipper evaluated at 4x oversampling */
static float sweetie_waveshaper(float u)
{
    float sgn = (u < 0.0f) ? -1.0f : 1.0f;
    float a   = (u < 0.0f) ? -u : u;
    float a2  = a * a;
    float a3  = a2 * a;
    float num = (2.024f * a3 - 3.141f * a2 + 3.104f * a) * sgn;
    float den = a3 - 0.4667f * a2 - 1.141f * a + 2.549f;
    return num / den;
}

static float sweetie_iir3_step(float x,
                               const float b[4],
                               const float a[3],
                               float xHist[4],
                               float yHist[4])
{
    float y;
    xHist[0] = x;
    y = b[0] * xHist[0]
      + b[1] * xHist[1]
      + b[2] * xHist[2]
      + b[3] * xHist[3]
      - a[0] * yHist[1]
      - a[1] * yHist[2]
      - a[2] * yHist[3];
    yHist[0] = y;
    xHist[3] = xHist[2];
    xHist[2] = xHist[1];
    xHist[1] = xHist[0];
    yHist[3] = yHist[2];
    yHist[2] = yHist[1];
    yHist[1] = yHist[0];
    return y;
}

/* sub_00045C40: Delay core (pre-LPF, SDRAM delay, 4x oversampled shaper + FIR, dyn LPF, post-LPFs) */
static float sweetie_core(float x, float delaySamples)
{
    float preOut;
    int32_t dInt;
    float frac;
    int32_t wIdx;
    int32_t rIdx;
    float sA;
    float sB;
    float dOut;
    float curIn;
    float prevIn;
    float delta;
    float y0, y1, y2, y3;
    float firOut;
    float normT;
    float dynOut;
    float postIir3Out;
    float postBqOut;
    int32_t k;

    if (x > 1.7f) {
        x = 1.7f;
    } else if (x < -1.7f) {
        x = -1.7f;
    }

    x *= s_rampGain;

    /* 1. Pre-delay 3rd-order Butterworth LPF (~2.7 kHz) */
    preOut = sweetie_iir3_step(x, s_preIir3B, s_preIir3A, s_preIir3X, s_preIir3Y);

    /* 2. Mono circular delay line with linear interpolation */
    dInt = (int32_t)delaySamples;
    frac = delaySamples - (float)dInt;

    wIdx = s_writeIdx;
    s_delayBuf[wIdx] = preOut;
    wIdx++;

    rIdx = wIdx - dInt;
    if (rIdx < 0) {
        rIdx += SWEETIE_MAX_DELAY_SAMPLES;
    }
    s_readIdx = rIdx;
    sA = s_delayBuf[rIdx];

    rIdx--;
    if (rIdx < 0) {
        rIdx += SWEETIE_MAX_DELAY_SAMPLES;
    }
    s_readIdx = rIdx;
    sB = s_delayBuf[rIdx];

    if (wIdx > (SWEETIE_MAX_DELAY_SAMPLES - 1)) {
        wIdx = 0;
    }
    s_writeIdx = wIdx;

    dOut = sA * (1.0f - frac) + sB * frac;

    /* 3. 4x linear upsampling + rational waveshaper + 40-tap FIR decimation */
    curIn         = dOut * s_shaperDrive;
    s_shaperCurIn = curIn;
    prevIn        = s_shaperPrevIn;
    delta         = (curIn - prevIn) / 3.0f;

    y0 = sweetie_waveshaper(prevIn);
    y1 = sweetie_waveshaper(prevIn + delta);
    y2 = sweetie_waveshaper(prevIn + 2.0f * delta);
    y3 = sweetie_waveshaper(prevIn + 3.0f * delta);

    memmove(&s_firBuf[4], &s_firBuf[0], 36U * sizeof(float));
    s_firBuf[3] = y0;
    s_firBuf[2] = y1;
    s_firBuf[1] = y2;
    s_firBuf[0] = y3;

    firOut = 0.0f;
    for (k = 39; k >= 0; k--) {
        firOut += coeffAntiAliasing4x15k[k] * s_firBuf[k];
    }

    s_shaperPrevIn = curIn;

    /* 4. Delay-time-dependent 1st-order LPF */
    normT        = (delaySamples - SWEETIE_MIN_DELAY_SAMPLES) / SWEETIE_DELAY_SPAN;
    s_dynLpfA[0] =  normT + 1.229361f;
    s_dynLpfA[1] = -normT - 1.056353f;

    s_dynLpfX[0] = firOut * s_shaperPostGain;
    dynOut = (s_dynLpfB[0] * s_dynLpfX[0]
            + s_dynLpfB[1] * s_dynLpfX[1]
            - s_dynLpfA[1] * s_dynLpfY[1]) / s_dynLpfA[0];
    s_dynLpfY[0] = dynOut;
    s_dynLpfX[1] = s_dynLpfX[0];
    s_dynLpfY[1] = s_dynLpfY[0];

    /* 5. Post-delay 3rd-order LPF (~3.3 kHz) */
    postIir3Out = sweetie_iir3_step(dynOut, s_postIir3B, s_postIir3A, s_postIir3X, s_postIir3Y);

    /* 6. Post-delay 2nd-order biquad LPF */
    s_postBqX[0] = postIir3Out;
    postBqOut = s_postBqB[0] * s_postBqX[0]
              + s_postBqB[1] * s_postBqX[1]
              + s_postBqB[2] * s_postBqX[2]
              - s_postBqA[0] * s_postBqY[1]
              - s_postBqA[1] * s_postBqY[2];
    s_postBqY[0] = postBqOut;
    s_postBqX[2] = s_postBqX[1];
    s_postBqX[1] = s_postBqX[0];
    s_postBqY[2] = s_postBqY[1];
    s_postBqY[1] = s_postBqY[0];

    if (postBqOut > 1.7f) {
        return 1.7f;
    }
    if (postBqOut < -1.7f) {
        return -1.7f;
    }
    return postBqOut;
}

static float sweetie_in_biquad(float x)
{
    float y;
    s_inBqX[0] = x;
    y = (-3.554754f)  * s_inBqX[0]
      + (-0.2020532f) * s_inBqX[1]
      + ( 3.3527f)    * s_inBqX[2]
      - (-0.3003005f) * s_inBqY[1]
      - (-0.2955931f) * s_inBqY[2];
    s_inBqY[0] = y;
    s_inBqX[2] = s_inBqX[1];
    s_inBqX[1] = s_inBqX[0];
    s_inBqY[2] = s_inBqY[1];
    s_inBqY[1] = s_inBqY[0];
    return y;
}

static float sweetie_fb_hpf(float x)
{
    float y;
    s_fbHpfX[0] = x;
    y = ( 0.981454f) * s_fbHpfX[0]
      + (-0.981454f) * s_fbHpfX[1]
      - (-0.962908f) * s_fbHpfY[1];
    s_fbHpfY[0] = y;
    s_fbHpfX[1] = s_fbHpfX[0];
    s_fbHpfY[1] = s_fbHpfY[0];
    return y;
}

static float sweetie_out_biquad(float x)
{
    float y;
    s_outBqX[0] = x;
    y = (-0.1837262f)  * s_outBqX[0]
      + (-0.05251121f) * s_outBqX[1]
      + ( 0.131215f)   * s_outBqX[2]
      - (-0.07804453f) * s_outBqY[1]
      - (-0.816933f)   * s_outBqY[2];
    s_outBqY[0] = y;
    s_outBqX[2] = s_outBqX[1];
    s_outBqX[1] = s_outBqX[0];
    s_outBqY[2] = s_outBqY[1];
    s_outBqY[1] = s_outBqY[0];
    return y;
}

static void sweetie_update_ramp(void)
{
    float g = s_rampGain;
    float t = s_rampTarget;

    if (g != t) {
        if (t > g) {
            g += SWEETIE_RAMP_STEP;
            if (g > t) {
                g = t;
            }
        } else {
            g -= SWEETIE_RAMP_STEP;
            if (g < t) {
                g = t;
            }
        }
    }
    s_rampGain = g;
}

/* Sweetie_init (0x00045685) */
void Sweetie_init(uint16_t *knob, uint16_t *tapTempo)
{
    uint16_t fbIdx = (knob[1] < 256U) ? knob[1] : 255U;

    s_mixCur       = (float)knob[0] * d255;
    s_fbCur        = s_fbCurve[fbIdx] * 0.8f;
    s_timeCur      = (float)knob[2];
    s_syncCur      = (float)knob[3];
    s_trailCur     = (float)knob[4];
    s_rampGain     = 0.0f;
    s_shaperCurIn  = 0.0f;
    s_shaperPrevIn = 0.0f;

    memset(s_firBuf, 0, sizeof(s_firBuf));

    s_delayCur = sweetie_calc_delay_samples((int32_t)s_syncCur,
                                            (int32_t)s_timeCur,
                                            tapTempo[0]);

    s_delayOut = 0.0f;
    s_readIdx  = 0;
    s_writeIdx = 0;
    memset(s_delayBuf, 0, sizeof(s_delayBuf));

    s_cleared = 1;

    memset(s_dynLpfX,  0, sizeof(s_dynLpfX));
    memset(s_dynLpfY,  0, sizeof(s_dynLpfY));
    memset(s_fbHpfX,   0, sizeof(s_fbHpfX));
    memset(s_fbHpfY,   0, sizeof(s_fbHpfY));
    memset(s_inBqX,    0, sizeof(s_inBqX));
    memset(s_inBqY,    0, sizeof(s_inBqY));
    memset(s_preIir3X, 0, sizeof(s_preIir3X));
    memset(s_preIir3Y, 0, sizeof(s_preIir3Y));
    memset(s_postIir3X, 0, sizeof(s_postIir3X));
    memset(s_postIir3Y, 0, sizeof(s_postIir3Y));
    memset(s_postBqX,  0, sizeof(s_postBqX));
    memset(s_postBqY,  0, sizeof(s_postBqY));
    memset(s_outBqX,   0, sizeof(s_outBqX));
    memset(s_outBqY,   0, sizeof(s_outBqY));

    s_initConst18    = 1.0f;
    s_initConst1C    = 1.0f;
    s_stateFlag0     = 0;
    s_reserved50     = 0.0f;
    s_shaperDrive    = 1.5f;
    s_shaperPostGain = 1.0f;
}

/* Sweetie_process (0x000457E9) */
void Sweetie_process(float *data,
                     uint16_t frameSize,
                     uint16_t *knob,
                     uchar *bypassType,
                     uchar *moduleSwitch,
                     uint16_t *tapTempo,
                     uint16_t *extParam)
{
    uint16_t fbIdx = (knob[1] < 256U) ? knob[1] : 255U;
    float mixStep;
    float fbStep;
    float delayStep;
    int32_t i;

    (void)bypassType;
    (void)extParam;

    s_mixTarget   = (float)knob[0] * d255;
    s_fbTarget    = s_fbCurve[fbIdx] * 0.8f;
    s_timeTarget  = (float)knob[2];
    s_syncTarget  = (float)knob[3];
    s_trailTarget = (float)knob[4];
    s_rampTarget  = 1.0f;

    s_syncCur  = s_syncTarget;
    s_trailCur = s_trailTarget;

    s_delayTarget = sweetie_calc_delay_samples((int32_t)s_syncTarget,
                                               (int32_t)s_timeTarget,
                                               tapTempo[0]);

    mixStep   = (s_mixTarget - s_mixCur) * SWEETIE_SMOOTH_COEFF;
    fbStep    = (s_fbTarget - s_fbCur) * SWEETIE_SMOOTH_COEFF;
    delayStep = (s_delayTarget - s_delayCur) * SWEETIE_SMOOTH_COEFF;

    for (i = 0; i < (int32_t)frameSize; i += 2) {
        float dryL = data[i];
        float dryR = data[i + 1];
        float outL = dryL;
        float outR = dryR;

        s_mixCur += mixStep;
        s_fbCur  += fbStep;

        if (s_syncCur == 1.0f) {
            s_delayCur = s_delayTarget;
        } else {
            s_delayCur += delayStep;
        }

        if (*moduleSwitch != 0) {
            float inVoiced = sweetie_in_biquad(dryL);
            float fbHpfOut = sweetie_fb_hpf(s_delayOut);
            float coreIn   = inVoiced + s_fbCur * fbHpfOut;
            float sum;
            float out;

            s_delayOut = sweetie_core(coreIn, s_delayCur);
            sweetie_update_ramp();

            sum = inVoiced + s_delayOut * s_mixCur;
            out = sweetie_out_biquad(sum);

            s_cleared = 0;
            outL      = out;
            outR      = out;
        } else {
            if (s_trailCur == 1.0f) {
                float inVoiced = sweetie_in_biquad(dryL);
                float fbHpfOut = sweetie_fb_hpf(s_delayOut);
                float coreIn   = s_fbCur * fbHpfOut;
                float sum;
                float out;

                s_delayOut = sweetie_core(coreIn, s_delayCur);
                sweetie_update_ramp();

                sum = inVoiced + s_delayOut * s_mixCur;
                out = sweetie_out_biquad(sum);

                outL = out;
                outR = out;
            } else if (s_trailCur == 0.0f) {
                outL = dryL;
                outR = dryR;
                if (s_cleared == 0) {
                    s_delayOut = 0.0f;
                    s_readIdx  = 0;
                    s_writeIdx = 0;
                    memset(s_delayBuf, 0, sizeof(s_delayBuf));
                    s_cleared  = 1;
                    s_rampGain = 0.0f;
                }
            }
        }

        data[i]     = outL;
        data[i + 1] = outR;
    }
}
