"""Validate the structure of the native PalmPy smoke PRC (not execution)."""
import struct
import sys
from pathlib import Path


def verify(data):
    if len(data) < 80:
        raise ValueError("PRC header truncated")
    attributes = struct.unpack_from(">H", data, 32)[0]
    if not attributes & 1 or data[60:64] != b"appl" or data[64:68] != b"PySm":
        raise ValueError("unexpected database attributes, type or creator")
    count = struct.unpack_from(">H", data, 76)[0]
    end = 78 + count * 10
    if end > len(data):
        raise ValueError("resource table truncated")
    resources = {}
    for i in range(count):
        kind, rid, offset = struct.unpack_from(">4sHI", data, 78 + i * 10)
        if (kind, rid) in resources or not end <= offset < len(data):
            raise ValueError("invalid or duplicate resource entry")
        resources[kind, rid] = offset
    required = {(b"code", 0), (b"code", 1), (b"Talt", 1000), (b"Talt", 1001)}
    if not required <= resources.keys():
        raise ValueError("missing required code or alert resources")
    return count


if __name__ == "__main__":
    path = Path(sys.argv[1])
    print(f"{path}: {verify(path.read_bytes())} resources; PRC structure OK")
