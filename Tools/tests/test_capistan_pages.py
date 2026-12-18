"""Check the exact erase boundaries of the Ampero El Capistan tape."""

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


CAP = (Path(__file__).resolve().parents[2] /
       "Components/Effects/ThirdParty/Strymon/ElCapistan")

HARNESS = r"""
#include <assert.h>
#include "capistan.c"
static Capistan state;

int main(void) {
    Capistan *t = &state;
    const unsigned start = 0xd01d4c00u;
    const unsigned end = start + 0x3fffc0u;
    memset(t, 0x55, sizeof *t);
    reset_memory(t);
    assert(M(start) == 0 && M(end - 4) == 0);
    M(start - 4) = 11;
    M(start) = 12;
    M(start + 256) = 13;
    M(end - 4) = 14;
    M(end) = 15;
    M(end + 64) = 16;
    discard_tape(t);
    assert(M(start - 4) == 11 && M(end) == 15 && M(end + 64) == 16);
    assert(M(start) == 0 && M(start + 256) == 0 && M(end - 4) == 0);
    M(end - 4) = 17;
    assert(M(end - 4) == 17 && M(end) == 15);
    reset_memory(t);
    assert(M(end - 4) == 0 && M(end) == 0);
    assert(!t->fault);
    return 0;
}
"""


class TestCapistanPages(unittest.TestCase):
    def test_discard(self):
        compiler = shutil.which("cc") or shutil.which("clang")
        if not compiler:
            self.skipTest("C compiler unavailable")
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "tape"
            subprocess.run([compiler, "-std=c99", "-I", str(CAP), "-x", "c",
                            "-", "-lm", "-o", str(binary)], input=HARNESS,
                           text=True, check=True)
            subprocess.run([str(binary)], check=True)
