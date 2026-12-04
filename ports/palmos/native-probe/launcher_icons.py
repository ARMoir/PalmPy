"""Generate native launcher artwork from the Python-inspired designs.
Hand-retouched pixel maps preserve contrast at 22x22 and 15x9.
The white background keeps the white snake visible on monochrome LCDs.
"""
import struct
import sys
from pathlib import Path

MONO = (
    "......................",
    ".......########.......",
    "......##########......",
    "......##..######......",
    "......##..######......",
    "......##########......",
    "...###....#########...",
    "..##############...#..",
    ".###############....#.",
    ".###############....#.",
    ".##############.....#.",
    ".######.............#.",
    ".#####..............#.",
    ".#####..............#.",
    "..####.............#..",
    "...###.....########...",
    ".....#.........##.....",
    ".....#......##..#.....",
    ".....#......##..#.....",
    "......#........#......",
    ".......########.......",
    "......................",
)

COLOR = (
    "......................",
    ".......lbb###bl.......",
    "......lbBBBBBb#l......",
    "......#B..BBBBb#......",
    ".....lbb..bBBbB#......",
    ".....l#BbbbbBbB#......",
    "...lbb#####bBbB#ggb...",
    "..bblBBBBBbbbbb#yYg#..",
    ".lblBBBBBBBBbbb#yYYgl.",
    ".bBBBBBBbbbbbbb#yYYy#.",
    ".bBBBBbbbbbbbb#gYyyy#.",
    ".#BBBbb#ggggggyYyyyY#.",
    ".#bBBb#YYYYYYYyyyyYYg.",
    ".bbBBbgYYyyyyyyyyYYgg.",
    ".l#bbbgYyyyyyyyYYYY#..",
    "..l#b#gyyyg####ggg#l..",
    "....lbgyyyyyggy#ll....",
    ".....lgyyyyy..g.......",
    ".....l#yyyyy..gb......",
    "......bggyyyyg#.......",
    ".......l#####b........",
    "......................",
)

SMALL_MONO = (
    "......####.....",
    ".....#.###.....",
    ".....#####.....",
    "....######.#...",
    "...#######.#...",
    "...###.#####...",
    "...##.#....#...",
    "......#..#.#...",
    ".......####....",
)

SMALL_COLOR = (
    "......bbbb.....",
    ".....b.BBB.....",
    ".....bBBBB.....",
    "....BBBBBb.g...",
    "...BBBBBBb#y...",
    "...bbbgYYYYy...",
    "...bbgYYYYYy...",
    "......gyy.yy...",
    ".......gggg....",
)

PALETTE = {
    ".": (255, 255, 255), "#": (0, 0, 0),
    "b": (0, 78, 174), "B": (24, 113, 218), "l": (112, 174, 239),
    "y": (250, 199, 0), "Y": (255, 222, 57), "g": (200, 137, 0),
}


def write_bmp(path, rows, palette, bits):
    """Uncompressed Windows BMP with an explicit indexed color table."""
    width, height = len(rows[0]), len(rows)
    assert all(len(row) == width for row in rows)
    colors = list(dict.fromkeys(palette.values()))
    assert len(colors) <= 1 << bits
    indices = {key: colors.index(rgb) for key, rgb in palette.items()}
    colors += [(0, 0, 0)] * ((1 << bits) - len(colors))
    stride = ((width * bits + 31) // 32) * 4
    data = bytearray()
    for row in reversed(rows):
        scan = bytearray(stride)
        for x, char in enumerate(row):
            i = indices[char]
            if bits == 1:
                scan[x // 8] |= i << (7 - x % 8)
            else:
                scan[x] = i
        data.extend(scan)
    table = b"".join(bytes((b, g, r, 0)) for r, g, b in colors)
    offset = 14 + 40 + len(table)
    header = struct.pack("<2sIHHI", b"BM", offset + len(data), 0, 0, offset)
    info = struct.pack("<IiiHHIIiiII", 40, width, height, 1, bits, 0,
                       len(data), 2835, 2835, 1 << bits, 0)
    path.write_bytes(header + info + table + data)


def gray_palette(levels):
    result = {}
    for key, (r, g, b) in PALETTE.items():
        luminance = (299 * r + 587 * g + 114 * b) // 1000
        v = round(round(luminance * (levels - 1) / 255) * 255 / (levels - 1))
        result[key] = (v, v, v)
    return result


def generate(out):
    out.mkdir(parents=True, exist_ok=True)
    for name, mono, color, dimensions in (
        ("large", MONO, COLOR, (22, 22)),
        ("small", SMALL_MONO, SMALL_COLOR, (15, 9)),
    ):
        assert (len(mono[0]), len(mono)) == dimensions
        assert (len(color[0]), len(color)) == dimensions
        write_bmp(out / f"icon-{name}-1.bmp", mono,
                  {".": PALETTE["."], "#": PALETTE["#"]}, 1)
        for depth in (2, 4, 8):
            palette = PALETTE if depth == 8 else gray_palette(1 << depth)
            write_bmp(out / f"icon-{name}-{depth}.bmp", color, palette, 8)


if __name__ == "__main__":
    generate(Path(sys.argv[1]))
