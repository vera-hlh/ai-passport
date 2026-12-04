#!/usr/bin/env python3
"""给词库补动词的过去式/过去分词（V2/V3），非动词留空。

只做一次内容整理：TSV 仍是唯一事实来源，生成后可以删除本脚本。
用法：
    python tools/wordbank/add_verb_forms.py tools/wordbank/words.tsv
"""

from __future__ import annotations

import csv
import sys
from pathlib import Path

FORMS: dict[str, tuple[str, str]] = {
    "fail": ("failed", "failed"),
    "grow": ("grew", "grown"),
    "hope": ("hoped", "hoped"),
    "join": ("joined", "joined"),
    "plan": ("planned", "planned"),
    "argue": ("argued", "argued"),
    "offer": ("offered", "offered"),
    "worry": ("worried", "worried"),
    "reach": ("reached", "reached"),
    "share": ("shared", "shared"),
    "trust": ("trusted", "trusted"),
    "value": ("valued", "valued"),
    "visit": ("visited", "visited"),
    "smile": ("smiled", "smiled"),
    "solve": ("solved", "solved"),
    "afford": ("afforded", "afforded"),
    "appear": ("appeared", "appeared"),
    "behave": ("behaved", "behaved"),
    "borrow": ("borrowed", "borrowed"),
    "choose": ("chose", "chosen"),
    "decide": ("decided", "decided"),
    "escape": ("escaped", "escaped"),
    "expect": ("expected", "expected"),
    "develop": ("developed", "developed"),
    "explain": ("explained", "explained"),
    "imagine": ("imagined", "imagined"),
    "improve": ("improved", "improved"),
    "prepare": ("prepared", "prepared"),
    "promise": ("promised", "promised"),
    "come": ("came", "come"),
    "feel": ("felt", "felt"),
    "think": ("thought", "thought"),
    "agree": ("agreed", "agreed"),
    "allow": ("allowed", "allowed"),
    "begin": ("began", "begun"),
    "break": ("broke", "broken"),
    "bring": ("brought", "brought"),
    "build": ("built", "built"),
    "clear": ("cleared", "cleared"),
    "close": ("closed", "closed"),
    "enter": ("entered", "entered"),
    "learn": ("learned", "learned"),
    "accept": ("accepted", "accepted"),
    "answer": ("answered", "answered"),
    "arrive": ("arrived", "arrived"),
    "become": ("became", "become"),
    "change": ("changed", "changed"),
    "create": ("created", "created"),
    "achieve": ("achieved", "achieved"),
    "believe": ("believed", "believed"),
    "include": ("included", "included"),
    "care": ("cared", "cared"),
    "deal": ("dealt", "dealt"),
    "find": ("found", "found"),
    "give": ("gave", "given"),
    "help": ("helped", "helped"),
    "know": ("knew", "known"),
    "apply": ("applied", "applied"),
    "avoid": ("avoided", "avoided"),
    "carry": ("carried", "carried"),
    "cause": ("caused", "caused"),
    "check": ("checked", "checked"),
    "cover": ("covered", "covered"),
    "dream": ("dreamed", "dreamed"),
    "attack": ("attacked", "attacked"),
    "attend": ("attended", "attended"),
    "balance": ("balanced", "balanced"),
    "collect": ("collected", "collected"),
    "discuss": ("discussed", "discussed"),
    "book": ("booked", "booked"),
    "cost": ("cost", "cost"),
    "board": ("boarded", "boarded"),
    "access": ("accessed", "accessed"),
    "advise": ("advised", "advised"),
    "affect": ("affected", "affected"),
    "assume": ("assumed", "assumed"),
    "abandon": ("abandoned", "abandoned"),
    "account": ("accounted", "accounted"),
    "address": ("addressed", "addressed"),
    "advance": ("advanced", "advanced"),
    "attempt": ("attempted", "attempted"),
    "attract": ("attracted", "attracted"),
    "face": ("faced", "faced"),
    "fall": ("fell", "fallen"),
    "fire": ("fired", "fired"),
    "free": ("freed", "freed"),
    "hand": ("handed", "handed"),
    "head": ("headed", "headed"),
    "keep": ("kept", "kept"),
    "last": ("lasted", "lasted"),
    "like": ("liked", "liked"),
    "love": ("loved", "loved"),
    "make": ("made", "made"),
    "mean": ("meant", "meant"),
    "meet": ("met", "met"),
    "brush": ("brushed", "brushed"),
    "catch": ("caught", "caught"),
    "clean": ("cleaned", "cleaned"),
    "coach": ("coached", "coached"),
    "count": ("counted", "counted"),
    "dance": ("danced", "danced"),
    "delay": ("delayed", "delayed"),
    "doubt": ("doubted", "doubted"),
    "draft": ("drafted", "drafted"),
    "dress": ("dressed", "dressed"),
    "drink": ("drank", "drunk"),
    "drive": ("drove", "driven"),
    "battle": ("battled", "battled"),
    "belong": ("belonged", "belonged"),
    "budget": ("budgeted", "budgeted"),
    "debate": ("debated", "debated"),
    "defeat": ("defeated", "defeated"),
    "defend": ("defended", "defended"),
    "combine": ("combined", "combined"),
    "command": ("commanded", "commanded"),
    "comment": ("commented", "commented"),
    "compare": ("compared", "compared"),
    "connect": ("connected", "connected"),
    "control": ("controlled", "controlled"),
    "correct": ("corrected", "corrected"),
    "deliver": ("delivered", "delivered"),
    "display": ("displayed", "displayed"),
    "examine": ("examined", "examined"),
    "explore": ("explored", "explored"),
    "express": ("expressed", "expressed"),
}


def is_verb(pos: str) -> bool:
    return any(token.strip().rstrip(".") == "v" for token in pos.split("/"))


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    path = Path(sys.argv[1] if len(sys.argv) > 1 else "tools/wordbank/words.tsv")
    with path.open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))

    missing: list[str] = []
    for row in rows:
        if is_verb(row["pos"]):
            forms = FORMS.get(row["word"])
            if not forms:
                missing.append(row["word"])
            else:
                row["past"], row["pp"] = forms
        else:
            row["past"] = ""
            row["pp"] = ""

    if missing:
        raise SystemExit("缺动词形式: " + " ".join(missing))

    extra = set(FORMS) - {r["word"] for r in rows}
    if extra:
        raise SystemExit("词表里没有这些动词: " + " ".join(sorted(extra)))

    fields = ["word", "ipa", "pos", "zh", "past", "pp", "example"]
    with path.open("w", encoding="utf-8", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=fields, delimiter="\t", lineterminator="\n")
        writer.writeheader()
        for row in rows:
            writer.writerow({key: row[key] for key in fields})

    print(f"写入 {len(rows)} 行，其中 {sum(1 for r in rows if r['past'])} 个动词")


if __name__ == "__main__":
    main()
