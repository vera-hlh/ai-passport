<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# Slowly · 释义有声 · 第二册

## Goal

An **offline** word reviewer for the Slowly series. Study one word → set a timer and turn the
screen off → wake to an alarm → recall test → check the answer → next word or "study again".

This is the **second volume** (第二册): 200 new high-frequency words, and the Chinese meaning is
now spoken aloud when it is revealed. The interaction rules, screens and three-key grammar are
unchanged from the first volume.

For secondary-school students and casual English learners: low pressure, short rounds, one word
at a time, with no scores and no ranking.

## Tone

**Unhurried, calm, slow-paced.** One word at a time; no streaks, no levels, no rankings; reveal
when stuck, sleep when tired. Reuse this wording in release notes and community copy; avoid
"sprint", "challenge" and "streak" language.

## Word list provenance

- **v1 (第一册)**: 300 words, the first 300 unique 4–10 letter entries of the user-provided
  **999-word Gaokao high-frequency DOCX**, in the list's frequency order; the 300th is
  `entrance` (frequency 23).
- **v2 (第二册)**: the **next 200** unique entries of the same list (DOCX rows 332–557,
  frequency 23→13), with **zero overlap** with v1; the series now covers 500 words.
- Entries stay 4–10 lowercase ASCII letters, with US IPA, part of speech, Chinese meaning and
  one English example. IPA is derived from CMUdict with reviewed overrides; 56 v2 words are
  verbs and carry simple past / past participle.
- **Four entries have two pronunciations**: `content` (n./adj.), `survey` (n./v.),
  `decrease` (v./n.) and `conflict` (n./v.). Their screens show two IPA lines, each with the
  matching part of speech and Chinese meaning. Only the primary sense has an English recording:
  the free Edge TTS endpoint cannot be told which IPA to read, and inventing a second take
  would be unreliable.

The source list is a curated high-frequency set, not an official complete Gaokao vocabulary.
Later volumes in the same series keep adding high-frequency words; follow the community
releases. Verify the source list's license before redistribution.

## Confirmed v2 scope

- **No network, no LLM, no recorded audio uploads**: no Wi-Fi provisioning, HTTP, TLS, or ASR.
- Word list: **200 words**, 4–10 letters, lowercase, IPA + part of speech + Chinese + one
  English example; 56 verbs also show past and past participle on the study and reveal pages.
- **English audio**: pre-generated `en-US-GuyNeural`, +0%, 16 kHz IMA ADPCM (4:1), embedded in
  the application image (`main/audio/slowly_audio.pack`, about 1.27 MB for 200 words).
- **Chinese meaning audio**: pre-generated `zh-CN-YunyangNeural`, -10%, 16 kHz IMA ADPCM,
  stored in the `storage` partition (`main/audio/slowly_zh.pack`, about 2.03 MB). When the
  Chinese meaning is revealed, it plays once automatically; no new key is added. When the
  storage pack is absent, the app still shows the Chinese text and stays usable.
- **Two-sense words**: two IPA lines with per-POS Chinese on the study and feedback pages; the
  Chinese reveal page shows both lines; the Chinese voice reads both senses.
- The rest of the interaction (timer, sleep, alarm, read, spelling tiles, feedback, progress)
  is unchanged from v1.

## Interaction

| Page | Up (short) | Down (short) | OK (short) | Long OK |
| --- | --- | --- | --- | --- |
| Cover (cold boot only) | start | start | start | start |
| Study | pronounce the word | start the timed quiz sleep with the saved minutes | pause: screen off, key wake returns here (no quiz) | enter settings |
| Settings | select timer | select volume | enter the selected item | back to study |
| Timer | minutes + | minutes − | back to settings | back to settings |
| Volume | louder | quieter | play the word | back to settings |
| Alarm | any key stops the alarm and opens the read page | | | |
| Early wake | keep waiting | test now | cancel the timer | — |
| Read word | replay the reference audio | — | play the reference, then continue | — |
| Say the Chinese | — | — | reveal the Chinese (and play its voice), then continue | — |
| Letter tiles | move left in the row | move right in the row | place the letter | remove the last letter |
| Feedback | choose "next" | choose "study again" | confirm | — |
| Complete | choose "again" | choose "next edition" | confirm | — |

Long down switches rows; long up is unused. The Chinese voice is automatic; it does not change
any key action.

## Progress and editions

- Progress is stored per edition in NVS as a 300-bit "reviewed" bitmap (38 bytes); v2 uses key
  **`progress_v2_200`**. `v2.1` will share the same bitmap.
- Only **next** on the feedback page marks a word as reviewed; **study again** does not.
- Words are drawn randomly from the unreviewed pool without repetition; the header shows
  `seen / 200`.
- Finishing the edition opens a completion page showing `第二册 · v2.0` and offering **go
  again** (clear the bitmap and reshuffle) or **get the next edition from the community**.
- Major editions (v1 → v2) use a new word list and a new progress key; minor editions (v2 →
  v2.1) keep the same words and progress.
- The next word list ships as a **separate ROM**, not as an on-device download. Flashing the
  app partition alone preserves NVS, but the Chinese voice lives in `storage`; a full flash is
  the safe upgrade path.

## Version scheme

This application follows the community default `v<major>.<minor>`.

- **Content refresh** (new word list) bumps the major version: `v1` → `v2`, with a fresh
  progress bitmap.
- **Improvement or fix** (rules and content unchanged) bumps the minor version: `v2` → `v2.1`;
  flashing only the app partition preserves progress.
- Word count is set per edition by the storage/audio budget, not by a fixed global rule:
  v1 = 300 words, v2 = 200 words with Chinese voice. The title never contains the word count;
  it belongs in the description and usage guide.
- Release notes must state whether a release is a content refresh or an improvement, not both.

## Release build

```powershell
pwsh -File tools/build_release.ps1 -Edition v2 -Revision 0
```

The script checks the word list/C table/audio packs, then writes:

```text
dist/slowly-v2.0-app.bin       app only, flash at 0x10000; keeps NVS/progress; needs storage already flashed
dist/slowly-v2.0-full.bin      full image, flash at 0x0; includes bootloader, partition table, app and Chinese voice
dist/slowly-v2.0-storage.bin   storage image at 0x400000; only for the app-only path
dist/slowly-v2.0.json          version, word count, audio, sizes, SHA-256, offsets
```

The Chinese pack is registered as a flash image in `main/CMakeLists.txt`, so
`idf.py merge-bin` and `./tools/validate.sh --firmware` both include and verify it. **Publish
only the full image**; the community expects a single merged image. App-only is for later
minor fixes and must be accompanied by a storage image when the voice changes.

Built v2.0 (2026-12-05):

| Artifact | Size | SHA-256 |
| --- | ---: | --- |
| `slowly-v2.0-app.bin` | 2,507,984 B | `9174B32B…26B5AE` |
| `slowly-v2.0-full.bin` | 6,220,691 B | `713D0C47…4A25153` |
| `slowly-v2.0-storage.bin` | 2,026,387 B | `3F0C46CC…C84BF474` |

## Key decisions and rationale

- **200 new words at 16 kHz Chinese voice**: 16 kHz keeps Mandarin sibilants intelligible;
  the measured v2 Chinese pack is 2.03 MB, leaving roughly half of the 4 MB storage partition
  free for a future, larger edition. 300 words at 16 kHz would also fit today, but the series
  decision was the next 200 high-frequency words first.
- **Chinese voice in `storage`, not the app image**: 200 Chinese clips at 16 kHz would not fit
  beside the English pack and fonts in the app partition; a raw `SLWA` pack is memory-mapped
  from `storage` without a filesystem.
- **Auto-play on reveal, no new key**: the Chinese meaning is the moment the voice is useful;
  adding a key would change the shared three-key grammar.
- **Two IPA lines only for heteronyms**: four words need it; the extra data is three optional
  fields (`ipa2/pos2/zh2`) and two compact rows, so the other 196 words keep the v1 layout.
- **One English recording per word**: the free Edge TTS endpoint cannot select a pronunciation;
  the second sense is text-only rather than a fabricated second take.
- **Progress key is edition-scoped**: a content refresh must not inherit another list's bitmap.

## Acceptance criteria

- A 10-minute timer wakes within ±5 seconds; a key press during sleep wakes early and shows the
  remaining time.
- The IPA, Chinese and example sentence have no missing glyphs (confirmed on hardware); audio
  starts within 0.5 seconds.
- Verb entries show two labelled form lines without overlapping the example; the base form is
  the only spelling target.
- The four heteronyms show two IPA lines with their own part of speech and Chinese meaning, and
  both lines fit on one screen without wrapping or overlap.
- Chinese meaning voice plays once automatically on reveal; it stops when English playback
  starts, and English stops when Chinese starts (no overlapping audio).
- Letter tiles: at most 16 tiles in two rows, shuffled, removable, whole-word verdict correct.
- The feedback page shows the word, IPA (two lines when needed), Chinese, example and audio
  button; both "next" and "study again" return to the right page with no memory leak.
- Measured deep-sleep current ≤ 30 µA; one round uses ≤ 1% of the battery.
- Host tests cover tile generation and judging, the session state machine, remaining-time
  calculation, and word-list/audio-pack consistency.

## Status

- [x] 200-word v2 list (`tools/wordbank/words.tsv`), zero overlap with v1; 56 verbs with forms
- [x] Two-sense data for content / survey / decrease / conflict
- [x] Word bank/audio consistency check (`tools/check_wordbank.py`) and host test
- [x] Chinese font subset regenerated for the new meanings and titles (1051 code points)
- [x] English pack (Guy, 1,270,713 bytes) and Chinese pack (Yunyang, 2,026,387 bytes)
- [x] `storage` registered in `flash_args`; full image now includes the Chinese voice
- [x] Cover title "慢慢来 · 释义有声" + subtitle "第二册"; completion page shows "第二册 · v2.0"
- [x] Two-sense rows on study and feedback pages; per-POS Chinese on reveal
- [x] `build_release.ps1` produces app/full/storage/manifest and checks consistency
- [x] Firmware build: app 2,507,984 B (39% of the partition free); full 6,220,691 B; `./tools/validate.sh --firmware` PASS (build, merge-bin, layout, archive)
- [ ] On-hardware check: fonts, two-sense rows, Chinese voice, audio mutual exclusion, sleep
- [ ] Community release of the full image

## Next steps

1. Build the full image and run the complete gate.
2. Flash and verify the two-sense pages, Chinese voice, audio hand-off and titles on hardware.
3. Publish the full image and the "full vs app-only" flashing note.

## Deferred to later editions

- Additional words for v3 and beyond; the measured storage headroom allows a larger edition.
- A second English recording for the secondary pronunciation, if a TTS source with IPA/phoneme
  control becomes available.

## Open questions

- Community address / QR code for the next edition on the completion page.
- Whether target users accept flashing; the community page needs a web flasher and illustrated
  steps.

## Notes

- Environment and conventions: workspace `WORKSPACE.md` → `ai-passport/docs/assets/workspace.zh_CN.md`.
- The application does not need Wi-Fi; `wifi_setup`, `esp_http_client` and similar are not enabled.
- Edge TTS output is used for prototype assets; confirm a redistribution-compatible voice source
  before a strictly commercial release.
