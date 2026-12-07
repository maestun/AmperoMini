import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[2]
EFFECTS_DIR = REPO_ROOT / "Components" / "Effects"

C_TEST_SOURCE = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "snapshot.h"

int main(void) {
    PresetSnapshots_t ps;
    uint8_t off_on[SNAPSHOT_BLOCKS] = {1, 0, 1, 1, 1, 0, 0, 1, 1};
    uint16_t params[SNAPSHOT_BLOCKS][SNAPSHOT_PARAMS_PER_BLOCK];
    uint8_t param_counts[SNAPSHOT_BLOCKS] = {6, 6, 8, 2, 4, 7, 6, 6, 5};
    SnapshotDelta_t deltas[SNAPSHOT_MAX_DELTAS];
    uint16_t count;

    assert(sizeof(SnapshotSlot_t) == 292U);
    assert(sizeof(PresetSnapshots_t) == 1172U);
    assert(sizeof(SnapshotDelta_t) == 4U);

    memset(params, 0, sizeof(params));
    params[0][0] = 50;
    params[2][0] = 40; /* AMP Gain */
    params[2][1] = 65; /* AMP Master */
    params[4][0] = 12; /* CAB IR slot (must NEVER be emitted in deltas!) */
    params[4][1] = 80; /* CAB Mic/Level */
    params[7][0] = 35; /* DLY Mix */
    params[8][0] = 25; /* RVB Mix */

    /* 1. Initialize S1..S4 from base preset */
    PresetSnapshotsInitFromBase(&ps, off_on, params, 75, 500);
    assert(PresetSnapshotsIsValid(&ps) == 1U);
    assert(ps.default_snap == 0U);
    assert(ps.snap[0].bypass_mask == 0x019DU); /* bits 0,2,3,4,7,8 */
    assert(strcmp(ps.snap[0].name, "SNAP 1") == 0);
    assert(strcmp(ps.snap[3].name, "SNAP 4") == 0);

    /* 2. Corruption detection */
    ps.snap[2].param_val[2][0] ^= 1U;
    assert(SnapshotSlotIsValid(&ps.snap[2]) == 0U);
    assert(PresetSnapshotsIsValid(&ps) == 0U);
    ps.snap[2].crc16 = SnapshotComputeCrc16(&ps.snap[2]);
    assert(PresetSnapshotsIsValid(&ps) == 1U);

    /* 3. Edit S2 (Lead): change AMP gain, DLY mix, AND attempt to change CAB param 0 */
    ps.snap[1].param_val[2][0] = 85; /* AMP Gain +45 */
    ps.snap[1].param_val[4][0] = 99; /* CAB param 0 -> MUST BE SKIPPED */
    ps.snap[1].param_val[4][1] = 90; /* CAB param 1 -> allowed */
    ps.snap[1].param_val[7][0] = 55; /* DLY Mix +20 */
    ps.snap[1].param_val[8][10] = 77; /* Beyond param_counts[8] (5) -> MUST BE SKIPPED */
    ps.snap[1].crc16 = SnapshotComputeCrc16(&ps.snap[1]);
    assert(SnapshotSlotIsValid(&ps.snap[1]) == 1U);

    /* 4. Minimal delta extraction */
    count = SnapshotBuildDeltas(ps.snap[0].param_val, ps.snap[1].param_val,
                                param_counts, deltas, SNAPSHOT_MAX_DELTAS);
    assert(count == 3U);
    assert(deltas[0].slot == 2U && deltas[0].param_idx == 0U && deltas[0].value == 85U);
    assert(deltas[1].slot == 4U && deltas[1].param_idx == 1U && deltas[1].value == 90U);
    assert(deltas[2].slot == 7U && deltas[2].param_idx == 0U && deltas[2].value == 55U);

    /* 5. Identical snapshots produce 0 deltas */
    count = SnapshotBuildDeltas(ps.snap[0].param_val, ps.snap[3].param_val,
                                param_counts, deltas, SNAPSHOT_MAX_DELTAS);
    assert(count == 0U);

    printf("snapshot tests passed\n");
    return 0;
}
'''


class TestSnapshot(unittest.TestCase):
    def test_c_helpers(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if cc is None:
            self.skipTest("No host C compiler available")

        with tempfile.TemporaryDirectory() as tmpdir:
            src = Path(tmpdir) / "test_snapshot.c"
            exe = Path(tmpdir) / "test_snapshot"
            src.write_text(C_TEST_SOURCE, encoding="utf-8")

            res = subprocess.run(
                [cc, "-std=c99", "-Wall", "-Wextra", "-Werror",
                 f"-I{EFFECTS_DIR}", str(src), "-o", str(exe)],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(res.returncode, 0, f"Compile failed:\n{res.stderr}")

            run = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
            self.assertEqual(run.returncode, 0, f"Test failed:\n{run.stderr}\n{run.stdout}")


if __name__ == "__main__":
    unittest.main()
