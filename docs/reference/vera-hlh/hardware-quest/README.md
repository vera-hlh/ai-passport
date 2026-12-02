<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# What Can It Do (Passport Quest)

A pocket hardware check-up card: eleven guided checks confirm that the screen,
buttons, sound, wireless and battery all work, every result is kept in a report,
and the same firmware doubles as a focus timer for 25-minute sessions.

## Publish information

- **Title**: What Can It Do (the listing is bilingual; the Chinese half is
  recorded in the paired `README.zh_CN.md`)
- **Description**: eleven quick checks with saved results, plus a focus timer;
  the Wi-Fi check walks through a phone-based setup so the badge can join a
  network.
- **Cover**: `cover-3x4-1152x1536.png` (PNG, 1152×1536). Extra images:
  `focus.png`, `wifi.png` (PNG, 480×640).

## What it does

- **Eleven self-checks**: screen (five colours and 16 grey levels), backlight
  steps, I2C bus scan, fuel gauge, three-key ADC ladder, speaker sweep with
  volume steps, microphone RMS/peak, loopback (sequential playback plus a
  simultaneous 1 kHz share), Wi-Fi scan with an NVS breadcrumb, Wi-Fi setup, and
  a deep-sleep/wake level with a measured sleep duration.
- **Report**: each finished check records itself, is persisted in NVS, shows a
  pass/fail row plus a detail line, and can be exported over serial.
- **Focus timer**: configurable focus and break lengths, body sleeps, the last
  minute counts down on screen, a chime marks the end, and completed rounds are
  counted.
- **Wi-Fi setup**: an open `PQ-Setup` hotspot with a captive portal; the phone
  page picks a network, the station connects, a real HTTP request is made and a
  small file is written to a data partition and read back.

## Interaction

- **UP / DOWN**: move the selection and adjust values.
- **OK**: enter, start, or confirm.
- **Long OK**: go back one page.

## Engineering notes (reference value)

- Sleep duration is measured from the RTC clock minus boot time, with drift
  estimation clamped so a single odd sample cannot skew later requests.
- Pages are painted with an opaque background: a transparent page container
  lets the previous page's pixels show through as overlapping text.
- The Wi-Fi stack is initialised once per process; re-initialising netifs on
  every visit made the second visit fail and show a stale error.
- A serial screenshot path (Kconfig-gated, off in release) streams CRC-checked
  base64 strips through a weak BSP flush hook, which avoids a full-frame buffer.

## Source

- **Firmware**: <https://github.com/vera-hlh/ai-passport/tree/feature/hardware-quest>,
  entry file `main/main.c` (checks `main/quest.c`, report `main/report.c`, timer
  `main/focus.c`, setup `main/wifi_setup.c`, screenshot `main/screenshot.c`)
