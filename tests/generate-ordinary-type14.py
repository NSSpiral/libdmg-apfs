#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Extract only ordinary file read functions for an isolated fixture test."""
from pathlib import Path
import sys

source = Path(sys.argv[1]).read_text(encoding="utf-8")

def function(marker):
    if source.count(marker) != 1:
        raise ValueError("ordinary test function missing or ambiguous: " + marker)
    start = source.index(marker)
    stop = source.index("\n}\n", start) + 3
    return source[start:stop]

def structure():
    start = source.index("typedef struct {\n\tuint32_t type;")
    end = source.index("} decmpfs_t;", start) + len("} decmpfs_t;")
    return source[start:end]

print(function("static size_t decode_block("))
print(structure())
for marker in (
    "static void decmpfs_release(",
    "static int decmpfs_open(",
    "static int rsrc_read(",
    "static int rsrc_chunk(",
    "int apfs_decmpfs_read(",
):
    print(function(marker))
