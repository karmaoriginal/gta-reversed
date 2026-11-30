#!/usr/bin/env python3
"""Genera recursos de prueba PROPIOS de GTA67 (sin material protegido).

Salida: gta67/assets_test/
- checker64.tga   : TGA 64x64 32bpp, damero rojo/blanco (bottom-left).
- gradient64.tga  : TGA 64x64 24bpp, degradado (top-left).
- sine440.wav     : WAV PCM16 mono 22050 Hz, 0.25 s, seno 440 Hz.
- cube.g67m       : cubo [-1,1] 24 vértices + 36 índices (formato § formats.h).
- hello.txt       : texto de control.
- bundle.pak      : G67PAK v1 con los anteriores (nombres tal cual).
Determinista: mismo contenido en cada ejecución.
"""
import math
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "assets_test")


def crc32_raw(data: bytes) -> int:
    """Igual que KeyGen::getKey (sin xor final)."""
    return zlib.crc32(data) ^ 0xFFFFFFFF


def write_tga(path, w, h, bpp, top_left, pixel):
    desc = 0x20 if top_left else 0x00
    head = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, bpp, desc)
    rows = []
    for y in range(h):
        # pixel(x, y) con y=0 ARRIBA; TGA bottom-left almacena invertido.
        for x in range(w):
            r, g, b, a = pixel(x, y)
            rows.append((y, x, r, g, b, a))
    data = bytearray()
    # Reordena por fila de almacenamiento:
    by_row = {}
    for (y, x, r, g, b, a) in rows:
        sy = y if top_left else (h - 1 - y)
        by_row.setdefault(sy, []).append((x, r, g, b, a))
    for sy in range(h):
        for (x, r, g, b, a) in sorted(by_row[sy]):
            data += bytes((b, g, r)) + (bytes((a,)) if bpp == 32 else b"")
    with open(path, "wb") as f:
        f.write(head + bytes(data))


def write_wav(path, rate, samples):
    data = b"".join(struct.pack("<h", max(-32768, min(32767, int(s)))) for s in samples)
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVE")
        f.write(b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16))
        f.write(b"data" + struct.pack("<I", len(data)) + data)


def write_g67m(path, verts, indices):
    # verts: lista de (px,py,pz,nx,ny,nz,u,v)
    with open(path, "wb") as f:
        f.write(b"G67M" + struct.pack("<III", 1, len(verts), len(indices)))
        for v in verts:
            f.write(struct.pack("<8f", *v))
        for i in indices:
            f.write(struct.pack("<I", i))


def write_pak(path, files):
    # files: [(nombre, bytes)]
    table = b""
    blobs = b""
    off = 16 + len(files) * 12
    for (name, data) in files:
        table += struct.pack("<III", crc32_raw(name.encode("ascii")), off, len(data))
        off += len(data)
        blobs += data
    with open(path, "wb") as f:
        f.write(b"G67PAK1\x00" + struct.pack("<II", 1, len(files)) + table + blobs)


def main():
    os.makedirs(OUT, exist_ok=True)

    write_tga(os.path.join(OUT, "checker64.tga"), 64, 64, 32, False,
              lambda x, y: ((255, 0, 0, 255) if ((x // 8) + (y // 8)) % 2 == 0
                            else (255, 255, 255, 255)))
    write_tga(os.path.join(OUT, "gradient64.tga"), 64, 64, 24, True,
              lambda x, y: (x * 4 % 256, y * 4 % 256, 128, 255))

    rate, dur, freq = 22050, 0.25, 440.0
    n = int(rate * dur)
    write_wav(os.path.join(OUT, "sine440.wav"), rate,
              [math.sin(2 * math.pi * freq * i / rate) * 30000 for i in range(n)])

    # Cubo: 6 caras x 4 verts (pos, normal, uv), 36 índices.
    v, idx = [], []
    faces = [((1, 0, 0), [(1, -1, -1), (1, 1, -1), (1, 1, 1), (1, -1, 1)]),
             ((-1, 0, 0), [(-1, -1, 1), (-1, 1, 1), (-1, 1, -1), (-1, -1, -1)]),
             ((0, 1, 0), [(-1, 1, -1), (-1, 1, 1), (1, 1, 1), (1, 1, -1)]),
             ((0, -1, 0), [(-1, -1, 1), (-1, -1, -1), (1, -1, -1), (1, -1, 1)]),
             ((0, 0, 1), [(-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1)]),
             ((0, 0, -1), [(1, -1, -1), (-1, -1, -1), (-1, 1, -1), (1, 1, -1)])]
    uvs = [(0, 0), (1, 0), (1, 1), (0, 1)]
    for (nx, ny, nz), corners in faces:
        base = len(v)
        for k, (px, py, pz) in enumerate(corners):
            v.append((float(px), float(py), float(pz),
                      float(nx), float(ny), float(nz), float(uvs[k][0]), float(uvs[k][1])))
        idx += [base, base + 1, base + 2, base, base + 2, base + 3]
    write_g67m(os.path.join(OUT, "cube.g67m"), v, idx)

    with open(os.path.join(OUT, "hello.txt"), "w") as f:
        f.write("gta67-test-assets\n")

    names = ["checker64.tga", "gradient64.tga", "sine440.wav", "cube.g67m", "hello.txt"]
    files = []
    for nm in names:
        with open(os.path.join(OUT, nm), "rb") as f:
            files.append((nm, f.read()))
    write_pak(os.path.join(OUT, "bundle.pak"), files)

    total = 0
    for nm in names + ["bundle.pak"]:
        sz = os.path.getsize(os.path.join(OUT, nm))
        total += sz
        print(f"{nm:16} {sz:7} bytes")
    print(f"TOTAL {total} bytes in {OUT}")


if __name__ == "__main__":
    sys.exit(main())
