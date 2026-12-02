"""Decode a captured shot.txt into a PNG (RGB565 little-endian).

Usage: python tools/shot_decode.py --input shot.txt --out shot.png [--scale 2]
"""
import argparse
import base64
import zlib
from pathlib import Path

from PIL import Image


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--input", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--scale", type=int, default=1)
    args = ap.parse_args()

    lines = Path(args.input).read_text(encoding="ascii", errors="replace").splitlines()
    width = height = None
    tiles = []
    current = None

    for line in lines:
        if line.startswith("SHOT1 "):
            parts = line.split()
            width, height = int(parts[1]), int(parts[2])
        elif line.startswith("T "):
            _, x, y, w, h, nbytes, crc = line.split()
            current = {"x": int(x), "y": int(y), "w": int(w), "h": int(h),
                       "bytes": int(nbytes), "crc": int(crc), "data": bytearray()}
            tiles.append(current)
        elif line.startswith("D "):
            if current is None:
                raise SystemExit("D 行出现在 T 行之前")
            _, _seq, b64 = line.split(maxsplit=2)
            current["data"] += base64.b64decode(b64)
        elif line.startswith("SHOT1-END"):
            break

    if not width or not height or not tiles:
        raise SystemExit("没有解析到完整的帧")

    frame = bytearray(width * height * 2)
    for tile in tiles:
        data = bytes(tile["data"])
        if len(data) != tile["bytes"]:
            raise SystemExit(f"块大小不符: {len(data)} != {tile['bytes']}")
        if zlib.crc32(data) & 0xFFFFFFFF != tile["crc"]:
            raise SystemExit(f"块 CRC 校验失败: ({tile['x']},{tile['y']})")
        for row in range(tile["h"]):
            src = row * tile["w"] * 2
            dst = ((tile["y"] + row) * width + tile["x"]) * 2
            frame[dst:dst + tile["w"] * 2] = data[src:src + tile["w"] * 2]

    rgb = bytearray(width * height * 3)
    for i in range(width * height):
        lo = frame[i * 2]
        hi = frame[i * 2 + 1]
        value = lo | (hi << 8)          # little-endian RGB565
        r = (value >> 11) & 0x1F
        g = (value >> 5) & 0x3F
        b = value & 0x1F
        rgb[i * 3 + 0] = (r << 3) | (r >> 2)
        rgb[i * 3 + 1] = (g << 2) | (g >> 4)
        rgb[i * 3 + 2] = (b << 3) | (b >> 2)

    img = Image.frombytes("RGB", (width, height), bytes(rgb))
    if args.scale > 1:
        img = img.resize((width * args.scale, height * args.scale), Image.NEAREST)
    img.save(args.out)
    print(f"OK {width}x{height} -> {args.out}")


if __name__ == "__main__":
    main()
