# Shadow Hearts: Nocturne: Mod Studio (Active Beta)

> **Why We Built Mod Studio & Honest Beta Status:**
> We built **Nocturne Mod Studio** because we want a real modding and texture-pack community around *Koudelka* and the *Shadow Hearts* trilogy, without requiring people to dig through C++ compilers or raw hex editors just to make a QoL tweak, rebalance mod, or HD texture pack.
>
> **Active Beta Warning:** Mod Studio, the 4-layer Mod Engine, `.glb` model swaps, and the C++ SDK are **early Beta and still need heavy real-world stress testing**. They pass our automated unit tests and run our small starter mods (`NemetonLantern`, `NocturneDurabilityMod`, `KoudelkaModelSwap`), but they have **not** been battle-tested across large community mods yet. Expect rough edges, report bugs, and tell us what hooks or tools you actually need!
>
> Dedicated development branch: [`mod-studio`](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/tree/mod-studio) · Community discussion & mod showcases: [**r/ShadowHeartsNocturne**](https://www.reddit.com/r/ShadowHeartsNocturne/)

## What Is Realistic to Mod on a Static-Recomp Engine

Because Nocturne runs each game via BYOD static recompilation (`game.dll`) + custom native runtimes (not a rewritten C++ source decomp), here is what is realistically achievable as the tools mature:

- **Layer 1 (Assets & Disc Overrides):** HD texture packs (including PCSX2 `.dds`/`.png` conversion via `engine/nfg_texconv.exe`), HD FMVs, audio/voice swaps (such as UnDub), UI/font edits, virtual disc file overrides, and `.glb` 3D character swaps (experimental, currently *Koudelka* D3D11 only).
- **Layer 2 (`.pnach` / GameShark Patches):** Memory, balance, difficulty, camera, and gameplay patches.
- **Layer 3 (Lua 5.4 Scripts):** Custom HUD overlays, item/durability/stat trackers, challenge rules, randomizers, Judgment Ring tweaks, and per-mod settings inside the Launcher and `F1 -> MODS`.
- **Layer 4 (Native C++ `.dll` SDK, opt-in):** Guest RAM read/write plus 6 lifecycle callbacks (`on_boot`, `on_frame`, `on_battle_start`, `on_turn_begin`, `on_ring_result`, `on_area_load`) via `sdk/nocturne_mod_api.h`.

**What is NOT realistic right now:** Skyrim-style total conversions or building brand-new dungeons and boss AI from scratch, since core scripts, collision meshes, and enemy AI still live in proprietary Sacnoth/Nautilus binary formats.

## Quick Start

1. Double-click **`Launch Mod Studio.cmd`** in your Nocturne root folder (uses the bundled portable Python automatically; no system Python install required).
2. Or launch directly from the command line:
   ```powershell
   .\tools\portable\python\python.exe scripts\nocturne_mod_studio.py --install-dir . --game sh2-covenant
   ```
3. Works on **Windows 10/11 64-bit desktops and laptops** (AMD, Intel, NVIDIA; zero vendor-specific dependencies).

## 8-Tab Workbench Overview

| Tab | Purpose |
|---|---|
| **1. Rules & Presets** | Visual no-code rule builder for HP/MP/Cash/Ring hooks and starter presets across all 4 games. |
| **2. Lua IDE & Settings** | Embedded **Lua 5.4** script editor with syntax validation, semantic API snippets, and configurable `mod.json` settings UI. |
| **3. Memory Patches (`.pnach`)** | Structured Layer 2 `.pnach` table editor for mod-bundled memory patches. |
| **4. Assets & Layers** | Scaffolds all 4 mod layers (`files/`, `textures/`, `video/`, `models/`, `patches/`, `scripts/`, `plugins/`) and exports `.nocturne-mod` `.zip` archives. |
| **5. RAM Map & C++ SDK** | Verified Émigré Collection RAM address reference plus 1-click Layer 4 C-API (`NocturneModApiV1`) `.dll` plugin scaffold generator. |
| **6. Conflicts & Dev Tools** | Cross-mod conflict scanner and `--mod-dev` launcher (`F9` hot-reload, `F10` Live Modder Inspector). |
| **7. Cheats Studio** | Drop-in PS2 `.pnach` (`[Sections]`, `00/10/20/30/40/60/D0/D1/E0/E1`) & PS1 *Koudelka* GameShark `.txt`/`.cht` (`30/80/50/D0-D3/E0-E3`) editor, opcode validator, static `.text` code-patch detector, and direct saver to `games/<slug>/cheats/`. |
| **8. PCSX2 `.DDS` Converter** | Frontend for `scripts/pcsx2_pack_convert.py` + native multi-threaded `engine/nfg_texconv.exe` to convert PCSX2 `.dds`/`.png` HD texture packs (RGBA8/BGRA8 + BC1-BC7) into Nocturne hash format inside `games/<slug>/texture_packs/`. |

## Architecture (In-Repo Modular Layout)

- `scripts/nocturne_mod_studio.py`: Zero-dependency stdlib HTTP server + embedded web app UI (`Launch Mod Studio.cmd` entry point).
- `tools/mod_studio/cheats_helper.py`: PS2 `.pnach` & PS1 GameShark `.txt` validator/scanner matching `host/cheat_engine.hpp`.
- `tools/mod_studio/pack_helper.py`: Bridge to `scripts/pcsx2_pack_convert.py` & `engine/nfg_texconv.exe`.
- `docs/MODDING_GUIDE.md`: Full 4-layer Mod Engine & Lua 5.4 API reference.

## Running Tests

```powershell
.\tools\portable\python\python.exe tests\mod_studio_test.py
.\tools\portable\python\python.exe tests\texconv_test.py --texconv engine\nfg_texconv.exe
.\build\engine\mod_engine_test.exe
```
