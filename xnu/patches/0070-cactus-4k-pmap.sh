#!/bin/bash
set -euo pipefail
# On 4K-page ARM64 without 47-bit user VA, pmap.c:10988 asserts 128TB >= 64GB.
python3 -c '
p = "osfmk/arm/pmap/pmap.c"
lines = open(p).readlines()
for i in range(10984, 10993):
    print(f"{i+1}: {lines[i]}", end="")
    if "assert" in lines[i].lower():
        lines[i] = "// cactus 4K VA: " + lines[i]
open(p, "w").writelines(lines)
'
