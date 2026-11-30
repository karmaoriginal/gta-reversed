#!/usr/bin/env python3
"""Verificación independiente de gta67::util::KeyGen.

CKeyGen::GetKey es CRC-32 crudo (init 0xFFFFFFFF, sin xor final), luego:
    GetKey(s) == zlib.crc32(s) ^ 0xFFFFFFFF
Este script imprime los vectores usados en test_keygen.cpp.
"""
import zlib

VECTORS = ["", "a", "abc", "LANDSTAL", "landstal", "player",
           "DATA\\GTA.DAT", "sweet", "GTA67", "desert1"]


def getkey(data: bytes) -> int:
    return zlib.crc32(data) ^ 0xFFFFFFFF


def upper(data: bytes) -> bytes:
    return bytes(c - 0x20 if 0x61 <= c <= 0x7A else c for c in data)


def main() -> None:
    for s in VECTORS:
        b = s.encode("ascii")
        print(f"{s!r:18} GetKey=0x{getkey(b):08X} Upper=0x{getkey(upper(b)):08X}")


if __name__ == "__main__":
    main()
