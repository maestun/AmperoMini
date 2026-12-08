/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Precise Attack (internal: PreciseAttack)
 * Primary slot: FX1[54] (size 17828B)
 *   ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: 0x80780000 (unused)
 *   init: 0x00024AF9 | process: 0x00025359
 * Alternate slot:
 *   FX2_DRV[54] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002AEF9, proc=0x0002B759, 17828B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constants and taper tables embedded in .rodata */
static const float kInv255 = 1.0f / 255.0f; /* PLUGIN+0x433C (0x00027B3C): 0x3B808081 */

/* RODATA: pow0_3[256] @ 0x0002733C — (i / 255.0f)^0.3 quantized to 5 decimal places */
static const float s_pow0_3[256] = {
    0.00000f, 0.18968f, 0.23353f, 0.26373f, 0.28751f, 0.30741f, 0.32470f, 0.34006f,
    0.35396f, 0.36669f, 0.37847f, 0.38945f, 0.39975f, 0.40946f, 0.41867f, 0.42743f,
    0.43578f, 0.44378f, 0.45146f, 0.45884f, 0.46595f, 0.47282f, 0.47947f, 0.48591f,
    0.49215f, 0.49821f, 0.50411f, 0.50985f, 0.51544f, 0.52090f, 0.52622f, 0.53143f,
    0.53651f, 0.54149f, 0.54636f, 0.55113f, 0.55581f, 0.56040f, 0.56490f, 0.56932f,
    0.57366f, 0.57792f, 0.58212f, 0.58624f, 0.59030f, 0.59429f, 0.59822f, 0.60209f,
    0.60591f, 0.60967f, 0.61337f, 0.61703f, 0.62063f, 0.62419f, 0.62770f, 0.63117f,
    0.63459f, 0.63797f, 0.64130f, 0.64460f, 0.64786f, 0.65108f, 0.65426f, 0.65741f,
    0.66052f, 0.66360f, 0.66665f, 0.66966f, 0.67265f, 0.67560f, 0.67852f, 0.68142f,
    0.68428f, 0.68712f, 0.68993f, 0.69271f, 0.69547f, 0.69820f, 0.70091f, 0.70360f,
    0.70626f, 0.70889f, 0.71151f, 0.71410f, 0.71667f, 0.71922f, 0.72175f, 0.72425f,
    0.72674f, 0.72921f, 0.73166f, 0.73409f, 0.73650f, 0.73889f, 0.74126f, 0.74362f,
    0.74596f, 0.74828f, 0.75059f, 0.75288f, 0.75515f, 0.75741f, 0.75965f, 0.76188f,
    0.76409f, 0.76629f, 0.76847f, 0.77064f, 0.77279f, 0.77493f, 0.77706f, 0.77917f,
    0.78127f, 0.78336f, 0.78543f, 0.78749f, 0.78954f, 0.79157f, 0.79360f, 0.79561f,
    0.79761f, 0.79960f, 0.80157f, 0.80354f, 0.80549f, 0.80744f, 0.80937f, 0.81129f,
    0.81320f, 0.81510f, 0.81699f, 0.81887f, 0.82074f, 0.82260f, 0.82445f, 0.82630f,
    0.82813f, 0.82995f, 0.83176f, 0.83357f, 0.83536f, 0.83715f, 0.83892f, 0.84069f,
    0.84245f, 0.84420f, 0.84594f, 0.84768f, 0.84940f, 0.85112f, 0.85283f, 0.85453f,
    0.85623f, 0.85791f, 0.85959f, 0.86126f, 0.86292f, 0.86458f, 0.86623f, 0.86787f,
    0.86950f, 0.87113f, 0.87275f, 0.87436f, 0.87597f, 0.87757f, 0.87916f, 0.88075f,
    0.88232f, 0.88390f, 0.88546f, 0.88702f, 0.88857f, 0.89012f, 0.89166f, 0.89320f,
    0.89472f, 0.89625f, 0.89776f, 0.89927f, 0.90078f, 0.90228f, 0.90377f, 0.90525f,
    0.90674f, 0.90821f, 0.90968f, 0.91115f, 0.91261f, 0.91406f, 0.91551f, 0.91695f,
    0.91839f, 0.91982f, 0.92125f, 0.92267f, 0.92409f, 0.92550f, 0.92690f, 0.92831f,
    0.92970f, 0.93110f, 0.93248f, 0.93387f, 0.93524f, 0.93662f, 0.93798f, 0.93935f,
    0.94071f, 0.94206f, 0.94341f, 0.94476f, 0.94610f, 0.94744f, 0.94877f, 0.95010f,
    0.95142f, 0.95274f, 0.95405f, 0.95536f, 0.95667f, 0.95797f, 0.95927f, 0.96057f,
    0.96186f, 0.96314f, 0.96442f, 0.96570f, 0.96698f, 0.96825f, 0.96951f, 0.97078f,
    0.97204f, 0.97329f, 0.97454f, 0.97579f, 0.97703f, 0.97827f, 0.97951f, 0.98074f,
    0.98197f, 0.98320f, 0.98442f, 0.98564f, 0.98685f, 0.98807f, 0.98927f, 0.99048f,
    0.99168f, 0.99288f, 0.99407f, 0.99526f, 0.99645f, 0.99764f, 0.99882f, 1.00000f
};

/* RODATA: pow0_7[256] @ 0x0002773C — (i / 255.0f)^0.7 quantized to 5 decimal places */
static const float s_pow0_7[256] = {
    0.00000f, 0.02067f, 0.03358f, 0.04460f, 0.05455f, 0.06378f, 0.07246f, 0.08072f,
    0.08863f, 0.09624f, 0.10361f, 0.11076f, 0.11771f, 0.12450f, 0.13113f, 0.13762f,
    0.14398f, 0.15022f, 0.15635f, 0.16238f, 0.16832f, 0.17417f, 0.17993f, 0.18562f,
    0.19123f, 0.19677f, 0.20225f, 0.20767f, 0.21302f, 0.21832f, 0.22356f, 0.22875f,
    0.23389f, 0.23899f, 0.24403f, 0.24904f, 0.25399f, 0.25891f, 0.26379f, 0.26863f,
    0.27344f, 0.27820f, 0.28294f, 0.28764f, 0.29230f, 0.29694f, 0.30154f, 0.30611f,
    0.31066f, 0.31518f, 0.31966f, 0.32413f, 0.32856f, 0.33297f, 0.33736f, 0.34172f,
    0.34606f, 0.35037f, 0.35466f, 0.35893f, 0.36318f, 0.36741f, 0.37161f, 0.37580f,
    0.37996f, 0.38411f, 0.38824f, 0.39235f, 0.39644f, 0.40051f, 0.40456f, 0.40860f,
    0.41262f, 0.41662f, 0.42061f, 0.42458f, 0.42854f, 0.43247f, 0.43640f, 0.44031f,
    0.44420f, 0.44808f, 0.45195f, 0.45580f, 0.45963f, 0.46346f, 0.46727f, 0.47106f,
    0.47485f, 0.47862f, 0.48238f, 0.48612f, 0.48986f, 0.49358f, 0.49729f, 0.50098f,
    0.50467f, 0.50834f, 0.51201f, 0.51566f, 0.51930f, 0.52293f, 0.52655f, 0.53016f,
    0.53375f, 0.53734f, 0.54092f, 0.54449f, 0.54804f, 0.55159f, 0.55513f, 0.55866f,
    0.56217f, 0.56568f, 0.56918f, 0.57267f, 0.57615f, 0.57963f, 0.58309f, 0.58654f,
    0.58999f, 0.59343f, 0.59686f, 0.60028f, 0.60369f, 0.60709f, 0.61049f, 0.61388f,
    0.61726f, 0.62063f, 0.62399f, 0.62735f, 0.63070f, 0.63404f, 0.63737f, 0.64070f,
    0.64401f, 0.64733f, 0.65063f, 0.65393f, 0.65722f, 0.66050f, 0.66377f, 0.66704f,
    0.67030f, 0.67356f, 0.67681f, 0.68005f, 0.68329f, 0.68651f, 0.68974f, 0.69295f,
    0.69616f, 0.69936f, 0.70256f, 0.70575f, 0.70893f, 0.71211f, 0.71528f, 0.71845f,
    0.72161f, 0.72476f, 0.72791f, 0.73106f, 0.73419f, 0.73732f, 0.74045f, 0.74357f,
    0.74668f, 0.74979f, 0.75289f, 0.75599f, 0.75908f, 0.76217f, 0.76525f, 0.76833f,
    0.77140f, 0.77446f, 0.77752f, 0.78058f, 0.78363f, 0.78667f, 0.78971f, 0.79275f,
    0.79578f, 0.79880f, 0.80182f, 0.80484f, 0.80785f, 0.81085f, 0.81385f, 0.81685f,
    0.81984f, 0.82283f, 0.82581f, 0.82879f, 0.83176f, 0.83473f, 0.83769f, 0.84065f,
    0.84361f, 0.84656f, 0.84950f, 0.85245f, 0.85538f, 0.85832f, 0.86124f, 0.86417f,
    0.86709f, 0.87001f, 0.87292f, 0.87582f, 0.87873f, 0.88163f, 0.88452f, 0.88741f,
    0.89030f, 0.89318f, 0.89606f, 0.89894f, 0.90181f, 0.90468f, 0.90754f, 0.91040f,
    0.91326f, 0.91611f, 0.91896f, 0.92180f, 0.92464f, 0.92748f, 0.93031f, 0.93314f,
    0.93597f, 0.93879f, 0.94161f, 0.94442f, 0.94724f, 0.95004f, 0.95285f, 0.95565f,
    0.95845f, 0.96124f, 0.96403f, 0.96682f, 0.96960f, 0.97238f, 0.97516f, 0.97793f,
    0.98070f, 0.98347f, 0.98623f, 0.98899f, 0.99175f, 0.99450f, 0.99725f, 1.00000f
};

typedef struct {
    float b[3]; /* feedforward coeffs b0, b1, b2 */
    float x[3]; /* input delay line x[n], x[n-1], x[n-2] */
    float y[3]; /* output delay line y[n], y[n-1], y[n-2] */
} PostEqStage;

/*
 * DTCM state layout (FX1_RAM base 0x20016C00, 1072 bytes = 0x430 total):
 *   +0x000 s_gainTarget          (pow0_3[knob[0]], floored to 0.1f if 0.0f)
 *   +0x004 s_gainCurr            (smoothed Gain, step 0.0005f/sample)
 *   +0x008 s_toneTarget          (pow0_7[knob[1]])
 *   +0x00C s_toneCurr            (smoothed Tone, step 0.0005f/sample)
 *   +0x010 s_volTarget           (knob[2] / 255.0f)
 *   +0x014 s_volCurr             (smoothed Volume, step 0.0005f/sample)
 *   +0x018 s_attackTarget        ((float)knob[3], 6 discrete Attack positions 0..5)
 *   +0x01C s_attackCurr          (active Attack position)
 *   +0x020 s_prevPreClip         (previous pre-clip IIR output for 4x linear upsampler)
 *   +0x024 s_currPreClip         (current pre-clip IIR output)
 *   +0x028 s_gateTarget          (0.15f + (knob[4] / 255.0f) * 0.55f)
 *   +0x02C s_gateCurr            (cached Gate parameter for lazy threshold update)
 *   +0x030 s_gateThresholdLin    (10^(s_gateThresholdDb / 20))
 *   +0x034 s_gateThresholdDb     ((1.0f - s_gateCurr) * -100.0f, range -85..-30 dB)
 *   +0x038 s_gateAttackTime      (0.003f s, informational)
 *   +0x03C s_gateAttackCoeff     (0.9835f, 1-pole attack smoothing)
 *   +0x040 s_gateReleaseTime     (0.1f s, informational)
 *   +0x044 s_gateReleaseCoeff    (0.9995f, 1-pole release smoothing)
 *   +0x048 s_gateHoldSamples     (0.0f samples)
 *   +0x04C s_gateHoldCount       (hold sample counter)
 *   +0x050 s_gateTargetGain      (0.0f closed, 1.0f open)
 *   +0x054 s_gateGain            (current smoothed gate gain)
 *   +0x058 s_gatePrevGain        (previous gate gain)
 *   +0x05C s_postEqA[15][2]      (a1, a2 for 15 fixed cascaded post-EQ biquads, 120 B)
 *   +0x0D4 s_preB[4], s_preA[4]  (3rd-order Drive/Attack pre-clip IIR coeffs, 32 B)
 *   +0x0F4 s_preX[4], s_preY[4]  (3rd-order pre-clip IIR delay lines, 32 B)
 *   +0x114 s_toneB[3], s_toneA[3], s_toneX[3], s_toneY[3]  (Tone biquad, 48 B)
 *   +0x144 s_volB[3],  s_volA[3],  s_volX[3],  s_volY[3]   (Volume biquad, 48 B)
 *   +0x174 s_postEq[15]          (15 fixed post-EQ biquads: b[3], x[3], y[3] each, 540 B)
 *   +0x390 s_aaBuf[40]           (40-sample 4x anti-aliasing FIR decimation buffer, 160 B)
 */
static float s_gainTarget;
static float s_gainCurr;
static float s_toneTarget;
static float s_toneCurr;
static float s_volTarget;
static float s_volCurr;
static float s_attackTarget;
static float s_attackCurr;
static float s_prevPreClip;
static float s_currPreClip;
static float s_gateTarget;
static float s_gateCurr;

static float s_gateThresholdLin;
static float s_gateThresholdDb;
static float s_gateAttackTime;
static float s_gateAttackCoeff;
static float s_gateReleaseTime;
static float s_gateReleaseCoeff;
static float s_gateHoldSamples;
static float s_gateHoldCount;
static float s_gateTargetGain;
static float s_gateGain;
static float s_gatePrevGain;

static float s_postEqA[15][2];

static float s_preB[4];
static float s_preA[4];
static float s_preX[4];
static float s_preY[4];

static float s_toneB[3];
static float s_toneA[3];
static float s_toneX[3];
static float s_toneY[3];

static float s_volB[3];
static float s_volA[3];
static float s_volX[3];
static float s_volY[3];

static PostEqStage s_postEq[15];
static float s_aaBuf[40];

/* Linear per-sample parameter slewing (step = 0.0005f) */
static float precise_attack_smooth_param(float curr, float target)
{
    const float kStep = 0.0005f;
    if (curr != target) {
        if (target > curr) {
            curr += kStep;
            if (curr > target) {
                curr = target;
            }
        } else {
            curr -= kStep;
            if (curr < target) {
                curr = target;
            }
        }
    } else {
        curr = target;
    }
    return curr;
}

/*
 * sub_000260E0: Compute 3rd-order pre-clip IIR filter coefficients (s_preB[4], s_preA[4])
 * from s_gainCurr and discrete 6-position s_attackCurr (0..5).
 */
static void precise_attack_update_pre_filter(void)
{
    float g = s_gainCurr;
    float atk = s_attackCurr;
    float a0 = g + 0.5024625f;

    if (atk == 0.0f) {
        s_preB[0] = 236.2812f * g + 5.20754f;
        s_preB[1] = -238.2319f * g - 5.22385f;
        s_preB[2] = -232.3798f * g - 5.129512f;
        s_preB[3] = 234.3305f * g + 5.145823f;
        s_preA[0] = a0;
        s_preA[1] = -2.950625f * g - 0.5176535f;
        s_preA[2] = 2.901357f * g - 0.4243839f;
        s_preA[3] = 0.4396778f - 0.9507319f * g;
    } else if (atk == 1.0f) {
        s_preB[0] = 233.9533f * g + 5.160981f;
        s_preB[1] = -235.8846f * g - 5.167594f;
        s_preB[2] = -230.0905f * g - 5.083726f;
        s_preB[3] = 232.0219f * g + 5.09033f;
        s_preA[0] = a0;
        s_preA[1] = -2.931303f * g - 0.5079449f;
        s_preA[2] = 2.862757f * g - 0.4251348f;
        s_preA[3] = 0.4307623f - 0.9314535f * g;
    } else if (atk == 2.0f) {
        s_preB[0] = 217.4194f * g + 4.830305f;
        s_preB[1] = -219.2137f * g - 4.768041f;
        s_preB[2] = -213.8308f * g - 4.758533f;
        s_preB[3] = 215.6251f * g + 4.696269f;
        s_preA[0] = a0;
        s_preA[1] = -2.794069f * g - 0.4389899f;
        s_preA[2] = 2.588599f * g - 0.4304679f;
        s_preA[3] = 0.3674405f - 0.7945303f * g;
    } else if (atk == 3.0f) {
        s_preB[0] = 207.5225f * g + 4.632367f;
        s_preB[1] = -209.2348f * g - 4.528874f;
        s_preB[2] = -204.098f * g - 4.563877f;
        s_preB[3] = 205.8103f * g + 4.460384f;
        s_preA[0] = a0;
        s_preA[1] = -2.711923f * g - 0.3977145f;
        s_preA[2] = 2.424493f * g - 0.4336603f;
        s_preA[3] = 0.3295369f - 0.7125701f * g;
    } else if (atk == 4.0f) {
        s_preB[0] = 193.4647f * g + 4.351209f;
        s_preB[1] = -195.0604f * g - 4.189154f;
        s_preB[2] = -190.2733f * g - 4.287381f;
        s_preB[3] = 191.869f * g + 4.125326f;
        s_preA[0] = a0;
        s_preA[1] = -2.59524f * g - 0.3390855f;
        s_preA[2] = 2.191391f * g - 0.4381948f;
        s_preA[3] = 0.2756976f - 0.5961512f * g;
    } else {
        /* Attack position 5 (default / tightest low-cut) */
        s_preB[0] = 175.8686f * g + 3.999288f;
        s_preB[1] = -177.3184f * g - 3.763931f;
        s_preB[2] = -172.969f * g - 3.941295f;
        s_preB[3] = 174.4188f * g + 3.705938f;
        s_preA[0] = a0;
        s_preA[1] = -2.449189f * g - 0.2657004f;
        s_preA[2] = 1.89962f * g - 0.4438707f;
        s_preA[3] = 0.2083075f - 0.4504311f * g;
    }
}

/* Bilinear-modeled Tone potentiometer biquad coefficients (quadratic in t) */
static void precise_attack_update_tone_filter(float t)
{
    float t2 = t * t;
    s_toneB[0] = (t * 0.04877097f) * t - t * 0.08681233f - 0.002648613f;
    s_toneB[1] = -0.00100538f;
    s_toneB[2] = (t * -0.04877097f) * t + t * 0.08681233f + 0.001643233f;

    s_toneA[0] = t2 - t * 0.9902458f - 0.06406135f;
    s_toneA[1] = (t * -1.892704f) * t + t * 1.892704f + 0.08217305f;
    s_toneA[2] = (t * 0.8927039f) * t - t * 0.9024581f - 0.02032354f;
}

/* Bilinear-modeled output coupling + Volume potentiometer biquad coefficients */
static void precise_attack_update_vol_filter(float v)
{
    float v2 = v * v;
    float bEdge = v * -0.09807692f;
    s_volB[0] = bEdge;
    s_volB[1] = v * 0.1961538f;
    s_volB[2] = bEdge;

    s_volA[0] = v2 - v * 1.010113f - 0.1002141f;
    s_volA[1] = (v * -2.0f) * v + v * 2.02f + 0.1981151f;
    s_volA[2] = v2 - v * 1.009887f - 0.09790158f;
}

/* Noise gate threshold conversion: -100 * (1 - gateNorm) dB -> linear amplitude */
static void precise_attack_update_gate_threshold(float gateNorm)
{
    s_gateCurr = gateNorm;
    s_gateThresholdDb = (1.0f - gateNorm) * (-100.0f);
    s_gateThresholdLin = (float)pow(10.0, (double)(s_gateThresholdDb / 20.0f));
}

/* Symmetric exponential soft clipper: odd-symmetric diode saturation to +/-0.5 */
static float precise_attack_soft_clip(float x)
{
    if (x > 0.0f) {
        return (1.0f - expf(-2.0f * x)) * 0.5f;
    } else {
        return (1.0f - expf(2.0f * x)) * (-0.5f);
    }
}

/* Direct Form I unnormalized biquad (divides by a[0]) */
static float precise_attack_process_biquad_unnorm(float in,
                                                  const float b[3],
                                                  const float a[3],
                                                  float x[3],
                                                  float y[3])
{
    x[0] = in;
    y[0] = (x[0] * b[0] + x[1] * b[1] + x[2] * b[2]
          - y[1] * a[1] - y[2] * a[2]) / a[0];

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

/* Direct Form I normalized biquad (a0 = 1.0f) for the 15-stage post-EQ bank */
static float precise_attack_process_post_eq_stage(float in,
                                                  PostEqStage *st,
                                                  const float a[2])
{
    st->x[0] = in;
    st->y[0] = st->x[0] * st->b[0]
             + st->x[1] * st->b[1]
             + st->x[2] * st->b[2]
             - st->y[1] * a[0]
             - st->y[2] * a[1];

    st->x[2] = st->x[1];
    st->x[1] = st->x[0];
    st->y[2] = st->y[1];
    st->y[1] = st->y[0];
    return st->y[0];
}

void Precise_Attack_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    /* Initial knob mapping */
    float gain = s_pow0_3[knob[0]];
    s_gainCurr = (gain == 0.0f) ? 0.1f : gain;
    s_toneCurr = s_pow0_7[knob[1]];
    s_volCurr = (float)knob[2] * kInv255;
    s_attackCurr = (float)knob[3];
    s_gateCurr = 0.15f + ((float)knob[4] * kInv255) * 0.55f;

    s_prevPreClip = 0.0f;
    s_currPreClip = 0.0f;

    /* Initialize noise gate timing constants and envelope state */
    s_gateAttackTime = 0.003f;
    s_gateAttackCoeff = 0.9835f;
    s_gateReleaseTime = 0.1f;
    s_gateReleaseCoeff = 0.9995f;
    s_gateHoldSamples = 0.0f;
    s_gateHoldCount = 0.0f;
    s_gateTargetGain = 0.0f;
    s_gateGain = 0.0f;
    s_gatePrevGain = 0.0f;

    /* Clear all filter delay lines and anti-aliasing FIR buffer */
    memset(s_preX, 0, sizeof(s_preX));
    memset(s_preY, 0, sizeof(s_preY));
    memset(s_toneX, 0, sizeof(s_toneX));
    memset(s_toneY, 0, sizeof(s_toneY));
    memset(s_volX, 0, sizeof(s_volX));
    memset(s_volY, 0, sizeof(s_volY));
    for (int i = 0; i < 15; i++) {
        memset(s_postEq[i].x, 0, sizeof(s_postEq[i].x));
        memset(s_postEq[i].y, 0, sizeof(s_postEq[i].y));
    }
    memset(s_aaBuf, 0, sizeof(s_aaBuf));

    /* Compute variable filter coefficients */
    precise_attack_update_pre_filter();
    precise_attack_update_tone_filter(s_toneCurr);
    precise_attack_update_vol_filter(s_volCurr);

    /* Load fixed 15-stage cascaded post-EQ biquad bank (hardware tone-match SOS) */
    s_postEq[0].b[0]  = 0.2384614f;    s_postEq[0].b[1]  = -0.3310298f;   s_postEq[0].b[2]  = 0.0948925f;
    s_postEqA[0][0]   = -0.5619835f;   s_postEqA[0][1]   = 0.0623521f;

    s_postEq[1].b[0]  = 0.689241f;     s_postEq[1].b[1]  = -0.4839127f;   s_postEq[1].b[2]  = 0.1499805f;
    s_postEqA[1][0]   = -1.071681f;    s_postEqA[1][1]   = 0.0754316f;

    s_postEq[2].b[0]  = 0.1149675f;    s_postEq[2].b[1]  = 0.0818581f;    s_postEq[2].b[2]  = 0.043922f;
    s_postEqA[2][0]   = 1.10387456f;   s_postEqA[2][1]   = 0.491232f;

    s_postEq[3].b[0]  = 0.4177534f;    s_postEq[3].b[1]  = -0.8063544f;   s_postEq[3].b[2]  = 0.394048f;
    s_postEqA[3][0]   = -1.9228816f;   s_postEqA[3][1]   = 0.9362431f;

    s_postEq[4].b[0]  = 1.02378631f;   s_postEq[4].b[1]  = -2.04395437f;  s_postEq[4].b[2]  = 1.02044284f;
    s_postEqA[4][0]   = -1.69308913f;  s_postEqA[4][1]   = 0.6959534f;

    s_postEq[5].b[0]  = 0.3498086f;    s_postEq[5].b[1]  = -0.4360123f;   s_postEq[5].b[2]  = 0.1170037f;
    s_postEqA[5][0]   = -1.99620771f;  s_postEqA[5][1]   = 0.9965771f;

    s_postEq[6].b[0]  = 0.0326727f;    s_postEq[6].b[1]  = -0.0602097f;   s_postEq[6].b[2]  = 0.0276147f;
    s_postEqA[6][0]   = -1.39281f;     s_postEqA[6][1]   = 0.4162996f;

    s_postEq[7].b[0]  = 1.02429116f;   s_postEq[7].b[1]  = -2.04395437f;  s_postEq[7].b[2]  = 1.020047f;
    s_postEqA[7][0]   = -1.99696088f;  s_postEqA[7][1]   = 0.9972325f;

    s_postEq[8].b[0]  = 1.25671935f;   s_postEq[8].b[1]  = -2.04395437f;  s_postEq[8].b[2]  = 0.7931372f;
    s_postEqA[8][0]   = -1.67915773f;  s_postEqA[8][1]   = 0.7001989f;

    s_postEq[9].b[0]  = 2.04395437f;   s_postEq[9].b[1]  = -0.0434081f;   s_postEq[9].b[2]  = 0.0014896f;
    s_postEqA[9][0]   = -0.1040038f;   s_postEqA[9][1]   = 0.0656208f;

    s_postEq[10].b[0] = 2.04395437f;   s_postEq[10].b[1] = -0.2345667f;   s_postEq[10].b[2] = 1.48767114f;
    s_postEqA[10][0]  = 0.889223f;     s_postEqA[10][1]  = 0.3991284f;

    s_postEq[11].b[0] = 2.04395437f;   s_postEq[11].b[1] = -0.9261233f;   s_postEq[11].b[2] = 0.1108438f;
    s_postEqA[11][0]  = 0.0967373f;    s_postEqA[11][1]  = 0.0025279f;

    s_postEq[12].b[0] = 2.04395437f;   s_postEq[12].b[1] = 0.9239716f;    s_postEq[12].b[2] = 0.5011989f;
    s_postEqA[12][0]  = -0.1189858f;   s_postEqA[12][1]  = 0.7186151f;

    s_postEq[13].b[0] = 2.04395437f;   s_postEq[13].b[1] = 1.78401518f;   s_postEq[13].b[2] = 0.7065624f;
    s_postEqA[13][0]  = 0.6202246f;    s_postEqA[13][1]  = 0.0220862f;

    s_postEq[14].b[0] = 1.95739293f;   s_postEq[14].b[1] = 2.04395437f;   s_postEq[14].b[2] = 0.1984004f;
    s_postEqA[14][0]  = 1.183612f;     s_postEqA[14][1]  = 0.2293882f;

    /* Compute initial linear gate threshold */
    precise_attack_update_gate_threshold(s_gateCurr);
}

void Precise_Attack_process(float *data,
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

    /* Read target parameters from MCU knob array */
    float gain = s_pow0_3[knob[0]];
    s_gainTarget = (gain == 0.0f) ? 0.1f : gain;
    s_toneTarget = s_pow0_7[knob[1]];
    s_volTarget = (float)knob[2] * kInv255;
    s_attackTarget = (float)knob[3];
    s_gateTarget = 0.15f + ((float)knob[4] * kInv255) * 0.55f;

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Per-sample parameter smoothing */
        s_gainCurr = precise_attack_smooth_param(s_gainCurr, s_gainTarget);
        s_toneCurr = precise_attack_smooth_param(s_toneCurr, s_toneTarget);
        s_volCurr = precise_attack_smooth_param(s_volCurr, s_volTarget);

        float inSample = data[i];

        /* Recompute filter coefficients when smoothed values differ from target (or Attack changed) */
        if (s_gainCurr != s_gainTarget || s_attackCurr != s_attackTarget) {
            s_attackCurr = s_attackTarget;
            precise_attack_update_pre_filter();
        }
        if (s_toneCurr != s_toneTarget) {
            precise_attack_update_tone_filter(s_toneCurr);
        }
        if (s_volCurr != s_volTarget) {
            precise_attack_update_vol_filter(s_volCurr);
        }
        if (s_gateCurr != s_gateTarget) {
            precise_attack_update_gate_threshold(s_gateTarget);
        }

        /* 1. Input noise gate (full-wave peak comparator + attack/hold/release smoother) */
        if (fabsf(inSample) < s_gateThresholdLin) {
            s_gateTargetGain = 0.0f;
        } else {
            s_gateTargetGain = 1.0f;
        }

        if (s_gateTargetGain > s_gatePrevGain) {
            s_gateGain = s_gateAttackCoeff * s_gatePrevGain
                       + (1.0f - s_gateAttackCoeff) * s_gateTargetGain;
            s_gateHoldCount = 0.0f;
        } else if (s_gateHoldCount <= s_gateHoldSamples) {
            s_gateGain = s_gatePrevGain;
            s_gateHoldCount += 1.0f;
        } else if (s_gateHoldCount > s_gateHoldSamples && s_gateTargetGain <= s_gatePrevGain) {
            s_gateGain = s_gateReleaseCoeff * s_gatePrevGain
                       + (1.0f - s_gateReleaseCoeff) * s_gateTargetGain;
        }
        s_gatePrevGain = s_gateGain;

        /* Attenuate input by 0.1f and apply gate gain */
        float gatedIn = (inSample * 0.1f) * s_gateGain;

        /* 2. 3rd-order Drive + 6-position Attack pre-clipping IIR filter */
        s_preX[0] = gatedIn;
        s_preY[0] = (s_preX[0] * s_preB[0]
                   + s_preX[1] * s_preB[1]
                   + s_preX[2] * s_preB[2]
                   + s_preX[3] * s_preB[3]
                   - s_preY[1] * s_preA[1]
                   - s_preY[2] * s_preA[2]
                   - s_preY[3] * s_preA[3]) / s_preA[0];

        s_preX[3] = s_preX[2];
        s_preX[2] = s_preX[1];
        s_preX[1] = s_preX[0];
        s_preY[3] = s_preY[2];
        s_preY[2] = s_preY[1];
        s_preY[1] = s_preY[0];

        s_currPreClip = s_preY[0];

        /* 3. 4x linear-interpolated oversampling + exponential diode soft clipping */
        float prev = s_prevPreClip;
        float step = (s_currPreClip - prev) / 3.0f;
        float x0 = prev;
        float x1 = prev + step;
        float x2 = prev + step * 2.0f;
        float x3 = prev + step * 3.0f;

        float y0 = precise_attack_soft_clip(x0);
        float y1 = precise_attack_soft_clip(x1);
        float y2 = precise_attack_soft_clip(x2);
        float y3 = precise_attack_soft_clip(x3);

        /* 40-tap 4x anti-aliasing decimation FIR (coeffAntiAliasing4x15k) */
        memmove(&s_aaBuf[4], &s_aaBuf[0], 36 * sizeof(float));
        s_aaBuf[3] = y0;
        s_aaBuf[2] = y1;
        s_aaBuf[1] = y2;
        s_aaBuf[0] = y3;

        float firOut = 0.0f;
        for (int k = 39; k >= 0; k--) {
            firOut += coeffAntiAliasing4x15k[k] * s_aaBuf[k];
        }

        s_prevPreClip = s_currPreClip;

        /* Parallel clean feedthrough (non-inverting op-amp clipping stage topology) */
        float sig = firOut + inSample * 2.0f;

        /* 4. Tone biquad -> Volume biquad -> 3.5x gain */
        sig = precise_attack_process_biquad_unnorm(sig, s_toneB, s_toneA, s_toneX, s_toneY);
        sig = precise_attack_process_biquad_unnorm(sig, s_volB, s_volA, s_volX, s_volY);
        sig *= 3.5f;

        /* 5. 15-stage fixed cascaded post-EQ SOS filter bank */
        for (int s = 0; s < 15; s++) {
            sig = precise_attack_process_post_eq_stage(sig, &s_postEq[s], s_postEqA[s]);
        }

        /* 6. Final makeup gain (400.0f) and mono-to-stereo output */
        float out = sig * 400.0f;
        data[i] = out;
        data[i + 1] = out;
    }
}
