/* Multiplatform SDL3 Real-Time Audio I/O, WAV File Player/Renderer, & macOS CoreMIDI Host */
#ifndef EMU_AUDIO_H_
#define EMU_AUDIO_H_

#include <SDL3/SDL.h>
#include "emu_dsp.h"

typedef enum {
    EMU_SRC_SYNTH = 0,  /* Built-in Karplus-Strong polyphonic DI guitar riff */
    EMU_SRC_LIVE  = 1,  /* Real-time sound card / audio interface input */
    EMU_SRC_WAV   = 2,  /* Loaded WAV file player (looping) */
} EmuAudioSource_t;

#define EMU_MAX_AUDIO_DEVS 24

typedef struct {
    SDL_AudioDeviceID id;
    char              name[64];
} EmuAudioDevInfo_t;

typedef struct {
    EmuDspEngine_t    *dsp;
    SDL_Mutex         *lock;

    SDL_AudioStream   *out_stream;
    SDL_AudioStream   *in_stream;

    EmuAudioDevInfo_t  out_devs[EMU_MAX_AUDIO_DEVS];
    int                out_dev_count;
    int                out_dev_idx;

    EmuAudioDevInfo_t  in_devs[EMU_MAX_AUDIO_DEVS];
    int                in_dev_count;
    int                in_dev_idx;

    EmuAudioSource_t   source;
    int                live_mono_ch; /* 0 = L+R sum, 1 = Left/Ch1 only, 2 = Right/Ch2 only */

    /* Loaded WAV playback buffer (stereo interleaved float @ 44100 Hz) */
    float             *wav_samples;
    uint32_t           wav_frames;
    uint32_t           wav_pos;
    int                wav_playing;
    int                wav_loop;
    char               wav_filename[128];

    /* Live capture ring buffer (stereo interleaved float) */
    float              cap_ring[16384 * 2];
    uint32_t           cap_wr;
    uint32_t           cap_rd;

    /* CoreMIDI status */
    int                midi_sources;
    char               midi_last_msg[64];
} EmuAudioHost_t;

int  emu_audio_init(EmuAudioHost_t *ah, EmuDspEngine_t *dsp);
void emu_audio_shutdown(EmuAudioHost_t *ah);
void emu_audio_refresh_devices(EmuAudioHost_t *ah);
int  emu_audio_select_output(EmuAudioHost_t *ah, int idx);
int  emu_audio_select_input(EmuAudioHost_t *ah, int idx);

/* Load WAV audio file (PCM 16/24/32 or Float32, any sample rate -> resampled to 44.1 kHz stereo) */
int  emu_audio_load_wav(EmuAudioHost_t *ah, const char *path);

/* Offline batch WAV render through active DSP engine */
int  emu_audio_render_wav(EmuDspEngine_t *dsp, const char *in_wav, const char *out_wav);

#endif /* EMU_AUDIO_H_ */
