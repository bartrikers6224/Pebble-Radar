# Radar

A watchface for Pebble Round 2. Digital time in the center, hour and second sectors on a radar scope.

<img src="screenshots/screenshot_gabbro.png" width="260" alt="Radar on Pebble Round 2">

Sectors start at 12 o'clock and fill clockwise, like analog hands.

- **Hours** — at 3 o'clock a quarter of the scope is filled; at 6 o'clock, half
- **Seconds** — at 15 seconds a quarter of the scope is filled
- **Overlap** — where hour and second sectors share the same slice, the fill is darker
- **Minutes** — range rings and the minute hand

Tap the gear next to Radar in the Pebble app to change colors, how often the seconds sweep updates, and whether the face sleeps when idle.

## Install

Download [radar.pbw](radar.pbw), send it to your phone, and open it with the Pebble app while the watch is connected.

- **iPhone:** Files, Mail, or AirDrop → tap the file → open in **Pebble**. If it saves as a `.zip`, rename it to `.pbw` first.
- **Android:** Downloads → tap the file → open with **Pebble**. If Pebble is not listed, install [Sideload Helper](https://help.rebble.io/sideloading/) first.

Then start Radar from **Apps → Watchfaces**.

## Settings

**Update every** — 1 second, 10 seconds, 30 seconds, or Balanced. Balanced uses a 1-second sweep when the backlight is on, and for a few seconds after you flick your wrist to look, then updates every 10 seconds to save battery.

**Sleep when idle** — blacks the screen while charging, or after about five minutes with no motion, so a frozen time is not mistaken for the current time. Unplugging wakes it. Shake or tap to wake after idle sleep.

## Looks

| Midnight | Dusk | Paper |
| --- | --- | --- |
| ![Midnight](screenshots/scheme_midnight.png) | ![Dusk](screenshots/scheme_dusk.png) | ![Paper](screenshots/scheme_paper.png) |
