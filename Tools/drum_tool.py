#!/usr/bin/env python3
"""Ampero Mini Drum Machine Sample & Pattern Editor (Components/Drum/drum_data.c).

Features (pure Python 3 standard library, zero external dependencies):
  - info            : Inspect all 13 drum samples and 100 rhythm patterns.
  - unpack          : Extract 13 samples as 16-bit 44.1 kHz WAVs + 100 patterns as JSON.
  - pack            : Rebuild Components/Drum/drum_data.c (and optionally update drum.h sizes).
  - replace-sample  : Swap any of the 13 drum samples with any PCM/float WAV (auto-resamples).
  - export-midi     : Export any pattern (0..99) to a Standard MIDI File (.mid, Ch 10 GM Drums).
  - import-midi     : Import any SMF Type 0/1 MIDI file (.mid) into a pattern slot (0..99).
  - render          : Preview any pattern to a playable WAV using the actual drum samples.
  - edit            : Interactive terminal step-sequencer editor for any JSON pattern.
"""

import argparse
import json
import math
import re
import struct
import sys
import wave
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_DRUM_DATA = REPO_ROOT / "Components" / "Drum" / "drum_data.c"
DEFAULT_DRUM_HEADER = REPO_ROOT / "Components" / "Drum" / "drum.h"
DEFAULT_DRUM_SCREEN = REPO_ROOT / "MainMCU" / "GUI" / "Screens" / "drum_screen.c"

SAMPLE_RATE = 44100
AUDIO_BUFF = 64
PPQN = 120
STYLE_BUFFLEN = 400
DRUM_POLYPHONY = 32
LIMITER_24 = 8388600

# Acoustic/rhythmic role labels & General MIDI Drum note mapping (Channel 10)
TONE_NAMES = (
    "kick2",       # 0: Acoustic/tight kick (208 ms, ~80 Hz)
    "kick",        # 1: Main bass drum (452 ms, ~115 Hz)
    "rimshot",     # 2: Side stick / rimshot (also Metronome beat 1)
    "clap",        # 3: Hand clap
    "snare2",      # 4: Electric / alt snare
    "snare",       # 5: Main acoustic snare
    "hh_closed",   # 6: Closed hi-hat (also Metronome ticks)
    "hh_pedal",    # 7: Pedal hi-hat
    "hh_open",     # 8: Open hi-hat
    "ride",        # 9: Ride cymbal
    "shaker",      # 10: Tambourine / shaker
    "tom",         # 11: Low tom / conga
    "perc_high",   # 12: Cabasa / high percussion
)

TONE_TO_GM_NOTE = (35, 36, 37, 39, 40, 38, 42, 44, 46, 51, 54, 45, 69)

# Broad GM drum note mapping -> Ampero Mini tone index (0..12)
GM_NOTE_TO_TONE = {
    35: 0,  # Acoustic Bass Drum -> kick2
    36: 1,  # Bass Drum 1 -> kick
    37: 2,  # Side Stick -> rimshot
    38: 5,  # Acoustic Snare -> snare
    39: 3,  # Hand Clap -> clap
    40: 4,  # Electric Snare -> snare2
    41: 11, # Low Floor Tom -> tom
    42: 6,  # Closed Hi-Hat -> hh_closed
    43: 11, # High Floor Tom -> tom
    44: 7,  # Pedal Hi-Hat -> hh_pedal
    45: 11, # Low Tom -> tom
    46: 8,  # Open Hi-Hat -> hh_open
    47: 11, # Low-Mid Tom -> tom
    48: 11, # Hi-Mid Tom -> tom
    49: 9,  # Crash Cymbal 1 -> ride
    50: 11, # High Tom -> tom
    51: 9,  # Ride Cymbal 1 -> ride
    52: 9,  # Chinese Cymbal -> ride
    53: 9,  # Ride Bell -> ride
    54: 10, # Tambourine -> shaker
    55: 9,  # Splash Cymbal -> ride
    56: 2,  # Cowbell -> rimshot
    57: 9,  # Crash Cymbal 2 -> ride
    59: 9,  # Ride Cymbal 2 -> ride
    60: 12, # Hi Bongo -> perc_high
    61: 11, # Low Bongo -> tom
    62: 12, # Mute Hi Conga -> perc_high
    63: 11, # Open Hi Conga -> tom
    64: 11, # Low Conga -> tom
    69: 12, # Cabasa -> perc_high
    70: 10, # Maracas -> shaker
    75: 2,  # Claves -> rimshot
    76: 2,  # Hi Wood Block -> rimshot
    77: 11, # Low Wood Block -> tom
}

C_HEADER = """/*
 * 存放鼓机使用的音色采样和节奏数据。
 * Contains the sample bank and rhythm patterns used by the drum machine.
 */

#include "config.h"
#include "drum.h"
"""


# ---------------------------------------------------------------------------
# C source parsing & generation (Components/Drum/drum_data.c)
# ---------------------------------------------------------------------------

def load_style_names(screen_path: Path = DEFAULT_DRUM_SCREEN):
    if screen_path.is_file():
        text = screen_path.read_text(encoding="utf-8", errors="ignore")
        match = re.search(r"\{([^}]*\"Rock n Roll\"[^}]*)\}", text, re.S)
        if match:
            names = re.findall(r'"([^"]+)"', match.group(1))
            if len(names) >= 100:
                return names[:100]
    return [f"Style_{i:02d}" for i in range(100)]


def parse_drum_data_c(path: Path):
    text = path.read_text(encoding="utf-8", errors="ignore")
    result = {}
    for sym in ("_actone", "_acstyle"):
        match = re.search(rf"\b{sym}\s*\[\s*(\d+)[uUlL]*\s*\+\s*1\s*\]\s*=\s*\{{(.*?)\}}\s*;", text, re.S)
        if not match:
            raise ValueError(f"could not locate {sym}[N + 1] array in {path}")
        decl_len = int(match.group(1))
        raw = bytes(int(tok, 16) for tok in re.findall(r"0x[0-9A-Fa-f]{2}", match.group(2)))
        if len(raw) == decl_len + 1 and raw[-1] == 0:
            raw = raw[:-1]
        elif len(raw) != decl_len:
            raise ValueError(f"{sym}: declared {decl_len} bytes, found {len(raw)}")
        result[sym] = raw
    return result["_actone"], result["_acstyle"]


def _format_c_array(sym: str, data: bytes) -> str:
    literals = [f"0x{v:02X}" for v in range(256)]
    arr = data + b"\x00"
    lines = [
        "__attribute__((aligned(4)))",
        f"const unsigned char {sym}[{len(data)}UL + 1] = {{",
    ]
    for start in range(0, len(arr), 40):
        row = arr[start : start + 40]
        suffix = "," if start + len(row) < len(arr) else ""
        lines.append("  " + ", ".join(literals[b] for b in row) + suffix)
    lines.append("};")
    return "\n".join(lines)


def write_drum_data_c(path: Path, tone_blob: bytes, style_blob: bytes) -> None:
    content = (
        C_HEADER
        + "\n"
        + _format_c_array("_actone", tone_blob)
        + "\n\n"
        + _format_c_array("_acstyle", style_blob)
        + "\n"
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")


def update_drum_header(header_path: Path, tone_len: int, style_len: int, tone_count: int) -> None:
    text = header_path.read_text(encoding="utf-8")
    text = re.sub(
        r"extern\s+const\s+unsigned\s+char\s+_actone\s*\[\s*\d+UL\s*\+\s*1\s*\]\s*;",
        f"extern const unsigned char _actone[{tone_len}UL + 1];",
        text,
    )
    text = re.sub(
        r"extern\s+const\s+unsigned\s+char\s+_acstyle\s*\[\s*\d+UL\s*\+\s*1\s*\]\s*;",
        f"extern const unsigned char _acstyle[{style_len}UL + 1];",
        text,
    )
    text = re.sub(
        r"#define\s+DRUM_TONE\s+\d+",
        f"#define DRUM_TONE {tone_count}",
        text,
    )
    header_path.write_text(text, encoding="utf-8")


# ---------------------------------------------------------------------------
# _actone binary decoding & encoding
# ---------------------------------------------------------------------------

def decode_tones(blob: bytes):
    count = struct.unpack_from("<I", blob, 0)[0]
    offsets = struct.unpack_from(f"<{count}I", blob, 4)
    durations_ms = struct.unpack_from(f"<{count}I", blob, 4 + count * 4)
    tones = []
    for i in range(count):
        start = offsets[i]
        end = offsets[i + 1] if i + 1 < count else len(blob)
        sample_count = (end - start) // 2
        samples = struct.unpack_from(f"<{sample_count}h", blob, start)
        name = TONE_NAMES[i] if i < len(TONE_NAMES) else f"tone_{i:02d}"
        tones.append({"index": i, "name": name, "duration_ms": durations_ms[i], "samples": samples})
    return tones


def encode_tones(tones) -> bytes:
    count = len(tones)
    header_size = 4 + count * 4 + count * 4
    # 4-byte align payload start (already 4-byte aligned since header_size is multiple of 4)
    offsets = []
    durations_ms = []
    payloads = []
    cursor = header_size
    for t in tones:
        samples = list(t["samples"])
        # Pad to even number of samples (4-byte alignment) and ensure at least 64 samples
        if len(samples) < AUDIO_BUFF:
            samples.extend([0] * (AUDIO_BUFF - len(samples)))
        if len(samples) & 1:
            samples.append(0)

        # Compute safe duration_ms so drum_tone_init's ((ms * 44) // 64) * 64 never overruns
        if t.get("duration_ms") is not None:
            dur = int(t["duration_ms"])
            if ((dur * 44) // AUDIO_BUFF) * AUDIO_BUFF > len(samples):
                dur = ((len(samples) // AUDIO_BUFF) * AUDIO_BUFF) // 44
        else:
            dur = ((len(samples) // AUDIO_BUFF) * AUDIO_BUFF) // 44
        dur = max(1, min(65535, dur))

        raw = struct.pack(f"<{len(samples)}h", *(max(-32768, min(32767, int(s))) for s in samples))
        offsets.append(cursor)
        durations_ms.append(dur)
        payloads.append(raw)
        cursor += len(raw)

    header = struct.pack("<I", count) + struct.pack(f"<{count}I", *offsets) + struct.pack(f"<{count}I", *durations_ms)
    return header + b"".join(payloads)


# ---------------------------------------------------------------------------
# _acstyle binary decoding & encoding
# ---------------------------------------------------------------------------

def decode_styles(blob: bytes, style_names=None):
    count = struct.unpack_from("<I", blob, 0)[0]
    offsets = struct.unpack_from(f"<{count}I", blob, 4)
    styles = []
    for i in range(count):
        start = offsets[i]
        end = offsets[i + 1] if i + 1 < count else len(blob)
        ev_count = (end - start) // 2
        raw_events = struct.unpack_from(f"<{ev_count}H", blob, start)
        tick = 0
        hits = []
        for ev in raw_events:
            if ev == 0xFFFF:
                break
            elif ev <= 0x7FFF:
                tick += ev
            elif ev < 0xF000:
                tone_idx = (ev & 0x7FFF) >> 8
                vel = ev & 0x007F
                hits.append({
                    "tick": tick,
                    "tone": tone_idx,
                    "tone_name": TONE_NAMES[tone_idx] if tone_idx < len(TONE_NAMES) else f"tone_{tone_idx}",
                    "velocity": vel,
                })
        name = style_names[i] if style_names and i < len(style_names) else f"Style_{i:02d}"
        styles.append({
            "index": i,
            "name": name,
            "ppqn": PPQN,
            "total_ticks": tick,
            "raw_event_count": len(raw_events),
            "hits": hits,
        })
    return styles


def encode_pattern_events(hits, total_ticks: int):
    """Convert sorted hit list + total_ticks into uint16 event stream terminated by 0xFFFF."""
    sorted_hits = sorted(hits, key=lambda h: int(h["tick"]))
    events = []
    cur_tick = 0

    def emit_wait(delta: int):
        while delta > 0:
            step = min(delta, 0x7FFF)
            events.append(step)
            delta -= step

    for h in sorted_hits:
        t = max(0, int(h["tick"]))
        tone = int(h["tone"])
        vel = max(1, min(127, int(h["velocity"])))
        if not (0 <= tone < 112):
            raise ValueError(f"invalid tone index {tone}")
        if t > cur_tick:
            emit_wait(t - cur_tick)
            cur_tick = t
        events.append(0x8000 | (tone << 8) | vel)

    end_tick = max(cur_tick, int(total_ticks))
    if end_tick > cur_tick:
        emit_wait(end_tick - cur_tick)
    events.append(0xFFFF)

    if len(events) > STYLE_BUFFLEN:
        raise ValueError(f"pattern has {len(events)} events, exceeding firmware STYLE_BUFFLEN ({STYLE_BUFFLEN})")
    return events


def encode_styles(styles) -> bytes:
    count = len(styles)
    header_size = 4 + count * 4
    offsets = []
    payloads = []
    cursor = header_size
    for st in styles:
        events = encode_pattern_events(st["hits"], st["total_ticks"])
        raw = struct.pack(f"<{len(events)}H", *events)
        offsets.append(cursor)
        payloads.append(raw)
        cursor += len(raw)
    header = struct.pack("<I", count) + struct.pack(f"<{count}I", *offsets)
    return header + b"".join(payloads)


# ---------------------------------------------------------------------------
# WAV I/O (16-bit output; 8/16/24/32-bit PCM & 32-bit float input + resampling)
# ---------------------------------------------------------------------------

def write_wav_16bit(path: Path, samples, sample_rate: int = SAMPLE_RATE) -> None:
    raw = struct.pack(f"<{len(samples)}h", *(max(-32768, min(32767, int(s))) for s in samples))
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        wf.writeframes(raw)


def read_wav_int16_44k(path: Path, gain_db: float = 0.0, normalize: bool = False):
    raw = path.read_bytes()
    if len(raw) < 12 or raw[0:4] != b"RIFF" or raw[8:12] != b"WAVE":
        raise ValueError(f"not a RIFF WAVE file: {path}")

    pos = 12
    audio_format = num_channels = sample_rate = bits = None
    pcm = None
    while pos + 8 <= len(raw):
        cid = raw[pos : pos + 4]
        csz = struct.unpack_from("<I", raw, pos + 4)[0]
        body = raw[pos + 8 : pos + 8 + csz]
        pos += 8 + csz + (csz & 1)
        if cid == b"fmt " and len(body) >= 16:
            audio_format, num_channels, sample_rate, _, _, bits = struct.unpack_from("<HHIIHH", body, 0)
            if audio_format == 0xFFFE and len(body) >= 40:
                audio_format = struct.unpack_from("<H", body, 24)[0]
        elif cid == b"data":
            pcm = body

    if audio_format not in (1, 3) or pcm is None or not num_channels:
        raise ValueError(f"unsupported or malformed WAV: {path}")

    bps = bits // 8
    frame_sz = bps * num_channels
    nframes = len(pcm) // frame_sz
    mono = []
    for f in range(nframes):
        acc = 0.0
        base = f * frame_sz
        for ch in range(num_channels):
            off = base + ch * bps
            if audio_format == 3 and bits == 32:
                val = struct.unpack_from("<f", pcm, off)[0]
            elif audio_format == 1 and bits == 8:
                val = (pcm[off] - 128) / 128.0
            elif audio_format == 1 and bits == 16:
                val = struct.unpack_from("<h", pcm, off)[0] / 32768.0
            elif audio_format == 1 and bits == 24:
                v = pcm[off] | (pcm[off + 1] << 8) | (pcm[off + 2] << 16)
                if v & 0x800000:
                    v -= 1 << 24
                val = v / 8388608.0
            elif audio_format == 1 and bits == 32:
                val = struct.unpack_from("<i", pcm, off)[0] / 2147483648.0
            else:
                raise ValueError(f"unsupported WAV bit depth: format={audio_format}, bits={bits}")
            acc += val
        mono.append(acc / num_channels)

    if sample_rate != SAMPLE_RATE and mono:
        ratio = sample_rate / float(SAMPLE_RATE)
        out_len = max(1, int(round(len(mono) / ratio)))
        resampled = []
        last = len(mono) - 1
        for i in range(out_len):
            p = i * ratio
            idx = int(p)
            frac = p - idx
            resampled.append(mono[last] if idx >= last else mono[idx] * (1.0 - frac) + mono[idx + 1] * frac)
        mono = resampled

    if normalize:
        peak = max((abs(x) for x in mono), default=0.0)
        if peak > 0.0:
            mono = [x / peak for x in mono]
    if gain_db != 0.0:
        g = math.pow(10.0, gain_db / 20.0)
        mono = [x * g for x in mono]

    out = [max(-32768, min(32767, int(round(x * 32768.0)))) for x in mono]
    return out, sample_rate


# ---------------------------------------------------------------------------
# Standard MIDI File (SMF Type 0 / Type 1) export & import (pure stdlib)
# ---------------------------------------------------------------------------

def _encode_vlq(val: int) -> bytes:
    buf = [val & 0x7F]
    val >>= 7
    while val:
        buf.append((val & 0x7F) | 0x80)
        val >>= 7
    return bytes(reversed(buf))


def _read_vlq(data: bytes, pos: int):
    val = 0
    while True:
        b = data[pos]
        pos += 1
        val = (val << 7) | (b & 0x7F)
        if not (b & 0x80):
            return val, pos


def export_style_to_midi(style: dict, path: Path, bpm: int = 120) -> None:
    """Write a pattern as SMF Type 0 MIDI (Channel 10 GM Drums, 120 PPQN)."""
    track = bytearray()
    # Set Tempo meta event
    us_per_q = int(round(60_000_000 / max(40, min(250, bpm))))
    track += b"\x00\xFF\x51\x03" + us_per_q.to_bytes(3, "big")
    # Track Name
    name_bytes = style["name"].encode("ascii", errors="replace")[:64]
    track += b"\x00\xFF\x03" + _encode_vlq(len(name_bytes)) + name_bytes

    # Build note-on + short note-off (15 ticks) timeline
    midi_events = []
    for h in style["hits"]:
        t = int(h["tick"])
        tone = int(h["tone"])
        vel = max(1, min(127, int(h["velocity"])))
        note = TONE_TO_GM_NOTE[tone] if tone < len(TONE_TO_GM_NOTE) else 36
        midi_events.append((t, 1, bytes((0x99, note, vel))))
        midi_events.append((min(t + 15, max(t + 1, int(style["total_ticks"]))), 0, bytes((0x89, note, 0))))
    midi_events.sort(key=lambda x: (x[0], x[1]))

    cur = 0
    for tick, _, msg in midi_events:
        track += _encode_vlq(max(0, tick - cur)) + msg
        cur = max(cur, tick)

    end_delta = max(0, int(style["total_ticks"]) - cur)
    track += _encode_vlq(end_delta) + b"\xFF\x2F\x00"

    header = b"MThd" + struct.pack(">IHHH", 6, 0, 1, PPQN)
    trk_chunk = b"MTrk" + struct.pack(">I", len(track)) + bytes(track)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + trk_chunk)


def import_midi_to_style(path: Path, index: int = 0, name: str = None, bars: int = None):
    """Parse SMF Type 0 or Type 1 MIDI file and map drum note-ons into a 120-PPQN pattern."""
    data = path.read_bytes()
    if len(data) < 14 or data[0:4] != b"MThd":
        raise ValueError(f"not a Standard MIDI File: {path}")
    hdr_len, _, num_tracks, division = struct.unpack_from(">IHHH", data, 4)
    if division & 0x8000:
        raise ValueError("SMPTE MIDI timecode division is not supported; use ticks-per-quarter-note")
    src_ppqn = division
    pos = 8 + hdr_len

    hits = []
    max_tick = 0
    for _ in range(num_tracks):
        if pos + 8 > len(data) or data[pos : pos + 4] != b"MTrk":
            break
        trk_len = struct.unpack_from(">I", data, pos + 4)[0]
        trk_end = pos + 8 + trk_len
        pos += 8
        tick = 0
        running_status = 0
        while pos < trk_end:
            delta, pos = _read_vlq(data, pos)
            tick += delta
            b = data[pos]
            if b & 0x80:
                status = b
                pos += 1
                if status < 0xF0:
                    running_status = status
            else:
                status = running_status

            if status == 0xFF:  # Meta event
                meta_type = data[pos]
                pos += 1
                mlen, pos = _read_vlq(data, pos)
                pos += mlen
                if meta_type == 0x2F:
                    break
            elif status in (0xF0, 0xF7):  # SysEx
                slen, pos = _read_vlq(data, pos)
                pos += slen
            else:
                kind = status & 0xF0
                if kind in (0xC0, 0xD0):
                    pos += 1
                else:
                    d1, d2 = data[pos], data[pos + 1]
                    pos += 2
                    if kind == 0x90 and d2 > 0:
                        scaled_tick = int(round(tick * (PPQN / float(src_ppqn))))
                        tone = GM_NOTE_TO_TONE.get(d1, d1 % len(TONE_NAMES))
                        hits.append({
                            "tick": scaled_tick,
                            "tone": tone,
                            "tone_name": TONE_NAMES[tone],
                            "velocity": d2,
                        })
        scaled_end = int(round(tick * (PPQN / float(src_ppqn))))
        if scaled_end > max_tick:
            max_tick = scaled_end
        pos = trk_end

    if bars is not None:
        total_ticks = bars * 4 * PPQN
    else:
        # Snap up to nearest beat (120 ticks)
        total_ticks = max(PPQN, ((max_tick + PPQN - 1) // PPQN) * PPQN)

    return {
        "index": index,
        "name": name or path.stem,
        "ppqn": PPQN,
        "total_ticks": total_ticks,
        "hits": hits,
    }


# ---------------------------------------------------------------------------
# Offline Audio Preview Synthesizer (mirrors Components/Drum/drum_tone.c)
# ---------------------------------------------------------------------------

def render_pattern_wav(tones, style: dict, bpm: int = 120, loops: int = 2):
    """Render pattern to 16-bit mono PCM using the exact 32-voice drum_tone.c mix math."""
    total_ticks = max(1, int(style["total_ticks"]))
    samples_per_tick = (60.0 / float(bpm)) * SAMPLE_RATE / float(PPQN)
    loop_samples = int(round(total_ticks * samples_per_tick))
    tail_samples = int(0.8 * SAMPLE_RATE)
    total_samples = loop_samples * loops + tail_samples
    mix = [0] * total_samples

    for lp in range(loops):
        base_off = lp * loop_samples
        for h in style["hits"]:
            t_idx = int(h["tone"])
            if not (0 <= t_idx < len(tones)):
                continue
            vel = max(1, min(127, int(h["velocity"])))
            start_samp = base_off + int(round(int(h["tick"]) * samples_per_tick))
            pcm = tones[t_idx]["samples"]
            playable = min(len(pcm), ((tones[t_idx]["duration_ms"] * 44) // AUDIO_BUFF) * AUDIO_BUFF)
            for k in range(playable):
                idx = start_samp + k
                if idx >= total_samples:
                    break
                val = mix[idx] + pcm[k] * vel
                if val > LIMITER_24:
                    val = LIMITER_24
                elif val < -LIMITER_24:
                    val = -LIMITER_24
                mix[idx] = val

    # Convert 24-bit limited sum back to 16-bit WAV (>> 8)
    return [max(-32768, min(32767, v >> 8)) for v in mix]


# ---------------------------------------------------------------------------
# Interactive Terminal Step-Sequencer Editor
# ---------------------------------------------------------------------------

def _vel_char(vel: int) -> str:
    if vel <= 0:
        return "."
    if vel < 50:
        return "o"
    if vel < 100:
        return "O"
    return "X"


def _render_grid(style: dict, step_ticks: int = 30) -> str:
    total = max(step_ticks, int(style["total_ticks"]))
    steps = (total + step_ticks - 1) // step_ticks
    grid = {t: [0] * steps for t in range(len(TONE_NAMES))}
    for h in style["hits"]:
        st = int(round(int(h["tick"]) / float(step_ticks)))
        t = int(h["tone"])
        if 0 <= t < len(TONE_NAMES) and 0 <= st < steps:
            grid[t][st] = max(grid[t][st], int(h["velocity"]))

    lines = [
        f"Pattern [{style.get('index', 0):02d}] {style.get('name', '')} "
        f"| {total} ticks ({total / PPQN:.2f} beats) | grid={step_ticks} ticks/step ({steps} steps)"
    ]
    header = "Tone              | " + "".join(
        f"{(s % 16):X}" + ("|" if (s + 1) % 4 == 0 and s + 1 < steps else "")
        for s in range(steps)
    )
    lines.append(header)
    lines.append("-" * len(header))
    for t in range(len(TONE_NAMES)):
        row_cells = "".join(
            _vel_char(grid[t][s]) + ("|" if (s + 1) % 4 == 0 and s + 1 < steps else "")
            for s in range(steps)
        )
        lines.append(f"{t:2d} {TONE_NAMES[t]:<14} | {row_cells}")
    return "\n".join(lines)


def cmd_edit(args) -> None:
    pattern_path = args.pattern
    style = json.loads(pattern_path.read_text(encoding="utf-8"))
    step_ticks = args.step_ticks

    print("Interactive Drum Pattern Editor. Type 'help' for commands.")
    print(_render_grid(style, step_ticks))

    while True:
        try:
            line = input("\ndrum> ").strip()
        except EOFError:
            break
        if not line:
            continue
        parts = line.split()
        cmd = parts[0].lower()

        if cmd in ("q", "quit", "exit"):
            break
        elif cmd in ("h", "help"):
            print("Commands:")
            print("  show                    - redraw step grid")
            print("  set <tone> <step> <vel> - set hit (vel 0 removes hit, 1..127 sets velocity)")
            print("  toggle <tone> <step>    - toggle hit (velocity 110)")
            print("  clear [tone]            - clear one tone row or entire pattern")
            print("  ticks <total_ticks>     - set pattern length (e.g. 480=1 bar, 1920=4 bars)")
            print("  grid <step_ticks>       - set grid resolution (30=16th, 60=8th, 40=triplet)")
            print("  save [out.json]         - save pattern JSON")
            print("  quit                    - exit editor")
        elif cmd == "show":
            print(_render_grid(style, step_ticks))
        elif cmd == "grid" and len(parts) == 2:
            step_ticks = max(1, int(parts[1]))
            print(_render_grid(style, step_ticks))
        elif cmd == "ticks" and len(parts) == 2:
            style["total_ticks"] = max(PPQN, int(parts[1]))
            print(_render_grid(style, step_ticks))
        elif cmd in ("set", "toggle") and len(parts) >= 3:
            tone = int(parts[1])
            step = int(parts[2])
            tick = step * step_ticks
            if not (0 <= tone < len(TONE_NAMES)):
                print(f"Tone must be 0..{len(TONE_NAMES) - 1}")
                continue
            existing = [h for h in style["hits"] if int(h["tone"]) == tone and abs(int(h["tick"]) - tick) < step_ticks // 2]
            if cmd == "toggle":
                vel = 0 if existing else 110
            else:
                vel = int(parts[3]) if len(parts) >= 4 else 110
            style["hits"] = [h for h in style["hits"] if h not in existing]
            if vel > 0:
                style["hits"].append({"tick": tick, "tone": tone, "tone_name": TONE_NAMES[tone], "velocity": min(127, vel)})
                style["hits"].sort(key=lambda h: (int(h["tick"]), int(h["tone"])))
            print(_render_grid(style, step_ticks))
        elif cmd == "clear":
            if len(parts) == 2:
                tone = int(parts[1])
                style["hits"] = [h for h in style["hits"] if int(h["tone"]) != tone]
            else:
                style["hits"] = []
            print(_render_grid(style, step_ticks))
        elif cmd == "save":
            out = Path(parts[1]) if len(parts) == 2 else pattern_path
            out.write_text(json.dumps(style, indent=2) + "\n", encoding="utf-8")
            print(f"Saved -> {out}")
        else:
            print("Unknown command. Type 'help'.")


# ---------------------------------------------------------------------------
# CLI subcommands
# ---------------------------------------------------------------------------

def _safe_name(s: str) -> str:
    return re.sub(r"[^A-Za-z0-9._-]+", "_", s.strip()).strip("_") or "item"


def cmd_info(args) -> None:
    tone_blob, style_blob = parse_drum_data_c(args.input)
    tones = decode_tones(tone_blob)
    styles = decode_styles(style_blob, load_style_names())

    print(f"{args.input}: _actone={len(tone_blob):,} B ({len(tones)} samples), _acstyle={len(style_blob):,} B ({len(styles)} styles)")
    print(f"\n{'Tone':>4}  {'Role':<12}  {'GM':>3}  {'Duration':>9}  {'Samples':>8}  {'Peak dBFS':>9}")
    print("-" * 55)
    for t in tones:
        peak = max((abs(s) for s in t["samples"]), default=0) / 32768.0
        db = 20.0 * math.log10(peak) if peak > 0 else float("-inf")
        gm = TONE_TO_GM_NOTE[t["index"]] if t["index"] < len(TONE_TO_GM_NOTE) else 0
        print(f"{t['index']:4d}  {t['name']:<12}  {gm:3d}  {t['duration_ms']:6d} ms  {len(t['samples']):8d}  {db:9.2f}")

    if args.all_styles:
        print(f"\n{'Idx':>3}  {'Style Name':<18}  {'Beats':>6}  {'Hits':>4}  {'Events':>6}")
        print("-" * 46)
        for st in styles:
            print(f"{st['index']:3d}  {st['name']:<18}  {st['total_ticks'] / PPQN:6.2f}  {len(st['hits']):4d}  {st['raw_event_count']:6d}")
    else:
        print(f"\nRun with --all-styles to list all {len(styles)} rhythm patterns.")


def cmd_unpack(args) -> None:
    tone_blob, style_blob = parse_drum_data_c(args.input)
    tones = decode_tones(tone_blob)
    styles = decode_styles(style_blob, load_style_names())

    samp_dir = args.out / "samples"
    pat_dir = args.out / "patterns"
    samp_dir.mkdir(parents=True, exist_ok=True)
    pat_dir.mkdir(parents=True, exist_ok=True)

    manifest = {"samples": [], "patterns": []}
    for t in tones:
        fname = f"{t['index']:02d}_{_safe_name(t['name'])}.wav"
        write_wav_16bit(samp_dir / fname, t["samples"])
        manifest["samples"].append({
            "index": t["index"],
            "name": t["name"],
            "duration_ms": t["duration_ms"],
            "wav": f"samples/{fname}",
        })

    for st in styles:
        fname = f"{st['index']:02d}_{_safe_name(st['name'])}.json"
        (pat_dir / fname).write_text(json.dumps(st, indent=2) + "\n", encoding="utf-8")
        manifest["patterns"].append({
            "index": st["index"],
            "name": st["name"],
            "json": f"patterns/{fname}",
        })

    (args.out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Unpacked {len(tones)} WAV samples and {len(styles)} JSON patterns -> {args.out}")


def cmd_pack(args) -> None:
    manifest = json.loads((args.input_dir / "manifest.json").read_text(encoding="utf-8"))
    tones = []
    for item in sorted(manifest["samples"], key=lambda x: x["index"]):
        samples, _ = read_wav_int16_44k(args.input_dir / item["wav"])
        tones.append({
            "index": item["index"],
            "name": item["name"],
            "duration_ms": item.get("duration_ms"),
            "samples": samples,
        })

    styles = []
    for item in sorted(manifest["patterns"], key=lambda x: x["index"]):
        styles.append(json.loads((args.input_dir / item["json"]).read_text(encoding="utf-8")))

    tone_blob = encode_tones(tones)
    style_blob = encode_styles(styles)
    write_drum_data_c(args.out, tone_blob, style_blob)
    if args.update_header:
        update_drum_header(args.update_header, len(tone_blob), len(style_blob), len(tones))
        print(f"Updated header sizes in {args.update_header}")
    print(f"Packed {len(tones)} tones ({len(tone_blob):,} B) + {len(styles)} styles ({len(style_blob):,} B) -> {args.out}")


def cmd_replace_sample(args) -> None:
    tone_blob, style_blob = parse_drum_data_c(args.input)
    tones = decode_tones(tone_blob)
    if not (0 <= args.tone < len(tones)):
        raise ValueError(f"tone index must be 0..{len(tones) - 1}")

    samples, src_sr = read_wav_int16_44k(args.wav, gain_db=args.gain_db, normalize=args.normalize)
    tones[args.tone]["samples"] = samples
    tones[args.tone]["duration_ms"] = None  # auto-compute safe duration_ms

    new_tone_blob = encode_tones(tones)
    write_drum_data_c(args.out, new_tone_blob, style_blob)
    if args.update_header:
        update_drum_header(args.update_header, len(new_tone_blob), len(style_blob), len(tones))
    note = f" (resampled {src_sr} -> {SAMPLE_RATE} Hz)" if src_sr != SAMPLE_RATE else ""
    print(f"Replaced tone {args.tone} ({tones[args.tone]['name']}) with {args.wav.name}{note} -> {args.out} ({len(new_tone_blob):,} B)")


def cmd_export_midi(args) -> None:
    _, style_blob = parse_drum_data_c(args.input)
    styles = decode_styles(style_blob, load_style_names())
    if not (0 <= args.style < len(styles)):
        raise ValueError(f"style index must be 0..{len(styles) - 1}")
    st = styles[args.style]
    export_style_to_midi(st, args.out, bpm=args.bpm)
    print(f"Exported style {args.style:02d} ({st['name']}) -> {args.out} ({len(st['hits'])} hits)")


def cmd_import_midi(args) -> None:
    tone_blob, style_blob = parse_drum_data_c(args.input)
    styles = decode_styles(style_blob, load_style_names())
    if not (0 <= args.style < len(styles)):
        raise ValueError(f"style index must be 0..{len(styles) - 1}")
    imported = import_midi_to_style(args.midi, index=args.style, name=styles[args.style]["name"], bars=args.bars)
    styles[args.style] = imported
    new_style_blob = encode_styles(styles)
    write_drum_data_c(args.out, tone_blob, new_style_blob)
    if args.update_header:
        update_drum_header(args.update_header, len(tone_blob), len(new_style_blob), len(decode_tones(tone_blob)))
    print(f"Imported {args.midi.name} ({len(imported['hits'])} hits, {imported['total_ticks']} ticks) into style {args.style:02d} -> {args.out}")


def cmd_render(args) -> None:
    tone_blob, style_blob = parse_drum_data_c(args.input)
    tones = decode_tones(tone_blob)
    if args.pattern_json:
        st = json.loads(args.pattern_json.read_text(encoding="utf-8"))
    else:
        styles = decode_styles(style_blob, load_style_names())
        if not (0 <= args.style < len(styles)):
            raise ValueError(f"style index must be 0..{len(styles) - 1}")
        st = styles[args.style]
    pcm = render_pattern_wav(tones, st, bpm=args.bpm, loops=args.loops)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    write_wav_16bit(args.out, pcm)
    print(f"Rendered '{st.get('name', 'pattern')}' @ {args.bpm} BPM ({args.loops} loops, {len(pcm) / SAMPLE_RATE:.2f}s) -> {args.out}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Ampero Mini drum machine sample & pattern editor.")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_info = sub.add_parser("info", help="inspect drum samples and rhythm styles")
    p_info.add_argument("input", nargs="?", default=DEFAULT_DRUM_DATA, type=Path)
    p_info.add_argument("--all-styles", action="store_true", help="print all 100 rhythm styles")
    p_info.set_defaults(func=cmd_info)

    p_unp = sub.add_parser("unpack", help="unpack 13 WAV samples + 100 JSON patterns to a folder")
    p_unp.add_argument("input", nargs="?", default=DEFAULT_DRUM_DATA, type=Path)
    p_unp.add_argument("--out", required=True, type=Path)
    p_unp.set_defaults(func=cmd_unpack)

    p_pak = sub.add_parser("pack", help="rebuild drum_data.c from an unpacked folder")
    p_pak.add_argument("input_dir", type=Path)
    p_pak.add_argument("--out", default=DEFAULT_DRUM_DATA, type=Path)
    p_pak.add_argument("--update-header", type=Path, help="also update array lengths in Components/Drum/drum.h")
    p_pak.set_defaults(func=cmd_pack)

    p_rep = sub.add_parser("replace-sample", help="replace a single drum tone (0..12) with a custom WAV")
    p_rep.add_argument("input", nargs="?", default=DEFAULT_DRUM_DATA, type=Path)
    p_rep.add_argument("--tone", required=True, type=int, help="tone index 0..12")
    p_rep.add_argument("--wav", required=True, type=Path)
    p_rep.add_argument("--gain-db", type=float, default=0.0)
    p_rep.add_argument("--normalize", action="store_true")
    p_rep.add_argument("--out", default=DEFAULT_DRUM_DATA, type=Path)
    p_rep.add_argument("--update-header", type=Path, help="also update array lengths in Components/Drum/drum.h")
    p_rep.set_defaults(func=cmd_replace_sample)

    p_emid = sub.add_parser("export-midi", help="export a rhythm pattern (0..99) to a Standard MIDI File (.mid)")
    p_emid.add_argument("input", nargs="?", default=DEFAULT_DRUM_DATA, type=Path)
    p_emid.add_argument("--style", required=True, type=int)
    p_emid.add_argument("--bpm", type=int, default=120)
    p_emid.add_argument("--out", required=True, type=Path)
    p_emid.set_defaults(func=cmd_export_midi)

    p_imid = sub.add_parser("import-midi", help="import a Standard MIDI File (.mid) into a rhythm slot (0..99)")
    p_imid.add_argument("input", nargs="?", default=DEFAULT_DRUM_DATA, type=Path)
    p_imid.add_argument("--style", required=True, type=int)
    p_imid.add_argument("--midi", required=True, type=Path)
    p_imid.add_argument("--bars", type=int, help="override loop length in 4/4 bars")
    p_imid.add_argument("--out", default=DEFAULT_DRUM_DATA, type=Path)
    p_imid.add_argument("--update-header", type=Path, help="also update array lengths in Components/Drum/drum.h")
    p_imid.set_defaults(func=cmd_import_midi)

    p_ren = sub.add_parser("render", help="render a rhythm pattern to a preview WAV using the actual kit samples")
    p_ren.add_argument("input", nargs="?", default=DEFAULT_DRUM_DATA, type=Path)
    p_ren.add_argument("--style", type=int, default=0)
    p_ren.add_argument("--pattern-json", type=Path, help="render an edited JSON pattern instead of a built-in style")
    p_ren.add_argument("--bpm", type=int, default=120)
    p_ren.add_argument("--loops", type=int, default=2)
    p_ren.add_argument("--out", required=True, type=Path)
    p_ren.set_defaults(func=cmd_render)

    p_ed = sub.add_parser("edit", help="interactive terminal step-sequencer editor for a JSON pattern")
    p_ed.add_argument("pattern", type=Path, help="path to an unpacked pattern JSON file")
    p_ed.add_argument("--step-ticks", type=int, default=30, help="ticks per grid column (30=16th, 60=8th)")
    p_ed.set_defaults(func=cmd_edit)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
