/*
 * Ampero Mini DSP Effect Plugin (Decompiled): AC Sim (internal: AcSim)
 * Primary slot: FX3_MOD[18] (size 7460B)
 *   ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: 0x80800000 (unused)
 *   init: 0x00040559 | process: 0x000407AD
 * Alternate slots:
 *   FX1[7]      (ITCM=0x00023800, DTCM=0x20016C00, SDRAM=0x80780000, init=0x00023959, proc=0x00023BAD, 7460B)
 *   FX2_DRV[23] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x00029D59, proc=0x00029FAD, 7460B)
 */

#include "../decompiled_effect_common.h"

typedef struct {
    float x[2];
    float y[2];
} AcIir1State;

typedef struct {
    float x[3];
    float y[3];
} AcIir2State;

typedef struct {
    float x[4];
    float y[4];
} AcIir3State;

/* kVolTable @ PLUGIN+0x1058 (0x00041458) */
static const float kVolTable[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.00200799992f, 0.00401599985f, 0.00602399977f,
    0.00803199969f, 0.0100400001f, 0.0120479995f, 0.0140559999f, 0.0160639994f, 0.0180719998f, 0.0200800002f, 0.0220880006f,
    0.0240959991f, 0.0261039995f, 0.0281119999f, 0.0301200002f, 0.0321290009f, 0.0341369994f, 0.0361450016f, 0.0381530002f,
    0.0401609987f, 0.042169001f, 0.0441769995f, 0.0461850017f, 0.0481930003f, 0.0502009988f, 0.052209001f, 0.0542169996f,
    0.0562250018f, 0.0582330003f, 0.0602409989f, 0.0622490011f, 0.0642570034f, 0.0662650019f, 0.0682730004f, 0.0702809989f,
    0.0722900033f, 0.0742980018f, 0.0763060004f, 0.0783139989f, 0.0803219974f, 0.0823300034f, 0.0843390003f, 0.0863469988f,
    0.0883549973f, 0.0903630033f, 0.0923720002f, 0.0943799987f, 0.0963890031f, 0.0983970016f, 0.100405999f, 0.102413997f,
    0.104423001f, 0.106431998f, 0.108441003f, 0.110449001f, 0.112458996f, 0.114468001f, 0.116476998f, 0.118486002f,
    0.120495997f, 0.122506f, 0.124516003f, 0.126525998f, 0.128536001f, 0.130547002f, 0.132558003f, 0.134569004f,
    0.136580005f, 0.138592005f, 0.140604004f, 0.142616004f, 0.144629002f, 0.146641999f, 0.148655996f, 0.150670007f,
    0.152684003f, 0.154699996f, 0.156715006f, 0.158731997f, 0.160749003f, 0.162765995f, 0.164784998f, 0.166804001f,
    0.168824002f, 0.170845002f, 0.172867f, 0.174888998f, 0.176912993f, 0.178938001f, 0.180965006f, 0.182991996f,
    0.185020998f, 0.187050998f, 0.189082995f, 0.191116005f, 0.193150997f, 0.195188001f, 0.197226003f, 0.199266002f,
    0.201308995f, 0.203353003f, 0.205400005f, 0.207449004f, 0.209500998f, 0.211555004f, 0.213611007f, 0.215671003f,
    0.217733994f, 0.219799995f, 0.221869007f, 0.223940998f, 0.226016998f, 0.228097007f, 0.230180994f, 0.232268006f,
    0.234359995f, 0.236457005f, 0.238557994f, 0.240664005f, 0.242774993f, 0.244892001f, 0.247013003f, 0.249140993f,
    0.251275003f, 0.253414005f, 0.255560994f, 0.257714003f, 0.259873986f, 0.262041003f, 0.264216006f, 0.266398996f,
    0.268590003f, 0.270790011f, 0.272998005f, 0.275215f, 0.277442008f, 0.279679f, 0.28192699f, 0.284184009f,
    0.286453009f, 0.288733006f, 0.291025996f, 0.293330014f, 0.295646995f, 0.297977f, 0.300321013f, 0.302679002f,
    0.305050999f, 0.307438999f, 0.30984199f, 0.312260985f, 0.314696997f, 0.317149997f, 0.319620997f, 0.322109997f,
    0.324618995f, 0.327147007f, 0.329694986f, 0.332264006f, 0.33485499f, 0.337467998f, 0.340104014f, 0.342763007f,
    0.345447004f, 0.348156005f, 0.350892007f, 0.353653997f, 0.356442988f, 0.359261006f, 0.362107992f, 0.364986002f,
    0.367893994f, 0.370833993f, 0.373807997f, 0.376814991f, 0.379857004f, 0.382934988f, 0.386049002f, 0.389201999f,
    0.392394006f, 0.395626009f, 0.398898989f, 0.402213991f, 0.40557301f, 0.408977002f, 0.412427008f, 0.415924013f,
    0.419470012f, 0.423065007f, 0.426712006f, 0.430411011f, 0.434163988f, 0.437972993f, 0.44183901f, 0.445762008f,
    0.449746013f, 0.453790992f, 0.457899004f, 0.462072015f, 0.466311008f, 0.47061801f, 0.474994987f, 0.479443014f,
    0.483963996f, 0.488559991f, 0.493232995f, 0.497985005f, 0.502817988f, 0.507732987f, 0.512732983f, 0.517818987f,
    0.522994995f, 0.528261006f, 0.53362f, 0.539075017f, 0.544627011f, 0.550279021f, 0.556034029f, 0.561891973f,
    0.567857981f, 0.573933005f, 0.580120027f, 0.586422026f, 0.592841029f, 0.599379003f, 0.606040001f, 0.61282599f,
    0.619740009f, 0.62678498f, 0.633962989f, 0.641278028f, 0.64873302f, 0.656331003f, 0.664074004f, 0.671966016f,
    0.680010974f, 0.688211024f, 0.696569026f, 0.705089986f, 0.713775992f, 0.722631991f, 0.731660008f, 0.740863979f,
    0.750248015f, 0.759815991f, 0.769571006f, 0.779518008f, 0.789659023f, 0.800000012f, 0.800000012f, 0.800000012f
};

/* kTopTable @ PLUGIN+0x1458 (0x00041858) */
static const float kTopTable[256] = {
    0.0f, 0.0023719999f, 0.00474300003f, 0.00711499993f, 0.00948600005f, 0.0118580004f, 0.0142289996f, 0.016601f,
    0.0189720001f, 0.0213440005f, 0.0237150006f, 0.0260869991f, 0.0284579992f, 0.0308299996f, 0.033202f, 0.0355729982f,
    0.0379449986f, 0.0403160006f, 0.0426880009f, 0.0450589992f, 0.0474309996f, 0.0498020016f, 0.0521739982f, 0.0545450002f,
    0.0569170006f, 0.0592890009f, 0.0616599992f, 0.0640320033f, 0.0664030015f, 0.0687749982f, 0.0711459965f, 0.0735180005f,
    0.0758899972f, 0.0782610029f, 0.0806329995f, 0.0830039978f, 0.0853760019f, 0.0877479985f, 0.0901189968f, 0.0924910009f,
    0.0948629975f, 0.0972340032f, 0.0996059999f, 0.101977997f, 0.104350001f, 0.106721997f, 0.109094001f, 0.111465998f,
    0.113838002f, 0.116209999f, 0.118582003f, 0.120953999f, 0.123326004f, 0.125698999f, 0.128070995f, 0.130444005f,
    0.132817f, 0.135189995f, 0.137563005f, 0.139936f, 0.142308995f, 0.144683003f, 0.147056997f, 0.149431005f,
    0.151804999f, 0.154180005f, 0.156554997f, 0.158930004f, 0.161304995f, 0.163681f, 0.166058004f, 0.168433994f,
    0.170810997f, 0.173188999f, 0.175567001f, 0.177946001f, 0.180325001f, 0.182705f, 0.185085997f, 0.187468007f,
    0.189850003f, 0.192232996f, 0.194617003f, 0.197001994f, 0.199386999f, 0.201774001f, 0.204162002f, 0.206551999f,
    0.208941996f, 0.211334005f, 0.213726997f, 0.216122001f, 0.218518004f, 0.220916003f, 0.223315999f, 0.225716993f,
    0.228120998f, 0.230526999f, 0.232933998f, 0.235345006f, 0.237756997f, 0.240171999f, 0.242589995f, 0.245010003f,
    0.247434005f, 0.249860004f, 0.25229001f, 0.254723012f, 0.257160008f, 0.259600013f, 0.262044013f, 0.264492989f,
    0.266945004f, 0.269401997f, 0.271863997f, 0.274331003f, 0.276802987f, 0.279280007f, 0.281762004f, 0.284251004f,
    0.286745012f, 0.289245993f, 0.291752994f, 0.294266999f, 0.29678899f, 0.299317002f, 0.301854014f, 0.304398f,
    0.306950986f, 0.309513003f, 0.312083006f, 0.314662993f, 0.317252994f, 0.319853008f, 0.322463006f, 0.325085014f,
    0.32771799f, 0.330361992f, 0.333018988f, 0.335687995f, 0.338371009f, 0.341066986f, 0.343777001f, 0.346502006f,
    0.349242002f, 0.351998001f, 0.354770005f, 0.357558995f, 0.360365003f, 0.363189012f, 0.366032004f, 0.368894011f,
    0.371775001f, 0.374677986f, 0.377600998f, 0.380546987f, 0.383515f, 0.386507004f, 0.389521986f, 0.392562985f,
    0.395630002f, 0.398721993f, 0.401843011f, 0.404991001f, 0.408169001f, 0.411377013f, 0.414615989f, 0.417885989f,
    0.421189994f, 0.424526989f, 0.427899987f, 0.431308001f, 0.434753001f, 0.438237011f, 0.44175899f, 0.44532299f,
    0.448926985f, 0.452574998f, 0.456265986f, 0.460002989f, 0.463786006f, 0.467617005f, 0.471496999f, 0.475427985f,
    0.479409993f, 0.483446985f, 0.48753801f, 0.491685003f, 0.495889992f, 0.500154972f, 0.504481018f, 0.508868992f,
    0.513321996f, 0.517840981f, 0.522427976f, 0.527083993f, 0.531812012f, 0.536612988f, 0.541489005f, 0.546441972f,
    0.551473975f, 0.556587994f, 0.561784029f, 0.567065001f, 0.572434008f, 0.577892005f, 0.583441973f, 0.589085996f,
    0.594825983f, 0.600664973f, 0.60660398f, 0.612646997f, 0.618795991f, 0.625052989f, 0.631421983f, 0.637903988f,
    0.644501984f, 0.65121901f, 0.658059001f, 0.665023029f, 0.672114015f, 0.679336011f, 0.686690986f, 0.694182992f,
    0.701815009f, 0.709589005f, 0.717509985f, 0.725579023f, 0.733802021f, 0.74217999f, 0.750717998f, 0.759419024f,
    0.76828599f, 0.777323008f, 0.786535025f, 0.795924008f, 0.80549401f, 0.815249979f, 0.825195014f, 0.835334003f,
    0.845669985f, 0.856208026f, 0.866950989f, 0.877905011f, 0.889073014f, 0.900460005f, 0.91207099f, 0.923910022f,
    0.935980976f, 0.94828999f, 0.960842013f, 0.973640978f, 0.986692011f, 1.0f, 1.0f, 1.0f
};

/* kBodyTable @ PLUGIN+0x1858 (0x00041C58) */
static const float kBodyTable[256] = {
    0.0500000007f, 0.0500000007f, 0.0500000007f, 0.0511949994f, 0.0523900017f, 0.0535859987f, 0.0547810011f, 0.0559759997f,
    0.0571709983f, 0.058366999f, 0.0595620014f, 0.060757f, 0.0619519986f, 0.063147001f, 0.064342998f, 0.0655379966f,
    0.0667330027f, 0.0679280013f, 0.0691239983f, 0.0703189969f, 0.071514003f, 0.0727090016f, 0.0739040002f, 0.0750999972f,
    0.0762950033f, 0.0774900019f, 0.0786850005f, 0.0798809975f, 0.0810760036f, 0.0822710022f, 0.0834660009f, 0.0846609995f,
    0.0858569965f, 0.0870520025f, 0.0882470012f, 0.0894419998f, 0.0906379968f, 0.0918330029f, 0.0930280015f, 0.0942230001f,
    0.0954189971f, 0.0966140032f, 0.0978090018f, 0.0990049988f, 0.100199997f, 0.101396002f, 0.102591f, 0.103785999f,
    0.104982004f, 0.106177002f, 0.107372999f, 0.108567998f, 0.109764002f, 0.110959999f, 0.112154998f, 0.113351002f,
    0.114546999f, 0.115742996f, 0.116939001f, 0.118134998f, 0.119331002f, 0.120527998f, 0.121724002f, 0.122920997f,
    0.124118f, 0.125313997f, 0.126510993f, 0.127709001f, 0.128905997f, 0.130104005f, 0.131301999f, 0.132499993f,
    0.133698002f, 0.134896994f, 0.136096001f, 0.137294993f, 0.138494f, 0.139694005f, 0.140894994f, 0.142095998f,
    0.143297002f, 0.144498006f, 0.145701006f, 0.146904007f, 0.148107007f, 0.149311006f, 0.150515005f, 0.151721001f,
    0.152926996f, 0.154134005f, 0.155340999f, 0.156550005f, 0.157758996f, 0.158969998f, 0.160181001f, 0.161394f,
    0.162607998f, 0.163822994f, 0.165039003f, 0.166256994f, 0.167475998f, 0.168696001f, 0.169918999f, 0.171141997f,
    0.172368005f, 0.173594996f, 0.174824998f, 0.176055998f, 0.177289993f, 0.178525001f, 0.179764003f, 0.181004003f,
    0.182246998f, 0.183493003f, 0.184742004f, 0.185993001f, 0.187248006f, 0.188504994f, 0.189767003f, 0.191030994f,
    0.192300007f, 0.193572f, 0.194848001f, 0.196127996f, 0.197412997f, 0.198701993f, 0.199994996f, 0.201294005f,
    0.202598006f, 0.203906998f, 0.205220997f, 0.206542f, 0.207867995f, 0.209199995f, 0.210538998f, 0.211885005f,
    0.213237002f, 0.214597002f, 0.215964004f, 0.217338994f, 0.218722001f, 0.220112994f, 0.221513003f, 0.222920999f,
    0.224340007f, 0.225767002f, 0.227204993f, 0.228652999f, 0.230112001f, 0.231582001f, 0.233062997f, 0.234556004f,
    0.236061007f, 0.237579003f, 0.239109993f, 0.240655005f, 0.242212996f, 0.243786007f, 0.245373994f, 0.246977001f,
    0.248595998f, 0.250232011f, 0.251884013f, 0.253553987f, 0.25524199f, 0.256949008f, 0.258675009f, 0.260419995f,
    0.262185991f, 0.263972998f, 0.265781999f, 0.26761201f, 0.269466013f, 0.271344006f, 0.273245007f, 0.275171995f,
    0.277125001f, 0.279103994f, 0.281111002f, 0.283145994f, 0.285210013f, 0.287303001f, 0.289427012f, 0.291583002f,
    0.293770999f, 0.295991987f, 0.298247993f, 0.300538003f, 0.302864999f, 0.305229008f, 0.307630986f, 0.310072005f,
    0.312552989f, 0.315075994f, 0.31764099f, 0.320248991f, 0.322901994f, 0.325601012f, 0.328346014f, 0.331140012f,
    0.333983988f, 0.336878002f, 0.339823991f, 0.342822999f, 0.345876992f, 0.348987013f, 0.352155f, 0.355381012f,
    0.358668f, 0.362017006f, 0.365429014f, 0.368905008f, 0.372449011f, 0.376060009f, 0.379741013f, 0.383493006f,
    0.387318999f, 0.39121899f, 0.395195007f, 0.399250001f, 0.403385997f, 0.407602996f, 0.411904007f, 0.416290998f,
    0.420765996f, 0.425330997f, 0.429987997f, 0.43473801f, 0.439585f, 0.44453001f, 0.449575007f, 0.454723001f,
    0.459975988f, 0.465337008f, 0.470806003f, 0.476388007f, 0.48208499f, 0.487897992f, 0.493829995f, 0.499884993f,
    0.506063998f, 0.51236999f, 0.518806994f, 0.525376022f, 0.532079995f, 0.538923025f, 0.545907021f, 0.553035021f,
    0.560310006f, 0.567735016f, 0.575313985f, 0.583048999f, 0.590942979f, 0.598999977f, 0.598999977f, 0.598999977f
};

/*
 * DTCM state layout (FX3_MOD_RAM base 0x2001E000, 604 bytes):
 *   +0x00 s_modeFadingOut (uint8_t mode crossfade-out active flag)
 *   +0x04 s_targetBody    (kBodyTable[knob[0]])
 *   +0x08 s_curBody       (slewed Body 0.05..0.599)
 *   +0x0C s_targetTop     (kTopTable[knob[1]])
 *   +0x10 s_curTop        (slewed Top 0.0..1.0)
 *   +0x14 s_targetVol     (kVolTable[knob[2]])
 *   +0x18 s_curVol        (stored Volume 0.0..0.8)
 *   +0x1C s_targetMode    (target Mode 0..3)
 *   +0x20 s_curMode       (active Mode 0..3)
 *   +0x24 s_fadeOutGain   (mode transition fade-out gain 1->0)
 *   +0x28 s_fadeInGain    (mode transition fade-in gain 0->1)
 *   +0x2C..+0x25B         (IIR1/IIR2/IIR3 filter delay states)
 */
static uint8_t     s_modeFadingOut;
static float       s_targetBody;
static float       s_curBody;
static float       s_targetTop;
static float       s_curTop;
static float       s_targetVol;
static float       s_curVol;
static float       s_targetMode;
static float       s_curMode;
static float       s_fadeOutGain;
static float       s_fadeInGain;

static AcIir1State s_branch2M01;   /* +0x02C */
static AcIir1State s_branch2M2;    /* +0x03C */
static AcIir1State s_branch2M3;    /* +0x04C */
static AcIir1State s_branch4M01;   /* +0x05C */
static AcIir1State s_branch4M2;    /* +0x06C */
static AcIir1State s_branch4M3;    /* +0x07C */
static AcIir1State s_branch5Lpf012;/* +0x08C */
static AcIir1State s_branch5Lpf3;  /* +0x09C */

static AcIir2State s_pre1;         /* +0x0AC */
static AcIir3State s_pre2M2;       /* +0x0C4 */
static AcIir3State s_pre2M013;     /* +0x0E4 */
static AcIir2State s_branch1M0;    /* +0x104 */
static AcIir2State s_branch1M1;    /* +0x11C */
static AcIir2State s_branch1M2;    /* +0x134 */
static AcIir2State s_branch1M3;    /* +0x14C */
static AcIir3State s_bodyStageA;   /* +0x164 */
static AcIir2State s_bodyStageB;   /* +0x184 */
static AcIir2State s_branch3M0;    /* +0x19C */
static AcIir2State s_branch3M13;   /* +0x1B4 */
static AcIir2State s_branch3M2;    /* +0x1CC */
static AcIir2State s_branch5BpfM1; /* +0x1E4 */
static AcIir2State s_branch5BpfM023;/* +0x1FC */
static AcIir2State s_topShape;     /* +0x214 */
static AcIir2State s_bodyShape1;   /* +0x22C */
static AcIir2State s_bodyShape2;   /* +0x244 */

static float ac_sim_slew(float current, float target, float step)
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

static float ac_sim_iir1(AcIir1State *st, float in, float b0, float b1, float a1)
{
    st->x[0] = in;
    float y = st->x[0] * b0 + st->x[1] * b1 - st->y[1] * a1;
    st->y[0] = y;
    st->x[1] = st->x[0];
    st->y[1] = y;
    return y;
}

static float ac_sim_iir2(AcIir2State *st,
                         float in,
                         float b0, float b1, float b2,
                         float a1, float a2)
{
    st->x[0] = in;
    float y = st->x[0] * b0 + st->x[1] * b1 + st->x[2] * b2
            - st->y[1] * a1 - st->y[2] * a2;
    st->y[0] = y;
    st->x[2] = st->x[1];
    st->x[1] = st->x[0];
    st->y[2] = st->y[1];
    st->y[1] = y;
    return y;
}

static float ac_sim_iir3(AcIir3State *st,
                         float in,
                         float b0, float b1, float b2, float b3,
                         float a1, float a2, float a3)
{
    st->x[0] = in;
    float y = st->x[0] * b0 + st->x[1] * b1 + st->x[2] * b2 + st->x[3] * b3
            - st->y[1] * a1 - st->y[2] * a2 - st->y[3] * a3;
    st->y[0] = y;
    st->x[3] = st->x[2];
    st->x[2] = st->x[1];
    st->x[1] = st->x[0];
    st->y[3] = st->y[2];
    st->y[2] = st->y[1];
    st->y[1] = y;
    return y;
}

void AC_Sim_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_curBody = kBodyTable[knob[0]];
    s_curTop  = kTopTable[knob[1]];
    s_curVol  = kVolTable[knob[2]];

    switch (knob[3]) {
        case 0: s_curMode = 0.0f; break;
        case 1: s_curMode = 1.0f; break;
        case 2: s_curMode = 2.0f; break;
        case 4: s_curMode = 3.0f; break;
        default: break;
    }

    s_modeFadingOut = 0;

    memset(&s_branch2M01,    0, sizeof(s_branch2M01));
    memset(&s_branch2M2,     0, sizeof(s_branch2M2));
    memset(&s_branch2M3,     0, sizeof(s_branch2M3));
    memset(&s_branch4M01,    0, sizeof(s_branch4M01));
    memset(&s_branch4M2,     0, sizeof(s_branch4M2));
    memset(&s_branch4M3,     0, sizeof(s_branch4M3));
    memset(&s_branch5Lpf012, 0, sizeof(s_branch5Lpf012));
    memset(&s_branch5Lpf3,   0, sizeof(s_branch5Lpf3));

    memset(&s_pre1,          0, sizeof(s_pre1));
    memset(&s_pre2M2,        0, sizeof(s_pre2M2));
    memset(&s_pre2M013,      0, sizeof(s_pre2M013));
    memset(&s_branch1M0,     0, sizeof(s_branch1M0));
    memset(&s_branch1M1,     0, sizeof(s_branch1M1));
    memset(&s_branch1M2,     0, sizeof(s_branch1M2));
    memset(&s_branch1M3,     0, sizeof(s_branch1M3));
    memset(&s_bodyStageA,    0, sizeof(s_bodyStageA));
    memset(&s_bodyStageB,    0, sizeof(s_bodyStageB));
    memset(&s_branch3M0,     0, sizeof(s_branch3M0));
    memset(&s_branch3M13,    0, sizeof(s_branch3M13));
    memset(&s_branch3M2,     0, sizeof(s_branch3M2));
    memset(&s_branch5BpfM1,  0, sizeof(s_branch5BpfM1));
    memset(&s_branch5BpfM023,0, sizeof(s_branch5BpfM023));
    memset(&s_topShape,      0, sizeof(s_topShape));
    memset(&s_bodyShape1,    0, sizeof(s_bodyShape1));
    memset(&s_bodyShape2,    0, sizeof(s_bodyShape2));

    s_fadeOutGain = 1.0f;
    s_fadeInGain  = 1.0f;
}

void AC_Sim_process(float *data,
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

    s_targetBody = kBodyTable[knob[0]];
    s_targetTop  = kTopTable[knob[1]];
    s_targetVol  = kVolTable[knob[2]];

    if ((int16_t)frameSize <= 0) {
        return;
    }

    uint8_t fadingOut = s_modeFadingOut;
    float   curTop    = s_curTop;
    float   curMode   = s_curMode;
    float   fadeOut   = s_fadeOutGain;
    float   fadeIn    = s_fadeInGain;
    float   targetMode= s_targetMode;
    float   curBody   = s_curBody;
    float   curVol    = s_curVol;

    const float kSlewStep = 0.0005f;

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float inL = data[i];

        curBody = ac_sim_slew(curBody, s_targetBody, kSlewStep);
        curTop  = ac_sim_slew(curTop,  s_targetTop,  kSlewStep);

        switch (knob[3]) {
            case 0: targetMode = 0.0f; break;
            case 1: targetMode = 1.0f; break;
            case 2: targetMode = 2.0f; break;
            case 3: targetMode = 3.0f; break;
            default: break;
        }

        /* Clickless mode transition crossfade (2000 samples out + 2000 samples in) */
        float scaledIn;
        if (curMode == targetMode) {
            scaledIn  = inL * fadeIn;
            fadeIn   += kSlewStep;
            fadingOut = 0;
            if (fadeIn > 1.0f) {
                fadeIn = 1.0f;
            }
        } else {
            scaledIn  = inL * fadeOut;
            fadeOut  -= kSlewStep;
            fadingOut = 1;
            if (fadeOut < 0.0f) {
                fadeIn    = 0.0f;
                fadingOut = 0;
                fadeOut   = 1.0f;
                curMode   = targetMode;
            }
        }

        /* Pre-emphasis HPF Stage 1 (common) & Stage 2 (Mode 2 vs Modes 0/1/3) */
        float pre1Out = ac_sim_iir2(&s_pre1, scaledIn,
                                    -5.361471f, 10.72294f, -5.361471f,
                                    -0.7898341f, 0.3547541f);

        float pre2Out;
        if (curMode == 2.0f) {
            pre2Out = ac_sim_iir3(&s_pre2M2, pre1Out,
                                  0.4971324f, -1.491397f, 1.491397f, -0.4971324f,
                                  -1.565557f, 1.082933f, -0.3285691f);
        } else {
            pre2Out = ac_sim_iir3(&s_pre2M013, pre1Out,
                                  0.3914735f, -1.17442f, 1.17442f, -0.3914735f,
                                  -1.216605f, 0.690605f, -0.224578f);
        }

        /* Branch 1: Mid/Top presence resonator */
        float branch1Out;
        if (curMode == 0.0f) {
            branch1Out = ac_sim_iir2(&s_branch1M0, scaledIn,
                                     -0.04790135f, 0.0f, 0.04790135f,
                                     -1.852043f, 0.8902225f);
        } else if (curMode == 1.0f) {
            branch1Out = ac_sim_iir2(&s_branch1M1, scaledIn,
                                     -0.0581702f, 0.0f, 0.0581702f,
                                     -1.870348f, 0.889604f);
        } else if (curMode == 2.0f) {
            branch1Out = ac_sim_iir2(&s_branch1M2, scaledIn,
                                     -0.05730538f, 0.0f, 0.05730538f,
                                     -1.816505f, 0.890972f);
        } else {
            branch1Out = ac_sim_iir2(&s_branch1M3, scaledIn,
                                     -0.03262266f, 0.0f, 0.03262266f,
                                     -1.769885f, 0.8921565f);
        }

        /* Common Body Stage A (3rd-order LPF) & Stage B (2nd-order formant BPF) */
        float stageAOut = ac_sim_iir3(&s_bodyStageA, scaledIn,
                                      9.37884e-05f, 0.0002813652f, 0.0002813652f, 9.37884e-05f,
                                      -2.716057f, 2.449585f, -0.732778f);

        float stageBOut = ac_sim_iir2(&s_bodyStageB, stageAOut,
                                      -0.02302086f, 0.0f, 0.02302086f,
                                      -1.973908f, 0.9792342f);

        /* Branch 2: Stage B post-LPF */
        float branch2Out;
        if (curMode == 0.0f || curMode == 1.0f) {
            branch2Out = ac_sim_iir1(&s_branch2M01, stageBOut,
                                     0.03413023f, 0.03413023f, -0.9218988f);
        } else if (curMode == 2.0f) {
            branch2Out = ac_sim_iir1(&s_branch2M2, stageBOut,
                                     0.02843339f, 0.02843339f, -0.9331765f);
        } else {
            branch2Out = ac_sim_iir1(&s_branch2M3, stageBOut,
                                     0.01079362f, 0.01079362f, -0.9683006f);
        }

        /* Branch 3: Second body formant BPF */
        float branch3Out;
        if (curMode == 0.0f) {
            branch3Out = ac_sim_iir2(&s_branch3M0, stageAOut,
                                     -0.01090269f, 0.0f, 0.01090269f,
                                     -1.987036f, 0.9883105f);
        } else if (curMode == 1.0f || curMode == 3.0f) {
            branch3Out = ac_sim_iir2(&s_branch3M13, stageAOut,
                                     -0.01090482f, 0.0f, 0.01090482f,
                                     -1.98774f, 0.9882919f);
        } else {
            branch3Out = ac_sim_iir2(&s_branch3M2, stageAOut,
                                     -0.01088975f, 0.0f, 0.01088975f,
                                     -1.987453f, 0.9883134f);
        }

        /* Branch 4: Branch 3 post-LPF */
        float branch4Out;
        if (curMode == 0.0f || curMode == 1.0f) {
            branch4Out = ac_sim_iir1(&s_branch4M01, branch3Out,
                                     0.03413023f, 0.03413023f, -0.9218988f);
        } else if (curMode == 2.0f) {
            branch4Out = ac_sim_iir1(&s_branch4M2, branch3Out,
                                     0.04114696f, 0.04114696f, -0.9079486f);
        } else {
            branch4Out = ac_sim_iir1(&s_branch4M3, branch3Out,
                                     0.01575923f, 0.01575923f, -0.9584189f);
        }

        /* Branch 5: Third body formant BPF + post-LPF */
        float branch5BpfOut;
        if (curMode == 1.0f) {
            branch5BpfOut = ac_sim_iir2(&s_branch5BpfM1, stageAOut,
                                        -0.00516975f, 0.0f, 0.00516975f,
                                        -1.994475f, 0.9946126f);
        } else {
            branch5BpfOut = ac_sim_iir2(&s_branch5BpfM023, stageAOut,
                                        -0.005191252f, 0.0f, 0.005191252f,
                                        -1.994361f, 0.9946076f);
        }

        float branch5Out;
        if (curMode == 3.0f) {
            branch5Out = ac_sim_iir1(&s_branch5Lpf3, branch5BpfOut,
                                     0.005101f, 0.005101f, -0.979596f);
        } else {
            branch5Out = ac_sim_iir1(&s_branch5Lpf012, branch5BpfOut,
                                     0.06773515f, 0.06773515f, -0.8549569f);
        }

        /* Top-end scaling & output shaping */
        float topScaled;
        if (curMode == 3.0f) {
            topScaled = (0.1f + curTop * 1.076924f) * pre2Out;
        } else {
            topScaled = (0.292304f + curTop * 0.88462f) * pre2Out;
        }

        float topOut = ac_sim_iir2(&s_topShape, topScaled,
                                   -3.089245f, 0.0f, 3.089245f,
                                   -0.1678809f, -0.05377571f);

        float branch1Scaled = (1.0f - curTop * 0.8f) * 1.315328f * branch1Out;
        float body1Out = ac_sim_iir2(&s_bodyShape1, branch1Scaled,
                                     -0.9759852f, 0.0f, 0.9759852f,
                                     -0.7397186f, -0.1485078f);

        float bodySum    = branch2Out + branch4Out + branch5Out;
        float bodyScaled = bodySum * (9.999e-05f + curBody * 0.9999f);
        float body2Out   = ac_sim_iir2(&s_bodyShape2, bodyScaled,
                                       -6.973315f, 0.0f, 6.973315f,
                                       -0.8351454f, -0.1622192f);

        curVol = s_targetVol;
        float out = (topOut + body1Out + body2Out) * curVol;

        data[i]     = out;
        data[i + 1] = out;
    }

    s_fadeOutGain   = fadeOut;
    s_fadeInGain    = fadeIn;
    s_modeFadingOut = fadingOut;
    s_curMode       = curMode;
    s_targetMode    = targetMode;
    s_curBody       = curBody;
    s_curTop        = curTop;
    s_curVol        = curVol;
}
