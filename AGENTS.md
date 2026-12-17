---
alwaysApply: true
---

## Project Overview

Radar is a Pebble Round 2 (gabbro) watchface: analog hour and minute sectors fill the disc through the center, with optional digital time on top. From 12 to the minute hand is a darker HoursColor when minutes lead and a lighter HoursColor when minutes follow; the area between the hands is always the primary HoursColor. Hour and minute hands share that primary color. The seconds hand is a lighter shade of it. Seconds update on an AppTimer at 1s, 10s, 30s, or Balanced (1s while the backlight is on or for 10s after a flick, otherwise 10s). Optional idle sleep stops updates while charging or after ~5 minutes still.

## Supported Platforms

- gabbro (Pebble Round 2, 260x260 round color)

## Commands

```
pebble build
pebble install --emulator gabbro
pebble screenshot --scale 6 --no-open screenshot_gabbro.png
```

Headless environments need `--vnc` on every emulator command:

```
pebble install --emulator gabbro --vnc
pebble screenshot --vnc --emulator gabbro --scale 6 --no-open screenshot_gabbro.png
```

Clay settings: `pebble emu-app-config --emulator gabbro`

## Project Structure

```
src/c/main.c          Watchface drawing, AppTimer seconds, idle sleep, Clay persistence
src/pkjs/index.js     Clay bootstrap
src/pkjs/config.js    Color pickers, digital time toggle, seconds interval (including Balanced), sleep-when-idle toggle
screenshots/store-banner.png  720x320 store banner
screenshots/gabbro_*.png  260x260 appstore shots: Midnight, Dusk, Paper
screenshots/time_*.png    Scale-6 shots at different times of day
```
