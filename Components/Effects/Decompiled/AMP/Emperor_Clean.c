/*
 * Decompiled Ampero Mini DSP Effect: Emperor Clean (internal: EmperorClean)
 * Primary slot: AMP[5] (9612 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: unused
 * Entry points: Emperor_Clean_init @ 0x00030285, Emperor_Clean_process @ 0x0003054D
 *
 * Architecture:
 *   Fender/Boutique clean tube preamp + power-stage model (mono input, dual-mono output):
 *     - Per-sample slewed (0.0001/sample) Gain (quadratic squared: 40.0 * gain^2)
 *       and Master volume
 *     - Fixed 1st-order input high-pass/shelf filter
 *     - Bass-parameterized (C25) 2nd-order pre-gain EQ biquad
 *     - Middle-parameterized (A25) 2nd-order pre-gain EQ biquad
 *     - 8x polyphase FIR interpolation (numInt18K[8][5], 8.0x gain) ->
 *       hyperbolic soft-clipper 0.1677*u / (|u| + 0.08215) ->
 *       40-tap symmetric linear-phase decimation FIR (numDec18K[20])
 *     - 3rd-order Treble & Master-coupled passive tone stack IIR
 *     - Presence-parameterized 2nd-order negative-feedback presence biquad
 *     - Master output scaling (30.0 * s_master_cur)
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x1018: 1.0f / 255.0f */
static const float kEmperorInv255 = 0.003921568859368563f;

/* PLUGIN+0x191C: Gain taper lookup table (0.0 .. 0.381568) */
static const float kEmperorGainTable[256] = {
    0.0f, 0.0f, 0.0f, 0.000797000015f, 0.00159400003f, 0.00239000004f, 0.00318700005f, 0.00398400007f,
    0.00478099985f, 0.0055780001f, 0.00637499988f, 0.00717099989f, 0.00796800014f, 0.00876499992f, 0.0095619997f, 0.0103590004f,
    0.011155f, 0.0119519997f, 0.0127490005f, 0.0135460002f, 0.014343f, 0.0151389996f, 0.0159360003f, 0.0167330001f,
    0.0175299998f, 0.0183269996f, 0.0191239994f, 0.0199200008f, 0.0207170006f, 0.0215140004f, 0.0223110002f, 0.0231079999f,
    0.0239039995f, 0.0247009993f, 0.0254980009f, 0.0262950007f, 0.0270920005f, 0.0278890003f, 0.0286849998f, 0.0294819996f,
    0.0302789994f, 0.0310759991f, 0.0318729989f, 0.0326699987f, 0.0334669985f, 0.0342639983f, 0.0350610018f, 0.0358580016f,
    0.0366550013f, 0.0374520011f, 0.0382490009f, 0.0390460007f, 0.0398430005f, 0.0406400003f, 0.041437f, 0.0422339998f,
    0.0430320017f, 0.0438290015f, 0.0446269996f, 0.0454239994f, 0.0462220013f, 0.0470190011f, 0.0478169993f, 0.0486150011f,
    0.0494129993f, 0.0502110012f, 0.0510089993f, 0.0518070012f, 0.0526049994f, 0.0534039997f, 0.0542029999f, 0.0550020002f,
    0.0558010004f, 0.0566000007f, 0.0573999994f, 0.0581989996f, 0.0589989983f, 0.059799999f, 0.0606000014f, 0.0614009984f,
    0.0622019991f, 0.063004002f, 0.0638059974f, 0.0646080002f, 0.0654110014f, 0.0662140027f, 0.0670180023f, 0.0678220019f,
    0.0686269999f, 0.0694319978f, 0.0702380016f, 0.071043998f, 0.0718519986f, 0.0726590008f, 0.0734679997f, 0.074277997f,
    0.0750880018f, 0.0758989975f, 0.076710999f, 0.0775249973f, 0.078339003f, 0.0791539997f, 0.0799710006f, 0.0807880014f,
    0.081606999f, 0.0824270025f, 0.0832490027f, 0.0840720013f, 0.0848969966f, 0.0857229978f, 0.0865520015f, 0.0873809978f,
    0.0882129967f, 0.0890469998f, 0.0898829997f, 0.0907199979f, 0.0915609971f, 0.0924030021f, 0.0932480022f, 0.0940949991f,
    0.0949449986f, 0.0957980007f, 0.0966539979f, 0.0975129977f, 0.0983750001f, 0.0992399976f, 0.100109003f, 0.100980997f,
    0.101856999f, 0.102737002f, 0.103620999f, 0.104509003f, 0.105401002f, 0.106298f, 0.107198998f, 0.108106002f,
    0.109017f, 0.109934002f, 0.110855997f, 0.111784004f, 0.112717003f, 0.113656998f, 0.114602998f, 0.115556002f,
    0.116515003f, 0.117481999f, 0.118455f, 0.119436003f, 0.120425001f, 0.121422f, 0.122428f, 0.123442002f,
    0.124465004f, 0.125496998f, 0.126537994f, 0.127590001f, 0.128652006f, 0.129723996f, 0.130806997f, 0.131900996f,
    0.133007005f, 0.134124994f, 0.135254994f, 0.136398003f, 0.137555003f, 0.138723999f, 0.139908001f, 0.141105995f,
    0.142318994f, 0.143546999f, 0.144791007f, 0.146052003f, 0.147329003f, 0.148623005f, 0.149935007f, 0.151264995f,
    0.152614996f, 0.153982997f, 0.155371994f, 0.156781003f, 0.158210993f, 0.159663007f, 0.161137f, 0.162634f,
    0.164155006f, 0.165700004f, 0.167270005f, 0.168864995f, 0.170487002f, 0.172135994f, 0.173813f, 0.175518006f,
    0.177252993f, 0.179017007f, 0.180813f, 0.182640001f, 0.184499994f, 0.186392993f, 0.188319996f, 0.190283f,
    0.192282006f, 0.194316998f, 0.196391001f, 0.198503003f, 0.200654998f, 0.202849001f, 0.205083996f, 0.207361996f,
    0.209683999f, 0.212051004f, 0.214463994f, 0.216923997f, 0.219432995f, 0.221992001f, 0.224601001f, 0.227263004f,
    0.229976997f, 0.232746005f, 0.235570997f, 0.238453999f, 0.241393998f, 0.244395003f, 0.247455999f, 0.250580996f,
    0.25376901f, 0.257023007f, 0.260343999f, 0.263733f, 0.26719299f, 0.270723999f, 0.274327993f, 0.278007001f,
    0.281762987f, 0.285596997f, 0.289510995f, 0.293505996f, 0.297585011f, 0.301748991f, 0.305999994f, 0.310341001f,
    0.31477201f, 0.319294989f, 0.323913991f, 0.328628987f, 0.333442986f, 0.338358015f, 0.343376011f, 0.348499f,
    0.35372901f, 0.35906899f, 0.364520997f, 0.370086014f, 0.375768006f, 0.381568015f, 0.381568015f, 0.381568015f
};

/* PLUGIN+0x1D1C: Presence inverse taper lookup table (1.0 .. 0.0) */
static const float kEmperorPresTable[256] = {
    1.0f, 1.0f, 1.0f, 0.974799991f, 0.950187981f, 0.926153004f, 0.902682006f, 0.879765987f,
    0.857392013f, 0.835548997f, 0.814227998f, 0.793416023f, 0.773105025f, 0.753283024f, 0.733941019f, 0.715067983f,
    0.696655989f, 0.678692997f, 0.661171973f, 0.64408201f, 0.627415001f, 0.611160994f, 0.595313013f, 0.579859972f,
    0.564795017f, 0.550109029f, 0.53579402f, 0.521843016f, 0.508246005f, 0.494996995f, 0.482086986f, 0.469509989f,
    0.457257003f, 0.445322007f, 0.433696985f, 0.422374994f, 0.411350012f, 0.400615007f, 0.390163004f, 0.379988015f,
    0.370083004f, 0.360442013f, 0.35105899f, 0.341928005f, 0.333043009f, 0.324398011f, 0.315986991f, 0.307805985f,
    0.29984799f, 0.292106986f, 0.284579992f, 0.277260005f, 0.270143002f, 0.263224006f, 0.256496996f, 0.249957994f,
    0.243601993f, 0.237425998f, 0.231423005f, 0.225590006f, 0.219923005f, 0.214416996f, 0.209068f, 0.203871995f,
    0.198825002f, 0.193923995f, 0.189163998f, 0.184541002f, 0.180052996f, 0.175695002f, 0.171464995f, 0.167357996f,
    0.163370997f, 0.159501001f, 0.155745f, 0.152099997f, 0.148561999f, 0.145128995f, 0.141797006f, 0.138565004f,
    0.135428995f, 0.132385001f, 0.129433006f, 0.126569003f, 0.123790003f, 0.121094003f, 0.118478999f, 0.115942001f,
    0.113481f, 0.111093f, 0.108777002f, 0.106530003f, 0.104350999f, 0.102237001f, 0.100184999f, 0.0981959999f,
    0.0962650031f, 0.0943920016f, 0.0925740004f, 0.0908100009f, 0.0890989974f, 0.0874380022f, 0.0858260021f, 0.0842610002f,
    0.0827419981f, 0.0812669992f, 0.0798349977f, 0.0784439966f, 0.0770929977f, 0.0757810026f, 0.0745059997f, 0.0732669979f,
    0.072062999f, 0.0708919987f, 0.069753997f, 0.0686469972f, 0.0675709993f, 0.0665230006f, 0.0655030012f, 0.0645100027f,
    0.0635439977f, 0.0626019984f, 0.0616849996f, 0.0607899986f, 0.0599189997f, 0.0590680018f, 0.0582390018f, 0.0574290007f,
    0.0566379987f, 0.0558659993f, 0.0551109985f, 0.0543739982f, 0.0536519997f, 0.0529469997f, 0.0522559993f, 0.0515800007f,
    0.0509169996f, 0.0502680019f, 0.0496309996f, 0.0490060002f, 0.0483929999f, 0.0477910005f, 0.0472000018f, 0.0466190018f,
    0.0460480005f, 0.0454850011f, 0.0449320003f, 0.0443870015f, 0.0438500009f, 0.0433209985f, 0.0427989997f, 0.042284999f,
    0.0417760015f, 0.0412749983f, 0.0407789983f, 0.0402889997f, 0.0398040004f, 0.0393249989f, 0.0388499983f, 0.0383800007f,
    0.0379149988f, 0.0374529995f, 0.0369959995f, 0.0365419984f, 0.0360919982f, 0.035645999f, 0.0352020003f, 0.0347619988f,
    0.0343240015f, 0.0338889994f, 0.0334569998f, 0.0330270007f, 0.0325989984f, 0.0321730003f, 0.0317489989f, 0.0313280001f,
    0.0309069995f, 0.0304889996f, 0.0300719999f, 0.0296560004f, 0.0292419996f, 0.0288290009f, 0.0284170005f, 0.0280070007f,
    0.0275970008f, 0.0271879993f, 0.02678f, 0.0263730008f, 0.0259670001f, 0.0255609993f, 0.0251560006f, 0.0247520003f,
    0.0243480001f, 0.023945f, 0.023542f, 0.0231389999f, 0.0227370001f, 0.0223360006f, 0.0219340008f, 0.0215329994f,
    0.0211319998f, 0.0207320005f, 0.0203319993f, 0.019932f, 0.0195320006f, 0.0191319995f, 0.0187320001f, 0.0183329992f,
    0.0179340001f, 0.0175340008f, 0.0171349999f, 0.0167360008f, 0.0163369998f, 0.0159389991f, 0.0155400001f, 0.015141f,
    0.014742f, 0.0143440003f, 0.0139450002f, 0.0135469995f, 0.0131480005f, 0.0127490005f, 0.0123509998f, 0.011953f,
    0.011554f, 0.0111560002f, 0.0107570002f, 0.0103590004f, 0.0099600004f, 0.0095619997f, 0.00916299969f, 0.00876499992f,
    0.00836700015f, 0.00796800014f, 0.0075699999f, 0.00717099989f, 0.00677300012f, 0.00637499988f, 0.00597599987f, 0.0055780001f,
    0.00517900009f, 0.00478099985f, 0.00438199984f, 0.00398400007f, 0.00358600006f, 0.00318700005f, 0.00278900005f, 0.00239000004f,
    0.00199200003f, 0.00159400003f, 0.00119500002f, 0.000797000015f, 0.000398000004f, 0.0f, 0.0f, 0.0f
};

/* PLUGIN+0x211C: Treble taper lookup table (0.0 .. 1.0) */
static const float kEmperorTrebleTable[256] = {
    0.0f, 0.0f, 0.0f, 0.000199000002f, 0.000398000004f, 0.000598000013f, 0.000797000015f, 0.000996000017f,
    0.00119500002f, 0.00139400002f, 0.00159400003f, 0.00179300003f, 0.00199200003f, 0.00219099992f, 0.00239000004f, 0.00258999993f,
    0.00278900005f, 0.00298799993f, 0.00318700005f, 0.00338599994f, 0.00358600006f, 0.00378499995f, 0.00398400007f, 0.00418299995f,
    0.00438300008f, 0.00458199997f, 0.00478099985f, 0.0049800002f, 0.00517900009f, 0.00537900021f, 0.0055780001f, 0.00577699998f,
    0.00597599987f, 0.006176f, 0.00637499988f, 0.00657400023f, 0.00677399989f, 0.00697299978f, 0.0071729999f, 0.00737199979f,
    0.00757100014f, 0.0077709998f, 0.00797099993f, 0.00817000028f, 0.00836999994f, 0.0085699996f, 0.00877000019f, 0.00896999985f,
    0.00917000044f, 0.0093700001f, 0.009571f, 0.00977099966f, 0.00997199956f, 0.0101730004f, 0.0103740003f, 0.0105760004f,
    0.0107770003f, 0.0109789995f, 0.0111819999f, 0.0113840001f, 0.0115870005f, 0.0117910001f, 0.0119949998f, 0.0121990005f,
    0.0124040004f, 0.0126090003f, 0.0128159998f, 0.013022f, 0.0132299997f, 0.0134380003f, 0.0136479996f, 0.0138579998f,
    0.0140690003f, 0.014281f, 0.014494f, 0.0147089995f, 0.0149250003f, 0.0151420003f, 0.0153609999f, 0.0155819999f,
    0.0158040002f, 0.016028f, 0.0162540004f, 0.0164819993f, 0.0167120006f, 0.0169450007f, 0.0171799995f, 0.0174170006f,
    0.0176580008f, 0.0179019999f, 0.0181479994f, 0.0183990002f, 0.0186519995f, 0.0189100001f, 0.0191709995f, 0.0194370002f,
    0.0197069999f, 0.0199810006f, 0.0202610008f, 0.0205460005f, 0.0208359994f, 0.0211319998f, 0.0214339998f, 0.0217419993f,
    0.0220570005f, 0.0223789997f, 0.0227090009f, 0.0230459999f, 0.0233910009f, 0.0237450004f, 0.0241080001f, 0.0244800001f,
    0.0248620007f, 0.025254f, 0.025657f, 0.0260710008f, 0.0264970008f, 0.026935f, 0.0273850001f, 0.0278489999f,
    0.0283269994f, 0.0288200006f, 0.0293279998f, 0.0298510008f, 0.0303920005f, 0.0309490003f, 0.0315239988f, 0.0321180001f,
    0.0327310003f, 0.0333640017f, 0.0340190008f, 0.0346949995f, 0.0353940018f, 0.0361169986f, 0.0368640013f, 0.0376360007f,
    0.0384350009f, 0.0392620005f, 0.0401169993f, 0.0410009995f, 0.041917f, 0.0428639986f, 0.0438439995f, 0.0448580012f,
    0.0459080003f, 0.0469940007f, 0.048117999f, 0.0492819995f, 0.0504870005f, 0.0517340004f, 0.0530240014f, 0.0543590002f,
    0.0557419993f, 0.0571720004f, 0.0586519986f, 0.0601839982f, 0.0617699996f, 0.063409999f, 0.0651070029f, 0.0668630004f,
    0.0686800033f, 0.0705590025f, 0.0725030005f, 0.0745130032f, 0.0765919983f, 0.0787419975f, 0.0809660032f, 0.0832640007f,
    0.0856409967f, 0.088097997f, 0.0906369984f, 0.0932610035f, 0.0959729999f, 0.0987749994f, 0.101669997f, 0.104661003f,
    0.107749999f, 0.110941f, 0.114235997f, 0.117638998f, 0.121151999f, 0.124778003f, 0.128520995f, 0.132385001f,
    0.136372f, 0.140486002f, 0.144730002f, 0.149109006f, 0.153624997f, 0.158282995f, 0.163085997f, 0.168037996f,
    0.173143998f, 0.178406999f, 0.183832005f, 0.189421996f, 0.195182994f, 0.201119006f, 0.207233995f, 0.213532001f,
    0.220019996f, 0.226701006f, 0.233579993f, 0.240661994f, 0.247953996f, 0.255459011f, 0.263182998f, 0.271131992f,
    0.279311001f, 0.287725002f, 0.29638201f, 0.30528599f, 0.314442992f, 0.32385999f, 0.333543003f, 0.343497992f,
    0.35373199f, 0.364252001f, 0.375063002f, 0.38617301f, 0.397588998f, 0.409318f, 0.421368003f, 0.433744997f,
    0.446456999f, 0.459511995f, 0.472916991f, 0.486681014f, 0.500811994f, 0.515317023f, 0.530206025f, 0.545485973f,
    0.561167002f, 0.577256978f, 0.59376502f, 0.610700011f, 0.628072023f, 0.645889997f, 0.664162993f, 0.682901978f,
    0.702116013f, 0.721816003f, 0.742011011f, 0.762713015f, 0.783931017f, 0.80567801f, 0.827961981f, 0.850796998f,
    0.874193013f, 0.898160994f, 0.922713995f, 0.947863996f, 0.973621011f, 1.0f, 1.0f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 468 bytes)
 * ============================================================================ */

static float s_gain_target;       /* AMP_RAM+0x000: target Gain */
static float s_gain_cur;          /* AMP_RAM+0x004: per-sample slewed Gain */
static float s_pres_target;       /* AMP_RAM+0x008: target Presence */
static float s_pres_cur;          /* AMP_RAM+0x00C: active Presence */
static float s_master_target;     /* AMP_RAM+0x010: target Master */
static float s_master_cur;        /* AMP_RAM+0x014: per-sample slewed Master */
static float s_bass_target;       /* AMP_RAM+0x018: target Bass */
static float s_bass_cur;          /* AMP_RAM+0x01C: active Bass */
static float s_mid_target;        /* AMP_RAM+0x020: target Middle */
static float s_mid_cur;           /* AMP_RAM+0x024: active Middle */
static float s_treble_target;     /* AMP_RAM+0x028: target Treble */
static float s_treble_cur;        /* AMP_RAM+0x02C: active Treble */

static float s_in_hpf_b[2];       /* AMP_RAM+0x030..0x034: 1st-order HPF b0, b1 */
static float s_in_hpf_a[2];       /* AMP_RAM+0x038..0x03C: 1st-order HPF a0, a1 */
static float s_in_hpf_x[2];       /* AMP_RAM+0x040..0x044: 1st-order HPF x[0..1] */
static float s_in_hpf_y[2];       /* AMP_RAM+0x048..0x04C: 1st-order HPF y[0..1] */

static float s_pre_eq1_b[3];      /* AMP_RAM+0x050..0x058: Bass pre-EQ b0..b2 */
static float s_pre_eq1_a[3];      /* AMP_RAM+0x05C..0x064: Bass pre-EQ a0..a2 */
static float s_pre_eq1_x[3];      /* AMP_RAM+0x068..0x070: Bass pre-EQ x[0..2] */
static float s_pre_eq1_y[3];      /* AMP_RAM+0x074..0x07C: Bass pre-EQ y[0..2] */

static float s_pre_eq2_b[3];      /* AMP_RAM+0x080..0x088: Middle pre-EQ b0..b2 */
static float s_pre_eq2_a[3];      /* AMP_RAM+0x08C..0x094: Middle pre-EQ a0..a2 */
static float s_pre_eq2_x[3];      /* AMP_RAM+0x098..0x0A0: Middle pre-EQ x[0..2] */
static float s_pre_eq2_y[3];      /* AMP_RAM+0x0A4..0x0AC: Middle pre-EQ y[0..2] */

static float s_ts_b[4];           /* AMP_RAM+0x0B0..0x0BF: 3rd-order tone stack b0..b3 */
static float s_ts_a[4];           /* AMP_RAM+0x0C0..0x0CF: 3rd-order tone stack a0..a3 */
static float s_ts_x[4];           /* AMP_RAM+0x0D0..0x0DF: 3rd-order tone stack x[0..3] */
static float s_ts_y[4];           /* AMP_RAM+0x0E0..0x0EF: 3rd-order tone stack y[0..3] */

static float s_pres_b[3];         /* AMP_RAM+0x0F0..0x0F8: Presence biquad b0..b2 */
static float s_pres_a[3];         /* AMP_RAM+0x0FC..0x104: Presence biquad a0..a2 */
static float s_pres_x[3];         /* AMP_RAM+0x108..0x110: Presence biquad x[0..2] */
static float s_pres_y[3];         /* AMP_RAM+0x114..0x11C: Presence biquad y[0..2] */

static float s_up_x[5];           /* AMP_RAM+0x120..0x130: 8x polyphase interpolation state */
static float s_dec_buf[40];       /* AMP_RAM+0x134..0x1D0: 40-tap 8x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float emperor_clean_slew(float cur, float target, float step)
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

static void emperor_clean_update_bass_coeffs(float b)
{
    s_pre_eq1_b[0] = b * 0.9282434f + 0.01278746f;
    s_pre_eq1_b[1] = b * (-1.856487f) - 0.01687715f;
    s_pre_eq1_b[2] = b * 0.9282434f + 0.004089691f;

    s_pre_eq1_a[0] = b + 0.01308201f;
    s_pre_eq1_a[1] = b * (-1.856487f) - 0.01680992f;
    s_pre_eq1_a[2] = b * 0.8564868f + 0.003862377f;
}

static void emperor_clean_update_mid_coeffs(float m)
{
    float b1 = m * (-1.873559f) - 0.5614941f;

    s_pre_eq2_b[0] = m + 0.2855689f;
    s_pre_eq2_b[1] = b1;
    s_pre_eq2_b[2] = m * 0.8735586f + 0.2770721f;

    s_pre_eq2_a[0] = m + 0.3235013f;
    s_pre_eq2_a[1] = b1;
    s_pre_eq2_a[2] = m * 0.8735586f + 0.2391396f;
}

static void emperor_clean_update_pres_coeffs(float p)
{
    s_pres_b[0] = 1.035669f - p * 0.9993705f;
    s_pres_b[1] = p * 1.998741f - 2.063216f;
    s_pres_b[2] = 1.027547f - p * 0.9993705f;

    s_pres_a[0] = p - 1.01483f;
    s_pres_a[1] = 2.020228f - p * 1.998741f;
    s_pres_a[2] = p * 0.998741f - 1.005408f;
}

/* sub_00030E00: Update 3rd-order Treble + Master tone-stack coefficients */
static void emperor_clean_update_tonestack_coeffs(void)
{
    float t   = s_treble_cur;
    float m   = s_master_cur;
    float tm  = t * m;
    float tm2 = tm * m;
    float m2  = m * m;

    s_ts_b[0] = m * 0.2695466f + tm * 261.5141f - tm2 * 179.9185f - m2 * 0.1854447f;
    s_ts_b[1] = m * 5.764486f - tm * 621.351f + tm2 * 539.7554f - m * 0.1013428f + m2 * 0.1854447f;
    s_ts_b[2] = tm * 458.1597f - m * 0.2695466f - tm2 * 539.7554f + m2 * 0.1854447f;
    s_ts_b[3] = m * 0.1013428f - tm * 98.32278f + tm2 * 179.9185f - m2 * 0.1854447f;

    s_ts_a[0] = (t * 93.64139f + m * 2.151926f + tm * 171.6311f - tm2 * 179.9185f - m2 * 2.164548f) + 1.0f;
    s_ts_a[1] = (tm2 * 539.7554f - m * 6.110897f - tm * 515.6353f - t * 109.1378f + m2 * 6.122754f) - 0.8192367f;
    s_ts_a[2] = (m * 5.764486f - t * 61.97574f + tm * 516.377f - tm2 * 539.7554f - m2 * 5.751864f) - 0.9993065f;
    s_ts_a[3] = (t * 77.47215f - m * 1.805515f - tm * 172.3729f + tm2 * 179.9185f + m2 * 1.793658f) + 0.8199302f;
}

static float emperor_clean_biquad(float x,
                                  const float b[3],
                                  const float a[3],
                                  float x_hist[3],
                                  float y_hist[3])
{
    x_hist[0] = x;
    float y = (b[0] * x_hist[0]
             + b[1] * x_hist[1]
             + b[2] * x_hist[2]
             - a[1] * y_hist[1]
             - a[2] * y_hist[2]) / a[0];
    y_hist[0] = y;

    x_hist[2] = x_hist[1];
    x_hist[1] = x_hist[0];
    y_hist[2] = y_hist[1];
    y_hist[1] = y_hist[0];
    return y;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Emperor_Clean_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = kEmperorGainTable[knob[0]];
    s_pres_cur   = 1.0f - kEmperorPresTable[knob[1]];
    s_master_cur = (float)knob[2] * kEmperorInv255;
    s_bass_cur   = C25[knob[3]];
    s_mid_cur    = A25[knob[4]];
    s_treble_cur = kEmperorTrebleTable[knob[5]];

    memset(s_in_hpf_x,  0, sizeof(s_in_hpf_x));
    memset(s_in_hpf_y,  0, sizeof(s_in_hpf_y));
    memset(s_pre_eq1_x, 0, sizeof(s_pre_eq1_x));
    memset(s_pre_eq1_y, 0, sizeof(s_pre_eq1_y));
    memset(s_pre_eq2_x, 0, sizeof(s_pre_eq2_x));
    memset(s_pre_eq2_y, 0, sizeof(s_pre_eq2_y));
    memset(s_ts_x,      0, sizeof(s_ts_x));
    memset(s_ts_y,      0, sizeof(s_ts_y));
    memset(s_pres_x,    0, sizeof(s_pres_x));
    memset(s_pres_y,    0, sizeof(s_pres_y));
    memset(s_up_x,      0, sizeof(s_up_x));
    memset(s_dec_buf,   0, sizeof(s_dec_buf));

    /* Fixed 1st-order input HPF/shelf */
    s_in_hpf_b[0] =  1.048771f;
    s_in_hpf_b[1] = -0.8439329f;
    s_in_hpf_a[0] =  1.0f;
    s_in_hpf_a[1] = -0.8927039f;

    emperor_clean_update_bass_coeffs(s_bass_cur);
    emperor_clean_update_mid_coeffs(s_mid_cur);
    emperor_clean_update_tonestack_coeffs();
    emperor_clean_update_pres_coeffs(s_pres_cur);
}

void Emperor_Clean_process(float *data,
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

    s_gain_target   = kEmperorGainTable[knob[0]];
    s_pres_target   = 1.0f - kEmperorPresTable[knob[1]];
    s_master_target = (float)knob[2] * kEmperorInv255;
    s_bass_target   = C25[knob[3]];
    s_mid_target    = A25[knob[4]];
    s_treble_target = kEmperorTrebleTable[knob[5]];

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_gain_cur   = emperor_clean_slew(s_gain_cur, s_gain_target, 0.0001f);
        s_master_cur = emperor_clean_slew(s_master_cur, s_master_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_bass_cur != s_bass_target) {
            s_bass_cur = s_bass_target;
            emperor_clean_update_bass_coeffs(s_bass_cur);
        }
        if (s_mid_cur != s_mid_target) {
            s_mid_cur = s_mid_target;
            emperor_clean_update_mid_coeffs(s_mid_cur);
        }
        if ((s_treble_cur != s_treble_target) || (s_master_cur != s_master_target)) {
            s_treble_cur = s_treble_target;
            emperor_clean_update_tonestack_coeffs();
        }
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            emperor_clean_update_pres_coeffs(s_pres_cur);
        }

        /* 1. Input gain (40.0 * gain^2) + 1st-order HPF/shelf */
        float x_in = data[i] * 40.0f * s_gain_cur * s_gain_cur;
        s_in_hpf_x[0] = x_in;
        float y_hpf = (s_in_hpf_b[0] * s_in_hpf_x[0]
                     + s_in_hpf_b[1] * s_in_hpf_x[1]
                     - s_in_hpf_a[1] * s_in_hpf_y[1]) / s_in_hpf_a[0];
        s_in_hpf_y[0] = y_hpf;
        s_in_hpf_x[1] = s_in_hpf_x[0];
        s_in_hpf_y[1] = y_hpf;

        /* 2. Bass & Middle pre-clipping EQ biquads */
        float y_eq1 = emperor_clean_biquad(y_hpf, s_pre_eq1_b, s_pre_eq1_a, s_pre_eq1_x, s_pre_eq1_y);
        float y_eq2 = emperor_clean_biquad(y_eq1, s_pre_eq2_b, s_pre_eq2_a, s_pre_eq2_x, s_pre_eq2_y);

        /* 3. 8x polyphase FIR interpolation */
        s_up_x[4] = s_up_x[3];
        s_up_x[3] = s_up_x[2];
        s_up_x[2] = s_up_x[1];
        s_up_x[1] = s_up_x[0];
        s_up_x[0] = y_eq2;

        float u[8];
        for (int k = 0; k < 8; k++) {
            u[k] = 8.0f * (numInt18K[k][0] * s_up_x[0]
                         + numInt18K[k][1] * s_up_x[1]
                         + numInt18K[k][2] * s_up_x[2]
                         + numInt18K[k][3] * s_up_x[3]
                         + numInt18K[k][4] * s_up_x[4]);
        }

        /* 4. Hyperbolic soft-clipper: f(u) = 0.1677*u / (|u| + 0.08215) */
        float c[8];
        for (int k = 0; k < 8; k++) {
            c[k] = (u[k] * 0.1677f) / (fabsf(u[k]) + 0.08215f);
        }

        /* 5. 40-tap symmetric linear-phase 8x decimation FIR (numDec18K) */
        memmove(&s_dec_buf[8], &s_dec_buf[0], 32 * sizeof(float));
        for (int k = 0; k < 8; k++) {
            s_dec_buf[7 - k] = c[k];
        }

        float y_dec = 0.0f;
        for (int k = 0; k < 20; k++) {
            y_dec += (s_dec_buf[k] + s_dec_buf[39 - k]) * numDec18K[k];
        }

        /* 6. 3rd-order Treble & Master tone stack IIR */
        s_ts_x[0] = y_dec;
        float y_ts = (s_ts_b[0] * s_ts_x[0]
                    + s_ts_b[1] * s_ts_x[1]
                    + s_ts_b[2] * s_ts_x[2]
                    + s_ts_b[3] * s_ts_x[3]
                    - s_ts_a[1] * s_ts_y[1]
                    - s_ts_a[2] * s_ts_y[2]
                    - s_ts_a[3] * s_ts_y[3]) / s_ts_a[0];
        s_ts_y[0] = y_ts;

        s_ts_x[3] = s_ts_x[2];
        s_ts_x[2] = s_ts_x[1];
        s_ts_x[1] = s_ts_x[0];
        s_ts_y[3] = s_ts_y[2];
        s_ts_y[2] = s_ts_y[1];
        s_ts_y[1] = y_ts;

        /* 7. Presence biquad & Master output level */
        float y_pres = emperor_clean_biquad(y_ts, s_pres_b, s_pres_a, s_pres_x, s_pres_y);
        float out    = y_pres * s_master_cur * 30.0f;

        data[i]     = out;
        data[i + 1] = out;
    }
}
