#!/usr/bin/env python3
"""把 words.tsv 生成为固件用的 C 词表（main/wordbank_data.c/.h）。

只生成元数据；音频以后单独打包。生成后直接提交，不在构建时运行。

用法：
    python tools/wordbank/gen_words_c.py tools/wordbank/words.tsv main
"""

from __future__ import annotations

import csv
import sys
from pathlib import Path


def c_string(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    tsv = Path(sys.argv[1] if len(sys.argv) > 1 else "tools/wordbank/words.tsv")
    out_dir = Path(sys.argv[2] if len(sys.argv) > 2 else "main")

    with tsv.open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    if not rows:
        raise SystemExit("词库为空")

    columns = ["word", "ipa", "pos", "zh", "ipa2", "pos2", "zh2",
               "past", "pp", "example"]
    header = out_dir / "wordbank_data.h"
    source = out_dir / "wordbank_data.c"

    header.write_text(
        """// main/wordbank_data.h —— 由 tools/wordbank/gen_words_c.py 生成，请勿手改。
#pragma once

#include <stddef.h>

typedef struct {
    const char *word;
    const char *ipa;       // 裸音标，显示时由 UI 加 /.../
    const char *pos;
    const char *zh;
    const char *ipa2;      // 第二读音；只有异音同形词使用，否则为空串
    const char *pos2;      // 第二读音词性
    const char *zh2;       // 第二读音对应中文
    const char *past;      // 动词过去式；非动词为空串
    const char *pp;        // 动词过去分词；非动词为空串
    const char *example;   // 纯英文例句
} slowly_word_t;

extern const slowly_word_t slowly_words[];
extern const size_t slowly_word_count;
""",
        encoding="utf-8",
    )

    lines = [
        "// main/wordbank_data.c —— 由 tools/wordbank/gen_words_c.py 生成，请勿手改。",
        '#include "wordbank_data.h"',
        "",
        "const slowly_word_t slowly_words[] = {",
    ]
    for row in rows:
        values = ", ".join(c_string(row[col].strip()) for col in columns)
        lines.append(f"    {{ {values} }},")
    lines += [
        "};",
        "",
        "const size_t slowly_word_count = sizeof(slowly_words) / sizeof(slowly_words[0]);",
        "",
    ]
    source.write_text("\n".join(lines), encoding="utf-8")
    print(f"生成 {source} 与 {header}：{len(rows)} 个词")


if __name__ == "__main__":
    main()
