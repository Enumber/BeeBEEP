**English** · [中文](MODIFICATIONS.zh-CN.md)

# Modifications

This is a **modified version of BeeBEEP**, not the original program.

As required by the GNU General Public License v3, section 5(a), this file records
who modified the program, when, and what was changed.

---

## Origin

| | |
|---|---|
| Original program | **BeeBEEP** — Copyright (C) 2010-2021 Marco Mastroddi |
| Original project | https://sourceforge.net/projects/beebeep/ |
| Based on | https://github.com/Stkai/BeeBEEP (historical reference; this repository is an independent ENum publication) |
| License | **GNU General Public License v3** (unchanged — full text in `COPYING`, original notice in `COPYRIGHT.txt`) |
| Modified by | **ENum** (GitHub: [Enumber](https://github.com/Enumber)) |
| Modified on | 2026-07-16 – 2026-07-21 |

**The license is unchanged and remains GPL-3.** All original copyright notices are preserved.

---

## What was changed

The goal of this fork is a **WeChat-style interface** for Chinese users, plus several window-behaviour fixes.

### Interface redesign
- Collapsed the separate menu bar / toolbar into a single **"+" button** at the top-right.
- Replaced the four bottom tabs with **one unified search box** that filters chats, contacts and groups together.
- The connection/status page became the placeholder shown before any chat is opened.
- Personal status moved to the bottom status bar; chat header gained a back button and an options (⋮) button.
- Two fixed window widths (narrow 480 px / wide 960 px) toggled by an expand button.
- Chat bubbles, unread badges and the message input row restyled.

### Window behaviour fixes
- **Restore position** when switching wide → narrow.
- **Stay on screen** clamping via `moveEvent`.
- **Window opacity** submenu (100%–60%).
- **Close behaviour** ask / minimize to tray / quit.

### Text / i18n fixes
- Chat title elides with tooltips; added Chinese strings with English `tr()` fallbacks.
- New strings selected by `Settings::instance().language()` (not via `.ts` files).

### Attribution inside the program
- About dialog carries a modified-version notice (ENum, date, fork version, source URL).
- Window title includes fork mark (`nickname - BeeBEEP · ENum`).
- Fork constants added; upstream protocol/version constants left unchanged for LAN compatibility.
- Single-instance lock name gained a `-cn-fork` suffix.

### Licence completeness
- Full GPL-3 text added as `COPYING` (upstream only shipped a short copyright notice).

### Bug fix
- `GuiChat::m_renderedLastTimestamp` corrected to `QDateTime`.

### Startup visibility (later revision)
- Removed redundant StartHiddenOnAutoStart menu option; `--hidden` alone controls autostart hide.

### Auto-update on exit
- Checks this fork's GitHub Releases only; swaps binary on quit; never elevates privileges.

### Telemetry
- Defaults off; toggle visible in release builds.

### Auto dark theme
- Interface menu adds **Auto dark theme (follow system)** (`UseDarkStyleAuto`): when enabled, dark/light follows the desktop palette (falls back to evening hours on older Qt). Manual “Use the dark theme” clears auto mode.

### Contact remark names
- Local-only remark/alias feature; never sent over the network.

### Notification fixes
- Reading embedded chat clears unread; removed repeated `QApplication::alert()`; tray message title/body swapped; preview on by default.

### Close behaviour & `--hidden`
- Three-way close-button setting; `--hidden` for autostart.

---

## Building

```bash
cd src && qmake -o Makefile src.pro && make -j$(nproc)
```

Requires Qt 5. Optional `plugins/` text-marker plugins have a pre-existing moc issue and are not part of the main build.
