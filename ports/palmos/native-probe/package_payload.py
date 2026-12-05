"""Package and verify a banked 68000 payload for the PalmPy launcher."""

import os
import struct
import subprocess
import sys
from pathlib import Path


BANK_COUNT = 6
BANK_SPAN = 1 << 16
MAX_RESOURCE = 60 * 1024
HEADER = struct.Struct(">III")
BANK = struct.Struct(">II")
ADDRESS = struct.Struct(">I")
PC_RELOCATIONS = {"R_68K_PC8": 1, "R_68K_PC16": 2, "R_68K_PC32": 4}

APP_RESOURCES = {
    (b"code", 0): bytes.fromhex("0000002800000000000000080000002000003f3c0001a9f0"),
    (b"data", 0): bytes.fromhex("0000001f") + bytes(39),
    (b"pref", 0): bytes.fromhex("001e0000100000001000"),
}


def tool(prefix, name, *args):
    return subprocess.check_output([prefix + name, *args], text=True, env={**os.environ, "LC_ALL": "C"})


def location(address, sizes, width=1):
    if address < 0:
        raise ValueError(f"address {address} is outside the payload")
    bank, offset = divmod(address, BANK_SPAN)
    if bank >= len(sizes) or offset + width > sizes[bank]:
        raise ValueError(f"address {address:#x} is outside the payload")
    return bank, offset


def relocations(prefix, elf, banks, memory_sizes):
    fixups = []
    for line in tool(prefix, "readelf", "--wide", "--relocs", elf).splitlines():
        fields = line.split()
        if len(fields) < 4 or not fields[2].startswith("R_68K_"):
            continue
        address, kind = int(fields[0], 16), fields[2]
        width = PC_RELOCATIONS.get(kind, 4)
        bank, offset = location(address, [len(data) for data in banks], width)
        encoded = banks[bank][offset : offset + width]
        if kind in PC_RELOCATIONS:
            target = address + int.from_bytes(encoded, "big", signed=True)
            target_bank, _ = location(target, memory_sizes)
            if bank != target_bank:
                raise ValueError(f"PC-relative relocation crosses banks: {line.strip()}")
        elif kind == "R_68K_32" and offset % 2 == 0:
            location(ADDRESS.unpack(encoded)[0], memory_sizes)
            fixups.append(address)
        else:
            raise ValueError(f"unsupported relocation: {line.strip()}")
    fixups.sort()
    if not fixups or any(a + ADDRESS.size > b for a, b in zip(fixups, fixups[1:])):
        raise ValueError("payload has missing or overlapping absolute relocations")
    return fixups


def package(prefix, elf, output):
    symbols = {}
    for line in tool(prefix, "nm", "--defined-only", elf).splitlines():
        address, _, name = line.split()
        symbols[name] = int(address, 16)
    entry = symbols["probe_entry"]
    banks = []
    memory_sizes = []
    for index in range(BANK_COUNT):
        start = index * BANK_SPAN
        file_size = symbols[f"payload{index}_data_end"] - start
        memory_size = symbols[f"payload{index}_memory_end"] - start
        if not 0 <= file_size <= memory_size <= MAX_RESOURCE:
            raise ValueError(f"bank {index}: invalid size ({file_size} file bytes, {memory_size} RAM bytes)")
        if file_size:
            raw = output / f"payload-{index}.bin"
            tool(prefix, "objcopy", "-O", "binary", "-j", f".payload{index}", elf, raw)
            data = raw.read_bytes()
            if len(data) != file_size:
                raise ValueError(f"bank {index}: unexpected binary size")
            banks.append(data)
        else:
            banks.append(b"")
        memory_sizes.append(memory_size)
    location(entry, [len(data) for data in banks])
    if entry % 2:
        raise ValueError("misaligned payload entry")
    fixups = relocations(prefix, elf, banks, memory_sizes)
    metadata = HEADER.pack(BANK_COUNT, entry, len(fixups))
    metadata += b"".join(BANK.pack(len(data), size) for data, size in zip(banks, memory_sizes))
    metadata += b"".join(ADDRESS.pack(address) for address in fixups)
    if len(metadata) > MAX_RESOURCE:
        raise ValueError("payload relocation table exceeds a Palm resource")
    (output / "payload-meta.bin").write_bytes(metadata)

    resources = []
    for (kind, rid), data in APP_RESOURCES.items():
        name = kind.decode("ascii")
        (output / f"{name}{rid}.bin").write_bytes(data)
        resources.append(f'DATA "{name}" ID {rid} "{name}{rid}.bin"')
    resources.append('DATA "PyRl" ID 0 "payload-meta.bin"')
    resources.extend(f'DATA "PyIm" ID {i} "payload-{i}.bin"' for i, data in enumerate(banks) if data)
    (output / "payload.rcp").write_text("\n".join(resources) + "\n", encoding="ascii")
    print(f"Payload banks (file / RAM): {[(len(data), size) for data, size in zip(banks, memory_sizes)]}")
    print(f"Payload: {len(fixups)} absolute fixups, entry {entry:#x}")


def verify_icon_family(data, dimensions):
    """Low-density Palm bitmap headers; nextDepthOffset is in 4-byte words."""
    offset = 0
    depths = []
    while True:
        if len(data) - offset < 16:
            raise ValueError("truncated icon bitmap header")
        width, height, row_bytes, flags, depth, version, next_offset = struct.unpack_from(
            ">HHHHBBH", data, offset
        )
        if (width, height) != dimensions or depth not in (1, 2, 4, 8):
            raise ValueError(f"invalid launcher icon dimensions/depth: {(width, height, depth)}")
        if row_bytes < (width * depth + 7) // 8:
            raise ValueError("invalid icon row stride")
        depths.append(depth)
        if not next_offset:
            break
        step = next_offset * 4
        if step < 16 or offset + step >= len(data):
            raise ValueError("invalid icon family next-depth link")
        offset += step
    if depths != [1, 2, 4, 8]:
        raise ValueError(f"missing icon family depths: {depths}")
    print(f"Launcher icon {dimensions}: {depths} bpp verified")


def verify(path, output, creator):
    content = path.read_bytes()
    if len(content) < 80 or content[60:68] != b"appl" + creator.encode("ascii") or not content[33] & 1:
        raise ValueError("invalid Palm application database header")
    count = struct.unpack_from(">H", content, 76)[0]
    end = 78 + 10 * count
    if end >= len(content):
        raise ValueError("truncated Palm resource directory")
    directory = sorted(
        struct.unpack_from(">4sHI", content, 78 + 10 * i) for i in range(count)
    )
    directory.sort(key=lambda entry: entry[2])
    resources = {}
    for index, (kind, rid, offset) in enumerate(directory):
        limit = directory[index + 1][2] if index + 1 < count else len(content)
        if (kind, rid) in resources or not end <= offset < limit <= len(content) or limit - offset > MAX_RESOURCE:
            raise ValueError("duplicate, out-of-bounds or oversized resource")
        resources[kind, rid] = content[offset:limit]

    metadata = (output / "payload-meta.bin").read_bytes()
    bank_count, _, _ = HEADER.unpack_from(metadata)
    expected = {
        **APP_RESOURCES,
        (b"code", 1): (output / "code.bin").read_bytes(),
        (b"PyRl", 0): metadata,
    }
    for index in range(bank_count):
        file_size, _ = BANK.unpack_from(metadata, HEADER.size + index * BANK.size)
        if file_size:
            expected[b"PyIm", index] = (output / f"payload-{index}.bin").read_bytes()
    for key, data in expected.items():
        packaged = resources.get(key, b"")
        if packaged != data and not (len(data) % 2 and packaged == data + b"\0"):
            raise ValueError(f"missing or changed resource: {key}")
    ui_resources = {(b"Talt", 1000), (b"Talt", 1001)}
    if creator == "PyEd":
        ui_resources.add((b"Talt", 1002))
        ui_resources |= {(b"tFRM", rid) for rid in (2200, 2300, 2400, 2500)}
        ui_resources |= {(b"MBAR", rid) for rid in (2200, 2300, 2400, 2500)}
        for rid, size in ((1000, (22, 22)), (1001, (15, 9))):
            key = (b"tAIB", rid)
            ui_resources.add(key)
            verify_icon_family(resources.get(key, b""), size)
    if resources.keys() != expected.keys() | ui_resources:
        raise ValueError("unexpected Palm application resource directory")
    print(f"{path}: {len(content)} bytes, {count} resources; PRC structure verified")


if __name__ == "__main__":
    if len(sys.argv) == 5 and sys.argv[1] == "--verify":
        verify(Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4])
    elif len(sys.argv) == 4:
        package(sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3]))
    else:
        sys.exit(f"Usage: {sys.argv[0]} TOOLCHAIN_PREFIX ELF BUILD_DIR or --verify PRC BUILD_DIR CREATOR")
