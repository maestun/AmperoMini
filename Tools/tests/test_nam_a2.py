import json
import math
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
TOOLS_DIR = REPO_ROOT / "Tools"
EFFECTS_DIR = REPO_ROOT / "Components" / "Effects"

if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import nam_tool  # noqa: E402


C_HARNESS = r'''
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nam_a2_engine.h"

static NamA2SdramArena_t g_sdram;
static NamA2DtcmArena_t  g_dtcm;

int main(int argc, char **argv)
{
    NamA2Engine_t eng;
    FILE *f;
    uint8_t *blob;
    long fsize;
    int rc;

    if (argc < 4)
    {
        fprintf(stderr, "usage: %s <model.nama2> <in.f32> <out.f32> [use_knobs]\n", argv[0]);
        return 2;
    }

    assert(sizeof(NamA2LayerArrayDesc_t) == 48U);
    assert(sizeof(NamA2Header_t) == NAM_A2_HEADER_SIZE);

    rc = nam_a2_engine_bind(&eng, &g_sdram, (uint32_t)sizeof(g_sdram),
                            &g_dtcm, (uint32_t)sizeof(g_dtcm));
    assert(rc == 0);

    f = fopen(argv[1], "rb");
    assert(f != NULL);
    fseek(f, 0, SEEK_END);
    fsize = ftell(f);
    fseek(f, 0, SEEK_SET);
    blob = (uint8_t *)malloc((size_t)fsize);
    assert(blob != NULL);
    assert(fread(blob, 1, (size_t)fsize, f) == (size_t)fsize);
    fclose(f);

    /* Verify CRC corruption is rejected */
    blob[fsize - 1] ^= 0xFFU;
    rc = nam_a2_engine_load(&eng, blob, (uint32_t)fsize);
    assert(rc == -6);
    blob[fsize - 1] ^= 0xFFU;

    /* Verify clean load succeeds */
    rc = nam_a2_engine_load(&eng, blob, (uint32_t)fsize);
    if (rc != 0)
    {
        fprintf(stderr, "nam_a2_engine_load failed: %d\n", rc);
        free(blob);
        return 3;
    }

    /* Read input float32 waveform */
    f = fopen(argv[2], "rb");
    assert(f != NULL);
    fseek(f, 0, SEEK_END);
    long in_bytes = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint32_t n_samples = (uint32_t)(in_bytes / (long)sizeof(float));
    float *in_buf = (float *)malloc((size_t)in_bytes);
    float *out_buf = (float *)malloc((size_t)in_bytes);
    assert(in_buf != NULL && out_buf != NULL);
    assert(fread(in_buf, sizeof(float), n_samples, f) == n_samples);
    fclose(f);

    /* Process in 64-sample audio frames just like MainDSP */
    const uint16_t neutral_knobs[6] = {50, 67, 50, 50, 50, 0};
    const uint16_t *knobs = (argc >= 5 && atoi(argv[4]) != 0) ? neutral_knobs : NULL;
    uint32_t pos = 0;
    while (pos < n_samples)
    {
        uint32_t blk = (n_samples - pos > 64U) ? 64U : (n_samples - pos);
        nam_a2_engine_process_mono(&eng, in_buf + pos, out_buf + pos, blk, knobs);
        pos += blk;
    }

    /* Sanity check: no NaN or Inf */
    for (uint32_t i = 0; i < n_samples; i++)
    {
        assert(isfinite(out_buf[i]));
    }

    f = fopen(argv[3], "wb");
    assert(f != NULL);
    assert(fwrite(out_buf, sizeof(float), n_samples, f) == n_samples);
    fclose(f);

    free(in_buf);
    free(out_buf);
    free(blob);
    return 0;
}
'''


def _make_synthetic_nam(layer_configs, seed=42, head_scale=0.15, append_head_scale=True):
    rng = random.Random(seed)
    arrays_for_count = []
    for idx, lc in enumerate(layer_configs):
        c = lc["channels"]
        arrays_for_count.append({
            "input_size": lc.get("input_size", 1 if idx == 0 else layer_configs[idx - 1]["channels"]),
            "condition_size": lc.get("condition_size", 1),
            "channels": c,
            "bottleneck": lc.get("bottleneck", c),
            "head_size": lc.get("head_size", 1 if idx == len(layer_configs) - 1 else c),
            "kernel_size": lc.get("kernel_size", 3),
            "num_layers": len(lc["dilations"]),
            "activation": 0,
            "gated": 1 if lc.get("gated", False) else 0,
            "head_bias": 1 if lc.get("head_bias", False) else 0,
            "layer1x1_active": 1 if (lc.get("layer1x1", {"active": True}).get("active", True) if isinstance(lc.get("layer1x1"), dict) else lc.get("layer1x1", True)) else 0,
            "head1x1_active": 1 if (lc.get("head1x1", {"active": False}).get("active", False) if isinstance(lc.get("head1x1"), dict) else lc.get("head1x1", False)) else 0,
            "groups_input": lc.get("groups_input", 1),
            "dilations": lc["dilations"],
        })
    n_weights = nam_tool.expected_weights(arrays_for_count)
    weights = [rng.uniform(-0.25, 0.25) for _ in range(n_weights)]
    if append_head_scale:
        weights.append(head_scale)
    return {
        "version": "0.5.4",
        "architecture": "WaveNet",
        "sample_rate": 44100,
        "metadata": {"name": "Test A2 Lite"},
        "config": {
            "layers": layer_configs,
            "head_scale": head_scale,
        },
        "weights": weights,
    }


def _compute_esr(ref, test):
    err = sum((a - b) ** 2 for a, b in zip(ref, test))
    sig = sum(a ** 2 for a in ref) + 1e-12
    return err / sig


class TestNamA2(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = shutil.which("cc") or shutil.which("gcc")
        cls.tmpdir = tempfile.TemporaryDirectory()
        cls.exe = None
        if cls.cc is not None:
            harness = Path(cls.tmpdir.name) / "harness.c"
            exe = Path(cls.tmpdir.name) / "nam_a2_host_test"
            harness.write_text(C_HARNESS, encoding="utf-8")
            res = subprocess.run(
                [
                    cls.cc,
                    "-std=c99",
                    "-O2",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-DNAM_A2_HOST_TEST",
                    f"-I{EFFECTS_DIR}",
                    str(harness),
                    str(EFFECTS_DIR / "nam_a2_engine.c"),
                    "-lm",
                    "-o",
                    str(exe),
                ],
                capture_output=True,
                text=True,
                check=False,
            )
            if res.returncode != 0:
                raise RuntimeError(f"Host compile of nam_a2_engine.c failed:\n{res.stderr}")
            cls.exe = exe

    @classmethod
    def tearDownClass(cls):
        cls.tmpdir.cleanup()

    def _run_c_vs_python(self, doc, fp16=False, max_esr=1e-5, use_knobs=False):
        if self.exe is None:
            self.skipTest("No host C compiler available")
        hdr, weights = nam_tool.parse_nam_json(doc)
        blob = nam_tool.pack_nama2(hdr, weights, fp16=fp16)
        hdr_unpacked, weights_unpacked = nam_tool.unpack_nama2(blob)

        # Guitar-like multi-tone test waveform (256 samples = 4 DSP blocks)
        samples = [
            0.35 * math.sin(2.0 * math.pi * 110.0 * n / 44100.0)
            + 0.25 * math.sin(2.0 * math.pi * 330.0 * n / 44100.0)
            + 0.15 * math.sin(2.0 * math.pi * 1240.0 * n / 44100.0)
            for n in range(256)
        ]
        # Reference uses exact unpacked weights (fp32 or quantized fp16)
        ref_out = nam_tool.render_nama2(hdr_unpacked, weights_unpacked, samples)

        model_path = Path(self.tmpdir.name) / "model.nama2"
        in_path = Path(self.tmpdir.name) / "in.f32"
        out_path = Path(self.tmpdir.name) / "out.f32"
        model_path.write_bytes(blob)
        in_path.write_bytes(struct.pack(f"<{len(samples)}f", *samples))

        cmd = [str(self.exe), str(model_path), str(in_path), str(out_path), "1" if use_knobs else "0"]
        res = subprocess.run(cmd, capture_output=True, text=True, check=False)
        self.assertEqual(res.returncode, 0, f"C harness failed: {res.stderr}")

        c_out = list(struct.unpack(f"<{len(samples)}f", out_path.read_bytes()))
        esr = _compute_esr(ref_out, c_out)
        self.assertLess(esr, max_esr, f"ESR {esr:.3e} >= {max_esr:.3e}")

        # Also check fp16 quantization error against original fp32 reference
        if fp16:
            orig_ref = nam_tool.render_nama2(hdr, weights, samples)
            q_esr = _compute_esr(orig_ref, c_out)
            self.assertLess(q_esr, 1e-3, f"FP16 quantization ESR {q_esr:.3e} >= 1e-3")

    def test_wavenet_a1_standard_fp32_and_fp16(self):
        doc = _make_synthetic_nam(
            [
                {
                    "input_size": 1,
                    "condition_size": 1,
                    "head_size": 4,
                    "channels": 8,
                    "kernel_size": 3,
                    "dilations": [1, 2, 4, 8, 16],
                    "activation": "Tanh",
                    "gated": False,
                    "head_bias": False,
                },
                {
                    "input_size": 8,
                    "condition_size": 1,
                    "head_size": 1,
                    "channels": 4,
                    "kernel_size": 3,
                    "dilations": [1, 2, 4, 8],
                    "activation": "Tanh",
                    "gated": False,
                    "head_bias": True,
                },
            ],
            seed=101,
        )
        self._run_c_vs_python(doc, fp16=False, max_esr=1e-5)
        self._run_c_vs_python(doc, fp16=True, max_esr=1e-5)

    def test_wavenet_a2_lite_bottleneck_gated_leakyrelu(self):
        doc = _make_synthetic_nam(
            [
                {
                    "input_size": 1,
                    "condition_size": 1,
                    "head_size": 4,
                    "channels": 8,
                    "bottleneck": 4,
                    "kernel_size": 3,
                    "dilations": [1, 2, 4, 8, 16, 32],
                    "activation": {"type": "LeakyReLU", "negative_slope": 0.05},
                    "gated": True,
                    "head_bias": False,
                    "layer1x1": {"active": True},
                    "head1x1": {"active": False},
                    "groups_input": 2,
                },
                {
                    "input_size": 8,
                    "condition_size": 1,
                    "head_size": 1,
                    "channels": 6,
                    "bottleneck": 4,
                    "kernel_size": 3,
                    "dilations": [1, 2, 4, 8],
                    "activation": "SiLU",
                    "gated": False,
                    "head_bias": True,
                    "layer1x1": {"active": True},
                    "head1x1": {"active": False},
                    "groups_input": 1,
                },
            ],
            seed=202,
        )
        self._run_c_vs_python(doc, fp16=False, max_esr=1e-5)
        self._run_c_vs_python(doc, fp16=True, max_esr=1e-5)

    def test_wavenet_a2_head1x1_and_neutral_knobs(self):
        doc = _make_synthetic_nam(
            [
                {
                    "input_size": 1,
                    "condition_size": 1,
                    "head_size": 1,
                    "channels": 8,
                    "bottleneck": 4,
                    "kernel_size": 3,
                    "dilations": [1, 2, 4, 8, 16],
                    "activation": "HardSwish",
                    "gated": False,
                    "head_bias": False,
                    "layer1x1": {"active": True},
                    "head1x1": {"active": True},
                }
            ],
            seed=303,
            append_head_scale=False,
        )
        # Neutral knobs {50, 67, 50, 50, 50, 0} -> unity input/output gain, flat 0 dB EQ, gate off
        self._run_c_vs_python(doc, fp16=False, max_esr=1e-5, use_knobs=True)

    def test_oversized_model_rejected(self):
        # 24 channels exceeds NAM_A2_MAX_CHANNELS (16)
        bad_doc = {
            "architecture": "WaveNet",
            "config": {
                "layers": [
                    {
                        "input_size": 1,
                        "condition_size": 1,
                        "head_size": 1,
                        "channels": 24,
                        "kernel_size": 3,
                        "dilations": [1, 2, 4],
                        "activation": "Tanh",
                    }
                ]
            },
            "weights": [0.0] * 1000,
        }
        with self.assertRaises(ValueError):
            nam_tool.parse_nam_json(bad_doc)

    def test_sysex_frames_valid_7bit(self):
        frames = [
            nam_tool.build_sysex_query(3),
            nam_tool.build_sysex_begin(3, 12345),
            nam_tool.build_sysex_chunk(3, 17, bytes(range(24))),
            nam_tool.build_sysex_commit(3),
            nam_tool.build_sysex_delete(3),
        ]
        for frame in frames:
            self.assertEqual(frame[0], 0xF0)
            self.assertEqual(frame[-1], 0xF7)
            # Every MIDI data byte inside F0..F7 must be 7-bit (< 0x80)
            for b in frame[1:-1]:
                self.assertLess(b, 0x80, f"Non-7-bit byte 0x{b:02X} in SysEx frame")

        # Verify reply parser round-trip
        reply = nam_tool._build_sysex(
            nam_tool.SYSEX_CMD_SEND,
            nam_tool.ADDR_NAM_A2_UPLOAD_COMMIT,
            bytes([3, 1]),
        )
        parsed = nam_tool.parse_sysex_reply(reply)
        self.assertEqual(parsed, (nam_tool.ADDR_NAM_A2_UPLOAD_COMMIT, bytes([3, 1])))

    def test_cli_convert_and_inspect(self):
        doc = _make_synthetic_nam(
            [
                {
                    "input_size": 1,
                    "condition_size": 1,
                    "head_size": 1,
                    "channels": 8,
                    "bottleneck": 4,
                    "kernel_size": 3,
                    "dilations": [1, 2, 4, 8],
                    "activation": "GELU",
                    "gated": False,
                    "head_bias": True,
                }
            ],
            seed=404,
        )
        nam_path = Path(self.tmpdir.name) / "cli_test.nam"
        out_path = Path(self.tmpdir.name) / "cli_test.nama2"
        nam_path.write_text(json.dumps(doc), encoding="utf-8")

        res = subprocess.run(
            [sys.executable, str(TOOLS_DIR / "nam_tool.py"), "convert", str(nam_path), "-o", str(out_path), "--name", "CLI Amp"],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(res.returncode, 0, res.stderr)
        self.assertTrue(out_path.exists())

        res2 = subprocess.run(
            [sys.executable, str(TOOLS_DIR / "nam_tool.py"), "inspect", str(out_path)],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(res2.returncode, 0, res2.stderr)
        self.assertIn("CLI Amp", res2.stdout)
        self.assertIn("CRC-32", res2.stdout)

    def test_large_dilation_ring_wraparound_1024_samples(self):
        if self.exe is None:
            self.skipTest("No host C compiler available")
        doc = _make_synthetic_nam(
            [
                {
                    "input_size": 1,
                    "condition_size": 1,
                    "head_size": 1,
                    "channels": 4,
                    "bottleneck": 4,
                    "kernel_size": 3,
                    "dilations": [1, 2, 4, 8, 16, 32, 64, 128, 256],
                    "activation": "Tanh",
                    "gated": False,
                    "head_bias": True,
                }
            ],
            seed=505,
        )
        hdr, weights = nam_tool.parse_nam_json(doc)
        blob = nam_tool.pack_nama2(hdr, weights, fp16=False)
        hdr_u, weights_u = nam_tool.unpack_nama2(blob)

        # 1024 samples = 16 blocks of 64 -> wraps every layer's ring buffer multiple times
        samples = [
            0.3 * math.sin(2.0 * math.pi * 196.0 * n / 44100.0)
            + 0.2 * math.cos(2.0 * math.pi * 587.0 * n / 44100.0)
            for n in range(1024)
        ]
        ref_out = nam_tool.render_nama2(hdr_u, weights_u, samples)

        model_path = Path(self.tmpdir.name) / "wrap.nama2"
        in_path = Path(self.tmpdir.name) / "wrap_in.f32"
        out_path = Path(self.tmpdir.name) / "wrap_out.f32"
        model_path.write_bytes(blob)
        in_path.write_bytes(struct.pack(f"<{len(samples)}f", *samples))

        res = subprocess.run(
            [str(self.exe), str(model_path), str(in_path), str(out_path), "0"],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(res.returncode, 0, res.stderr)
        c_out = list(struct.unpack(f"<{len(samples)}f", out_path.read_bytes()))
        esr = _compute_esr(ref_out, c_out)
        self.assertLess(esr, 1e-5, f"Ring wraparound ESR {esr:.3e} >= 1e-5")

    def test_48khz_cubic_resampler_phase_continuity(self):
        if self.exe is None:
            self.skipTest("No host C compiler available")
        # Construct an exact unity-gain 48 kHz identity WaveNet:
        # rechannel=[1], conv=[0,0,1], b_conv=[0], mixin=[0], layer1x1=[0]+[0], head_rechannel=[1]
        doc = {
            "version": "0.5.4",
            "architecture": "WaveNet",
            "sample_rate": 48000,
            "metadata": {"name": "48k Identity"},
            "config": {
                "layers": [
                    {
                        "input_size": 1,
                        "condition_size": 1,
                        "head_size": 1,
                        "channels": 1,
                        "kernel_size": 3,
                        "dilations": [1],
                        "activation": "Identity",
                        "gated": False,
                        "head_bias": False,
                        "layer1x1": {"active": True},
                    }
                ],
                "head_scale": 1.0,
            },
            # rechannel(1) + conv(3) + bias(1) + mixin(1) + l1x1_w(1) + l1x1_b(1) + head_rechannel(1)
            "weights": [1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0],
        }
        hdr, weights = nam_tool.parse_nam_json(doc)
        self.assertTrue(bool(hdr["flags"] & nam_tool.NAM_A2_FLAG_RESAMPLE_48K))
        blob = nam_tool.pack_nama2(hdr, weights, fp16=False)

        # Pure 440 Hz sine @ 44.1 kHz across 1024 samples (16 consecutive blocks)
        freq = 440.0
        sr = 44100.0
        samples = [0.5 * math.sin(2.0 * math.pi * freq * n / sr) for n in range(1024)]

        model_path = Path(self.tmpdir.name) / "src48.nama2"
        in_path = Path(self.tmpdir.name) / "src48_in.f32"
        out_path = Path(self.tmpdir.name) / "src48_out.f32"
        model_path.write_bytes(blob)
        in_path.write_bytes(struct.pack(f"<{len(samples)}f", *samples))

        res = subprocess.run(
            [str(self.exe), str(model_path), str(in_path), str(out_path), "0"],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(res.returncode, 0, res.stderr)
        c_out = list(struct.unpack(f"<{len(samples)}f", out_path.read_bytes()))

        # Fit A*sin(w*n) + B*cos(w*n) on steady-state tail [64..1024] to verify pure frequency preservation
        tail = c_out[64:]
        s_vec = [math.sin(2.0 * math.pi * freq * n / sr) for n in range(64, 1024)]
        c_vec = [math.cos(2.0 * math.pi * freq * n / sr) for n in range(64, 1024)]
        a_coef = 2.0 * sum(y * s for y, s in zip(tail, s_vec)) / len(tail)
        b_coef = 2.0 * sum(y * c for y, c in zip(tail, c_vec)) / len(tail)
        amp = math.hypot(a_coef, b_coef)
        fitted = [a_coef * s + b_coef * c for s, c in zip(s_vec, c_vec)]
        thd_esr = _compute_esr(fitted, tail)

        self.assertAlmostEqual(amp, 0.5, delta=0.01, msg=f"48k SRC amplitude drift: {amp}")
        self.assertLess(thd_esr, 5e-4, f"48k SRC distortion/click ESR too high: {thd_esr:.3e}")

    def test_unsupported_features_and_calibration_options(self):
        # 1. LSTM architecture rejected clearly
        with self.assertRaisesRegex(ValueError, "WaveNet"):
            nam_tool.parse_nam_json({"architecture": "LSTM", "config": {}, "weights": []})

        # 2. FiLM conditioning rejected clearly
        with self.assertRaisesRegex(ValueError, "FiLM"):
            nam_tool.parse_nam_json({
                "architecture": "WaveNet",
                "config": {
                    "layers": [
                        {
                            "channels": 4,
                            "dilations": [1],
                            "conv_pre_film": {"active": True},
                        }
                    ]
                },
                "weights": [],
            })

        # 3. Calibration flags & --no-resample work cleanly
        doc = _make_synthetic_nam(
            [
                {
                    "input_size": 1,
                    "condition_size": 1,
                    "head_size": 1,
                    "channels": 4,
                    "kernel_size": 3,
                    "dilations": [1, 2],
                    "activation": "Tanh",
                }
            ],
            seed=606,
        )
        doc["sample_rate"] = 48000
        doc["metadata"]["loudness"] = -12.0  # 6 dB louder than -18 LUFS -> -6 dB trim
        hdr, _w = nam_tool.parse_nam_json(
            doc,
            input_gain_db=6.0,
            output_gain_db=0.0,
            normalize_loudness=True,
            resample_48k=False,
        )
        self.assertFalse(bool(hdr["flags"] & nam_tool.NAM_A2_FLAG_RESAMPLE_48K))
        self.assertAlmostEqual(hdr["input_gain"], 10.0 ** (6.0 / 20.0), places=4)
        self.assertAlmostEqual(hdr["output_gain"], 10.0 ** (-6.0 / 20.0), places=4)


if __name__ == "__main__":
    unittest.main()
