#!/usr/bin/env python3
"""Import the user-provided 999-word DOCX into the app TSV format.

This tool only prepares the *foundation* columns: word, US IPA, POS, Chinese.
Examples and verb forms are filled later in reviewed batches.

Usage:
    python tools/wordbank/import_999.py \
        --docx "/path/高考高频999词汇（纯词汇）.docx" \
        --out build/rebuild_v1/words_base.tsv \
        --limit 300 --min-len 4 --max-len 10
"""

from __future__ import annotations

import argparse
import csv
import re
import sys
from collections import Counter, OrderedDict
from pathlib import Path

import cmudict
import eng_to_ipa
from docx import Document

PRIMARY = "ˈ"

# CMUdict often picks a noun pronunciation for heteronyms, and its schwa
# reductions differ from the app's previous US-IPA style. These overrides are
# reviewed by hand for words where the first candidate is wrong or misleading.
IPA_OVERRIDES = {
    "present": "prɪˈzent",
    "tear": "tɪr",
    "reduce": "rɪˈduːs",
    "prefer": "prɪˈfɜːr",
    "digital": "ˈdɪdʒɪtəl",
    "damage": "ˈdæmɪdʒ",
    "benefit": "ˈbenɪfɪt",
    "personal": "ˈpɜːrsənəl",
    "attitude": "ˈætɪtuːd",
    "unusual": "ʌnˈjuːʒuəl",
    "upset": "ʌpˈset",
    "replace": "rɪˈpleɪs",
    "refer": "rɪˈfɜːr",
    "response": "rɪˈspɑːns",
    "receipt": "rɪˈsiːt",
    "respect": "rɪˈspekt",
    "event": "ɪˈvent",
    "emotion": "ɪˈmoʊʃən",
    "employ": "ɪˈmplɔɪ",
    "concrete": "ˈkɑːnkriːt",
    "image": "ˈɪmɪdʒ",
    "artist": "ˈɑːrtɪst",
    "schedule": "ˈskedʒuːl",
    "profit": "ˈprɑːfɪt",
    "beyond": "bɪˈjɑːnd",
    "construct": "kənˈstrʌkt",
    "graduate": "ˈɡrædʒuət",
    "effect": "ɪˈfekt",
    "project": "ˈprɑːdʒekt",
    "process": "ˈprɑːses",
    "adult": "əˈdʌlt",
    "within": "wɪˈðɪn",
    "focus": "ˈfoʊkəs",
    "calm": "kɑːm",
    "strength": "streŋθ",
    "character": "ˈkærəktər",
    "extreme": "ɪkˈstriːm",
    "confident": "ˈkɑːnfɪdənt",
    "evidence": "ˈevɪdəns",
    "career": "kəˈrɪr",
    "community": "kəˈmjuːnəti",
    "correction": "kəˈrekʃən",
    "species": "ˈspiːʃiːz",
    "extremely": "ɪkˈstriːmli",
    "confuse": "kənˈfjuːz",
    "nearby": "ˈnɪrbaɪ",
    "original": "əˈrɪdʒənəl",
    "arrange": "əˈreɪndʒ",
    "surround": "səˈraʊnd",
}

CONSONANTS = {
    "B": "b", "CH": "tʃ", "D": "d", "DH": "ð", "F": "f", "G": "ɡ", "HH": "h",
    "JH": "dʒ", "K": "k", "L": "l", "M": "m", "N": "n", "NG": "ŋ", "P": "p",
    "R": "r", "S": "s", "SH": "ʃ", "T": "t", "TH": "θ", "V": "v", "W": "w",
    "Y": "j", "Z": "z", "ZH": "ʒ",
}

VOWELS = {
    "AA": "ɑː", "AE": "æ", "AO": "ɔː", "AW": "aʊ", "AY": "aɪ",
    "EH": "e", "EY": "eɪ", "IH": "ɪ", "IY": "iː", "OW": "oʊ",
    "OY": "ɔɪ", "UH": "ʊ", "UW": "uː",
}


POS_ORDER = ["n", "v", "adj", "adv", "prep", "conj", "pron", "num", "int", "art", "aux", "modal"]
POS_RE = re.compile(r"(?<![a-z])(n|v|vt|vi|adj|adv|prep|conj|pron|num|int|art|aux|modal)\.")


def format_pos(tokens: set[str]) -> str:
    tokens = {"v" if token in ("vt", "vi") else token for token in tokens}
    return "&".join(token + "." for token in POS_ORDER if token in tokens)


def parse_pos_zh(text: str) -> tuple[str, str]:
    text = text.strip()
    tokens = {m.group(1) for m in POS_RE.finditer(text)}
    zh = POS_RE.sub(" ", text)
    zh = zh.replace("&", " ").replace("/", " ")
    parts = [part.strip() for part in re.split(r"[；;，,\s]+", zh)]
    zh = "；".join(part for part in parts if part)
    return format_pos(tokens), zh


VALID_ONSETS = {
    ("P",), ("B",), ("T",), ("D",), ("K",), ("G",), ("F",), ("V",), ("TH",),
    ("DH",), ("S",), ("Z",), ("SH",), ("ZH",), ("CH",), ("JH",), ("M",), ("N",),
    ("L",), ("R",), ("W",), ("Y",), ("HH",),
    ("P", "R"), ("B", "R"), ("T", "R"), ("D", "R"), ("K", "R"), ("G", "R"),
    ("F", "R"), ("TH", "R"), ("SH", "R"),
    ("P", "L"), ("B", "L"), ("K", "L"), ("G", "L"), ("F", "L"), ("S", "L"),
    ("S", "P"), ("S", "T"), ("S", "K"), ("S", "M"), ("S", "N"), ("S", "W"),
    ("S", "F"), ("T", "W"), ("K", "W"), ("G", "W"),
    ("S", "P", "R"), ("S", "P", "L"), ("S", "T", "R"), ("S", "K", "R"),
    ("S", "K", "W"),
}


def _onset_len(phones: list[str]) -> int:
    for n in range(len(phones), 0, -1):
        if tuple(phones[-n:]) in VALID_ONSETS:
            return n
    return 0


def phonemes_to_ipa(phones: list[str]) -> str:
    if not phones:
        return ""
    vowels = [i for i, p in enumerate(phones) if p[-1:].isdigit()]
    if not vowels:
        return ""

    starts = [0]
    for prev, cur in zip(vowels, vowels[1:]):
        between = phones[prev + 1:cur]
        starts.append(cur - _onset_len(between))

    out: list[str] = []
    for i, vowel in enumerate(vowels):
        begin = starts[i]
        end = starts[i + 1] if i + 1 < len(starts) else len(phones)
        stress = phones[vowel][-1]
        if stress == "1" and len(vowels) > 1:
            out.append(PRIMARY)
        for phone in phones[begin:end]:
            base = phone[:-1] if phone[-1:].isdigit() else phone
            if base in CONSONANTS:
                out.append(CONSONANTS[base])
                continue
            if base == "AH":
                out.append("ə" if phone[-1:] == "0" else "ʌ")
            elif base == "ER":
                out.append("ər" if phone[-1:] == "0" else "ɜːr")
            elif base == "IY":
                out.append("iː" if phone[-1:] == "1" else "i")
            elif base == "UW":
                out.append("uː" if phone[-1:] == "1" else "u")
            else:
                out.append(VOWELS.get(base, base.lower()))
    return "".join(out)


def normalize_ipa(text: str) -> str:
    text = text.strip().strip("[]/")
    text = text.replace("ʧ", "tʃ").replace("ʤ", "dʒ")
    text = text.replace("ɛ", "e").replace("ɝ", "ɜːr").replace("ɚ", "ər")
    text = text.replace("ɹ", "r").replace("ɫ", "l").replace("ɾ", "t")
    text = text.replace("ʔ", "")
    return text


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    ap = argparse.ArgumentParser()
    ap.add_argument("--docx", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--limit", type=int, default=300)
    ap.add_argument("--skip", type=int, default=0,
                    help="跳过前 N 个词（v2 用 300 取下一批 200 词）")
    ap.add_argument("--min-len", type=int, default=4)
    ap.add_argument("--max-len", type=int, default=10)
    args = ap.parse_args()

    doc = Document(args.docx)
    if not doc.tables:
        raise SystemExit("DOCX 中没有表格")
    rows = [[cell.text.strip() for cell in row.cells] for row in doc.tables[0].rows[1:]]

    # Deduplicate by spelling; merge POS/Chinese from repeated rows.
    merged: OrderedDict[str, dict] = OrderedDict()
    for row in rows:
        if len(row) < 5:
            continue
        word = row[1].strip().lower()
        if not (args.min_len <= len(word) <= args.max_len):
            continue
        if not (word.isascii() and word.isalpha() and word.islower()):
            continue
        pos, zh = parse_pos_zh(row[3])
        if word not in merged:
            merged[word] = {"pos": pos, "zh": zh, "doc_ipa": row[2], "freq": row[4]}
        else:
            entry = merged[word]
            existing = {p.strip(".") for p in entry["pos"].split("&") if p}
            incoming = {p.strip(".") for p in pos.split("&") if p}
            entry["pos"] = format_pos(existing | incoming)
            for sense in zh.split("；"):
                sense = sense.strip()
                if sense and sense not in entry["zh"]:
                    entry["zh"] = (entry["zh"] + "；" + sense).strip("；")

    words = list(merged.items())[args.skip:args.skip + args.limit]
    if len(words) < args.limit:
        raise SystemExit(
            f"跳过 {args.skip} 后只找到 {len(words)} 个词，少于 {args.limit}")

    cmu = cmudict.dict()
    multi: list[tuple[str, list[str]]] = []
    missing: list[str] = []
    out_rows = []

    for word, entry in words:
        candidates = cmu.get(word)
        ipas: list[str] = []
        if candidates:
            for phones in candidates:
                ipa = normalize_ipa(phonemes_to_ipa(phones))
                if ipa not in ipas:
                    ipas.append(ipa)
        else:
            missing.append(word)
            ipas = [normalize_ipa(eng_to_ipa.convert(word))]
        if len(ipas) > 1:
            multi.append((word, ipas))

        out_rows.append({
            "word": word,
            "ipa": IPA_OVERRIDES.get(word, ipas[0]),
            "pos": entry["pos"],
            "zh": entry["zh"],
            "past": "",
            "pp": "",
            "example": "",
        })

    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", encoding="utf-8", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["word", "ipa", "pos", "zh", "past", "pp", "example"],
                                delimiter="\t", lineterminator="\n")
        writer.writeheader()
        writer.writerows(out_rows)

    lengths = Counter(len(row["word"]) for row in out_rows)
    verbs = sum(1 for row in out_rows if "v." in row["pos"])
    print(f"写入 {len(out_rows)} 个词 -> {out}")
    print("词长:", dict(sorted(lengths.items())))
    print("动词:", verbs)
    print("CMUdict 缺失:", len(missing), missing)
    print(f"多发音词: {len(multi)}")
    for word, ipas in multi:
        pos, zh = merged[word]["pos"], merged[word]["zh"]
        print(f"  {word}\t{pos}\t{zh}\t" + " | ".join(ipas))


if __name__ == "__main__":
    main()
