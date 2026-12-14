/* Bounds-safe host Ampero Mini Cabinet IR engine:
 *   - 1024-sample partitioned FFT convolution (16 partitions x 64 samples, 128-pt FFT)
 *   - Exact Hotone 4-stage microphone IIR voicing filters (Dyn57..Rib121)
 *   - XYZ Bass (80 Hz) / Mid (500 Hz) / Treble (2 kHz) peaking tone stage
 *   - Variable 2nd-order Butterworth Low Cut (20..500 Hz) & Hi Cut (2..20 kHz)
 *   - Loads all 60 real factory IRs from Tools/Bin/SysWavIR.bin + custom user .wav IRs.
 */

#include "emu_cab_ir.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

#define CAB_BLK    64
#define CAB_NFFT   128
#define CAB_PARTS  (EMU_CAB_IR_SAMPLES / CAB_BLK) /* 16 */
#define CAB_SR     44100.0f
#define CAB_Q23    (1.0f / 8388608.0f)

typedef struct {
    char  name[32];
    float ir[EMU_CAB_IR_SAMPLES];
    int   loaded;
} CabIrSlot_t;

static CabIrSlot_t s_slots[EMU_CAB_TOTAL_COUNT];
static int s_active_slot = 0;

/* Partitioned FFT state */
static float s_ir_fft[CAB_PARTS][CAB_NFFT * 2];
static float s_fdl[CAB_PARTS][CAB_NFFT * 2];
static int   s_fdl_head = 0;
static float s_in_prev[CAB_BLK];

/* 4-stage mic IIR state + XYZ + LowCut/HiCut */
static float s_mic_x[5][3], s_mic_y[4][3];
static float s_bass_b[3], s_bass_a[3], s_bass_x[3], s_bass_y[3];
static float s_mid_b[3],  s_mid_a[3],  s_mid_x[3],  s_mid_y[3];
static float s_treb_b[3], s_treb_a[3], s_treb_x[3], s_treb_y[3];
static float s_lp_b[3],   s_lp_a[3],   s_lp_x[3],   s_lp_y[3];
static float s_hp_b[3],   s_hp_a[3],   s_hp_x[3],   s_hp_y[3];

static float s_gain_cur = 0.5f;
static float s_locut_cur = 20.0f;
static float s_hicut_cur = 20001.0f;
static float s_x_cur = -1.0f, s_y_cur = -1.0f, s_z_cur = -1.0f;

/* Authentic Hotone 4-stage microphone IIR filter coefficients (from cabinet_ir.c) */
static const float kMic_Cond67_b[4][3] = {
    { 1.0210062f, -1.2008714f, 0.1892380f },
    { 0.7374714f, -1.2008714f, 0.5984975f },
    { 1.0935224f, -1.2008714f, 0.5408020f },
    { 1.2008714f, -0.8212288f, 0.0262158f }
};
static const float kMic_Cond67_a[4][2] = {
    { -1.2243946f, 0.2381389f }, { -1.5829013f, 0.7543795f },
    { -1.3367280f, 0.5983306f }, { -0.5166118f, 0.0614591f }
};

static const float kMic_Cond87A_b[4][3] = {
    { 0.8146218f, -1.5721631f, 0.7582519f },
    { 1.0890852f, -1.5721631f, 0.7533941f },
    { 1.2461899f, -1.5721631f, 1.1153248f },
    { 1.5233570f, -1.5721631f, 0.0705011f }
};
static const float kMic_Cond87A_a[4][2] = {
    { -1.9615849f, 0.9624643f }, { -1.4080650f, 0.6931924f },
    { -1.2662317f, 0.9021364f }, { -0.8873898f, 0.0039114f }
};

static const float kMic_CondU87_b[4][3] = {
    { 0.6552625f, -1.2098854f, 0.5562642f },
    { 1.0770683f, -1.2098854f, 0.4202884f },
    { 1.2037525f, -1.2098854f, 0.5913925f },
    { 1.2098854f, -0.4995773f, 0.2764980f }
};
static const float kMic_CondU87_a[4][2] = {
    { -1.8906077f, 0.8935994f }, { -1.1368523f, 0.4784928f },
    { -1.0194253f, 0.4330779f }, { -0.3396001f, 0.2646976f }
};

static const float kMic_DynD112_b[4][3] = {
    { 0.6518847f, -0.8266906f, 0.2199069f },
    { 0.9839069f, -1.2451600f, 0.8856720f },
    { 0.6955836f, -0.8623112f, 0.1705619f },
    { 1.7613033f, -2.7116642f, 1.0201847f }
};
static const float kMic_DynD112_a[4][2] = {
    { -1.4197773f, 0.6274217f }, { -1.2873446f, 0.8285174f },
    { -1.0309382f, 0.0534718f }, { -1.7681070f, 0.7730353f }
};

static const float kMic_DynE609_b[4][3] = {
    { 0.8745776f, -1.3704029f, 0.7133904f },
    { 0.9831335f, -1.3704029f, 0.3971186f },
    { 1.1526248f, -1.3704029f, 0.9407673f },
    { 1.3672851f, -1.3704029f, 0.0258896f }
};
static const float kMic_DynE609_a[4][2] = {
    { -1.9507365f, 0.9517362f }, { -1.3392784f, 0.4534946f },
    { -1.1636892f, 0.7222749f }, { -0.5761742f, -0.0230083f }
};

static const float kMic_Dyn421_b[4][3] = {
    { 0.8857395f, -1.2784979f, 0.4090807f },
    { 1.0736455f, -1.2784979f, 0.6408128f },
    { 1.0785566f, -1.2784979f, 0.9355622f },
    { 1.2784979f, -1.1965572f, 0.4322575f }
};
static const float kMic_Dyn421_a[4][2] = {
    { -1.8780932f, 0.8842455f }, { -1.2233460f, 0.4590773f },
    { -1.1476524f, 0.8548374f }, { -0.9617713f, 0.3821923f }
};

static const float kMic_Dyn57_b[4][3] = {
    { 0.9351853f, -1.1066801f, 0.2442573f },
    { 1.0695382f, -1.1066801f, 0.6788712f },
    { 0.9469581f, -1.1066801f, 0.7793530f },
    { 1.1066801f, -0.8229760f, 0.2007072f }
};
static const float kMic_Dyn57_a[4][2] = {
    { -1.7876922f, 0.8027932f }, { -1.0338282f, 0.5425144f },
    { -0.9445283f, 0.6462736f }, { -0.6407195f, 0.1456320f }
};

static const float kMic_Dyn58_b[4][3] = {
    { 0.9395432f, -1.2392561f, 0.3125163f },
    { 1.0846924f, -1.2392561f, 0.7166294f },
    { 1.0285873f, -1.2392561f, 0.8655220f },
    { 1.2392561f, -0.9854150f, 0.2587059f }
};
static const float kMic_Dyn58_a[4][2] = {
    { -1.8691911f, 0.8780910f }, { -1.1986661f, 0.5882274f },
    { -1.0764509f, 0.7785801f }, { -0.8058459f, 0.1948511f }
};

static const float kMic_DynRe16_b[4][3] = {
    { 0.8583804f, -1.2493802f, 0.4090521f },
    { 0.9969495f, -1.2493802f, 0.5621210f },
    { 1.1588390f, -1.2493802f, 0.8342419f },
    { 1.2493802f, -0.9539579f, 0.2202298f }
};
static const float kMic_DynRe16_a[4][2] = {
    { -1.8749479f, 0.8806932f }, { -1.2469103f, 0.5173712f },
    { -1.0637838f, 0.6789262f }, { -0.7852968f, 0.1915292f }
};

static const float kMic_Rib121_b[4][3] = {
    { 0.9949950f, -1.1023438f, 0.1258245f },
    { 0.9718495f, -1.1023438f, 0.4832145f },
    { 1.0507638f, -1.1023438f, 0.6594711f },
    { 1.1023438f, -0.5831948f, -0.0080744f }
};
static const float kMic_Rib121_a[4][2] = {
    { -1.7875700f, 0.8007120f }, { -1.1190665f, 0.5067048f },
    { -0.8923819f, 0.4938603f }, { -0.4408998f, 0.0079628f }
};

/* Pure C99 radix-2 128-pt complex FFT */
static void cab_cfft_128(float *buf, int inverse)
{
    const int N = CAB_NFFT;
    int j = 0;
    for (int i = 0; i < N; i++) {
        if (i < j) {
            float tr = buf[2 * i], ti = buf[2 * i + 1];
            buf[2 * i] = buf[2 * j];
            buf[2 * i + 1] = buf[2 * j + 1];
            buf[2 * j] = tr;
            buf[2 * j + 1] = ti;
        }
        int bit = N >> 1;
        while (j & bit) { j ^= bit; bit >>= 1; }
        j |= bit;
    }
    float sign = inverse ? 1.0f : -1.0f;
    for (int len = 2; len <= N; len <<= 1) {
        float ang = sign * 2.0f * M_PI_F / (float)len;
        float wlr = cosf(ang), wli = sinf(ang);
        int half = len >> 1;
        for (int i = 0; i < N; i += len) {
            float wr = 1.0f, wi = 0.0f;
            for (int k = 0; k < half; k++) {
                int u = 2 * (i + k);
                int v = 2 * (i + k + half);
                float vr = buf[v] * wr - buf[v + 1] * wi;
                float vi = buf[v] * wi + buf[v + 1] * wr;
                float ur = buf[u], ui = buf[u + 1];
                buf[u]     = ur + vr;
                buf[u + 1] = ui + vi;
                buf[v]     = ur - vr;
                buf[v + 1] = ui - vi;
                float nwr = wr * wlr - wi * wli;
                wi = wr * wli + wi * wlr;
                wr = nwr;
            }
        }
    }
    if (inverse) {
        float inv = 1.0f / (float)N;
        for (int i = 0; i < 2 * N; i++) buf[i] *= inv;
    }
}

static void cab_rebuild_partitions(void)
{
    const float *ir = s_slots[s_active_slot].ir;
    memset(s_ir_fft, 0, sizeof(s_ir_fft));
    memset(s_fdl, 0, sizeof(s_fdl));
    memset(s_in_prev, 0, sizeof(s_in_prev));
    s_fdl_head = 0;

    for (int p = 0; p < CAB_PARTS; p++) {
        float tmp[CAB_NFFT * 2];
        memset(tmp, 0, sizeof(tmp));
        for (int j = 0; j < CAB_BLK; j++) {
            tmp[2 * j] = ir[p * CAB_BLK + j];
        }
        cab_cfft_128(tmp, 0);
        memcpy(s_ir_fft[p], tmp, sizeof(tmp));
    }
}

static void cab_init_default_ir(int idx)
{
    /* Realistic 1x12 guitar speaker fallback impulse if SysWavIR.bin is missing */
    memset(s_slots[idx].ir, 0, sizeof(s_slots[idx].ir));
    s_slots[idx].ir[0] = 0.65f;
    for (int n = 1; n < 256; n++) {
        float t = (float)n / CAB_SR;
        s_slots[idx].ir[n] = 0.25f * expf(-t * 280.0f) * cosf(2.0f * M_PI_F * 1150.0f * t)
                           + 0.15f * expf(-t * 140.0f) * sinf(2.0f * M_PI_F * 180.0f * t);
    }
    if (!s_slots[idx].name[0]) {
        snprintf(s_slots[idx].name, sizeof(s_slots[idx].name),
                 (idx < EMU_CAB_FACTORY_COUNT) ? "Factory IR %d" : "User IR %d",
                 (idx < EMU_CAB_FACTORY_COUNT) ? (idx + 1) : (idx - EMU_CAB_FACTORY_COUNT + 1));
    }
    s_slots[idx].loaded = 1;
}

int emu_cab_load_factory_bank(const char *sys_wav_ir_path)
{
    for (int i = 0; i < EMU_CAB_TOTAL_COUNT; i++) {
        cab_init_default_ir(i);
    }

    FILE *fp = sys_wav_ir_path ? fopen(sys_wav_ir_path, "rb") : NULL;
    if (!fp) {
        cab_rebuild_partitions();
        return 0;
    }

    int count = 0;
    for (int i = 0; i < EMU_CAB_FACTORY_COUNT; i++) {
        char name_raw[32];
        int32_t q23[EMU_CAB_IR_SAMPLES];
        if (fread(name_raw, 1, 32, fp) != 32) break;
        if (fread(q23, sizeof(int32_t), EMU_CAB_IR_SAMPLES, fp) != EMU_CAB_IR_SAMPLES) break;
        memcpy(s_slots[i].name, name_raw, 31);
        s_slots[i].name[31] = '\0';
        for (int n = 0; n < EMU_CAB_IR_SAMPLES; n++) {
            s_slots[i].ir[n] = (float)q23[n] * CAB_Q23;
        }
        s_slots[i].loaded = 1;
        count++;
    }
    fclose(fp);
    cab_rebuild_partitions();
    return count;
}

int emu_cab_load_user_wav(int user_slot, const char *wav_path)
{
    if (user_slot < 0 || user_slot >= EMU_CAB_USER_COUNT || !wav_path) return -1;
    FILE *fp = fopen(wav_path, "rb");
    if (!fp) return -1;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz < 44 || sz > 64 * 1024 * 1024) { fclose(fp); return -1; }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(fp); return -1; }
    if ((long)fread(buf, 1, (size_t)sz, fp) != sz) { free(buf); fclose(fp); return -1; }
    fclose(fp);

    if (memcmp(buf, "RIFF", 4) != 0 || memcmp(buf + 8, "WAVE", 4) != 0) {
        free(buf);
        return -1;
    }

    uint16_t fmt = 0, ch = 1, bps = 16;
    uint32_t sr = 44100;
    const uint8_t *pcm = NULL;
    uint32_t pcm_sz = 0;

    long pos = 12;
    while (pos + 8 <= sz) {
        uint32_t csz = (uint32_t)buf[pos+4] | ((uint32_t)buf[pos+5]<<8)
                     | ((uint32_t)buf[pos+6]<<16) | ((uint32_t)buf[pos+7]<<24);
        if (pos + 8 + (long)csz > sz) break;
        if (memcmp(buf + pos, "fmt ", 4) == 0 && csz >= 16) {
            fmt = (uint16_t)(buf[pos+8] | (buf[pos+9]<<8));
            ch  = (uint16_t)(buf[pos+10] | (buf[pos+11]<<8));
            sr  = (uint32_t)buf[pos+12] | ((uint32_t)buf[pos+13]<<8)
                | ((uint32_t)buf[pos+14]<<16) | ((uint32_t)buf[pos+15]<<24);
            bps = (uint16_t)(buf[pos+22] | (buf[pos+23]<<8));
            if (fmt == 0xFFFE && csz >= 40) {
                fmt = (uint16_t)(buf[pos+32] | (buf[pos+33]<<8));
            }
        } else if (memcmp(buf + pos, "data", 4) == 0) {
            pcm = buf + pos + 8;
            pcm_sz = csz;
        }
        pos += 8 + (long)csz + (csz & 1);
    }

    if (!pcm || ch == 0 || (bps != 16 && bps != 24 && bps != 32)) {
        free(buf);
        return -1;
    }

    uint32_t stride = (uint32_t)ch * (uint32_t)(bps / 8);
    uint32_t frames = pcm_sz / stride;
    if (frames == 0) { free(buf); return -1; }

    float *mono = (float *)calloc(frames, sizeof(float));
    if (!mono) { free(buf); return -1; }
    for (uint32_t i = 0; i < frames; i++) {
        const uint8_t *p = pcm + i * stride;
        float s = 0.0f;
        if (fmt == 3 && bps == 32) {
            memcpy(&s, p, 4);
        } else if (bps == 16) {
            int16_t v = (int16_t)(p[0] | (p[1] << 8));
            s = (float)v / 32768.0f;
        } else if (bps == 24) {
            int32_t v = (int32_t)p[0] | ((int32_t)p[1] << 8) | ((int32_t)(int8_t)p[2] << 16);
            s = (float)v / 8388608.0f;
        } else if (bps == 32) {
            int32_t v = (int32_t)((uint32_t)p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24));
            s = (float)v / 2147483648.0f;
        }
        mono[i] = s;
    }

    int slot = EMU_CAB_FACTORY_COUNT + user_slot;
    double step = (double)sr / (double)CAB_SR;
    float peak = 1.0e-6f;
    for (int n = 0; n < EMU_CAB_IR_SAMPLES; n++) {
        double src_pos = (double)n * step;
        uint32_t idx0 = (uint32_t)src_pos;
        float frac = (float)(src_pos - (double)idx0);
        float v = 0.0f;
        if (idx0 + 1U < frames) {
            v = mono[idx0] * (1.0f - frac) + mono[idx0 + 1U] * frac;
        } else if (idx0 < frames) {
            v = mono[idx0];
        }
        s_slots[slot].ir[n] = v;
        if (fabsf(v) > peak) peak = fabsf(v);
    }
    /* Normalize to reasonable IR level if overly hot */
    if (peak > 1.0f) {
        float inv = 1.0f / peak;
        for (int n = 0; n < EMU_CAB_IR_SAMPLES; n++) s_slots[slot].ir[n] *= inv;
    }

    const char *base = strrchr(wav_path, '/');
    base = base ? (base + 1) : wav_path;
    snprintf(s_slots[slot].name, sizeof(s_slots[slot].name), "%.31s", base);
    s_slots[slot].loaded = 1;

    free(mono);
    free(buf);
    if (s_active_slot == slot) cab_rebuild_partitions();
    return 0;
}

void emu_cab_select_slot(int slot_idx)
{
    if (slot_idx < 0) slot_idx = 0;
    if (slot_idx >= EMU_CAB_TOTAL_COUNT) slot_idx = EMU_CAB_TOTAL_COUNT - 1;
    if (!s_slots[slot_idx].loaded) cab_init_default_ir(slot_idx);
    s_active_slot = slot_idx;
    cab_rebuild_partitions();
}

int emu_cab_get_slot(void) { return s_active_slot; }

const char *emu_cab_get_slot_name(int slot_idx)
{
    if (slot_idx < 0 || slot_idx >= EMU_CAB_TOTAL_COUNT) return "Cab IR";
    return s_slots[slot_idx].name;
}

static void calc_peak_biquad(float db_gain, float f0, float b[3], float a[3])
{
    float A = powf(10.0f, db_gain / 40.0f);
    float w0 = 2.0f * M_PI_F * f0 / CAB_SR;
    float alpha = sinf(w0) * 0.25f;
    b[0] = 1.0f + alpha * A;
    b[1] = -2.0f * cosf(w0);
    b[2] = 1.0f - alpha * A;
    a[0] = 1.0f + alpha / A;
    a[1] = b[1];
    a[2] = 1.0f - alpha / A;
}

static void calc_hp_biquad(float f0, float b[3], float a[3])
{
    float w0 = 2.0f * M_PI_F * f0 / CAB_SR;
    float c = cosf(w0);
    float alpha = sinf(w0) / (2.0f * 0.707f);
    b[0] = (1.0f + c) * 0.5f;
    b[1] = -(1.0f + c);
    b[2] = b[0];
    a[0] = 1.0f + alpha;
    a[1] = -2.0f * c;
    a[2] = 1.0f - alpha;
}

static void calc_lp_biquad(float f0, float b[3], float a[3])
{
    float w0 = 2.0f * M_PI_F * f0 / CAB_SR;
    float c = cosf(w0);
    float alpha = sinf(w0) / (2.0f * 0.707f);
    b[0] = (1.0f - c) * 0.5f;
    b[1] = 1.0f - c;
    b[2] = b[0];
    a[0] = 1.0f + alpha;
    a[1] = -2.0f * c;
    a[2] = 1.0f - alpha;
}

static inline float run_biquad_va(float x, const float b[3], const float a[3], float xh[3], float yh[3])
{
    xh[0] = x;
    float y = (b[0] * xh[0] + b[1] * xh[1] + b[2] * xh[2] - a[1] * yh[1] - a[2] * yh[2]) / a[0];
    if (fabsf(y) < 1.0e-20f) y = 0.0f;
    yh[0] = y;
    xh[2] = xh[1]; xh[1] = xh[0];
    yh[2] = yh[1]; yh[1] = yh[0];
    return y;
}

static void run_mic_iir(float buf[CAB_BLK], const float b[4][3], const float a[4][2])
{
    for (int i = 0; i < CAB_BLK; i++) {
        float x = buf[i];
        for (int st = 0; st < 4; st++) {
            s_mic_x[st][0] = x;
            float y = b[st][0] * s_mic_x[st][0] + b[st][1] * s_mic_x[st][1] + b[st][2] * s_mic_x[st][2]
                    - a[st][0] * s_mic_y[st][1] - a[st][1] * s_mic_y[st][2];
            if (fabsf(y) < 1.0e-20f) y = 0.0f;
            s_mic_y[st][0] = y;
            s_mic_x[st][2] = s_mic_x[st][1]; s_mic_x[st][1] = s_mic_x[st][0];
            s_mic_y[st][2] = s_mic_y[st][1]; s_mic_y[st][1] = s_mic_y[st][0];
            x = y;
        }
        buf[i] = x;
    }
}

void emu_cab_ir_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;
    memset(s_mic_x, 0, sizeof(s_mic_x));
    memset(s_mic_y, 0, sizeof(s_mic_y));
    memset(s_bass_x, 0, sizeof(s_bass_x)); memset(s_bass_y, 0, sizeof(s_bass_y));
    memset(s_mid_x,  0, sizeof(s_mid_x));  memset(s_mid_y,  0, sizeof(s_mid_y));
    memset(s_treb_x, 0, sizeof(s_treb_x)); memset(s_treb_y, 0, sizeof(s_treb_y));
    memset(s_lp_x,   0, sizeof(s_lp_x));   memset(s_lp_y,   0, sizeof(s_lp_y));
    memset(s_hp_x,   0, sizeof(s_hp_x));   memset(s_hp_y,   0, sizeof(s_hp_y));

    s_gain_cur  = knob ? ((float)knob[1] / 255.0f) : 0.5f;
    s_locut_cur = knob ? (float)knob[5] : 20.0f;
    s_hicut_cur = knob ? (float)knob[6] : 20001.0f;
    s_x_cur = s_y_cur = s_z_cur = -1.0f;

    calc_hp_biquad((s_locut_cur < 20.0f) ? 20.0f : s_locut_cur, s_hp_b, s_hp_a);
    calc_lp_biquad((s_hicut_cur > 20000.0f) ? 20000.0f : s_hicut_cur, s_lp_b, s_lp_a);
    cab_rebuild_partitions();
}

void emu_cab_ir_process(float *data, uint16_t frameSize, uint16_t *knob,
                        uint8_t *bypassType, uint8_t *moduleSwitch,
                        uint16_t *tapTempo, uint16_t *extParam)
{
    (void)bypassType; (void)tapTempo; (void)extParam;
    if (!data || !knob || frameSize != (CAB_BLK * 2)) return;
    if (moduleSwitch && !(*moduleSwitch)) return;

    float gain_tgt = (float)knob[1] / 255.0f;
    s_gain_cur += 0.08f * (gain_tgt - s_gain_cur);

    /* 1. Overlap-save 128-pt FFT of [prev 64 | cur 64] */
    float cur_fft[CAB_NFFT * 2];
    memset(cur_fft, 0, sizeof(cur_fft));
    for (int i = 0; i < CAB_BLK; i++) {
        float x = data[2 * i];
        cur_fft[2 * i]             = s_in_prev[i];
        cur_fft[2 * (i + CAB_BLK)] = x;
        s_in_prev[i] = x;
    }
    cab_cfft_128(cur_fft, 0);

    memcpy(s_fdl[s_fdl_head], cur_fft, sizeof(cur_fft));

    /* 2. Partitioned complex MAC */
    float acc[CAB_NFFT * 2];
    memset(acc, 0, sizeof(acc));
    for (int p = 0; p < CAB_PARTS; p++) {
        int slot = (s_fdl_head - p + CAB_PARTS) % CAB_PARTS;
        const float *X = s_fdl[slot];
        const float *H = s_ir_fft[p];
        for (int k = 0; k < CAB_NFFT; k++) {
            float xr = X[2*k], xi = X[2*k+1];
            float hr = H[2*k], hi = H[2*k+1];
            acc[2*k]   += xr * hr - xi * hi;
            acc[2*k+1] += xr * hi + xi * hr;
        }
    }
    s_fdl_head = (s_fdl_head + 1) % CAB_PARTS;

    cab_cfft_128(acc, 1);

    float out[CAB_BLK];
    for (int i = 0; i < CAB_BLK; i++) {
        out[i] = acc[2 * (CAB_BLK + i)];
    }

    /* 3. Microphone voicing IIR */
    switch (knob[0]) {
        case 1:  run_mic_iir(out, kMic_Dyn57_b,   kMic_Dyn57_a);   break;
        case 2:  run_mic_iir(out, kMic_Dyn58_b,   kMic_Dyn58_a);   break;
        case 3:  run_mic_iir(out, kMic_Dyn421_b,  kMic_Dyn421_a);  break;
        case 4:  run_mic_iir(out, kMic_DynRe16_b, kMic_DynRe16_a); break;
        case 5:  run_mic_iir(out, kMic_DynD112_b, kMic_DynD112_a); break;
        case 6:  run_mic_iir(out, kMic_DynE609_b, kMic_DynE609_a); break;
        case 7:  run_mic_iir(out, kMic_Cond67_b,  kMic_Cond67_a);  break;
        case 8:  run_mic_iir(out, kMic_Cond87A_b, kMic_Cond87A_a); break;
        case 9:  run_mic_iir(out, kMic_CondU87_b, kMic_CondU87_a); break;
        case 10: run_mic_iir(out, kMic_Rib121_b,  kMic_Rib121_a);  break;
        default: break;
    }

    /* 4. XYZ Bass/Mid/Treble filters when mic != Off */
    if (knob[0] != 0U) {
        float gx = 12.0f * (float)knob[2] / 255.0f;
        float gy = 12.0f * (float)knob[3] / 255.0f;
        float gz = -8.0f * (float)knob[4] / 255.0f;
        if (gx != s_x_cur) { calc_peak_biquad(gx, 80.0f,   s_bass_b, s_bass_a); s_x_cur = gx; }
        if (gy != s_y_cur) { calc_peak_biquad(gy, 2000.0f, s_treb_b, s_treb_a); s_y_cur = gy; }
        if (gz != s_z_cur) { calc_peak_biquad(gz, 500.0f,  s_mid_b,  s_mid_a);  s_z_cur = gz; }
        float z_atten = 1.0f - ((float)knob[4] / 2550.0f);
        for (int i = 0; i < CAB_BLK; i++) {
            float y = run_biquad_va(out[i], s_bass_b, s_bass_a, s_bass_x, s_bass_y);
            y = run_biquad_va(y, s_mid_b, s_mid_a, s_mid_x, s_mid_y);
            y = run_biquad_va(y, s_treb_b, s_treb_a, s_treb_x, s_treb_y);
            out[i] = y * z_atten;
        }
    }

    /* 5. Low Cut / Hi Cut + Output Gain (matching cabinet_ir.c 0.27f scaling) */
    float locut = (float)knob[5];
    float hicut = (float)knob[6];
    if (locut != s_locut_cur) {
        s_locut_cur = locut;
        if (locut >= 20.0f && locut <= 500.0f) calc_hp_biquad(locut, s_hp_b, s_hp_a);
    }
    if (hicut != s_hicut_cur) {
        s_hicut_cur = hicut;
        if (hicut >= 2000.0f && hicut <= 20000.0f) calc_lp_biquad(hicut, s_lp_b, s_lp_a);
    }

    for (int i = 0; i < CAB_BLK; i++) {
        float y = out[i] * s_gain_cur * 0.54f;
        if (y > 2.75f) y = 2.75f;
        if (y < -2.75f) y = -2.75f;
        if (hicut <= 20000.0f && hicut >= 2000.0f) {
            y = run_biquad_va(y, s_lp_b, s_lp_a, s_lp_x, s_lp_y);
        }
        if (locut >= 20.0f && locut <= 500.0f) {
            y = run_biquad_va(y, s_hp_b, s_hp_a, s_hp_x, s_hp_y);
        }
        data[2 * i]     = y;
        data[2 * i + 1] = y;
    }
}
