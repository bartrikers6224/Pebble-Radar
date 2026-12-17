# Radar

A watchface for Pebble Round 2. Hour and minute sectors fill a radar disc. Digital time is drawn on top unless you turn it off.

<img src="screenshots/store-banner.png" width="720" alt="Radar">

<img src="screenshots/screenshot_gabbro.png" width="260" alt="Radar on Pebble Round 2">

Sectors start at 12 o'clock and fill clockwise, like analog hands.

- **Hours** — at 3 o'clock a quarter of the scope is filled; at 6 o'clock, half
- **Minutes** — at 15 minutes a quarter of the scope is filled
- **Seconds** — a hand only, in a lighter shade of the primary color
- **Hands** — the sector from 12 to the minute hand is darker when the minute hand leads and lighter when it follows. The area between the hour and minute hands is always the primary color. Hour and minute hands share the primary color
- **Fill** — solid shades of the primary color

Tap the gear next to Radar in the Pebble app to change colors, hide digital time, how often the seconds sweep updates, and whether the face sleeps when idle.

## Install

Download [radar.pbw](radar.pbw), send it to your phone, and open it with the Pebble app while the watch is connected.

- **iPhone:** Files, Mail, or AirDrop → tap the file → open in **Pebble**. If it saves as a `.zip`, rename it to `.pbw` first.
- **Android:** Downloads → tap the file → open with **Pebble**. If Pebble is not listed, install [Sideload Helper](https://help.rebble.io/sideloading/) first.

Then start Radar from **Apps → Watchfaces**.

## Settings

**Show digital time** — on by default. Off hides the digital clock and date so only the radar disc and hands remain.

<img src="screenshots/time_4-30_no_digital.png" width="260" alt="Radar with digital time hidden">

**Update every** — 1 second, 10 seconds, 30 seconds, or Balanced. Balanced uses a 1-second sweep when the backlight is on, and for a few seconds after you flick your wrist to look, then updates every 10 seconds to save battery. Dropping to 10-second updates keeps the seconds hand where it is until the next 10-second mark, so 32s stays at 32s until 40s.

**Sleep when idle** — blacks the screen while charging, or after about five minutes with no motion, so a frozen time is not mistaken for the current time. Unplugging wakes it. Shake or tap to wake after idle sleep.

## Looks

| Midnight | Dusk | Paper |
| --- | --- | --- |
| ![Midnight](screenshots/scheme_midnight.png) | ![Dusk](screenshots/scheme_dusk.png) | ![Paper](screenshots/scheme_paper.png) |

## Times

| 12:00 | 12:15 | 3:00 | 6:15 |
| --- | --- | --- | --- |
| ![12:00](screenshots/time_12-00.png) | ![12:15](screenshots/time_12-15.png) | ![3:00](screenshots/time_3-00-15.png) | ![6:15](screenshots/time_6-00-15.png) |

| 6:45 | 4:30 | 9:00 | 11:45 |
| --- | --- | --- | --- |
| ![6:45](screenshots/time_6-00-45.png) | ![4:30](screenshots/time_4-30.png) | ![9:00](screenshots/time_9-00.png) | ![11:45](screenshots/time_11-45.png) |
