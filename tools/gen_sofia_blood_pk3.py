#!/usr/bin/env python3
"""Slice 2x2 blood/mist sprite sheets into 512x512 RGBA TGAs and pack zzzz_sofia_blood.pk3."""

import math
import os
import random
import shutil
import struct
import zipfile
from PIL import Image, ImageFilter

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAW_DIR = os.path.join(REPO_ROOT, "assets", "sofia_blood_raw")
OUT_PK3 = os.path.expanduser("~/.openmohaa/main/zzzz_sofia_blood.pk3")
GOG_PK3 = "/var/mnt/nvme-game-3/gog/Medal of Honor - Allied Assault War Chest/main/zzzz_sofia_blood.pk3"
TARGET_SIZE = 512
CONTENT_MAX = int(TARGET_SIZE * 0.76)  # >= 12% transparent margin on every side

CATEGORIES = [
    ("primary", "white", True),
    ("streak",  "white", True),
    ("cluster", "white", True),
    ("soak",    "white", True),
    ("puff",    "black", False),
]


def make_tga_rgba(width: int, height: int, rgba_bytes: bytes) -> bytes:
    header = struct.pack(
        "<BBBHHBHHHHBB",
        0, 0, 2,
        0, 0, 0,
        0, 0,
        width, height,
        32, 0x28,
    )
    # Convert RGBA -> BGRA for 32-bit TGA
    bgra = bytearray(len(rgba_bytes))
    bgra[0::4] = rgba_bytes[2::4]
    bgra[1::4] = rgba_bytes[1::4]
    bgra[2::4] = rgba_bytes[0::4]
    bgra[3::4] = rgba_bytes[3::4]
    return header + bytes(bgra)


def extract_quadrant(img: Image.Image, key_mode: str, noise_floor: float) -> Image.Image:
    w, h = img.size
    src = img.convert("RGB").getdata()
    out = bytearray(w * h * 4)

    if key_mode == "white":
        denom = 0.72
        for i, (r, g, b) in enumerate(src):
            inv = 1.0 - (min(r, g, b) / 255.0)
            if inv <= noise_floor:
                continue
            a = min(1.0, ((inv - noise_floor) / denom) ** 1.15)
            if a <= 0.01:
                continue
            # Un-premultiply against white and grade into deep RealRTCW maroon-crimson
            a_safe = max(a, 0.12)
            fr = max(0.0, min(255.0, (r - (1.0 - a) * 255.0) / a_safe))
            fg = max(0.0, min(255.0, (g - (1.0 - a) * 255.0) / a_safe))
            fb = max(0.0, min(255.0, (b - (1.0 - a) * 255.0) / a_safe))
            idx = i * 4
            out[idx + 0] = int(8 + 14 * (fr / 255.0))
            out[idx + 1] = int(2 + 2 * (fg / 255.0))
            out[idx + 2] = int(2 + 2 * (fb / 255.0))
            out[idx + 3] = int(a * 228.0)
    else:
        denom = 0.85
        for i, (r, g, b) in enumerate(src):
            lum = (0.299 * r + 0.587 * g + 0.114 * b) / 255.0
            if lum <= noise_floor:
                continue
            a = min(1.0, (lum - noise_floor) / denom)
            if a <= 0.01:
                continue
            idx = i * 4
            out[idx + 0] = 255
            out[idx + 1] = 255
            out[idx + 2] = 255
            out[idx + 3] = int(a * 255.0)

    rgba = Image.frombytes("RGBA", (w, h), bytes(out))
    # Trim to non-trivial alpha bounding box
    alpha_band = rgba.getchannel("A").point(lambda v: 255 if v > 8 else 0)
    bbox = alpha_band.getbbox()
    if bbox:
        rgba = rgba.crop(bbox)

    cw, ch = rgba.size
    scale = min(CONTENT_MAX / max(cw, 1), CONTENT_MAX / max(ch, 1))
    nw = max(1, int(round(cw * scale)))
    nh = max(1, int(round(ch * scale)))
    resized = rgba.resize((nw, nh), Image.Resampling.LANCZOS)

    canvas = Image.new("RGBA", (TARGET_SIZE, TARGET_SIZE), (0, 0, 0, 0))
    canvas.paste(resized, ((TARGET_SIZE - nw) // 2, (TARGET_SIZE - nh) // 2))
    return canvas


def generate_boot_sole(is_right: bool, size: int = 256) -> Image.Image:
    """Synthesize a weathered WWII combat-boot sole smudge (256x256 RGBA, >=15% margin)."""
    rng = random.Random(0xB007501E)
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    px = img.load()

    # Bounds leave >= 15% transparent margin on all 4 sides (~39px on 256)
    cx = size * 0.5
    for y in range(size):
        ny = (y / float(size - 1)) * 2.0 - 1.0  # [-1, 1]
        if ny < -0.68 or ny > 0.68:
            continue
        for x in range(size):
            nx = (x / float(size - 1)) * 2.0 - 1.0  # [-1, 1]
            if is_right:
                nx = -nx
            if nx < -0.65 or nx > 0.65:
                continue

            # Asymmetric boot sole: forefoot/ball pad (ny in [-0.66, -0.02]),
            # clean dry arch gap (ny in [-0.02, 0.22]), heel block (ny in [0.22, 0.66])
            alpha = 0.0
            if -0.66 <= ny <= -0.02:
                # Forefoot pad: slightly wider on outer/left side, tapered toe
                t = (ny + 0.66) / 0.64  # 0 at toe, 1 at arch
                half_w = 0.22 + 0.14 * math.sin(t * math.pi * 0.85)
                center_x = -0.02 + 0.03 * math.sin(t * math.pi)
                dx = (nx - center_x) / half_w
                dy = (ny + 0.34) / 0.32
                d = math.sqrt(dx * dx + dy * dy)
                if d < 1.0:
                    edge = max(0.0, 1.0 - d)
                    alpha = min(1.0, edge * 2.4)
                    # Lug tread horizontal/diagonal gaps
                    lug = math.sin(ny * 48.0 + nx * 6.0)
                    if lug > 0.55:
                        alpha *= 0.22
            elif 0.22 <= ny <= 0.66:
                # Heel block: rounded-square
                dx = abs(nx) / 0.25
                dy = abs(ny - 0.44) / 0.21
                d = max(dx, dy) * 0.78 + math.sqrt(dx * dx + dy * dy) * 0.22
                if d < 1.0:
                    edge = max(0.0, 1.0 - d)
                    alpha = min(1.0, edge * 2.6)
                    # Subtle hobnail / heel tread breakup
                    if math.sin(ny * 42.0) > 0.62:
                        alpha *= 0.28

            if alpha <= 0.02:
                continue

            # Organic smear / edge breakup noise
            n = (math.sin(x * 0.37 + y * 0.23) * math.cos(x * 0.19 - y * 0.41) + 1.0) * 0.5
            grain = 0.65 + 0.35 * n + (rng.random() - 0.5) * 0.18
            alpha = max(0.0, min(1.0, alpha * grain))
            if alpha <= 0.03:
                continue

            # Exact RealRTCW HD dark maroon-crimson palette (R: 12..28, G: 2..5, B: 2..5)
            tone = 0.35 + 0.65 * n
            r = int(12 + 16 * tone)
            g = int(2 + 3 * tone)
            b = int(2 + 3 * tone)
            a = int(alpha * 242.0)
            px[x, y] = (r, g, b, a)

    return img


def extract_lens_quadrant(img: Image.Image) -> Image.Image:
    """Extract fine camera-lens blood droplets with 3x3 dilation so 1-2px flecks stay crisp."""
    w, h = img.size
    src = img.convert("RGB").getdata()
    out = bytearray(w * h * 4)
    noise_floor = 0.012
    denom = 0.35

    for i, (r, g, b) in enumerate(src):
        inv = 1.0 - (min(r, g, b) / 255.0)
        if inv <= noise_floor:
            continue
        a = min(1.0, ((inv - noise_floor) / denom) ** 0.75)
        if a <= 0.01:
            continue
        idx = i * 4
        tone = min(1.0, a * 1.15)
        out[idx + 0] = int(88 + 77 * tone)
        out[idx + 1] = int(10 + 10 * tone)
        out[idx + 2] = int(10 + 10 * tone)
        out[idx + 3] = int(a * 248.0)

    rgba = Image.frombytes("RGBA", (w, h), bytes(out))
    # Dilate alpha slightly before downscaling so sub-pixel flecks survive
    r_ch, g_ch, b_ch, a_ch = rgba.split()
    a_ch = a_ch.filter(ImageFilter.MaxFilter(3))
    rgba = Image.merge("RGBA", (r_ch, g_ch, b_ch, a_ch))
    return rgba.resize((TARGET_SIZE, TARGET_SIZE), Image.Resampling.LANCZOS)


def main() -> None:
    os.makedirs(os.path.dirname(OUT_PK3), exist_ok=True)
    shader_lines = ["// Sofia Edition — Categorized Blood & Mist Sprite Pools\n\n"]

    with zipfile.ZipFile(OUT_PK3, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for cat, key_mode, is_decal in CATEGORIES:
            raw_path = os.path.join(RAW_DIR, f"{cat}.jpg")
            sheet = Image.open(raw_path)
            sw, sh = sheet.size
            hw, hh = sw // 2, sh // 2
            quads = [
                (0, 0, hw, hh),
                (hw, 0, sw, hh),
                (0, hh, hw, sh),
                (hw, hh, sw, sh),
            ]
            noise_floor = 0.03 if cat == "cluster" else (0.025 if key_mode == "black" else 0.04)

            for idx, box in enumerate(quads, start=1):
                qimg = extract_quadrant(sheet.crop(box), key_mode, noise_floor)
                tga_path = f"sprites/sofia_blood/sofia_blood_{cat}_{idx:02d}.tga"
                zf.writestr(tga_path, make_tga_rgba(TARGET_SIZE, TARGET_SIZE, qimg.tobytes()))

                shader_name = f"sofia_blood_{cat}_{idx:02d}"
                header_kw = "\tcull none\n\tpolygonOffset\n" if is_decal else "\tcull none\n"
                shader_lines.append(
                    f"{shader_name}\n"
                    "{\n"
                    f"{header_kw}"
                    "\t{\n"
                    f"\t\tclampmap {tga_path}\n"
                    "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n"
                    "\t\trgbGen vertex\n"
                    "\t\talphaGen vertex\n"
                    "\t}\n"
                    "}\n\n"
                )

        sheet = Image.open(os.path.join(RAW_DIR, "lens_b.jpg"))
        sw, sh = sheet.size
        hw, hh = sw // 2, sh // 2
        quads = [
            (0, 0, hw, hh),
            (hw, 0, sw, hh),
            (0, hh, hw, sh),
            (hw, hh, sw, sh),
        ]
        for q_idx, box in enumerate(quads, start=1):
            base_q = extract_lens_quadrant(sheet.crop(box))
            for variant_idx, qimg in [
                (q_idx, base_q),
                (q_idx + 4, base_q.transpose(Image.Transpose.ROTATE_180).transpose(Image.Transpose.FLIP_LEFT_RIGHT)),
            ]:
                tga_path = f"sprites/sofia_blood/lens_{variant_idx:02d}.tga"
                zf.writestr(tga_path, make_tga_rgba(TARGET_SIZE, TARGET_SIZE, qimg.tobytes()))
                shader_lines.append(
                    f"sofia_blood_lens_{variant_idx:02d}\n"
                    "{\n"
                    "\tnomipmaps\n"
                    "\tcull none\n"
                    "\t{\n"
                    f"\t\tclampmap {tga_path}\n"
                    "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n"
                    "\t\trgbGen vertex\n"
                    "\t\talphaGen vertex\n"
                    "\t}\n"
                    "}\n\n"
                )

        for is_right, fname, shname in [
            (False, "boot_left.tga", "sofia_blood_boot_l"),
            (True, "boot_right.tga", "sofia_blood_boot_r"),
        ]:
            bimg = generate_boot_sole(is_right, 256)
            tga_path = f"sprites/sofia_blood/{fname}"
            zf.writestr(tga_path, make_tga_rgba(256, 256, bimg.tobytes()))
            shader_lines.append(
                f"{shname}\n"
                "{\n"
                "\tcull none\n"
                "\tpolygonOffset\n"
                "\t{\n"
                f"\t\tclampmap {tga_path}\n"
                "\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n"
                "\t\trgbGen vertex\n"
                "\t\talphaGen vertex\n"
                "\t}\n"
                "}\n\n"
            )

        zf.writestr("scripts/sofia_blood.shader", "".join(shader_lines))

    if os.path.isdir(os.path.dirname(GOG_PK3)):
        shutil.copy2(OUT_PK3, GOG_PK3)

    print(f"Wrote {OUT_PK3} ({os.path.getsize(OUT_PK3)} bytes)")


if __name__ == "__main__":
    main()
