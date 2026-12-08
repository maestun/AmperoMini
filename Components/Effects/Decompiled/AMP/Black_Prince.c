/*
 * Decompiled Ampero Mini DSP Effect: Black Prince (internal: BlackPrince)
 * Primary slot: AMP[9] (8424 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM base: 0x81FC0000 (unused)
 * Entry points: Black_Prince_init @ 0x000304D9, Black_Prince_process @ 0x00030B15
 *
 * Knobs (4):
 *   knob[0] = Volume (0..255 -> pow3[knob[0]], slewed 0.0005/sample)
 *   knob[1] = Output (0..255 -> (float)knob[1] * d255, slewed 0.0005/sample)
 *   knob[2] = Bass   (0..255 -> pow3[knob[2]], slewed 0.004/block)
 *   knob[3] = Treble (0..255 -> kTreblePow4Table[knob[3]], slewed 0.004/block)
 *
 * Architecture (Fender Blackface Princeton-style amp model):
 *   Mono-in (L) -> 3 cascaded fixed pre-gain biquads (+48 dB)
 *   -> 3rd-order Bass/Treble Fender tone-stack IIR
 *   -> * Volume * 0.4 * 0.2
 *   -> 4x linear-interpolated oversampled symmetric exponential clipper
 *      (+-10.0 * (1 - exp(-2*|u|))) + 40-tap anti-aliasing FIR (4x15k)
 *   -> 13 cascaded fixed post-clipper voicing biquads
 *   -> * Output * 20.0 * 0.66 * 0.8 -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Embedded Lookup Table (ITCM 0x00031B3C / PLUGIN+0x1B3C)
 * Full-range (i / 255)^4 taper without global.c pow4 endpoint deadzones.
 * ============================================================================ */

static const float kTreblePow4Table[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 9.999999747378752e-06f,
    9.999999747378752e-06f, 9.999999747378752e-06f, 1.9999999494757503e-05f, 2.9999999242136255e-05f, 2.9999999242136255e-05f, 3.9999998989515007e-05f, 4.999999873689376e-05f, 5.999999848427251e-05f,
    7.000000186963007e-05f, 9.000000136438757e-05f, 9.999999747378752e-05f, 0.00011999999696854502f, 0.00014000000373926014f, 0.00015999999595806003f, 0.0001900000061141327f, 0.0002099999983329326f,
    0.00023999999393709004f, 0.0002800000074785203f, 0.0003100000030826777f, 0.0003499999875202775f, 0.00039000000106170774f, 0.0004400000034365803f, 0.0004900000058114529f, 0.000539999979082495f,
    0.0006000000284984708f, 0.0006600000197067857f, 0.0007300000288523734f, 0.0007999999797903001f, 0.0008800000068731606f, 0.0009599999757483602f, 0.0010499999625608325f, 0.0011500000255182385f,
    0.0012499999720603228f, 0.0013599999947473407f, 0.0014700000174343586f, 0.0015999999595806003f, 0.00171999994199723f, 0.0018599999602884054f, 0.0020099999383091927f, 0.00215999991632998f,
    0.002319999970495701f, 0.0024900001008063555f, 0.0026700000744313f, 0.002859999891370535f, 0.003060000017285347f, 0.003269999986514449f, 0.003490000031888485f, 0.003719999920576811f,
    0.00395999988541007f, 0.004220000002533197f, 0.004480000119656324f, 0.0047599999234080315f, 0.005049999803304672f, 0.00535999983549118f, 0.005669999867677689f, 0.006000000052154064f,
    0.00634999992325902f, 0.006709999870508909f, 0.007089999970048666f, 0.0074800001457333565f, 0.007890000008046627f, 0.008310000412166119f, 0.008750000037252903f, 0.009209999814629555f,
    0.009680000133812428f, 0.010180000215768814f, 0.010689999908208847f, 0.011219999752938747f, 0.011769999749958515f, 0.01233999989926815f, 0.012930000200867653f, 0.013539999723434448f,
    0.014179999940097332f, 0.014829999767243862f, 0.01551000028848648f, 0.016209999099373817f, 0.016939999535679817f, 0.01768999919295311f, 0.018459999933838844f, 0.019260000437498093f,
    0.020080000162124634f, 0.02092999964952469f, 0.021810000762343407f, 0.022709999233484268f, 0.023649999871850014f, 0.024609999731183052f, 0.025599999353289604f, 0.0266100000590086f,
    0.027659999206662178f, 0.02873999997973442f, 0.029850000515580177f, 0.03099999949336052f, 0.03217000141739845f, 0.03338000178337097f, 0.034619998186826706f, 0.03590000048279762f,
    0.037209998816251755f, 0.03855999931693077f, 0.0399399995803833f, 0.041359998285770416f, 0.042819999158382416f, 0.04430999979376793f, 0.0458500012755394f, 0.04741999879479408f,
    0.04904000088572502f, 0.050689999014139175f, 0.052390001714229584f, 0.05412999913096428f, 0.05590999871492386f, 0.057739999145269394f, 0.05961000174283981f, 0.06151999905705452f,
    0.06347999721765518f, 0.0654899999499321f, 0.0675399973988533f, 0.06965000182390213f, 0.07180000096559525f, 0.07400000095367432f, 0.07625000178813934f, 0.07855000346899033f,
    0.08089999854564667f, 0.08331000059843063f, 0.08577000349760056f, 0.08827999979257584f, 0.09085000306367874f, 0.093469999730587f, 0.0961500033736229f, 0.09888999909162521f,
    0.10169000178575516f, 0.10453999787569046f, 0.10745999962091446f, 0.11043000221252441f, 0.11347000300884247f, 0.11655999720096588f, 0.11973000317811966f, 0.1229500025510788f,
    0.12624000012874603f, 0.12960000336170197f, 0.13301999866962433f, 0.1365099996328354f, 0.14005999267101288f, 0.14369000494480133f, 0.14737999439239502f, 0.15115000307559967f,
    0.15499000251293182f, 0.15889999270439148f, 0.1628900021314621f, 0.16695000231266022f, 0.17107999324798584f, 0.17529000341892242f, 0.17958000302314758f, 0.1839500069618225f,
    0.18839000165462494f, 0.1929199993610382f, 0.19753000140190125f, 0.20220999419689178f, 0.20699000358581543f, 0.21184000372886658f, 0.21678000688552856f, 0.2218099981546402f,
    0.2269199937582016f, 0.2321300059556961f, 0.237419992685318f, 0.24279999732971191f, 0.24827000498771667f, 0.2538299858570099f, 0.2594900131225586f, 0.26524001359939575f,
    0.27107998728752136f, 0.27702000737190247f, 0.2830600142478943f, 0.2892000079154968f, 0.2954399883747101f, 0.30177000164985657f, 0.30820998549461365f, 0.31474998593330383f,
    0.3213900029659271f, 0.328139990568161f, 0.33500000834465027f, 0.34196001291275024f, 0.3490299880504608f, 0.3562000095844269f, 0.3634899854660034f, 0.3708899915218353f,
    0.3783999979496002f, 0.386029988527298f, 0.3937700092792511f, 0.4016200006008148f, 0.40959998965263367f, 0.4176900088787079f, 0.42590001225471497f, 0.4342299997806549f,
    0.4426800012588501f, 0.45124998688697815f, 0.4599500000476837f, 0.4687800109386444f, 0.47773000597953796f, 0.4867999851703644f, 0.4960100054740906f, 0.5053499937057495f,
    0.5148100256919861f, 0.5244100093841553f, 0.5341500043869019f, 0.5440199971199036f, 0.5540199875831604f, 0.5641599893569946f, 0.5744400024414062f, 0.5848600268363953f,
    0.5954300165176392f, 0.6061300039291382f, 0.6169800162315369f, 0.6279699802398682f, 0.6391100287437439f, 0.6503999829292297f, 0.6618300080299377f, 0.6734200119972229f,
    0.6851500272750854f, 0.6970400214195251f, 0.709089994430542f, 0.7212899923324585f, 0.7336400151252747f, 0.7461599707603455f, 0.7588300108909607f, 0.7716599702835083f,
    0.7846599817276001f, 0.797819972038269f, 0.8111400008201599f, 0.8246300220489502f, 0.8382899761199951f, 0.8521199822425842f, 0.8661199808120728f, 0.8802899718284607f,
    0.8946300148963928f, 0.9091500043869019f, 0.9238399863243103f, 0.9387099742889404f, 0.953760027885437f, 0.9689900279045105f, 0.9843999743461609f, 1.0f
};

/* ============================================================================
 * Fixed Filter Coefficient Tables (Normalized, a0 = 1.0)
 * ============================================================================ */

static const float kPreBiquadCoeffs[3][5] = {
    /* { b0, b1, b2, a1, a2 } */
    { 4.39141321182251f, -8.211969375610352f, 3.820676565170288f, -1.8696695566177368f, 0.8697022795677185f },
    { 6.3976850509643555f, 8.211969375610352f, 2.26865553855896f, 1.2321051359176636f, 0.31064438819885254f },
    { 8.211969375610352f, 0.365119993686676f, 0.028909100219607353f, 6.999999868639861e-07f, 1.5499999790336005e-05f }
};

static const float kPostBiquadCoeffs[13][5] = {
    /* { b0, b1, b2, a1, a2 } */
    { 0.7080820202827454f, -1.3102046251296997f, 0.6024779081344604f, -1.4930007457733154f, 0.4957982897758484f },
    { 0.6559095978736877f, -1.3102046251296997f, 0.654381513595581f, -1.8642243146896362f, 0.8679915070533752f },
    { 0.8161348104476929f, -1.3102046251296997f, 0.49985939264297485f, -1.995648980140686f, 0.9957038760185242f },
    { 0.6563510894775391f, -1.3102046251296997f, 0.6538801193237305f, -1.2362768650054932f, 0.4788984954357147f },
    { 0.7650231719017029f, -1.3102046251296997f, 0.5801448822021484f, -1.1578433513641357f, 0.3087385892868042f },
    { 1.3102046251296997f, -1.1232026815414429f, 0.2857145071029663f, -1.997399926185608f, 0.9975335001945496f },
    { 1.0939791202545166f, -1.3102046251296997f, 0.23189620673656464f, -0.16288989782333374f, 0.009208600036799908f },
    { 0.9376494884490967f, -1.3102046251296997f, 0.48623448610305786f, -1.7304004430770874f, 0.7883509993553162f },
    { 1.3102046251296997f, -0.4143444895744324f, 0.02820039913058281f, -1.0935108661651611f, 0.10020110011100769f },
    { 1.3102046251296997f, -0.1997918039560318f, 0.009451099671423435f, -0.7152329087257385f, 0.45256519317626953f },
    { 1.3102046251296997f, -0.8804082870483398f, 0.5944874286651611f, -0.045025698840618134f, 0.07031089812517166f },
    { 0.5662547945976257f, 0.18722650408744812f, 0.055982399731874466f, 0.5453113913536072f, 0.0412386991083622f },
    { 1.3102046251296997f, 1.2427256107330322f, 0.254192590713501f, 1.0818935632705688f, 0.35685908794403076f }
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 968 bytes)
 * SDRAM (AMP_SDRAM = 0x81FC0000): unused
 * ============================================================================ */

typedef struct {
    float b[3];
    float x[3];
    float y[3];
} BlackPrinceBiquad;

/* Smoothed parameters & oversampler history (AMP_RAM+0x00..+0x28) */
static float s_vol_target;      /* +0x00 */
static float s_vol_cur;         /* +0x04 */
static float s_bass_target;     /* +0x08 */
static float s_bass_cur;        /* +0x0C */
static float s_treble_target;   /* +0x10 */
static float s_treble_cur;      /* +0x14 */
static float s_out_target;      /* +0x18 */
static float s_out_cur;         /* +0x1C */
static float s_init_one;        /* +0x20: initialized to 1.0f, unused */
static float s_os_x_prev;       /* +0x24 */
static float s_os_x_cur;        /* +0x28 */

/* Biquad feedback coefficients a1, a2 (AMP_RAM+0x2C..+0xA8) */
static float s_pre_a[3][2];     /* +0x2C..+0x40 */
static float s_post_a[13][2];   /* +0x44..+0xA8 */

/* Pre-clipper biquads 1..3 (AMP_RAM+0xAC..+0x114) */
static BlackPrinceBiquad s_pre_bq[3];

/* Stage 4: 3rd-order Bass/Treble tone-stack IIR (AMP_RAM+0x118..+0x150) */
static float s_ts_b[4];         /* +0x118..+0x124 */
static float s_ts_a[3];         /* +0x128..+0x130 (a1..a3 normalized by 1/a0) */
static float s_ts_x[4];         /* +0x134..+0x140 */
static float s_ts_y[4];         /* +0x144..+0x150 */

/* Post-clipper biquads 1..13 (AMP_RAM+0x154..+0x324) */
static BlackPrinceBiquad s_post_bq[13];

/* 40-tap 15 kHz anti-aliasing FIR delay line (AMP_RAM+0x328..+0x3C7, 160 bytes) */
static float s_aa_buf[40];

/* ============================================================================
 * Internal DSP Helpers
 * ============================================================================ */

/** Linearly slew parameter `cur` toward `target` by `step`. */
static float ramp_param(float cur, float target, float step)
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

/** Evaluate Direct Form I normalized biquad (a0 = 1.0) and shift state. */
static float process_biquad(BlackPrinceBiquad *bq, const float a[2], float x_in)
{
    bq->x[0] = x_in;
    float y_out = bq->b[0] * x_in
                + bq->b[1] * bq->x[1]
                + bq->b[2] * bq->x[2]
                - a[0] * bq->y[1]
                - a[1] * bq->y[2];
    bq->y[0] = y_out;
    bq->x[2] = bq->x[1];
    bq->x[1] = x_in;
    bq->y[2] = bq->y[1];
    bq->y[1] = y_out;
    return y_out;
}

/**
 * Recompute normalized 3rd-order Fender-style tone-stack IIR coefficients
 * from s_bass_cur and s_treble_cur (sub_000315BC).
 */
static void update_tonestack_filters(void)
{
    float b = s_bass_cur;
    float t = s_treble_cur;

    float a0 = 0.0018296079942956567f + b * 1.2932419776916504f;
    float inv_a0 = 1.0f / a0;

    float b0 = b * 0.11183589696884155f + t * 0.0014195339754223824f + b * t + 0.0001525624975329265f;
    float b1 = b * (-0.30135849118232727f) - t * 0.0014173459494486451f - (b * 3.0f) * t - 0.00011750840349122882f;
    float b2 = b * 0.26896411180496216f - t * 0.0014195339754223824f + (b * 3.0f) * t - 0.0001525624975329265f;
    float b3 = t * 0.0014173459494486451f - b * 0.07944151014089584f - b * t + 0.00011750840349122882f;

    float a1 = b * (-3.4827640056610107f) - 0.0012769449967890978f;
    float a2 = b * 3.0875580310821533f - 0.001828814041800797f;
    float a3 = 0.0012777389492839575f - b * 0.8980355858802795f;

    s_ts_b[0] = b0 * inv_a0;
    s_ts_b[1] = b1 * inv_a0;
    s_ts_b[2] = b2 * inv_a0;
    s_ts_b[3] = b3 * inv_a0;
    s_ts_a[0] = a1 * inv_a0;
    s_ts_a[1] = a2 * inv_a0;
    s_ts_a[2] = a3 * inv_a0;
}

/** Symmetric exponential saturation clipper: +-10.0 * (1 - exp(-2 * |x|)). */
static float clip_exp_sat(float x)
{
    if (x > 0.0f) {
        return (1.0f - expf(x * (-2.0f))) * 10.0f;
    } else {
        return (1.0f - expf(x * 2.0f)) * (-10.0f);
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Black_Prince_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = pow3[knob[0]];
    s_out_cur    = (float)knob[1] * d255;
    s_bass_cur   = pow3[knob[2]];
    s_treble_cur = kTreblePow4Table[knob[3]];

    s_init_one  = 1.0f;
    s_os_x_prev = 0.0f;
    s_os_x_cur  = 0.0f;

    for (int i = 0; i < 3; i++) {
        s_pre_bq[i].b[0] = kPreBiquadCoeffs[i][0];
        s_pre_bq[i].b[1] = kPreBiquadCoeffs[i][1];
        s_pre_bq[i].b[2] = kPreBiquadCoeffs[i][2];
        s_pre_a[i][0]    = kPreBiquadCoeffs[i][3];
        s_pre_a[i][1]    = kPreBiquadCoeffs[i][4];
        memset(s_pre_bq[i].x, 0, sizeof(s_pre_bq[i].x));
        memset(s_pre_bq[i].y, 0, sizeof(s_pre_bq[i].y));
    }

    update_tonestack_filters();
    memset(s_ts_x, 0, sizeof(s_ts_x));
    memset(s_ts_y, 0, sizeof(s_ts_y));

    for (int i = 0; i < 13; i++) {
        s_post_bq[i].b[0] = kPostBiquadCoeffs[i][0];
        s_post_bq[i].b[1] = kPostBiquadCoeffs[i][1];
        s_post_bq[i].b[2] = kPostBiquadCoeffs[i][2];
        s_post_a[i][0]    = kPostBiquadCoeffs[i][3];
        s_post_a[i][1]    = kPostBiquadCoeffs[i][4];
        memset(s_post_bq[i].x, 0, sizeof(s_post_bq[i].x));
        memset(s_post_bq[i].y, 0, sizeof(s_post_bq[i].y));
    }

    memset(s_aa_buf, 0, sizeof(s_aa_buf));
}

void Black_Prince_process(float *data,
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

    s_vol_target    = pow3[knob[0]];
    s_out_target    = (float)knob[1] * d255;
    s_bass_target   = pow3[knob[2]];
    s_treble_target = kTreblePow4Table[knob[3]];

    /* Block-rate Bass/Treble slewing (0.004/block) & tone-stack update */
    if (s_bass_cur != s_bass_target || s_treble_cur != s_treble_target) {
        s_bass_cur   = ramp_param(s_bass_cur,   s_bass_target,   0.004000000189989805f);
        s_treble_cur = ramp_param(s_treble_cur, s_treble_target, 0.004000000189989805f);
        update_tonestack_filters();
    }

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Per-sample Volume and Output slewing (0.0005/sample) */
        s_vol_cur = ramp_param(s_vol_cur, s_vol_target, 0.0005000000237487257f);
        s_out_cur = ramp_param(s_out_cur, s_out_target, 0.0005000000237487257f);

        float x = data[i];

        /* Stages 1-3: 3 cascaded fixed pre-gain biquads */
        for (int s = 0; s < 3; s++) {
            x = process_biquad(&s_pre_bq[s], s_pre_a[s], x);
        }

        /* Stage 4: 3rd-order Bass/Treble tone-stack IIR */
        s_ts_x[0] = x;
        float y_ts = s_ts_b[0] * x
                   + s_ts_b[1] * s_ts_x[1]
                   + s_ts_b[2] * s_ts_x[2]
                   + s_ts_b[3] * s_ts_x[3]
                   - s_ts_a[0] * s_ts_y[1]
                   - s_ts_a[1] * s_ts_y[2]
                   - s_ts_a[2] * s_ts_y[3];
        s_ts_y[0] = y_ts;
        s_ts_x[3] = s_ts_x[2];
        s_ts_x[2] = s_ts_x[1];
        s_ts_x[1] = x;
        s_ts_y[3] = s_ts_y[2];
        s_ts_y[2] = s_ts_y[1];
        s_ts_y[1] = y_ts;

        /* Drive gain scaling before 4x oversampled clipper */
        s_os_x_cur = ((y_ts * s_vol_cur) * 0.4000000059604645f) * 0.20000000298023224f;

        /* Stage 5: 4x linear-interpolated oversampling + exponential saturation + 40-tap FIR */
        float x0 = s_os_x_prev;
        float dx = (s_os_x_cur - x0) / 3.0f;

        float c0 = clip_exp_sat(x0);
        float c1 = clip_exp_sat(x0 + dx);
        float c2 = clip_exp_sat(x0 + dx * 2.0f);
        float c3 = clip_exp_sat(x0 + dx * 3.0f);

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float dec = 0.0f;
        for (int k = 39; k >= 0; k--) {
            dec += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }
        s_os_x_prev = s_os_x_cur;

        /* Stages 6-18: 13 cascaded fixed post-clipper voicing biquads */
        float y = dec;
        for (int s = 0; s < 13; s++) {
            y = process_biquad(&s_post_bq[s], s_post_a[s], y);
        }

        /* Output level scaling & dual-mono write */
        float out = (((y * s_out_cur) * 20.0f) * 0.6600000262260437f) * 0.800000011920929f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
