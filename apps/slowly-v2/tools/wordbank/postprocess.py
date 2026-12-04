#!/usr/bin/env python3
"""把 SAPI 生成的 WAV 裁剪静音、归一化，并可选拼一个试听样带。

输入：16 kHz / 16 bit / 单声道 WAV 目录（gen_audio.ps1 的产物）。
输出：处理后的 WAV；同时打印时长，过短/过长会标出来，便于发现漏读或误读。

用法：
    python tools/wordbank/postprocess.py --in build/tts/raw --out build/tts/final
    python tools/wordbank/postprocess.py --in build/tts/raw --out build/tts/final \
        --sample build/tts/sample.wav --sample-words calm,argue,advice,ancient,journey,perhaps
"""

from __future__ import annotations

import argparse
import sys
import wave
from pathlib import Path

import numpy as np

SR = 16000
HEAD_KEEP = 0.08      # 句首保留 80 ms
TAIL_KEEP = 0.12      # 句尾保留 120 ms
GATE = 0.02           # 低于 2% 满幅视为静音
PEAK = 0.89           # -1 dBFS
FADE = 0.008          # 8 ms 淡入淡出，避免爆音


def load(path: Path) -> np.ndarray:
    with wave.open(str(path), "rb") as w:
        if w.getframerate() != SR or w.getnchannels() != 1 or w.getsampwidth() != 2:
            raise ValueError(f"{path.name}: 需要 {SR} Hz / 16 bit / 单声道")
        return np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.float32)


def save(path: Path, samples: np.ndarray) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(samples.astype("<i2").tobytes())


def trim_and_normalize(samples: np.ndarray) -> np.ndarray:
    idx = np.where(np.abs(samples) > GATE * 32768)[0]
    if len(idx) == 0:
        raise ValueError("整段静音")
    start = max(0, idx[0] - int(HEAD_KEEP * SR))
    end = min(len(samples), idx[-1] + int(TAIL_KEEP * SR))
    samples = samples[start:end]

    peak = float(np.max(np.abs(samples)))
    if peak > 0:
        samples = samples * (PEAK * 32768 / peak)

    fade = int(FADE * SR)
    if fade > 0 and len(samples) > 2 * fade:
        samples[:fade] *= np.linspace(0.0, 1.0, fade)
        samples[-fade:] *= np.linspace(1.0, 0.0, fade)
    return samples


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    ap = argparse.ArgumentParser()
    ap.add_argument("--in", dest="src", required=True)
    ap.add_argument("--out", dest="dst", required=True)
    ap.add_argument("--sample")
    ap.add_argument("--sample-words", default="")
    args = ap.parse_args()

    src, dst = Path(args.src), Path(args.dst)
    files = sorted(src.glob("*.wav"))
    if not files:
        raise SystemExit(f"{src} 里没有 WAV")

    durations: list[tuple[str, float]] = []
    processed: dict[str, np.ndarray] = {}
    for path in files:
        try:
            audio = trim_and_normalize(load(path))
        except ValueError as exc:
            raise SystemExit(f"{path.name}: {exc}")
        save(dst / path.name, audio)
        processed[path.stem] = audio
        durations.append((path.stem, len(audio) / SR))

    print(f"处理 {len(files)} 个 WAV -> {dst}")
    shorts = [f"{n}({d:.2f}s)" for n, d in durations if d < 0.35]
    longs = [f"{n}({d:.2f}s)" for n, d in durations if d > 1.60]
    avg = sum(d for _, d in durations) / len(durations)
    total = sum(d for _, d in durations)
    print(f"时长：平均 {avg:.2f}s，总 {total:.1f}s")
    if shorts:
        print("偏短（可能漏读）：" + ", ".join(shorts))
    if longs:
        print("偏长（可能是误读或拖音）：" + ", ".join(longs))

    if args.sample:
        words = [w.strip() for w in args.sample_words.split(",") if w.strip()] or [
            n for n, _ in durations[:8]
        ]
        gap = np.zeros(int(0.45 * SR), dtype=np.float32)
        parts: list[np.ndarray] = []
        for word in words:
            if word not in processed:
                raise SystemExit(f"样带单词不在产物里：{word}")
            parts.append(processed[word])
            parts.append(gap)
        save(Path(args.sample), np.concatenate(parts))
        print(f"样带 -> {args.sample}（{', '.join(words)}）")


if __name__ == "__main__":
    main()
