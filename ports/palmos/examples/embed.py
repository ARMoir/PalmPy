"""Generate C string literals from the sources shown by View Code."""

import json
import sys
from pathlib import Path


def c_literal(source):
    return " \\\n".join(json.dumps(line) for line in source.splitlines(keepends=True))


output = Path(sys.argv[1])
lines = ["/* Generated from the PalmPy Python examples. */"]
for filename in sys.argv[2:]:
    path = Path(filename)
    lines.append(f"#define PALMPY_{path.stem.upper()}_SOURCE \\\n{c_literal(path.read_text(encoding='ascii'))}")
output.write_text("\n".join(lines) + "\n", encoding="ascii")
