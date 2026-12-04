#!/usr/bin/env python3
"""check_wordbank.py 的宿主测试（合成词表/C 词库/音频包）。"""

from __future__ import annotations

import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools" / "check_wordbank.py"

HEADER = "word\tipa\tpos\tzh\tpast\tpp\texample\tipa2\tpos2\tzh2\n"
C_HEADER = """// test
#include "wordbank_data.h"

const slowly_word_t slowly_words[] = {
"""
C_TAIL = "};\n\nconst size_t slowly_word_count = sizeof(slowly_words) / sizeof(slowly_words[0]);\n"


def pack(count: int, payload: bytes) -> bytes:
    offsets = [0]
    step = max(1, len(payload) // count)
    for i in range(1, count + 1):
        offsets.append(min(len(payload), step * i))
    offsets[-1] = len(payload)
    return b"SLWA" + struct.pack("<HHI", 1, count, 0) + b"".join(
        struct.pack("<I", o) for o in offsets
    ) + payload


def build(root: Path, audio_count: int) -> None:
    words = [("alpha", "ˈælfə"), ("bravo", "ˈbrɑːvoʊ")]
    (root / "words.tsv").write_text(
        HEADER + "".join(
            f'{w}\t{ipa}\tn.\t甲\t\t\t{w} is here.\t\t\t\n' for w, ipa in words
        ),
        encoding="utf-8",
    )
    (root / "wordbank_data.c").write_text(
        C_HEADER
        + "".join(f'    {{ "{w}" }},\n' for w, _ in words)
        + C_TAIL,
        encoding="utf-8",
    )
    audio = root / "audio"
    audio.mkdir(exist_ok=True)
    (audio / "slowly_audio.pack").write_bytes(pack(audio_count, b"\x00\x11\x22\x33"))
    (audio / "slowly_zh.pack").write_bytes(pack(audio_count, b"\x00\x44\x55\x66"))
    (root / "partitions.csv").write_text(
        "storage, data, spiffs, 0x400000, 0x400000,\n", encoding="utf-8"
    )


def run(root: Path) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [
            sys.executable,
            str(SCRIPT),
            "--tsv", str(root / "words.tsv"),
            "--c", str(root / "wordbank_data.c"),
            "--audio-dir", str(root / "audio"),
            "--partitions", str(root / "partitions.csv"),
        ],
        cwd=root,
        text=True,
        encoding="utf-8",
        errors="replace",
        capture_output=True,
    )


def main() -> int:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        build(root, 2)
        result = run(root)
        if result.returncode != 0:
            print(result.stdout)
            print(result.stderr, file=sys.stderr)
            raise SystemExit("FAIL: 正常输入应通过")
        build(root, 1)
        if run(root).returncode == 0:
            raise SystemExit("FAIL: 音频条数不一致时应失败")
    print("check_wordbank: PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
