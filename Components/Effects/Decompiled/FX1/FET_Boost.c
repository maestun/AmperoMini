/*
 * Decompiled Ampero Mini DSP Effect: FET Boost (internal: FETBooster)
 * Primary slot: FX1[3] (also FX2_DRV[19])
 * ITCM base: 0x00023800  init: 0x00023A85  process: 0x00023C11  size: 6792 B
 * DTCM base: 0x20016C00 (FX1_RAM)  SDRAM: unused
 *
 * Knobs:
 *   knob[0] = Bass    (0..255 -> kBassTable[256], 0.0..0.8)
 *   knob[1] = Treble  (0..255 -> B25[256], 0.0..1.0)
 *   knob[2] = Volume  (0..255 -> kVolumeTable[256], 0.000438..1.0)
 *   knob[3] = Low Cut (0 = Off [1st-order HPF], nonzero = On [2nd-order HPF])
 */

#include "../decompiled_effect_common.h"

/* Plugin-local Bass taper LUT (RODATA @ 0x00024E20, PLUGIN+0x1620, 256 floats) */
static const float kBassTable[256] = {
    0.0f, 0.0f, 0.0f, 0.00318700005f, 0.00637499988f, 0.0095619997f, 0.0127490005f, 0.0159360003f,
    0.0191239994f, 0.0223110002f, 0.0254980009f, 0.0286849998f, 0.0318729989f, 0.0350599997f, 0.0382470004f, 0.0414340012f,
    0.0446220003f, 0.0478090011f, 0.0509960018f, 0.0541829988f, 0.0573710017f, 0.0605579987f, 0.0637449995f, 0.0669320002f,
    0.0701199993f, 0.0733070001f, 0.0764940009f, 0.0796810016f, 0.0828690007f, 0.0860560015f, 0.0892430022f, 0.092430003f,
    0.0956180021f, 0.0988050029f, 0.101992004f, 0.105178997f, 0.108367004f, 0.111553997f, 0.114740998f, 0.117927998f,
    0.121115997f, 0.124302998f, 0.127489999f, 0.130677f, 0.133864999f, 0.137052f, 0.140239f, 0.143426001f,
    0.146614f, 0.149801001f, 0.152988002f, 0.156175002f, 0.159363002f, 0.162550002f, 0.165737003f, 0.168924004f,
    0.172112003f, 0.175299004f, 0.178486004f, 0.181673005f, 0.184861004f, 0.188048005f, 0.191235006f, 0.194422007f,
    0.197610006f, 0.200797006f, 0.203984007f, 0.207170993f, 0.210359007f, 0.213545993f, 0.216732994f, 0.219919994f,
    0.223107994f, 0.226294994f, 0.229481995f, 0.232668996f, 0.235856995f, 0.239043996f, 0.242230996f, 0.245417997f,
    0.248605996f, 0.251792997f, 0.254979998f, 0.258166999f, 0.261355013f, 0.264542013f, 0.267729014f, 0.270915985f,
    0.274103999f, 0.277291f, 0.280478001f, 0.283665001f, 0.286852986f, 0.290039986f, 0.293226987f, 0.296413988f,
    0.299602002f, 0.302789003f, 0.305976003f, 0.309163004f, 0.312350988f, 0.315537989f, 0.31872499f, 0.321911991f,
    0.325100005f, 0.328287005f, 0.331474006f, 0.334661007f, 0.337848991f, 0.341035992f, 0.344222993f, 0.347409993f,
    0.350598007f, 0.353785008f, 0.356972009f, 0.36015901f, 0.363346994f, 0.366533995f, 0.369720995f, 0.372907996f,
    0.37609601f, 0.379283011f, 0.382470012f, 0.385657012f, 0.388844997f, 0.392031997f, 0.395218998f, 0.398405999f,
    0.401594013f, 0.404781014f, 0.407968014f, 0.411154985f, 0.414342999f, 0.41753f, 0.420717001f, 0.423904002f,
    0.427091986f, 0.430278987f, 0.433465987f, 0.436652988f, 0.439841002f, 0.443028003f, 0.446215004f, 0.449402004f,
    0.452589989f, 0.455776989f, 0.45896399f, 0.462150991f, 0.465339005f, 0.468526006f, 0.471713006f, 0.474900007f,
    0.478087991f, 0.481274992f, 0.484461993f, 0.487648994f, 0.490837008f, 0.494024009f, 0.497211009f, 0.50039798f,
    0.503585994f, 0.506772995f, 0.509959996f, 0.513146996f, 0.516335011f, 0.519522011f, 0.522709012f, 0.525896013f,
    0.529084027f, 0.532271028f, 0.535458028f, 0.538645029f, 0.541832983f, 0.545019984f, 0.548206985f, 0.551393986f,
    0.554582f, 0.557769001f, 0.560956001f, 0.564143002f, 0.567331016f, 0.570518017f, 0.573705018f, 0.576892018f,
    0.580079973f, 0.583266973f, 0.586453974f, 0.589640975f, 0.592828989f, 0.59601599f, 0.599202991f, 0.602389991f,
    0.605578005f, 0.608765006f, 0.611952007f, 0.615139008f, 0.618327022f, 0.621514022f, 0.624701023f, 0.627888024f,
    0.631075978f, 0.634262979f, 0.63744998f, 0.640636981f, 0.643824995f, 0.647011995f, 0.650198996f, 0.653385997f,
    0.656574011f, 0.659761012f, 0.662948012f, 0.666135013f, 0.669323027f, 0.672510028f, 0.675697029f, 0.678884029f,
    0.682071984f, 0.685258985f, 0.688445985f, 0.691632986f, 0.694821f, 0.698008001f, 0.701195002f, 0.704382002f,
    0.707570016f, 0.710757017f, 0.713944018f, 0.717131019f, 0.720318973f, 0.723505974f, 0.726692975f, 0.729879975f,
    0.733067989f, 0.73625499f, 0.739441991f, 0.742628992f, 0.745817006f, 0.749004006f, 0.752191007f, 0.755378008f,
    0.758566022f, 0.761753023f, 0.764940023f, 0.768127024f, 0.771314979f, 0.774501979f, 0.77768898f, 0.780875981f,
    0.784063995f, 0.787250996f, 0.790437996f, 0.793624997f, 0.796813011f, 0.800000012f, 0.800000012f, 0.800000012f
};

/* Plugin-local Volume/Boost audio-taper LUT (RODATA @ 0x00024A20, PLUGIN+0x1220, 256 floats) */
static const float kVolumeTable[256] = {
    0.000437999988f, 0.000437999988f, 0.000437999988f, 0.000437999988f, 0.000875999976f, 0.001315f, 0.00175299996f, 0.00219099992f,
    0.002629f, 0.00306800008f, 0.00350599992f, 0.00394400023f, 0.00438199984f, 0.00482100016f, 0.00525900023f, 0.00569699984f,
    0.00613499992f, 0.00657400023f, 0.00701199984f, 0.00744999992f, 0.00788800046f, 0.00832699984f, 0.00876499992f, 0.00920299999f,
    0.00964100007f, 0.0100800004f, 0.0105180005f, 0.0109559996f, 0.0113949999f, 0.011833f, 0.0122710001f, 0.0127090001f,
    0.0131480005f, 0.0135859996f, 0.0140239997f, 0.014463f, 0.0149010001f, 0.0153400004f, 0.0157779995f, 0.0162160005f,
    0.0166549999f, 0.0170939993f, 0.0175320003f, 0.0179709997f, 0.0184099991f, 0.0188480001f, 0.0192869995f, 0.0197260007f,
    0.0201660004f, 0.0206049997f, 0.0210439991f, 0.0214840006f, 0.021923f, 0.0223629996f, 0.0228029992f, 0.0232439991f,
    0.0236840006f, 0.0241250005f, 0.0245660003f, 0.0250080004f, 0.0254500005f, 0.0258920006f, 0.0263349991f, 0.0267779995f,
    0.0272209998f, 0.0276650004f, 0.0281099994f, 0.0285560004f, 0.0290019996f, 0.0294480007f, 0.0298960004f, 0.0303450003f,
    0.0307940003f, 0.0312450007f, 0.0316959992f, 0.0321489982f, 0.0326029994f, 0.0330579989f, 0.0335140005f, 0.0339730009f,
    0.0344320014f, 0.0348940007f, 0.0353569984f, 0.0358220004f, 0.0362900011f, 0.0367590003f, 0.0372309983f, 0.0377059989f,
    0.0381829999f, 0.0386620015f, 0.0391450003f, 0.0396310017f, 0.0401199982f, 0.0406129993f, 0.0411100015f, 0.0416099988f,
    0.0421149991f, 0.0426240005f, 0.043136999f, 0.043655999f, 0.044179f, 0.0447079986f, 0.0452429987f, 0.0457829982f,
    0.0463300012f, 0.0468829982f, 0.0474440008f, 0.0480110012f, 0.0485859998f, 0.0491690002f, 0.049761001f, 0.050361f,
    0.0509699993f, 0.051589001f, 0.0522180013f, 0.0528579988f, 0.0535079986f, 0.0541700013f, 0.0548439994f, 0.0555309989f,
    0.0562300012f, 0.0569429994f, 0.0576709993f, 0.0584129989f, 0.0591700003f, 0.0599440001f, 0.0607340001f, 0.0615420006f,
    0.0623680018f, 0.0632139966f, 0.0640780032f, 0.064962998f, 0.0658700019f, 0.0667980015f, 0.0677499995f, 0.0687249973f,
    0.0697249994f, 0.0707509965f, 0.0718040019f, 0.0728840008f, 0.0739929974f, 0.0751319975f, 0.0763019994f, 0.0775040016f,
    0.0787390023f, 0.0800080001f, 0.0813129991f, 0.0826549977f, 0.0840350017f, 0.0854550004f, 0.0869159997f, 0.0884179994f,
    0.0899650007f, 0.0915570036f, 0.0931949988f, 0.0948819965f, 0.0966190025f, 0.0984070003f, 0.100249f, 0.102145001f,
    0.104098998f, 0.106110997f, 0.108182997f, 0.110319003f, 0.112517998f, 0.114784002f, 0.117118999f, 0.119524002f,
    0.122001998f, 0.124554999f, 0.127185002f, 0.129895002f, 0.132688001f, 0.135564998f, 0.138528004f, 0.141581997f,
    0.144728005f, 0.147968993f, 0.151307002f, 0.154746994f, 0.158289f, 0.161937997f, 0.165696993f, 0.169568002f,
    0.173555002f, 0.177660003f, 0.181887999f, 0.186241999f, 0.190724f, 0.195339993f, 0.200091004f, 0.204981998f,
    0.210016996f, 0.215200007f, 0.220532998f, 0.226023003f, 0.231671005f, 0.237483993f, 0.243463993f, 0.249615997f,
    0.25594601f, 0.262456f, 0.269151986f, 0.276039004f, 0.283122003f, 0.290403992f, 0.297892004f, 0.305590987f,
    0.313504994f, 0.321640015f, 0.330000997f, 0.33859399f, 0.347425014f, 0.356498986f, 0.365821987f, 0.375400007f,
    0.385239005f, 0.395345986f, 0.405725986f, 0.416386008f, 0.427332997f, 0.43857199f, 0.450111985f, 0.461959004f,
    0.474119991f, 0.486602008f, 0.499413013f, 0.512558997f, 0.526049018f, 0.539889991f, 0.554090023f, 0.568656981f,
    0.583598971f, 0.598923981f, 0.614641011f, 0.630757987f, 0.647283971f, 0.664228976f, 0.681599975f, 0.699406981f,
    0.717658997f, 0.736365974f, 0.755537987f, 0.775183022f, 0.795313001f, 0.815937996f, 0.837067008f, 0.858711004f,
    0.880879998f, 0.903586984f, 0.926841021f, 0.950653017f, 0.975036025f, 1.0f, 1.0f, 1.0f
};

/*
 * DTCM state layout (originally FX1_RAM @ 0x20016C00, 400 bytes / 100 floats):
 *   +0x00: s_osCurr
 *   +0x04: s_osPrev
 *   +0x08: s_bassTarget       +0x0C: s_bassCur
 *   +0x10: s_trebleTarget     +0x14: s_trebleCur
 *   +0x18: s_volTarget        +0x1C: s_volCur
 *   +0x20: s_lowCutTarget     +0x24: s_lowCutCur
 *   +0x28: s_in1B[2]          +0x30: s_in1A[2]
 *   +0x38: s_in1X[2]          +0x40: s_in1Y[2]
 *   +0x48: s_unused[6]        (zeroed in init, never read in process)
 *   +0x60: s_in2B[3]          +0x6C: s_in2A[3]
 *   +0x78: s_in2X[3]          +0x84: s_in2Y[3]
 *   +0x90: s_toneB[5]         +0xA4: s_toneA[5]
 *   +0xB8: s_toneX[5]         +0xCC: s_toneY[5]
 *   +0xE0: s_firBuf[40]
 */
static float s_osCurr;
static float s_osPrev;
static float s_bassTarget;
static float s_bassCur;
static float s_trebleTarget;
static float s_trebleCur;
static float s_volTarget;
static float s_volCur;
static float s_lowCutTarget;
static float s_lowCutCur;

static float s_in1B[2];
static float s_in1A[2];
static float s_in1X[2];
static float s_in1Y[2];

static float s_unused[6];

static float s_in2B[3];
static float s_in2A[3];
static float s_in2X[3];
static float s_in2Y[3];

static float s_toneB[5];
static float s_toneA[5];
static float s_toneX[5];
static float s_toneY[5];

static float s_firBuf[40];

static void fet_boost_update_input_filters(float vol)
{
    float a0 = vol + 0.47f;

    /* 1st-order inverting input boost + ~20.5 Hz HPF (Low Cut OFF) */
    s_in1B[0] = vol * -31.28759f;
    s_in1B[1] = vol * 31.28759f;
    s_in1A[0] = a0;
    s_in1A[1] = (vol * -0.9970803f) - 0.4686277f;

    /* 2nd-order inverting input boost + ~20.5 Hz & ~212 Hz HPF (Low Cut ON) */
    s_in2B[0] = vol * -30.83765f;
    s_in2B[1] = vol * 61.64051f;
    s_in2B[2] = vol * -30.80285f;
    s_in2A[0] = a0;
    s_in2A[1] = (vol * -1.967249f) - 0.9246068f;
    s_in2A[2] = 0.4546084f + (vol * 0.9672518f);
}

/* sub_000240F4: 4th-order active Baxandall Bass/Treble tone-stack coefficients */
static void fet_boost_update_tone_stack(void)
{
    float b = s_bassCur;
    float t = s_trebleCur;
    float b2 = b * b;
    float t2 = t * t;
    float b2t = b2 * t;
    float b2t2 = b2 * t2;
    float bt2 = b * t2;
    float bt = b * t;

    s_toneB[0] = (b2t2 * -0.4014214f) + (b2t * 0.9998891f) + (b2 * 0.1279322f)
               + (bt2 * 0.4015323f) - bt - (b * 0.1279608f)
               + (t2 * 0.002665609f) - (t * 0.006712773f) - 0.0008524833f;

    s_toneB[1] = (b2t2 * 1.5734f) - (b2t * 3.91362f) - (b2 * 0.4046038f)
               - (bt2 * 1.5734f) + (bt * 3.91362f) + (b * 0.4045905f)
               - (t2 * 0.005294834f) + (t * 0.01315237f) + 0.001038515f;

    s_toneB[2] = (b2t2 * -2.311672f) + (b2t * 5.741971f) + (b2 * 0.4570862f)
               + (bt2 * 2.31145f) - (bt * 5.741749f) - (b * 0.4570429f)
               - (t2 * 3.638311e-05f) + (t * 0.0002731786f) + 0.0006254286f;

    s_toneB[3] = (b2t2 * 1.508829f) - (b2t * 3.742636f) - (b2 * 0.211842f)
               - (bt2 * 1.508829f) + (bt * 3.742636f) + (b * 0.2118538f)
               + (t2 * 0.005294834f) - (t * 0.01315237f) - 0.001038754f;

    s_toneB[4] = (b2t2 * -0.3691358f) + (b2t * 0.9143969f) + (b2 * 0.03142742f)
               + (bt2 * 0.3692468f) - (bt * 0.9145078f) - (b * 0.0314435f)
               - (t2 * 0.002629226f) + (t * 0.006439595f) + 0.0002268161f;

    s_toneA[0] = (b2t2 * 0.4014214f) + (b2t * 0.1970463f) - (b2 * 0.7263998f)
               - (bt2 * 0.4013105f) - (bt * 0.1971572f) + (b * 0.7263712f)
               - (t2 * 0.002776533f) - (t * 0.001270632f) + 0.004928303f;

    s_toneA[1] = (b2t2 * -1.5734f) - (b2t * 0.7668204f) + (b2 * 2.744824f)
               + (bt2 * 1.5734f) + (bt * 0.7668204f) - (b * 2.744838f)
               + (t2 * 0.005294834f) + (t * 0.0025627f) - 0.008882745f;

    s_toneA[2] = (b2t2 * 2.311672f) + (b2t * 1.118627f) - (b2 * 3.887385f)
               - (bt2 * 2.311893f) - (bt * 1.118405f) + (b * 3.887428f)
               + (t2 * 0.0002582314f) - (t * 2.143586e-05f) - 0.0009055025f;

    s_toneA[3] = (b2t2 * -1.508829f) - (b2t * 0.7249783f) + (b2 * 2.445649f)
               + (bt2 * 1.508829f) + (bt * 0.7249783f) - (b * 2.445637f)
               - (t2 * 0.005294834f) - (t * 0.0025627f) + 0.008884438f;

    s_toneA[4] = (b2t2 * 0.3691358f) + (b2t * 0.1761252f) - (b2 * 0.5766885f)
               - (bt2 * 0.3690249f) - (bt * 0.1762362f) + (b * 0.5766724f)
               + (t2 * 0.002518301f) + (t * 0.001292068f) - 0.004021107f;
}

static inline float fet_boost_clip4(float x)
{
    if (x > 4.0f) {
        return 4.0f;
    }
    if (x < -4.0f) {
        return -4.0f;
    }
    return x;
}

void FET_Boost_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_bassCur   = kBassTable[knob[0]];
    s_trebleCur = B25[knob[1]];
    s_volCur    = kVolumeTable[knob[2]];
    s_lowCutCur = (float)knob[3];

    s_osCurr = 0.0f;
    s_osPrev = 0.0f;

    memset(s_in1X, 0, sizeof(s_in1X));
    memset(s_in1Y, 0, sizeof(s_in1Y));
    memset(s_unused, 0, sizeof(s_unused));
    memset(s_in2X, 0, sizeof(s_in2X));
    memset(s_in2Y, 0, sizeof(s_in2Y));
    memset(s_toneX, 0, sizeof(s_toneX));
    memset(s_toneY, 0, sizeof(s_toneY));
    memset(s_firBuf, 0, sizeof(s_firBuf));

    fet_boost_update_input_filters(s_volCur);
    fet_boost_update_tone_stack();
}

void FET_Boost_process(float *data,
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

    s_bassTarget   = kBassTable[knob[0]];
    s_trebleTarget = B25[knob[1]];
    s_volTarget    = kVolumeTable[knob[2]];
    s_lowCutTarget = (float)knob[3];

    /* Update tone stack if Bass or Treble changed (Treble slewed by 0.005/block) */
    if ((s_bassCur != s_bassTarget) || (s_trebleCur != s_trebleTarget)) {
        s_bassCur = s_bassTarget;
        if (s_trebleCur != s_trebleTarget) {
            if (s_trebleTarget > s_trebleCur) {
                s_trebleCur += 0.005f;
                if (s_trebleCur > s_trebleTarget) {
                    s_trebleCur = s_trebleTarget;
                }
            } else {
                s_trebleCur -= 0.005f;
                if (s_trebleCur < s_trebleTarget) {
                    s_trebleCur = s_trebleTarget;
                }
            }
        }
        fet_boost_update_tone_stack();
    }

    /* Update input boost/HPF filters if Volume changed (slewed by 0.005/block) */
    if (s_volCur != s_volTarget) {
        if (s_volTarget > s_volCur) {
            s_volCur += 0.005f;
            if (s_volCur > s_volTarget) {
                s_volCur = s_volTarget;
            }
        } else {
            s_volCur -= 0.005f;
            if (s_volCur < s_volTarget) {
                s_volCur = s_volTarget;
            }
        }
        fet_boost_update_input_filters(s_volCur);
    }

    s_lowCutCur = s_lowCutTarget;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch != 0) {
            float xIn = data[i];
            float stageOut;

            /* Stage 1: Inverting input boost + selectable 1st/2nd-order HPF */
            if (s_lowCutCur == 0.0f) {
                s_in1X[0] = xIn;
                stageOut = (s_in1X[0] * s_in1B[0]
                          + s_in1X[1] * s_in1B[1]
                          - s_in1Y[1] * s_in1A[1]) / s_in1A[0];
                s_in1Y[0] = stageOut;
                s_in1X[1] = s_in1X[0];
                s_in1Y[1] = s_in1Y[0];
            } else {
                s_in2X[0] = xIn;
                stageOut = (s_in2X[0] * s_in2B[0]
                          + s_in2X[1] * s_in2B[1]
                          + s_in2X[2] * s_in2B[2]
                          - s_in2Y[1] * s_in2A[1]
                          - s_in2Y[2] * s_in2A[2]) / s_in2A[0];
                s_in2Y[0] = stageOut;
                s_in2X[2] = s_in2X[1];
                s_in2X[1] = s_in2X[0];
                s_in2Y[2] = s_in2Y[1];
                s_in2Y[1] = s_in2Y[0];
            }

            /* Stage 2: 4x linear upsampling + +/-4.0 rail clipper + 40-tap FIR decimation */
            s_osCurr = stageOut;
            float prev = s_osPrev;
            float step = (stageOut - prev) / 3.0f;

            float os0 = fet_boost_clip4(prev);
            float os1 = fet_boost_clip4(prev + step);
            float os2 = fet_boost_clip4(prev + 2.0f * step);
            float os3 = fet_boost_clip4(prev + 3.0f * step);

            memmove(&s_firBuf[4], &s_firBuf[0], 36 * sizeof(float));
            s_firBuf[3] = os0;
            s_firBuf[2] = os1;
            s_firBuf[1] = os2;
            s_firBuf[0] = os3;

            float decOut = 0.0f;
            for (int k = 39; k >= 0; k--) {
                decOut += coeffAntiAliasing4x15k[k] * s_firBuf[k];
            }
            s_osPrev = stageOut;

            /* Stage 3: 4th-order active Baxandall Bass/Treble tone stack */
            s_toneX[0] = decOut;
            float yOut = (s_toneX[0] * s_toneB[0]
                        + s_toneX[1] * s_toneB[1]
                        + s_toneX[2] * s_toneB[2]
                        + s_toneX[3] * s_toneB[3]
                        + s_toneX[4] * s_toneB[4]
                        - s_toneY[1] * s_toneA[1]
                        - s_toneY[2] * s_toneA[2]
                        - s_toneY[3] * s_toneA[3]
                        - s_toneY[4] * s_toneA[4]) / s_toneA[0];
            s_toneY[0] = yOut;

            s_toneX[4] = s_toneX[3];
            s_toneX[3] = s_toneX[2];
            s_toneX[2] = s_toneX[1];
            s_toneX[1] = s_toneX[0];
            s_toneY[4] = s_toneY[3];
            s_toneY[3] = s_toneY[2];
            s_toneY[2] = s_toneY[1];
            s_toneY[1] = s_toneY[0];

            data[i]     = yOut;
            data[i + 1] = yOut;
        }
    }
}
