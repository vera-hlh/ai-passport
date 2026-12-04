#!/usr/bin/env python3
"""生成编码 A/B 试听：16k PCM / 16k ADPCM / 8k PCM。

用法：
    python tools/wordbank/ab_codec.py --src build/tts/final-uk-ryan --out build/tts
"""

from __future__ import annotations

import argparse
import sys
import wave
from pathlib import Path

import numpy as np

import adpcm

SR = 16000
WORDS = ["calm", "argue", "advice", "ancient", "journey", "perhaps", "promise", "smile"]


def load(path: Path) -> np.ndarray:
    with wave.open(str(path), "rb") as w:
        if w.getframerate() != SR or w.getnchannels() != 1 or w.getsampwidth() != 2:
            raise SystemExit(f"{path.name}: 需要 16k/16bit/mono")
        return np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.int16)


def save(path: Path, samples: np.ndarray, rate: int = SR) -> None:
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(np.asarray(samples, dtype="<i2").tobytes())


def band_limit(x: np.ndarray, cutoff: float = 0.25, taps: int = 63) -> np.ndarray:
    """加窗 sinc 低通；cutoff 是相对输入采样率的归一化频率（0.25 = 4 kHz @16k）。"""
    n = np.arange(taps) - (taps - 1) / 2.0
    h = np.sinc(2.0 * cutoff * n) * np.hamming(taps)
    h /= h.sum()
    return np.convolve(x.astype(np.float64), h, mode="same")


def downsample_8k(x: np.ndarray) -> np.ndarray:
    return np.round(band_limit(x)[::2]).astype(np.int16)


def upsample_16k(x8: np.ndarray) -> np.ndarray:
    old = np.arange(len(x8), dtype=np.float64)
    new = np.arange(len(x8) * 2, dtype=np.float64) / 2.0
    return np.round(np.interp(new, old, x8.astype(np.float64))).astype(np.int16)


def mix(parts: list[np.ndarray]) -> np.ndarray:
    gap = np.zeros(int(0.4 * SR), dtype=np.int16)
    out: list[np.ndarray] = []
    for part in parts:
        out.extend([part, gap])
    return np.concatenate(out)


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()

    src, out = Path(args.src), Path(args.out)
    pcm16 = [load(src / f"{w}.wav") for w in WORDS]

    # 16k ADPCM：编码后解码回 PCM，等价于设备端听到的结果
    adpcm16 = [adpcm.decode(adpcm.encode(p), len(p)).astype(np.int16) for p in pcm16]

    # 8k PCM：先降到 8k（带限），为了拼成一个 A/B 文件再插值回 16k
    pcm8 = [downsample_8k(p) for p in pcm16]
    pcm8_for_mix = [upsample_16k(p) for p in pcm8]

    out.mkdir(parents=True, exist_ok=True)
    save(out / "ab-16k-pcm.wav", mix(pcm16))
    save(out / "ab-16k-adpcm.wav", mix(adpcm16))
    save(out / "ab-8k-pcm-16k.wav", mix(pcm8_for_mix))
    save(out / "ab-8k-pcm-native.wav", mix(pcm8), rate=8000)

    # 一个文件顺序播放三段，方便一次听完
    def section(parts: list[np.ndarray]) -> list[np.ndarray]:
        out_parts: list[np.ndarray] = []
        for p in parts:
            out_parts.extend([p, np.zeros(int(0.4 * SR), dtype=np.int16)])
        out_parts.append(np.zeros(int(1.2 * SR), dtype=np.int16))
        return out_parts

    combined = np.concatenate(section(pcm16) + section(adpcm16) + section(pcm8_for_mix))
    save(out / "ab-codecs.wav", combined)

    for name, seconds, bytes_per_word in [
        ("16k PCM", sum(len(p) for p in pcm16) / 16000,
         sum(len(p) * 2 for p in pcm16) / len(pcm16)),
        ("16k ADPCM", sum(len(p) for p in pcm16) / 16000,
         sum((len(p) + 1) // 2 for p in pcm16) / len(pcm16)),
        ("8k PCM", sum(len(p) for p in pcm8) / 8000,
         sum(len(p) * 2 for p in pcm8) / len(pcm8)),
    ]:
        print(f"{name:10s} {seconds:5.2f}s  {bytes_per_word/1024:5.1f} KB/词  "
              f"300 词约 {bytes_per_word*300/1024/1024:4.2f} MB")

    snr = adpcm.snr_db(np.concatenate(pcm16), np.concatenate(adpcm16))
    print(f"16k ADPCM 对原 PCM 的 SNR：{snr:.1f} dB")
    print(f"A/B 文件 -> {out / 'ab-codecs.wav'}")


if __name__ == "__main__":
    main()
