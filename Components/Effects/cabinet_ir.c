/*
 * 载入箱体脉冲响应，并对音频帧执行卷积与滤波（支持多实例 CabIrState_t）。
 * Loads cabinet impulse responses and applies partitioned FFT convolution and
 * mic/XYZ/cut filtering to audio frames. Fully reentrant across multiple CAB slots.
 */

#include "cabinet_ir.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "global.h"

#define CABINET_IR_Q23_SCALE 0.00000011920928955078125f
#define CABINET_IR_Q15_SCALE 0.000030517578125f

/* Per-frame non-persistent scratch buffers (never carry state across frames or instances) */
static float s_tmp_store[CABINET_IR_FFT_BUFFER_FLOATS];
static float s_tmp_mul_add[CABINET_IR_FFT_BUFFER_FLOATS];
static float s_tmp_ir_store[CABINET_IR_FFT_BUFFER_FLOATS];
static float s_tmp_add_store[CABINET_IR_FFT_BUFFER_FLOATS];
static float s_ref_frame[CABINET_IR_FFT_BUFFER_FLOATS];
static float s_mic_output[CABINET_IR_FRAME_SAMPLES];

static const float fs_1 = 2.267573696e-5f;

extern int32_t IR_wav_data[1024];

/* Fallback single instance for legacy callers (kept in SDRAM/IR_CAB_RAM, not FIRMWARE_RAM) */
static CabIrState_t *s_legacy_cab_state = NULL;

const float numMicro_Cond67[4][3] = {
    1.0210062f, -1.2008714f, 0.1892380f,
    0.7374714f, -1.2008714f, 0.5984975f,
    1.0935224f, -1.2008714f, 0.5408020f,
    1.2008714f, -0.8212288f, 0.0262158f};
const float denMicro_Cond67[4][2] = {
    -1.2243946f, 0.2381389f,
    -1.5829013f, 0.7543795f,
    -1.3367280f, 0.5983306f,
    -0.5166118f, 0.0614591f};

const float numMicro_Cond87A[4][3] = {
    0.8146218f, -1.5721631f, 0.7582519f,
    1.0890852f, -1.5721631f, 0.7533941f,
    1.2461899f, -1.5721631f, 1.1153248f,
    1.5233570f, -1.5721631f, 0.0705011f};
const float denMicro_Cond87A[4][2] = {
    -1.9615849f, 0.9624643f,
    -1.4080650f, 0.6931924f,
    -1.2662317f, 0.9021364f,
    -0.8873898f, 0.0039114f};

const float numMicro_CondU87[4][3] = {
    0.6552625f, -1.2098854f, 0.5562642f,
    1.0770683f, -1.2098854f, 0.4202884f,
    1.2037525f, -1.2098854f, 0.5913925f,
    1.2098854f, -0.4995773f, 0.2764980f};
const float denMicro_CondU87[4][2] = {
    -1.8906077f, 0.8935994f,
    -1.1368523f, 0.4784928f,
    -1.0194253f, 0.4330779f,
    -0.3396001f, 0.2646976f};

const float numMicro_DynD112[4][3] = {
    0.6518847f, -0.8266906f, 0.2199069f,
    0.9839069f, -1.2451600f, 0.8856720f,
    0.6955836f, -0.8623112f, 0.1705619f,
    1.7613033f, -2.7116642f, 1.0201847f};
const float denMicro_DynD112[4][2] = {
    -1.4197773f, 0.6274217f,
    -1.2873446f, 0.8285174f,
    -1.0309382f, 0.0534718f,
    -1.7681070f, 0.7730353f};

const float numMicro_DynE609[4][3] = {
    0.8745776f, -1.3704029f, 0.7133904f,
    0.9831335f, -1.3704029f, 0.3971186f,
    1.1526248f, -1.3704029f, 0.9407673f,
    1.3672851f, -1.3704029f, 0.0258896f};
const float denMicro_DynE609[4][2] = {
    -1.9507365f, 0.9517362f,
    -1.2451080f, 0.8785122f,
    -1.4944218f, 0.7516922f,
    -0.3225491f, 0.0081177f};

const float numMicro_DynRe16[4][3] = {
    0.7504036f, -1.3386754f, 0.5896810f,
    0.9143059f, -1.3386754f, 0.8389351f,
    1.3386754f, -0.4272082f, 0.0538723f,
    1.3386754f, -0.0088404f, 0.0013820f};
const float denMicro_DynRe16[4][2] = {
    -1.7961911f, 0.8022595f,
    -1.4817965f, 0.9336634f,
    -0.7492433f, 0.2927190f,
    0.4685370f, 0.0898413f};

const float numMicro_DynDy57[4][3] = {
    0.8501609f, -1.3375209f, 0.4904164f,
    1.3375209f, -1.2596841f, 0.1660726f,
    1.1866300f, -1.3375209f, 0.5462669f,
    1.3375209f, -1.0826195f, 0.0066019f};
const float denMicro_DynDy57[4][2] = {
    -1.0045494f, 0.0572098f,
    -1.4168210f, 0.5701812f,
    -0.8511673f, 0.4180015f,
    -0.9509484f, 0.0067893f};

const float numMicro_DynDy58[4][3] = {
    0.1400387f, -0.1418982f, 0.0709289f,
    1.8485992f, -3.0782320f, 1.2387264f,
    2.5030704f, -3.0782320f, 2.3180212f,
    3.0782320f, -0.5276564f, 0.2220059f};
const float denMicro_DynDy58[4][2] = {
    -1.0978272f, 0.5851146f,
    -1.4683982f, 0.4950085f,
    -1.2314162f, 0.9292728f,
    -0.0983326f, 0.1055451f};

const float numMicro_DynDy421[4][3] = {
    0.8439389f, -1.4475458f, 0.6055236f,
    1.0682695f, -1.4475458f, 0.9350647f,
    1.4475458f, -1.4311754f, 0.9163232f,
    1.4475458f, 0.6203235f, 0.1093613f};
const float denMicro_DynDy421[4][2] = {
    -1.2232547f, 0.2346106f,
    -1.3190231f, 0.8229315f,
    -1.1685681f, 0.7255945f,
    0.2103892f, 0.0115391f};

const float numMicro_Invert[4][3] = {
    0.7955776f, -1.5839753f, 0.7888849f,
    0.8465730f, -1.5839753f, 0.7739854f,
    1.1818860f, -1.5839753f, 1.1805396f,
    1.2448861f, -1.5839753f, 1.1800475f};
const float denMicro_Invert[4][2] = {
    -1.9920678f, 0.9926665f,
    -1.8641524f, 0.9082836f,
    -1.3405739f, 0.9994546f,
    -1.2697567f, 0.9447368f};

const float numMicro_RibR121[4][3] = {
    0.7130110f, -1.2698513f, 0.5584054f,
    0.9756324f, -1.2698513f, 0.3707913f,
    1.2698513f, -1.2219998f, 0.8039985f,
    1.2698513f, 0.0004752f, 0.0052809f};
const float denMicro_RibR121[4][2] = {
    -1.8852193f, 0.8872563f,
    -1.3845202f, 0.5284825f,
    -0.8821101f, 0.6175422f,
    0.0562901f, 0.0088558f};

static void calcPeakFilterCoeff(float dbGain, uint16_t f0, float *num, float *den)
{
    float A, w0, a;
    float aDivA;
    float aMultA;

    A = powf(10.0f, (dbGain / 40.f));
    w0 = (float)1.308996938995746e-4 * f0;
    a = sinf(w0) * 0.25f;
    aDivA = a / A;
    aMultA = a * A;

    num[0] = 1.0f + aMultA;
    num[1] = -2.f * cosf(w0);
    num[2] = 1.0f - aMultA;

    den[0] = 1.0f + aDivA;
    den[1] = num[1];
    den[2] = 1.0f - aDivA;
}

static void cab_highpass(float f0, float Q, float *num, float *den)
{
    float w0 = 2.0f * PI * (f0 * fs_1);
    float a = sinf(w0) / (2.0f * Q);

    num[0] = (1.0f + cosf(w0)) * 0.5f;
    num[1] = -(1.0f + cosf(w0));
    num[2] = num[0];
    den[0] = 1.0f + a;
    den[1] = -2.0f * cosf(w0);
    den[2] = 1.0f - a;
}

static void cab_lowpass(float f0, float Q, float *num, float *den)
{
    float w0 = 2.0f * PI * (f0 * fs_1);
    float a = sinf(w0) / (2.0f * Q);

    num[0] = (1.0f - cosf(w0)) * 0.5f;
    num[1] = 1.0f - cosf(w0);
    num[2] = num[0];
    den[0] = 1.0f + a;
    den[1] = -2.0f * cosf(w0);
    den[2] = 1.0f - a;
}

static void calcLowCutFilterCoeff(CabIrState_t *st)
{
    cab_highpass(st->knobLowCutOld, 0.707f, st->numHP, st->denHP);
}

static void calcHiCutFilterCoeff(CabIrState_t *st)
{
    cab_lowpass(st->knobHiCutOld, 0.707f, st->numLP, st->denLP);
}

static void MicPhoneIIR_Filter(CabIrState_t *st, float *inOutData,
                               const float num[CABINET_IR_MIC_FILTER_STAGES][3],
                               const float den[CABINET_IR_MIC_FILTER_STAGES][2])
{
    uint32_t stage;
    uint32_t next_stage;
    uint32_t sample_index;
    for (sample_index = 0; sample_index < CABINET_IR_FRAME_SAMPLES; sample_index++)
    {
        st->xMicPhone[0][0] = inOutData[sample_index];
        for (stage = 0; stage < CABINET_IR_MIC_FILTER_STAGES; stage++)
        {
            secondOrderFilter((float *)&num[stage][0], (float *)&den[stage][0],
                              &st->xMicPhone[stage][0], &st->yMicPhone[stage][0]);
            next_stage = stage + 1U;
            st->xMicPhone[next_stage][0] = st->yMicPhone[stage][0];
        }
        inOutData[sample_index] = st->yMicPhone[CABINET_IR_MIC_FILTER_STAGES - 1U][0];
    }
}

static void MicPhoneTypeSelect(CabIrState_t *st, float *inOutData, __IO uint16_t *knob)
{
    switch (knob[0])
    {
    case 1:
        MicPhoneIIR_Filter(st, inOutData, numMicro_DynDy57, denMicro_DynDy57);
        break;
    case 2:
        MicPhoneIIR_Filter(st, inOutData, numMicro_DynDy58, denMicro_DynDy58);
        break;
    case 3:
        MicPhoneIIR_Filter(st, inOutData, numMicro_DynDy421, denMicro_DynDy421);
        break;
    case 4:
        MicPhoneIIR_Filter(st, inOutData, numMicro_DynRe16, denMicro_DynRe16);
        break;
    case 5:
        MicPhoneIIR_Filter(st, inOutData, numMicro_DynD112, denMicro_DynD112);
        break;
    case 6:
    case 7:
        MicPhoneIIR_Filter(st, inOutData, numMicro_DynE609, denMicro_DynE609);
        break;
    case 8:
        MicPhoneIIR_Filter(st, inOutData, numMicro_Cond87A, denMicro_Cond87A);
        break;
    case 9:
        MicPhoneIIR_Filter(st, inOutData, numMicro_CondU87, denMicro_CondU87);
        break;
    case 10:
        MicPhoneIIR_Filter(st, inOutData, numMicro_RibR121, denMicro_RibR121);
        break;
    case 11:
        MicPhoneIIR_Filter(st, inOutData, numMicro_Cond67, denMicro_Cond67);
        break;
    case 12:
        MicPhoneIIR_Filter(st, inOutData, numMicro_Invert, denMicro_Invert);
        break;
    default:
        break;
    }
}

static void AllFiterInit(CabIrState_t *st, __IO uint16_t *knob, int flag)
{
    float gainBass = 12.f * knob[2] / 255.f;
    if ((gainBass != st->gainBassOld) || flag)
    {
        calcPeakFilterCoeff(gainBass, 80, st->numBass, st->denBass);
        st->gainBassOld = gainBass;
    }

    float gainMiddle = -8.f * knob[4] / 255.f;
    if ((gainMiddle != st->gainMiddleOld) || flag)
    {
        calcPeakFilterCoeff(gainMiddle, 500, st->numMiddle, st->denMiddle);
        st->gainMiddleOld = gainMiddle;
    }

    float gainTreble = 12.f * knob[3] / 255.f;
    if ((gainTreble != st->gainTrebleOld) || flag)
    {
        calcPeakFilterCoeff(gainTreble, 2000, st->numTreble, st->denTreble);
        st->gainTrebleOld = gainTreble;
    }

    calcLowCutFilterCoeff(st);
    calcHiCutFilterCoeff(st);
}

static void XYZ_Filter(CabIrState_t *st, float *inOutData, __IO uint16_t *knob)
{
    if (knob[0] != 0)
    {
        for (uint16_t cnt = 0; cnt < CABINET_IR_FRAME_SAMPLES; cnt++)
        {
            st->xBass[0] = inOutData[cnt];
            SecondOrderFilterVA(st->numBass, st->denBass, st->xBass, st->yBass);
            inOutData[cnt] = st->yBass[0];

            st->xMiddle[0] = inOutData[cnt];
            SecondOrderFilterVA(st->numMiddle, st->denMiddle, st->xMiddle, st->yMiddle);
            inOutData[cnt] = st->yMiddle[0];

            st->xTreble[0] = inOutData[cnt];
            SecondOrderFilterVA(st->numTreble, st->denTreble, st->xTreble, st->yTreble);
            inOutData[cnt] = st->yTreble[0] * (1.f - (knob[4] / 2550.f));
        }
    }
}

static float cab_limit(float x, float Line)
{
    if (x < -Line)
        return -Line;
    if (x > Line)
        return Line;
    return x;
}

static void complex_mul_and_add(float *tmpConv, float *tmpRef)
{
    memset(s_tmp_mul_add, 0, sizeof(float) * CABINET_IR_FFT_BUFFER_FLOATS);
    arm_cmplx_mult_cmplx_f32(tmpConv, tmpRef, s_tmp_mul_add, CABINET_IR_FFT_BUFFER_FLOATS);
    for (uint32_t j = 0; j < CABINET_IR_FFT_BUFFER_FLOATS; j++)
        s_tmp_add_store[j] += s_tmp_mul_add[j];
}

void cabinet_ir_native_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                            volatile uint16_t *knob, uint16_t *tap_tempo)
{
    CabIrState_t *st = (CabIrState_t *)state;
    (void)tap_tempo;

    if (!st || !sdram_buf || (sdram_bytes < sizeof(CabIrSdram_t)) || !knob)
    {
        return;
    }

    memset(st, 0, sizeof(*st));
    st->sdram = (CabIrSdram_t *)sdram_buf;
    s_legacy_cab_state = st;

    st->knobLowCutOld = knob[5];
    st->knobHiCutOld  = knob[6];
    st->knobGainOld   = knob[1] * d255;

    memset(st->sdram, 0, sizeof(CabIrSdram_t));
    memset(s_tmp_store, 0, sizeof(s_tmp_store));
    memset(s_tmp_add_store, 0, sizeof(s_tmp_add_store));

    for (uint32_t i = 0; i < CABINET_IR_PARTITION_COUNT; i++)
    {
        memset(s_tmp_ir_store, 0, sizeof(s_tmp_ir_store));
        for (uint32_t j = 0; j < CABINET_IR_FRAME_SAMPLES; j++)
        {
            s_tmp_ir_store[2U * j] = IR_wav_data[i * CABINET_IR_FRAME_SAMPLES + j] * CABINET_IR_Q23_SCALE;
        }
        arm_cfft_f32(&arm_cfft_sR_f32_len128, s_tmp_ir_store, 0, 1);
        for (uint32_t j = 0; j < CABINET_IR_FFT_BUFFER_FLOATS; j++)
        {
            st->sdram->ir_fft[i][j] = s_tmp_ir_store[j];
        }
    }

    AllFiterInit(st, knob, 1);
}

void cabinet_ir_native_process(void *state, float *data, uint16_t frame_size,
                               volatile uint16_t *knob, uint8_t *bypass_type,
                               uint8_t *module_switch, uint16_t *tap_tempo,
                               uint16_t *ext_param)
{
    CabIrState_t *st = (CabIrState_t *)state;
    (void)bypass_type;
    (void)tap_tempo;
    (void)ext_param;

    if (!st || !st->sdram || !data || !knob || !module_switch)
    {
        return;
    }

    st->knobGain = knob[1] * d255;
    {
        float gain_smoothing_factor = 2.2676e-04f;
        float gain_delta = (st->knobGain - st->knobGainOld) * gain_smoothing_factor;
        st->knobGainOld += gain_delta;
        st->knobGainOld = knobRotateDelta(st->knobGainOld, st->knobGain, 0.002f);
    }

    if (!(*module_switch))
    {
        return;
    }

    st->knobLowCut = knob[5];
    st->knobHiCut  = knob[6];

    for (uint16_t i = 0; i < frame_size; i += 2U)
    {
        float tmp_value = data[i];
        s_ref_frame[i / 2U + CABINET_IR_FRAME_SAMPLES] = tmp_value;
        s_ref_frame[i / 2U] = st->ref_old[i / 2U];
        st->ref_old[i / 2U] = tmp_value;
    }

    memset(s_tmp_store, 0, sizeof(s_tmp_store));
    {
        arm_rfft_fast_instance_f32 real_fft;
        arm_rfft_fast_init_f32(&real_fft, CABINET_IR_FFT_POINTS);
        arm_rfft_fast_f32(&real_fft, s_ref_frame, s_tmp_store, 0);
    }

    s_tmp_store[2U * CABINET_IR_FRAME_SAMPLES] = s_tmp_store[1];
    s_tmp_store[1] = 0.0f;
    s_tmp_store[2U * CABINET_IR_FRAME_SAMPLES + 1U] = 0.0f;
    for (uint32_t i = CABINET_IR_FFT_POINTS + 2U; i < CABINET_IR_FFT_BUFFER_FLOATS; i++)
    {
        if (!(i % 2U))
            s_tmp_store[i] = s_tmp_store[CABINET_IR_FFT_BUFFER_FLOATS - i];
        else
            s_tmp_store[i] = -s_tmp_store[CABINET_IR_FFT_BUFFER_FLOATS - i + 2U];
    }

    memset(s_tmp_add_store, 0, sizeof(s_tmp_add_store));
    for (int i = (int)CABINET_IR_PARTITION_COUNT - 2; i >= 0; i--)
    {
        memcpy(st->sdram->convolution_add_array[i + 1],
               st->sdram->convolution_add_array[i],
               sizeof(float) * CABINET_IR_FFT_BUFFER_FLOATS);
        complex_mul_and_add(st->sdram->convolution_add_array[i + 1], st->sdram->ir_fft[i + 1]);
    }
    memcpy(st->sdram->convolution_add_array[0], s_tmp_store, sizeof(float) * CABINET_IR_FFT_BUFFER_FLOATS);
    complex_mul_and_add(st->sdram->convolution_add_array[0], st->sdram->ir_fft[0]);

    arm_cfft_f32(&arm_cfft_sR_f32_len128, s_tmp_add_store, 1, 1);

    for (size_t i = 0; i < CABINET_IR_FRAME_SAMPLES; i++)
    {
        s_mic_output[i] = s_tmp_add_store[CABINET_IR_FFT_POINTS + i * 2U];
    }

    MicPhoneTypeSelect(st, s_mic_output, knob);
    AllFiterInit(st, knob, 0);
    XYZ_Filter(st, s_mic_output, knob);

    for (size_t i = 0; i < CABINET_IR_FRAME_SAMPLES; i++)
    {
        float limited_sample = cab_limit(s_mic_output[i] * st->knobGainOld * 0.27f, 2.7549f);

        if (st->knobLowCutOld != st->knobLowCut)
        {
            st->knobLowCutOld = st->knobLowCut;
            calcLowCutFilterCoeff(st);
        }
        if (st->knobHiCutOld != st->knobHiCut)
        {
            st->knobHiCutOld = st->knobHiCut;
            calcHiCutFilterCoeff(st);
        }

        if (st->knobHiCutOld > 20000.0f)
        {
            st->yLP[0] = limited_sample;
        }
        else
        {
            st->xLP[0] = limited_sample;
            SecondOrderFilterVA(st->numLP, st->denLP, st->xLP, st->yLP);
        }

        if (st->knobLowCutOld < 20.0f)
        {
            st->yHP[0] = st->yLP[0];
        }
        else
        {
            st->xHP[0] = st->yLP[0];
            SecondOrderFilterVA(st->numHP, st->denHP, st->xHP, st->yHP);
        }

        data[2U * i + 1U] = data[2U * i] = st->yHP[0];
    }
}

void IR_CAB_IR_init(__IO uint16_t *knob, uint16_t *tapTempo)
{
    if (s_legacy_cab_state && s_legacy_cab_state->sdram)
    {
        cabinet_ir_native_init(s_legacy_cab_state, s_legacy_cab_state->sdram,
                               sizeof(CabIrSdram_t), knob, tapTempo);
    }
}

void IR_CAB_IR_process(float *data, uint16_t frameSize, __IO uint16_t *knob,
                       uchar *bypassType, uchar *moduleSwitch,
                       uint16_t *tapTempo, uint16_t *extParam)
{
    if (s_legacy_cab_state)
    {
        cabinet_ir_native_process(s_legacy_cab_state, data, frameSize, knob,
                                  bypassType, moduleSwitch, tapTempo, extParam);
    }
}
