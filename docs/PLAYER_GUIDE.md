# Player Guide

Setup, updating, packs, mods, co-op, saves, controls and fixes for common problems. The short version of install is in the [README](../README.md).

## Fresh Install Walkthrough (No Git or Visual Studio Required)

1. Direct-download [**`Nocturne-main-v1.0.0-Win.zip`**](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/releases/download/v1.0.0/Nocturne-main-v1.0.0-Win.zip) (or browse [all Releases](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/releases)) and unzip it anywhere outside `C:\Program Files\` (e.g., `C:\ShadowHeartsNocturne` or `D:\Games\ShadowHeartsNocturne`).
2. Double-click **`Shadow Hearts Nocturne.exe`**. The native **3-Step Setup Walkthrough** opens automatically when no games are installed yet.
3. **Step 1: Scan or Pick Your Retail Discs:** Click **Scan ROM Folder...** to auto-identify all 4 games (and optional JP `SLPS-73214` Director's Cut ISOs for *Covenant*) directly by disc header, or browse individual discs manually.
4. **Step 2: Review & Build:** Click **Install & Build Games**. On a fresh PC, the Launcher automatically downloads the portable toolchain (`tools\portable\`) inside your Nocturne folder, unpacks and verifies each disc, translates it to C++20, and compiles `games\<slug>\game.dll`.
5. **Step 3: Play:** Once finished, jump straight into the **Soul Chronicle Hub** and click **PLAY**! *(You can also run the classic CLI installer `Install Shadow Hearts Nocturne.cmd` or `Shadow Hearts Nocturne Setup.cmd` if you prefer terminal setup.)*

## Preparing & Verifying Your Disc Images

**Supported Base Retail Discs (NTSC-U, PAL & NTSC-J):**

| Game | Supported Serial(s) | Accepted Formats |
|---|---|---|
| **Koudelka** | NTSC-U: `SLUS_010.51 to 011.02` · PAL (50 Hz auto): `SLES_028.97 to 329.01` · NTSC-J: `SLPS_024.60 to 024.63` *(PAL/JP AOT overlays WIP)* | `.bin`+`.cue` (Mode 2/2352), `.chd` |
| **Shadow Hearts** | NTSC-U: `SLUS_203.47` · PAL: `SLES_506.77`, `SLES_508.22` · NTSC-J: `SLPS_250.41`, `SLPS_734.18` | `.iso`, `.chd`, `.cso`, `.bin`+`.cue` |
| **Shadow Hearts: Covenant** | NTSC-U: `SLUS_210.41` (D1), `SLUS_210.44` (D2) · PAL: `SLES_820.30` (D1), `SLES_820.31` (D2) · NTSC-J: `SLPS_253.34`/`.35` & DC `SLPS_732.14` (D1+D2 via PVD `'0'`/`'1'`), `SLPS_732.15`, `SLPM_732.14`/`.15`, `SLPM_658.88` | `.iso`, `.chd`, `.cso`, `.bin`+`.cue` |
| **Shadow Hearts: From the New World** | NTSC-U: `SLUS_213.26` · PAL: `SLES_547.11` · NTSC-J: `SLPM_660.70`, `SLPM_660.71` | `.iso`, `.chd`, `.cso`, `.bin`+`.cue` |

**Optional Japanese Disc (Covenant Director's Cut Pack or Direct Native JP DC):**
- **Shadow Hearts II: Director's Cut (NTSC-J):** Both retail discs use `SLPS_732.14` in `SYSTEM.CNF` (distinguished cleanly by ISO9660 PVD offset 190 markers `'0'` = Disc 1 and `'1'` = Disc 2; `SLPS_732.15` / `SLPM_732.14` / `SLPM_658.88` variants also supported). When scanned alongside US *Covenant*, you can choose US Only, DC Regular, or DC UnDub (and Setup packs both editions into `dc_pack/` for instant switching); when scanned alone without US *Covenant*, Setup installs Native JP Director's Cut directly without needing the US upgrader.

**Optional Fan-Translation Patching (`xdelta3`):**
- Pass `--patch <file.xdelta>` (SH1 / SH3) or `--patch1 <d1.xdelta> --patch2 <d2.xdelta>` (SH2: Covenant) to patch clean Redump ISOs non-destructively (supports `.xdelta`, `.xdelta3`, `.vcdiff`; see [`docs/LOCALIZATION.md`](LOCALIZATION.md)). PS2 PAL discs auto-default to 50 Hz (`--ntsc` overrides for 60 Hz patches); NTSC-U RAM-address achievements and mods remain dormant on PAL/relocated discs.

**Tips:**
- **Smart Folder Scan:** Put your discs in one folder (subfolders up to 4 levels deep are scanned) and let Step 3 auto-detect each disc from `SYSTEM.CNF` / PS1 headers.
- **CHD files:** Native multi-threaded `chdunpack` handles ZSTD, LZMA, zlib, and FLAC `.chd` images automatically for all base game builds.
- **Multi-disc deduplication:** Identical files across discs are deduplicated automatically (NTFS hardlinks on *Covenant*; shared virtual manifest on *Koudelka*), and disc swapping happens automatically in-game.

## Updating (Quick Updates & Stable vs. Nightly)

### From Inside the Launcher (1-Click)
1. Open **`Shadow Hearts Nocturne.exe`**.
2. Click **Updates** (the bottom-left `↻` icon in the sidebar).
3. Choose your channel:
   - **Stable (`main`):** More thoroughly tested Beta releases.
   - **Nightly (`nightly`):** Latest Beta features, fixes, and experiments.
4. Click **Quick Update — Restarts Launcher**:
   - Downloads SHA-256-verified shared engine binaries (`Shadow Hearts Nocturne.exe`, `engine\nfg_ps2.exe`, `engine\nfg_psx.exe`, `engine\nfg_texconv.exe`), upgrades official bundled mods (preserving your `settings.json`), checks `game.dll` ABI compatibility, and restarts.
   - When an update bumps the recompiler ABI (such as PS2 ABI v2 for True Hor+ ultrawide), a progress console automatically opens to rebuild only the affected `game.dll` module(s) while preserving your saves, keys, and mods.

### From Command Line
```powershell
.\tools\portable\python\python.exe scripts\nocturne_update.py --channel nightly
```

## Direct Launch & Steam Shortcuts (`--play`)

Launch any game directly through `Shadow Hearts Nocturne.exe` without opening the launcher GUI. Handy for **Desktop shortcuts**, **Steam (Add a Non-Steam Game)**, or **Playnite / LaunchBox**:

```text
"C:\ShadowHeartsNocturne\Shadow Hearts Nocturne.exe" --play koudelka
"C:\ShadowHeartsNocturne\Shadow Hearts Nocturne.exe" --play sh1
"C:\ShadowHeartsNocturne\Shadow Hearts Nocturne.exe" --play sh2
"C:\ShadowHeartsNocturne\Shadow Hearts Nocturne.exe" --play sh3
```

**Optional flags:**
- `--fullscreen` or `--window`: override your saved fullscreen preference.
- `--slot <0-9|auto>` *(alias: `--load-slot`)*: boot straight into a save state slot or latest Area Autosave (e.g., `--play sh2 --slot auto`).

## Shadow Hearts: Covenant: Director's Cut Permanent Upgrader (Regular & UnDub) *(Beta)*

> **Beta Feature:** Please report any script formatting, dialogue, audio, or dungeon-transition bugs you hit on [GitHub Issues](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/issues)!

**Requirements:**
1. An existing installed US **Shadow Hearts: Covenant** (`games\sh2-covenant\disc1_files\` and `disc2_files\`).
2. Your legally dumped Japanese **Shadow Hearts II: Director's Cut** Disc 1 & Disc 2 ISOs (`SLPS-73214` / `SLPS_732.14`, raw `.iso` or `.bin`).

**Non-Destructive `dc_pack/` Format + Instant Regular / UnDub Switching:**
Director's Cut files are packed into `games\sh2-covenant\dc_pack\` and mounted virtually over untouched base `disc1_files\` / `disc2_files\` at boot, while both vanilla and DC `FIELD.BIN` CRCs live inside `game.dll`. Setup packs **both** editions automatically (`--edition both`):
- **Regular:** US English dub voices + all Director's Cut content (155 DC-only files: Nahash Temple, Sea of Woods, Deeper Neam Ruins, Dog Shrine, Ring Soul Quizzes, DC opening `DEMO.LSD`, Disc 2 `N125.LSD` with grafted US subtitles, 11th "Beautiful Fool" costume, and localized English `.MSC` scripts).
- **UnDub:** Everything in Regular **plus** Japanese voices across battle SE, field SE, and 48 kHz cutscene tracks, while keeping US English subtitles and UI.
- **Instant Toggle:** Once both packs exist in `dc_pack\`, clicking the DC button in **Launcher -> Settings -> Advanced & Maintenance** (or **Mods & Packs**) switches between English Dub and UnDub immediately with zero rebuilds. *(Legacy v1.1 `.us_orig` installs auto-migrate cleanly; native 2-disc JP `SLPS_732.14` installs natively on its own without needing this upgrader.)*

**How to Run It:**
- **Inside the Launcher:** Select *Shadow Hearts: Covenant* -> **Settings -> Advanced & Maintenance** (or **Mods & Packs** when Beta is ON) -> click **Upgrade Covenant to Director's Cut**. The Launcher closes cleanly, packs `dc_pack\`, updates `FIELD.BIN` CRCs, and relaunches automatically.
- **Via Setup CLI:** Run `Shadow Hearts Nocturne Setup.cmd` -> **`[D]` Upgrade Covenant to Director's Cut** (or `"Shadow Hearts Nocturne Setup.cmd" upgrade-sh2-dc`).
- **During Fresh Setup:** Place your `SLPS_732.14` ISOs in the same folder you scan in the Setup Walkthrough and choose US Only, Director's Cut (English Dub), or Director's Cut (UnDub).
- **QA Testing Tip:** Copy or import the repo's **`DirectorsCutWarpQA`** mod (`assets/mods/sh2-covenant/DirectorsCutWarpQA` -> `games\sh2-covenant\mods\DirectorsCutWarpQA`, then enable in **Launcher -> Mods & Packs** or `F1 -> [BETA] Gameplay Mods`) to warp straight from the Title Screen's `NEW GAME` option into Nahash Temple, Deeper Neam Ruins, Sea of Woods, Dog Shrine, or Ring Soul Quiz without touching your real saves.

## Koudelka: High-Poly `.glb` 3D Skinned Model Swaps *(Beta)*

> **Beta Feature:** Currently supports **Koudelka** (`koudelka.glb`) when running with the **D3D11 Hardware GPU** renderer. Rig proportions and lighting vary by community model; feedback and test reports are very welcome!

1. Open **`Shadow Hearts Nocturne.exe`** -> select **Koudelka** -> ensure **Renderer** is set to **D3D11 Hardware GPU** in **Settings**.
2. Install the optional **`KoudelkaModelSwap`** template from **Launcher -> Mods & Packs -> Catalog** *(requires Beta ON; OFF by default)*, then drop your rigged glTF 2.0 `.glb` model (e.g., from Meshy.ai, Blender, Mixamo, or Rigify, up to 96 bones) into:
   ```text
   games\koudelka\mods\KoudelkaModelSwap\models\koudelka.glb
   ```
3. Enable **`KoudelkaModelSwap`** in **Launcher -> Mods & Packs -> Mods** or live in-game via **`F1 -> [BETA] Gameplay Mods`**.
4. In `--mod-dev` mode, press **`F9`** to hot-reload updated `.glb` exports without restarting Koudelka.
5. **Co-op Friendly:** Model swaps are visual-only (`"coop_safe": true`), so they do not alter gameplay RAM or affect Co-op sync.

## HD Texture Packs, Offline `.PKB` Extraction & AI 4× Upscaling

### Installing Community HD Texture Packs
1. Place each texture pack in its own subfolder under `games\<slug>\texture_packs\<PackName>\` *(legacy `games\<slug>\mods\textures\` and per-mod `mods\<Mod>\textures\` are also loaded)*.
2. Open **`Shadow Hearts Nocturne.exe`** -> **Mods & Packs -> Textures** *(requires Beta ON)*.
3. Toggle packs on/off and adjust priority order (higher packs override lower ones).
4. In-game, press **`F1 -> Settings -> [BETA] HD Packs -> HD Texture Packs`** to toggle live, or **Reload HD Texture & FMV Packs** to reload edits without restarting.

### Creating Your Own AI 4× HD Texture Pack (1-Click, SH1 / SH2 / SH3)
1. In the Launcher, go to **Mods & Packs** *(requires Beta ON)*.
2. Click **Extract Disc Textures (Offline `.PKB`)** to dump textures from your unpacked disc into `games\<slug>\dumps\textures\`.
3. Click **AI 4× Texture Upscale** (auto-downloads `realesrgan-ncnn-vulkan` and writes a ready-to-enable pack into `texture_packs\`).

## HD FMV Packs & AI Video Upscaling

1. Place hardware-decoded `.mp4` replacement cutscenes into `games\<slug>\video_packs\<PackName>\` *(legacy `games\<slug>\mods\fmv\` and per-mod `mods\<Mod>\video\` are also supported)*.
2. Toggle **HD Video Packs** in **Launcher -> Mods & Packs** or **`F1 -> Settings -> [BETA] HD Packs -> HD FMV Cutscenes`**.
3. To upscale your own cutscenes for SH1 / SH2 / SH3, use the 1-click **Dump & AI Upscale FMVs** button (`2×` / `3×` / `4×` via `Real-ESRGAN` + `ffmpeg`) in **Launcher -> Mods & Packs**.

## Gameplay Mods, Bundled Catalog & Nocturne Mod Studio & SDK *(Beta)*

Shadow Hearts: Nocturne includes a **4-Layer Gameplay Mod Engine** across PS2 and Koudelka PS1:
- **Layer 1:** Per-mod virtual disc overrides (`files/` on PS2 & Koudelka), HD textures (`texture_packs/` + per-mod `textures/`), HD FMVs (`video_packs/` + per-mod `video/`), and Koudelka 3D `.glb` models (`models/`).
- **Layer 2:** Standard PCSX2-style `.pnach` RAM & code patches (`patches/`).
- **Layer 3:** Embedded **Lua 5.4** scripts (`scripts/`) with semantic hooks (`on_boot`, `on_game_ready`, `on_frame`, `on_battle_win`, `on_ring_result`, `on_ring_perfect`/`hit`/`miss`, `on_hotkey`, `on_setting_changed`), Gothic 2D Canvas HUD, persistent per-mod saves, and live configurable settings.
- **Layer 4:** Opt-in Native C++ `.dll` Plugin SDK (`allow_native_plugins = 1`) via [`sdk/nocturne_mod_api.h`](../sdk/nocturne_mod_api.h).

**Installing & Configuring Mods (Players):**
1. Open **`Shadow Hearts Nocturne.exe`** -> **Mods & Packs** *(requires Beta ON)*:
   - Browse the **Catalog** tab to 1-click install any of the **4 official cataloged mods** (`KoudelkaModelSwap`, `NemetonLantern`, `NocturneDurabilityMod` for *Koudelka*, plus `Judgment Ring Assist` for the PS2 trilogy). *(Additional experimental/legacy mods in `assets/mods/`, including `NemetonTracker`, `ChronicleUnleashed`, `DirectorsCutWarpQA`, `CrimsonFlow`, `EclipseChallenge`, `PartyVitalsHUD`, and `NocturneQoL`, can also be imported manually.)*
   - Or click **Import `.zip / .nocturne-mod`** to install community mods.
2. Enable, reorder, or customize per-mod settings right in the Launcher, or toggle and adjust settings live in-game via **`F1 -> [BETA] Gameplay Mods`**.

**Creating Mods (Modders & Developers):**
- Read the [**Modder's Handbook (`docs/MODDING_GUIDE.md`)**](MODDING_GUIDE.md) and [`tools/mod_studio/README.md`](../tools/mod_studio/README.md), then launch **`Launch Mod Studio.cmd`** for the 8-tab visual + Lua 5.4 + `.pnach`/PS1 Cheats + PCSX2 `.DDS` Converter + C++ SDK workbench with `--mod-dev` auto hot-reload, `F9` reload, `F10` Live Modder Inspector, and `.nocturne-mod` packaging.

## Online & LAN Turn-Authority Co-op Multiplayer *(Beta)*

> **Beta Status:** Expect some bugs, though we consider Co-op **"stable enough"** for real playthroughs on ***Koudelka***. **We have only live-tested multiplayer on *Koudelka* so far. We haven't tested Co-op on the *Shadow Hearts* PS2 trilogy yet!** Please report any issues you encounter (with `F10` telemetry attached) on GitHub Issues.

### Hosting a Co-op Session
1. Open **`Shadow Hearts Nocturne.exe`**, select your game, and open the **Co-op Lobby** tab.
2. Enter your **Player Name** and a **Campaign Name** (Co-op saves live in `games\<slug>\coop_saves\<campaign>\`, kept separate from your solo saves).
3. Assign party character slots (`P1-P3` for Koudelka; `P1-P4` for Shadow Hearts).
4. Click **Host Room** to generate a 6-character **Room Code** via the public NFG TurnSync Relay (`137.131.24.235:47191`, or clear the Relay field for LAN-only / point to your own `tools/nfg_coop_relay/coop_relay.py`).
5. Share the Room Code with your friends. Once everyone is connected and ready, click **Launch Together**!

### Joining a Friend's Session
1. Make sure all players are on the **same update commit** (click **Quick Update** in **Launcher -> Updates (`↻`)**).
2. Open the **Co-op Lobby** tab for the same game, enter the **Room Code** (or host IP:port on LAN), and click **Join Room**.
3. When the host clicks **Launch Together**, your game boots automatically, attempts **Direct UDP** hole-punching (falling back to Relay if needed), and syncs!

### In-Game Co-op Controls
- **`F6` (Pass-the-Stick):** Hand control to the next player, or request control back. **Host `F6 ×2` (double-tap within 3s)** force-reclaims control immediately.
- **`F7` (Emote Pings):** Cycle quick Co-op Emote Pings during a session.
- **`F10` (3-Mode Debug HUD & Live Telemetry):** Cycles `Off -> Compact -> Full Debug Overlay` (real-time FPS, RTT, Direct vs. Relay status, retransmit %, jitter buffer depth, and event history; writes 1 Hz Co-op telemetry to `%TEMP%\nocturne_coop_live.txt`, deleted immediately when toggled OFF).
- **`F1 -> Settings -> Controls` (PS2):** Toggle Auto Battle-Turn, Relay Combos, Co-op HUD, Emote Pings, Party Slot Owners, or trigger a manual **Resync**.

## Save Management, Memory Cards, Save States & Backups

- **In-Game Memory Cards:**
  - **PS2 games:** `games\<slug>\memcard.ps2` (standard 8 MB PS2 memory card with ECC; compatible with PCSX2 / MyMC).
  - **Koudelka (PS1):** `games\koudelka\memcard.mcr` (standard 128 KB PS1 memory card, debounced atomic writes; compatible with DuckStation / MemcardRex).
  - Rotating automatic backups are stored in `games\<slug>\backups\`.
- **Save States (`Ctrl + Numpad 0-9` Save · `Shift + Numpad 0-9` Load):**
  - Stored in `games\<slug>\states\` (`slot_0.state` through `slot_9.state`).
  - Press **`Ctrl + Numpad 0 to 9`** anytime to quick-save directly to that slot; press **`Shift + Numpad 0 to 9`** to quick-load that slot (automatically syncing Co-op partners).
  - **PS2 games** use LZ4-compressed states with live `160×112` thumbnails and optional **Area Autosave** (`autosave.state`, written on area transitions while avoiding mid-battle/cutscene saves).
  - **Koudelka (PS1)** uses fast uncompressed **`PSXSTAT3`** states (`slot_0.state to slot_9.state`, no automatic area-autosave yet).
- **Backup & Export:** Use **Saves** or **Settings -> Advanced & Maintenance -> Export Full Save & State Bundle (`.nocturne-save.zip`)** in `Shadow Hearts Nocturne.exe` to back up your saves before testing new Nightly builds.

## Baking Captured VU1/VU0 Vector Microprograms (PS2)

PS2 games dynamically upload small vector microprograms to VU1/VU0 during gameplay. Nocturne automatically compiles unseen vector programs in the background (`vu1-live\`) so gameplay stays responsive.

To bake all captured VU1/VU0 programs directly into your `games\<slug>\game.dll`:
1. Open **`Shadow Hearts Nocturne.exe`** -> **Settings -> Advanced & Maintenance** (or **Mods & Packs -> System Health** when Beta is ON) for SH1, SH2, or SH3.
2. Check **VU1 Microprogram Cache**: if unbaked captures are listed, click **Bake Captured VU1 Programs** (or run option `[9]` in `Shadow Hearts Nocturne Setup.cmd`).
3. Takes ~5 to 15 seconds and avoids re-compiling those captured programs on future runs.

## Controls, Gamepad Setup & Full Keyboard Shortcuts

### Gamepad Support
- Plug-and-play **XInput** (Xbox 360 / One / Series), **DualShock 4 / DualSense**, **Switch Pro**, and **DirectInput** controllers via SDL2 (with hot-plug/removal handling).
- Open **`F1 -> Settings -> Controls -> Remap Keyboard & Mouse Controls`** (both PS2 and Koudelka PS1), or edit `games\<slug>\keys.ini`, to customize bindings.

### Universal Shortcuts

> **Clean Key Layout:** Engine & Launcher actions live on **`F1 to F12`**, Save States live on **`Ctrl + Numpad 0-9`** (Save) and **`Shift + Numpad 0-9`** (Load), and Game / Mod shortcuts live on the **top number row (`1 to 9`, `0`)** above the letters.

| Key / Combo | PS2 (*SH1 / SH2 / SH3*) | PS1 (*Koudelka*) |
|---|---|---|
| **`Ctrl + Numpad 0 to 9`** | Quick Save directly to Slot `0 to 9` | Quick Save directly to Slot `0 to 9` |
| **`Shift + Numpad 0 to 9`** | Quick Load Slot `0 to 9` *(syncs Co-op partners)* | Quick Load Slot `0 to 9` *(syncs Co-op partners)* |
| **Custom Quick Save / Load** *(unbound by default)* | Bind any key/chord (including `F5`/`F8`) in **`F1 → Settings → Controls → Remap Keyboard & Mouse Controls`** | Bind any key/chord (including `F5`/`F8`) in **`F1 → Settings → Controls → Remap Keyboard & Mouse Controls`** |
| **`F1`** *(or `Start+Select` or `Guide` on both PS1 & PS2)* | Open / close **Quick Menu Hub** | Open / close **Quick Menu Hub** *(swallowed from game)* |
| **`F2`** | Cycle picture filter / look (6 styles) | Toggle CRT Scanlines (`0%` / `25%`) *(Beta ON)* |
| **`F3`** *(or gamepad **`L3`**)* | Toggle **`[BETA]` Turbo Fast-Forward** *(requires Beta ON; disabled in Co-op)* | Toggle **`[BETA]` Turbo Fast-Forward** *(requires Beta ON; disabled in Co-op)* |
| **`Tab`** / gamepad **`R3`** *(hold)* | Hold **`[BETA]` Turbo** *(in-game)* · Reveal Secrets *(Trophies)* · Hide HUD *(Photo Mode)* | Hold **`[BETA]` Turbo** *(in-game)* · Hide HUD *(Photo Mode)* |
| **`F4`** | Toggle **Photo Mode** (freeze, frame-step, 2D pan/zoom/tilt, hide 2D HUD) | Toggle **Photo Mode** (freeze, frame-step, 2D pan/zoom/tilt, hide 2D HUD) |
| **`F5` / `F8`** | Reserved for Lua Mods & Co-op *(or bind to Quick Save/Load in `F1 → Controls`)* | Reserved for Lua Mods & Co-op *(or bind to Quick Save/Load in `F1 → Controls`)* |
| **`F6`** | Previous Save Slot *(or Co-op Pass Control; `F6 ×2` Host = force-reclaim)* | Previous Save Slot *(or Co-op Pass Control; `F6 ×2` Host = force-reclaim)* |
| **`F7`** | Next Save Slot *(or Co-op Cycle Emote Ping)* | Next Save Slot *(or Co-op Cycle Emote Ping)* |
| **`F9`** | Write diagnostic problem report *(or reload mods in `--mod-dev`)* | Write diagnostic problem report *(or reload mods in `--mod-dev`)* |
| **`F10`** | Cycle **Debug HUD** (`Off -> Compact -> Full`, cached & frozen in `F1`) + Co-op Telemetry *(or Mod Inspector in `--mod-dev`)* | Cycle **Debug HUD** (`Off -> Compact -> Full`, cached at 5 Hz & frozen in `F1`) + Co-op Telemetry *(or Mod Inspector in `--mod-dev`)* |
| **`F11`** *(or `Alt+Enter`)* | Toggle Borderless Fullscreen | Toggle Borderless Fullscreen |
| **`F12`** | Clean game-only PNG screenshot *(aspect-corrected)* | Clean game-only PNG screenshot *(aspect-corrected)* |
| **`1 to 9`, `0`** *(top number row)* | Game & Lua Mod shortcuts (`5`: `NocturneQoL`, `7`: `PartyVitalsHUD`, `9`: `DirectorsCutWarpQA`) | Game & Lua Mod shortcuts (`8`: `NocturneDurabilityMod` / `NemetonTracker`) |
| **`*`** *(Numpad `*` / `Shift+8`)* | Forwarded to Lua mod `on_hotkey("*")` | Forwarded to Lua mod `on_hotkey("*")` *(e.g. `NemetonLantern`)* |
| **`Q` / `E`** *(or `L1` / `R1`)* | Switch Quick Menu tabs / Trophy tiers | Switch Quick Menu tabs / Trophy tiers |

> **Customizable Controller Chords (`keys.ini`):** Override `hotkey_menu_pad` (default `Start+Select`), `hotkey_ffw_toggle_pad` (default `L3`), or `hotkey_ffw_hold_pad` (default `R3`) in `games\<slug>\keys.ini` using any `+`-joined button chord (e.g., `L1+R1+Start` or `None`).


## Troubleshooting

### Windows SmartScreen says "Windows protected your PC" when running the installer

This is expected for any unsigned indie `.cmd` or `.exe` downloaded from GitHub:
- Click **More info** → **Run anyway**.
- `Install Shadow Hearts Nocturne.cmd` is a plain-text batch/PowerShell script. Right-click → **Edit in Notepad** to inspect every line before running it.

### Windows Defender / Antivirus flags `game.dll`, `clang++.exe`, or `Shadow Hearts Nocturne.exe`

Because the setup compiles unsigned native binaries (`game.dll`) locally on your PC, antivirus heuristics can occasionally quarantine them or slow down compilation.
- **Fix:** Add your install folder (e.g., `C:\ShadowHeartsNocturne`) to **Windows Security → Virus & threat protection → Exclusions → Add a folder**.
- If a file was quarantined, restore it or run `Shadow Hearts Nocturne Setup.cmd` → **`[T]` Repair Toolchain**.

### "Disc image not recognized" or wrong region (PAL / NTSC-J / Fan Translations)

Supported retail disc dumps (**NTSC-U**, **PAL**, and **NTSC-J**):
- **Koudelka:** NTSC-U `SLUS-01051 to 01102` · PAL 50 Hz `SLES-02897 to 32901` · NTSC-J `SLPS-02460 to 02463` *(PAL/JP AOT overlays WIP; safely falls back where needed)*
- **Shadow Hearts:** NTSC-U `SLUS-20347` · PAL `SLES-50677`, `SLES-50822` · NTSC-J `SLPS-25041`, `SLPS-73418`
- **Shadow Hearts: Covenant:** NTSC-U `SLUS-21041` / `SLUS-21044` · PAL `SLES-82030` / `SLES-82031` · NTSC-J `SLPS-25334` / `25335` & DC `SLPS-73214` (D1+D2 via PVD `'0'`/`'1'`), `SLPS-73215`, `SLPM-73214` / `73215`, `SLPM-65888`
- **Shadow Hearts: From the New World:** NTSC-U `SLUS-21326` · PAL `SLES-54711` · NTSC-J `SLPM-66070` / `66071`

**Notes on PAL, NTSC-J & Fan Translations:**
- **PAL discs** (both Koudelka PS1 and PS2 trilogy) automatically run at 50 Hz pacing (`--ntsc` overrides for 60 Hz PS2 patches) and use dynamic overlay discovery for SH2/SH3.
- **NTSC-J (Japanese) & Chinese/English fan-translated ISOs** are recognized by the Setup Wizard and builders (native 2-disc JP SH2 Director's Cut `SLPS_732.14` installs directly when no US base disc is present, or feeds `dc_pack/` when placed alongside US *Covenant*). Because the maintainers only own NTSC-U discs, JP/fan-translated playthroughs have not been verified end-to-end yet; please report any region-specific quirks!
- **Dynamic vs. NTSC-U hooks:** SH2 and SH3 PAL/JP builds include dynamic Hor+ widescreen and signature-scanned achievement support, while unverified NTSC-U RAM-address hooks, `[BETA]` 60 FPS, and RAM-address mods stay safely dormant on PAL/JP/relocated binaries.
- **Fan translations (`.xdelta` / `.xdelta3` / `.vcdiff`):** Pass `--patch <file.xdelta>` (SH1 / SH3) or `--patch1 <d1.xdelta> --patch2 <d2.xdelta>` (SH2: Covenant); see [`docs/LOCALIZATION.md`](LOCALIZATION.md).

### Koudelka `.bin`/`.cue` fails to unpack or has missing audio/FMV

- Make sure you have **all 4 discs** in `.bin`/`.cue` (Mode 2/2352 raw sector dumps) or `.chd` format. Truncated 2048-byte `.iso` rips of PS1 games strip XA audio/STR video subheaders and will fail verification.
- Keep each `.cue` in the same folder as its matching `.bin` file(s).

### Black screen, DX12/Vulkan crash, or low VRAM warning on launch

1. Update your GPU drivers (NVIDIA / AMD / Intel).
2. Check **Launcher -> Settings -> Advanced & Maintenance** (or **Mods & Packs -> System Health** when Beta is ON) to verify `dxcompiler.dll` and `dxil.dll` are present (if missing, run `Shadow Hearts Nocturne Setup.cmd` -> **`[T]` Repair Toolchain**).
3. Try lowering **Resolution Scale** (`2×` or `4×`) or switching **GPU API** (`Vulkan` ↔ `Direct3D 12`) in **Launcher -> Settings -> Graphics** (or `F1 -> Settings -> Graphics`).
4. For Koudelka PS1, you can also switch **Renderer** between **D3D11 Hardware GPU** and **Software CPU** in the Launcher or `F1 -> Settings -> Graphics`.

### Audio crackling or Judgment Ring feeling slightly off

- Enable **Audio Time-Stretch** (`F1 → Settings → Audio`) for smooth pitch-locked audio during minor frame dips.
- Normal gameplay is locked to **native 60 FPS** (50 Hz PAL) so audio and Judgment Ring timing stay consistent. For lowest Judgment Ring input latency, try **Present Mode → Immediate (VSync Off)** in `F1 → Settings → Graphics`.

### Co-op won't connect or screens drift out of sync

1. Verify all players are on the **exact same update commit** (**Launcher -> Updates (`↻`) -> Quick Update**).
2. Allow `Shadow Hearts Nocturne.exe`, `engine\nfg_ps2.exe`, and `engine\nfg_psx.exe` through **Windows Defender Firewall**.
3. Confirm both players use the same **Relay URL** in the Co-op Lobby (default: `137.131.24.235:47191`, or clear it for LAN-only).
4. In-game, press **`F6 ×2`** on Host to force-reclaim control anytime, or trigger **Resync** from `F1` / reload a save state with `Shift + Numpad 0-9`.
5. Remember: Co-op is in **Beta** and has only been live-tested on **Koudelka** so far; press **`F10`** and attach `%TEMP%\nocturne_coop_live.txt` to a GitHub Issue if you hit a desync!

### Controller not detected or double-inputs

- If running alongside Steam, disable **Steam Input Desktop Configuration** (or launch via Steam using `--play <game>`).
- Connect your controller *before* launching the game, or unplug/replug: SDL2 handles hot-plugging automatically.
- Check button mappings in `F1 -> Settings -> Controls` (both PS2 and Koudelka PS1).

### Where are logs & how do I report a bug?

See [Reporting bugs](../README.md#reporting-bugs) below! The fastest way is clicking **`F1` → `Capture Bug Snapshot`** in-game (saves a screenshot + privacy-scrubbed `bug_reports\*.md` automatically) or clicking the **Bug icon** in the top-right bar of `Shadow Hearts Nocturne.exe` to copy a ready-to-paste GitHub Issue report in one click. For Co-op issues, press **`F10`** to capture live telemetry in `%TEMP%\nocturne_coop_live.txt`.


## Folder layout

```text
ShadowHeartsNocturne\
├── Shadow Hearts Nocturne.exe      # Unified 4-Game Gothic Launcher, Archives & Card Album
├── Shadow Hearts Nocturne Setup.cmd# Interactive Setup, Updater, DC Upgrader & Repair CLI
├── Launch Mod Studio.cmd           # 8-Tab Visual / Lua 5.4 / Cheats / .DDS / C++ Mod Workbench
├── launcher.ini                    # Global launcher preferences, UI language & Co-op defaults
├── install_config.json             # Update channel, compile threads & installed commit stamp
├── bug_reports\                    # Portable privacy-scrubbed diagnostic .md + .png bug snapshots
├── logs\                           # Setup Wizard & Director's Cut Upgrader logs
├── SDL2.dll, dxcompiler.dll, ...   # Shared runtime DLLs (zero duplicates per game)
├── assets\lang\                    # Dynamic UTF-8 JSON UI language packs (10 languages: en, es, it, fr, de, pt-BR, ja, ru, ko, zh-CN)
├── library\                        # Your Grimoire Archives PDFs & CBZs (Manga/Guides/Novels)
├── engine\
│   ├── nfg_ps2.exe                 # NFG Shared PS2 Runner (runs SH1, SH2, SH3)
│   ├── nfg_psx.exe                 # NFG Shared PS1 Engine (runs Koudelka)
│   └── nfg_texconv.exe             # NFG TexConv multi-threaded PCSX2 .dds/.png converter
└── games\
    ├── shared\mods\                # Cross-game bundled & community mods (CrimsonFlow, QoL, etc.)
    ├── koudelka\
    │   ├── game.dll                # Locally compiled Koudelka AOT module
    │   ├── disc_files\             # Deduplicated 4-disc virtual library
    │   ├── memcard.mcr             # 128 KB PS1 Memory Card (atomic saves)
    │   ├── keys.ini                # Per-game video, audio & control settings
    │   ├── cheats\                 # Drop-in PS1 GameShark .txt/.cht cheat files (Beta)
    │   ├── states\                 # PSXSTAT3 save states (slot_0..9.state)
    │   ├── coop_saves\             # Isolated Co-op campaigns & mirrored memcards
    │   ├── achievements.json       # Koudelka 50-trophy progress
    │   └── screenshots\ & mods\ & backups\ & logs\
    ├── sh1\                        # Shadow Hearts (1913): game.dll, disc_files\, memcard.ps2, screenshots\...
    ├── sh2-covenant\               # Covenant (1915): game.dll, disc1_files\, disc2_files\, dc_pack\, dc_upgrade.json...
    └── sh3-ftnw\                   # From the New World (1929): game.dll, disc_files\, memcard.ps2, screenshots\...
```
