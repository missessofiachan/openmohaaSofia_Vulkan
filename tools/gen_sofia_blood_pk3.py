#!/usr/bin/env python3
"""Generate zzzz_sofia_blood.pk3 with 4 organic 256x256 RGBA TGA blood splatter decals."""

import math
import os
import random
import struct
import zipfile

OUT_PK3 = os.path.expanduser("~/.openmohaa/main/zzzz_sofia_blood.pk3")
SIZE = 256


def make_tga_rgba(width: int, height: int, pixels: bytes) -> bytes:
    header = struct.pack(
        "<BBBHHBHHHHBB",
        0,      # id length
        0,      # colormap type
        2,      # uncompressed true-color
        0, 0, 0,
        0, 0,   # x, y origin
        width, height,
        32,     # bpp
        0x28,   # top-left origin + 8-bit alpha
    )
    return header + pixels


def generate_splatter(seed: int) -> bytes:
    rng = random.Random(seed)
    cx, cy = SIZE * 0.5, SIZE * 0.5

    # Core lobes
    lobes = []
    for _ in range(10):
        ang = rng.uniform(0, 2 * math.pi)
        dist = rng.uniform(0, 26.0)
        rx = rng.uniform(16.0, 38.0)
        ry = rng.uniform(14.0, 34.0)
        lobes.append((cx + math.cos(ang) * dist, cy + math.sin(ang) * dist, rx, ry))

    # Peripheral droplets
    drops = []
    for _ in range(28):
        ang = rng.uniform(0, 2 * math.pi)
        dist = rng.uniform(32.0, 96.0)
        rad = rng.uniform(2.5, 9.5)
        drops.append((cx + math.cos(ang) * dist, cy + math.sin(ang) * dist, rad))

    buf = bytearray(SIZE * SIZE * 4)
    for y in range(SIZE):
        for x in range(SIZE):
            # Border fade to guarantee A=0 at edges for clampmap
            dx_e = min(x, SIZE - 1 - x)
            dy_e = min(y, SIZE - 1 - y)
            edge = min(1.0, min(dx_e, dy_e) / 14.0)

            density = 0.0
            for lx, ly, rx, ry in lobes:
                dx = (x - lx) / rx
                dy = (y - ly) / ry
                d2 = dx * dx + dy * dy
                if d2 < 1.35:
                    density += math.exp(-d2 * 2.2)

            for dx0, dy0, rad in drops:
                d2 = ((x - dx0) ** 2 + (y - dy0) ** 2) / (rad * rad)
                if d2 < 1.4:
                    density += 0.85 * math.exp(-d2 * 2.6)

            # Subtle organic noise
            n = 0.85 + 0.30 * math.sin(x * 0.19 + seed) * math.cos(y * 0.23 - seed)
            val = density * n * edge

            alpha = max(0.0, min(1.0, (val - 0.28) * 2.1))
            if alpha <= 0.005:
                continue

            # Rich dark crimson core, slightly brighter edge
            core = min(1.0, val * 0.65)
            r = int(125 - 40 * core)
            g = int(16 - 8 * core)
            b = int(18 - 8 * core)
            a = int(alpha * 235)

            idx = (y * SIZE + x) * 4
            # TGA BGRA order
            buf[idx + 0] = b
            buf[idx + 1] = g
            buf[idx + 2] = r
            buf[idx + 3] = a

    return make_tga_rgba(SIZE, SIZE, bytes(buf))


def generate_mist() -> bytes:
    mist_size = 128
    cx, cy = mist_size * 0.5, mist_size * 0.5
    buf = bytearray(mist_size * mist_size * 4)
    for y in range(mist_size):
        for x in range(mist_size):
            dx = (x - cx) / (mist_size * 0.36)
            dy = (y - cy) / (mist_size * 0.36)
            d2 = dx * dx + dy * dy
            if d2 >= 2.2:
                continue
            falloff = math.exp(-d2 * 2.1)
            edge = min(1.0, min(x, mist_size - 1 - x, y, mist_size - 1 - y) / 10.0)
            a = int(max(0.0, min(1.0, falloff * edge)) * 180)
            if a <= 1:
                continue
            idx = (y * mist_size + x) * 4
            buf[idx + 0] = 14   # B
            buf[idx + 1] = 12   # G
            buf[idx + 2] = 115  # R
            buf[idx + 3] = a    # A
    return make_tga_rgba(mist_size, mist_size, bytes(buf))


def main() -> None:
    os.makedirs(os.path.dirname(OUT_PK3), exist_ok=True)
    shader_lines = ["// Sofia Edition — Blood Splatter Decals\n"]
    with zipfile.ZipFile(OUT_PK3, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for i in range(4):
            tex_path = f"textures/sofia/blood_splat{i}.tga"
            zf.writestr(tex_path, generate_splatter(1337 + i * 97))
            shader_lines.append(
                f"sofia_blood_splat{i}\n"
                "{\n"
                "\tpolygonOffset\n"
                "\t{\n"
                f"\t\tclampmap {tex_path}\n"
                "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n"
                "\t\trgbGen vertex\n"
                "\t\talphaGen vertex\n"
                "\t}\n"
                "}\n\n"
            )
        zf.writestr("textures/sofia/blood_mist.tga", generate_mist())
        shader_lines.append(
            "sofia_blood_mist\n"
            "{\n"
            "\tcull none\n"
            "\t{\n"
            "\t\tclampmap textures/sofia/blood_mist.tga\n"
            "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n"
            "\t\trgbGen vertex\n"
            "\t\talphaGen vertex\n"
            "\t}\n"
            "}\n\n"
        )
        zf.writestr("scripts/sofia_blood.shader", "".join(shader_lines))
    print(f"Wrote {OUT_PK3} ({os.path.getsize(OUT_PK3)} bytes)")


if __name__ == "__main__":
    main()
