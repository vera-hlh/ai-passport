<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# Passport Quest (hardware-quest)

## Goal

A **hardware self-check plus focus timer** badge application: walk through every usable
peripheral on this ESP32-C3 board, keep the results as a report, and use the focus timer
both as a real feature and as a long-lived consumer of the deep-sleep and wake paths.

It serves two audiences: developers who want to confirm "the hardware is fine", and people
who want to focus for 25 minutes.

## What v1 covers

- **Eleven self-check levels**:
  - L1 display (five colors and 16 gray levels), L2 backlight (ten steps), L3 I2C scan,
    L4 fuel gauge, L5 three-key ADC ladder
  - L6 speaker sweep with five volume steps, L7 microphone RMS and peak, L8 loopback
    (sequential loopback plus a simultaneous 1 kHz duplex share)
  - L9 Wi-Fi scan (result stored in NVS and readable after a power cycle), L10 Wi-Fi setup,
    L12 deep sleep and wake
- **Report page**: six status rows plus a detail line, persisted in NVS, exported over serial,
  and a long press on Down simulates a power loss.
- **Focus timer**: configurable focus and break lengths (single click ±1, double click ±5),
  the body sleeps, the last minute counts down on screen, the last five seconds beep once per
  second, the alarm plays three groups of three beeps, and completed rounds persist in NVS.
- **Wi-Fi setup**: an open `PQ-Setup` hotspot with a captive portal (DNS hijack plus a 302 for
  the system probes); the phone picks an SSID, enters a password, the station connects, a real
  HTTP 204 is fetched, and a SPIFFS file is written and read back byte for byte.
- **CJK font pipeline**: `tools/gen_font.py` generates 16/20 px subsets from Noto Sans CJK SC
  with read-back pixel checks and a missing-glyph gate.

## Key decisions

- **No BLE**: skipped by request; of the two radios only Wi-Fi is exercised by the application.
- **NFC is out of scope**: the NTAG213 is not wired to the MCU, so no level exists for it.
- **Leaving the setup page stops the station link**: the application does not need a permanent
  connection and prefers the power saving; credentials stay in NVS and the page shows the last
  network.
- **Partitions**: a 4 MB app plus a 4 MB SPIFFS `storage` partition. Flashing the merged image
  resets NVS (the report), but `storage` sits after the app, so **files survive a full reflash**.
- **Results record themselves**: a finished test writes its verdict immediately instead of
  waiting for a second OK press, so leaving with a long press does not lose it.

## Acceptance criteria

- `tools/validate.sh --firmware` passes (build plus merged-image layout check).
- All eleven levels pass on hardware and the report shows them; the results survive a reboot.
- The focus timer completes a one-minute run: countdown, beeps, round counter, persisted settings.
- Wi-Fi setup: the phone joins the hotspot, the page opens, and the device shows the IP,
  HTTP 204 and a passing file check.

## Status

- [x] M1 `power` deep-sleep module, home screen and L12
- [x] M2 L1–L5
- [x] M2.5 CJK font pipeline and localized UI
- [x] M3 report page, NVS and serial export
- [x] M4 focus timer (configurable lengths, on-screen last minute, chimes)
- [x] M5 L6–L8 audio levels (loopback reached 79%)
- [x] M6 Wi-Fi scan, setup, captive portal, internet probe, file round trip, data partition
- [ ] M7 serial screenshot export (optional, deferred by request)

## Version scheme

This application follows the community default: `v<major>.<minor>`, with **`v1`** as the first
release.

- **Content refresh** (same rules, a new content set) bumps the major version: `v1` → `v2`.
- **Improvement or fix** (rules and content unchanged) bumps the minor version: `v1` → `v1.1`.
- Release notes must state whether a release is a content refresh or an improvement, not both.
- The community identifier and the Git tag stay aligned so the history is traceable.

No custom numbering is needed today; if one is introduced later, this section must document its
ordering rule as required by the [publishing rules](docs/development/release/publish-to-community.md).

## Next steps

1. For a tangible demo, build a **showcase mode** that walks through the capabilities and shows a
   "you could build …" hint for each one.
2. For automated UI regression, evaluate a **serial screenshot protocol** (middle ground: header,
   chunk sequence numbers, CRC).
3. If BLE levels are needed again, borrow the GATT structure from `demo/claude-buddy-port`.

## Notes

- Environment and conventions: workspace `WORKSPACE.md` → `ai-passport/docs/assets/workspace.zh_CN.md`.
- Board facts come from `components/bsp/include/bsp_pins.h`.
- A full flash resets NVS, so the report returns to pending; that is expected.
