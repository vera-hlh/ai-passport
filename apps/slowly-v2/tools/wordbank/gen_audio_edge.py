#!/usr/bin/env python3
"""用 edge-tts 生成单词发音（在线生成，设备侧仍然离线）。

生成期依赖（装到任意目录后加 PYTHONPATH，或直接 pip install）：
    pip install --index-url https://pypi.org/simple edge-tts miniaudio

输出 16 kHz / 16 bit / 单声道 WAV，供 postprocess.py 裁剪归一化。
注意：edge-tts 的语音许可只覆盖生成期试用；正式分发前确认音源许可。

用法：
    python tools/wordbank/gen_audio_edge.py \
        --tsv tools/wordbank/words.tsv --out build/tts/uk-normal \
        --voice en-GB-SoniaNeural --rate 0%
"""

from __future__ import annotations

import argparse
import asyncio
import sys
import wave
from pathlib import Path

import edge_tts
import miniaudio

SR = 16000


async def synth(word: str, voice: str, rate: str, out: Path) -> None:
    audio = bytearray()
    communicate = edge_tts.Communicate(word, voice, rate=rate)
    async for chunk in communicate.stream():
        if chunk["type"] == "audio":
            audio.extend(chunk["data"])
    if not audio:
        raise RuntimeError("空音频")

    decoded = miniaudio.decode(
        bytes(audio),
        output_format=miniaudio.SampleFormat.SIGNED16,
        nchannels=1,
        sample_rate=SR,
    )
    out.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(out), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(decoded.samples)


async def main_async(args: argparse.Namespace) -> None:
    lines = Path(args.tsv).read_text(encoding="utf-8").splitlines()
    words = [line.split("\t")[0].strip() for line in lines[1:] if line.strip()]
    if not words:
        raise SystemExit("词库为空")

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    sem = asyncio.Semaphore(args.concurrency)

    async def one(word: str) -> None:
        if not (word.isascii() and word.isalpha() and word.islower()):
            raise SystemExit(f"非法单词：{word}")
        path = out_dir / f"{word}.wav"
        async with sem:
            for attempt in range(1, args.retries + 1):
                try:
                    await synth(word, args.voice, args.rate, path)
                    print(f"{word} ok")
                    return
                except Exception as exc:  # 网络抖动重试
                    if attempt == args.retries:
                        raise SystemExit(f"{word}: {exc}")
                    await asyncio.sleep(1.0 * attempt)

    await asyncio.gather(*(one(w) for w in words))
    print(f"完成 {len(words)} 个 WAV -> {out_dir}（voice={args.voice} rate={args.rate}）")


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--tsv", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--voice", default="en-GB-SoniaNeural")
    ap.add_argument("--rate", default="+0%", help="如 +0%%、-15%%")
    ap.add_argument("--concurrency", type=int, default=4)
    ap.add_argument("--retries", type=int, default=2)
    args = ap.parse_args()
    asyncio.run(main_async(args))


if __name__ == "__main__":
    main()
