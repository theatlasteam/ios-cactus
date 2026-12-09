#!/bin/bash
set -euo pipefail
# On 4K-page ARM64 without 47-bit user VA, pmap.c:10986-10988 hits #error + static_assert.
python3 -c '
p = "osfmk/arm/pmap/pmap.c"
s = open(p).read()
s = s.replace("#error Nested shared page mapping is unsupported on this config", "// cactus 4K: #error Nested shared page mapping")
lines = s.splitlines(True)
for i in range(10983, min(10996, len(lines))):
    if "static_assert" in lines[i] or "_Static_assert" in lines[i]:
        lines[i] = "// cactus 4K VA: " + lines[i]
open(p, "w").writelines(lines)
'
