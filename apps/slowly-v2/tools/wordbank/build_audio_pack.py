#!/usr/bin/env python3
"""把词表的 WAV 编成一份 ADPCM 资源包（main/audio/slowly_audio.pack 或 slowly_zh.pack）。

包格式（小端）：
    magic  4 字节  "SLWA"
    version u16    = 1
    count   u16    = 词数
    reserved u32   = 0
    offsets (count+1) × u32   相对数据区起点的字节偏移
    data    ADPCM（每字节两个样本，低半字节在前）

用法：
    python tools/wordbank/build_audio_pack.py \
        --tsv tools/wordbank/words.tsv \
        --wav-dir build/tts/final-zira-300 \
        --out main/audio/slowly_audio.pack
"""

from __future__ import annotations

import argparse
import hashlib
import struct
import sys
import wave
from pathlib import Path

import numpy as np

import adpcm

MAGIC = b"SLWA"
VERSION = 1


def load_wav(path: Path) -> np.ndarray:
    with wave.open(str(path), "rb") as w:
        if w.getframerate() != 16000 or w.getnchannels() != 1 or w.getsampwidth() != 2:
            raise SystemExit(f"{path.name}: 需要 16 kHz / 16 bit / 单声道")
        return np.frombuffer(w.readframes(w.getnframes()), dtype="<i2")


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    ap = argparse.ArgumentParser()
    ap.add_argument("--tsv", required=True)
    ap.add_argument("--wav-dir", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()

    words = [
        line.split("\t")[0].strip()
        for line in Path(args.tsv).read_text(encoding="utf-8").splitlines()[1:]
        if line.strip()
    ]
    if not words:
        raise SystemExit("词库为空")

    wav_dir = Path(args.wav_dir)
    blobs: list[bytes] = []
    for word in words:
        path = wav_dir / f"{word}.wav"
        if not path.exists():
            raise SystemExit(f"缺少音频：{path}")
        blobs.append(adpcm.encode(load_wav(path)))

    offsets = [0]
    for blob in blobs:
        offsets.append(offsets[-1] + len(blob))

    header = MAGIC + struct.pack("<HHI", VERSION, len(words), 0)
    offset_table = b"".join(struct.pack("<I", off) for off in offsets)
    pack = header + offset_table + b"".join(blobs)

    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(pack)

    digest = hashlib.sha256(pack).hexdigest()
    print(f"{out}: {len(pack)} 字节，{len(words)} 个词")
    print(f"数据区 {offsets[-1]} 字节，平均 {offsets[-1] / len(words):.0f} 字节/词")
    print(f"SHA-256: {digest}")


if __name__ == "__main__":
    main()
