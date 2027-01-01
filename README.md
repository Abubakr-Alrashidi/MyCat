<div align="center">
  <img src="docs/hero.png" alt="MyCat, a desktop pet that types with you" width="100%">

  <br><br>

  <a href="https://github.com/Abubakr-Alrashidi/MyCat/releases/latest/download/MyCat-win64.zip">
    <img src="https://img.shields.io/badge/Download-Windows%20x64-2B2440?style=for-the-badge&logo=windows11&logoColor=FFE6BD" alt="Download MyCat for Windows">
  </a>

  <br>

  <b><a href="https://github.com/Abubakr-Alrashidi/MyCat/releases/latest/download/MyCat-win64.zip">Direct download: MyCat-win64.zip, 8.3 MB, no installer</a></b>

  <br><br>

  <img src="https://img.shields.io/badge/Windows-10%20%7C%2011-2B2440?style=flat-square" alt="Windows 10 and 11">
  <img src="https://img.shields.io/badge/version-2.1.1-2B2440?style=flat-square" alt="Version 2.1.1">
  <img src="https://img.shields.io/badge/size-8.5%20MB-2B2440?style=flat-square" alt="8.5 MB">
  <img src="https://img.shields.io/badge/built%20with-C%2B%2B20-2B2440?style=flat-square" alt="C++20">
  <img src="https://img.shields.io/badge/license-MIT-2B2440?style=flat-square" alt="MIT license">

  <br><br>

  <a href="README.ar.md">اقرأ بالعربية</a> · <a href="NOTICE.md">Asset credits</a> · <a href="SHA256SUMS">SHA-256</a>
</div>

<br>

**MyCat is a small, native Windows desktop pet.** A cat, a dog, a fox or one of thirteen other companions sits on a full 104-key keyboard, types along with you, and turns to follow your pointer with its eyes. It ships as a single 64-bit executable, keeps its settings in one file, and never talks to a server.

<p align="center"><img src="docs/motion.gif" alt="MyCat in motion" width="62%"></p>

## What it does

- **Two paws, one real keyboard.** Every strike is animated: the paw travels, lands on the key, and the keyboard lights up under it. The map covers the main block, navigation and the number pad.
- **Sixteen companions.** Ten animals with 25 coat colours each, plus six special skins with their own artwork, proportions and idle poses.
- **Eyes that follow you.** The head and torso track independently, so it feels like the pet is watching the cursor rather than sliding a picture around.
- **24 keyboard themes and a wardrobe.** Paint the keys, dress the pet, save the looks you like, export them and share them.
- **Study mode.** Point it at the games and sites that eat your evening, and it keeps the timer, closes what you asked it to close, and gets out of the way during breaks.
- **English and Arabic.** The whole interface, right-to-left included, in both languages.

<table>
<tr>
<td width="50%"><img src="docs/characters.png" alt="Six special skins typing"><br><sub><b>Special skins</b> — Orbit, Doro, Professor, Kyaru, Rin and Pilot</sub></td>
<td width="50%"><img src="docs/settings.png" alt="Settings in English"><br><sub><b>Settings</b> — companions, coats, styles and a live preview</sub></td>
</tr>
<tr>
<td><img src="docs/settings-ar.png" alt="Settings in Arabic"><br><sub><b>Arabic interface</b> — full right-to-left layout</sub></td>
<td><img src="docs/wardrobe.png" alt="Outfits"><br><sub><b>Wardrobe</b> — outfits for every companion</sub></td>
</tr>
<tr>
<td><img src="docs/sleep.png" alt="All sixteen companions asleep"><br><sub><b>All sixteen</b> — resting on their own keyboards</sub></td>
<td><img src="docs/companions.png" alt="Companions and keyboards"><br><sub><b>Keyboard themes</b> — 24 palettes, saved per look</sub></td>
</tr>
<tr>
<td colspan="2"><img src="docs/paws.png" alt="A paw striking a key, frame by frame"><br><sub><b>One strike, frame by frame</b> — the paw travels, lands, and the key lights up under it</sub></td>
</tr>
</table>

## Get started

1. Download `MyCat-win64.zip` from the [latest release](https://github.com/Abubakr-Alrashidi/MyCat/releases/latest) and unzip it. Inside is `MyCat.exe`, the same file as [`build/MyCat.exe`](build/MyCat.exe) in this repo.
2. Put it anywhere you like and run it. There is no installer and no dependency to install first.
3. Right-click the pet, or use the tray icon, to open settings.

The single executable already contains all sixteen companions, the keyboard sounds and the artwork. Windows 10 and 11, 64-bit. The build is not code-signed, so Windows may warn about an unrecognised app, and Defender occasionally treats a small unsigned binary as unwanted software. The [SHA-256](SHA256SUMS) is published so you can check that you have the file this repository built before you allow it. Reports of a false positive help: they go to Microsoft, and cleared files stay cleared.

| Do this | To get this |
| --- | --- |
| Drag the pet | Move it anywhere on the desktop |
| Right-click the pet | Settings, pets, colours, study mode, quit |
| `Ctrl+Alt+L` | Click-through: the pet stops catching the mouse |
| `Ctrl+Alt+P` | Pause input reactions |
| `Ctrl+Z` | Undo an edit in settings |

Closing the settings window leaves MyCat running. **Quit MyCat** closes it. Preferences live in `%LOCALAPPDATA%\MyCat\MyCat.ini`, and saved looks in `MyCat.ini.looks` beside it.

## Study mode and privacy

In **Study mode**, pick the desktop shortcuts you want to be kept away from and save the list. MyCat reads Steam and Epic Games `.url` files, Windows `.lnk` shortcuts and local `.exe` files without starting them. Keep the bracketed store ID next to each game: MyCat looks that ID up in the local store library and checks the foreground process against the installation folder, subfolders included. Known launchers and helpers are excluded. For an unsupported shortcut, pick the game executable directly. Ordinary web links belong in the blocked-sites list.

Automatic closing sends a normal window close request, including for borderless games. A game may ask for confirmation or ignore the request, so save your work before you rely on it.

Set work time, break time and the number of rounds. While study mode is active, the app checks the foreground executable and uses Windows UI Automation to read the active address in supported browsers and find the tab's close control. Detection depends on browser accessibility and permissions, and monitoring pauses during breaks.

**What it does not do.** Raw Input supplies physical key positions and mouse events; the app never saves what you type, keeps no browsing history, and sends nothing to a server. A screen recording can reveal key positions, so pause input before entering sensitive information. Password-field detection covers only some native Windows controls, and the pause state resets on exit. The headphones can react to the peak level of the default audio output.

## Build from source

You need PowerShell and a 64-bit MinGW-w64 toolchain with C++20 support, with `g++` and `windres` on `PATH`. Close any running copy of MyCat before rebuilding.

```powershell
.\build.ps1 -Test
.\build\MyCat.exe
```

The build embeds the icon, the sounds and the licence. Drop `-Test` for a regular build, or add `-LocalSettings` to keep preferences next to the executable while you work on it.

`-Test` runs seven diagnostic modes before any background input registration: the keyboard map, mid-flight retargeting, repeated taps, per-hand timing, the desktop render path, study sessions, shortcuts, settings, saved looks and the UI in both languages. Inspect the 29 PNG previews under `build\tests-*`. For synthetic frame timings, run `.\measure.ps1` after building; the numbers cover rendering on the current PC and exclude desktop presentation.

## How it is put together

The active clock targets 60 Hz and schedules the next frame against a monotonic clock, slowing down in economy mode after inactivity. Wrist travel and lift use elapsed time, so an interrupted strike keeps its velocity. Head and torso movement follow independently. The desktop compositor caches the scaled keyboard, background, labels and current artwork, and redraws only when the visible state changes.

The source lives in [`src/`](src); every file in the table below is in that folder.

| Files | Purpose |
| --- | --- |
| `MyCat.cpp`, `personality.hpp` | Desktop window, input, frame clock and motion |
| `desktop_pixels.hpp`, `scenes.hpp`, `background.hpp` | Compositing, animated weather and GIF playback |
| `illustrations.hpp`, `silhouette.hpp`, `wardrobe.hpp`, `arms.hpp` | Procedural animals, clothing and limbs |
| `special.hpp`, `portraits.hpp`, `forelegs.hpp` | Special skins, original artwork and joint animation |
| `settings.hpp`, `gallery.hpp`, `preferences.hpp` | Bilingual settings, saved looks and undo |
| `study.hpp`, `reach.hpp`, `shortcuts.hpp` | Focus timer, reach animation and app selection |
| `checks.hpp`, `bench.cpp`, `demo.cpp` | Regression checks, timing and optional offline animation capture |

## Contributing

Use UTF-8, document changes in English, and include both translations for UI text. Preserve the binary profile layout or add a migration test. Run `.\build.ps1 -Test` before submitting a change, and keep personal settings and test output out of version control. The release executable is tracked in `build/MyCat.exe`.

## Credits and licence

The program code and the procedural drawing routines are [MIT licensed](LICENSE). The key sounds in `keys.pcm` come from two CC0 recordings by grcekh on Freesound.

The character and animal designs are not the author's work. All rights to them belong to their respective owners, and the author claims none of those rights. Permission to redistribute the artwork or use it commercially has not been verified, so read [NOTICE.md](NOTICE.md) and [assets/README.md](assets/README.md) before you reuse anything beyond the code.

<div align="center"><sub>Made for people who work better with a cat on the keyboard.</sub></div>
