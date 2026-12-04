# Slowly — usage

[简体中文](usage.zh_CN.md)

Slowly is an offline vocabulary app for the FoloToy AI Passport. It shows one word at a time
and lets you listen, read, say the meaning and spell it. This second volume has 200 new
high-frequency words selected from a 999-word Gaokao list; the Chinese meaning is also spoken
when it is revealed. There are no streaks, scores or rankings. This is a curated set, not the
official complete Gaokao vocabulary. Later editions in the same series will keep adding
high-frequency words.

## Before you start

- No network setup is needed.
- The three buttons are written as `↑`, `↓` and `OK` on screen. “Long” means holding the
  button for about half a second.
- The cover appears only after a cold boot. After a pause or a timed rest, the device returns
  directly to where you were.

## First run

1. Press any key on the cover. The study page opens.
2. You see the word, its phonetic transcription, part of speech, Chinese meaning and an
   example. The progress at the top shows how many of the 200 words you have reviewed. Four
   words (`content`, `survey`, `decrease`, `conflict`) have two pronunciations and show two
   IPA/meaning lines.
3. `↑` plays the word. `OK` pauses and turns the screen off; press any key to come back.
   A long `OK` opens settings.

## A self-test

1. From the study page, press `↓` to start a timed rest. The screen turns off.
2. When the timer rings, press any key. The device does not test you while you are asleep.
3. Read the word aloud, then press `OK`. The reference recording plays.
4. Say the Chinese meaning, then press `OK` to reveal it. The Chinese meaning is also played
   aloud once, automatically.
5. Spell the word with the letter tiles:
   - `↑` / `↓` choose a letter;
   - `OK` places it;
   - a long `↓` moves to the next row;
   - a long `OK` removes the last letter.
6. The whole word is judged together. On the feedback page, `↑` chooses “Next” and `↓`
   chooses “Study again”; `OK` confirms.

Only “Next” marks the word as reviewed. “Study again” keeps it in the unreviewed pool.

## Settings and rest

- From the study page, a long `OK` opens settings.
- In settings, `↑` / `↓` choose the timer or volume; `OK` enters; a long `OK` goes back.
- Timer: `↑` / `↓` change the minutes; `OK` goes back. The new value is already saved.
- Volume: `↑` / `↓` change the level; `OK` plays the word; a long `OK` goes back.
- From the study page, `OK` is a plain pause: screen off, key wake returns to the same word.
- A long `↓` in spelling switches rows; there is no spelling hint.

## Progress and completion

- The study page shows `seen / 200` at the top. The progress is stored on the device and
  survives a power cycle.
- After all 200 words are reviewed, the completion page shows `第二册 · v2.0` and offers
  “Again” (clear the progress and reshuffle) or “Next edition”.
- This edition is v2; this build is v2.0. A minor update flashed only to the app partition
  preserves progress; a full merged flash may reset it. The Chinese voice lives in the
  `storage` partition, so a full flash is the safe upgrade path.

## Troubleshooting

- No sound: check the volume in settings and make sure the device is not paused.
- The screen is black: press any key; a pause or a timed rest turns the screen off.
- A word looks too wide: the app uses two tile rows, and `↑` / `↓` still move one step at a
  time; a long `↓` changes rows.



