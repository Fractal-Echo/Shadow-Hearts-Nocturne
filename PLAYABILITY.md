# Start-to-Finish Playability Tracker

This document tracks **verified, real-world playthrough progress** for all four titles in **Shadow Hearts: Nocturne** (*Koudelka*, *Shadow Hearts*, *Shadow Hearts: Covenant*, and *Shadow Hearts: From the New World*).

> **Strict Standard:** A milestone is only marked **Verified** after a human tester plays through it cleanly (correct visuals, audio, controls, FMVs/cutscenes, save/load, and zero softlocks) using the default safe-mode configuration (`experimental_beta = 0`). Automated headless checks or "it compiles" do **not** count as Verified.

## Status Legend

- `[ ]` **Untested / Needs Verification** — Not yet confirmed clean in a logged human playthrough.
- `[~]` **Playable with Known Issues** — Progresses through the section, but has open visual, audio, or stability bugs (linked).
- `[x]` **Verified** — Completed cleanly start-to-finish for this milestone with no blocking bugs.

---

## 0. Koudelka (PS1 — 4 Discs, NTSC-U / PAL 50 Hz / NTSC-J)

**Build Target:** `games\koudelka\game.dll` (`SLUS-01051`–`01102`, PAL `SLES-02897`–`32901`, NTSC-J `SLPS-02460`–`02463`)

| Milestone | Status | Notes / Known Issues |
|---|---|---|
| Boot, Title Screen, New Game, Intro FMV | `[~]` | Maintainer playtests reached the first battle. Needs a logged Beta OFF pass for `[x]`. Known issue: small see-through spots on Koudelka's face above `1x`. Cause: tiny gaps in the game's own mesh that native PS1 sampling never shows. `[BETA]` Seam Fill closes the straight-on case and shrinks the sideways one; a sliver remains there. |
| Disc 1 — Nemeton Monastery Opening → First Boss & Save Room | `[ ]` | |
| Disc 1 → Disc 2 Auto Disc Swap | `[ ]` | |
| Disc 2 — Mid-Game Exploration, Battles, FMVs | `[ ]` | |
| Disc 2 → Disc 3 Auto Disc Swap | `[ ]` | |
| Disc 3 — Late Monastery, Cutscenes, Battles | `[ ]` | |
| Disc 3 → Disc 4 Auto Disc Swap | `[ ]` | |
| Disc 4 — Final Bosses, Ending FMV, Credits | `[ ]` | |
| Memory Card Save/Load (`memcard.mcr`) & Save States (`PSXSTAT3`) | `[ ]` | |

---

## 1. Shadow Hearts (PS2 — 1 Disc, NTSC-U / PAL)

**Build Target:** `games\sh1\game.dll` (`SLUS-20347`, `SLES-50677`, `SLES-50822`)

| Milestone | Status | Notes / Known Issues |
|---|---|---|
| Boot, Title Screen, Intro FMV, Train Opening | `[~]` | Maintainer playtests reached the first battle. Needs a logged Beta OFF pass for `[x]`. |
| Asia Arc — Zhaoyang Village → Shanghai → Dalian → Kowloon | `[ ]` | Verify 2D field alignment & Judgment Ring timing |
| Europe Arc — Rouen → Bistritz → Prague → London → Nemeton | `[ ]` | |
| Neameto — Final Bosses, Good/Bad Endings, Credits | `[ ]` | |
| Memory Card Save/Load (`memcard.ps2`) & Save States | `[ ]` | |

---

## 2. Shadow Hearts: Covenant (PS2 — 2 Discs, NTSC-U / PAL)

**Build Target:** `games\sh2-covenant\game.dll` (`SLUS-21041` / `SLUS-21044`, `SLES-82030` / `SLES-82031`)

| Milestone | Status | Notes / Known Issues |
|---|---|---|
| Boot, Title Screen, Intro FMV, Domremy Opening | `[~]` | Maintainer playtests reached the first battle. Needs a logged Beta OFF pass for `[x]`. |
| Disc 1 — Europe Arc (Paris, Wales, St. Petersburg, Florence, etc.) | `[ ]` | Verify dynamic `MWo3` overlays & Judgment Ring |
| Disc 1 → Disc 2 Auto Disc Swap | `[ ]` | |
| Disc 2 — Japan Arc (Yokohama, Inugami, Foreigners' Cemetery, etc.) | `[ ]` | |
| Final Dungeon (Astaroth / Float) — Ending FMV & Credits | `[ ]` | |
| Memory Card Save/Load (`memcard.ps2`) & Save States | `[ ]` | |
| *(Optional Beta)* Director's Cut Upgrader (Regular & UnDub) | `[ ]` | Experimental — separate from base US/PAL sign-off |

---

## 3. Shadow Hearts: From the New World (PS2 — 1 Disc, NTSC-U / PAL)

**Build Target:** `games\sh3-ftnw\game.dll` (`SLUS-21326`, `SLES-54711`)

| Milestone | Status | Notes / Known Issues |
|---|---|---|
| Boot, Title Screen, Intro FMV, New York Opening | `[~]` | Maintainer playtests reached the first battle. Needs a logged Beta OFF pass for `[x]`. |
| Early Arc — Arkham, Chicago, Roswell, Grand Canyon | `[ ]` | Verify dynamic `.CPX` overlays & Stock/Double mechanics |
| Mid Arc — Las Vegas, Rio, Machu Picchu, Chichen Itza | `[ ]` | |
| Late Arc — Gate, Final Bosses, Ending FMV & Credits | `[ ]` | |
| Memory Card Save/Load (`memcard.ps2`) & Save States | `[ ]` | |

---

## How to Submit a Verification or Bug Report

1. **Test with `Experimental / Beta Features` turned `OFF`** (the default safe-mode baseline) so reports reflect core playability.
2. **If you hit a bug:** Press `F1` → **Capture Bug Snapshot** in-game (saves a privacy-scrubbed report + screenshot to `bug_reports\`, copies the report to your clipboard, and opens a confirmation card with 1-click **Open `bug_reports` Folder** & **Open GitHub Bug Report Form** buttons).
3. **If you clear a milestone cleanly (or finish a playtest session):** Use the 1-click [**Playtest & Playability Milestone Report**](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/issues/new?template=playtest.yml) form (include your build commit hash from **Launcher → Tools → Updates**, GPU/OS, and disc region) or open a PR updating the row above.
