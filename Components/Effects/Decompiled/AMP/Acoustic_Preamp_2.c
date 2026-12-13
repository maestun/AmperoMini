/*
 * Decompiled Ampero Mini DSP Effect: Acoustic Preamp 2 (internal: AcousticPreamp2)
 * Primary slot: AMP[53] (15012 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Acoustic_Preamp_2_init @ 0x000315E9, Acoustic_Preamp_2_process @ 0x0003181D
 *
 * Knobs (6):
 *   knob[0] = Volume  (0..255 -> knob[0] * d255, slewed +-0.0001/sample)
 *   knob[1] = Tone    (0..255 -> pow2[knob[1]], slewed +-0.0001/sample; wet/dry contour blend)
 *   knob[2] = Balance (0..255 -> knob[2] * d255, slewed +-0.0001/sample when active; body tilt)
 *   knob[3] = EQ Freq (0..255 -> s_eq_freq_taper[knob[3]], slewed +-0.0001/sample; 844..13016 Hz)
 *   knob[4] = EQ Q    (0..255 -> s_eq_q_taper[knob[4]], slewed +-0.0001/sample; Q = 2.6..0.6)
 *   knob[5] = EQ Gain (0..255 -> knob[5] * d255, slewed +-0.0001/sample; -15..+15 dB)
 *
 * Architecture (Acoustic guitar preamp — upper-mid/treble parametric EQ variant):
 *   Mono-in (L) -> Parallel contour path:
 *     - Wet contour branch: Filter 1 (17 Hz wide low tilt peaking EQ, -5..+20 dB)
 *       -> Filter 2 (12..10 kHz wide treble tilt peaking EQ, 0..+12 dB)
 *     - Blended with dry input via Tone: y_mix = y2 * Tone + x_in * (1 - Tone)
 *   -> Filter 3: Upper-mid/treble parametric peaking EQ (844..13016 Hz, Q = 2.6..0.6, +-15 dB)
 *   -> Filter 4: Fixed 550 Hz +1.75 dB RBJ high-shelf presence filter
 *   -> * 2.0f * Volume -> dual-mono out (L & R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Embedded Plugin Lookup Tables (RODATA @ PLUGIN+0x2FB0 & PLUGIN+0x33C4)
 * ============================================================================ */

/* Custom 256-entry quartic EQ Freq taper (~(i/255)^4, embedded at 0x00032FB0) */
static const float s_eq_freq_taper[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 9.99999975e-06f,
    9.99999975e-06f, 9.99999975e-06f, 1.99999995e-05f, 2.99999992e-05f, 2.99999992e-05f, 3.9999999e-05f, 4.99999987e-05f, 5.99999985e-05f,
    7.00000019e-05f, 9.00000014e-05f, 9.99999975e-05f, 0.000119999997f, 0.000140000004f, 0.000159999996f, 0.000190000006f, 0.000209999998f,
    0.000239999994f, 0.000280000007f, 0.000310000003f, 0.000349999988f, 0.000390000001f, 0.000440000003f, 0.000490000006f, 0.000539999979f,
    0.000600000028f, 0.00066000002f, 0.000730000029f, 0.00079999998f, 0.000880000007f, 0.000959999976f, 0.00104999996f, 0.00115000003f,
    0.00124999997f, 0.00135999999f, 0.00147000002f, 0.00159999996f, 0.00171999994f, 0.00185999996f, 0.00200999994f, 0.00215999992f,
    0.00231999997f, 0.0024900001f, 0.00267000007f, 0.00285999989f, 0.00306000002f, 0.00326999999f, 0.00349000003f, 0.00371999992f,
    0.00395999989f, 0.00422f, 0.00448000012f, 0.00475999992f, 0.0050499998f, 0.00535999984f, 0.00566999987f, 0.00600000005f,
    0.00634999992f, 0.00670999987f, 0.00708999997f, 0.00748000015f, 0.00789000001f, 0.00831000041f, 0.00875000004f, 0.00920999981f,
    0.00968000013f, 0.0101800002f, 0.0106899999f, 0.0112199998f, 0.0117699997f, 0.0123399999f, 0.0129300002f, 0.0135399997f,
    0.0141799999f, 0.0148299998f, 0.0155100003f, 0.0162099991f, 0.0169399995f, 0.0176899992f, 0.0184599999f, 0.0192600004f,
    0.0200800002f, 0.0209299996f, 0.0218100008f, 0.0227099992f, 0.0236499999f, 0.0246099997f, 0.0255999994f, 0.0266100001f,
    0.0276599992f, 0.02874f, 0.0298500005f, 0.0309999995f, 0.0321700014f, 0.0333800018f, 0.0346199982f, 0.0359000005f,
    0.0372099988f, 0.0385599993f, 0.0399399996f, 0.0413599983f, 0.0428199992f, 0.0443099998f, 0.0458500013f, 0.0474199988f,
    0.0490400009f, 0.050689999f, 0.0523900017f, 0.0541299991f, 0.0559099987f, 0.0577399991f, 0.0596100017f, 0.0615199991f,
    0.0634799972f, 0.0654899999f, 0.0675399974f, 0.0696500018f, 0.071800001f, 0.074000001f, 0.0762500018f, 0.0785500035f,
    0.0808999985f, 0.0833100006f, 0.0857700035f, 0.0882799998f, 0.0908500031f, 0.0934699997f, 0.0961500034f, 0.0988899991f,
    0.101690002f, 0.104539998f, 0.10746f, 0.110430002f, 0.113470003f, 0.116559997f, 0.119730003f, 0.122950003f,
    0.12624f, 0.129600003f, 0.133019999f, 0.13651f, 0.140059993f, 0.143690005f, 0.147379994f, 0.151150003f,
    0.154990003f, 0.158899993f, 0.162890002f, 0.166950002f, 0.171079993f, 0.175290003f, 0.179580003f, 0.183950007f,
    0.188390002f, 0.192919999f, 0.197530001f, 0.202209994f, 0.206990004f, 0.211840004f, 0.216780007f, 0.221809998f,
    0.226919994f, 0.232130006f, 0.237419993f, 0.242799997f, 0.248270005f, 0.253829986f, 0.259490013f, 0.265240014f,
    0.271079987f, 0.277020007f, 0.283060014f, 0.289200008f, 0.295439988f, 0.301770002f, 0.308209985f, 0.314749986f,
    0.321390003f, 0.328139991f, 0.335000008f, 0.341960013f, 0.349029988f, 0.35620001f, 0.363489985f, 0.370889992f,
    0.378399998f, 0.386029989f, 0.393770009f, 0.401620001f, 0.40959999f, 0.417690009f, 0.425900012f, 0.43423f,
    0.442680001f, 0.451249987f, 0.45995f, 0.468780011f, 0.477730006f, 0.486799985f, 0.496010005f, 0.505349994f,
    0.514810026f, 0.524410009f, 0.534150004f, 0.544019997f, 0.554019988f, 0.564159989f, 0.574440002f, 0.584860027f,
    0.595430017f, 0.606130004f, 0.616980016f, 0.62796998f, 0.639110029f, 0.650399983f, 0.661830008f, 0.673420012f,
    0.685150027f, 0.697040021f, 0.709089994f, 0.721289992f, 0.733640015f, 0.746159971f, 0.758830011f, 0.77165997f,
    0.784659982f, 0.797819972f, 0.811140001f, 0.824630022f, 0.838289976f, 0.852119982f, 0.866119981f, 0.880289972f,
    0.894630015f, 0.909150004f, 0.923839986f, 0.938709974f, 0.953760028f, 0.968990028f, 0.984399974f, 1.0f
};

/* Custom 256-entry fifth-root EQ Q taper (~(i/255)^0.2 with end deadbands, embedded at 0x000333C4) */
static const float s_eq_q_taper[256] = {
    0.0f, 0.0f, 0.0f, 0.331099987f, 0.380400002f, 0.412499994f, 0.437000006f, 0.456900001f,
    0.47389999f, 0.488700002f, 0.501900017f, 0.513899982f, 0.524800003f, 0.53490001f, 0.54430002f, 0.55309999f,
    0.561399996f, 0.569199979f, 0.576600015f, 0.583599985f, 0.590300024f, 0.596700013f, 0.602900028f, 0.608799994f,
    0.614499986f, 0.620000005f, 0.62529999f, 0.630400002f, 0.635399997f, 0.640200019f, 0.644900024f, 0.649399996f,
    0.653800011f, 0.658100009f, 0.662299991f, 0.666400015f, 0.670400023f, 0.674300015f, 0.67809999f, 0.681800008f,
    0.685500026f, 0.68900001f, 0.692499995f, 0.69599998f, 0.699299991f, 0.702600002f, 0.705900013f, 0.709100008f,
    0.712199986f, 0.715200007f, 0.718299985f, 0.721199989f, 0.72420001f, 0.726999998f, 0.729900002f, 0.732599974f,
    0.735400021f, 0.738099992f, 0.740800023f, 0.743399978f, 0.745999992f, 0.74849999f, 0.751100004f, 0.753499985f,
    0.755999982f, 0.758400023f, 0.760800004f, 0.763199985f, 0.765500009f, 0.767799973f, 0.770099998f, 0.772300005f,
    0.774600029f, 0.776799977f, 0.778900027f, 0.781099975f, 0.783200026f, 0.785300016f, 0.787400007f, 0.789499998f,
    0.791499972f, 0.793500006f, 0.79549998f, 0.797500014f, 0.799499989f, 0.801400006f, 0.803300023f, 0.805199981f,
    0.807099998f, 0.809000015f, 0.810800016f, 0.812699974f, 0.814499974f, 0.816299975f, 0.818099976f, 0.819899976f,
    0.82160002f, 0.823400021f, 0.825100005f, 0.826799989f, 0.828499973f, 0.830200016f, 0.831799984f, 0.833500028f,
    0.835099995f, 0.836799979f, 0.838400006f, 0.839999974f, 0.841600001f, 0.843200028f, 0.844699979f, 0.846300006f,
    0.847899973f, 0.849399984f, 0.850899994f, 0.852400005f, 0.853900015f, 0.855400026f, 0.856899977f, 0.858399987f,
    0.859799981f, 0.861299992f, 0.862699986f, 0.864199996f, 0.86559999f, 0.866999984f, 0.868399978f, 0.869799972f,
    0.871200025f, 0.872600019f, 0.873899996f, 0.87529999f, 0.876699984f, 0.878000021f, 0.879299998f, 0.880699992f,
    0.882000029f, 0.883300006f, 0.884599984f, 0.885900021f, 0.887199998f, 0.888499975f, 0.889800012f, 0.890999973f,
    0.89230001f, 0.89349997f, 0.894800007f, 0.896000028f, 0.897300005f, 0.898500025f, 0.899699986f, 0.900900006f,
    0.902100027f, 0.903299987f, 0.904500008f, 0.905700028f, 0.906899989f, 0.908100009f, 0.909200013f, 0.910399973f,
    0.911499977f, 0.912699997f, 0.913800001f, 0.915000021f, 0.916100025f, 0.917200029f, 0.91839999f, 0.919499993f,
    0.920599997f, 0.921700001f, 0.922800004f, 0.923900008f, 0.925000012f, 0.926100016f, 0.927100003f, 0.928200006f,
    0.92930001f, 0.930400014f, 0.931400001f, 0.932500005f, 0.933499992f, 0.934599996f, 0.935599983f, 0.936699986f,
    0.937699974f, 0.93870002f, 0.939700007f, 0.940800011f, 0.941799998f, 0.942799985f, 0.943799973f, 0.944800019f,
    0.945800006f, 0.946799994f, 0.947799981f, 0.948800027f, 0.949699998f, 0.950699985f, 0.951699972f, 0.952700019f,
    0.953599989f, 0.954599977f, 0.955500007f, 0.956499994f, 0.957400024f, 0.958400011f, 0.959299982f, 0.960300028f,
    0.961199999f, 0.962100029f, 0.963100016f, 0.963999987f, 0.964900017f, 0.965799987f, 0.966700017f, 0.967700005f,
    0.968599975f, 0.969500005f, 0.970399976f, 0.971300006f, 0.972199976f, 0.97299999f, 0.97390002f, 0.974799991f,
    0.975700021f, 0.976599991f, 0.977500021f, 0.978299975f, 0.979200006f, 0.980099976f, 0.98089999f, 0.98180002f,
    0.982599974f, 0.983500004f, 0.984300017f, 0.985199988f, 0.986000001f, 0.986899972f, 0.987699986f, 0.988499999f,
    0.989400029f, 0.990199983f, 0.990999997f, 0.991900027f, 0.992699981f, 0.993499994f, 0.994300008f, 0.995100021f,
    0.995899975f, 0.996699989f, 0.997600019f, 0.998399973f, 0.999199986f, 1.0f, 1.0f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 252 bytes)
 * ============================================================================ */

typedef struct {
    float b[3];
    float a[3];
    float x[3];
    float y[3];
} acoustic2_biquad_t;

static float s_vol_target;       /* AMP_RAM+0x00: knob[0] * d255 */
static float s_vol_cur;          /* AMP_RAM+0x04: slewed Volume */
static float s_bal_target;       /* AMP_RAM+0x08: knob[2] * d255 */
static float s_bal_cur;          /* AMP_RAM+0x0C: slewed Balance (when active) */
static float s_tone_target;      /* AMP_RAM+0x10: pow2[knob[1]] */
static float s_tone_cur;         /* AMP_RAM+0x14: slewed Tone (wet/dry blend) */
static float s_eq_gain_target;   /* AMP_RAM+0x18: knob[5] * d255 */
static float s_eq_gain_cur;      /* AMP_RAM+0x1C: slewed EQ Gain */
static float s_eq_q_target;      /* AMP_RAM+0x20: s_eq_q_taper[knob[4]] */
static float s_eq_q_cur;         /* AMP_RAM+0x24: slewed EQ Q */
static float s_eq_freq_target;   /* AMP_RAM+0x28: s_eq_freq_taper[knob[3]] */
static float s_eq_freq_cur;      /* AMP_RAM+0x2C: slewed EQ Freq */

static float s_mode_flag;        /* AMP_RAM+0x30: 1.0f (Acoustic Preamp 2 mode marker) */
static float s_init_one;         /* AMP_RAM+0x34: 1.0f */
static float s_shelf_param;      /* AMP_RAM+0x38: 0.5f -> +1.75 dB fixed 550 Hz high shelf */

static acoustic2_biquad_t s_flt1; /* AMP_RAM+0x3C..+0x6B: 17 Hz wide low-end tilt peaking EQ */
static acoustic2_biquad_t s_flt2; /* AMP_RAM+0x6C..+0x9B: 12..10 kHz wide treble tilt peaking EQ */
static acoustic2_biquad_t s_flt3; /* AMP_RAM+0x9C..+0xCB: Upper-mid/treble parametric EQ (844..13016 Hz) */
static acoustic2_biquad_t s_flt4; /* AMP_RAM+0xCC..+0xFB: Fixed 550 Hz +1.75 dB high-shelf EQ */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float ac_pre2_slew(float cur, float target, float step)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += step;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= step;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

/* sub_00031ECC: Update Filter 1 (17 Hz wide low-end tilt peaking EQ driven by Balance) */
static void ac_pre2_update_flt1(float bal)
{
    float b4      = bal * bal * bal * bal;
    float gain_db = -5.0f + (1.0f - b4) * 25.0f;
    float A       = powf(10.0f, gain_db / 40.0f);
    const float w0 = 0.00242209f; /* 2*pi * 17 Hz / 44100 Hz */
    float alpha   = sinf(w0) / 0.626f;
    float cw      = cosf(w0);
    float m2cw    = -2.0f * cw;

    s_flt1.b[0] = 1.0f + alpha * A;
    s_flt1.b[1] = m2cw;
    s_flt1.b[2] = 1.0f - alpha * A;
    s_flt1.a[0] = 1.0f + alpha / A;
    s_flt1.a[1] = m2cw;
    s_flt1.a[2] = 1.0f - alpha / A;
}

/* sub_00032074: Update Filter 2 (12..10 kHz wide treble tilt peaking EQ driven by Balance) */
static void ac_pre2_update_flt2(float bal)
{
    float gain_db = bal * 22.0f;
    if (gain_db > 12.0f) {
        gain_db = 12.0f;
    }
    float fc    = 12000.0f - bal * 2000.0f;
    float A     = powf(10.0f, gain_db / 40.0f);
    float w0    = (fc / 44100.0f) * 6.283185f;
    float alpha = sinf(w0) / 0.68f;
    float cw    = cosf(w0);
    float m2cw  = -2.0f * cw;

    s_flt2.b[0] = 1.0f + alpha * A;
    s_flt2.b[1] = m2cw;
    s_flt2.b[2] = 1.0f - alpha * A;
    s_flt2.a[0] = 1.0f + alpha / A;
    s_flt2.a[1] = m2cw;
    s_flt2.a[2] = 1.0f - alpha / A;
}

/* sub_00031F84: Update Filter 3 (Upper-mid/treble parametric EQ: 844..13016 Hz, Q = 2.6..0.6, +-15 dB) */
static void ac_pre2_update_flt3(float eq_freq, float eq_q, float eq_gain)
{
    float gain_db = -15.0f + eq_gain * 30.0f;
    float fc      = 844.0f + eq_freq * 12172.0f;
    float Q       = 0.6f + (1.0f - eq_q) * 2.0f;
    float A       = powf(10.0f, gain_db / 40.0f);
    float w0      = (fc / 44100.0f) * 6.283185f;
    float alpha   = sinf(w0) / (2.0f * Q);
    float m2cw    = -2.0f * cosf(w0);

    s_flt3.b[0] = 1.0f + alpha * A;
    s_flt3.b[1] = m2cw;
    s_flt3.b[2] = 1.0f - alpha * A;
    s_flt3.a[0] = 1.0f + alpha / A;
    s_flt3.a[1] = m2cw;
    s_flt3.a[2] = 1.0f - alpha / A;
}

/* Fixed Filter 4 (550 Hz +1.75 dB RBJ high-shelf EQ) */
static void ac_pre2_init_flt4(float shelf_param)
{
    float gain_db = shelf_param * 3.5f;
    float sw      = sinf(0.07836173f); /* w0 = 2*pi * 550 Hz / 44100 Hz */
    float A       = powf(10.0f, gain_db / 40.0f);
    float beta    = 2.0f * (sqrtf(A) * sw);
    double cw_d   = cos(0.0783617273);
    float cw      = (float)cw_d;
    float ap1     = A + 1.0f;
    float am1     = A - 1.0f;

    s_flt4.b[0] = A * ((ap1 + am1 * cw) + beta);
    s_flt4.b[1] = (-2.0f * A) * (am1 + ap1 * cw);
    s_flt4.b[2] = A * ((ap1 + am1 * cw) - beta);
    s_flt4.a[0] = (ap1 - am1 * cw) + beta;
    s_flt4.a[1] = 2.0f * (am1 - ap1 * cw);
    s_flt4.a[2] = (float)((double)ap1 - (double)am1 * cw_d - (double)beta);
}

static float ac_pre2_biquad_df1_unnorm(acoustic2_biquad_t *f, float in)
{
    f->x[0] = in;
    float num = f->b[0] * f->x[0]
              + f->b[1] * f->x[1]
              + f->b[2] * f->x[2];
    float den = f->a[1] * f->y[1]
              + f->a[2] * f->y[2];
    float out = (num - den) / f->a[0];
    f->y[0] = out;

    f->x[2] = f->x[1];
    f->x[1] = f->x[0];
    f->y[2] = f->y[1];
    f->y[1] = out;

    return out;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Acoustic_Preamp_2_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur     = (float)knob[0] * d255;
    s_tone_cur    = pow2[knob[1]];
    s_bal_cur     = (float)knob[2] * d255;
    s_eq_freq_cur = s_eq_freq_taper[knob[3]];
    s_eq_q_cur    = s_eq_q_taper[knob[4]];
    s_eq_gain_cur = (float)knob[5] * d255;

    s_mode_flag   = 1.0f;
    s_init_one    = 1.0f;
    s_shelf_param = 0.5f;

    memset(s_flt1.x, 0, sizeof(s_flt1.x));
    memset(s_flt1.y, 0, sizeof(s_flt1.y));
    memset(s_flt2.x, 0, sizeof(s_flt2.x));
    memset(s_flt2.y, 0, sizeof(s_flt2.y));
    memset(s_flt3.x, 0, sizeof(s_flt3.x));
    memset(s_flt3.y, 0, sizeof(s_flt3.y));
    memset(s_flt4.x, 0, sizeof(s_flt4.x));
    memset(s_flt4.y, 0, sizeof(s_flt4.y));

    ac_pre2_update_flt1(s_bal_cur);
    ac_pre2_update_flt2(s_bal_cur);
    ac_pre2_update_flt3(s_eq_freq_cur, s_eq_q_cur, s_eq_gain_cur);
    ac_pre2_init_flt4(s_shelf_param);
}

void Acoustic_Preamp_2_process(float *data,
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

    s_vol_target     = (float)knob[0] * d255;
    s_tone_target    = pow2[knob[1]];
    s_bal_target     = (float)knob[2] * d255;
    s_eq_freq_target = s_eq_freq_taper[knob[3]];
    s_eq_q_target    = s_eq_q_taper[knob[4]];
    s_eq_gain_target = (float)knob[5] * d255;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_vol_cur     = ac_pre2_slew(s_vol_cur,     s_vol_target,     0.0001f);
        s_tone_cur    = ac_pre2_slew(s_tone_cur,    s_tone_target,    0.0001f);
        s_eq_gain_cur = ac_pre2_slew(s_eq_gain_cur, s_eq_gain_target, 0.0001f);
        s_eq_q_cur    = ac_pre2_slew(s_eq_q_cur,    s_eq_q_target,    0.0001f);
        s_eq_freq_cur = ac_pre2_slew(s_eq_freq_cur, s_eq_freq_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        /* Balance slews and updates Contour Filters 1 & 2 when active */
        if (s_bal_cur != s_bal_target) {
            s_bal_cur = ac_pre2_slew(s_bal_cur, s_bal_target, 0.0001f);
            ac_pre2_update_flt1(s_bal_cur);
            ac_pre2_update_flt2(s_bal_cur);
        }

        /* Parametric EQ Filter 3 updates while any EQ knob is slewing */
        if ((s_eq_gain_cur != s_eq_gain_target) ||
            (s_eq_q_cur != s_eq_q_target) ||
            (s_eq_freq_cur != s_eq_freq_target)) {
            ac_pre2_update_flt3(s_eq_freq_cur, s_eq_q_cur, s_eq_gain_cur);
        }

        float x_in = data[i];

        /* 1. Balance-controlled dual-band contour path (Filter 1 -> Filter 2) */
        float y1 = ac_pre2_biquad_df1_unnorm(&s_flt1, x_in);
        float y2 = ac_pre2_biquad_df1_unnorm(&s_flt2, y1);

        /* 2. Wet/dry blend controlled by Tone */
        float y_mix = y2 * s_tone_cur + x_in * (1.0f - s_tone_cur);

        /* 3. Upper-mid/treble parametric peaking EQ (Filter 3) */
        float y3 = ac_pre2_biquad_df1_unnorm(&s_flt3, y_mix);

        /* 4. Fixed 550 Hz +1.75 dB high-shelf presence filter (Filter 4) */
        float y4 = ac_pre2_biquad_df1_unnorm(&s_flt4, y3);

        /* 5. Output Volume scaling & dual-mono output */
        float out = (y4 * 2.0f) * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
