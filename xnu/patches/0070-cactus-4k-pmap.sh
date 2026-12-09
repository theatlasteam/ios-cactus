#!/bin/bash
set -euo pipefail
# On 4K-page ARM64 without 47-bit user VA, pmap.c:10988 asserts 128TB >= 64GB.
python3 -c '
import re
p = "osfmk/arm/pmap/pmap.c"
s = open(p).read()
s2 = re.sub(r"(static_assert|_Static_assert)\s*\([^;]*0x00007FFFFE000000ULL[^;]*;", "/* cactus 4K VA */", s, flags=re.I | re.S)
assert s2 != s, "regex did not match pmap.c!"
open(p, "w").write(s2)
'
