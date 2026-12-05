<div align="center">

# Shadow Hearts: Nocturne

## Nightly Edition (`nightly`)

**Open-Source C++20 Static Recompilation & Native Windows Runtime for *Koudelka* (PS1) and *Shadow Hearts* 1–3 (PS2) — Active Beta**

[![Branch: Nightly](https://img.shields.io/badge/Branch-nightly-9B1B30?style=for-the-badge)](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/tree/nightly)
[![Windows CI](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/actions/workflows/ci.yml/badge.svg)](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/actions/workflows/ci.yml)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20x64-0078D6?style=for-the-badge&logo=windows)](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/releases/download/v1.0.0/Nocturne-main-v1.0.0-Win.zip)
[![Release](https://img.shields.io/github/v/release/NfgOdin/Shadow-Hearts-Nocturne?style=for-the-badge&color=9B1B30&label=Latest%20Release)](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/releases/download/v1.0.0/Nocturne-main-v1.0.0-Win.zip)
[![License: CC BY-NC-SA 4.0](https://img.shields.io/badge/License-CC%20BY--NC--SA%204.0-C8A45D?style=for-the-badge)](LICENSE)
[![Reddit: r/ShadowHeartsNocturne](https://img.shields.io/badge/Reddit-r%2FShadowHeartsNocturne-FF4500?style=for-the-badge&logo=reddit&logoColor=white)](https://www.reddit.com/r/ShadowHeartsNocturne/)
[![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/2822-koudelka/)

<br>

[![Download Latest Release (Nocturne-main-v1.0.0-Win.zip)](https://img.shields.io/badge/DOWNLOAD%20LATEST%20RELEASE-Nocturne--main--v1.0.0--Win.zip-9B1B30?style=for-the-badge&logo=windows&logoColor=white)](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/releases/download/v1.0.0/Nocturne-main-v1.0.0-Win.zip)

<sub><b>Portable Download:</b> Unzip anywhere and run <code>Shadow Hearts Nocturne.exe</code> — the built-in setup walkthrough handles local disc unpacking and <code>game.dll</code> compilation (you do not need to download the background <code>engine-*</code> updater releases).</sub>

<br>

*Built with C++20 static recompilation ([`recomp/nfg_psxrecomp/`](recomp/nfg_psxrecomp/) `NFG-PSXRecomp` + `eerecomp` / `vurecomp`) and native PS1/PS2 runtimes ([`nfg_psxruntime/`](nfg_psxruntime/) `NFG-PSXRuntime` + extended [`runtime/`](runtime/)). Each game's retail executable is statically recompiled locally on your PC into a native `game.dll`.*

[**Plain Truth & Honest Status**](#plain-truth-up-front-what-this-is--where-it-actually-stands) · [**Nocturne vs. Emulation vs. Console**](#honest-comparison-nocturne-vs-emulation-vs-original-console) · [**Playability Tracker**](PLAYABILITY.md) · [**Quick Start**](#quick-start-5-minutes-to-play) · [**What's New vs. v1.0.0**](#whats-new-in-nightly-vs-main) · [**Stable (`main`)**](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/tree/main) · [**Credits**](#-credits-notable-mentions--how-to-get-featured) · [**Reddit (`r/ShadowHeartsNocturne`)**](https://www.reddit.com/r/ShadowHeartsNocturne/) · [**FAQ**](#troubleshooting--faq)

</div>

---

## Plain Truth Up Front (What This Is & Where It Actually Stands)

Before downloading, auditing, or judging this repository, here is the honest story:

### 1. How This Started & Why It Is Still Active Beta
This started as a personal learning and passion project built locally on a PC and put on GitHub so two brothers (**The NFG Bros: NfgOdin & NfgAnarchy**) could share code back and forth. Community interest picked up much faster than we expected. We tagged `v1.0.0` early simply because all four games booted and ran, not because they were finished or stress-tested start-to-finish. That was on us.

Right now, **every game and feature in this repo is Active Beta** and still needs real playthrough testing and stress testing. We are building this for the existing *Koudelka* and *Shadow Hearts* community, and we want Nocturne to be a solid, open hub for PC playthroughs, mods, and texture packs. Honest bug reports (`F1 -> Capture Bug Snapshot`), playthrough feedback, and community contributions are always welcome.

### 2. What Nocturne Actually Is (Static Recompilation + Custom Runtime + Native Hooks)
- **NOT a PCSX2 or DuckStation wrapper.** Every line of the recompilers and hardware runtimes is open-source C++20 right here in this repo (NFG code under CC BY-NC-SA 4.0, upstream PS2 code under MIT; see [Credits & License](#credits--license)). Your own retail discs are statically recompiled locally on your PC into native Windows x86-64 modules (`games\<slug>\game.dll`). *(Mentions of PCSX2/DuckStation below refer only to optional importers for converting your existing memory cards or texture packs.)*
- **NOT a from-scratch C++ source decompilation rewrite** (like *Ship of Harkinian*). The games' original gameplay logic (battle math, AI, event scripts) stays statically recompiled inside your locally built `game.dll`. We pair that with native Windows hardware runtimes, modern GPU/audio backends, and clean-room native hooks (Hor+ widescreen, 16x AF, virtual disc overrides, `.glb` swaps, Co-op, trophies, and a 4-layer Mod Engine).
- **100% Legal BYOD Model:** Zero copyrighted game files, BIOS dumps, disc images, retail textures/audio/scripts, or prebuilt `game.dll` binaries are stored or distributed here.

### 3. Clear Credit, Lineage & Why We Rebranded to NFG
- **PS1 / *Koudelka* (`NFG-PSXRecomp` + `NFG-PSXRuntime`):** Built **100% from scratch** inside this repository by The NFG Bros ([`recomp/nfg_psxrecomp/`](recomp/nfg_psxrecomp/), [`nfg_psxruntime/`](nfg_psxruntime/), aside from standard MIT/public-domain `cgltf` and `stb_image` single-file headers used only for optional `.glb` model swaps). It is **not** based on `RetroPortingToolKit/psxrecomp` or any external PS1 recompiler.
- **PS2 / *Shadow Hearts 1, Covenant, From the New World*:** Built on the MIT-licensed [`exoteric33/ps2-native-recomp`](https://github.com/exoteric33/ps2-native-recomp) foundation (`eerecomp`, `vurecomp`, `chdunpack`, and the core PS2 EE/IOP/VU/GS [`runtime/`](runtime/)), then heavily extended by NFG for the Shadow Hearts trilogy (dynamic `MWo3`/`.CPX` overlays, Hor+ widescreen & HUD Pillar-Anchor, 2D field alignment, deinterlacing, analytical 16x AF, Post-FX, PAL 50 Hz, and multi-disc swap).
- **Launcher, Tooling, Co-op & Modding (100% NFG):** Native Win32/Direct2D Gothic Launcher, portable Setup Wizard, Quick Updater, unified PS1/PS2 `F1` Quick Menu, 10-language UI, 1-click Bug Reporter, **NFG TurnSync** Co-op netcode/relay ([`tools/nfg_coop_relay/`](tools/nfg_coop_relay/)), Nocturne Mod Engine/SDK/Mod Studio, **NFG Disc Toolkit** ([`tools/nfg_disc_toolkit/`](tools/nfg_disc_toolkit/)), **NFG TexConv** ([`tools/nfg_texconv.cpp`](tools/nfg_texconv.cpp)), **NFG Memory Card Suite** ([`launcher/nfg_memcard_suite.cpp`](launcher/nfg_memcard_suite.cpp)), and the clean-room *Covenant* Director's Cut Upgrader.
- **AI-Assisted Development:** AI coding tools are used alongside human coding/engineering to bridge PS1/PS2 hardware, shaders, and Win32 tooling. All source code is open and auditable (NFG code under CC BY-NC-SA 4.0, upstream PS2 code under MIT), shared freely for the community.

#### Why We Rebranded to NFG
Earlier builds used generic names like `psxrecomp` and `engine\nocturne_*.exe`, which led outsiders to confuse our original code with external projects and blurred the line between upstream code and NFG work. Moving our original components under the **NFG** brand solves this cleanly:
1. **Zero confusion with outside projects:** Renaming our built-from-scratch PS1 stack to **`NFG-PSXRecomp`** (`recomp/nfg_psxrecomp/`) and **`NFG-PSXRuntime`** (`nfg_psxruntime/`) makes it unmistakable that it was written 100% inside this repository rather than forked from `RetroPortingToolKit/psxrecomp`.
2. **Clear boundary between upstream and NFG code:** Upstream `exoteric33/ps2-native-recomp` components (`eerecomp`, `vurecomp`, `chdunpack`, `ps2runtime`) keep their original names and full MIT credit, while NFG's original engines and utilities carry the `NFG` identity (`engine\nfg_psx.exe`, `engine\nfg_ps2.exe`, `NFG TexConv`, `NFG TurnSync`, `NFG Disc Toolkit`, `NFG Memory Card Suite`).
3. **Reusable, game-agnostic preservation tech:** Our PS1 recompiler/runtime, memory card suite, disc toolkit, texture converter, and TurnSync netcode are built as standalone, reusable tools rather than one-off hacks, with *Shadow Hearts: Nocturne* as the flagship collection powered by them.
4. **Zero rebrand disruption for existing players:** Quick Update migrates legacy `engine\nocturne_*.exe` files automatically, and `game.dll` C export symbols (`nocturne_psx_game_*`, `nocturne_ps2_game_*`) stayed unchanged so PS2 builds need no rebuilds and all saves stay 100% safe. (Koudelka's PGXP ABI v4 update, `kPsxGameAbiVersion = 4`, triggers an automatic one-time `koudelka\game.dll` rebuild on upgrade while keeping all saves, states, settings, and mods intact.)

### 4. Target Platform & Honest Playability Status
- **Target Platform:** Windows 10/11 64-bit desktops and laptops (AMD, Intel, NVIDIA). Linux / Steam Deck and handheld PCs are **not tested or officially supported yet**.
- **Active Beta (0 / 26 milestones signed off in [`PLAYABILITY.md`](PLAYABILITY.md)):** All 4 games have been played by the maintainers up to the first battle (some further), but none are certified "100% bug-free start-to-finish" yet. Current priority is strictly **start-to-finish playability, visual/audio accuracy, and stability**. All experimental extras (Co-op, Mod Engine, HD Packs, PGXP, HDR, heavy Post-FX, 60 FPS, Cheats, Soul Tarot, `.glb` swaps) are **disabled and hidden by default** behind the opt-in `Experimental / Beta Features` toggle.

> [!NOTE]
> **Upgrading from v1.0.0 / Older Builds (Seamless Quick Update Supported):** Engine executables were rebranded under the NFG prefix (`engine\nfg_psx.exe`, `engine\nfg_ps2.exe`, `engine\nfg_texconv.exe`). Existing `v1.0.0` and `nightly` players can use **Launcher -> Updates (bottom-left `↻` icon) -> Quick Update** directly with no manual GitHub re-download required. The new Launcher automatically migrates and cleans up legacy `engine\nocturne_*.exe` filenames on relaunch, and **all saves, memory cards, save states, settings, mods, and compiled `game.dll` files stay 100% safe.**

| Title | Platform | Current Honest Status | What We Need Most |
|---|---|---|---|
| **Koudelka** | PS1 (4 discs, NTSC-U / PAL 50 Hz / NTSC-J*) | **Active Beta** — boots, plays, 4-disc swap, D3D11/SW GPU with 16× 3D AF, automatic PAL 50 Hz timing, SPU1/XA audio working; ongoing visual/PGXP & late-game polish | Full start-to-finish playthrough reports & edge-case bug snapshots (`F1`) |
| **Shadow Hearts** | PS2 (NTSC-U / PAL / NTSC-J*) | **Active Beta** — boots, plays, Hor+ widescreen, 2D field alignment & deinterlacing fixes; needs full playthrough verification | Late-game & cutscene/battle regression testing |
| **Shadow Hearts: Covenant** | PS2 (2 discs, NTSC-U / PAL / NTSC-J*) | **Active Beta** — boots, plays, dynamic `MWo3` overlays, 2-disc swap, analytical 16× 3D AF; optional DC upgrader & `[BETA]` 60 FPS are experimental | Full Disc 1 → Disc 2 playthrough verification |
| **Shadow Hearts: From the New World** | PS2 (NTSC-U / PAL / NTSC-J*) | **Active Beta** — boots, plays, dynamic `.CPX` overlays, `[BETA]` 60 FPS hook; least playtested of the four | End-to-end playthrough testing & bug reports |

<sub>*NTSC-J (Japanese) & fan-translated discs are detected by the Setup Wizard/scanner (including native 2-disc JP *Covenant: Director's Cut* where both discs carry `SLPS_732.14` and are distinguished by ISO9660 PVD marker `'0'`/`'1'`). SH2 and SH3 PAL/JP builds include dynamic Hor+ widescreen and signature-scanned achievement support, while unverified NTSC-U RAM-address hooks and 60 FPS stay safely dormant on PAL/JP/relocated builds. JP and fan-translated playthroughs have not been playtested start-to-finish by the maintainers yet.*</sub>

See [**`PLAYABILITY.md`**](PLAYABILITY.md) for the milestone-by-milestone start-to-finish verification checklist across all 4 games.

> [!IMPORTANT]
> **Legal Notice — Bring Your Own Discs (BYOD):**
> This repository and its releases contain **ZERO** copyrighted game code, Sony BIOS files, disc images, extracted binaries, overlays, textures, audio, or saves. You must supply your own legally dumped retail disc images (`.iso`, `.chd`, `.cso`, or `.bin`/`.cue`). Each game's code is statically recompiled **locally on your own PC** into `games\<slug>\game.dll`.

> [!NOTE]
> **Artwork Policy — Zero Bundled AI Art:**
> The Launcher ships with **zero bundled AI artwork and zero copyrighted retail art** — game tiles, flags, and optional tarot cards default to procedural Direct2D vector art (with support for your own custom covers). Human artists are always welcome to contribute original art via PR/Issues with full credit.
>
> The only bundled AI-generated media are the three Soul Tarot result sounds (`assets/cards/music/win.mp3`, `lose.mp3`, `draw.mp3`), made by NfgOdin with Suno on a paid Pro plan that covers redistribution (see [`assets/cards/music/README.txt`](assets/cards/music/README.txt)).

---

## Honest Comparison: Nocturne vs. Emulation vs. Original Console

People rightly ask why they should use **Shadow Hearts: Nocturne** over mature emulators like **PCSX2** / **DuckStation** or real **PS1 / PS2 hardware**. Here is the completely honest breakdown of what each does best right now:

| Area | Shadow Hearts: Nocturne (`nightly`) | Emulators (PCSX2 / DuckStation) | Original PS1 / PS2 Console (+ CRT) |
|---|---|---|---|
| **Maturity & Playthrough Proof** | Active Beta (`0/26` milestones signed off in [`PLAYABILITY.md`](PLAYABILITY.md); all 4 games played to the first battle) | **Winner:** 15 to 20+ years of full playthrough verification | **Winner:** Ground-truth retail reference |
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

---

<a id="whats-new-in-nightly-vs-main"></a>
<details>
<summary><b>What's New Since v1.0.0 (<code>nightly</code> vs. <code>v1.0.0</code> / <code>main</code>) - Click to expand changelog</b></summary>

> `nightly` is the pre-release integration branch for community playtesting before promotion to [`main`](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/tree/main). Opt in via **Launcher -> Updates (bottom-left `↻` icon) -> Channel: Nightly -> Quick Update**.

- **Koudelka Fixes, Auto HDR & `[BETA]` Texture Dumping:** PGXP no longer opens holes in small meshes (the background showing through Koudelka's face): each screen corner gets one position per frame, and polygons of 6 native pixels or less keep whole-pixel corners. Some of Koudelka's character models also have tiny gaps between triangles that the PS1 never shows at native resolution but that show as see-through spots when upscaled; new `[BETA]` **Seam Fill (Upscaled Models)** (`F1 -> Settings -> Graphics`, or **Launcher -> Settings -> Graphics**) grows small opaque triangles by 0.35 native pixels to cover them (Direct3D 11 above `1x` only; it closes the straight-on face gap fully and most of the sideways one). **HDR Peak Brightness** and **HDR Paper White (UI)** now default to **Auto** (your display's reported peak and the Windows SDR content brightness slider), Native HDR no longer rebuilds its swapchain every frame after a refused HDR switch, and Windows HDR toggles are picked up live. Turning Experimental / Beta off now really stops Koudelka's mods, cheats, and `.glb` model swap. New `[BETA]` **Dump Textures (GPU)** (`F1 -> Settings -> [BETA] HD Packs`, or **Runtime GPU Texture Dumping** in **Launcher -> Mods & Packs -> [BETA] HD Packs & Mods**) saves static textures to `games\koudelka\dumps\textures\` as groundwork for Koudelka HD packs (loading packs back in is not done yet).
- **PS2 Pacing & Profiler Fixes:** `[BETA]` **Turbo Load Screens** only lifts the frame cap during sustained disc loading (FTNW's in-game streaming no longer speeds up gameplay), the `F10` Full HUD caches its panel backgrounds instead of redrawing them 5 times a second, `F10` labels FSR as whole-screen when it is applied outside FMVs and shows a **POWER-SAVE: 15 FPS (window not focused)** bottleneck row, and the build stamp is read at build time so it no longer shows a stale commit.
- **Standalone `[BETA]` Hardware PS2 GS Renderer (NFG-HWGS):** Added opt-in hardware PS2 GS rasterization (`NFG_HWGS=1` + `NFG_HWGS_TAKEOVER=1`, default `OFF`) with `1x` / `4x MSAA` support, automatic VRAM load/store synchronization preserving `PSMCT24` upper bits, direct display output, multi-setup batch splitting, 36 lazy blend/depth pipelines, clean `gs.wgsl` fallback for unsupported passes, live `F10` profiler telemetry, and full Launcher + `F1` Quick Menu controls under **Experimental / Beta Mode**.
- **Separated Global vs Per-Game Launcher Settings:** The bottom-left `⚙` gear button now opens **Launcher Settings** consistently everywhere (Chronicle Hub and all 4 Game Pages), while each Game Page now has its own dedicated **`⚙ Game Settings`** button and clickable renderer/scale status pill right in the Hero Action Bar.
- **Expanded `F1` Bug Snapshot Diagnostics & Upgraded `F10` Live Profiler (`Off / Compact / Full`):** Added full `PS2 GPU / GS Internals` (renderer path, scale limits, `gs.wgsl` per-pipeline dispatches), `NFG-HWGS Diagnostics` (routing %, fallback breakdown, sync loads/stores/displays, `TargetPool` VRAM estimate), active graphics flags & env overrides, Windows process memory stats, and a collapsible 30-line engine log tail to `F1 -> Capture Bug Snapshot`, alongside live `NFG-HWGS` telemetry in `F10`. Expanded the frame-time graph to 180 frames (3 seconds at 60 FPS) with live jitter (`p99 - avg`) and a 10-second hitch counter (`>25 ms`), color-coded **Bottleneck** readout (`PACED`, `CPU-BOUND`, `GPU-BOUND`, `TURBO`), live Windows DXGI VRAM usage (`Used / Budget MB`), PS2 window/audio wait + VU1 interpreter + frame-latency telemetry, full PS2 Post-FX status tags (`SSAA`, `CAS`, `SSGI`, `Filmic`, `[Half-Res]`), and Koudelka live effective R3000A MHz, AOT hit %, Flip+Tear status, and `.glb` Model Swap status.
- **Multi-Pass Half-Res PS2 Post-FX (`blit.wgsl` + `gpu.cpp`):** Moved PS2 HDR Bloom to a 5-pass half/quarter/eighth-resolution dual-filter Kawase pyramid (`RGBA16Float`) and SSAO/SSGI to a 2-pass half-resolution depth-aware bilateral pipeline with automatic 1-pass fallback, cutting 1440p/4K GPU cost with cleaner glow and AO.
- **NFG Engine Rebrand, Non-Destructive `dc_pack/` & Native 2-Disc JP Director's Cut:** Formally rebranded original NFG components (`NFG-PSXRecomp`, `NFG-PSXRuntime`, `engine\nfg_psx.exe`, `engine\nfg_ps2.exe`, `engine\nfg_texconv.exe`, `NFG TexConv`, `NFG TurnSync`, `NFG Disc Toolkit`, `NFG Memory Card Suite`) with automatic Quick Update migration from legacy `nocturne_*.exe` names. Upgraded *Covenant* Director's Cut to `dc_pack_v2` (non-destructive `games\sh2-covenant\dc_pack\` virtual mount + dual-CRC `FIELD.BIN` in `game.dll` + 1-click instant Regular / UnDub switching with zero rebuilds; Setup packs both editions automatically). Added ISO9660 PVD `'0'`/`'1'` detection for native 2-disc `SLPS_732.14` installs and centered Launcher titlebar build badges.
- **Modular `.nctp` Card Art Packs & Harmonic UI Chimes:** Added `.nctp` / `.zip` / folder Card Art Pack support (`launcher/nfg_card_packs.*`, `launcher/launcher_card_packs_modal.cpp`) with 5:8 Tarot resolution validation, artist credits, and a 1-click `.nctp` pack builder, plus shared lock-free 48 kHz UI chimes (`host/ui_chimes.hpp`).
- **1-Click Bug Reporter (`F1 -> Capture Bug Snapshot` & Launcher Bug Icon):** Captures hardware, disc serials, active settings, clean screenshot, and privacy-scrubbed logs (`<USER>` redacted; zero ROMs or saves) into `bug_reports\*.md` + `.png`, **copies the Markdown report straight to your clipboard**, and pops up an in-menu confirmation card with **1-click Open `bug_reports` Folder & Open GitHub Bug Form** buttons.
- **Experimental / Beta Safe-Mode Gate (`OFF` by default):** Keeps un-greenlit graphics (PGXP, Seam Fill, Native scRGB HDR, Real-Time FMV Enhancer, heavy Post-FX, `[BETA]` 60 FPS Gameplay), HD Packs, Cheats, Turbo/Ring Auto-Pause, Co-op, and Gameplay Mods hidden and forced `OFF` until explicitly opted into.
- **Crisp PC Filtering Defaults & Original Hardware Preset (#21):** Greenlit **Forced Bilinear 3D** + real analytical `16×` 3D Anisotropic Filtering across all 4 games (PS2 `gs.wgsl` + Koudelka D3D11, including fixed HD-pack AF math), **Original Hardware** & **Reset Defaults** presets, **200% Master Volume Boost**, and **4:3 DAR** preservation for upscaled HD FMVs (`hd_fmv` defaults to `OFF`).
- **Ultrawide, Deinterlacing, Battle Transitions & Save-State Fixes (#20, #22, #28, #30):** Fixed SH1 2D field-room pillarboxing even with default `hud_anchor = Off`, fixed SH2 ultrawide `PSMT8H`/`PSMT4HL`/`PSMT4HH` flickering text & pillar-anchored `SCISSOR` bounds, fixed SH1 8K 2D water seams & save-state deinterlace sync, fixed Koudelka battle transitions (tile-accurate 15-bit RTT + `CopyVram` STP bit 15) & automatic PAL 50 Hz timing (`SLES-02897`–`32901`), unified PS1/PS2 `F1` Quick Menu, and added custom Quick Save/Load hotkey capture.
- **PAL + NTSC-J Region Support & Optional `xdelta3` Patcher (#28, #29):** Recognizes NTSC-U, PAL, and Japanese (`SLPS`/`SLPM`, including standalone JP SH2 Director's Cut & fan-translated ISOs) serials across all 4 games with automatic 50 Hz PAL timing (`--ntsc` override), dynamic `MWo3`/`.CPX` overlays, and `--patch` / `--patch1` / `--patch2` `xdelta3` patching.
- **Hardened Quick Updater & NFG Memory Card Suite (#31):** Fixed the `df28933` Quick Update `'short'` error, added docs-only prebuilt release matching, zero double-download ABI handoff, a 1-click **Console Updater** fallback button in the Quick Update error dialog, 7-second memory card recovery boot toasts, and a 1-click **Open Backups** shortcut in Launcher -> Saves.
- **Optional Beta Tooling (#5, #25, #26, #27):** Fixed `.DDS` PCSX2 converter (`nfg_texconv`) filename sizing & `DDSD_PITCH` decoding (#25), `[BETA]` FMV-safe **60 FPS Gameplay** for *From the New World* & *Covenant* (#27), Koudelka SDR-safe **Native scRGB HDR** (#5), drop-in `.pnach` / GameShark `.txt` cheat engine (#26), **10-language** UI localization (`assets/lang/`, 1,190 keys), NFG TurnSync Co-op netcode updates, and 8-tab Nocturne Mod Studio (`Launch Mod Studio.cmd`).

</details>

---

## Quick Navigation (Table of Contents)

- [Honest Comparison: Nocturne vs. Emulation vs. Original Console](#honest-comparison-nocturne-vs-emulation-vs-original-console)
- [✨ What's New Since v1.0.0 (Nightly vs. `v1.0.0` / `main`)](#whats-new-in-nightly-vs-main)
- [Supported Collection Titles](#supported-collection-titles)
- [How It Works (Shared Engine + `game.dll` Fast Updates)](#how-it-works-shared-engine--gamedll-fast-updates)
- [Highlights & Feature Showcase](#highlights--feature-showcase)
  - [🏰 Soul Chronicle Hub, Localization, Grimoire Archives & Card Album](#-soul-chronicle-hub-localization-grimoire-archives--card-album)
  - [🕯 Koudelka (PS1) Native Engine, Visual Remaster & `.glb` 3D Model Swaps](#-koudelka-ps1-native-engine-visual-remaster--glb-3d-model-swaps)
  - [🎨 Shadow Hearts I / II / III (PS2) Native Engine, True Hor+ & Wave G Post-FX](#-shadow-hearts-i--ii--iii-ps2-native-engine-true-hor--wave-g-post-fx)
  - [⚔ Shadow Hearts: Covenant: Clean-Room Non-Destructive `dc_pack/` Director's Cut *(Beta)*](#-shadow-hearts-covenant-clean-room-non-destructive-dc_pack-directors-cut-beta)
  - [👥 NFG TurnSync: Online & LAN Turn-Authority Co-op Multiplayer *(Beta)*](#-nfg-turnsync-online--lan-turn-authority-co-op-multiplayer-beta)
  - [🧩 4-Layer Gameplay Mod Engine, Bundled Mods & Mod SDK](#-4-layer-gameplay-mod-engine-bundled-mods--mod-sdk)
  - [🎯 Judgment Ring Dojo, `F1` Quick Menu, Save States & 310 Trophies](#-judgment-ring-dojo-f1-quick-menu-save-states--310-trophies)
- [System Requirements](#system-requirements)
- [Quick Start (5 Minutes to Play)](#quick-start-5-minutes-to-play)
- [Complete Step-by-Step Tutorials](#complete-step-by-step-tutorials)
  - [1. Fresh Install Walkthrough (No Git or Visual Studio Required)](#tutorial-install)
  - [2. Preparing & Verifying Your Disc Images](#tutorial-discs)
  - [3. Updating (Quick Updates & Stable vs. Nightly)](#tutorial-updating)
  - [4. Direct Launch & Steam Shortcuts (`--play`)](#tutorial-direct-launch)
  - [5. Shadow Hearts: Covenant — Director's Cut Permanent Upgrader (Regular & UnDub)](#tutorial-directors-cut)
  - [6. Koudelka — High-Poly `.glb` 3D Skinned Model Swaps](#tutorial-model-swap)
  - [7. HD Texture Packs, Offline `.PKB` Extraction & AI 4× Upscaling](#tutorial-hd-textures)
  - [8. HD FMV Packs & AI Video Upscaling](#tutorial-hd-fmvs)
  - [9. Gameplay Mods, Bundled Catalog & Nocturne Mod Studio & SDK](#tutorial-mods)
  - [10. Online & LAN Turn-Authority Co-op Multiplayer *(Beta)*](#tutorial-coop)
  - [11. Save Management, Memory Cards, Save States & Backups](#tutorial-saves)
  - [12. Baking Captured VU1/VU0 Vector Microprograms](#tutorial-vu1)
  - [13. Controls, Gamepad Setup & Full Keyboard Shortcuts](#tutorial-controls)
- [Troubleshooting & FAQ](#troubleshooting--faq)
- [Folder Layout Reference](#folder-layout-reference)
- [Building & Testing From Source (Developers)](#building--testing-from-source-developers)
- [Credits & License](#credits--license)

---

## Supported Collection Titles

> All 4 games run at **locked native 60 Hz output** (*Shadow Hearts 1* runs at **60 FPS stock**; *Covenant* and *From the New World* use 30 FPS original gameplay timing unless `[BETA]` 60 FPS is enabled, which *Koudelka* does not have, with PS2 PAL discs auto-detecting **50 Hz**, overridable via `--ntsc`) for accurate timing, audio, and cutscenes, with on-demand **Turbo Fast-Forward** (`Tab` hold / `F3` toggle / gamepad `L3` toggle & `R3` hold). Expect Beta quirks and please report issues you discover!

| # | Chronicle | Platform & Supported Serial(s) | Discs | Local Game Module | Key Features & Enhancements *(Active Beta)* |
|---|---|---|---|---|---|
| **0** | **Koudelka** *(1898)* | PS1 NTSC-U `SLUS-01051` / `01100` / `01101` / `01102` · PAL 50 Hz `SLES-02897`–`32901` · NTSC-J `SLPS-02460`–`02463` *(PAL/JP overlays WIP)* | 4 | `games\koudelka\game.dll` | Native R3000A + GTE static recomp (`NFG-PSXRecomp` / `NFG-PSXRuntime`), D3D11 Hardware GPU (`1x`-`8x`) & CPU Software (`1x`-`4x`), Automatic PAL 50 Hz pacing, **16x 3D Anisotropic + Sharp-3D Filtering**, PGXP Subpixel + Persp UV *(Beta)*, Seam Fill for upscaled models *(Beta)*, Native scRGB HDR with Auto Peak / Paper White *(Beta)*, `[BETA]` GPU Texture Dumping, 5 Visual Presets (FXAA, Gothic Bloom, Vignette, AMD CAS, AMD FSR 1.0, Candlelight, 24-bit De-Dither), **Layer 1d `.glb` 3D Skinned Model Swaps**, SPU1 Hardware Reverb + 4-tap ADPCM, **50-Trophy Gallery**, Collectible Card drops & `[Square]` NPC Duels, `PSXSTAT3` save states, 4-disc auto-swap, **NFG TurnSync Online/LAN Co-op (2P live-tested, 3P option untested, Beta)** |
| **I** | **Shadow Hearts** *(1913)* | PS2 NTSC-U `SLUS-20347` · PAL `SLES-50677` / `50822` · NTSC-J `SLPS-25041` / `73418` *(+ `--patch` xdelta3)* | 1 | `games\sh1\game.dll` | Native AOT static recomp (stock **60 FPS**), Auto-PAL 50 Hz (`--ntsc`), True Hor+ Widescreen (`16:10` / `16:9` / `21:9` / `32:9` / `Auto`) with 1:1 2D field alignment protection, Forced Bilinear 3D + 16× 3D AF, low-latency Judgment Ring pipeline, **75-Trophy Gallery**, Area Autosave + LZ4 Save States, Offline `.PKB` Texture (`~1,000+` PNGs) & FMV (`19` cutscenes) Extractor, 1-Click VU1 Baker, Co-op *(up to 4P, Beta, untested)* |
| **II** | **Shadow Hearts: Covenant** *(1915)* | PS2 NTSC-U `SLUS-21041` (D1) / `SLUS-21044` (D2) · PAL `SLES-82030`/`82031` · NTSC-J `SLPS-25334`/`25335` & DC `SLPS-73214` (D1+D2 via PVD), `SLPS-73215`, `SLPM-73214`/`73215`/`65888` *(+ `--patch1`/`--patch2` xdelta3)* | 2 | `games\sh2-covenant\game.dll` | Native AOT static recomp (dynamic `MWo3` overlays), Auto-PAL 50 Hz, Disc 1 <-> Disc 2 auto-swap with NTFS hardlink deduplication, **Clean-Room Non-Destructive `dc_pack/` Director's Cut Upgrader (Instant Regular / UnDub switch + English `.MSC` translation engine)**, True Hor+ Widescreen + HUD Pillar-Anchor, `[BETA]` 60 FPS Gameplay, Live Ring HUD & Strict Ring Mode, **110-Trophy Gallery**, Area Autosave + LZ4 Save States, Offline `.PKB` Extractor (~5,650 PNGs + 40 FMVs), Co-op *(up to 4P, Beta, untested)* |
| **III** | **Shadow Hearts: From the New World** *(1929)* | PS2 NTSC-U `SLUS-21326` · PAL `SLES-54711` · NTSC-J `SLPM-66070`/`66071` *(+ `--patch` xdelta3)* | 1 | `games\sh3-ftnw\game.dll` | Native AOT static recomp (dynamic `.CPX` overlays), Auto-PAL 50 Hz, True Hor+ Widescreen + HUD Pillar-Anchor, `[BETA]` 60 FPS Gameplay, Live Ring HUD & Strict Ring Mode, **75-Trophy Gallery**, Area Autosave + LZ4 Save States, Offline `.PKB` Texture & FMV Extractor, `1×`–`12×` Launcher / custom internal scale + Depth Post-FX, Co-op *(up to 4P, Beta, untested)* |

---

## How It Works (Shared Engine + `game.dll` Fast Updates)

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

---

## Highlights & Feature Showcase

### 🏰 Soul Chronicle Hub, Localization, Grimoire Archives & Card Album
<!-- Screenshot slot: Launcher Home / Grimoire Library / Card Album -->
- **Émigré Collection Hub (`Shadow Hearts Nocturne.exe`):** Vertical Soul Chronicle timeline rail + Game Hubs for Mouse, Keyboard, and XInput/WinMM Gamepad navigation across all 4 chronicles (*Koudelka 1898*, *Shadow Hearts 1913*, *Covenant 1915*, *From the New World 1929*) with era-specific palettes, animated Judgment Ring crests, a **Cover Art Customization Bar** on each game's Home Hub (`.png`/`.jpg`/`.webp` picker with automatic backup, **Image Art / Gothic Crest** toggle, and **Restore Default Cover**), live trophy/save summaries, playtime tracking, window maximize/resize with saved geometry, a 48-bitmap LRU VRAM cache, and unfocused idle power-saving.
- **Dynamic UTF-8 UI Localization (`assets/lang/`):** Bundled **10 languages** — **English**, **Spanish**, **Italian**, **French**, **German**, **Brazilian Portuguese**, **Japanese**, **Russian**, **Korean**, and **Simplified Chinese** — switchable live from the Launcher titlebar (**Flag** button, plus a `...` folder shortcut) and synced automatically to the in-game `F1` Quick Menu & Trophy Toasts (see [`docs/LOCALIZATION.md`](docs/LOCALIZATION.md) to polish or contribute new languages).
- **1890s Grimoire Archives & Lore Library:** Shelve your own Manga, Strategy Guides, Novels & Lore, or Custom books inside `library\` (and per-game Manuals on each game's Home Hub), browse with animated book/page-flip effects and silk ribbon bookmarks, toggle **Hide Unshelved**, and read directly in the built-in **PDF & CBZ Reader**.
- **Soul Tarot Card Game & Judgment Ring Duel *(Beta — opt-in)*:** Features **602 canonical cards** across the Émigré Collection (69 *Koudelka*, 150 *SH1*, 235 *Covenant*, 148 *FTNW* — main characters, NPCs, beasts/bosses, and **12 Crest Spells**, rendered with 100% procedural gothic tarot art by default + custom card-art pack support), Essence Tarot Draw, a 3D-tilt Card Inspector, a playable 20-card deck **Judgment Ring Duel** minigame inside the Launcher, in-game **`[Square]` NPC Card Duels**, and automatic battle-victory & trophy-unlock card drops across **all 4 games** (gated behind **Experimental / Beta Features**).
- **Built-In Hub Tools:** Quick Updater (`Updates` bottom-left `↻` icon for Stable `main` / Nightly `nightly` / Dev), Maintenance & Disc Health tools in **Settings -> Advanced & Maintenance**, and **Mods & Packs** *(shown when Experimental / Beta Features is ON)* for HD Texture/FMV Packs, the GitHub Mod Catalog, offline `.PKB` extraction & AI upscaling, Director's Cut audio switching, save bundle export, and screenshot lightbox.

### 🕯 Koudelka (PS1) Native Engine, Visual Remaster & `.glb` 3D Model Swaps
<!-- Screenshot slot: Koudelka D3D11 HD + Visual Remaster / .glb Model Swap -->
- **D3D11 Hardware GPU (`1×`–`8×`) + Software CPU (`1×`–`4×`) + PGXP:** Hardware rasterizer with draw-state caching, D3D11 device-lost recovery, **PGXP Subpixel Vertex Precision + Perspective-Correct UVs** (greatly reduces PS1 polygon wobble and texture warping, with polygon-wide consistency and 2D HUD bleed protection; tiny polygons of 6 native pixels or less keep the original whole-pixel corners so small meshes like faces stay closed), Nearest / Bilinear / Sharp-Bilinear 3D filtering, and DXGI `ALLOW_TEARING` VSync-Off support.
- **Visual Remaster Pack (Live in `F1 -> Settings -> Graphics` & `Post-FX`):** Real-time **FXAA**, **AMD FSR 1.0 (EASU)**, **AMD CAS Sharpening**, **Gothic Candlelight Bloom**, **Filmic Gothic Vignette**, **24-Bit Smooth De-Dithering**, CRT Scanlines, and **5 visual presets** (`Raw PS1`, `Gothic Noir`, `Crisp Classic`, `Vibrant HD`, `Candlelight`).
- **Layer 1d High-Poly `.glb` 3D Skinned Model Swaps *(Beta)*:** Drop glTF 2.0 `.glb` character rigs (Meshy.ai, Blender, Mixamo, Rigify; up to 96 bones) into a mod's `models/` folder (e.g., `KoudelkaModelSwap/models/koudelka.glb`) for live 16-bone PS1 GTE-to-HD skeletal retargeting, exact PS1 camera projection, live room vertex lighting, 256-color CLUT hash detection across battles, depth-aware PS1 battle weapon rendering, and live `F1 -> [BETA] Gameplay Mods` toggling (`coop_safe: true`). Currently supports Koudelka (`koudelka.glb`) in D3D11 Hardware mode.
- **SPU1 Hardware Audio & Saves:** PS1 SPU1 Hardware Reverb (`EON` + `vLOUT`/`vROUT`), 4-tap smooth ADPCM interpolation, 44.1 kHz ADSR & SPU IRQ9, XA-ADPCM playback preserved across Co-op checkpoints, lock-free `SoundPipe` time-stretching, **50-Trophy live tracker**, `PSXSTAT3` save states (10 slots `0–9`), debounced atomic `memcard.mcr` saves, and 4-disc auto-swap.

### 🎨 Shadow Hearts I / II / III (PS2) Native Engine, True Hor+ & Wave G Post-FX
<!-- Screenshot slot: SH1 / SH2 / SH3 True Hor+ Widescreen + Wave G Post-FX -->
- **Locked Native 60 Hz Output + Low-Latency Judgment Ring Pipeline:** Native 60 Hz frame pacing (PS2 PAL discs auto-detect **50 Hz**, overridable with `--ntsc`) with capped `post_present` queuing and **250 Hz controller polling** for responsive Judgment Ring timing, plus on-demand Turbo Fast-Forward (`Tab` / `F3` / gamepad `L3` toggle & `R3` hold, `1.5×`–`Max`).
- **True Hor+ Widescreen & Ultrawide (ABI v2):** `Auto`, `4:3`, `16:10`, `16:9`, `21:9`, `32:9`, and `Stretch` with dynamic 3D camera projection & frustum clip expansion (auto-enables when leaving `4:3`), **2D HUD & Judgment Ring Pillar-Anchoring** (`Off` / `Ultrawide Only` / `All Widescreen`), and automatic 1:1 field alignment protection for *Shadow Hearts 1*'s pre-rendered backgrounds.
- **High-Resolution Scaling & GPU Tile Binning:** `1×`–`12×` PS2 Launcher slider (and custom internal scale in `F1`), single-pass GPU tile binning (`raster_gpu`), Adaptive Battle Scale, and a 4,096-entry overlay cache.
- **Depth-Aware & Modern Post-Processing (Live in `F1 -> Settings -> Post-FX`):** **SSAO**, **HDR Bloom**, **SSGI Light Bounce**, **Filmic Tone Mapping**, **Gothic Vignette**, **AMD FSR 1.0 (`Off` / `Quality` / `Ultra`)**, **AMD CAS Sharpening**, **FXAA (`Off` / `Fast` / `Quality`)**, **Gothic Color Temperature**, **Cinema Film Grain**, **CRT Aperture Grille / Shadow Mask**, **2D Text Sharpness**, **Mipmap LOD Bias**, and **Photo Mode (`F4`)**.

### ⚔ Shadow Hearts: Covenant: Clean-Room Non-Destructive `dc_pack/` Director's Cut *(Beta)*
<!-- Screenshot slot: Covenant Director's Cut Upgrader / Nahash Temple / Deeper Neam Ruins -->
- **Non-Destructive `dc_pack/` Virtual Mount + Dual-CRC `FIELD.BIN`:** Using your legally dumped Japanese *Shadow Hearts II: Director's Cut* Disc 1 & Disc 2 ISOs (`SLPS_732.14` with PVD markers `'0'`/`'1'`), Director's Cut files are packed into `games\sh2-covenant\dc_pack\` and mounted virtually over untouched base `disc1_files\` / `disc2_files\` at boot, with both vanilla and DC `FIELD.BIN` CRCs compiled into `game.dll`.
- **1-Click Instant Regular <-> UnDub Switching:** Setup packs both `regular` (English dub voices + DC content) and `undub` (Japanese battle/field/cutscene voices + English subtitles) automatically, so you can toggle between English Dub and UnDub inside the Launcher (**Settings -> Advanced & Maintenance** or **Mods & Packs**) in one click with zero rebuilds. Legacy v1.1 `.us_orig` installs auto-migrate cleanly.
- **Native 2-Disc JP Director's Cut Installs Directly:** Owners of retail JP *Shadow Hearts II: Director's Cut* (`SLPS_732.14`) can install the native JP edition straight from Setup without going through the US upgrader.
- **Clean-Room Content, Dungeon Hooks & Localized `.MSC` Engine:** Imports 155 DC-exclusive files (Nahash Temple, Sea of Woods, Deeper Neam Ruins, Dog Shrine, Ring Soul Quizzes, DC opening `DEMO.LSD`, Disc 2 `N125.LSD` with grafted US subtitles, and the 11th "Beautiful Fool" costume), wires US dungeon entry hooks, and translates/wraps DC `.MSC` scripts locally on your PC (with local caching, optional packs in `assets/dc_translations/`, and an offline ASCII sanitizer fallback).

### 👥 NFG TurnSync: Online & LAN Turn-Authority Co-op Multiplayer *(Beta)*
<!-- Screenshot slot: Co-op Lobby / In-Game Turn Handoff HUD -->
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
  - Paced in-flight UDP window (`~48–52 KB` cap; `~6 Mbps` direct / `~3.4 Mbps` relay) to help reduce residential router bufferbloat.
  - Automatic **Direct UDP hole-punching** with fallback to the public **NFG TurnSync Relay** (`137.131.24.235:47191`, or host your own via `tools/nfg_coop_relay/coop_relay.py`).
  - **Anti-Deadlock Safeguards:** Reliable `AuthorityAck` retries, 2.5s silent-peer auto-nudge watchdog, and **Host `F6 ×2` instant force-reclaim**.
  - **Isolated Co-op Campaigns & Shared Trophies:** Saves live under `games\<slug>\coop_saves\<campaign>\` with atomic memory card mirroring (kept separate from your solo saves), plus automatic partner trophy sharing.
  - **Toggleable `F10` 3-Mode Debug HUD & Live Telemetry:** Press `F10` anytime to cycle `Off -> Compact FPS -> Full Debug Overlay` (real-time FPS, CPU/RAM, frame-time graph, GPU/Audio/Co-op status, cached at 5 Hz for zero gameplay drag and frozen cleanly when `F1` is open; writes 1 Hz Co-op telemetry to `%TEMP%\nocturne_coop_live.txt`, deleted immediately when toggled OFF).

### 🧩 4-Layer Gameplay Mod Engine, Bundled Mods & Mod SDK
<!-- Screenshot slot: Nocturne Mod Studio & SDK / In-Game Mod HUD -->
- **4-Layer Mod Architecture *(Beta)*:**
  - **Layer 1:** Per-mod virtual disc overrides (`files/` on PS2 & Koudelka), HD textures (`texture_packs/` + per-mod `textures/`), HD FMVs (`video_packs/` + per-mod `video/`), and Koudelka 3D `.glb` skinned models (`models/`).
  - **Layer 2:** Standard PCSX2-style `.pnach` hex RAM/code patches (`patches/`).
  - **Layer 3:** Embedded **Lua 5.4** script engine (`scripts/`) with semantic lifecycle hooks (`on_boot`, `on_game_ready`, `on_frame`, `on_battle_win`, `on_ring_result`, `on_ring_perfect`/`hit`/`miss`, `on_hotkey`, `on_setting_changed`), 2D Gothic HUD Canvas, persistent per-mod saves, and live **per-mod settings UI** (Launcher + `F1 -> [BETA] Gameplay Mods`).
  - **Layer 4:** Opt-in native C++ `.dll` Plugin SDK (`allow_native_plugins = 1`) via [`sdk/nocturne_mod_api.h`](sdk/nocturne_mod_api.h).
- **Official Launcher Mod Catalog (`assets/mods/catalog.json`):** Currently ships **4 official mods** (3 Co-op-safe *Koudelka* mods + 1 PS2 trilogy mod) installable in 1 click from **Launcher -> Mods & Packs -> Catalog** *(requires Beta ON)*:
  - `KoudelkaModelSwap`: Optional drop-in high-poly `.glb` 3D character model swap template *(Koudelka, off by default)*
  - `NemetonLantern` (*Nocturne Item Glow Mod* v1.2.2): 3D pickup glow highlights (`*` hotkey toggle, *Koudelka*)
  - `NocturneDurabilityMod` (*Nocturne Durability Mod* v1.0.2): Live menu-selected & equipped weapon durability HUD + low-durability warnings (`8` hotkey toggle, *Koudelka*)
  - `Judgment Ring Assist` (`trilogy_judgment_ring_assist` v1.0.0): Optional Judgment Ring timing assist across the PS2 trilogy (*SH1 / Covenant / FTNW*)
  - *(Additional experimental/legacy mods in `assets/mods/`, including `DirectorsCutWarpQA`, `NemetonTracker`, `ChronicleUnleashed`, `CrimsonFlow`, `EclipseChallenge`, `PartyVitalsHUD`, and `NocturneQoL`, remain in the repo for manual install/import if desired.)*
- **Nocturne Mod Studio & SDK (`Launch Mod Studio.cmd` — dedicated [`mod-studio`](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/tree/mod-studio) branch):** 8-tab standalone desktop workbench (`Rules & Presets`, `Lua IDE & Settings`, `Memory Patches (.pnach)`, `Assets & Layers`, `RAM Map & C++ SDK`, `Conflicts & Dev Tools`, `Cheats Studio`, `PCSX2 .DDS Converter`) with `--mod-dev` auto hot-reload, `F9` manual reload, `F10` Live Modder Inspector, and 1-click `.nocturne-mod` export. See [`tools/mod_studio/README.md`](tools/mod_studio/README.md).

### 🎯 Judgment Ring Dojo, `F1` Quick Menu, Save States & 310 Trophies
<!-- Screenshot slot: Judgment Ring Dojo / F1 Quick Menu / Trophy Gallery -->
- **Judgment Ring Dojo & Strict Ring Challenge:** Practice Judgment Ring timing right inside the Launcher's **Ring Dojo** across **6 modes** (`Standard`, `Tight`, `Blind`, `Fake`, `Gamble`, `Relay Combo`), and toggle **Live Ring HUD** or **Strict Ring Challenge** in-game for *Covenant* and *From the New World*.
- **`F1` Quick Menu (`Start+Select` or `Guide` on both PS1 & PS2):** Live Graphics, Audio (`Master`, `BGM/Core 0`, `SFX/Core 1`, `Chimes`, `Output Device`, `Audio Time-Stretch`), Controls & Co-op, Gameplay Mods, Save State browser (`160×112` thumbnails), Photo Mode (`F4`), and Trophy Gallery. Active controller chords are swallowed on *Koudelka* so `Start+Select` no longer triggers PS1 soft-reset.
- **310 Live Trophies Across the Émigré Collection:** **50** in *Koudelka*, **75** in *Shadow Hearts*, **110** in *Covenant*, and **75** in *From the New World*—with live unlock toasts, captured unlock screenshots, and a filterable Trophy Gallery.
- **Save States & Clean Screenshots (`F12`):** 10 Save State slots (`0`–`9`) on all 4 games (LZ4-compressed + Area Autosave on PS2; fast `PSXSTAT3` slots on Koudelka) plus lossless game-only PNG screenshots saved portably inside `games\<slug>\screenshots\`.

---

## System Requirements

| Component | Minimum | Recommended |
|---|---|---|
| **OS** | Windows 10 64-bit (1903+) | Windows 10 / 11 64-bit |
| **CPU** | 4-core x86-64 (AVX2 helpful for compile) | 6+ cores (faster initial `game.dll` build) |
| **RAM** | 8 GB | 16 GB+ |
| **GPU** | DirectX 11 / 12 / Vulkan capable GPU | Dedicated GPU (4 GB+ VRAM for `4×`–`8×` + HD Packs) |
| **Storage** | ~6–12 GB per installed game + ~2 GB portable toolchain | SSD (faster virtual disc loading & compilation) |
| **Software Needed** | **None!** (Portable Clang, CMake, Ninja, Python, SDL2, wgpu, DXC auto-download) | — |

---

## Quick Start (5 Minutes to Play)

1. **Direct-download [`Nocturne-main-v1.0.0-Win.zip`](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/releases/download/v1.0.0/Nocturne-main-v1.0.0-Win.zip)** and unzip it anywhere on your PC (avoid `C:\Program Files\` to avoid UAC prompts — everything stays 100% portable inside the extracted folder, compatible with **Quiver**).
2. **Double-click `Shadow Hearts Nocturne.exe`** — the built-in **3-Step Setup Walkthrough** opens automatically on first run (no Git, Python, or Visual Studio needed).
3. Click **Scan ROM Folder...** (or pick your legally dumped retail discs manually — `.iso`, `.chd`, `.cso`, or `.bin`/`.cue`), then click **Install & Build Games**.
   *(First-time installs automatically download the portable toolchain inside `tools\portable\`.)*
4. Wait for the one-time local `game.dll` build to finish, then click **PLAY** from the **Soul Chronicle Hub**!

---

## Complete Step-by-Step Tutorials

Click any tutorial below to expand it (all Table of Contents links jump directly to the matching section).

<a id="tutorial-install"></a>
<details>
<summary><b>1. Fresh Install Walkthrough (No Git or Visual Studio Required)</b></summary>

1. Direct-download [**`Nocturne-main-v1.0.0-Win.zip`**](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/releases/download/v1.0.0/Nocturne-main-v1.0.0-Win.zip) (or browse [all Releases](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/releases)) and unzip it anywhere outside `C:\Program Files\` (e.g., `C:\ShadowHeartsNocturne` or `D:\Games\ShadowHeartsNocturne`).
2. Double-click **`Shadow Hearts Nocturne.exe`** — the native **3-Step Setup Walkthrough** opens automatically when no games are installed yet.
3. **Step 1 — Scan or Pick Your Retail Discs:** Click **Scan ROM Folder...** to auto-identify all 4 games (and optional JP `SLPS-73214` Director's Cut ISOs for *Covenant*) directly by disc header, or browse individual discs manually.
4. **Step 2 — Review & Build:** Click **Install & Build Games**. On a fresh PC, the Launcher automatically downloads the portable toolchain (`tools\portable\`) inside your Nocturne folder, unpacks and verifies each disc, translates it to C++20, and compiles `games\<slug>\game.dll`.
5. **Step 3 — Play:** Once finished, jump straight into the **Soul Chronicle Hub** and click **PLAY**! *(You can also run the classic CLI installer `Install Shadow Hearts Nocturne.cmd` or `Shadow Hearts Nocturne Setup.cmd` if you prefer terminal setup.)*

</details>

<a id="tutorial-discs"></a>
<details>
<summary><b>2. Preparing & Verifying Your Disc Images</b></summary>

**Supported Base Retail Discs (NTSC-U, PAL & NTSC-J):**

| Game | Supported Serial(s) | Accepted Formats |
|---|---|---|
| **Koudelka** | NTSC-U: `SLUS_010.51`–`011.02` · PAL (50 Hz auto): `SLES_028.97`–`329.01` · NTSC-J: `SLPS_024.60`–`024.63` *(PAL/JP AOT overlays WIP)* | `.bin`+`.cue` (Mode 2/2352), `.chd` |
| **Shadow Hearts** | NTSC-U: `SLUS_203.47` · PAL: `SLES_506.77`, `SLES_508.22` · NTSC-J: `SLPS_250.41`, `SLPS_734.18` | `.iso`, `.chd`, `.cso`, `.bin`+`.cue` |
| **Shadow Hearts: Covenant** | NTSC-U: `SLUS_210.41` (D1), `SLUS_210.44` (D2) · PAL: `SLES_820.30` (D1), `SLES_820.31` (D2) · NTSC-J: `SLPS_253.34`/`.35` & DC `SLPS_732.14` (D1+D2 via PVD `'0'`/`'1'`), `SLPS_732.15`, `SLPM_732.14`/`.15`, `SLPM_658.88` | `.iso`, `.chd`, `.cso`, `.bin`+`.cue` |
| **Shadow Hearts: From the New World** | NTSC-U: `SLUS_213.26` · PAL: `SLES_547.11` · NTSC-J: `SLPM_660.70`, `SLPM_660.71` | `.iso`, `.chd`, `.cso`, `.bin`+`.cue` |

**Optional Japanese Disc (Covenant Director's Cut Pack or Direct Native JP DC):**
- **Shadow Hearts II: Director's Cut (NTSC-J):** Both retail discs use `SLPS_732.14` in `SYSTEM.CNF` (distinguished cleanly by ISO9660 PVD offset 190 markers `'0'` = Disc 1 and `'1'` = Disc 2; `SLPS_732.15` / `SLPM_732.14` / `SLPM_658.88` variants also supported). When scanned alongside US *Covenant*, you can choose US Only, DC Regular, or DC UnDub (and Setup packs both editions into `dc_pack/` for instant switching); when scanned alone without US *Covenant*, Setup installs Native JP Director's Cut directly without needing the US upgrader.

**Optional Fan-Translation Patching (`xdelta3`):**
- Pass `--patch <file.xdelta>` (SH1 / SH3) or `--patch1 <d1.xdelta> --patch2 <d2.xdelta>` (SH2: Covenant) to patch clean Redump ISOs non-destructively (supports `.xdelta`, `.xdelta3`, `.vcdiff`; see [`docs/LOCALIZATION.md`](docs/LOCALIZATION.md)). PS2 PAL discs auto-default to 50 Hz (`--ntsc` overrides for 60 Hz patches); NTSC-U RAM-address achievements and mods remain dormant on PAL/relocated discs.

**Tips:**
- **Smart Folder Scan:** Put your discs in one folder (subfolders up to 4 levels deep are scanned) and let Step 3 auto-detect each disc from `SYSTEM.CNF` / PS1 headers.
- **CHD files:** Native multi-threaded `chdunpack` handles ZSTD, LZMA, zlib, and FLAC `.chd` images automatically for all base game builds.
- **Multi-disc deduplication:** Identical files across discs are deduplicated automatically (NTFS hardlinks on *Covenant*; shared virtual manifest on *Koudelka*), and disc swapping happens automatically in-game.

</details>

<a id="tutorial-updating"></a>
<details>
<summary><b>3. Updating (Quick Updates & Stable vs. Nightly)</b></summary>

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

</details>

<a id="tutorial-direct-launch"></a>
<details>
<summary><b>4. Direct Launch & Steam Shortcuts (<code>--play</code>)</b></summary>

Launch any game directly through `Shadow Hearts Nocturne.exe` without opening the launcher GUI—great for **Desktop shortcuts**, **Steam (Add a Non-Steam Game)**, or **Playnite / LaunchBox**:

```text
"C:\ShadowHeartsNocturne\Shadow Hearts Nocturne.exe" --play koudelka
"C:\ShadowHeartsNocturne\Shadow Hearts Nocturne.exe" --play sh1
"C:\ShadowHeartsNocturne\Shadow Hearts Nocturne.exe" --play sh2
"C:\ShadowHeartsNocturne\Shadow Hearts Nocturne.exe" --play sh3
```

**Optional flags:**
- `--fullscreen` or `--window` — Override your saved fullscreen preference.
- `--slot <0-9|auto>` *(alias: `--load-slot`)* — Boot straight into a save state slot or latest Area Autosave (e.g., `--play sh2 --slot auto`).

</details>

<a id="tutorial-directors-cut"></a>
<details>
<summary><b>5. Shadow Hearts: Covenant — Director's Cut Permanent Upgrader (Regular & UnDub) <i>(Beta)</i></b></summary>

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

</details>

<a id="tutorial-model-swap"></a>
<details>
<summary><b>6. Koudelka — High-Poly <code>.glb</code> 3D Skinned Model Swaps <i>(Beta)</i></b></summary>

> **Beta Feature:** Currently supports **Koudelka** (`koudelka.glb`) when running with the **D3D11 Hardware GPU** renderer. Rig proportions and lighting vary by community model; feedback and test reports are very welcome!

1. Open **`Shadow Hearts Nocturne.exe`** -> select **Koudelka** -> ensure **Renderer** is set to **D3D11 Hardware GPU** in **Settings**.
2. Install the optional **`KoudelkaModelSwap`** template from **Launcher -> Mods & Packs -> Catalog** *(requires Beta ON; OFF by default)*, then drop your rigged glTF 2.0 `.glb` model (e.g., from Meshy.ai, Blender, Mixamo, or Rigify, up to 96 bones) into:
   ```text
   games\koudelka\mods\KoudelkaModelSwap\models\koudelka.glb
   ```
3. Enable **`KoudelkaModelSwap`** in **Launcher -> Mods & Packs -> Mods** or live in-game via **`F1 -> [BETA] Gameplay Mods`**.
4. In `--mod-dev` mode, press **`F9`** to hot-reload updated `.glb` exports without restarting Koudelka.
5. **Co-op Friendly:** Model swaps are visual-only (`"coop_safe": true`), so they do not alter gameplay RAM or affect Co-op sync.

</details>

<a id="tutorial-hd-textures"></a>
<details>
<summary><b>7. HD Texture Packs, Offline <code>.PKB</code> Extraction & AI 4× Upscaling</b></summary>

### Installing Community HD Texture Packs
1. Place each texture pack in its own subfolder under `games\<slug>\texture_packs\<PackName>\` *(legacy `games\<slug>\mods\textures\` and per-mod `mods\<Mod>\textures\` are also loaded)*.
2. Open **`Shadow Hearts Nocturne.exe`** -> **Mods & Packs -> Textures** *(requires Beta ON)*.
3. Toggle packs on/off and adjust priority order (higher packs override lower ones).
4. In-game, press **`F1 -> Settings -> [BETA] HD Packs -> HD Texture Packs`** to toggle live, or **Reload HD Texture & FMV Packs** to reload edits without restarting.

### Creating Your Own AI 4× HD Texture Pack (1-Click — SH1 / SH2 / SH3)
1. In the Launcher, go to **Mods & Packs** *(requires Beta ON)*.
2. Click **Extract Disc Textures (Offline `.PKB`)** to dump textures from your unpacked disc into `games\<slug>\dumps\textures\`.
3. Click **AI 4× Texture Upscale** (auto-downloads `realesrgan-ncnn-vulkan` and writes a ready-to-enable pack into `texture_packs\`).

</details>

<a id="tutorial-hd-fmvs"></a>
<details>
<summary><b>8. HD FMV Packs & AI Video Upscaling</b></summary>

1. Place hardware-decoded `.mp4` replacement cutscenes into `games\<slug>\video_packs\<PackName>\` *(legacy `games\<slug>\mods\fmv\` and per-mod `mods\<Mod>\video\` are also supported)*.
2. Toggle **HD Video Packs** in **Launcher -> Mods & Packs** or **`F1 -> Settings -> [BETA] HD Packs -> HD FMV Cutscenes`**.
3. To upscale your own cutscenes for SH1 / SH2 / SH3, use the 1-click **Dump & AI Upscale FMVs** button (`2×` / `3×` / `4×` via `Real-ESRGAN` + `ffmpeg`) in **Launcher -> Mods & Packs**.

</details>

<a id="tutorial-mods"></a>
<details>
<summary><b>9. Gameplay Mods, Bundled Catalog & Nocturne Mod Studio & SDK <i>(Beta)</i></b></summary>

Shadow Hearts: Nocturne includes a **4-Layer Gameplay Mod Engine** across PS2 and Koudelka PS1:
- **Layer 1:** Per-mod virtual disc overrides (`files/` on PS2 & Koudelka), HD textures (`texture_packs/` + per-mod `textures/`), HD FMVs (`video_packs/` + per-mod `video/`), and Koudelka 3D `.glb` models (`models/`).
- **Layer 2:** Standard PCSX2-style `.pnach` RAM & code patches (`patches/`).
- **Layer 3:** Embedded **Lua 5.4** scripts (`scripts/`) with semantic hooks (`on_boot`, `on_game_ready`, `on_frame`, `on_battle_win`, `on_ring_result`, `on_ring_perfect`/`hit`/`miss`, `on_hotkey`, `on_setting_changed`), Gothic 2D Canvas HUD, persistent per-mod saves, and live configurable settings.
- **Layer 4:** Opt-in Native C++ `.dll` Plugin SDK (`allow_native_plugins = 1`) via [`sdk/nocturne_mod_api.h`](sdk/nocturne_mod_api.h).

**Installing & Configuring Mods (Players):**
1. Open **`Shadow Hearts Nocturne.exe`** -> **Mods & Packs** *(requires Beta ON)*:
   - Browse the **Catalog** tab to 1-click install any of the **4 official cataloged mods** (`KoudelkaModelSwap`, `NemetonLantern`, `NocturneDurabilityMod` for *Koudelka*, plus `Judgment Ring Assist` for the PS2 trilogy). *(Additional experimental/legacy mods in `assets/mods/`, including `NemetonTracker`, `ChronicleUnleashed`, `DirectorsCutWarpQA`, `CrimsonFlow`, `EclipseChallenge`, `PartyVitalsHUD`, and `NocturneQoL`, can also be imported manually.)*
   - Or click **Import `.zip / .nocturne-mod`** to install community mods.
2. Enable, reorder, or customize per-mod settings right in the Launcher, or toggle and adjust settings live in-game via **`F1 -> [BETA] Gameplay Mods`**.

**Creating Mods (Modders & Developers):**
- Read the [**Modder's Handbook (`docs/MODDING_GUIDE.md`)**](docs/MODDING_GUIDE.md) and [`tools/mod_studio/README.md`](tools/mod_studio/README.md), then launch **`Launch Mod Studio.cmd`** for the 8-tab visual + Lua 5.4 + `.pnach`/PS1 Cheats + PCSX2 `.DDS` Converter + C++ SDK workbench with `--mod-dev` auto hot-reload, `F9` reload, `F10` Live Modder Inspector, and `.nocturne-mod` packaging.

</details>

<a id="tutorial-coop"></a>
<details>
<summary><b>10. Online & LAN Turn-Authority Co-op Multiplayer <i>(Beta)</i></b></summary>

> **Beta Status:** Expect some bugs, though we consider Co-op **"stable enough"** for real playthroughs on ***Koudelka***. **We have only live-tested multiplayer on *Koudelka* so far—we haven't tested Co-op on the *Shadow Hearts* PS2 trilogy yet!** Please report any issues you encounter (with `F10` telemetry attached) on GitHub Issues.

### Hosting a Co-op Session
1. Open **`Shadow Hearts Nocturne.exe`**, select your game, and open the **Co-op Lobby** tab.
2. Enter your **Player Name** and a **Campaign Name** (Co-op saves live in `games\<slug>\coop_saves\<campaign>\`, kept separate from your solo saves).
3. Assign party character slots (`P1–P3` for Koudelka; `P1–P4` for Shadow Hearts).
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

</details>

<a id="tutorial-saves"></a>
<details>
<summary><b>11. Save Management, Memory Cards, Save States & Backups</b></summary>

- **In-Game Memory Cards:**
  - **PS2 games:** `games\<slug>\memcard.ps2` (standard 8 MB PS2 memory card with ECC; compatible with PCSX2 / MyMC).
  - **Koudelka (PS1):** `games\koudelka\memcard.mcr` (standard 128 KB PS1 memory card, debounced atomic writes; compatible with DuckStation / MemcardRex).
  - Rotating automatic backups are stored in `games\<slug>\backups\`.
- **Save States (`Ctrl + Numpad 0–9` Save · `Shift + Numpad 0–9` Load):**
  - Stored in `games\<slug>\states\` (`slot_0.state` through `slot_9.state`).
  - Press **`Ctrl + Numpad 0`–`9`** anytime to quick-save directly to that slot; press **`Shift + Numpad 0`–`9`** to quick-load that slot (automatically syncing Co-op partners).
  - **PS2 games** use LZ4-compressed states with live `160×112` thumbnails and optional **Area Autosave** (`autosave.state`, written on area transitions while avoiding mid-battle/cutscene saves).
  - **Koudelka (PS1)** uses fast uncompressed **`PSXSTAT3`** states (`slot_0.state`–`slot_9.state`, no automatic area-autosave yet).
- **Backup & Export:** Use **Saves** or **Settings -> Advanced & Maintenance -> Export Full Save & State Bundle (`.nocturne-save.zip`)** in `Shadow Hearts Nocturne.exe` to back up your saves before testing new Nightly builds.

</details>

<a id="tutorial-vu1"></a>
<details>
<summary><b>12. Baking Captured VU1/VU0 Vector Microprograms (PS2)</b></summary>

PS2 games dynamically upload small vector microprograms to VU1/VU0 during gameplay. Nocturne automatically compiles unseen vector programs in the background (`vu1-live\`) so gameplay stays responsive.

To bake all captured VU1/VU0 programs directly into your `games\<slug>\game.dll`:
1. Open **`Shadow Hearts Nocturne.exe`** -> **Settings -> Advanced & Maintenance** (or **Mods & Packs -> System Health** when Beta is ON) for SH1, SH2, or SH3.
2. Check **VU1 Microprogram Cache**: if unbaked captures are listed, click **Bake Captured VU1 Programs** (or run option `[9]` in `Shadow Hearts Nocturne Setup.cmd`).
3. Takes ~5 to 15 seconds and avoids re-compiling those captured programs on future runs.

</details>

<a id="tutorial-controls"></a>
<details>
<summary><b>13. Controls, Gamepad Setup & Full Keyboard Shortcuts</b></summary>

### Gamepad Support
- Plug-and-play **XInput** (Xbox 360 / One / Series), **DualShock 4 / DualSense**, **Switch Pro**, and **DirectInput** controllers via SDL2 (with hot-plug/removal handling).
- Open **`F1 -> Settings -> Controls -> Remap Keyboard & Mouse Controls`** (both PS2 and Koudelka PS1), or edit `games\<slug>\keys.ini`, to customize bindings.

### Universal Shortcuts

> **Clean Key Layout:** Engine & Launcher actions live on **`F1`–`F12`**, Save States live on **`Ctrl + Numpad 0–9`** (Save) and **`Shift + Numpad 0–9`** (Load), and Game / Mod shortcuts live on the **top number row (`1`–`9`, `0`)** above the letters.

| Key / Combo | PS2 (*SH1 / SH2 / SH3*) | PS1 (*Koudelka*) |
|---|---|---|
| **`Ctrl + Numpad 0`–`9`** | Quick Save directly to Slot `0`–`9` | Quick Save directly to Slot `0`–`9` |
| **`Shift + Numpad 0`–`9`** | Quick Load Slot `0`–`9` *(syncs Co-op partners)* | Quick Load Slot `0`–`9` *(syncs Co-op partners)* |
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
| **`1`–`9`, `0`** *(top number row)* | Game & Lua Mod shortcuts (`5`: `NocturneQoL`, `7`: `PartyVitalsHUD`, `9`: `DirectorsCutWarpQA`) | Game & Lua Mod shortcuts (`8`: `NocturneDurabilityMod` / `NemetonTracker`) |
| **`*`** *(Numpad `*` / `Shift+8`)* | Forwarded to Lua mod `on_hotkey("*")` | Forwarded to Lua mod `on_hotkey("*")` *(e.g. `NemetonLantern`)* |
| **`Q` / `E`** *(or `L1` / `R1`)* | Switch Quick Menu tabs / Trophy tiers | Switch Quick Menu tabs / Trophy tiers |

> **Customizable Controller Chords (`keys.ini`):** Override `hotkey_menu_pad` (default `Start+Select`), `hotkey_ffw_toggle_pad` (default `L3`), or `hotkey_ffw_hold_pad` (default `R3`) in `games\<slug>\keys.ini` using any `+`-joined button chord (e.g., `L1+R1+Start` or `None`).

</details>

---

## Troubleshooting & FAQ

<details>
<summary><b>Windows SmartScreen says "Windows protected your PC" when running the installer</b></summary>

This is expected for any unsigned indie `.cmd` or `.exe` downloaded from GitHub:
- Click **More info** → **Run anyway**.
- `Install Shadow Hearts Nocturne.cmd` is a plain-text batch/PowerShell script—right-click → **Edit in Notepad** to inspect every line before running it.

</details>

<details>
<summary><b>Windows Defender / Antivirus flags <code>game.dll</code>, <code>clang++.exe</code>, or <code>Shadow Hearts Nocturne.exe</code></b></summary>

Because the setup compiles unsigned native binaries (`game.dll`) locally on your PC, antivirus heuristics can occasionally quarantine them or slow down compilation.
- **Fix:** Add your install folder (e.g., `C:\ShadowHeartsNocturne`) to **Windows Security → Virus & threat protection → Exclusions → Add a folder**.
- If a file was quarantined, restore it or run `Shadow Hearts Nocturne Setup.cmd` → **`[T]` Repair Toolchain**.

</details>

<details>
<summary><b>"Disc image not recognized" or wrong region (PAL / NTSC-J / Fan Translations)</b></summary>

Supported retail disc dumps (**NTSC-U**, **PAL**, and **NTSC-J**):
- **Koudelka:** NTSC-U `SLUS-01051`–`01102` · PAL 50 Hz `SLES-02897`–`32901` · NTSC-J `SLPS-02460`–`02463` *(PAL/JP AOT overlays WIP; safely falls back where needed)*
- **Shadow Hearts:** NTSC-U `SLUS-20347` · PAL `SLES-50677`, `SLES-50822` · NTSC-J `SLPS-25041`, `SLPS-73418`
- **Shadow Hearts: Covenant:** NTSC-U `SLUS-21041` / `SLUS-21044` · PAL `SLES-82030` / `SLES-82031` · NTSC-J `SLPS-25334` / `25335` & DC `SLPS-73214` (D1+D2 via PVD `'0'`/`'1'`), `SLPS-73215`, `SLPM-73214` / `73215`, `SLPM-65888`
- **Shadow Hearts: From the New World:** NTSC-U `SLUS-21326` · PAL `SLES-54711` · NTSC-J `SLPM-66070` / `66071`

**Notes on PAL, NTSC-J & Fan Translations:**
- **PAL discs** (both Koudelka PS1 and PS2 trilogy) automatically run at 50 Hz pacing (`--ntsc` overrides for 60 Hz PS2 patches) and use dynamic overlay discovery for SH2/SH3.
- **NTSC-J (Japanese) & Chinese/English fan-translated ISOs** are recognized by the Setup Wizard and builders (native 2-disc JP SH2 Director's Cut `SLPS_732.14` installs directly when no US base disc is present, or feeds `dc_pack/` when placed alongside US *Covenant*). Because the maintainers only own NTSC-U discs, JP/fan-translated playthroughs have not been verified end-to-end yet; please report any region-specific quirks!
- **Dynamic vs. NTSC-U hooks:** SH2 and SH3 PAL/JP builds include dynamic Hor+ widescreen and signature-scanned achievement support, while unverified NTSC-U RAM-address hooks, `[BETA]` 60 FPS, and RAM-address mods stay safely dormant on PAL/JP/relocated binaries.
- **Fan translations (`.xdelta` / `.xdelta3` / `.vcdiff`):** Pass `--patch <file.xdelta>` (SH1 / SH3) or `--patch1 <d1.xdelta> --patch2 <d2.xdelta>` (SH2: Covenant); see [`docs/LOCALIZATION.md`](docs/LOCALIZATION.md).

</details>

<details>
<summary><b>Koudelka <code>.bin</code>/<code>.cue</code> fails to unpack or has missing audio/FMV</b></summary>

- Make sure you have **all 4 discs** in `.bin`/`.cue` (Mode 2/2352 raw sector dumps) or `.chd` format—truncated 2048-byte `.iso` rips of PS1 games strip XA audio/STR video subheaders and will fail verification.
- Keep each `.cue` in the same folder as its matching `.bin` file(s).

</details>

<details>
<summary><b>Black screen, DX12/Vulkan crash, or low VRAM warning on launch</b></summary>

1. Update your GPU drivers (NVIDIA / AMD / Intel).
2. Check **Launcher -> Settings -> Advanced & Maintenance** (or **Mods & Packs -> System Health** when Beta is ON) to verify `dxcompiler.dll` and `dxil.dll` are present (if missing, run `Shadow Hearts Nocturne Setup.cmd` -> **`[T]` Repair Toolchain**).
3. Try lowering **Resolution Scale** (`2×` or `4×`) or switching **GPU API** (`Vulkan` ↔ `Direct3D 12`) in **Launcher -> Settings -> Graphics** (or `F1 -> Settings -> Graphics`).
4. For Koudelka PS1, you can also switch **Renderer** between **D3D11 Hardware GPU** and **Software CPU** in the Launcher or `F1 -> Settings -> Graphics`.

</details>

<details>
<summary><b>Audio crackling or Judgment Ring feeling slightly off</b></summary>

- Enable **Audio Time-Stretch** (`F1 → Settings → Audio`) for smooth pitch-locked audio during minor frame dips.
- Normal gameplay is locked to **native 60 FPS** (50 Hz PAL) so audio and Judgment Ring timing stay consistent. For lowest Judgment Ring input latency, try **Present Mode → Immediate (VSync Off)** in `F1 → Settings → Graphics`.

</details>

<details>
<summary><b>Co-op won't connect or screens drift out of sync</b></summary>

1. Verify all players are on the **exact same update commit** (**Launcher -> Updates (`↻`) -> Quick Update**).
2. Allow `Shadow Hearts Nocturne.exe`, `engine\nfg_ps2.exe`, and `engine\nfg_psx.exe` through **Windows Defender Firewall**.
3. Confirm both players use the same **Relay URL** in the Co-op Lobby (default: `137.131.24.235:47191`, or clear it for LAN-only).
4. In-game, press **`F6 ×2`** on Host to force-reclaim control anytime, or trigger **Resync** from `F1` / reload a save state with `Shift + Numpad 0–9`.
5. Remember: Co-op is in **Beta** and has only been live-tested on **Koudelka** so far; press **`F10`** and attach `%TEMP%\nocturne_coop_live.txt` to a GitHub Issue if you hit a desync!

</details>

<details>
<summary><b>Controller not detected or double-inputs</b></summary>

- If running alongside Steam, disable **Steam Input Desktop Configuration** (or launch via Steam using `--play <game>`).
- Connect your controller *before* launching the game, or unplug/replug: SDL2 handles hot-plugging automatically.
- Check button mappings in `F1 -> Settings -> Controls` (both PS2 and Koudelka PS1).

</details>

<details>
<summary><b>Where are logs & how do I report a bug?</b></summary>

See [**Reporting Bugs (The Easy Way)**](#-reporting-bugs-the-easy-way) below! The fastest way is clicking **`F1` → `Capture Bug Snapshot`** in-game (saves a screenshot + privacy-scrubbed `bug_reports\*.md` automatically) or clicking the **Bug icon (`🐞`)** in the top-right bar of `Shadow Hearts Nocturne.exe` to copy a ready-to-paste GitHub Issue report in one click. For Co-op issues, press **`F10`** to capture live telemetry in `%TEMP%\nocturne_coop_live.txt`.

</details>

---

## Folder Layout Reference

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
    ├── sh1\                        # Shadow Hearts (1913) — game.dll, disc_files\, memcard.ps2, screenshots\...
    ├── sh2-covenant\               # Covenant (1915): game.dll, disc1_files\, disc2_files\, dc_pack\, dc_upgrade.json...
    └── sh3-ftnw\                   # From the New World (1929): game.dll, disc_files\, memcard.ps2, screenshots\...
```

---

## Building & Testing From Source (Developers)

Requires **Clang (`llvm-mingw`) with C++20**, **CMake 3.20+**, and **Ninja** (all bootstrapped automatically by `scripts/portable.ps1`). MSVC and GCC are unsupported due to Clang vector builtins (`__builtin_elementwise_min`, `__builtin_reduce_or`).

Automated CI (`.github/workflows/ci.yml`) builds **29 CTest C++ targets** (running **27** in CI while skipping the 2 multi-minute GS stress suites) + **17 Python regression & validation scripts** (**44 suites on Windows CI; 46 locally**) on every push to `main` and `nightly`, and `.github/workflows/release-engine.yml` publishes SHA-256-verified prebuilt Windows shared engine updates automatically.

```powershell
# 1. Load portable toolchain onto PATH (required for windres + clang++)
. .\tools\portable\env.ps1

# 2. Configure & build the shared engine + launcher (zero game discs required!)
cmake -S . -B build/engine -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ `
  -DPS2_WGPU_DIR="$PWD/third_party/wgpu-native" -DCMAKE_PREFIX_PATH="$PWD/third_party/sdl2"
ninja -j 1 -C build/engine nocturne_launcher nfg_ps2 nfg_psx nfg_texconv

# 3. Build all 29 disc-free C++ regression suites
ninja -j 2 -C build/engine `
  eerecomp vurecomp nfg_psxrecomp chdunpack ps2runtime nfg_psxruntime `
  ps2thbasetest ps2sifcmdtest ps2savetest ps2discinputtest ps2iopboundstest `
  ps2vuregtest ps2queuestresstest ps2vucleanuptest ps2decodecachetest `
  ps2drawsetuptest ps2tilelisttest ps2trustedtest ps2pacetest ps2displaylinestest `
  nfg_psxgte_test nfg_psxrecomp_test nfg_psxdisc_test nfg_psxgpuspu_test nocturne_launcher_test nfg_coop_test `
  nocturne_widescreen_test mod_engine_test nocturne_hotkeys_test nocturne_i18n_test nocturne_gamedll_test nfg_memcard_test nfg_hwgs_test `
  nocturne_debug_hud_test nfg_psxtexdump_test

# 4. Run the full 1-command verification gate (CI parity, 10-language strict i18n, CTest & all Python suites)
powershell -ExecutionPolicy Bypass -File scripts/verify_all.ps1
# Add -IncludeStress to also run the 2 multi-minute GS queue/tile stress suites (all 29 CTests)
```

For deep engine architecture notes (`SDRV_IOP`, `IOPUTY`, `FIO`, `MWo3` overlays, GPU tile binning, `SSHSys::DiskChange`), see [`SHADOW_HEARTS_COVENANT.md`](SHADOW_HEARTS_COVENANT.md), [`docs/MODDING_GUIDE.md`](docs/MODDING_GUIDE.md), and [`docs/LOCALIZATION.md`](docs/LOCALIZATION.md).

---

## 🐞 Reporting Bugs (The Easy Way)

Because **Shadow Hearts: Nocturne** is an active community Beta, clear bug reports are the #1 thing that helps us fix issues fast — and you **don't** have to dig through folders or type out your PC specs by hand! We built **two 1-click diagnostic tools** that gather everything we need automatically:

1. **Right Inside the Game (`F1` → `Capture Bug Snapshot`) — *Best for Visual / Gameplay Glitches*:**
   - The moment you see a rendering bug, flicker, misaligned HUD, or audio quirk, press **`F1`** (or `Select + Start`) and click **`Capture Bug Snapshot`**.
   - Nocturne saves a clean `.png` screenshot + a ready-to-paste Markdown report in **`bug_reports\ingame_<game>_<timestamp>.md`**, **automatically copies the report text to your clipboard**, and opens an on-screen confirmation card showing the exact file path with **1-click `Open bug_reports Folder in Explorer`** (with the file highlighted!) and **`Open GitHub Bug Report Form`** buttons — just hit `Ctrl+V` and drag-and-drop the `.png`!
2. **From the Launcher (Top-Right Bug Icon `🐞`) — *Best for Crashes, Setup, or General Issues*:**
   - Click the **Bug icon** in the top-right titlebar of `Shadow Hearts Nocturne.exe`.
   - Click **Collect Stats & Report Bug (GitHub)** -> **Copy Full Report** (or **Show `.md` Report File**) -> **Open GitHub Issue**, then paste into the issue box and add a sentence or two describing what happened.
3. **Co-op Issues:** Press **`F10`** in-game to record live 1 Hz network/handoff telemetry (`%TEMP%\nocturne_coop_live.txt`) and attach it to your report.

> **Privacy-Safe & Portable:** Both built-in bug reporters automatically scrub your Windows username and local PC paths before saving, and never touch or upload copyrighted game assets or save files. Every verified bug report, screenshot, video clip, or shipped feature request also earns you an automatic badge in **Credits & Notable Mentions**!

---

## 💬 Community, Mods & Suggestions (`r/ShadowHeartsNocturne`)

Want to talk about **Shadow Hearts: Nocturne**, share your **mods or HD texture/FMV packs**, pitch **feature suggestions**, post ultrawide screenshots, find **Co-op partners**, or chat with other fans of the **Émigré Collection** (*Koudelka* & *Shadow Hearts* 1–3)?

- **Official Subreddit:** [**reddit.com/r/ShadowHeartsNocturne**](https://www.reddit.com/r/ShadowHeartsNocturne/) — The hub for community discussion, mod showcases, feature ideas, guides, and general feedback!
- **Found a Bug or Crash?** Click the **Bug icon** in the top-right bar of `Shadow Hearts Nocturne.exe` (next to the Reddit & GitHub buttons) to auto-generate a privacy-scrubbed diagnostic stat sheet + pre-filled [**GitHub Issue**](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/issues) in one click.

---

## 🏆 Credits, Notable Mentions & How to Get Featured

**Shadow Hearts: Nocturne** includes a Credits v2 **Notable Mentions** showcase directly inside the Launcher (top-right `★` icon or **Links & Credits -> View Notable Mentions**) with live GitHub syncing, section filter pills, sorting (`Ranked Podium` / `A-Z` / `Newest`), clean GitHub avatar tiles with metallic podium rings, rich floating hover cards, right-click **Proof & Quotes** history modals, and clickable profile links.

**Yes, you can appear in multiple sections!** Helping in more than one area earns you a ranked placement in every qualifying category, elevates you into **Multi-Category Legends** (2+ merit categories), and unlocks the all-categories capstone **♛ Émigré Sovereign** once you have earned all 6 merit categories (donations are never required for any rank or capstone).

### Layout, Merit Podiums & Exact Qualification Rules
- **Pinned Top Banner (Creators):** **The NfgBro's: NfgOdin & NfgAnarchy** stay locked at the top.
- **Scrolling Center (Ranked Merit Podiums + Multi-Category Legends):** Each category ranks **`#1 Gold / #2 Silver / #3 Copper`**, displaying clean circular GitHub avatars with full medal details on hover:
  - **♛ Émigré Sovereign:** All 6 merit categories earned (strictly merit-based; never requires donations).
  - **◆ Multi-Category Legends:** Contributors who have earned placement in 2 or more merit categories.
  - **◈ Testers:** *Playtester* (`1+` verified issue) -> *Visual Scout* (screenshot) / *Clip Chronicler* (video) -> *Bug Hunter* (`5+`) -> *Elite Bug Hunter* (`15+`).
  - **💡 Feature & Idea Architects:** *Idea Architect* (`1+` shipped request) -> *Feature Visionary* (`3+`) -> *Grand Visionary* (`5+`).
  - **⚙ Modders:** *Mod Apprentice* (`1` merged PR) -> *Mod Craftsman* (`3+` PRs/packs) -> *Master Modsmith* (`5+`).
  - **✦ Translators:** *Scribe / Artist* (`1` merged PR) -> *Senior Scribe / Illustrator* (`3+`) -> *Grand Archivist* (`5+`).
  - **✧ Community Helpers:** *Field Helper / Reddit Voice* (`1+` helpful reply) -> *Senior Field Helper / Reddit Regular* (`5+`) -> *Community Pillar / Nemeton Elder* (`15+`).
  - **❖ Special Thanks:** *Contributor* (`1` merged code/doc PR) -> *Core Contributor* (`3+`) -> *Engine Architect* (`10+`) + open-source libraries.
- **Pinned Bottom Panels:** **★ GitHub Stargazers** (left) and **Shadow Hearts Community** (right) stay pinned side-by-side at the bottom, alongside **♥ Supporters** (strictly unranked voluntary thank-you badges with no dollar tiers or perks).

> **★ Stargazer Bonus Flair:** Every credited GitHub contributor who has also starred the repository receives a gold **`★`** Stargazer flair on their hover card, alongside the pinned **`★ GitHub Stargazers`** collective card!

### Fair-Play Rules, Anti-Spam & Privacy Terms
1. **Zero Spam Farming:** Raw unlabeled issues, duplicates, `invalid`, `spam`, `wontfix`, `not_planned`, or low-effort/AI-generated issue spam are strictly excluded from Tester counts.
2. **Maintainer Review Gate:** The automated weekly bot ([`scripts/sync_credits.py`](scripts/sync_credits.py) / [`.github/workflows/sync-credits.yml`](.github/workflows/sync-credits.yml)) always opens a **Review PR** against `nightly`, so no automated name is ever published without maintainer approval.
3. **Manual Entries Protected:** All manual entries (Supporters, Reddit Helpers, custom role notes) are preserved untouched across every automated sync.
4. **Privacy & Opt-Out Anytime:** We only list public handles/nicknames (never real names or private PayPal emails without explicit opt-in). Missing a credit, earned a tier upgrade, helped on Reddit, or want a handle change/removal? Use the 1-click [**Credit / Notable Mention Request Form**](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/issues/new?template=credit_request.yml) (also built right into the Launcher Credits modal as **Request Credit**).
5. **Voluntary Support Disclaimer:** Supporting via PayPal is a voluntary gift to help cover development time and Co-op relay server costs. It never buys software features, game content, rankings, or guaranteed placement.

---

## Credits & License

- Original NFG work (including `NFG-PSXRecomp`, `NFG-PSXRuntime`, `NFG-HWGS`, Launcher, Host, Co-op TurnSync, Mod Engine, Tools, Scripts, and Assets) is licensed under [Creative Commons Attribution-NonCommercial-ShareAlike 4.0 (CC BY-NC-SA 4.0)](LICENSE) (Copyright (c) 2026 NfgOdin, NfgAnarchy), alongside **SDL2**, **wgpu-native**, **Direct2D / DirectWrite / D3D11**, **Lua 5.4**, **cgltf**, **stb_image**, and **LZ4**.
- Upstream PS2 static recompilation components inherited from [`exoteric33/ps2-native-recomp`](https://github.com/exoteric33/ps2-native-recomp) (`eerecomp`, `vurecomp`, `chdunpack`, `ps2runtime`) remain separately licensed under the [MIT License](LICENSE-MIT-UPSTREAM.txt) (Copyright (c) 2026 Samir Nuri, exoteric33).
- *Koudelka*, *Shadow Hearts*, *Shadow Hearts: Covenant*, and *Shadow Hearts: From the New World* are trademarks of their respective copyright holders (Sacnoth / Nautilus / Aruze / Midway / XSEED). This project is an independent, clean-room technical preservation effort and contains **zero** copyrighted game assets.
- Everything in this repository is free and open-source: NFG original components under [CC BY-NC-SA 4.0](LICENSE) and upstream PS2 core components under [MIT](LICENSE-MIT-UPSTREAM.txt). If you would like to voluntarily chip in toward Co-op relay hosting or dev time, an optional [PayPal tip jar](https://www.paypal.com/donate/?hosted_button_id=JDKMLHCTTYAGE) is available (strictly voluntary, buys no builds, features, or perks).
