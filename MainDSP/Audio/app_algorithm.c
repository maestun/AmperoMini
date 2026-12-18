/*
 * 装载效果算法，按预设顺序处理音频并应用全局均衡。
 * Loads effect algorithms, processes audio in preset order and applies global equalization.
 */

#include "app.h"
#include "audio_pendsv.h"
#include "cabinet_ir.h"
#include "nam_a2_engine.h"
#include "ThirdParty/Zoom/MS-70CDR/StonePha/stone_pha.h"
#include "ThirdParty/Custom/PolyWhammy/poly_whammy.h"
#include "ThirdParty/Strymon/BigSky/sky_cloud.h"
#include "ThirdParty/Strymon/BigSky/sky_banks.h"
#include "ext_slots.h"
#include "NativeFX/native_arena.h"
#include "NativeFX/native_fx_registry.h"
#include "namClo.c"

#define ALGOR_FUNC_LOADADDR1     0x000B2000
#define ALGOR_FUNC_LOADADDR2     0x000B3000
#define ALGOR_FUNC_LOADADDR3     0x000B4000
#define ALGOR_FUNC_LOADADDR4     0x000B6000
#define ALGOR_FUNC_LOADADDR5     0x000B7000
#define ALGOR_FUNC_LOADADDR6     0x000B8000
#define ALGOR_FUNC_LOADADDR7     0x000BA000
#define ALGOR_FUNC_LOADADDR8     0x000BC000
#define ALGOR_FUNC_LOADADDR9     0x000C0000

#define PACK_DATA_NUM 256
#define ALL_ALGOR_CODE_LEN (0x200000)

#define ALGORITHM_TEST 0

uint8_t preset_cmd_flag;
uint8_t preset_force_flag;

float old_algor_vol = 0.f;

static const uint32_t algor_load_addr[9] = { ALGOR_FUNC_LOADADDR1,
                                             ALGOR_FUNC_LOADADDR2,
                                             ALGOR_FUNC_LOADADDR3,
                                             ALGOR_FUNC_LOADADDR4,
                                             ALGOR_FUNC_LOADADDR5,
                                             ALGOR_FUNC_LOADADDR6,
                                             ALGOR_FUNC_LOADADDR7,
                                             ALGOR_FUNC_LOADADDR8,
                                             ALGOR_FUNC_LOADADDR9};

float float_audio_buff[AUDIO_FRAME_LEN];
float float_audio_buff_usb[AUDIO_FRAME_LEN];
float float_audio_buff_usb_rec[AUDIO_FRAME_LEN];

static float NR_audio_buff[AUDIO_FRAME_LEN];
static float CAB_audio_buff[AUDIO_FRAME_LEN];

static uint8_t read_algor[PACK_DATA_NUM]; 
static uint8_t read_tmp[16];  

static uint32_t check_sum1 = 0;
static uint32_t check_sum2 = 0;

/* Dynamic per-patch DTCM & SDRAM arenas for multi-instance native C effects */
static NativeArena_t s_native_dtcm_arena;
static NativeArena_t s_native_sdram_arena;
static uint8_t s_native_dtcm_pool[12U * 1024U] __attribute__((aligned(8)));
MP1000_SECTION_INIT(static uint8_t s_native_sdram_pool[ASTRA_POOL_BYTES], "NATIVE_FX_SDRAM");

static void dsp_rebuild_native_arenas(uint16_t legacy_cat_mask, uint8_t nam_a2_active)
{
    uint8_t c;

    NativeArenaReset(&s_native_dtcm_arena);
    NativeArenaReset(&s_native_sdram_arena);

    /* Always-available dedicated pools (guarantee native slots work even if all legacy slots are busy) */
    NativeArenaAddRegion(&s_native_dtcm_arena, s_native_dtcm_pool, sizeof(s_native_dtcm_pool), 0xFFU);
    NativeArenaAddRegion(&s_native_sdram_arena, s_native_sdram_pool, sizeof(s_native_sdram_pool), 0xFFU);

    /* Reclaim unused legacy DTCM slots (up to 53 KB across FX1..REVB) */
    for (c = 0U; c < ALGOR_MODULE_NUM; c++)
    {
        if (legacy_cat_mask & (uint16_t)(1U << c))
        {
            continue;
        }
        if ((c == ALG_AMP) && nam_a2_active)
        {
            continue; /* AMP_RAM holds NAM A2 DTCM arena when NAM A2 is active */
        }
        if (HardwareParamter.AlgorInterMemoryStartAdder[c] && HardwareParamter.AlgorInterMemorySize[c])
        {
            NativeArenaAddRegion(&s_native_dtcm_arena,
                                 HardwareParamter.AlgorInterMemoryStartAdder[c],
                                 HardwareParamter.AlgorInterMemorySize[c],
                                 c);
        }
    }

    /* Reclaim unused legacy SDRAM slots (up to 4.375 MB across FX1/FX2/AMP/DLY/REVB) */
    if (!(legacy_cat_mask & (1U << ALG_FX1)))
    {
        NativeArenaAddRegion(&s_native_sdram_arena,
                             HardwareParamter.AlgorSDRAMMemoryStartAdder[FX1_SDRAMMemory_NUM],
                             HardwareParamter.AlgorSDRAMMemorySize[FX1_SDRAMMemory_NUM],
                             ALG_FX1);
    }
    if (!(legacy_cat_mask & (1U << ALG_FX2)))
    {
        NativeArenaAddRegion(&s_native_sdram_arena,
                             HardwareParamter.AlgorSDRAMMemoryStartAdder[FX2_DRV_SDRAMMemory_NUM],
                             HardwareParamter.AlgorSDRAMMemorySize[FX2_DRV_SDRAMMemory_NUM],
                             ALG_FX2);
    }
    if (!(legacy_cat_mask & (1U << ALG_AMP)) && !nam_a2_active)
    {
        NativeArenaAddRegion(&s_native_sdram_arena,
                             HardwareParamter.AlgorSDRAMMemoryStartAdder[AMP_SDRAMMemory_NUM],
                             HardwareParamter.AlgorSDRAMMemorySize[AMP_SDRAMMemory_NUM],
                             ALG_AMP);
    }
    if (!(legacy_cat_mask & (1U << ALG_DLY)))
    {
        NativeArenaAddRegion(&s_native_sdram_arena,
                             HardwareParamter.AlgorSDRAMMemoryStartAdder[DLAY_LINE_SDRAMMemory_NUM],
                             HardwareParamter.AlgorSDRAMMemorySize[DLAY_LINE_SDRAMMemory_NUM],
                             ALG_DLY);
    }
    if (!(legacy_cat_mask & (1U << ALG_RVB)))
    {
        NativeArenaAddRegion(&s_native_sdram_arena,
                             HardwareParamter.AlgorSDRAMMemoryStartAdder[REVERB_SDRAMMemory_NUM],
                             HardwareParamter.AlgorSDRAMMemorySize[REVERB_SDRAMMemory_NUM],
                             ALG_RVB);
    }
}

static void dsp_run_slot(int p, float *aduio_data, uint16_t frame_size)
{
    algorithm_list_struct *s = &algorithm_list[p];
    if (s->is_native && s->native_vtable)
    {
        const EffectVTable_t *vt = (const EffectVTable_t *)s->native_vtable;
        if (vt->process)
        {
            vt->process(s->dtcm_state,
                        aduio_data,
                        frame_size,
                        s->param_val,
                        (uint8_t *)&s->bypass_type,
                        (uint8_t *)&s->off_on,
                        &_param.tap_tempo,
                        s->ext_param_val);
        }
    }
    else if (s->fun_process)
    {
        (s->fun_process)(aduio_data,
                         frame_size,
                         s->param_val,
                         (uchar *)&s->bypass_type,
                         (uchar *)&s->off_on,
                         &_param.tap_tempo,
                         s->ext_param_val);
    }
}

extern void GlobalEQInit(uint16_t *knob, uint16_t *tapTempo);
extern void GlobalEQProcess(float *data, uint16_t frameSize, uint16_t *knob, uchar *bypassType, uchar *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);

#if ALGORITHM_TEST == 1
extern void testAlgorithmInit(uint16_t *knob, uint16_t *tapTempo);
extern void testAlgorithmProcess(float *data, uint16_t frameSize, uint16_t *knob, uchar *bypassType, uchar *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);
#endif

typedef struct GainDetectorParam_
{
	float attackCoeff;
	float releaseCoeff;
} GainDetectorParam;

GainDetectorParam mGainDetector;

#define GAIN_DETECTOR_ATTACK_SECONDS				10e-3f
#define GAIN_DETECTOR_RELEASE_SECONDS			500e-3f

static __inline void gainDetection(float input, float *prevEnv, float attackCoeff, float releaseCoeff )
{
	float input_magnitude = fabsf(input);
	if (*prevEnv < input_magnitude)
	{
		*prevEnv = input_magnitude + attackCoeff * (*prevEnv - input_magnitude);
	}
	else
	{
		*prevEnv = input_magnitude + releaseCoeff * (*prevEnv - input_magnitude);
	}
}

void GainDetectorInit( int32_t sampleRate )
{		
	mGainDetector.attackCoeff   = expf(-2.1972f / (sampleRate * GAIN_DETECTOR_ATTACK_SECONDS));
	mGainDetector.releaseCoeff  = expf(-2.1972f / (sampleRate * GAIN_DETECTOR_RELEASE_SECONDS));
}

void GainDetectorProcess(float *pData, float *gain, int16_t frameSize)
{	
	for (int i=0; i<frameSize; i++)
	{
		gainDetection(pData[i], gain, mGainDetector.attackCoeff, mGainDetector.releaseCoeff );
	}
}

void int_to_float(float *float_data, int32_t *int_data, int32_t len)
{    
    for(int i = 0 ; i < len ; i++)
    {
        float_data[i] = (float)int_data[i] * RCPUNIT;
    }
}

void flaot_to_int(int32_t *int_data, float *float_data, int32_t len)
{   
    for(int i = 0 ; i < len ; i++)
    {
        int_data[i] = (int32_t)(float_data[i] * UNIT);
    }    
}

void algorithmInit(uint16_t *knob, uint16_t *tapTempo) {
  knob[10] = 0;
}
void algorithmProcess(double *data, uint16_t frameSize, uint16_t *knob, uchar *bypassType, uchar *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam) {
  int i = 0;

  for (i = 0; i < frameSize; i += 2) {
      data[i] = data[i];
      data[i + 1] = data[i + 1];
  }
}

void algorithm_list_load(void)
{
    uint8_t topology_changed = (preset_cmd_flag || preset_force_flag) ? 1U : 0U;
    uint16_t legacy_cat_mask = 0U;
    uint8_t nam_a2_active = 0U;
    uint8_t slot_changed[ALGOR_MODULE_NUM];
    uint8_t slot_is_native[ALGOR_MODULE_NUM];
    const EffectVTable_t *slot_vt[ALGOR_MODULE_NUM];
    int i;

    /* Pass 1: Detect changes, resolve category + native vtable, compute legacy occupancy */
    for (i = 0; i < ALGOR_MODULE_NUM; i++)
    {
        uint8_t cat = algorithm_list[i].tmp_slot_category;
        uint16_t alg = algorithm_list[i].tmp_algor;
        uint8_t prev_cat = algorithm_list[i].slot_category;
        uint16_t prev_alg = algorithm_list[i].algor;

        if (cat >= EXT_CAT_COUNT)
        {
            cat = (uint8_t)i;
            algorithm_list[i].tmp_slot_category = cat;
        }

        slot_changed[i] = ((cat != prev_cat) || (alg != prev_alg) ||
                           (algorithm_list[i].fun_init_addr == 0U && !algorithm_list[i].is_native) ||
                           (algorithm_list[i].is_native && algorithm_list[i].native_vtable == NULL)) ? 1U : 0U;
        if (slot_changed[i])
        {
            topology_changed = 1U;
        }

        algorithm_list[i].off_on = algorithm_list[i].tmp_off_on;
        algorithm_list[i].algor = alg;
        algorithm_list[i].slot_category = cat;
        algorithm_list[i].algor_type = cat;
        algorithm_list[i].process_sequence = algorithm_list[i].tmp_process_sequence;
        for (int j = 0; j < ALGOR_PARA_NUM; j++)
        {
            algorithm_list[i].param_val[j] = algorithm_list[i].tmp_param_val[j];
        }

        slot_vt[i] = NativeFxLookup(cat, alg);
        slot_is_native[i] = (slot_vt[i] != NULL) ? 1U : 0U;

        if (slot_is_native[i])
        {
            if ((cat == EXT_CAT_AMP) && (alg >= AMP_NATIVE_NAM_A2_BASE) && (alg < AMP_NATIVE_NAM_A2_END))
            {
                nam_a2_active = 1U;
            }
        }
        else
        {
            /* Track legacy ADSP_Algor category occupancy (max 1 per category) */
            if (!(legacy_cat_mask & (uint16_t)(1U << cat)))
            {
                legacy_cat_mask |= (uint16_t)(1U << cat);
            }
            else
            {
                /* Defensive guard: never load two legacy blobs into the same fixed address! */
                slot_vt[i] = NULL;
                slot_is_native[i] = 0U;
                algorithm_list[i].is_native = 0U;
                algorithm_list[i].native_vtable = NULL;
                algorithm_list[i].fun_init = NULL;
                algorithm_list[i].fun_process = NULL;
                algorithm_list[i].fun_init_addr = 0U;
                algorithm_list[i].fun_process_addr = 0U;
                continue;
            }
        }
    }

    if (!nam_a2_active)
    {
        nam_a2_dsp_invalidate();
    }

    /* Pass 2: If topology changed (preset switch or model/category change), rebuild dynamic arenas */
    if (topology_changed)
    {
        dsp_rebuild_native_arenas(legacy_cat_mask, nam_a2_active);
    }

    /* Pass 3: Bind and initialize each of the 9 generic slots */
    {
        uint16_t legacy_loaded_mask = 0U;
        /* Bind the largest native effect before smaller allocations fragment the arena.
         * This changes allocation order only, never the audio processing order. */
        int first = 0;
        uint32_t largest = 0;
        if (topology_changed)
        {
            for (int j = 0; j < ALGOR_MODULE_NUM; ++j)
            {
                if (slot_is_native[j] && slot_vt[j] &&
                    slot_vt[j]->sdram_bytes > largest)
                {
                    first = j;
                    largest = slot_vt[j]->sdram_bytes;
                }
            }
        }
        for (int pos = 0; pos < ALGOR_MODULE_NUM; pos++)
        {
            i = pos == 0 ? first : (pos <= first ? pos - 1 : pos);
            uint8_t cat = algorithm_list[i].slot_category;
            uint16_t alg = algorithm_list[i].algor;

            if (slot_is_native[i] && slot_vt[i])
            {
                const EffectVTable_t *vt = slot_vt[i];

                if (topology_changed || !algorithm_list[i].is_native || (algorithm_list[i].native_vtable != (const void *)vt))
                {
                    void *dtcm_ptr = NULL;
                    void *sdram_ptr = NULL;
                    uint8_t alloc_ok = 1U;

                    if (vt->dtcm_bytes > 0U)
                    {
                        dtcm_ptr = NativeArenaAlloc(&s_native_dtcm_arena, vt->dtcm_bytes, 8U);
                        if (!dtcm_ptr)
                        {
                            alloc_ok = 0U;
                        }
                    }
                    if (alloc_ok && (vt->sdram_bytes > 0U))
                    {
                        sdram_ptr = NativeArenaAlloc(&s_native_sdram_arena, vt->sdram_bytes, 8U);
                        if (!sdram_ptr)
                        {
                            alloc_ok = 0U;
                        }
                    }

                    algorithm_list[i].is_native = 1U;
                    algorithm_list[i].fun_init = NULL;
                    algorithm_list[i].fun_process = NULL;
                    algorithm_list[i].fun_init_addr = (uint32_t)vt->init;
                    algorithm_list[i].fun_process_addr = (uint32_t)vt->process;

                    if (alloc_ok)
                    {
                        algorithm_list[i].native_vtable = (const void *)vt;
                        algorithm_list[i].dtcm_state = dtcm_ptr;
                        algorithm_list[i].sdram_buf = sdram_ptr;
                        algorithm_list[i].sdram_bytes = vt->sdram_bytes;
                        if (vt->init)
                        {
                            vt->init(dtcm_ptr, sdram_ptr, vt->sdram_bytes,
                                     algorithm_list[i].param_val, (uint16_t *)&_param.tap_tempo);
                        }
                    }
                    else
                    {
                        /* Out of arena space: safely mute/bypass this slot */
                        algorithm_list[i].native_vtable = NULL;
                        algorithm_list[i].dtcm_state = NULL;
                        algorithm_list[i].sdram_buf = NULL;
                        algorithm_list[i].sdram_bytes = 0U;
                    }
                }
                else if (cat == EXT_CAT_CAB)
                {
                    /* CAB IR reload when only CAB param 0 changed */
                    if (vt->init && algorithm_list[i].dtcm_state && algorithm_list[i].sdram_buf)
                    {
                        vt->init(algorithm_list[i].dtcm_state,
                                 algorithm_list[i].sdram_buf,
                                 algorithm_list[i].sdram_bytes,
                                 algorithm_list[i].param_val,
                                 (uint16_t *)&_param.tap_tempo);
                    }
                }
            }
            else
            {
                /* Legacy ADSP_Algor binary blob (at most 1 active instance per category) */
                if (legacy_loaded_mask & (uint16_t)(1U << cat))
                {
                    algorithm_list[i].is_native = 0U;
                    algorithm_list[i].native_vtable = NULL;
                    algorithm_list[i].fun_init = NULL;
                    algorithm_list[i].fun_process = NULL;
                    algorithm_list[i].fun_init_addr = 0U;
                    algorithm_list[i].fun_process_addr = 0U;
                    continue;
                }
                legacy_loaded_mask |= (uint16_t)(1U << cat);

                if (!topology_changed && !slot_changed[i] &&
                    !algorithm_list[i].is_native &&
                    (algorithm_list[i].fun_init_addr != 0U) &&
                    (algorithm_list[i].fun_process_addr != 0U))
                {
                    if (!ExtEffectIsLegacyClone(cat, alg))
                    {
                        continue;
                    }
                }

                algorithm_list[i].is_native = 0U;
                algorithm_list[i].native_vtable = NULL;
                algorithm_list[i].dtcm_state = NULL;
                algorithm_list[i].sdram_buf = NULL;
                algorithm_list[i].sdram_bytes = 0U;

                {
                    AlgorFunctionInit_t AlgorFunctionInit = NULL;
                    AlgorFunction_t AlgorFunction = NULL;
                    AlgorBinCopy(cat, alg, &AlgorFunctionInit, &AlgorFunction);

                    algorithm_list[i].fun_init_addr = (uint32_t)AlgorFunctionInit;
                    algorithm_list[i].fun_process_addr = (uint32_t)AlgorFunction;

                    if (!algorithm_list[i].fun_init_addr || !algorithm_list[i].fun_process_addr)
                    {
                        algorithm_list[i].fun_init = NULL;
                        algorithm_list[i].fun_process = NULL;
                        continue;
                    }

                    algorithm_list[i].fun_init = (algorithmInit_t)(algorithm_list[i].fun_init_addr);
                    algorithm_list[i].fun_process = (algorithmProcess_t)(algorithm_list[i].fun_process_addr);
                }

                if (ExtEffectIsLegacyClone(cat, alg))
                {
                    extern uint32_t Clone_Nam_data[2048];
                    (algorithm_list[i].fun_init)(algorithm_list[i].param_val, (uint16_t *)Clone_Nam_data);
                }
                else
                {
                    (algorithm_list[i].fun_init)(algorithm_list[i].param_val, (uint16_t *)&_param.tap_tempo);
                }
            }
        }
    }

    /* Invalidate AlgorBinCopy cache for any legacy DTCM slot handed out to native effects */
    if (topology_changed && s_native_dtcm_arena.reclaimed_cat_mask)
    {
        for (i = 0; i < ALGOR_MODULE_NUM; i++)
        {
            if (s_native_dtcm_arena.reclaimed_cat_mask & (uint16_t)(1U << i))
            {
                HardwareParamter.AlgorNum[i] = 0xFFFFU;
            }
        }
    }

#if ALGORITHM_TEST == 1
    testAlgorithmInit(algorithm_list[0].param_val, (uint16_t *)&_param.tap_tempo);
#endif

    preset_cmd_flag = 0;
    preset_force_flag = 0;
}

void global_eq_init(void)
{
    _param.global_eq_state = _param.tmp_global_eq_state;
    for(int i = 0 ; i < ALGOR_PARA_NUM ; i++)
    {
        _param.global_eq_param[i] = _param.tmp_global_eq_param[i];
    }
    GlobalEQInit(_param.global_eq_param, NULL);
}

void init_algorithm(void)
{
    preset_force_flag = 1;

    for(int i = 0 ; i < ALGOR_MODULE_NUM ; i++)
    {
        algorithm_list[i].algor_type = i;
        algorithm_list[i].slot_category = (uint8_t)i;
        algorithm_list[i].tmp_slot_category = (uint8_t)i;
        algorithm_list[i].is_native = 0U;
        algorithm_list[i].native_vtable = NULL;
        algorithm_list[i].dtcm_state = NULL;
        algorithm_list[i].sdram_buf = NULL;
        algorithm_list[i].sdram_bytes = 0U;
        algorithm_list[i].algor = 0;
        algorithm_list[i].tmp_algor = 0;
        algorithm_list[i].off_on = 0;
        algorithm_list[i].tmp_off_on = 0;
        algorithm_list[i].process_sequence = i;
        algorithm_list[i].tmp_process_sequence = i;
        for(int j = 0 ; j < ALGOR_PARA_NUM ; j++)
        {
            algorithm_list[i].param_val[j] = 0;
            algorithm_list[i].tmp_param_val[j] = 0;
            algorithm_list[i].ext_param_val[j] = 0;
        }
        algorithm_list[i].bypass_type = 0;
    }

    algorithm_list_load();
    global_eq_init();
    preProcessInit();
    postProcessInit();

    preset_force_flag = 0;
}

#if 0
void algorithm_list_process(double *aduio_data, uint16_t frame_size)
{ 
    for(int i = 0 ; i < ALGOR_MODULE_NUM ; i++)
    {      
        if(i == ALG_FX1)
        {
            for(int j = 0 ; j < AUDIO_FRAME_LEN ; j+=2)
            {
                NR_input_audio_buff[j] = aduio_data[j];
            }
        }
        if(i == ALG_NR)
        {
            for(int j = 0 ; j < AUDIO_FRAME_LEN ; j+=2)
            {
                aduio_data[j+1] = NR_input_audio_buff[j];
            }
        }

        (algorithm_list[i].fun_process)(aduio_data, 
                                        frame_size, 
                                        algorithm_list[i].param_val,
                                        (uchar*)algorithm_list[i].bypass_type,
                                        (uchar*)algorithm_list[i].off_on,
                                        &_param.tap_tempo,
                                        algorithm_list[i].ext_param_val
                                        );
    }
}
#else
void algorithm_list_process(float *aduio_data, uint16_t frame_size)
{          
    int16_t tmp_sequence = 0;
    for(int j = 0 ; j < AUDIO_FRAME_LEN ; j+=2)
    {
        NR_audio_buff[j] = aduio_data[j];
    }

#if ALGORITHM_TEST == 1		
		testAlgorithmProcess(aduio_data, 
											frame_size, 
											algorithm_list[0].param_val,
											(uchar*)&algorithm_list[0].bypass_type,
											(uchar*)&algorithm_list[0].off_on,
											&_param.tap_tempo,
											algorithm_list[0].ext_param_val
											);
#endif	

    switch(_param.cab_isolate)
    {
        case 0x00000000:
            for(int i = 0 ; i < ALGOR_MODULE_NUM ; i++)
            {
                for(int p = 0 ; p < ALGOR_MODULE_NUM ; p++)
                {
                    if(i == algorithm_list[p].process_sequence &&
                       (algorithm_list[p].fun_process || (algorithm_list[p].is_native && algorithm_list[p].native_vtable)))
                    {
                        if(algorithm_list[p].slot_category == EXT_CAT_NR && algorithm_list[p].off_on)
                        {
                            for(int j = 0 ; j < AUDIO_FRAME_LEN ; j+=2)
                            {
                                aduio_data[j+1] = NR_audio_buff[j];
                            }
                        }
                        if(algorithm_list[p].slot_category == EXT_CAT_CAB)
                        {
                            for(int j = 0 ; j < AUDIO_FRAME_LEN ; j+=2)
                            {
                                aduio_data[j] = aduio_data[j+1];
                            }
                        }
                        dsp_run_slot(p, aduio_data, frame_size);
                    }
                }
            }
            break;

        case 0x00000101:
            for(int i = 0 ; i < ALGOR_MODULE_NUM ; i++)
            {
                for(int p = 0 ; p < ALGOR_MODULE_NUM ; p++)
                {
                    if(i == algorithm_list[p].process_sequence &&
                       (algorithm_list[p].fun_process || (algorithm_list[p].is_native && algorithm_list[p].native_vtable)))
                    {
                        if(algorithm_list[p].slot_category == EXT_CAT_CAB)
                        {
                            break;
                        }
                        if(algorithm_list[p].slot_category == EXT_CAT_NR && algorithm_list[p].off_on)
                        {
                            for(int j = 0 ; j < AUDIO_FRAME_LEN ; j+=2)
                            {
                                aduio_data[j+1] = NR_audio_buff[j];
                            }
                        }
                        dsp_run_slot(p, aduio_data, frame_size);
                    }
                }
            }
            break;

        case 0x00000100:
            for(int i = 0 ; i < ALGOR_MODULE_NUM ; i++)
            {
                for(int p = 0 ; p < ALGOR_MODULE_NUM ; p++)
                {
                    if(i == algorithm_list[p].process_sequence &&
                       (algorithm_list[p].fun_process || (algorithm_list[p].is_native && algorithm_list[p].native_vtable)))
                    {
                        if(algorithm_list[p].slot_category == EXT_CAT_CAB)
                        {
                            break;
                        }
                        if(algorithm_list[p].slot_category == EXT_CAT_NR && algorithm_list[p].off_on)
                        {
                            for(int j = 0 ; j < AUDIO_FRAME_LEN ; j+=2)
                            {
                                aduio_data[j+1] = NR_audio_buff[j];
                            }
                        }
                        dsp_run_slot(p, aduio_data, frame_size);
                    }
                }
            }
            memcpy_words((void *)CAB_audio_buff, (void *)aduio_data, AUDIO_FRAME_LEN);
            for(int i = 0 ; i < AUDIO_FRAME_LEN ; i+=2)
            {
                aduio_data[i] = aduio_data[i+1];
            }
            for(int i = 0 ; i < ALGOR_MODULE_NUM ; i++)
            {
                for(int p = 0 ; p < ALGOR_MODULE_NUM ; p++)
                {
                    if(i == algorithm_list[p].process_sequence &&
                       algorithm_list[p].slot_category == EXT_CAT_CAB)
                    {
                        dsp_run_slot(p, aduio_data, frame_size);
                    }
                }
            }
            for(int i = 0 ; i < AUDIO_FRAME_LEN ; i+=2)
            {
                aduio_data[i] = CAB_audio_buff[i];
            }
            break;

        case 0x00000001:
            for(int i = 0 ; i < ALGOR_MODULE_NUM ; i++)
            {
                for(int p = 0 ; p < ALGOR_MODULE_NUM ; p++)
                {
                    if(i == algorithm_list[p].process_sequence &&
                       (algorithm_list[p].fun_process || (algorithm_list[p].is_native && algorithm_list[p].native_vtable)))
                    {
                        if(algorithm_list[p].slot_category == EXT_CAT_CAB)
                        {
                            break;
                        }
                        if(algorithm_list[p].slot_category == EXT_CAT_NR && algorithm_list[p].off_on)
                        {
                            for(int j = 0 ; j < AUDIO_FRAME_LEN ; j+=2)
                            {
                                aduio_data[j+1] = NR_audio_buff[j];
                            }
                        }
                        dsp_run_slot(p, aduio_data, frame_size);
                    }
                }
            }
            memcpy_words((void *)CAB_audio_buff, (void *)aduio_data, AUDIO_FRAME_LEN);
            for(int i = 0 ; i < AUDIO_FRAME_LEN ; i+=2)
            {
                aduio_data[i+1] = aduio_data[i];
            }
            for(int i = 0 ; i < ALGOR_MODULE_NUM ; i++)
            {
                for(int p = 0 ; p < ALGOR_MODULE_NUM ; p++)
                {
                    if(i == algorithm_list[p].process_sequence &&
                       algorithm_list[p].slot_category == EXT_CAT_CAB)
                    {
                        dsp_run_slot(p, aduio_data, frame_size);
                    }
                }
            }
            for(int i = 0 ; i < AUDIO_FRAME_LEN ; i+=2)
            {
                aduio_data[i+1] = CAB_audio_buff[i+1];
            }
            break;
    }
}
#endif

uint32_t error_cnt = 0;

void algorithm_process(int32_t *data)
{
    static float old_pal_vol = 0.f;

    uchar tmp_onoff = 0;

    if(_param.output_gradual_step == GRADUAL_STEP_MUTE)
    {
        _param.audio_process_time = 0;
        overload_cnt = 0;
        DspLoadReset();

        if(_param.algorithm_init_flag != 1)
        {
            return;
        }

        _param.algorithm_vol = _param.tmp_algorithm_vol; 
        old_algor_vol = (float)_param.algorithm_vol * D255;
        _param.pal_vol = _param.tmp_pal_vol; 
        old_pal_vol = (float)_param.tmp_pal_vol * D255;

        algorithm_list_load(); 
        global_eq_init();
        preProcessInit();
        postProcessInit();

        _param.algorithm_init_flag = 0;
    }
    else
    {
        if (_param.pal_position == 1)
        {
            volume_control_float(data, &old_pal_vol, (float)_param.pal_vol * D255);  
            int_to_float(float_audio_buff, data, AUDIO_FRAME_LEN);
        }
        else
        {
            int_to_float(float_audio_buff, data, AUDIO_FRAME_LEN);
        }
        if(_param.audio_process_time != 1500 )
        {
            algorithm_list_process(float_audio_buff, AUDIO_FRAME_LEN);
        }

        tmp_onoff = (uchar)_param.global_eq_state;
        GlobalEQProcess(float_audio_buff, AUDIO_FRAME_LEN, _param.global_eq_param, NULL, &tmp_onoff, NULL, NULL);

        float data_l, data_r;
        for(int i = 0 ; i < AUDIO_FRAME_LEN ; i+=2)
        {
            data_l = float_audio_buff[i] * old_algor_vol * old_pal_vol;
            data_r = float_audio_buff[i+1] * old_algor_vol * old_pal_vol;

            gain_detector[1][i/2] += data_l;
            gain_detector[2][i/2] += data_r;

            float_audio_buff_usb_rec[i] = data_l;
            float_audio_buff_usb_rec[i + 1] = data_r;
        }
        flaot_to_int(usb_wet_audio_buff, float_audio_buff_usb_rec, AUDIO_FRAME_LEN);

        postProcess(float_audio_buff,AUDIO_FRAME_LEN);

        for(int i = 0 ; i < AUDIO_FRAME_LEN ; i++)
        { 
            if(isnan(float_audio_buff[i]))
            {
                error_cnt++;

                break;
            }
        }

        flaot_to_int(wet_audio_buff, float_audio_buff, AUDIO_FRAME_LEN);

        volume_control_float(wet_audio_buff, &old_algor_vol, (float)_param.algorithm_vol * D255);

        if (_param.pal_position == 0)
        {
            volume_control_float(wet_audio_buff, &old_pal_vol, (float)_param.pal_vol * D255);  
        }
    }
}
