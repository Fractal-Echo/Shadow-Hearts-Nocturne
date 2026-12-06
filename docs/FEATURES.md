# Features and Background

What each game gets, how Nocturne compares to emulators and real hardware, how the pieces fit together, and where the project came from.

## Supported games

> All 4 games run at **locked native 60 Hz output** (*Shadow Hearts 1* runs at **60 FPS stock**; *Covenant* and *From the New World* use 30 FPS original gameplay timing unless `[BETA]` 60 FPS is enabled, which *Koudelka* does not have, with PS2 PAL discs auto-detecting **50 Hz**, overridable via `--ntsc`) for accurate timing, audio, and cutscenes, with on-demand **Turbo Fast-Forward** (`Tab` hold / `F3` toggle / gamepad `L3` toggle & `R3` hold). Expect Beta quirks and please report issues you discover!

| # | Chronicle | Platform & Supported Serial(s) | Discs | Local Game Module | Key Features & Enhancements *(Active Beta)* |
|---|---|---|---|---|---|
| **0** | **Koudelka** *(1898)* | PS1 NTSC-U `SLUS-01051` / `01100` / `01101` / `01102` · PAL 50 Hz `SLES-02897 to 32901` · NTSC-J `SLPS-02460 to 02463` *(PAL/JP overlays WIP)* | 4 | `games\koudelka\game.dll` | Native R3000A + GTE static recomp (`NFG-PSXRecomp` / `NFG-PSXRuntime`), D3D11 Hardware GPU (`1x`-`8x`) & CPU Software (`1x`-`4x`), Automatic PAL 50 Hz pacing, **16x 3D Anisotropic + Sharp-3D Filtering**, PGXP Subpixel + Persp UV *(Beta)*, Seam Fill for upscaled models *(Beta)*, Native scRGB HDR with Auto Peak / Paper White *(Beta)*, `[BETA]` GPU Texture Dumping, 5 Visual Presets (FXAA, Gothic Bloom, Vignette, AMD CAS, AMD FSR 1.0, Candlelight, 24-bit De-Dither), **Layer 1d `.glb` 3D Skinned Model Swaps**, SPU1 Hardware Reverb + 4-tap ADPCM, **50-Trophy Gallery**, Collectible Card drops & `[Square]` NPC Duels, `PSXSTAT3` save states, 4-disc auto-swap, **NFG TurnSync Online/LAN Co-op (2P live-tested, 3P option untested, Beta)** |
| **I** | **Shadow Hearts** *(1913)* | PS2 NTSC-U `SLUS-20347` · PAL `SLES-50677` / `50822` · NTSC-J `SLPS-25041` / `73418` *(+ `--patch` xdelta3)* | 1 | `games\sh1\game.dll` | Native AOT static recomp (stock **60 FPS**), Auto-PAL 50 Hz (`--ntsc`), True Hor+ Widescreen (`16:10` / `16:9` / `21:9` / `32:9` / `Auto`) with 1:1 2D field alignment protection, Forced Bilinear 3D + 16× 3D AF, low-latency Judgment Ring pipeline, **75-Trophy Gallery**, Area Autosave + LZ4 Save States, Offline `.PKB` Texture (`~1,000+` PNGs) & FMV (`19` cutscenes) Extractor, 1-Click VU1 Baker, Co-op *(up to 4P, Beta, untested)* |
| **II** | **Shadow Hearts: Covenant** *(1915)* | PS2 NTSC-U `SLUS-21041` (D1) / `SLUS-21044` (D2) · PAL `SLES-82030`/`82031` · NTSC-J `SLPS-25334`/`25335` & DC `SLPS-73214` (D1+D2 via PVD), `SLPS-73215`, `SLPM-73214`/`73215`/`65888` *(+ `--patch1`/`--patch2` xdelta3)* | 2 | `games\sh2-covenant\game.dll` | Native AOT static recomp (dynamic `MWo3` overlays), Auto-PAL 50 Hz, Disc 1 <-> Disc 2 auto-swap with NTFS hardlink deduplication, **Clean-Room Non-Destructive `dc_pack/` Director's Cut Upgrader (Instant Regular / UnDub switch + English `.MSC` translation engine)**, True Hor+ Widescreen + HUD Pillar-Anchor, `[BETA]` 60 FPS Gameplay, Live Ring HUD & Strict Ring Mode, **110-Trophy Gallery**, Area Autosave + LZ4 Save States, Offline `.PKB` Extractor (~5,650 PNGs + 40 FMVs), Co-op *(up to 4P, Beta, untested)* |
| **III** | **Shadow Hearts: From the New World** *(1929)* | PS2 NTSC-U `SLUS-21326` · PAL `SLES-54711` · NTSC-J `SLPM-66070`/`66071` *(+ `--patch` xdelta3)* | 1 | `games\sh3-ftnw\game.dll` | Native AOT static recomp (dynamic `.CPX` overlays), Auto-PAL 50 Hz, True Hor+ Widescreen + HUD Pillar-Anchor, `[BETA]` 60 FPS Gameplay, Live Ring HUD & Strict Ring Mode, **75-Trophy Gallery**, Area Autosave + LZ4 Save States, Offline `.PKB` Texture & FMV Extractor, `1× to 12×` Launcher / custom internal scale + Depth Post-FX, Co-op *(up to 4P, Beta, untested)* |

## How it works

**Shadow Hearts: Nocturne** separates the open-source shared engine binaries from your locally compiled game modules:

```mermaid
flowchart LR
    L["Shadow Hearts Nocturne.exe<br/>(1890s Gothic Direct2D Hub)"]
    PS1["engine/nfg_psx.exe<br/>(NFG-PSXRuntime + D3D11 + TurnSync)"]
    PS2["engine/nfg_ps2.exe<br/>(NFG PS2 Runner + wgpu + TurnSync)"]
    K["games/koudelka/game.dll<br/>(Built once from your PS1 discs)"]
    S1["games/sh1/game.dll<br/>(Built once from your SH1 disc)"]
    S2["games/sh2-covenant/game.dll<br/>(Built once from your SH2 discs)"]
    S3["games/sh3-ftnw/game.dll<br/>(Built once from your SH3 disc)"]

    L --> PS1
    L --> PS2
    PS1 --> K
    PS2 --> S1
    PS2 --> S2
    PS2 --> S3
```

- **Compile each game once:** Your discs are unpacked into fast SSD folders and statically recompiled into `games\<slug>\game.dll` on your own machine.
- **Fast Quick Updates:** Clicking **Quick Update** in the Launcher downloads SHA-256-verified shared engine binaries (`Shadow Hearts Nocturne.exe`, `engine\nfg_ps2.exe`, `engine\nfg_psx.exe`, `engine\nfg_texconv.exe`), upgrades official bundled mods (preserving your `settings.json`), and restarts in a few seconds without recompiling your games.
- **Automatic ABI safety:** Every `game.dll` exports an ABI version + struct layout fingerprint. Whenever an engine update changes the recompiler ABI (for example, the PS2 ABI v2 update for True Hor+ ultrawide projection), the updater detects it automatically and rebuilds only the affected `game.dll` while keeping your saves, settings, mods, and unpacked discs intact.

## Honest Comparison: Nocturne vs. Emulation vs. Original Console

People rightly ask why they should use **Shadow Hearts: Nocturne** over mature emulators like **PCSX2** / **DuckStation** or real **PS1 / PS2 hardware**. Here is the completely honest breakdown of what each does best right now:

| Area | Shadow Hearts: Nocturne (`nightly`) | Emulators (PCSX2 / DuckStation) | Original PS1 / PS2 Console (+ CRT) |
|---|---|---|---|
| **Maturity & Playthrough Proof** | Active Beta (`0/26` milestones signed off in [`PLAYABILITY.md`](../PLAYABILITY.md); all 4 games played to the first battle) | **Winner:** 15 to 20+ years of full playthrough verification | **Winner:** Ground-truth retail reference |
| **Setup & Storage** | Needs a 5 to 15 min local `game.dll` build + ~6 to 12 GB unpacked per game (no BIOS dump needed) | **Winner:** Boots `.iso`/`.chd` instantly (requires a dumped console BIOS) | Plug-and-play optical disc (slow optical loads) |
| **Input & Judgment Ring Timing** | Native 60 Hz pacing + 250 Hz pad polling + DXGI `ALLOW_TEARING` | Low lag on DuckStation Run-Ahead; PCSX2 adds minor GS/host buffering | **Winner:** True sub-frame 0 ms hardware + CRT response |
| **4K/8K GPU Scaling & MSAA** | Koudelka D3D11 HW (1x to 8x); PS2 primary renderer is compute shader `gs.wgsl` (`hwdraw` is 1x experimental) | **Winner for PS2:** Mature fixed-function HW rasterizer + native MSAA | Fixed 240p / 480i native CRT output |
| **Online / LAN Co-op** | **Winner:** Built-in **NFG TurnSync** turn-authority co-op (2P live-tested on Koudelka; PS2 coded/untested) | No built-in turn-authority RPG co-op | Local pass-the-controller only |
| **Modding, `.glb` Swaps & DC** | **Winner:** 4-layer Mod Engine (Disc, `.pnach`, Lua 5.4, C++ SDK), 8-tab Mod Studio, `.glb` Koudelka swaps, non-destructive `dc_pack/` with instant Regular/UnDub toggle | Texture packs + `.pnach` / GameShark cheats only | Stock discs / hardware mods only |
| **Platform Support** | Windows 10/11 64-bit only | **Winner:** Windows, Linux, Steam Deck, macOS, Android | Console hardware |

### What Nocturne Offers Today
- **No Sony BIOS dump required:** Legal BYOD local C++20 static recompilation turns your discs into native `game.dll` modules.
- **Collection-wide native features emulators do not have:** Built-in **NFG TurnSync** Co-op (2P live-tested on Koudelka), **Layer 1d `.glb` skinned 3D character swaps** on Koudelka, **4-Layer Mod Engine + Lua 5.4 + C++ SDK + 8-tab Mod Studio**, non-destructive `dc_pack/` *Covenant* Director's Cut with instant English Dub / UnDub switching, a unified 10-language Gothic Launcher (`1,190` localized keys) with separated Global Launcher Settings and per-game Settings, **310 Trophies**, **Judgment Ring Dojo**, **Grimoire PDF/CBZ Library**, **NFG Memory Card Suite**, **True Hor+ Widescreen + HUD Pillar-Anchor**, multi-pass half-res PS2 Post-FX, standalone opt-in **`[BETA]` NFG-HWGS** hardware PS2 GS rasterizer (`1x` / `4x MSAA`), an upgraded **`F10` Live Profiler**, and 1-click privacy-scrubbed Bug Snapshots with full GPU/GS and NFG-HWGS telemetry.

### What Emulators (PCSX2 / DuckStation) Currently Do Better
- **Proven start-to-finish stability:** PCSX2 and DuckStation have decades of regression testing across every dungeon, FMV, and late-game edge case. Nocturne is still an active Beta that needs full community playthrough verification.
- **Instant boot and smaller disk footprint:** Emulators boot compressed `.chd` files immediately with no 5 to 15 minute local compile step and without unpacking 6 to 12 GB per title.
- **Raw PS2 hardware rasterization speed & MSAA:** PCSX2's mature D3D11/Vulkan hardware rasterizer with MSAA is currently faster at 4K/8K than Nocturne's primary PS2 compute-shader renderer (`gs.wgsl`), because Nocturne's fixed-function card path (`hwdraw`) is still 1x-only and experimental.
- **OS coverage & ecosystem:** Emulators run natively on Linux, Steam Deck, macOS, and Android, offer official RetroAchievements server integration, native BC7 VRAM texture packs, and DuckStation's mature PS1 PGXP database, Run-Ahead, and PS1 MSAA.

### What Original Console Hardware Still Does Better
- **100% hardware accuracy:** Zero static-recompilation edge cases, zero GPU driver shader quirks, and exact original timing everywhere.
- **Sub-frame Judgment Ring feel & CRT motion:** Real PS1/PS2 hardware on a CRT still has unmatched 0 ms display persistence and audio/input immediacy.
- **Zero PC friction:** Put the disc in and play, with no antivirus false positives, toolchain downloads, or Windows settings tuning.

## Feature details

### Soul Chronicle Hub, Localization, Grimoire Archives & Card Album
- **Émigré Collection Hub (`Shadow Hearts Nocturne.exe`):** Vertical Soul Chronicle timeline rail + Game Hubs for Mouse, Keyboard, and XInput/WinMM Gamepad navigation across all 4 chronicles (*Koudelka 1898*, *Shadow Hearts 1913*, *Covenant 1915*, *From the New World 1929*) with era-specific palettes, animated Judgment Ring crests, a **Cover Art Customization Bar** on each game's Home Hub (`.png`/`.jpg`/`.webp` picker with automatic backup, **Image Art / Gothic Crest** toggle, and **Restore Default Cover**), live trophy/save summaries, playtime tracking, window maximize/resize with saved geometry, a 48-bitmap LRU VRAM cache, and unfocused idle power-saving.
- **Dynamic UTF-8 UI Localization (`assets/lang/`):** Bundled **10 languages** (**English**, **Spanish**, **Italian**, **French**, **German**, **Brazilian Portuguese**, **Japanese**, **Russian**, **Korean**, and **Simplified Chinese**), switchable live from the Launcher titlebar (**Flag** button, plus a `...` folder shortcut) and synced automatically to the in-game `F1` Quick Menu & Trophy Toasts (see [`docs/LOCALIZATION.md`](LOCALIZATION.md) to polish or contribute new languages).
- **1890s Grimoire Archives & Lore Library:** Shelve your own Manga, Strategy Guides, Novels & Lore, or Custom books inside `library\` (and per-game Manuals on each game's Home Hub), browse with animated book/page-flip effects and silk ribbon bookmarks, toggle **Hide Unshelved**, and read directly in the built-in **PDF & CBZ Reader**.
- **Soul Tarot Card Game & Judgment Ring Duel *(Beta, opt-in)*:** Features **602 canonical cards** across the Émigré Collection (69 *Koudelka*, 150 *SH1*, 235 *Covenant*, 148 *FTNW*: main characters, NPCs, beasts/bosses, and **12 Crest Spells**, rendered with 100% procedural gothic tarot art by default + custom card-art pack support), Essence Tarot Draw, a 3D-tilt Card Inspector, a playable 20-card deck **Judgment Ring Duel** minigame inside the Launcher, in-game **`[Square]` NPC Card Duels**, and automatic battle-victory & trophy-unlock card drops across **all 4 games** (gated behind **Experimental / Beta Features**).
- **Built-In Hub Tools:** Quick Updater (`Updates` bottom-left `↻` icon for Stable `main` / Nightly `nightly` / Dev), Maintenance & Disc Health tools in **Settings -> Advanced & Maintenance**, and **Mods & Packs** *(shown when Experimental / Beta Features is ON)* for HD Texture/FMV Packs, the GitHub Mod Catalog, offline `.PKB` extraction & AI upscaling, Director's Cut audio switching, save bundle export, and screenshot lightbox.

### Koudelka (PS1) Native Engine, Visual Remaster & `.glb` 3D Model Swaps
- **D3D11 Hardware GPU (`1× to 8×`) + Software CPU (`1× to 4×`) + PGXP:** Hardware rasterizer with draw-state caching, D3D11 device-lost recovery, **PGXP Subpixel Vertex Precision + Perspective-Correct UVs** (greatly reduces PS1 polygon wobble and texture warping, with polygon-wide consistency and 2D HUD bleed protection; tiny polygons of 6 native pixels or less keep the original whole-pixel corners so small meshes like faces stay closed), Nearest / Bilinear / Sharp-Bilinear 3D filtering, and DXGI `ALLOW_TEARING` VSync-Off support.
- **Visual Remaster Pack (Live in `F1 -> Settings -> Graphics` & `Post-FX`):** Real-time **FXAA**, **AMD FSR 1.0 (EASU)**, **AMD CAS Sharpening**, **Gothic Candlelight Bloom**, **Filmic Gothic Vignette**, **24-Bit Smooth De-Dithering**, CRT Scanlines, and **5 visual presets** (`Raw PS1`, `Gothic Noir`, `Crisp Classic`, `Vibrant HD`, `Candlelight`).
- **Layer 1d High-Poly `.glb` 3D Skinned Model Swaps *(Beta)*:** Drop glTF 2.0 `.glb` character rigs (Meshy.ai, Blender, Mixamo, Rigify; up to 96 bones) into a mod's `models/` folder (e.g., `KoudelkaModelSwap/models/koudelka.glb`) for live 16-bone PS1 GTE-to-HD skeletal retargeting, exact PS1 camera projection, live room vertex lighting, 256-color CLUT hash detection across battles, depth-aware PS1 battle weapon rendering, and live `F1 -> [BETA] Gameplay Mods` toggling (`coop_safe: true`). Currently supports Koudelka (`koudelka.glb`) in D3D11 Hardware mode.
- **SPU1 Hardware Audio & Saves:** PS1 SPU1 Hardware Reverb (`EON` + `vLOUT`/`vROUT`), 4-tap smooth ADPCM interpolation, 44.1 kHz ADSR & SPU IRQ9, XA-ADPCM playback preserved across Co-op checkpoints, lock-free `SoundPipe` time-stretching, **50-Trophy live tracker**, `PSXSTAT3` save states (10 slots `0-9`), debounced atomic `memcard.mcr` saves, and 4-disc auto-swap.

### Shadow Hearts I / II / III (PS2) Native Engine, True Hor+ & Wave G Post-FX
- **Locked Native 60 Hz Output + Low-Latency Judgment Ring Pipeline:** Native 60 Hz frame pacing (PS2 PAL discs auto-detect **50 Hz**, overridable with `--ntsc`) with capped `post_present` queuing and **250 Hz controller polling** for responsive Judgment Ring timing, plus on-demand Turbo Fast-Forward (`Tab` / `F3` / gamepad `L3` toggle & `R3` hold, `1.5× to Max`).
- **True Hor+ Widescreen & Ultrawide (ABI v2):** `Auto`, `4:3`, `16:10`, `16:9`, `21:9`, `32:9`, and `Stretch` with dynamic 3D camera projection & frustum clip expansion (auto-enables when leaving `4:3`), **2D HUD & Judgment Ring Pillar-Anchoring** (`Off` / `Ultrawide Only` / `All Widescreen`), and automatic 1:1 field alignment protection for *Shadow Hearts 1*'s pre-rendered backgrounds.
- **High-Resolution Scaling & GPU Tile Binning:** `1× to 12×` PS2 Launcher slider (and custom internal scale in `F1`), single-pass GPU tile binning (`raster_gpu`), Adaptive Battle Scale, and a 4,096-entry overlay cache.
- **Depth-Aware & Modern Post-Processing (Live in `F1 -> Settings -> Post-FX`):** **SSAO**, **HDR Bloom**, **SSGI Light Bounce**, **Filmic Tone Mapping**, **Gothic Vignette**, **AMD FSR 1.0 (`Off` / `Quality` / `Ultra`)**, **AMD CAS Sharpening**, **FXAA (`Off` / `Fast` / `Quality`)**, **Gothic Color Temperature**, **Cinema Film Grain**, **CRT Aperture Grille / Shadow Mask**, **2D Text Sharpness**, **Mipmap LOD Bias**, and **Photo Mode (`F4`)**.

### Shadow Hearts: Covenant: Clean-Room Non-Destructive `dc_pack/` Director's Cut *(Beta)*
- **Non-Destructive `dc_pack/` Virtual Mount + Dual-CRC `FIELD.BIN`:** Using your legally dumped Japanese *Shadow Hearts II: Director's Cut* Disc 1 & Disc 2 ISOs (`SLPS_732.14` with PVD markers `'0'`/`'1'`), Director's Cut files are packed into `games\sh2-covenant\dc_pack\` and mounted virtually over untouched base `disc1_files\` / `disc2_files\` at boot, with both vanilla and DC `FIELD.BIN` CRCs compiled into `game.dll`.
- **1-Click Instant Regular <-> UnDub Switching:** Setup packs both `regular` (English dub voices + DC content) and `undub` (Japanese battle/field/cutscene voices + English subtitles) automatically, so you can toggle between English Dub and UnDub inside the Launcher (**Settings -> Advanced & Maintenance** or **Mods & Packs**) in one click with zero rebuilds. Legacy v1.1 `.us_orig` installs auto-migrate cleanly.
- **Native 2-Disc JP Director's Cut Installs Directly:** Owners of retail JP *Shadow Hearts II: Director's Cut* (`SLPS_732.14`) can install the native JP edition straight from Setup without going through the US upgrader.
- **Clean-Room Content, Dungeon Hooks & Localized `.MSC` Engine:** Imports 155 DC-exclusive files (Nahash Temple, Sea of Woods, Deeper Neam Ruins, Dog Shrine, Ring Soul Quizzes, DC opening `DEMO.LSD`, Disc 2 `N125.LSD` with grafted US subtitles, and the 11th "Beautiful Fool" costume), wires US dungeon entry hooks, and translates/wraps DC `.MSC` scripts locally on your PC (with local caching, optional packs in `assets/dc_translations/`, and an offline ASCII sanitizer fallback).

### NFG TurnSync: Online & LAN Turn-Authority Co-op Multiplayer *(Beta)*
> [!NOTE]
> **Honest Beta Status:**
> - ***Koudelka* (PS1):** Supports up to 3 players in code. **Live-tested with 2 players** (playable for real sessions with occasional beta rough edges). **3-player mode has NOT been live-tested yet.**
> - ***Shadow Hearts 1, Covenant, From the New World* (PS2):** Supports up to 4 players in code, **NOT live-tested yet.** Expect untested rough edges on PS2 and press `F10` in-game to capture live telemetry if you test them.

Play through *Koudelka* (2P live-tested; 3P option untested) or *Shadow Hearts I / II / III* (up to 4P in code; untested live) together over the internet or LAN:
- **Exact Frame-Locked Sync & 0 ms Local Input Authority:** The active player always has **0 ms local input latency** (essential for Judgment Ring timing), while Koudelka spectators run exact `sys.frame_count` lockstep (`pop_exact` + 2× catch-up) designed to keep damage rolls, crits, misses, and enemy formations synchronized across screens.
- **Automatic Turn & Scene Handoffs:**
  - **Koudelka:** Auto-passes control on **Battle Turns** (`Koudelka` / `Edward` / `James`) and **Level-Up Bonus Points**, and syncs Battle Start, Battle Win → Field, Cutscenes / FMVs, and Field Room transfers.
  - **Shadow Hearts II & III *(untested live)*:** Built-in hooks for live **Judgment Ring Callouts** (*Perfect!*, *Strike!*, *Miss!*) and **Relay Combo** baton passing; **SH1** supports manual `F6` pass-the-stick.
- **Resilient Paced Netcode:**
  - Background-threaded **Delta-LZ0** state compression (minimizes frame hitches during handoffs).
  - Paced in-flight UDP window (`~48-52 KB` cap; `~6 Mbps` direct / `~3.4 Mbps` relay) to help reduce residential router bufferbloat.
  - Automatic **Direct UDP hole-punching** with fallback to the public **NFG TurnSync Relay** (`137.131.24.235:47191`, or host your own via `tools/nfg_coop_relay/coop_relay.py`).
  - **Anti-Deadlock Safeguards:** Reliable `AuthorityAck` retries, 2.5s silent-peer auto-nudge watchdog, and **Host `F6 ×2` instant force-reclaim**.
  - **Isolated Co-op Campaigns & Shared Trophies:** Saves live under `games\<slug>\coop_saves\<campaign>\` with atomic memory card mirroring (kept separate from your solo saves), plus automatic partner trophy sharing.
  - **Toggleable `F10` 3-Mode Debug HUD & Live Telemetry:** Press `F10` anytime to cycle `Off -> Compact FPS -> Full Debug Overlay` (real-time FPS, CPU/RAM, frame-time graph, GPU/Audio/Co-op status, cached at 5 Hz for zero gameplay drag and frozen cleanly when `F1` is open; writes 1 Hz Co-op telemetry to `%TEMP%\nocturne_coop_live.txt`, deleted immediately when toggled OFF).

### 4-Layer Gameplay Mod Engine, Bundled Mods & Mod SDK
- **4-Layer Mod Architecture *(Beta)*:**
  - **Layer 1:** Per-mod virtual disc overrides (`files/` on PS2 & Koudelka), HD textures (`texture_packs/` + per-mod `textures/`), HD FMVs (`video_packs/` + per-mod `video/`), and Koudelka 3D `.glb` skinned models (`models/`).
  - **Layer 2:** Standard PCSX2-style `.pnach` hex RAM/code patches (`patches/`).
  - **Layer 3:** Embedded **Lua 5.4** script engine (`scripts/`) with semantic lifecycle hooks (`on_boot`, `on_game_ready`, `on_frame`, `on_battle_win`, `on_ring_result`, `on_ring_perfect`/`hit`/`miss`, `on_hotkey`, `on_setting_changed`), 2D Gothic HUD Canvas, persistent per-mod saves, and live **per-mod settings UI** (Launcher + `F1 -> [BETA] Gameplay Mods`).
  - **Layer 4:** Opt-in native C++ `.dll` Plugin SDK (`allow_native_plugins = 1`) via [`sdk/nocturne_mod_api.h`](../sdk/nocturne_mod_api.h).
- **Official Launcher Mod Catalog (`assets/mods/catalog.json`):** Currently ships **4 official mods** (3 Co-op-safe *Koudelka* mods + 1 PS2 trilogy mod) installable in 1 click from **Launcher -> Mods & Packs -> Catalog** *(requires Beta ON)*:
  - `KoudelkaModelSwap`: Optional drop-in high-poly `.glb` 3D character model swap template *(Koudelka, off by default)*
  - `NemetonLantern` (*Nocturne Item Glow Mod* v1.2.2): 3D pickup glow highlights (`*` hotkey toggle, *Koudelka*)
  - `NocturneDurabilityMod` (*Nocturne Durability Mod* v1.0.2): Live menu-selected & equipped weapon durability HUD + low-durability warnings (`8` hotkey toggle, *Koudelka*)
  - `Judgment Ring Assist` (`trilogy_judgment_ring_assist` v1.0.0): Optional Judgment Ring timing assist across the PS2 trilogy (*SH1 / Covenant / FTNW*)
  - *(Additional experimental/legacy mods in `assets/mods/`, including `DirectorsCutWarpQA`, `NemetonTracker`, `ChronicleUnleashed`, `CrimsonFlow`, `EclipseChallenge`, `PartyVitalsHUD`, and `NocturneQoL`, remain in the repo for manual install/import if desired.)*
- **Nocturne Mod Studio & SDK (`Launch Mod Studio.cmd`, dedicated [`mod-studio`](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/tree/mod-studio) branch):** 8-tab standalone desktop workbench (`Rules & Presets`, `Lua IDE & Settings`, `Memory Patches (.pnach)`, `Assets & Layers`, `RAM Map & C++ SDK`, `Conflicts & Dev Tools`, `Cheats Studio`, `PCSX2 .DDS Converter`) with `--mod-dev` auto hot-reload, `F9` manual reload, `F10` Live Modder Inspector, and 1-click `.nocturne-mod` export. See [`tools/mod_studio/README.md`](../tools/mod_studio/README.md).

### Judgment Ring Dojo, `F1` Quick Menu, Save States & 310 Trophies
- **Judgment Ring Dojo & Strict Ring Challenge:** Practice Judgment Ring timing right inside the Launcher's **Ring Dojo** across **6 modes** (`Standard`, `Tight`, `Blind`, `Fake`, `Gamble`, `Relay Combo`), and toggle **Live Ring HUD** or **Strict Ring Challenge** in-game for *Covenant* and *From the New World*.
- **`F1` Quick Menu (`Start+Select` or `Guide` on both PS1 & PS2):** Live Graphics, Audio (`Master`, `BGM/Core 0`, `SFX/Core 1`, `Chimes`, `Output Device`, `Audio Time-Stretch`), Controls & Co-op, Gameplay Mods, Save State browser (`160×112` thumbnails), Photo Mode (`F4`), and Trophy Gallery. Active controller chords are swallowed on *Koudelka* so `Start+Select` no longer triggers PS1 soft-reset.
- **310 Live Trophies Across the Émigré Collection:** **50** in *Koudelka*, **75** in *Shadow Hearts*, **110** in *Covenant*, and **75** in *From the New World*, with live unlock toasts, captured unlock screenshots, and a filterable Trophy Gallery.
- **Save States & Clean Screenshots (`F12`):** 10 Save State slots (`0 to 9`) on all 4 games (LZ4-compressed + Area Autosave on PS2; fast `PSXSTAT3` slots on Koudelka) plus lossless game-only PNG screenshots saved portably inside `games\<slug>\screenshots\`.

## Background

### How This Started & Why It Is Still Active Beta
This started as a personal learning and passion project built locally on a PC and put on GitHub so two brothers (**The NFG Bros: NfgOdin & NfgAnarchy**) could share code back and forth. Community interest picked up much faster than we expected. We tagged `v1.0.0` early simply because all four games booted and ran, not because they were finished or stress-tested start-to-finish. That was on us.

Right now, **every game and feature in this repo is Active Beta** and still needs real playthrough testing and stress testing. We are building this for the existing *Koudelka* and *Shadow Hearts* community, and we want Nocturne to be a solid, open hub for PC playthroughs, mods, and texture packs. Honest bug reports (`F1 -> Capture Bug Snapshot`), playthrough feedback, and community contributions are always welcome.

### What Nocturne Actually Is (Static Recompilation + Custom Runtime + Native Hooks)
- **NOT a PCSX2 or DuckStation wrapper.** Every line of the recompilers and hardware runtimes is open-source C++20 right here in this repo (NFG code under CC BY-NC-SA 4.0, upstream PS2 code under MIT; see [Credits and license](../README.md#credits-and-license)). Your own retail discs are statically recompiled locally on your PC into native Windows x86-64 modules (`games\<slug>\game.dll`). *(Mentions of PCSX2/DuckStation below refer only to optional importers for converting your existing memory cards or texture packs.)*
- **NOT a from-scratch C++ source decompilation rewrite** (like *Ship of Harkinian*). The games' original gameplay logic (battle math, AI, event scripts) stays statically recompiled inside your locally built `game.dll`. We pair that with native Windows hardware runtimes, modern GPU/audio backends, and clean-room native hooks (Hor+ widescreen, 16x AF, virtual disc overrides, `.glb` swaps, Co-op, trophies, and a 4-layer Mod Engine).
- **100% Legal BYOD Model:** Zero copyrighted game files, BIOS dumps, disc images, retail textures/audio/scripts, or prebuilt `game.dll` binaries are stored or distributed here.

### Clear Credit, Lineage & Why We Rebranded to NFG
- **PS1 / *Koudelka* (`NFG-PSXRecomp` + `NFG-PSXRuntime`):** Built **100% from scratch** inside this repository by The NFG Bros ([`recomp/nfg_psxrecomp/`](../recomp/nfg_psxrecomp/), [`nfg_psxruntime/`](../nfg_psxruntime/), aside from standard MIT/public-domain `cgltf` and `stb_image` single-file headers used only for optional `.glb` model swaps). It is **not** based on `RetroPortingToolKit/psxrecomp` or any external PS1 recompiler.
- **PS2 / *Shadow Hearts 1, Covenant, From the New World*:** Built on the MIT-licensed [`exoteric33/ps2-native-recomp`](https://github.com/exoteric33/ps2-native-recomp) foundation (`eerecomp`, `vurecomp`, `chdunpack`, and the core PS2 EE/IOP/VU/GS [`runtime/`](../runtime/)), then heavily extended by NFG for the Shadow Hearts trilogy (dynamic `MWo3`/`.CPX` overlays, Hor+ widescreen & HUD Pillar-Anchor, 2D field alignment, deinterlacing, analytical 16x AF, Post-FX, PAL 50 Hz, and multi-disc swap).
- **Launcher, Tooling, Co-op & Modding (100% NFG):** Native Win32/Direct2D Gothic Launcher, portable Setup Wizard, Quick Updater, unified PS1/PS2 `F1` Quick Menu, 10-language UI, 1-click Bug Reporter, **NFG TurnSync** Co-op netcode/relay ([`tools/nfg_coop_relay/`](../tools/nfg_coop_relay/)), Nocturne Mod Engine/SDK/Mod Studio, **NFG Disc Toolkit** ([`tools/nfg_disc_toolkit/`](../tools/nfg_disc_toolkit/)), **NFG TexConv** ([`tools/nfg_texconv.cpp`](../tools/nfg_texconv.cpp)), **NFG Memory Card Suite** ([`launcher/nfg_memcard_suite.cpp`](../launcher/nfg_memcard_suite.cpp)), and the clean-room *Covenant* Director's Cut Upgrader.
- **AI-Assisted Development:** AI coding tools are used alongside human coding/engineering to bridge PS1/PS2 hardware, shaders, and Win32 tooling. All source code is open and auditable (NFG code under CC BY-NC-SA 4.0, upstream PS2 code under MIT), shared freely for the community.

### Why We Rebranded to NFG
Earlier builds used generic names like `psxrecomp` and `engine\nocturne_*.exe`, which led outsiders to confuse our original code with external projects and blurred the line between upstream code and NFG work. Moving our original components under the **NFG** brand solves this cleanly:
1. **Zero confusion with outside projects:** Renaming our built-from-scratch PS1 stack to **`NFG-PSXRecomp`** (`recomp/nfg_psxrecomp/`) and **`NFG-PSXRuntime`** (`nfg_psxruntime/`) makes it unmistakable that it was written 100% inside this repository rather than forked from `RetroPortingToolKit/psxrecomp`.
2. **Clear boundary between upstream and NFG code:** Upstream `exoteric33/ps2-native-recomp` components (`eerecomp`, `vurecomp`, `chdunpack`, `ps2runtime`) keep their original names and full MIT credit, while NFG's original engines and utilities carry the `NFG` identity (`engine\nfg_psx.exe`, `engine\nfg_ps2.exe`, `NFG TexConv`, `NFG TurnSync`, `NFG Disc Toolkit`, `NFG Memory Card Suite`).
3. **Reusable, game-agnostic preservation tech:** Our PS1 recompiler/runtime, memory card suite, disc toolkit, texture converter, and TurnSync netcode are built as standalone, reusable tools rather than one-off hacks, with *Shadow Hearts: Nocturne* as the flagship collection powered by them.
4. **Zero rebrand disruption for existing players:** Quick Update migrates legacy `engine\nocturne_*.exe` files automatically, and `game.dll` C export symbols (`nocturne_psx_game_*`, `nocturne_ps2_game_*`) stayed unchanged so PS2 builds need no rebuilds and all saves stay 100% safe. (Koudelka's PGXP ABI v4 update, `kPsxGameAbiVersion = 4`, triggers an automatic one-time `koudelka\game.dll` rebuild on upgrade while keeping all saves, states, settings, and mods intact.)
