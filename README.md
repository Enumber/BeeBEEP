**English** · [中文](README.zh-CN.md)

# BeeBEEP — WeChat-style fork

> ⚠️ **This is a modified version of BeeBEEP, not the original program.**
> Original: **BeeBEEP, Copyright (C) 2010-2021 Marco Mastroddi** ·
> forked from [Stkai/BeeBEEP](https://github.com/Stkai/BeeBEEP) ·
> modified by **ENum** (GitHub: [Enumber](https://github.com/Enumber)) ·
> licensed under **GPL-3** (unchanged) ·
> see [MODIFICATIONS.md](MODIFICATIONS.md) for exactly what was changed and when.

---

BeeBEEP is a **serverless LAN messenger**: chat and send files to everyone on the same
local network — office, home or a café — with no server, no account and no internet.
Messages are encrypted (AES / Rijndael). It also works over VPNs.

This fork rebuilds the interface in a **WeChat-like style** for Chinese users and fixes
several window behaviours:

- One unified search box over chats / contacts / groups — no more four bottom tabs
- Everything folded behind a single **"+"** button instead of a menu bar and toolbar
- Two window widths (narrow 480 px / wide 960 px), toggled by one button
- **Restores its exact position** when you shrink it back down
- **Cannot be dragged off-screen** any more
- **Opaque** vs **Transparent (click-through)** (in the "+" menu and tray) — not a %
  opacity slider; transparent mode lets desktop clicks pass through, remembered across restarts
- Closing the window **asks: minimize to tray, or quit?** — with "remember my choice"
- Long chat titles are elided with a tooltip instead of being silently cut off
- All added Chinese strings have English fallbacks — no mojibake on non-Chinese systems
- The **About dialog** states that this is a modified version, who modified it and when, and
  links to this repository — so anyone holding the compiled binary can find the source

## Install

Grab a release package, unpack it, and run the installer next to the `beebeep` binary:

```bash
bash install.sh
```

Run in a terminal it asks a few short questions — install location (user directory /
custom path / system-wide `/opt` via `sudo`), whether to start BeeBEEP at login and, if so,
whether it should **stay hidden in the tray** (`--hidden`) or show its window, whether to put
a desktop icon, and your **nickname on the LAN** (written to `beebeep.ini` next to the
binary — portable mode). Press Enter everywhere for the defaults.

The installer also works straight from a source checkout: it picks up the compiled
`test/beebeep` and the icon from `src/images/beebeep.png`, so there is no need to
`make install` first.

Qt 5 runtime libraries must be present; the installer checks and stops with the exact
command if any are missing:

```bash
sudo apt install libqt5widgets5 libqt5network5 libqt5multimedia5
```

<details>
<summary>Advanced options</summary>

```bash
bash install.sh --system            # system-wide (needs admin): /opt + /usr/share
bash install.sh --prefix ~/apps     # copy the program to ~/apps/beebeep, then make icons
bash install.sh --autostart         # enable autostart non-interactively (hidden in tray)
bash install.sh --no-desktop-icon   # menu entry only
bash install.sh --uninstall         # remove icons / menu entry / autostart
bash install.sh --help              # usage
```

Piped or flag-driven runs never ask anything. `--uninstall` (GUI confirmation when a display is available) only removes what the matching
mode installed, so to undo a system install use `bash install.sh --system --uninstall`; when
`--prefix` or `--system` is given alongside `--uninstall`, the copied program directory is
deleted too.
</details>

## Build

Requires Qt 5 and a C++ toolchain (tested on Qt 5.15.13, Ubuntu 24.04). On Debian/Ubuntu:

```bash
sudo apt install build-essential libgl1-mesa-dev libqt5x11extras5-dev \
     libxcb-screensaver0-dev qtmultimedia5-dev libqt5multimedia5-plugins \
     libavahi-compat-libdnssd-dev qtbase5-dev qtchooser qt5-qmake qtbase-dev-tools
```

Then either run the bundled script, which is the recommended way — it cleans stale
artifacts first and caps the job count at `nproc - 3` so the build doesn't exhaust
memory (`GuiMain.cpp` alone is large):

```bash
./compile.sh
```

or do it by hand:

```bash
qmake -o Makefile beebeep-desktop.pro
make -j$(nproc)
```

Either way the binary lands in `test/beebeep` — run it directly:

```bash
./test/beebeep
```

`./clean_all.sh` removes the build output. `beebeep.pri` also defines a `make install`
target honouring `PREFIX` / `BINDIR` / `DATADIR` / `PLUGINDIR`, which installs the
`.desktop` and AppStream metadata as well.

> `README-BUILD.txt` and `README-LINUX.txt` are **legacy upstream documents** kept for
> reference. `README-BUILD.txt` describes a Windows / MSVC / Qt 5.5 static build and is
> not the path this fork uses; follow the steps above instead.

## Updating

This fork checks **its own** GitHub releases — not upstream's. The upstream update check
(*Settings → At startup → Check for new version*) stays off by default here: it points at
the unmodified original build, which would overwrite this fork if you installed it.

- **Automatic (default on).** About 12 seconds after connecting, the program asks GitHub for
  the latest release of this fork. If a newer Linux package exists and the install directory
  is writable, it **downloads in the background and replaces the binary on quit** (no chat
  system message, no desktop notification). Your `beebeep.ini` next to the executable is not
  part of the archive and is left alone. Failures are skipped silently.
- **Turning it off.** *Settings → At startup → Check for updates at startup* (on by default).
  The installer also asks once (`bash install.sh --auto-update` / `--no-auto-update`).
- **Manual.** *Info → Check for updates...* checks immediately. Writable install dir →
  silent background download (no Yes/No). Already-staged → silent. Unwritable → opens the
  download page. Brief dialogs only for network error or already-latest.

If BeeBEEP lives under a root-owned path such as `/opt/...`, in-place replacement needs write
permission; use `sudo` with `install.sh` or unpack the `linux-x86_64` archive yourself.

## Known limitations

- The added Chinese strings are chosen at runtime from the language setting rather than
  through Qt's `.ts` translation files, so they cannot be translated with Qt Linguist,
  and Traditional-Chinese (`tw`) users are served the Simplified text.
- The optional text-marker plugins under `plugins/` fail to build (pre-existing upstream
  issue, moc "Undefined interface"). The main program is unaffected.

## Honestly…

I reworked the interface while using it day to day, so it won't match everyone's taste
and there are probably rough edges I haven't hit yet. Issues and PRs very welcome 🙂

## License

**GPL-3**, same as the original BeeBEEP — the full licence text is in
[`COPYING`](COPYING), the original copyright notice in [`COPYRIGHT.txt`](COPYRIGHT.txt).
Because BeeBEEP is GPL-3 (copyleft), this modified version must stay GPL-3 as well, and
all of the original author's copyright notices are preserved. What was changed, by whom
and when is recorded in [`MODIFICATIONS.md`](MODIFICATIONS.md), as GPL-3 §5(a) requires.

---

<details>
<summary>Original upstream description</summary>

Fork from https://sourceforge.net/projects/beebeep/ — BeeBEEP is a secure (encryption
based on Rijndael Algorithm, AES) peer to peer office messenger. You can talk and send
files with all your colleagues inside a local area network such of an office, home or
internet cafe without a server. BeeBEEP works also with VPNs. This serverless
application is indispensable in all those places where privacy and security an
essential requirement.

</details>
