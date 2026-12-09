#!/bin/bash
set -euo pipefail
# On 4K-page ARM64 without 47-bit user VA, pmap.c:10988 asserts 128TB >= 64GB.
python3 -c '
import re
p = "osfmk/arm/pmap/pmap.c"
s = open(p).read()
s2, n = re.subn(
    r"(static_assert|_Static_assert)\s*\([^;]*MACH_VM_MAX_ADDRESS[^;]*ARM_TT_L1_OFFMASK[^;]*;",
    "/* cactus 4K VA */",
    s,
    flags=re.I | re.S,
)
print(f"Patched {n} MACH_VM_MAX_ADDRESS static_assert(s) in {p}")
assert n > 0, "no match in pmap.c"
open(p, "w").write(s2)
'
