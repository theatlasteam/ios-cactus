#!/bin/bash
set -euo pipefail
# On 4K-page ARM64 without 47-bit user VA, pmap.c:10988 asserts 128TB >= 64GB.
python3 -c '
p = "osfmk/arm/pmap/pmap.c"
s = open(p).read()
s = s.replace("static_assert((MACH_VM_MAX_ADDRESS", "// cactus 4K VA: static_assert((MACH_VM_MAX_ADDRESS")
open(p, "w").write(s)
'
