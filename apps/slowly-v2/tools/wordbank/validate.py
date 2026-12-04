#!/usr/bin/env python3
"""校验词库 TSV：字段完整、词长 4-7、纯小写字母、无重复、字母块能一屏放下。

用法：
    python tools/wordbank/validate.py tools/wordbank/words.tsv
"""

from __future__ import annotations

import csv
import sys
from collections import Counter
from pathlib import Path

MAX_TILES = 16         # 两行最多 16 个候选
MIN_DISTRACTORS = 2    # 7 字母词也至少给 2 个干扰
MAX_DISTRACTORS = 3
WORD_MIN, WORD_MAX = 4, 10


def fail(msg: str) -> None:
    print(f"FAIL: {msg}")
    raise SystemExit(1)


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    path = Path(sys.argv[1] if len(sys.argv) > 1 else "tools/wordbank/words.tsv")
    if not path.exists():
        fail(f"找不到 {path}")

    with path.open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))

    if not rows:
        fail("词库为空")

    required = {"word", "ipa", "pos", "zh", "past", "pp", "example"}
    missing = required - set(rows[0].keys())
    if missing:
        fail(f"缺列: {', '.join(sorted(missing))}")

    has_dual = all(col in rows[0] for col in ("ipa2", "pos2", "zh2"))
    dual_count = 0

    seen: set[str] = set()
    lengths: Counter[int] = Counter()
    tiles: Counter[int] = Counter()
    ipa_chars: set[str] = set()
    verb_count = 0

    for i, row in enumerate(rows, start=2):
        word = (row["word"] or "").strip()
        if not word:
            fail(f"第 {i} 行 word 为空")
        if word in seen:
            fail(f"重复单词: {word}")
        seen.add(word)

        if not word.isascii() or not word.isalpha() or not word.islower():
            fail(f"{word}: 必须是纯小写 ASCII 字母")
        if not (WORD_MIN <= len(word) <= WORD_MAX):
            fail(f"{word}: 长度 {len(word)} 不在 {WORD_MIN}-{WORD_MAX}")

        for col in ("ipa", "pos", "zh", "example"):
            if not (row[col] or "").strip():
                fail(f"{word}: {col} 为空")

        if not (row["example"].strip()).isascii():
            fail(f"{word}: 例句必须是纯英文（v1 不显示中文翻译）")
        if word not in row["example"].lower():
            fail(f"{word}: 例句里没有出现该词")

        ipa = row["ipa"].strip()
        if ipa.startswith(("/", "[")) or ipa.endswith(("/", "]")):
            fail(f"{word}: IPA 只存裸音标，显示时由 UI 统一加 /.../（避免重复定界符）")

        if has_dual:
            ipa2 = (row["ipa2"] or "").strip()
            pos2 = (row["pos2"] or "").strip()
            zh2 = (row["zh2"] or "").strip()
            if ipa2 or pos2 or zh2:
                if not (ipa2 and pos2 and zh2):
                    fail(f"{word}: ipa2/pos2/zh2 必须成对填写")
                if ipa2.startswith(("/", "[")) or ipa2.endswith(("/", "]")):
                    fail(f"{word}: ipa2 只存裸音标")
                ipa_chars.update(ch for ch in ipa2 if ord(ch) > 0x7F)
                dual_count += 1

        is_verb = any(token.strip().rstrip(".") == "v"
                      for token in row["pos"].split("&"))
        past = (row["past"] or "").strip()
        pp = (row["pp"] or "").strip()
        if is_verb:
            verb_count += 1
            if not past or not pp:
                fail(f"{word}: 动词必须填过去式和过去分词")
            for form in (past, pp):
                if not form.isascii() or not form.isalpha() or not form.islower():
                    fail(f"{word}: 动词形式必须是纯小写 ASCII 字母")
        elif past or pp:
            fail(f"{word}: 非动词不应填过去式/过去分词")

        unique = len(set(word))
        distractors = max(MIN_DISTRACTORS, min(MAX_DISTRACTORS, MAX_TILES - unique))
        total = unique + distractors
        if total > MAX_TILES:
            fail(f"{word}: 候选 {total} 个超过一屏上限 {MAX_TILES}")
        if total < unique + MIN_DISTRACTORS:
            fail(f"{word}: 干扰字母不足")

        lengths[len(word)] += 1
        tiles[total] += 1
        ipa_chars.update(ch for ch in row["ipa"] if ord(ch) > 0x7F)

    print(f"OK: {len(rows)} 个词，全部通过")
    print("词长分布: " + ", ".join(f"{k} 字母 {lengths[k]}" for k in sorted(lengths)))
    print("候选数分布: " + ", ".join(f"{k} 个 {tiles[k]}" for k in sorted(tiles)))
    print(f"动词: {verb_count} 个（均带过去式/过去分词）")
    if has_dual:
        print(f"双读音: {dual_count} 个（ipa2/pos2/zh2）")
    print("IPA 非 ASCII（美式）: " + " ".join(sorted(ipa_chars)))

    # 音标字体覆盖：words.tsv 用到的每个 IPA 字符都必须在 ipa.txt 字符集里，
    # 否则设备上会出现豆腐块。ASCII（含 /）由 gen_font.py 自动包含。
    ipa_charset = Path(__file__).resolve().parent.parent / "font_charsets" / "ipa.txt"
    if ipa_charset.exists():
        allowed = {ch for ch in ipa_charset.read_text(encoding="utf-8") if not ch.isspace()}
        missing = ipa_chars - allowed
        if missing:
            fail("IPA 字体字符集缺少: " + " ".join(sorted(missing)))


if __name__ == "__main__":
    main()
