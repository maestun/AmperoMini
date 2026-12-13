/* Hotone Ampero Mini — Native macOS Cocoa Audio Unit View (GarageBand / Logic Pro)
 * Implements <AUCocoaUIBase> with a sleek dark Ampero Mini pedalboard UI. */

#import <Cocoa/Cocoa.h>
#import <AudioUnit/AudioUnit.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <math.h>
#import <stdio.h>

#include "ampero_au_shared.h"
#include "emu_cab_ir.h"

static NSColor *amperoBlockColor(int b) {
    static const CGFloat rgb[EMU_NUM_BLOCKS][3] = {
        { 0.20, 0.78, 0.85 }, /* FX1 Cyan */
        { 0.95, 0.58, 0.17 }, /* FX2 Amber */
        { 0.89, 0.25, 0.30 }, /* AMP Crimson */
        { 0.24, 0.73, 0.60 }, /* NR Teal */
        { 0.88, 0.73, 0.25 }, /* CAB Gold */
        { 0.32, 0.81, 0.40 }, /* EQ Emerald */
        { 0.69, 0.41, 0.96 }, /* FX3 Violet */
        { 0.28, 0.57, 0.97 }, /* DLY Sky */
        { 0.46, 0.49, 0.99 }, /* REVB Indigo */
    };
    if (b < 0 || b >= EMU_NUM_BLOCKS) b = 0;
    return [NSColor colorWithCalibratedRed:rgb[b][0] green:rgb[b][1] blue:rgb[b][2] alpha:1.0];
}

@interface AmperoMiniAUView : NSView {
    AudioUnit           _au;
    AmperoAuInstance_t *_inst;
    int                 _selectedBlock;
    uint32_t            _lastRev;
    NSTimer            *_timer;

    /* Top controls */
    NSPopUpButton *_presetPopup;
    NSSlider      *_inGainSlider;
    NSSlider      *_masterVolSlider;
    NSButton      *_bypassBtn;

    /* 9 Signal Chain buttons (indexed by chain position 0..8) */
    NSButton      *_chainBtns[EMU_NUM_BLOCKS];

    /* Block editor controls */
    NSButton      *_blockOnBtn;
    NSPopUpButton *_modelPopup;
    NSTextField   *_blockHeaderLbl;

    /* Parameter controls (up to 15) */
    NSTextField   *_paramNameLbls[EMU_MAX_PARAMS];
    NSSlider      *_paramSliders[EMU_MAX_PARAMS];
    NSTextField   *_paramValLbls[EMU_MAX_PARAMS];

    /* Right-side EXP1 Pedal */
    NSSlider      *_expSlider;
    NSTextField   *_expValLbl;
    NSTextField   *_expTargetLbl;

    /* Live VU Bars */
    NSLevelIndicator *_vuIn;
    NSLevelIndicator *_vuOutL;
    NSLevelIndicator *_vuOutR;
}
- (instancetype)initWithFrame:(NSRect)frame audioUnit:(AudioUnit)au;
@end

@implementation AmperoMiniAUView

- (BOOL)isFlipped { return YES; }

- (NSTextField *)makeLabel:(NSRect)frame text:(NSString *)txt size:(CGFloat)sz bold:(BOOL)bold color:(NSColor *)col align:(NSTextAlignment)al {
    NSTextField *tf = [[NSTextField alloc] initWithFrame:frame];
    [tf setStringValue:txt];
    [tf setBezeled:NO];
    [tf setDrawsBackground:NO];
    [tf setEditable:NO];
    [tf setSelectable:NO];
    [tf setAlignment:al];
    [tf setTextColor:col];
    [tf setFont:bold ? [NSFont boldSystemFontOfSize:sz] : [NSFont systemFontOfSize:sz]];
    return tf;
}

- (NSButton *)makeBtn:(NSRect)frame title:(NSString *)t action:(SEL)sel tag:(NSInteger)tag {
    NSButton *b = [[NSButton alloc] initWithFrame:frame];
    [b setTitle:t];
    [b setBezelStyle:NSBezelStyleRounded];
    [b setTarget:self];
    [b setAction:sel];
    [b setTag:tag];
    return b;
}

- (instancetype)initWithFrame:(NSRect)frame audioUnit:(AudioUnit)au {
    self = [super initWithFrame:frame];
    if (!self) return nil;
    _au = au;
    _selectedBlock = 0;
    _lastRev = 0xFFFFFFFFU;

    UInt32 sz = sizeof(void *);
    void *ptr = NULL;
    if (AudioUnitGetProperty(_au, kAmperoProp_InstancePtr, kAudioUnitScope_Global, 0, &ptr, &sz) == noErr) {
        _inst = (AmperoAuInstance_t *)ptr;
    }

    NSColor *gold  = [NSColor colorWithCalibratedRed:0.93 green:0.70 blue:0.28 alpha:1.0];
    NSColor *light = [NSColor colorWithCalibratedRed:0.92 green:0.94 blue:0.98 alpha:1.0];
    NSColor *muted = [NSColor colorWithCalibratedRed:0.65 green:0.70 blue:0.78 alpha:1.0];

    /* ---- 1. Top Brand & Preset Bar ---- */
    [self addSubview:[self makeLabel:NSMakeRect(16, 12, 210, 24) text:@"HOTONE  AMPERO MINI" size:15 bold:YES color:gold align:NSTextAlignmentLeft]];
    [self addSubview:[self makeLabel:NSMakeRect(16, 33, 220, 16) text:@"Audio Unit DSP  (151 Stock + Custom FX)" size:10 bold:NO color:muted align:NSTextAlignmentLeft]];

    [self addSubview:[self makeBtn:NSMakeRect(236, 14, 32, 26) title:@"<" action:@selector(onPresetPrev:) tag:0]];
    _presetPopup = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(272, 14, 224, 26) pullsDown:NO];
    [_presetPopup setTarget:self];
    [_presetPopup setAction:@selector(onPresetChanged:)];
    if (_inst) {
        for (int i = 0; i < EMU_TOTAL_PRESETS; i++) {
            NSString *item = [NSString stringWithFormat:@"%s  %s", _inst->dsp.bank[i].label, _inst->dsp.bank[i].name];
            [_presetPopup addItemWithTitle:item];
        }
    }
    [self addSubview:_presetPopup];
    [self addSubview:[self makeBtn:NSMakeRect(500, 14, 32, 26) title:@">" action:@selector(onPresetNext:) tag:0]];

    [self addSubview:[self makeLabel:NSMakeRect(544, 10, 56, 14) text:@"IN GAIN" size:9 bold:YES color:muted align:NSTextAlignmentCenter]];
    _inGainSlider = [[NSSlider alloc] initWithFrame:NSMakeRect(540, 24, 68, 20)];
    [_inGainSlider setMinValue:25.0]; [_inGainSlider setMaxValue:400.0]; [_inGainSlider setDoubleValue:100.0];
    [_inGainSlider setTarget:self]; [_inGainSlider setAction:@selector(onInGainChanged:)];
    [self addSubview:_inGainSlider];

    [self addSubview:[self makeLabel:NSMakeRect(618, 10, 62, 14) text:@"MASTER" size:9 bold:YES color:muted align:NSTextAlignmentCenter]];
    _masterVolSlider = [[NSSlider alloc] initWithFrame:NSMakeRect(614, 24, 72, 20)];
    [_masterVolSlider setMinValue:0.0]; [_masterVolSlider setMaxValue:100.0]; [_masterVolSlider setDoubleValue:78.0];
    [_masterVolSlider setTarget:self]; [_masterVolSlider setAction:@selector(onMasterVolChanged:)];
    [self addSubview:_masterVolSlider];

    _bypassBtn = [self makeBtn:NSMakeRect(698, 14, 106, 26) title:@"ACTIVE" action:@selector(onBypassToggle:) tag:0];
    [self addSubview:_bypassBtn];

    /* ---- 2. 9-Block Signal Chain Bar ---- */
    [self addSubview:[self makeLabel:NSMakeRect(16, 58, 520, 16) text:@"SIGNAL CHAIN (click block to edit)" size:10 bold:YES color:muted align:NSTextAlignmentLeft]];
    for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
        NSButton *cb = [[NSButton alloc] initWithFrame:NSMakeRect(16 + pos * 74, 76, 70, 54)];
        [cb setBezelStyle:NSBezelStyleRegularSquare];
        [cb setTarget:self];
        [cb setAction:@selector(onChainClick:)];
        [cb setTag:pos];
        [cb setFont:[NSFont boldSystemFontOfSize:10]];
        _chainBtns[pos] = cb;
        [self addSubview:cb];
    }

    /* ---- 3. Selected Block Header & Model Picker ---- */
    _blockHeaderLbl = [self makeLabel:NSMakeRect(16, 142, 110, 24) text:@"FX1" size:14 bold:YES color:gold align:NSTextAlignmentLeft];
    [self addSubview:_blockHeaderLbl];

    _blockOnBtn = [self makeBtn:NSMakeRect(108, 140, 66, 26) title:@"ON" action:@selector(onBlockEnableToggle:) tag:0];
    [self addSubview:_blockOnBtn];

    [self addSubview:[self makeBtn:NSMakeRect(180, 140, 38, 26) title:@"<<" action:@selector(onChainMoveLeft:) tag:0]];
    [self addSubview:[self makeBtn:NSMakeRect(220, 140, 38, 26) title:@">>" action:@selector(onChainMoveRight:) tag:0]];

    [self addSubview:[self makeBtn:NSMakeRect(268, 140, 30, 26) title:@"<" action:@selector(onModelPrev:) tag:0]];
    _modelPopup = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(302, 140, 342, 26) pullsDown:NO];
    [_modelPopup setTarget:self];
    [_modelPopup setAction:@selector(onModelChanged:)];
    [self addSubview:_modelPopup];
    [self addSubview:[self makeBtn:NSMakeRect(648, 140, 30, 26) title:@">" action:@selector(onModelNext:) tag:0]];

    /* ---- 4. Parameter Sliders Grid (up to 15 parameters, 3 rows x 5 cols) ---- */
    for (int p = 0; p < EMU_MAX_PARAMS; p++) {
        int col = p % 5;
        int row = p / 5;
        CGFloat x = 18 + col * 132;
        CGFloat y = 180 + row * 80;

        _paramNameLbls[p] = [self makeLabel:NSMakeRect(x, y, 124, 16) text:@"" size:11 bold:YES color:light align:NSTextAlignmentCenter];
        _paramSliders[p]  = [[NSSlider alloc] initWithFrame:NSMakeRect(x + 6, y + 18, 112, 22)];
        [_paramSliders[p] setTarget:self];
        [_paramSliders[p] setAction:@selector(onParamSlider:)];
        [_paramSliders[p] setTag:p];
        _paramValLbls[p]  = [self makeLabel:NSMakeRect(x, y + 42, 124, 16) text:@"" size:11 bold:NO color:gold align:NSTextAlignmentCenter];

        [self addSubview:_paramNameLbls[p]];
        [self addSubview:_paramSliders[p]];
        [self addSubview:_paramValLbls[p]];
    }

    /* ---- 5. Right-Side EXP1 / Whammy Pedal ---- */
    [self addSubview:[self makeLabel:NSMakeRect(694, 62, 114, 18) text:@"EXP1 PEDAL" size:12 bold:YES color:gold align:NSTextAlignmentCenter]];
    _expTargetLbl = [self makeLabel:NSMakeRect(692, 80, 118, 28) text:@"Poly Whammy" size:10 bold:NO color:muted align:NSTextAlignmentCenter];
    [self addSubview:_expTargetLbl];

    _expSlider = [[NSSlider alloc] initWithFrame:NSMakeRect(738, 114, 28, 268)];
    [_expSlider setMinValue:0.0]; [_expSlider setMaxValue:100.0]; [_expSlider setDoubleValue:100.0];
    [_expSlider setTarget:self]; [_expSlider setAction:@selector(onExpChanged:)];
    [self addSubview:_expSlider];

    _expValLbl = [self makeLabel:NSMakeRect(694, 386, 114, 22) text:@"100%" size:15 bold:YES color:light align:NSTextAlignmentCenter];
    [self addSubview:_expValLbl];

    [self addSubview:[self makeBtn:NSMakeRect(696, 412, 110, 24) title:@"Link Whammy" action:@selector(onQuickLinkWhammy:) tag:0]];

    /* ---- 6. Bottom Live VU Meters ---- */
    [self addSubview:[self makeLabel:NSMakeRect(16, 434, 42, 16) text:@"IN" size:10 bold:YES color:muted align:NSTextAlignmentLeft]];
    _vuIn = [[NSLevelIndicator alloc] initWithFrame:NSMakeRect(46, 434, 190, 16)];
    [_vuIn setMinValue:0.0]; [_vuIn setMaxValue:1.0]; [_vuIn setWarningValue:0.75]; [_vuIn setCriticalValue:0.92];
    [self addSubview:_vuIn];

    [self addSubview:[self makeLabel:NSMakeRect(252, 434, 42, 16) text:@"OUT L" size:10 bold:YES color:muted align:NSTextAlignmentLeft]];
    _vuOutL = [[NSLevelIndicator alloc] initWithFrame:NSMakeRect(298, 434, 175, 16)];
    [_vuOutL setMinValue:0.0]; [_vuOutL setMaxValue:1.0]; [_vuOutL setWarningValue:0.75]; [_vuOutL setCriticalValue:0.92];
    [self addSubview:_vuOutL];

    [self addSubview:[self makeLabel:NSMakeRect(486, 434, 42, 16) text:@"OUT R" size:10 bold:YES color:muted align:NSTextAlignmentLeft]];
    _vuOutR = [[NSLevelIndicator alloc] initWithFrame:NSMakeRect(532, 434, 175, 16)];
    [_vuOutR setMinValue:0.0]; [_vuOutR setMaxValue:1.0]; [_vuOutR setWarningValue:0.75]; [_vuOutR setCriticalValue:0.92];
    [self addSubview:_vuOutR];

    [self refreshFullUI];

    _timer = [NSTimer scheduledTimerWithTimeInterval:(1.0 / 25.0) target:self selector:@selector(onTick:) userInfo:nil repeats:YES];
    return self;
}

- (void)dealloc {
    [_timer invalidate];
    _timer = nil;
}

- (void)drawRect:(NSRect)dirtyRect {
    (void)dirtyRect;
    [[NSColor colorWithCalibratedRed:0.10 green:0.11 blue:0.14 alpha:1.0] setFill];
    NSRectFill(self.bounds);

    /* Subtle dark panels */
    [[NSColor colorWithCalibratedRed:0.15 green:0.16 blue:0.20 alpha:1.0] setFill];
    NSRectFill(NSMakeRect(10, 6, 800, 48));
    NSRectFill(NSMakeRect(10, 136, 672, 286));
    NSRectFill(NSMakeRect(688, 58, 122, 386));
}

- (void)rebuildModelPopup {
    if (!_inst) return;
    [_modelPopup removeAllItems];
    int b = _selectedBlock;
    uint16_t cnt = g_emu_block_effect_counts[b];
    for (uint16_t i = 0; i < cnt; i++) {
        const char *nm = (b == 4) ? emu_cab_get_slot_name((int)i) : g_emu_block_effects[b][i].name;
        NSString *s = [NSString stringWithFormat:@"%02u  %s%s", (unsigned)(i + 1), nm,
                       g_emu_block_effects[b][i].is_custom ? "  [CUSTOM]" : ""];
        [_modelPopup addItemWithTitle:s];
    }
    uint16_t curm = _inst->dsp.cur.model[b];
    if (curm < cnt) [_modelPopup selectItemAtIndex:curm];
}

- (void)refreshFullUI {
    if (!_inst) return;
    EmuDspEngine_t *dsp = &_inst->dsp;
    _lastRev = _inst->ui_revision;

    if (dsp->cur_preset_idx >= 0 && dsp->cur_preset_idx < EMU_TOTAL_PRESETS) {
        [_presetPopup selectItemAtIndex:dsp->cur_preset_idx];
    }
    [_inGainSlider setDoubleValue:dsp->input_gain * 100.0];
    [_masterVolSlider setDoubleValue:dsp->master_vol * 100.0];
    [_bypassBtn setTitle:dsp->global_bypass ? @"BYPASSED" : @"ACTIVE"];

    /* Refresh 9 chain tiles */
    for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
        int b = dsp->cur.order[pos];
        int on = dsp->cur.enabled[b];
        const char *mname = (b == 4) ? emu_cab_get_slot_name((int)dsp->cur.model[b])
                                     : g_emu_block_effects[b][dsp->cur.model[b]].name;
        NSString *selMark = (b == _selectedBlock) ? @"▶ " : @"";
        NSString *lbl = [NSString stringWithFormat:@"%@%s\n%s\n%.7s",
                         selMark, g_emu_block_names[b], on ? "● ON" : "○ OFF", mname];
        [_chainBtns[pos] setTitle:lbl];
        [_chainBtns[pos] setContentTintColor:on ? amperoBlockColor(b) : [NSColor grayColor]];
    }

    int b = _selectedBlock;
    uint16_t m = dsp->cur.model[b];
    const EmuEffectDesc_t *d = &g_emu_block_effects[b][m];
    [_blockHeaderLbl setStringValue:[NSString stringWithFormat:@"%s BLOCK", g_emu_block_names[b]]];
    [_blockHeaderLbl setTextColor:amperoBlockColor(b)];
    [_blockOnBtn setTitle:dsp->cur.enabled[b] ? @"● ON" : @"○ OFF"];
    [self rebuildModelPopup];

    /* Refresh parameter sliders */
    for (int p = 0; p < EMU_MAX_PARAMS; p++) {
        BOOL vis = (p < d->num_params);
        [_paramNameLbls[p] setHidden:!vis];
        [_paramSliders[p]  setHidden:!vis];
        [_paramValLbls[p]  setHidden:!vis];
        if (vis) {
            [_paramNameLbls[p] setStringValue:[NSString stringWithUTF8String:d->param_names[p]]];
            uint16_t mx = d->param_max[p] ? d->param_max[p] : 100U;
            [_paramSliders[p] setMinValue:0.0];
            [_paramSliders[p] setMaxValue:(double)mx];
            [_paramSliders[p] setDoubleValue:(double)dsp->cur.params[b][p]];
            char vbuf[32];
            emu_format_param_value(b, m, p, dsp->cur.params[b][p], vbuf, sizeof(vbuf));
            [_paramValLbls[p] setStringValue:[NSString stringWithUTF8String:vbuf]];
        }
    }

    /* EXP1 pedal */
    [_expSlider setDoubleValue:dsp->exp_pedal * 100.0];
    [_expValLbl setStringValue:[NSString stringWithFormat:@"%d%%", (int)lroundf(dsp->exp_pedal * 100.0f)]];
    if (dsp->cur.exp_mode == 1) {
        int eb = dsp->cur.exp_block, ep = dsp->cur.exp_param;
        const EmuEffectDesc_t *ed = &g_emu_block_effects[eb][dsp->cur.model[eb]];
        [_expTargetLbl setStringValue:[NSString stringWithFormat:@"%s: %s",
                                       g_emu_block_names[eb], (ep < ed->num_params) ? ed->param_names[ep] : "-"]];
    } else {
        [_expTargetLbl setStringValue:@"Master Volume"];
    }
}

- (void)onTick:(NSTimer *)t {
    (void)t;
    if (!_inst) return;
    [_vuIn   setDoubleValue:fminf(1.0f, _inst->dsp.meter_in)];
    [_vuOutL setDoubleValue:fminf(1.0f, _inst->dsp.meter_out_l)];
    [_vuOutR setDoubleValue:fminf(1.0f, _inst->dsp.meter_out_r)];
    if (_inst->ui_revision != _lastRev) {
        [self refreshFullUI];
    }
}

/* ---- Actions ---- */
- (void)onPresetPrev:(id)sender {
    (void)sender; if (!_inst) return;
    emu_dsp_load_preset(&_inst->dsp, _inst->dsp.cur_preset_idx - 1);
    ampero_au_notify_ui_change(_inst);
    [self refreshFullUI];
}
- (void)onPresetNext:(id)sender {
    (void)sender; if (!_inst) return;
    emu_dsp_load_preset(&_inst->dsp, _inst->dsp.cur_preset_idx + 1);
    ampero_au_notify_ui_change(_inst);
    [self refreshFullUI];
}
- (void)onPresetChanged:(id)sender {
    (void)sender; if (!_inst) return;
    int idx = (int)[_presetPopup indexOfSelectedItem];
    emu_dsp_load_preset(&_inst->dsp, idx);
    ampero_au_notify_ui_change(_inst);
    [self refreshFullUI];
}
- (void)onInGainChanged:(id)sender {
    AudioUnitSetParameter(_au, kAmperoParam_InputGain, kAudioUnitScope_Global, 0, (Float32)[sender doubleValue], 0);
}
- (void)onMasterVolChanged:(id)sender {
    AudioUnitSetParameter(_au, kAmperoParam_MasterVol, kAudioUnitScope_Global, 0, (Float32)[sender doubleValue], 0);
}
- (void)onBypassToggle:(id)sender {
    (void)sender; if (!_inst) return;
    Float32 nv = _inst->dsp.global_bypass ? 0.0f : 1.0f;
    AudioUnitSetParameter(_au, kAmperoParam_Bypass, kAudioUnitScope_Global, 0, nv, 0);
    [self refreshFullUI];
}
- (void)onChainClick:(id)sender {
    if (!_inst) return;
    int pos = (int)[sender tag];
    int b = _inst->dsp.cur.order[pos];
    if (_selectedBlock == b) {
        /* Second click on active block toggles ON/OFF */
        emu_dsp_set_block_enabled(&_inst->dsp, b, !_inst->dsp.cur.enabled[b]);
    } else {
        _selectedBlock = b;
    }
    [self refreshFullUI];
}
- (void)onBlockEnableToggle:(id)sender {
    (void)sender; if (!_inst) return;
    emu_dsp_set_block_enabled(&_inst->dsp, _selectedBlock, !_inst->dsp.cur.enabled[_selectedBlock]);
    [self refreshFullUI];
}
- (void)onChainMoveLeft:(id)sender {
    (void)sender; if (!_inst) return;
    for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
        if (_inst->dsp.cur.order[pos] == _selectedBlock) {
            emu_dsp_move_block_in_chain(&_inst->dsp, pos, -1);
            break;
        }
    }
    [self refreshFullUI];
}
- (void)onChainMoveRight:(id)sender {
    (void)sender; if (!_inst) return;
    for (int pos = 0; pos < EMU_NUM_BLOCKS; pos++) {
        if (_inst->dsp.cur.order[pos] == _selectedBlock) {
            emu_dsp_move_block_in_chain(&_inst->dsp, pos, +1);
            break;
        }
    }
    [self refreshFullUI];
}
- (void)onModelPrev:(id)sender {
    (void)sender; if (!_inst) return;
    uint16_t cnt = g_emu_block_effect_counts[_selectedBlock];
    uint16_t cur = _inst->dsp.cur.model[_selectedBlock];
    emu_dsp_set_block_model(&_inst->dsp, _selectedBlock, (cur == 0) ? (uint16_t)(cnt - 1) : (uint16_t)(cur - 1));
    [self refreshFullUI];
}
- (void)onModelNext:(id)sender {
    (void)sender; if (!_inst) return;
    uint16_t cnt = g_emu_block_effect_counts[_selectedBlock];
    emu_dsp_set_block_model(&_inst->dsp, _selectedBlock, (uint16_t)((_inst->dsp.cur.model[_selectedBlock] + 1) % cnt));
    [self refreshFullUI];
}
- (void)onModelChanged:(id)sender {
    (void)sender; if (!_inst) return;
    int idx = (int)[_modelPopup indexOfSelectedItem];
    if (idx >= 0) {
        emu_dsp_set_block_model(&_inst->dsp, _selectedBlock, (uint16_t)idx);
        emu_dsp_set_block_enabled(&_inst->dsp, _selectedBlock, 1);
        [self refreshFullUI];
    }
}
- (void)onParamSlider:(id)sender {
    if (!_inst) return;
    int p = (int)[sender tag];
    uint16_t v = (uint16_t)lround([sender doubleValue]);
    emu_dsp_set_param(&_inst->dsp, _selectedBlock, p, v);
    char vbuf[32];
    emu_format_param_value(_selectedBlock, _inst->dsp.cur.model[_selectedBlock], p, v, vbuf, sizeof(vbuf));
    [_paramValLbls[p] setStringValue:[NSString stringWithUTF8String:vbuf]];
}
- (void)onExpChanged:(id)sender {
    Float32 pct = (Float32)[sender doubleValue];
    AudioUnitSetParameter(_au, kAmperoParam_ExpPedal, kAudioUnitScope_Global, 0, pct, 0);
    [_expValLbl setStringValue:[NSString stringWithFormat:@"%d%%", (int)lroundf(pct)]];
}
- (void)onQuickLinkWhammy:(id)sender {
    (void)sender; if (!_inst) return;
    EmuDspEngine_t *dsp = &_inst->dsp;
    if (dsp->cur.model[0] == 60) { dsp->cur.exp_mode = 1; dsp->cur.exp_block = 0; dsp->cur.exp_param = 0; }
    else if (dsp->cur.model[1] == 60) { dsp->cur.exp_mode = 1; dsp->cur.exp_block = 1; dsp->cur.exp_param = 0; }
    else if (dsp->cur.model[6] == 31) { dsp->cur.exp_mode = 1; dsp->cur.exp_block = 6; dsp->cur.exp_param = 0; }
    else {
        emu_dsp_set_block_model(dsp, 0, 60);
        emu_dsp_set_block_enabled(dsp, 0, 1);
        dsp->cur.exp_mode = 1; dsp->cur.exp_block = 0; dsp->cur.exp_param = 0;
    }
    dsp->cur.exp_min = 0; dsp->cur.exp_max = 100;
    [self refreshFullUI];
}

@end

/* Official Apple <AUCocoaUIBase> Factory Class */
@interface AmperoMiniCocoaUIFactory : NSObject <AUCocoaUIBase>
@end

@implementation AmperoMiniCocoaUIFactory
- (unsigned)interfaceVersion { return 0; }
- (NSString *)description { return @"Hotone Ampero Mini DSP UI"; }
- (NSView *)uiViewForAudioUnit:(AudioUnit)inAudioUnit withSize:(NSSize)inPreferredSize {
    (void)inPreferredSize;
    return [[AmperoMiniAUView alloc] initWithFrame:NSMakeRect(0, 0, 820, 464) audioUnit:inAudioUnit];
}
@end
