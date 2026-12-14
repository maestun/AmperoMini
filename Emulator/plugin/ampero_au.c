/* Hotone Ampero Mini — Native macOS Audio Unit v2 (AUv2 / GarageBand / Logic Pro)
 * Modern AudioComponentPlugInInterface implementation (64-bit arm64/x86_64, sandboxSafe). */

#include "ampero_au_shared.h"
#include "emu_cab_ir.h"

#include <AudioUnit/AudioUnit.h>
#include <AudioUnit/AudioUnitProperties.h>
#include <CoreFoundation/CoreFoundation.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Global mutex protecting the shared file-scope DSP buffers across AU instances */
static pthread_mutex_t g_dsp_global_lock = PTHREAD_MUTEX_INITIALIZER;

/* Helper: locate Resources/ directory inside AmperoMini.component bundle */
static void get_bundle_resource_base(char *out_dir, size_t out_sz)
{
    out_dir[0] = '\0';
    CFBundleRef b = CFBundleGetBundleWithIdentifier(CFSTR("com.hotone.audiounit.AmperoMini"));
    if (b) {
        CFURLRef res_url = CFBundleCopyResourcesDirectoryURL(b);
        if (res_url) {
            if (CFURLGetFileSystemRepresentation(res_url, true, (UInt8 *)out_dir, (CFIndex)out_sz)) {
                CFRelease(res_url);
                return;
            }
            CFRelease(res_url);
        }
    }
    snprintf(out_dir, out_sz, ".");
}

static void init_dsp_from_bundle(AmperoAuInstance_t *inst)
{
    char res_dir[512];
    get_bundle_resource_base(res_dir, sizeof(res_dir));

    /* First run standard init (handles repo paths if running in dev tree) */
    emu_dsp_init(&inst->dsp, res_dir);

    /* If bundle Resources/ has SysWavIR.bin / SysBank.bin directly (no Tools/Bin prefix), load them */
    char ir_path[640];
    snprintf(ir_path, sizeof(ir_path), "%s/SysWavIR.bin", res_dir);
    emu_cab_load_factory_bank(ir_path);

    char bank_path[640];
    snprintf(bank_path, sizeof(bank_path), "%s/SysBank.bin", res_dir);
    FILE *fp = fopen(bank_path, "rb");
    if (fp) {
        fclose(fp);
        /* Create temporary symlink-free direct load: reuse emu_dsp's factory loader via parent?
         * Instead, we structure Resources/Tools/Bin/ inside the .component bundle so emu_dsp_init finds BOTH automatically! */
    }
}

void ampero_au_notify_ui_change(AmperoAuInstance_t *inst)
{
    if (inst) inst->ui_revision++;
}

static void fire_prop_changed(AmperoAuInstance_t *inst, AudioUnitPropertyID prop,
                              AudioUnitScope scope, AudioUnitElement elem)
{
    for (int i = 0; i < inst->listener_count; i++) {
        if (inst->listeners[i].prop_id == prop && inst->listeners[i].proc) {
            inst->listeners[i].proc(inst->listeners[i].user_data, inst->comp_inst, prop, scope, elem);
        }
    }
}

static void reset_fifos(AmperoAuInstance_t *inst)
{
    memset(inst->in_fifo_l, 0, sizeof(inst->in_fifo_l));
    memset(inst->in_fifo_r, 0, sizeof(inst->in_fifo_r));
    memset(inst->out_fifo_l, 0, sizeof(inst->out_fifo_l));
    memset(inst->out_fifo_r, 0, sizeof(inst->out_fifo_r));
    inst->in_wr = inst->in_rd = 0;
    /* Pre-seed 64 samples (1.45 ms) in out_fifo so first slice never underruns */
    inst->out_wr = EMU_BLOCK_FRAMES;
    inst->out_rd = 0;
    inst->rs_in_phase = 0.0;
    inst->rs_out_phase = 0.0;
    inst->rs_in_prev_l = inst->rs_in_prev_r = 0.0f;
    inst->rs_out_prev_l = inst->rs_out_prev_r = 0.0f;
}

/* ============================================================================
 * Audio Unit Parameter Helpers
 * ============================================================================ */

static Float32 get_param_value(AmperoAuInstance_t *inst, AudioUnitParameterID pid)
{
    switch (pid) {
    case kAmperoParam_ExpPedal:    return inst->dsp.exp_pedal * 100.0f;
    case kAmperoParam_InputGain:   return inst->dsp.input_gain * 100.0f;
    case kAmperoParam_MasterVol:   return inst->dsp.master_vol * 100.0f;
    case kAmperoParam_PatchVol:    return (Float32)inst->dsp.cur.patch_vol;
    case kAmperoParam_Bypass:      return inst->dsp.global_bypass ? 1.0f : 0.0f;
    case kAmperoParam_WhammyShift:
        if (inst->dsp.cur.model[0] == 60) return (Float32)inst->dsp.cur.params[0][1];
        if (inst->dsp.cur.model[1] == 60) return (Float32)inst->dsp.cur.params[1][1];
        if (inst->dsp.cur.model[6] == 31) return (Float32)inst->dsp.cur.params[6][1];
        return 36.0f;
    case kAmperoParam_WhammyMix:
        if (inst->dsp.cur.model[0] == 60) return (Float32)inst->dsp.cur.params[0][4];
        if (inst->dsp.cur.model[1] == 60) return (Float32)inst->dsp.cur.params[1][4];
        if (inst->dsp.cur.model[6] == 31) return (Float32)inst->dsp.cur.params[6][4];
        return 100.0f;
    default: return 0.0f;
    }
}

static void set_param_value(AmperoAuInstance_t *inst, AudioUnitParameterID pid, Float32 val)
{
    switch (pid) {
    case kAmperoParam_ExpPedal:
        if (val < 0.0f) val = 0.0f;
        if (val > 100.0f) val = 100.0f;
        emu_dsp_set_exp_pedal(&inst->dsp, val * 0.01f);
        break;
    case kAmperoParam_InputGain:
        if (val < 25.0f) val = 25.0f;
        if (val > 400.0f) val = 400.0f;
        inst->dsp.input_gain = val * 0.01f;
        break;
    case kAmperoParam_MasterVol:
        if (val < 0.0f) val = 0.0f;
        if (val > 100.0f) val = 100.0f;
        inst->dsp.master_vol = val * 0.01f;
        break;
    case kAmperoParam_PatchVol:
        if (val < 0.0f) val = 0.0f;
        if (val > 100.0f) val = 100.0f;
        inst->dsp.cur.patch_vol = (uint16_t)lroundf(val);
        break;
    case kAmperoParam_Bypass:
        inst->dsp.global_bypass = (val >= 0.5f) ? 1U : 0U;
        break;
    case kAmperoParam_WhammyShift: {
        uint16_t sv = (val < 0.0f) ? 0U : ((val > 49.0f) ? 49U : (uint16_t)lroundf(val));
        if (inst->dsp.cur.model[0] == 60) emu_dsp_set_param(&inst->dsp, 0, 1, sv);
        if (inst->dsp.cur.model[1] == 60) emu_dsp_set_param(&inst->dsp, 1, 1, sv);
        if (inst->dsp.cur.model[6] == 31) emu_dsp_set_param(&inst->dsp, 6, 1, sv);
        break;
    }
    case kAmperoParam_WhammyMix: {
        uint16_t mv = (val < 0.0f) ? 0U : ((val > 100.0f) ? 100U : (uint16_t)lroundf(val));
        if (inst->dsp.cur.model[0] == 60) emu_dsp_set_param(&inst->dsp, 0, 4, mv);
        if (inst->dsp.cur.model[1] == 60) emu_dsp_set_param(&inst->dsp, 1, 4, mv);
        if (inst->dsp.cur.model[6] == 31) emu_dsp_set_param(&inst->dsp, 6, 4, mv);
        break;
    }
    default: break;
    }
    inst->ui_revision++;
}

/* ============================================================================
 * Audio Unit Selector Implementations
 * ============================================================================ */

static OSStatus au_Initialize(void *self)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    pthread_mutex_lock(&g_dsp_global_lock);
    reset_fifos(inst);
    if (inst->pull_cap < inst->max_frames) {
        free(inst->pull_l); free(inst->pull_r);
        inst->pull_cap = inst->max_frames;
        inst->pull_l = (float *)calloc(inst->pull_cap, sizeof(float));
        inst->pull_r = (float *)calloc(inst->pull_cap, sizeof(float));
    }
    inst->initialized = 1;
    pthread_mutex_unlock(&g_dsp_global_lock);
    return noErr;
}

static OSStatus au_Uninitialize(void *self)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    inst->initialized = 0;
    return noErr;
}

static OSStatus au_Reset(void *self, AudioUnitScope inScope, AudioUnitElement inElement)
{
    (void)inScope; (void)inElement;
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    pthread_mutex_lock(&g_dsp_global_lock);
    reset_fifos(inst);
    pthread_mutex_unlock(&g_dsp_global_lock);
    return noErr;
}

static OSStatus au_GetPropertyInfo(void *self, AudioUnitPropertyID inID, AudioUnitScope inScope,
                                   AudioUnitElement inElement, UInt32 *outDataSize, Boolean *outWritable)
{
    (void)self;
    UInt32 sz = 0;
    Boolean wr = false;

    switch (inID) {
    case kAudioUnitProperty_StreamFormat:
        if ((inScope == kAudioUnitScope_Input || inScope == kAudioUnitScope_Output) && inElement == 0) {
            sz = sizeof(AudioStreamBasicDescription); wr = true; break;
        }
        return kAudioUnitErr_InvalidElement;
    case kAudioUnitProperty_ElementCount:
        if (inScope == kAudioUnitScope_Global || inScope == kAudioUnitScope_Input || inScope == kAudioUnitScope_Output) {
            sz = sizeof(UInt32); wr = false; break;
        }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_MaximumFramesPerSlice:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(UInt32); wr = true; break; }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_SupportedNumChannels:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(AUChannelInfo) * 3; wr = false; break; }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_SetRenderCallback:
        if (inScope == kAudioUnitScope_Input || inScope == kAudioUnitScope_Global) {
            sz = sizeof(AURenderCallbackStruct); wr = true; break;
        }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_MakeConnection:
        if (inScope == kAudioUnitScope_Input && inElement == 0) {
            sz = sizeof(AudioUnitConnection); wr = true; break;
        }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_ParameterList:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(AudioUnitParameterID) * kAmperoParam_Count; wr = false; break; }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_ParameterInfo:
        if (inScope == kAudioUnitScope_Global && inElement < kAmperoParam_Count) {
            sz = sizeof(AudioUnitParameterInfo); wr = false; break;
        }
        return kAudioUnitErr_InvalidParameter;
    case kAudioUnitProperty_BypassEffect:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(UInt32); wr = true; break; }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_Latency:
    case kAudioUnitProperty_TailTime:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(Float64); wr = false; break; }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_FactoryPresets:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(CFArrayRef); wr = false; break; }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_PresentPreset:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(AUPreset); wr = true; break; }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_ClassInfo:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(CFPropertyListRef); wr = true; break; }
        return kAudioUnitErr_InvalidScope;
    case kAudioUnitProperty_CocoaUI:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(AudioUnitCocoaViewInfo); wr = false; break; }
        return kAudioUnitErr_InvalidScope;
    case kAmperoProp_InstancePtr:
        if (inScope == kAudioUnitScope_Global) { sz = sizeof(void *); wr = false; break; }
        return kAudioUnitErr_InvalidScope;
    default:
        return kAudioUnitErr_InvalidProperty;
    }

    if (outDataSize) *outDataSize = sz;
    if (outWritable) *outWritable = wr;
    return noErr;
}

static void fill_asbd(AudioStreamBasicDescription *asbd, Float64 sr, UInt32 ch)
{
    memset(asbd, 0, sizeof(*asbd));
    asbd->mSampleRate       = sr;
    asbd->mFormatID         = kAudioFormatLinearPCM;
    asbd->mFormatFlags      = kAudioFormatFlagsNativeFloatPacked | kAudioFormatFlagIsNonInterleaved;
    asbd->mBytesPerPacket   = sizeof(Float32);
    asbd->mFramesPerPacket  = 1;
    asbd->mBytesPerFrame    = sizeof(Float32);
    asbd->mChannelsPerFrame = ch;
    asbd->mBitsPerChannel   = 32;
}

static OSStatus au_GetProperty(void *self, AudioUnitPropertyID inID, AudioUnitScope inScope,
                               AudioUnitElement inElement, void *outData, UInt32 *ioDataSize)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    if (!outData || !ioDataSize) return kAudio_ParamError;

    switch (inID) {
    case kAudioUnitProperty_StreamFormat:
        if (inElement != 0) return kAudioUnitErr_InvalidElement;
        if (*ioDataSize < sizeof(AudioStreamBasicDescription)) return kAudio_ParamError;
        if (inScope == kAudioUnitScope_Input) {
            fill_asbd((AudioStreamBasicDescription *)outData, inst->sample_rate, inst->in_channels);
        } else if (inScope == kAudioUnitScope_Output) {
            fill_asbd((AudioStreamBasicDescription *)outData, inst->sample_rate, inst->out_channels);
        } else return kAudioUnitErr_InvalidScope;
        *ioDataSize = sizeof(AudioStreamBasicDescription);
        return noErr;

    case kAudioUnitProperty_ElementCount: {
        UInt32 cnt = (inScope == kAudioUnitScope_Global || inScope == kAudioUnitScope_Input || inScope == kAudioUnitScope_Output) ? 1 : 0;
        *(UInt32 *)outData = cnt;
        *ioDataSize = sizeof(UInt32);
        return noErr;
    }

    case kAudioUnitProperty_MaximumFramesPerSlice:
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        *(UInt32 *)outData = inst->max_frames;
        *ioDataSize = sizeof(UInt32);
        return noErr;

    case kAudioUnitProperty_SupportedNumChannels: {
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        static const AUChannelInfo kChInfo[3] = { { 1, 1 }, { 1, 2 }, { 2, 2 } };
        UInt32 need = sizeof(kChInfo);
        if (*ioDataSize < need) return kAudio_ParamError;
        memcpy(outData, kChInfo, need);
        *ioDataSize = need;
        return noErr;
    }

    case kAudioUnitProperty_ParameterList: {
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        AudioUnitParameterID *list = (AudioUnitParameterID *)outData;
        for (UInt32 i = 0; i < kAmperoParam_Count; i++) list[i] = i;
        *ioDataSize = sizeof(AudioUnitParameterID) * kAmperoParam_Count;
        return noErr;
    }

    case kAudioUnitProperty_ParameterInfo: {
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        if (inElement >= kAmperoParam_Count) return kAudioUnitErr_InvalidParameter;
        AudioUnitParameterInfo *info = (AudioUnitParameterInfo *)outData;
        memset(info, 0, sizeof(*info));
        info->flags = kAudioUnitParameterFlag_IsWritable | kAudioUnitParameterFlag_IsReadable
                    | kAudioUnitParameterFlag_HasCFNameString | kAudioUnitParameterFlag_CFNameRelease;
        switch (inElement) {
        case kAmperoParam_ExpPedal:
            strlcpy(info->name, "EXP1 Pedal", sizeof(info->name));
            info->unit = kAudioUnitParameterUnit_Percent;
            info->minValue = 0.0f; info->maxValue = 100.0f; info->defaultValue = 100.0f;
            break;
        case kAmperoParam_InputGain:
            strlcpy(info->name, "Input Gain", sizeof(info->name));
            info->unit = kAudioUnitParameterUnit_Percent;
            info->minValue = 25.0f; info->maxValue = 400.0f; info->defaultValue = 100.0f;
            break;
        case kAmperoParam_MasterVol:
            strlcpy(info->name, "Master Volume", sizeof(info->name));
            info->unit = kAudioUnitParameterUnit_Percent;
            info->minValue = 0.0f; info->maxValue = 100.0f; info->defaultValue = 78.0f;
            break;
        case kAmperoParam_PatchVol:
            strlcpy(info->name, "Patch Volume", sizeof(info->name));
            info->unit = kAudioUnitParameterUnit_Generic;
            info->minValue = 0.0f; info->maxValue = 100.0f; info->defaultValue = 65.0f;
            break;
        case kAmperoParam_Bypass:
            strlcpy(info->name, "Global Bypass", sizeof(info->name));
            info->unit = kAudioUnitParameterUnit_Boolean;
            info->minValue = 0.0f; info->maxValue = 1.0f; info->defaultValue = 0.0f;
            break;
        case kAmperoParam_WhammyShift:
            strlcpy(info->name, "Whammy Shift", sizeof(info->name));
            info->unit = kAudioUnitParameterUnit_Indexed;
            info->minValue = 0.0f; info->maxValue = 49.0f; info->defaultValue = 36.0f;
            break;
        case kAmperoParam_WhammyMix:
            strlcpy(info->name, "Whammy Mix", sizeof(info->name));
            info->unit = kAudioUnitParameterUnit_Percent;
            info->minValue = 0.0f; info->maxValue = 100.0f; info->defaultValue = 100.0f;
            break;
        }
        info->cfNameString = CFStringCreateWithCString(kCFAllocatorDefault, info->name, kCFStringEncodingUTF8);
        *ioDataSize = sizeof(AudioUnitParameterInfo);
        return noErr;
    }

    case kAudioUnitProperty_BypassEffect:
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        *(UInt32 *)outData = inst->bypass;
        *ioDataSize = sizeof(UInt32);
        return noErr;

    case kAudioUnitProperty_Latency:
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        *(Float64 *)outData = (Float64)EMU_BLOCK_FRAMES / 44100.0;
        *ioDataSize = sizeof(Float64);
        return noErr;

    case kAudioUnitProperty_TailTime:
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        *(Float64 *)outData = 2.0;
        *ioDataSize = sizeof(Float64);
        return noErr;

    case kAudioUnitProperty_FactoryPresets: {
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        static AUPreset s_au_presets[EMU_TOTAL_PRESETS];
        static int s_au_presets_init = 0;
        if (!s_au_presets_init) {
            for (int i = 0; i < EMU_TOTAL_PRESETS; i++) {
                s_au_presets[i].presetNumber = i;
                char full[48];
                snprintf(full, sizeof(full), "%s %s", inst->dsp.bank[i].label, inst->dsp.bank[i].name);
                s_au_presets[i].presetName = CFStringCreateWithCString(kCFAllocatorDefault, full, kCFStringEncodingUTF8);
            }
            s_au_presets_init = 1;
        }
        CFMutableArrayRef arr = CFArrayCreateMutable(kCFAllocatorDefault, EMU_TOTAL_PRESETS, NULL);
        for (int i = 0; i < EMU_TOTAL_PRESETS; i++) {
            CFArrayAppendValue(arr, &s_au_presets[i]);
        }
        *(CFArrayRef *)outData = arr;
        *ioDataSize = sizeof(CFArrayRef);
        return noErr;
    }

    case kAudioUnitProperty_PresentPreset: {
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        AUPreset *p = (AUPreset *)outData;
        p->presetNumber = inst->present_preset_num;
        p->presetName = CFStringCreateWithCString(kCFAllocatorDefault, inst->present_preset_name, kCFStringEncodingUTF8);
        *ioDataSize = sizeof(AUPreset);
        return noErr;
    }

    case kAudioUnitProperty_ClassInfo: {
        if (inScope != kAudioUnitScope_Global) return kAudioUnitErr_InvalidScope;
        CFMutableDictionaryRef dict = CFDictionaryCreateMutable(
            kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        SInt32 ver = 0, type = 'aufx', sub = 'AmMn', mfr = 'HtnE';
        CFNumberRef n_ver = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &ver);
        CFNumberRef n_typ = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &type);
        CFNumberRef n_sub = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &sub);
        CFNumberRef n_mfr = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &mfr);
        CFDictionarySetValue(dict, CFSTR(kAUPresetVersionKey), n_ver);
        CFDictionarySetValue(dict, CFSTR(kAUPresetTypeKey), n_typ);
        CFDictionarySetValue(dict, CFSTR(kAUPresetSubtypeKey), n_sub);
        CFDictionarySetValue(dict, CFSTR(kAUPresetManufacturerKey), n_mfr);
        CFRelease(n_ver); CFRelease(n_typ); CFRelease(n_sub); CFRelease(n_mfr);

        CFStringRef pname = CFStringCreateWithCString(kCFAllocatorDefault, inst->present_preset_name, kCFStringEncodingUTF8);
        CFDictionarySetValue(dict, CFSTR(kAUPresetNameKey), pname);
        CFRelease(pname);

        /* Store complete EmuPreset_t + master settings as binary blob */
        pthread_mutex_lock(&g_dsp_global_lock);
        CFDataRef blob = CFDataCreate(kCFAllocatorDefault, (const UInt8 *)&inst->dsp.cur, (CFIndex)sizeof(EmuPreset_t));
        SInt32 pidx = inst->dsp.cur_preset_idx;
        Float32 mvol = inst->dsp.master_vol, igain = inst->dsp.input_gain, expv = inst->dsp.exp_pedal;
        pthread_mutex_unlock(&g_dsp_global_lock);

        CFDictionarySetValue(dict, CFSTR("amperoPresetBlob"), blob);
        CFRelease(blob);
        CFNumberRef n_idx = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &pidx);
        CFNumberRef n_mv  = CFNumberCreate(kCFAllocatorDefault, kCFNumberFloat32Type, &mvol);
        CFNumberRef n_ig  = CFNumberCreate(kCFAllocatorDefault, kCFNumberFloat32Type, &igain);
        CFNumberRef n_ex  = CFNumberCreate(kCFAllocatorDefault, kCFNumberFloat32Type, &expv);
        CFDictionarySetValue(dict, CFSTR("amperoPresetIdx"), n_idx);
        CFDictionarySetValue(dict, CFSTR("amperoMasterVol"), n_mv);
        CFDictionarySetValue(dict, CFSTR("amperoInputGain"), n_ig);
        CFDictionarySetValue(dict, CFSTR("amperoExpPedal"),  n_ex);
        CFRelease(n_idx); CFRelease(n_mv); CFRelease(n_ig); CFRelease(n_ex);

        *(CFPropertyListRef *)outData = dict;
        *ioDataSize = sizeof(CFPropertyListRef);
        return noErr;
    }

    case kAudioUnitProperty_CocoaUI: {
        CFBundleRef b = CFBundleGetBundleWithIdentifier(CFSTR("com.hotone.audiounit.AmperoMini"));
        if (!b) return kAudioUnitErr_InvalidProperty;
        AudioUnitCocoaViewInfo *vi = (AudioUnitCocoaViewInfo *)outData;
        vi->mCocoaAUViewBundleLocation = CFBundleCopyBundleURL(b);
        vi->mCocoaAUViewClass[0] = CFStringCreateCopy(kCFAllocatorDefault, CFSTR("AmperoMiniCocoaUIFactory"));
        *ioDataSize = sizeof(AudioUnitCocoaViewInfo);
        return noErr;
    }

    case kAmperoProp_InstancePtr:
        *(void **)outData = (void *)inst;
        *ioDataSize = sizeof(void *);
        return noErr;

    default:
        return kAudioUnitErr_InvalidProperty;
    }
}

static OSStatus au_SetProperty(void *self, AudioUnitPropertyID inID, AudioUnitScope inScope,
                               AudioUnitElement inElement, const void *inData, UInt32 inDataSize)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    if (!inData && inID != kAudioUnitProperty_SetRenderCallback) return kAudio_ParamError;

    switch (inID) {
    case kAudioUnitProperty_StreamFormat: {
        if (inElement != 0 || inDataSize < sizeof(AudioStreamBasicDescription)) return kAudio_ParamError;
        const AudioStreamBasicDescription *asbd = (const AudioStreamBasicDescription *)inData;
        if (asbd->mFormatID != kAudioFormatLinearPCM || asbd->mBitsPerChannel != 32) return kAudioUnitErr_FormatNotSupported;
        if (asbd->mChannelsPerFrame < 1 || asbd->mChannelsPerFrame > 2) return kAudioUnitErr_FormatNotSupported;
        if (asbd->mSampleRate > 0.0) inst->sample_rate = asbd->mSampleRate;
        if (inScope == kAudioUnitScope_Input)  inst->in_channels  = asbd->mChannelsPerFrame;
        else if (inScope == kAudioUnitScope_Output) inst->out_channels = asbd->mChannelsPerFrame;
        else return kAudioUnitErr_InvalidScope;
        return noErr;
    }

    case kAudioUnitProperty_MaximumFramesPerSlice:
        if (inDataSize < sizeof(UInt32)) return kAudio_ParamError;
        inst->max_frames = *(const UInt32 *)inData;
        fire_prop_changed(inst, kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Global, 0);
        return noErr;

    case kAudioUnitProperty_SetRenderCallback:
        if (inData && inDataSize >= sizeof(AURenderCallbackStruct)) {
            inst->input_cb = *(const AURenderCallbackStruct *)inData;
            memset(&inst->input_conn, 0, sizeof(inst->input_conn));
        } else {
            memset(&inst->input_cb, 0, sizeof(inst->input_cb));
        }
        return noErr;

    case kAudioUnitProperty_MakeConnection:
        if (inScope != kAudioUnitScope_Input || inElement != 0) return kAudioUnitErr_InvalidScope;
        if (inDataSize < sizeof(AudioUnitConnection)) return kAudio_ParamError;
        inst->input_conn = *(const AudioUnitConnection *)inData;
        if (inst->input_conn.sourceAudioUnit) {
            memset(&inst->input_cb, 0, sizeof(inst->input_cb));
        }
        return noErr;

    case kAudioUnitProperty_BypassEffect:
        if (inDataSize < sizeof(UInt32)) return kAudio_ParamError;
        inst->bypass = *(const UInt32 *)inData;
        fire_prop_changed(inst, kAudioUnitProperty_BypassEffect, kAudioUnitScope_Global, 0);
        return noErr;

    case kAudioUnitProperty_PresentPreset: {
        if (inDataSize < sizeof(AUPreset)) return kAudio_ParamError;
        const AUPreset *p = (const AUPreset *)inData;
        if (p->presetNumber >= 0 && p->presetNumber < EMU_TOTAL_PRESETS) {
            pthread_mutex_lock(&g_dsp_global_lock);
            emu_dsp_load_preset(&inst->dsp, p->presetNumber);
            inst->present_preset_num = p->presetNumber;
            snprintf(inst->present_preset_name, sizeof(inst->present_preset_name),
                     "%s %s", inst->dsp.cur.label, inst->dsp.cur.name);
            pthread_mutex_unlock(&g_dsp_global_lock);
            inst->ui_revision++;
            fire_prop_changed(inst, kAudioUnitProperty_PresentPreset, kAudioUnitScope_Global, 0);
            return noErr;
        } else if (p->presetNumber < 0) {
            /* User preset / unnamed host preset */
            inst->present_preset_num = p->presetNumber;
            if (p->presetName) {
                CFStringGetCString(p->presetName, inst->present_preset_name,
                                   (CFIndex)sizeof(inst->present_preset_name), kCFStringEncodingUTF8);
            } else {
                strlcpy(inst->present_preset_name, "User Preset", sizeof(inst->present_preset_name));
            }
            fire_prop_changed(inst, kAudioUnitProperty_PresentPreset, kAudioUnitScope_Global, 0);
            return noErr;
        }
        return kAudioUnitErr_InvalidPropertyValue;
    }

    case kAudioUnitProperty_ClassInfo: {
        if (inDataSize < sizeof(CFPropertyListRef)) return kAudio_ParamError;
        CFPropertyListRef plist = *(const CFPropertyListRef *)inData;
        if (!plist || CFGetTypeID(plist) != CFDictionaryGetTypeID()) return kAudioUnitErr_InvalidPropertyValue;
        CFDictionaryRef dict = (CFDictionaryRef)plist;

        pthread_mutex_lock(&g_dsp_global_lock);
        CFDataRef blob = (CFDataRef)CFDictionaryGetValue(dict, CFSTR("amperoPresetBlob"));
        if (blob && CFGetTypeID(blob) == CFDataGetTypeID() && CFDataGetLength(blob) == (CFIndex)sizeof(EmuPreset_t)) {
            EmuPreset_t loaded;
            CFDataGetBytes(blob, CFRangeMake(0, (CFIndex)sizeof(EmuPreset_t)), (UInt8 *)&loaded);
            inst->dsp.cur = loaded;
            for (int b = 0; b < EMU_NUM_BLOCKS; b++) {
                emu_dsp_set_block_model(&inst->dsp, b, loaded.model[b]);
                emu_dsp_set_block_enabled(&inst->dsp, b, loaded.enabled[b]);
                for (int k = 0; k < EMU_MAX_PARAMS; k++) {
                    emu_dsp_set_param(&inst->dsp, b, k, loaded.params[b][k]);
                }
            }
        }
        CFNumberRef n_idx = (CFNumberRef)CFDictionaryGetValue(dict, CFSTR("amperoPresetIdx"));
        if (n_idx && CFGetTypeID(n_idx) == CFNumberGetTypeID()) {
            SInt32 idx = 0; CFNumberGetValue(n_idx, kCFNumberSInt32Type, &idx);
            if (idx >= 0 && idx < EMU_TOTAL_PRESETS) inst->dsp.cur_preset_idx = idx;
        }
        CFNumberRef n_mv = (CFNumberRef)CFDictionaryGetValue(dict, CFSTR("amperoMasterVol"));
        if (n_mv && CFGetTypeID(n_mv) == CFNumberGetTypeID()) CFNumberGetValue(n_mv, kCFNumberFloat32Type, &inst->dsp.master_vol);
        CFNumberRef n_ig = (CFNumberRef)CFDictionaryGetValue(dict, CFSTR("amperoInputGain"));
        if (n_ig && CFGetTypeID(n_ig) == CFNumberGetTypeID()) CFNumberGetValue(n_ig, kCFNumberFloat32Type, &inst->dsp.input_gain);
        CFNumberRef n_ex = (CFNumberRef)CFDictionaryGetValue(dict, CFSTR("amperoExpPedal"));
        if (n_ex && CFGetTypeID(n_ex) == CFNumberGetTypeID()) {
            Float32 ev = 1.0f; CFNumberGetValue(n_ex, kCFNumberFloat32Type, &ev);
            emu_dsp_set_exp_pedal(&inst->dsp, ev);
        }
        CFStringRef pname = (CFStringRef)CFDictionaryGetValue(dict, CFSTR(kAUPresetNameKey));
        if (pname && CFGetTypeID(pname) == CFStringGetTypeID()) {
            CFStringGetCString(pname, inst->present_preset_name,
                               (CFIndex)sizeof(inst->present_preset_name), kCFStringEncodingUTF8);
        }
        pthread_mutex_unlock(&g_dsp_global_lock);
        inst->ui_revision++;
        fire_prop_changed(inst, kAudioUnitProperty_ClassInfo, kAudioUnitScope_Global, 0);
        return noErr;
    }

    default:
        return kAudioUnitErr_InvalidProperty;
    }
}

static OSStatus au_AddPropertyListener(void *self, AudioUnitPropertyID inID,
                                       AudioUnitPropertyListenerProc inProc, void *inProcUserData)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    if (!inProc) return kAudio_ParamError;
    if (inst->listener_count < AU_MAX_LISTENERS) {
        inst->listeners[inst->listener_count].prop_id   = inID;
        inst->listeners[inst->listener_count].proc      = inProc;
        inst->listeners[inst->listener_count].user_data = inProcUserData;
        inst->listener_count++;
    }
    return noErr;
}

static OSStatus au_RemovePropertyListener(void *self, AudioUnitPropertyID inID, AudioUnitPropertyListenerProc inProc)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    for (int i = 0; i < inst->listener_count; ) {
        if (inst->listeners[i].prop_id == inID && inst->listeners[i].proc == inProc) {
            inst->listeners[i] = inst->listeners[--inst->listener_count];
        } else {
            i++;
        }
    }
    return noErr;
}

static OSStatus au_RemovePropertyListenerWithUserData(void *self, AudioUnitPropertyID inID,
                                                      AudioUnitPropertyListenerProc inProc, void *inProcUserData)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    for (int i = 0; i < inst->listener_count; ) {
        if (inst->listeners[i].prop_id == inID && inst->listeners[i].proc == inProc && inst->listeners[i].user_data == inProcUserData) {
            inst->listeners[i] = inst->listeners[--inst->listener_count];
        } else {
            i++;
        }
    }
    return noErr;
}

static OSStatus au_AddRenderNotify(void *self, AURenderCallback inProc, void *inProcUserData)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    if (!inProc) return kAudio_ParamError;
    if (inst->render_notify_count < AU_MAX_LISTENERS) {
        inst->render_notifies[inst->render_notify_count].proc      = inProc;
        inst->render_notifies[inst->render_notify_count].user_data = inProcUserData;
        inst->render_notify_count++;
    }
    return noErr;
}

static OSStatus au_RemoveRenderNotify(void *self, AURenderCallback inProc, void *inProcUserData)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    for (int i = 0; i < inst->render_notify_count; ) {
        if (inst->render_notifies[i].proc == inProc && inst->render_notifies[i].user_data == inProcUserData) {
            inst->render_notifies[i] = inst->render_notifies[--inst->render_notify_count];
        } else {
            i++;
        }
    }
    return noErr;
}

static void fire_render_notify(AmperoAuInstance_t *inst, AudioUnitRenderActionFlags flags,
                               const AudioTimeStamp *ts, UInt32 bus, UInt32 frames, AudioBufferList *ioData)
{
    for (int i = 0; i < inst->render_notify_count; i++) {
        AudioUnitRenderActionFlags f = flags;
        inst->render_notifies[i].proc(inst->render_notifies[i].user_data, &f, ts, bus, frames, ioData);
    }
}

static OSStatus au_GetParameter(void *self, AudioUnitParameterID inID, AudioUnitScope inScope,
                                AudioUnitElement inElement, AudioUnitParameterValue *outValue)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    (void)inElement;
    if (inScope != kAudioUnitScope_Global || inID >= kAmperoParam_Count || !outValue) return kAudioUnitErr_InvalidParameter;
    pthread_mutex_lock(&g_dsp_global_lock);
    *outValue = get_param_value(inst, inID);
    pthread_mutex_unlock(&g_dsp_global_lock);
    return noErr;
}

static OSStatus au_SetParameter(void *self, AudioUnitParameterID inID, AudioUnitScope inScope,
                                AudioUnitElement inElement, AudioUnitParameterValue inValue, UInt32 inBufferOffsetInFrames)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    (void)inElement; (void)inBufferOffsetInFrames;
    if (inScope != kAudioUnitScope_Global || inID >= kAmperoParam_Count) return kAudioUnitErr_InvalidParameter;
    pthread_mutex_lock(&g_dsp_global_lock);
    set_param_value(inst, inID, inValue);
    pthread_mutex_unlock(&g_dsp_global_lock);
    return noErr;
}

static OSStatus au_ScheduleParameters(void *self, const AudioUnitParameterEvent *inParameterEvent, UInt32 inNumParamEvents)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    for (UInt32 i = 0; i < inNumParamEvents; i++) {
        if (inParameterEvent[i].eventType == kParameterEvent_Immediate) {
            au_SetParameter(inst, inParameterEvent[i].parameter, inParameterEvent[i].scope,
                            inParameterEvent[i].element, inParameterEvent[i].eventValues.immediate.value, 0);
        }
    }
    return noErr;
}

/* Push 44.1 kHz stereo samples into DSP FIFO, run 64-frame blocks, pull output */
static void push_44k_sample(AmperoAuInstance_t *inst, float l, float r)
{
    uint32_t w = inst->in_wr & AU_FIFO_MASK;
    inst->in_fifo_l[w] = l;
    inst->in_fifo_r[w] = r;
    inst->in_wr++;

    while ((inst->in_wr - inst->in_rd) >= EMU_BLOCK_FRAMES) {
        float in_blk[EMU_BLOCK_FRAMES * 2];
        float out_blk[EMU_BLOCK_FRAMES * 2];
        for (int i = 0; i < EMU_BLOCK_FRAMES; i++) {
            uint32_t rd = inst->in_rd & AU_FIFO_MASK;
            in_blk[2 * i]     = inst->in_fifo_l[rd];
            in_blk[2 * i + 1] = inst->in_fifo_r[rd];
            inst->in_rd++;
        }
        emu_dsp_process_64(&inst->dsp, in_blk, out_blk);
        for (int i = 0; i < EMU_BLOCK_FRAMES; i++) {
            uint32_t ow = inst->out_wr & AU_FIFO_MASK;
            inst->out_fifo_l[ow] = out_blk[2 * i];
            inst->out_fifo_r[ow] = out_blk[2 * i + 1];
            inst->out_wr++;
        }
    }
}

static OSStatus au_Render(void *self, AudioUnitRenderActionFlags *ioActionFlags,
                          const AudioTimeStamp *inTimeStamp, UInt32 inOutputBusNumber,
                          UInt32 inNumberFrames, AudioBufferList *ioData)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    if (inOutputBusNumber != 0 || !ioData || ioData->mNumberBuffers < 1) return kAudio_ParamError;
    if (!inst->initialized) return kAudioUnitErr_Uninitialized;
    if (inNumberFrames > inst->max_frames) return kAudioUnitErr_TooManyFramesToProcess;

    if (inst->render_notify_count > 0) {
        AudioUnitRenderActionFlags pre_flags = (ioActionFlags ? *ioActionFlags : 0) | kAudioUnitRenderAction_PreRender;
        fire_render_notify(inst, pre_flags, inTimeStamp, inOutputBusNumber, inNumberFrames, ioData);
    }

    /* Prepare input buffer list to pull from host */
    if (inst->pull_cap < inNumberFrames) {
        free(inst->pull_l); free(inst->pull_r);
        inst->pull_cap = inNumberFrames;
        inst->pull_l = (float *)calloc(inst->pull_cap, sizeof(float));
        inst->pull_r = (float *)calloc(inst->pull_cap, sizeof(float));
    }

    struct {
        UInt32 mNumberBuffers;
        AudioBuffer mBuffers[2];
    } in_abl;
    in_abl.mNumberBuffers = inst->in_channels;
    in_abl.mBuffers[0].mNumberChannels = 1;
    in_abl.mBuffers[0].mDataByteSize = inNumberFrames * sizeof(float);
    in_abl.mBuffers[0].mData = inst->pull_l;
    if (inst->in_channels >= 2) {
        in_abl.mBuffers[1].mNumberChannels = 1;
        in_abl.mBuffers[1].mDataByteSize = inNumberFrames * sizeof(float);
        in_abl.mBuffers[1].mData = inst->pull_r;
    }

    if (inst->input_conn.sourceAudioUnit) {
        AudioUnitRenderActionFlags pull_flags = 0;
        OSStatus err = AudioUnitRender(
            inst->input_conn.sourceAudioUnit, &pull_flags, inTimeStamp,
            inst->input_conn.sourceOutputNumber, inNumberFrames, (AudioBufferList *)&in_abl);
        if (err != noErr) return err;
    } else if (inst->input_cb.inputProc) {
        AudioUnitRenderActionFlags pull_flags = 0;
        OSStatus err = inst->input_cb.inputProc(
            inst->input_cb.inputProcRefCon, &pull_flags, inTimeStamp, 0, inNumberFrames, (AudioBufferList *)&in_abl);
        if (err != noErr) return err;
    } else {
        memset(inst->pull_l, 0, inNumberFrames * sizeof(float));
        memset(inst->pull_r, 0, inNumberFrames * sizeof(float));
    }

    float *in_l = (float *)in_abl.mBuffers[0].mData;
    float *in_r = (inst->in_channels >= 2) ? (float *)in_abl.mBuffers[1].mData : in_l;

    /* Ensure host provided output pointers (allocate/point if NULL) */
    for (UInt32 ch = 0; ch < ioData->mNumberBuffers; ch++) {
        if (!ioData->mBuffers[ch].mData) {
            ioData->mBuffers[ch].mData = (ch == 0) ? inst->pull_l : inst->pull_r;
        }
        ioData->mBuffers[ch].mDataByteSize = inNumberFrames * sizeof(float);
    }

    float *out_l = (float *)ioData->mBuffers[0].mData;
    float *out_r = (ioData->mNumberBuffers >= 2) ? (float *)ioData->mBuffers[1].mData : NULL;

    /* AU Host Bypass */
    if (inst->bypass) {
        if (out_l != in_l) memcpy(out_l, in_l, inNumberFrames * sizeof(float));
        if (out_r && out_r != in_r) memcpy(out_r, in_r, inNumberFrames * sizeof(float));
        if (inst->render_notify_count > 0) {
            AudioUnitRenderActionFlags post_flags = (ioActionFlags ? *ioActionFlags : 0) | kAudioUnitRenderAction_PostRender;
            fire_render_notify(inst, post_flags, inTimeStamp, inOutputBusNumber, inNumberFrames, ioData);
        }
        return noErr;
    }

    if (ioActionFlags) *ioActionFlags &= (AudioUnitRenderActionFlags)~kAudioUnitRenderAction_OutputIsSilence;

    pthread_mutex_lock(&g_dsp_global_lock);

    if (fabs(inst->sample_rate - 44100.0) < 1.0) {
        /* Direct 44.1 kHz path (zero resampling!) */
        for (UInt32 i = 0; i < inNumberFrames; i++) {
            push_44k_sample(inst, in_l[i], in_r[i]);
            float yl = 0.0f, yr = 0.0f;
            if (inst->out_rd != inst->out_wr) {
                uint32_t rd = inst->out_rd & AU_FIFO_MASK;
                yl = inst->out_fifo_l[rd];
                yr = inst->out_fifo_r[rd];
                inst->out_rd++;
            }
            if (out_r) {
                out_l[i] = yl;
                out_r[i] = yr;
            } else {
                out_l[i] = 0.5f * (yl + yr);
            }
        }
    } else {
        /* Automatic resampling for 48 kHz / 88.2 kHz / 96 kHz DAW sessions */
        double ratio = 44100.0 / inst->sample_rate;
        for (UInt32 i = 0; i < inNumberFrames; i++) {
            float cl = in_l[i], cr = in_r[i];
            inst->rs_in_phase += ratio;
            while (inst->rs_in_phase >= 1.0) {
                inst->rs_in_phase -= 1.0;
                float t = (float)(1.0 - inst->rs_in_phase / ratio);
                if (t < 0.0f) t = 0.0f;
                if (t > 1.0f) t = 1.0f;
                push_44k_sample(inst,
                    inst->rs_in_prev_l + (cl - inst->rs_in_prev_l) * t,
                    inst->rs_in_prev_r + (cr - inst->rs_in_prev_r) * t);
            }
            inst->rs_in_prev_l = cl;
            inst->rs_in_prev_r = cr;

            inst->rs_out_phase += ratio;
            while (inst->rs_out_phase >= 1.0) {
                inst->rs_out_phase -= 1.0;
                if (inst->out_rd != inst->out_wr) {
                    uint32_t rd = inst->out_rd & AU_FIFO_MASK;
                    inst->rs_out_prev_l = inst->out_fifo_l[rd];
                    inst->rs_out_prev_r = inst->out_fifo_r[rd];
                    inst->out_rd++;
                }
            }
            float nxt_l = inst->rs_out_prev_l, nxt_r = inst->rs_out_prev_r;
            if (inst->out_rd != inst->out_wr) {
                uint32_t rd = inst->out_rd & AU_FIFO_MASK;
                nxt_l = inst->out_fifo_l[rd];
                nxt_r = inst->out_fifo_r[rd];
            }
            float frac = (float)inst->rs_out_phase;
            float yl = inst->rs_out_prev_l + (nxt_l - inst->rs_out_prev_l) * frac;
            float yr = inst->rs_out_prev_r + (nxt_r - inst->rs_out_prev_r) * frac;
            if (out_r) { out_l[i] = yl; out_r[i] = yr; }
            else       { out_l[i] = 0.5f * (yl + yr); }
        }
    }

    pthread_mutex_unlock(&g_dsp_global_lock);
    if (inst->render_notify_count > 0) {
        AudioUnitRenderActionFlags post_flags = (ioActionFlags ? *ioActionFlags : 0) | kAudioUnitRenderAction_PostRender;
        fire_render_notify(inst, post_flags, inTimeStamp, inOutputBusNumber, inNumberFrames, ioData);
    }
    return noErr;
}

/* ============================================================================
 * AudioComponentPlugInInterface Dispatch & Factory Function
 * ============================================================================ */

static AudioComponentMethod au_Lookup(SInt16 selector)
{
    switch (selector) {
    case kAudioUnitInitializeSelect:                           return (AudioComponentMethod)au_Initialize;
    case kAudioUnitUninitializeSelect:                         return (AudioComponentMethod)au_Uninitialize;
    case kAudioUnitGetPropertyInfoSelect:                      return (AudioComponentMethod)au_GetPropertyInfo;
    case kAudioUnitGetPropertySelect:                          return (AudioComponentMethod)au_GetProperty;
    case kAudioUnitSetPropertySelect:                          return (AudioComponentMethod)au_SetProperty;
    case kAudioUnitAddPropertyListenerSelect:                  return (AudioComponentMethod)au_AddPropertyListener;
    case kAudioUnitRemovePropertyListenerSelect:               return (AudioComponentMethod)au_RemovePropertyListener;
    case kAudioUnitRemovePropertyListenerWithUserDataSelect:   return (AudioComponentMethod)au_RemovePropertyListenerWithUserData;
    case kAudioUnitAddRenderNotifySelect:                      return (AudioComponentMethod)au_AddRenderNotify;
    case kAudioUnitRemoveRenderNotifySelect:                   return (AudioComponentMethod)au_RemoveRenderNotify;
    case kAudioUnitGetParameterSelect:                         return (AudioComponentMethod)au_GetParameter;
    case kAudioUnitSetParameterSelect:                         return (AudioComponentMethod)au_SetParameter;
    case kAudioUnitScheduleParametersSelect:                   return (AudioComponentMethod)au_ScheduleParameters;
    case kAudioUnitRenderSelect:                               return (AudioComponentMethod)au_Render;
    case kAudioUnitResetSelect:                                return (AudioComponentMethod)au_Reset;
    default:                                                   return NULL;
    }
}

static OSStatus au_Open(void *self, AudioComponentInstance mInstance)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    inst->comp_inst = mInstance;
    inst->max_frames = 4096;
    inst->in_channels = 2;
    inst->out_channels = 2;
    inst->sample_rate = 44100.0;
    inst->bypass = 0;

    pthread_mutex_lock(&g_dsp_global_lock);
    init_dsp_from_bundle(inst);
    inst->present_preset_num = inst->dsp.cur_preset_idx;
    snprintf(inst->present_preset_name, sizeof(inst->present_preset_name),
             "%s %s", inst->dsp.cur.label, inst->dsp.cur.name);
    reset_fifos(inst);
    pthread_mutex_unlock(&g_dsp_global_lock);
    return noErr;
}

static OSStatus au_Close(void *self)
{
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)self;
    free(inst->pull_l);
    free(inst->pull_r);
    free(inst);
    return noErr;
}

__attribute__((visibility("default")))
void *AmperoMiniAUFactory(const AudioComponentDescription *inDesc)
{
    (void)inDesc;
    AmperoAuInstance_t *inst = (AmperoAuInstance_t *)calloc(1, sizeof(AmperoAuInstance_t));
    if (!inst) return NULL;
    inst->iface.Open   = au_Open;
    inst->iface.Close  = au_Close;
    inst->iface.Lookup = au_Lookup;
    return &inst->iface;
}
