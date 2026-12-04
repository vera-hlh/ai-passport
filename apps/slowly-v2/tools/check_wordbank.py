#!/usr/bin/env python3
"""校验词表、C 词表与音频包三者一致，并确认中文包放得进 storage。

用法：
    python tools/check_wordbank.py
    python tools/check_wordbank.py --tsv tools/wordbank/words.tsv \
        --c main/wordbank_data.c --audio-dir main/audio --partitions partitions.csv
"""

from __future__ import annotations

import argparse
import hashlib
import re
import struct
import sys
from pathlib import Path

MAGIC = b"SLWA"
VERSION = 1
HEADER_BYTES = 12


def read_tsv(path: Path) -> list[dict[str, str]]:
    import csv

    with path.open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    if not rows:
        raise ValueError(f"{path} 为空")
    return rows


def c_words(path: Path) -> list[str]:
    words: list[str] = []
    for line in path.read_text(encoding="utf-8").splitlines():
        match = re.match(r'\s*\{\s*"((?:[^"\\]|\\.)*)"', line)
        if match:
            words.append(match.group(1))
    return words


def read_pack(path: Path) -> tuple[int, int, list[int]]:
    raw = path.read_bytes()
    if len(raw) < HEADER_BYTES or raw[:4] != MAGIC:
        raise ValueError(f"{path.name}: 不是 SLWA 包")
    version, count, _reserved = struct.unpack_from("<HHI", raw, 4)
    if version != VERSION:
        raise ValueError(f"{path.name}: 包版本 {version} != {VERSION}")
    offsets_bytes = 4 * (count + 1)
    if len(raw) < HEADER_BYTES + offsets_bytes:
        raise ValueError(f"{path.name}: 偏移表越界")
    offsets = list(struct.unpack_from(f"<{count + 1}I", raw, HEADER_BYTES))
    if offsets[0] != 0 or offsets != sorted(offsets):
        raise ValueError(f"{path.name}: 偏移表不是递增")
    data_len = len(raw) - HEADER_BYTES - offsets_bytes
    if offsets[-1] != data_len:
        raise ValueError(f"{path.name}: 末尾偏移 {offsets[-1]} != 数据区 {data_len}")
    return count, len(raw), offsets


def storage_size(partitions: Path) -> int | None:
    for line in partitions.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        fields = [f.strip() for f in line.split(",")]
        if len(fields) >= 5 and fields[0] == "storage":
            return int(fields[4], 0)
    return None


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    ap = argparse.ArgumentParser()
    ap.add_argument("--tsv", default="tools/wordbank/words.tsv")
    ap.add_argument("--c", default="main/wordbank_data.c")
    ap.add_argument("--audio-dir", default="main/audio")
    ap.add_argument("--partitions", default="partitions.csv")
    args = ap.parse_args()

    tsv, c_path = Path(args.tsv), Path(args.c)
    audio_dir, partitions = Path(args.audio_dir), Path(args.partitions)

    rows = read_tsv(tsv)
    words = [r["word"].strip() for r in rows]
    if len(set(words)) != len(words):
        raise SystemExit("FAIL: 词表里有重复单词")

    if len(c_words(c_path)) != len(words):
        raise SystemExit(f"FAIL: {c_path} 行数 {len(c_words(c_path))} != 词表 {len(words)}")
    if c_words(c_path) != words:
        raise SystemExit(f"FAIL: {c_path} 的词序与词表不一致")

    total = 0
    for name in ("slowly_audio.pack", "slowly_zh.pack"):
        path = audio_dir / name
        count, size, _ = read_pack(path)
        if count != len(words):
            raise SystemExit(f"FAIL: {name} 有 {count} 条，词表 {len(words)} 条")
        total += size
        print(f"{name}: {size} 字节, {count} 条, SHA-256 {hashlib.sha256(path.read_bytes()).hexdigest()}")

    zh_size = (audio_dir / "slowly_zh.pack").stat().st_size
    part_size = storage_size(partitions)
    if part_size is None:
        raise SystemExit("FAIL: partitions.csv 里没有 storage 分区")
    if zh_size > part_size:
        raise SystemExit(f"FAIL: 中文包 {zh_size} 字节超过 storage {part_size} 字节")
    print(f"storage: 中文包占 {zh_size / part_size:.1%}（{zh_size}/{part_size} 字节）")
    print(f"音频包合计 {total} 字节")
    print("词表/词库/音频包: PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
