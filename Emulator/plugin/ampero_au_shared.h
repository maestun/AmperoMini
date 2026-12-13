/* Shared internal bridge between AmperoMini Audio Unit DSP core and Cocoa NSView UI */
#ifndef AMPERO_AU_SHARED_H_
#define AMPERO_AU_SHARED_H_

#include <AudioUnit/AudioUnit.h>
#include <pthread.h>
#include <stdint.h>
#include "emu_dsp.h"

/* Exposed AU Parameters (automatable in GarageBand / Logic Pro / Reaper) */
enum {
    kAmperoParam_ExpPedal    = 0,  /* 0..100 % (sweeps EXP1 target / Poly Whammy) */
    kAmperoParam_InputGain   = 1,  /* 25..400 % */
    kAmperoParam_MasterVol   = 2,  /* 0..100 % */
    kAmperoParam_PatchVol    = 3,  /* 0..100 */
    kAmperoParam_Bypass      = 4,  /* 0=Active, 1=Bypass */
    kAmperoParam_WhammyShift = 5,  /* 0..49 (-24..+24 st, 49=Dive) */
    kAmperoParam_WhammyMix   = 6,  /* 0..100 % */
    kAmperoParam_Count       = 7
};

/* Private AU property to share live DSP state with Cocoa NSView */
enum {
    kAmperoProp_InstancePtr = 64001
};

#define AU_FIFO_CAP 4096U
#define AU_FIFO_MASK (AU_FIFO_CAP - 1U)

#define AU_MAX_LISTENERS 32

typedef struct {
    AudioUnitPropertyID           prop_id;
    AudioUnitPropertyListenerProc proc;
    void                         *user_data;
} AmperoAuListener_t;

typedef struct {
    AURenderCallback              proc;
    void                         *user_data;
} AmperoAuRenderNotify_t;

typedef struct {
    AudioComponentPlugInInterface iface;
    AudioComponentInstance        comp_inst;
    pthread_mutex_t               lock;

    EmuDspEngine_t                dsp;
    int                           initialized;
    UInt32                        max_frames;
    UInt32                        in_channels;
    UInt32                        out_channels;
    Float64                       sample_rate;
    UInt32                        bypass;

    AURenderCallbackStruct        input_cb;
    AudioUnitConnection           input_conn;
    SInt32                        present_preset_num;
    char                          present_preset_name[64];

    AmperoAuListener_t            listeners[AU_MAX_LISTENERS];
    int                           listener_count;
    AmperoAuRenderNotify_t        render_notifies[AU_MAX_LISTENERS];
    int                           render_notify_count;

    /* 64-frame DSP staging FIFOs (non-blocking variable slice support) */
    float                         in_fifo_l[AU_FIFO_CAP];
    float                         in_fifo_r[AU_FIFO_CAP];
    uint32_t                      in_wr, in_rd;

    float                         out_fifo_l[AU_FIFO_CAP];
    float                         out_fifo_r[AU_FIFO_CAP];
    uint32_t                      out_wr, out_rd;

    /* Simple linear resampler state when host SR != 44100 Hz */
    double                        rs_in_phase;
    float                         rs_in_prev_l, rs_in_prev_r;
    double                        rs_out_phase;
    float                         rs_out_prev_l, rs_out_prev_r;

    /* Scratch render pull buffer */
    float                        *pull_l;
    float                        *pull_r;
    UInt32                        pull_cap;

    /* Property change notification callback (optional) */
    uint32_t                      ui_revision;
} AmperoAuInstance_t;

/* Called by Cocoa UI when user edits parameters inside plugin view */
void ampero_au_notify_ui_change(AmperoAuInstance_t *inst);

#endif /* AMPERO_AU_SHARED_H_ */
