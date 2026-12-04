#!/usr/bin/env python3
"""用 edge-tts 生成中文释义语音（在线生成，设备侧仍然离线）。

生成期依赖（与英文脚本相同）：
    edge-tts miniaudio

输入是 10 列词表；朗读 `zh`，双读音词再把 `zh2` 用逗号接上（相同释义不重复）。
输出 16 kHz / 16 bit / 单声道 WAV，文件名 `<word>.wav`，供
build_audio_pack.py 按词表顺序打包。

用法：
    python tools/wordbank/gen_zh_audio.py \
        --tsv tools/wordbank/words.tsv --out build/tts/zh-raw \
        --voice zh-CN-YunyangNeural --rate=-10%
"""

from __future__ import annotations

import argparse
import asyncio
import csv
import sys
import wave
from pathlib import Path

import edge_tts
import miniaudio

SR = 16000


def tts_text(row: dict[str, str]) -> str:
    text = (row.get("zh") or "").strip()
    second = (row.get("zh2") or "").strip()
    if second and second not in text:
        text = f"{text}，{second}"
    # Edge TTS 对省略号/括号的处理不稳定，朗读前去掉装饰性标点；
    # “(美)”表示美式用法，读成“美式”比直接删掉自然。
    text = text.replace("(美)", "美式").replace("（美）", "美式")
    for ch in "…()（）[]【】":
        text = text.replace(ch, "")
    return text


async def synth(text: str, voice: str, rate: str, out: Path) -> None:
    audio = bytearray()
    communicate = edge_tts.Communicate(text, voice, rate=rate)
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
    with Path(args.tsv).open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    if not rows:
        raise SystemExit("词库为空")

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    sem = asyncio.Semaphore(args.concurrency)

    async def one(row: dict[str, str]) -> None:
        word = (row.get("word") or "").strip()
        text = tts_text(row)
        if not word or not text:
            raise SystemExit(f"缺少 word/zh：{row}")
        path = out_dir / f"{word}.wav"
        async with sem:
            for attempt in range(1, args.retries + 1):
                try:
                    await synth(text, args.voice, args.rate, path)
                    print(f"{word} ok")
                    return
                except Exception as exc:  # 网络抖动重试
                    if attempt == args.retries:
                        raise SystemExit(f"{word}: {exc}")
                    await asyncio.sleep(1.0 * attempt)

    await asyncio.gather(*(one(r) for r in rows))
    print(f"完成 {len(rows)} 个 WAV -> {out_dir}（voice={args.voice} rate={args.rate}）")


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--tsv", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--voice", default="zh-CN-YunyangNeural")
    ap.add_argument("--rate", default="-10%", help="如 -10%%、+0%%")
    ap.add_argument("--concurrency", type=int, default=3)
    ap.add_argument("--retries", type=int, default=3)
    args = ap.parse_args()
    asyncio.run(main_async(args))


if __name__ == "__main__":
    main()
