/* Multiplatform SDL3 Real-Time Audio I/O, WAV File Player/Renderer, & macOS CoreMIDI Host */
#include "emu_audio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __APPLE__
#include <CoreMIDI/CoreMIDI.h>
#include <CoreFoundation/CoreFoundation.h>
#endif

#define CAP_RING_FRAMES 16384U
#define CAP_RING_MASK   (CAP_RING_FRAMES - 1U)

/* ============================================================================
 * Pure C WAV Reader & Writer (PCM 16/24/32 + IEEE Float 32, Auto-Resample)
 * ============================================================================ */

static int decode_wav_to_stereo_44k(const char *path, float **out_buf, uint32_t *out_frames)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz < 44 || sz > 256 * 1024 * 1024) { fclose(fp); return -1; }

    uint8_t *raw = (uint8_t *)malloc((size_t)sz);
    if (!raw) { fclose(fp); return -1; }
    if ((long)fread(raw, 1, (size_t)sz, fp) != sz) { free(raw); fclose(fp); return -1; }
    fclose(fp);

    if (memcmp(raw, "RIFF", 4) != 0 || memcmp(raw + 8, "WAVE", 4) != 0) {
        free(raw);
        return -1;
    }

    uint16_t fmt = 0, ch = 1, bps = 16;
    uint32_t sr = 44100;
    const uint8_t *pcm = NULL;
    uint32_t pcm_sz = 0;

    long pos = 12;
    while (pos + 8 <= sz) {
        uint32_t csz = (uint32_t)raw[pos+4] | ((uint32_t)raw[pos+5]<<8)
                     | ((uint32_t)raw[pos+6]<<16) | ((uint32_t)raw[pos+7]<<24);
        if (pos + 8 + (long)csz > sz) break;
        if (memcmp(raw + pos, "fmt ", 4) == 0 && csz >= 16) {
            fmt = (uint16_t)(raw[pos+8] | (raw[pos+9]<<8));
            ch  = (uint16_t)(raw[pos+10] | (raw[pos+11]<<8));
            sr  = (uint32_t)raw[pos+12] | ((uint32_t)raw[pos+13]<<8)
                | ((uint32_t)raw[pos+14]<<16) | ((uint32_t)raw[pos+15]<<24);
            bps = (uint16_t)(raw[pos+22] | (raw[pos+23]<<8));
            if (fmt == 0xFFFE && csz >= 40) {
                fmt = (uint16_t)(raw[pos+32] | (raw[pos+33]<<8));
            }
        } else if (memcmp(raw + pos, "data", 4) == 0) {
            pcm = raw + pos + 8;
            pcm_sz = csz;
        }
        pos += 8 + (long)csz + (csz & 1);
    }

    if (!pcm || ch == 0 || sr == 0 || (bps != 16 && bps != 24 && bps != 32)) {
        free(raw);
        return -1;
    }

    uint32_t bytes_per_sample = (uint32_t)(bps / 8);
    uint32_t stride = (uint32_t)ch * bytes_per_sample;
    uint32_t src_frames = pcm_sz / stride;
    if (src_frames == 0) { free(raw); return -1; }

    float *src_st = (float *)malloc((size_t)src_frames * 2 * sizeof(float));
    if (!src_st) { free(raw); return -1; }

    for (uint32_t i = 0; i < src_frames; i++) {
        const uint8_t *f = pcm + i * stride;
        float vals[2] = { 0.0f, 0.0f };
        for (int c = 0; c < 2; c++) {
            int sc = (c < (int)ch) ? c : 0;
            const uint8_t *p = f + (uint32_t)sc * bytes_per_sample;
            if (fmt == 3 && bps == 32) {
                memcpy(&vals[c], p, 4);
            } else if (bps == 16) {
                int16_t v = (int16_t)(p[0] | (p[1] << 8));
                vals[c] = (float)v / 32768.0f;
            } else if (bps == 24) {
                int32_t v = (int32_t)p[0] | ((int32_t)p[1] << 8) | ((int32_t)(int8_t)p[2] << 16);
                vals[c] = (float)v / 8388608.0f;
            } else {
                int32_t v = (int32_t)((uint32_t)p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24));
                vals[c] = (float)v / 2147483648.0f;
            }
        }
        src_st[2 * i]     = vals[0];
        src_st[2 * i + 1] = vals[1];
    }
    free(raw);

    if (sr == EMU_SAMPLE_RATE) {
        *out_buf = src_st;
        *out_frames = src_frames;
        return 0;
    }

    /* Linear resample to 44100 Hz */
    uint32_t dst_frames = (uint32_t)llround((double)src_frames * (double)EMU_SAMPLE_RATE / (double)sr);
    if (dst_frames < 1) dst_frames = 1;
    float *dst_st = (float *)malloc((size_t)dst_frames * 2 * sizeof(float));
    if (!dst_st) { free(src_st); return -1; }

    double ratio = (double)sr / (double)EMU_SAMPLE_RATE;
    for (uint32_t i = 0; i < dst_frames; i++) {
        double sp = (double)i * ratio;
        uint32_t i0 = (uint32_t)sp;
        float t = (float)(sp - (double)i0);
        if (i0 + 1U >= src_frames) {
            dst_st[2 * i]     = src_st[2 * (src_frames - 1)];
            dst_st[2 * i + 1] = src_st[2 * (src_frames - 1) + 1];
        } else {
            dst_st[2 * i]     = src_st[2 * i0]     * (1.0f - t) + src_st[2 * (i0 + 1)]     * t;
            dst_st[2 * i + 1] = src_st[2 * i0 + 1] * (1.0f - t) + src_st[2 * (i0 + 1) + 1] * t;
        }
    }
    free(src_st);
    *out_buf = dst_st;
    *out_frames = dst_frames;
    return 0;
}

static int write_stereo_wav_16bit(const char *path, const float *stereo_lr, uint32_t frames)
{
    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;
    uint32_t data_sz = frames * 4U;
    uint32_t riff_sz = 36U + data_sz;
    uint8_t hdr[44] = {
        'R','I','F','F',
        (uint8_t)(riff_sz), (uint8_t)(riff_sz>>8), (uint8_t)(riff_sz>>16), (uint8_t)(riff_sz>>24),
        'W','A','V','E',
        'f','m','t',' ', 16,0,0,0, 1,0, 2,0,
        (uint8_t)(EMU_SAMPLE_RATE), (uint8_t)(EMU_SAMPLE_RATE>>8), 0, 0,
        (uint8_t)(EMU_SAMPLE_RATE*4), (uint8_t)((EMU_SAMPLE_RATE*4)>>8), (uint8_t)((EMU_SAMPLE_RATE*4)>>16), 0,
        4,0, 16,0,
        'd','a','t','a',
        (uint8_t)(data_sz), (uint8_t)(data_sz>>8), (uint8_t)(data_sz>>16), (uint8_t)(data_sz>>24)
    };
    fwrite(hdr, 1, 44, fp);
    for (uint32_t i = 0; i < frames * 2U; i++) {
        float x = stereo_lr[i];
        if (x >  1.0f) x =  1.0f;
        if (x < -1.0f) x = -1.0f;
        int16_t s = (int16_t)lroundf(x * 32767.0f);
        uint8_t b[2] = { (uint8_t)(s & 0xFF), (uint8_t)((s >> 8) & 0xFF) };
        fwrite(b, 1, 2, fp);
    }
    fclose(fp);
    return 0;
}

/* ============================================================================
 * SDL3 Real-Time Audio Callback (Runs on CoreAudio / ALSA / WASAPI thread)
 * ============================================================================ */

static void SDLCALL audio_capture_cb(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount)
{
    (void)additional_amount;
    EmuAudioHost_t *ah = (EmuAudioHost_t *)userdata;
    if (!ah || total_amount <= 0) return;

    float tmp[512 * 2];
    while (SDL_GetAudioStreamAvailable(stream) >= (int)(64 * 2 * sizeof(float))) {
        int got = SDL_GetAudioStreamData(stream, tmp, (int)sizeof(tmp));
        if (got <= 0) break;
        int frames = got / (int)(2 * sizeof(float));
        for (int i = 0; i < frames; i++) {
            uint32_t idx = ah->cap_wr & CAP_RING_MASK;
            ah->cap_ring[2 * idx]     = tmp[2 * i];
            ah->cap_ring[2 * idx + 1] = tmp[2 * i + 1];
            ah->cap_wr++;
        }
    }
}

static void SDLCALL audio_playback_cb(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount)
{
    (void)total_amount;
    EmuAudioHost_t *ah = (EmuAudioHost_t *)userdata;
    if (!ah || !ah->dsp || additional_amount <= 0) return;

    int frames_needed = additional_amount / (int)(2 * sizeof(float));
    int blocks = (frames_needed + EMU_BLOCK_FRAMES - 1) / EMU_BLOCK_FRAMES;
    if (blocks < 1) blocks = 1;
    if (blocks > 16) blocks = 16;

    float in_blk[EMU_BLOCK_FRAMES * 2];
    float out_blk[EMU_BLOCK_FRAMES * 2];

    SDL_LockMutex(ah->lock);
    uint64_t t0 = SDL_GetPerformanceCounter();
    for (int b = 0; b < blocks; b++) {
        memset(in_blk, 0, sizeof(in_blk));
        if (ah->source == EMU_SRC_SYNTH) {
            if (ah->dsp->test_synth_on) {
                emu_dsp_gen_test_riff(ah->dsp, in_blk);
            }
        } else if (ah->source == EMU_SRC_WAV) {
            if (ah->wav_samples && ah->wav_frames > 0 && ah->wav_playing) {
                for (int i = 0; i < EMU_BLOCK_FRAMES; i++) {
                    if (ah->wav_pos >= ah->wav_frames) {
                        if (ah->wav_loop) ah->wav_pos = 0;
                        else { ah->wav_playing = 0; break; }
                    }
                    in_blk[2 * i]     = ah->wav_samples[2 * ah->wav_pos];
                    in_blk[2 * i + 1] = ah->wav_samples[2 * ah->wav_pos + 1];
                    ah->wav_pos++;
                }
            }
        } else if (ah->source == EMU_SRC_LIVE) {
            uint32_t avail = ah->cap_wr - ah->cap_rd;
            if (avail > 2048U) {
                /* Keep latency tight (~10 ms) */
                ah->cap_rd = ah->cap_wr - 256U;
                avail = 256U;
            }
            for (int i = 0; i < EMU_BLOCK_FRAMES; i++) {
                float l = 0.0f, r = 0.0f;
                if (ah->cap_rd != ah->cap_wr) {
                    uint32_t idx = ah->cap_rd & CAP_RING_MASK;
                    l = ah->cap_ring[2 * idx];
                    r = ah->cap_ring[2 * idx + 1];
                    ah->cap_rd++;
                }
                if (ah->live_mono_ch == 1) { r = l; }
                else if (ah->live_mono_ch == 2) { l = r; }
                in_blk[2 * i]     = l;
                in_blk[2 * i + 1] = r;
            }
        }

        emu_dsp_process_64(ah->dsp, in_blk, out_blk);
        SDL_PutAudioStreamData(stream, out_blk, (int)sizeof(out_blk));
    }
    uint64_t t1 = SDL_GetPerformanceCounter();
    double elapsed_ms = (double)(t1 - t0) * 1000.0 / (double)SDL_GetPerformanceFrequency();
    double budget_ms  = (double)(blocks * EMU_BLOCK_FRAMES) * 1000.0 / (double)EMU_SAMPLE_RATE;
    float load = (budget_ms > 0.0) ? (float)(elapsed_ms / budget_ms * 100.0) : 0.0f;
    ah->dsp->cpu_load_pct = ah->dsp->cpu_load_pct * 0.90f + load * 0.10f;
    SDL_UnlockMutex(ah->lock);
}

/* ============================================================================
 * macOS CoreMIDI Native Input (Zero-Config Whammy / EXP / PC / CC Support)
 * ============================================================================ */

#ifdef __APPLE__
static MIDIClientRef s_midi_client = 0;
static MIDIPortRef   s_midi_in_port = 0;

static void coremidi_read_proc(const MIDIPacketList *pktlist, void *readProcRefCon, void *srcConnRefCon)
{
    (void)srcConnRefCon;
    EmuAudioHost_t *ah = (EmuAudioHost_t *)readProcRefCon;
    if (!ah || !ah->dsp || !ah->lock) return;

    const MIDIPacket *pkt = &pktlist->packet[0];
    SDL_LockMutex(ah->lock);
    for (UInt32 i = 0; i < pktlist->numPackets; i++) {
        const Byte *d = pkt->data;
        UInt16 len = pkt->length;
        UInt16 p = 0;
        while (p < len) {
            uint8_t st = d[p] & 0xF0U;
            if (st == 0xB0U && p + 2 < len) {
                emu_dsp_midi_cc(ah->dsp, d[p + 1], d[p + 2]);
                snprintf(ah->midi_last_msg, sizeof(ah->midi_last_msg), "CC %u = %u", d[p + 1], d[p + 2]);
                p += 3;
            } else if (st == 0xE0U && p + 2 < len) {
                emu_dsp_midi_pitch_bend(ah->dsp, d[p + 1], d[p + 2]);
                snprintf(ah->midi_last_msg, sizeof(ah->midi_last_msg), "PB %u", ((d[p+2]&0x7F)<<7)|(d[p+1]&0x7F));
                p += 3;
            } else if (st == 0xC0U && p + 1 < len) {
                emu_dsp_midi_pc(ah->dsp, d[p + 1]);
                snprintf(ah->midi_last_msg, sizeof(ah->midi_last_msg), "PC %u", d[p + 1]);
                p += 2;
            } else {
                p++;
            }
        }
        pkt = MIDIPacketNext(pkt);
    }
    SDL_UnlockMutex(ah->lock);
}

static void init_coremidi(EmuAudioHost_t *ah)
{
    if (MIDIClientCreate(CFSTR("AmperoMiniEmu"), NULL, NULL, &s_midi_client) != noErr) return;
    if (MIDIInputPortCreate(s_midi_client, CFSTR("In"), coremidi_read_proc, ah, &s_midi_in_port) != noErr) return;
    ItemCount n = MIDIGetNumberOfSources();
    ah->midi_sources = (int)n;
    for (ItemCount i = 0; i < n; i++) {
        MIDIEndpointRef src = MIDIGetSource(i);
        if (src) MIDIPortConnectSource(s_midi_in_port, src, NULL);
    }
}

static void shutdown_coremidi(void)
{
    if (s_midi_in_port) { MIDIPortDispose(s_midi_in_port); s_midi_in_port = 0; }
    if (s_midi_client)  { MIDIClientDispose(s_midi_client); s_midi_client = 0; }
}
#endif

/* ============================================================================
 * Public Lifecycle & Device Selection
 * ============================================================================ */

void emu_audio_refresh_devices(EmuAudioHost_t *ah)
{
    ah->out_dev_count = 0;
    ah->out_devs[0].id = SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK;
    snprintf(ah->out_devs[0].name, sizeof(ah->out_devs[0].name), "Default Output");
    ah->out_dev_count = 1;

    int count = 0;
    SDL_AudioDeviceID *devs = SDL_GetAudioPlaybackDevices(&count);
    if (devs) {
        for (int i = 0; i < count && ah->out_dev_count < EMU_MAX_AUDIO_DEVS; i++) {
            const char *nm = SDL_GetAudioDeviceName(devs[i]);
            ah->out_devs[ah->out_dev_count].id = devs[i];
            snprintf(ah->out_devs[ah->out_dev_count].name, 64, "%.63s", nm ? nm : "Output");
            ah->out_dev_count++;
        }
        SDL_free(devs);
    }

    ah->in_dev_count = 0;
    ah->in_devs[0].id = SDL_AUDIO_DEVICE_DEFAULT_RECORDING;
    snprintf(ah->in_devs[0].name, sizeof(ah->in_devs[0].name), "Default Input");
    ah->in_dev_count = 1;

    count = 0;
    devs = SDL_GetAudioRecordingDevices(&count);
    if (devs) {
        for (int i = 0; i < count && ah->in_dev_count < EMU_MAX_AUDIO_DEVS; i++) {
            const char *nm = SDL_GetAudioDeviceName(devs[i]);
            ah->in_devs[ah->in_dev_count].id = devs[i];
            snprintf(ah->in_devs[ah->in_dev_count].name, 64, "%.63s", nm ? nm : "Input");
            ah->in_dev_count++;
        }
        SDL_free(devs);
    }
}

int emu_audio_select_output(EmuAudioHost_t *ah, int idx)
{
    if (idx < 0 || idx >= ah->out_dev_count) return -1;
    if (ah->out_stream) {
        SDL_DestroyAudioStream(ah->out_stream);
        ah->out_stream = NULL;
    }
    SDL_AudioSpec spec;
    spec.format   = SDL_AUDIO_F32;
    spec.channels = 2;
    spec.freq     = EMU_SAMPLE_RATE;
    ah->out_stream = SDL_OpenAudioDeviceStream(ah->out_devs[idx].id, &spec, audio_playback_cb, ah);
    if (!ah->out_stream) {
        fprintf(stderr, "Audio output open failed (%s): %s\n", ah->out_devs[idx].name, SDL_GetError());
        return -1;
    }
    ah->out_dev_idx = idx;
    SDL_ResumeAudioStreamDevice(ah->out_stream);
    return 0;
}

int emu_audio_select_input(EmuAudioHost_t *ah, int idx)
{
    if (idx < 0 || idx >= ah->in_dev_count) return -1;
    if (ah->in_stream) {
        SDL_DestroyAudioStream(ah->in_stream);
        ah->in_stream = NULL;
    }
    ah->cap_wr = ah->cap_rd = 0;
    SDL_AudioSpec spec;
    spec.format   = SDL_AUDIO_F32;
    spec.channels = 2;
    spec.freq     = EMU_SAMPLE_RATE;
    ah->in_stream = SDL_OpenAudioDeviceStream(ah->in_devs[idx].id, &spec, audio_capture_cb, ah);
    if (!ah->in_stream) {
        fprintf(stderr, "Audio input open warning (%s): %s\n", ah->in_devs[idx].name, SDL_GetError());
        return -1;
    }
    ah->in_dev_idx = idx;
    SDL_ResumeAudioStreamDevice(ah->in_stream);
    return 0;
}

int emu_audio_init(EmuAudioHost_t *ah, EmuDspEngine_t *dsp)
{
    memset(ah, 0, sizeof(*ah));
    ah->dsp = dsp;
    ah->lock = SDL_CreateMutex();
    ah->source = EMU_SRC_SYNTH;
    ah->live_mono_ch = 1; /* Default Ch1 (Left) for guitar audio interfaces */
    ah->wav_loop = 1;
    snprintf(ah->midi_last_msg, sizeof(ah->midi_last_msg), "Ready");

    emu_audio_refresh_devices(ah);
    emu_audio_select_output(ah, 0);
    /* Open capture stream lazily when user switches to LIVE (avoids macOS mic prompt until needed!) */

#ifdef __APPLE__
    init_coremidi(ah);
#endif
    return 0;
}

void emu_audio_shutdown(EmuAudioHost_t *ah)
{
#ifdef __APPLE__
    shutdown_coremidi();
#endif
    if (ah->in_stream)  { SDL_DestroyAudioStream(ah->in_stream);  ah->in_stream  = NULL; }
    if (ah->out_stream) { SDL_DestroyAudioStream(ah->out_stream); ah->out_stream = NULL; }
    if (ah->wav_samples) { free(ah->wav_samples); ah->wav_samples = NULL; }
    if (ah->lock) { SDL_DestroyMutex(ah->lock); ah->lock = NULL; }
}

int emu_audio_load_wav(EmuAudioHost_t *ah, const char *path)
{
    float *buf = NULL;
    uint32_t frames = 0;
    if (decode_wav_to_stereo_44k(path, &buf, &frames) != 0) return -1;

    SDL_LockMutex(ah->lock);
    if (ah->wav_samples) free(ah->wav_samples);
    ah->wav_samples = buf;
    ah->wav_frames  = frames;
    ah->wav_pos     = 0;
    ah->wav_playing = 1;
    ah->source      = EMU_SRC_WAV;
    const char *base = strrchr(path, '/');
    base = base ? (base + 1) : path;
    snprintf(ah->wav_filename, sizeof(ah->wav_filename), "%.127s", base);
    SDL_UnlockMutex(ah->lock);
    return 0;
}

int emu_audio_render_wav(EmuDspEngine_t *dsp, const char *in_wav, const char *out_wav)
{
    float *in_buf = NULL;
    uint32_t frames = 0;
    if (decode_wav_to_stereo_44k(in_wav, &in_buf, &frames) != 0) {
        fprintf(stderr, "Failed to read input WAV: %s\n", in_wav);
        return -1;
    }
    uint32_t padded = ((frames + EMU_BLOCK_FRAMES - 1U) / EMU_BLOCK_FRAMES) * EMU_BLOCK_FRAMES;
    float *out_buf = (float *)calloc((size_t)padded * 2, sizeof(float));
    if (!out_buf) { free(in_buf); return -1; }

    for (uint32_t off = 0; off < padded; off += EMU_BLOCK_FRAMES) {
        float blk_in[EMU_BLOCK_FRAMES * 2];
        memset(blk_in, 0, sizeof(blk_in));
        for (uint32_t i = 0; i < EMU_BLOCK_FRAMES && (off + i) < frames; i++) {
            blk_in[2 * i]     = in_buf[2 * (off + i)];
            blk_in[2 * i + 1] = in_buf[2 * (off + i) + 1];
        }
        emu_dsp_process_64(dsp, blk_in, out_buf + off * 2U);
    }

    int rc = write_stereo_wav_16bit(out_wav, out_buf, frames);
    free(in_buf);
    free(out_buf);
    return rc;
}
