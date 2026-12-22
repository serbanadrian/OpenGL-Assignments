"""Rebuild the original RGB textures using only Python's standard library."""
import math
import random
import struct
import zlib
from pathlib import Path

SIZE = 512
OUT = Path(__file__).resolve().parents[1] / "assets" / "textures"


def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))


def write(name, pixel):
    raw = bytearray()
    rng = random.Random(6031)
    for y in range(SIZE):
        raw.append(0)
        for x in range(SIZE):
            raw.extend(max(0, min(255, round(v))) for v in pixel(x, y, rng))
    header = struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
    (OUT / name).write_bytes(png + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def crate(x, y, rng):
    # Seven vertical boards, perimeter rails, diagonal brace and recessed fasteners.
    u, v = min(x, 511-x), min(y, 511-y)
    edge = min(u, v)
    brace = abs(x + y - 511)
    if edge < 52:
        along, across = (x, y) if v <= u else (y, x)
        seam = min(edge, 51-edge)
        if u < 52 and v < 52 and u <= v:
            along, across = x, y
        for bx, by in ((26, 26), (82, 26), (26, 82), (26, 256)):
            d = math.hypot(u-bx, v-by)
            if d < 9:
                c = 38 if d > 6 else 122 - (v-by)*9
                return c, c+3, c+5
        base = 204
    elif brace < 35:
        along, across = x-y, x+y
        seam = (35-brace)*0.7
        base = 198
    else:
        along, across = y, x
        board, offset = divmod(x-52, 58.285714)
        base = 152 + (int(board)*17 % 31)
        seam = min(offset, 58.285714-offset, edge-52, (brace-35)*0.7)
    grain = across + 2.8*math.sin(along/56 + across/49) + math.sin(along/18)
    value = base + 9*math.sin(grain*0.68) + 6*math.sin(grain*2.7) + rng.uniform(-9, 9)
    value *= 0.30 if seam < 2 else 0.69 if seam < 4 else 1.11 if seam < 6 else 1
    return value, value*0.69, value*0.39


def concrete(x, y, rng):
    edge = min(x, y, 511-x, 511-y)
    c = 163 + 5*math.sin(x/39 + y/47) + 3*math.cos(y/16) + rng.uniform(-19, 19)
    if rng.random() < 0.016:
        c -= 42
    c *= 0.53 if edge < 2 else 1.08 if edge < 4 else 1
    return c-6, c-2, c


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    write("crate.png", crate)
    write("concrete.png", concrete)
