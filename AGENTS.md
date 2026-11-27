# AGENTS.md — Operating Guide for Project Eden RTX Remix

This document gives AI coding agents everything needed to pick up a scoped GitHub Issue and work safely and effectively in a fresh session without context rot.

## 1. Project Mission & Constraints
- **Target game:** *Project Eden* (2001, Core Design, GOG release, 32-bit x86 Direct3D 8.0a + DirectInput 7).
- **Hardware / environment:** Windows 11, RTX 5070 Ti (16 GB VRAM), 4K display (`3840x2160` @ 150% DPI), NVIDIA RTX Remix Runtime `1.6.1` (x86 bridge) + RTX Remix Toolkit (installed via NVIDIA App), VS 2019 BuildTools x86 (`vcvars32.bat`), Python 3, Git + Git LFS, `gh` CLI.
- **Hard Rule #1 — Vanilla Isolation:** **NEVER** modify files inside the vanilla GOG install (`D:\GOGGames\Project Eden`) or overwrite the user's vanilla Windows Registry graphics settings. All Remix execution happens strictly inside `runtime/` (gitignored), linked to vanilla via NTFS junctions/hardlinks, with Remix-specific graphics settings injected in memory by `src/d3d8_shim/d3d8_shim.cpp`.
- **Hard Rule #2 — No Slop / High Visual Bar:** Do not settle for glitchy geometry, washed-out lighting, or generic AI-slop textures. Use authentic CC0 real-world PBR packs (ambientCG / Poly Haven) for generic architectural surfaces and ComfyUI only for unique in-world graphics (UPA signage, logos, suits, faces) with faithful PBR maps.
- **Hard Rule #3 — Co-Pilot Learning Style:** The user is an experienced Frontend SWE (TypeScript/React) learning 3D graphics, Direct3D, USD, PBR, and RTX Remix Toolkit hands-on. Briefly explain non-obvious game-dev concepts (draw calls, view/world matrices, USD composition/sublayers, PBR roughness/metallic, BVH Z-fighting) when introducing changes, and guide them through RTX Remix Toolkit GUI steps rather than bypassing their learning.
- **Hard Rule #4 — External Communications:** Always show drafts to the user for approval before creating/commenting on public GitHub Issues/PRs or pushing externally.
- **Hard Rule #5 — Zero Copyrighted/Proprietary Assets in Git:** Never commit GOG game files (`Eden.exe`, `Levels/`, `Images/`, `Sounds/`, `Movies/`), NVIDIA Remix binaries (`.trex/`, `d3d9.dll`, `d3d8to9.dll`), or raw `rtx-remix/captures/`. Only commit our code, configs, docs, USD mod layers, and authored/CC0 replacement textures (tracked via Git LFS).

## 2. Repository Map
| Path | Purpose | Tracked in Git? |
|---|---|---|
| `src/d3d8_shim/` | 32-bit C++ Direct3D 8 compatibility shim (`d3d8.dll`) | Yes |
| `config/rtx.conf` | Remix rendering/compatibility config (hardlinked → `runtime/rtx.conf`) | Yes |
| `config/bridge.conf` | Remix x86 bridge config (hardlinked → `runtime/.trex/bridge.conf`) | Yes |
| `mod/mod.usda` | Root USD mod stage composing modular sublayers in `mod/layers/` | Yes |
| `mod/layers/` | Per-scope USD layers (`shared_materials.usda`, `menu_lights.usda`, `intro_lights.usda`, …) | Yes |
| `mod/textures/` | Authored PBR `.dds` replacement textures | Yes (Git LFS) |
| `mod/materials/` | AperturePBR `.mdl` shader definitions required by Remix | Yes |
| `tools/` | Python setup, launcher, DI7 patcher, and pure-Python USDC capture inspector | Yes |
| `workflows/` | ComfyUI workflows & texture conversion scripts | Yes |
| `docs/` | Architecture, Art Bible, Toolkit Guide, GameDev Glossary, Milestone Roadmap | Yes |
| `runtime/` | Isolated Remix execution folder (junctioned to vanilla GOG + `mod/`) | **No (gitignored)** |

## 3. Current Scope & Milestones
- **Active Milestone — Milestone 1: Main Menu & Intro Sequence**
  - Scope: Main Menu background megacity, Bathroom mirror retina-scan sequence, UPA briefing office, security corridor, armored UPA truck exterior/garage.
  - Goal: Replace temporary camera-attached fallback lighting with real physical USD lights, upgrade key surfaces with CC0 PBR + targeted ComfyUI textures, and polish the mirror/vent fan.
- **Next Milestone — Milestone 2: Level 1 (St. Lucia's / Real Meat Plaza & Interior)**
  - Deferred until Milestone 1 meets visual quality bar.
- Check open GitHub Issues (`gh issue list`) and [docs/MILESTONE_1_ISSUES.md](docs/MILESTONE_1_ISSUES.md) before starting work.

## 4. Build, Run & Debug Commands
```powershell
# 1. Build 32-bit d3d8.dll compatibility shim and deploy to runtime\d3d8.dll
cmd /c "src\d3d8_shim\build.bat"

# 2. (Re-)verify runtime junctions/hardlinks (non-destructive, zero vanilla edits)
python tools\setup_runtime.py

# 3. Inspect a Remix USDC capture without needing pxr/OpenUSD installed
python tools\inspect_capture.py runtime\rtx-remix\captures\<capture>.usd

# 4. Launch Project Eden under RTX Remix (1920x1080 windowed, -nomovies)
.\Launch_Remix.bat
```

### Live Runtime Diagnostic Hotkeys (built into `d3d8.dll`)
- **`Alt + X`** — NVIDIA RTX Remix overlay (check **Enhancements → Enable Enhanced Assets** when testing `mod/`; uncheck temporarily only when taking raw captures).
- **`F7`** — Toggle stencil-mirror conversion + mirror-pass anti-culling + coplanar glass-overlay skip (default ON).
- **`F8`** — Toggle `SET_VIEW = Identity` world-space character remapping (default ON).
- **`F9`** — Toggle 3D `XYZRHW` un-projection into world space (default ON).
- **`F10`** — Dump full D3D8 draw-call trace of the next frame to `runtime/rtx-remix/logs/eden_d3d8_shim.log`.

## 5. Critical Engine & Remix Invariants (Do Not Regress!)
Read [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) before modifying `d3d8_shim.cpp` or `rtx.conf`. Key non-obvious facts:
1. **Coordinate system:** Project Eden world space is **Z-up** (`~40 units ≈ 1 meter`). Normal `D3DTS_VIEW` has `det3x3 = -1.0` with `D3DCULL_CW (2)`; planar stencil mirrors flip to `det3x3 = +1.0` with `D3DCULL_CCW (3)`.
2. **Pre-transformed 3D transparent meshes (`XYZRHW`):** Core Design draws 3D transparent geometry (iron gates, grates, vents, glass, sparks) as pre-transformed `D3DFVF_XYZRHW` with `zEn=1` and perspective `rhw`. `d3d8_shim.cpp` un-projects these back into true 3D `D3DFVF_XYZ` while leaving 2D HUD/menus (`zEn=0, rhw=1`) as `XYZRHW` for `rtx.preTransformedVerticesIsUI = True`.
3. **View-space skinned characters (`SET_VIEW = Identity`):** Characters are CPU-skinned into view space and drawn with `D3DTS_VIEW = Identity`. `d3d8_shim.cpp` remaps `WORLD' = WORLD * inv(V_cam)`, `VIEW' = V_cam`, allowing `rtx.skyAutoDetect = 0` so characters cast grounded shadows and rooms never turn into fake skyboxes.
4. **Planar mirrors:** `d3d8_shim.cpp` converts the 5-triangle stencil-mask polygon into an opaque 3D mesh textured with our unique `4x4` sentinel texture (hash **`1C1EFB0DECE0E139`**), overridden in `mod/layers/shared_materials.usda` (`metallic=1.0, roughness=0.0`). It skips coplanar transparent glass overlays (Z-fighting) and deduplicates Pass 2 (`V_mirror`) to recover behind-the-camera frustum-culled objects (like the spinning bathroom vent fan!).
5. **In-memory registry isolation:** `d3d8_shim.cpp` IAT-hooks `ADVAPI32.dll` registry reads/writes on `GfxHardware\...\HAL 888` so Remix always receives `DrawFog=0`, `TEXTURE_LIGHTMAP=0`, `LEVELS=0`, `Aspect_16_9=0`, `1920x1080x32` in memory without modifying vanilla HKCU settings.
6. **DirectInput 7 100% CPU hang fix:** Official Remix 1.6.1 `d3d9.dll` passes `cbObjectData=20` (DX8) to DX7 `GetDeviceData` (expects `16`), causing an infinite `DIERR_INVALIDPARAM` loop (reported upstream: [NVIDIAGameWorks/rtx-remix#1136](https://github.com/NVIDIAGameWorks/rtx-remix/issues/1136)). `tools/patch_remix_di7.py` applies the 2-byte fix cleanly.

## 6. Agent Session Workflow
1. Pick ONE scoped GitHub Issue (or confirm the issue with the user).
2. Read only the relevant files (`docs/ART_BIBLE.md`, `mod/layers/<target>.usda`, `src/d3d8_shim/d3d8_shim.cpp`).
3. Keep USD changes modular inside `mod/layers/*.usda` (never dump everything into `mod.usda`).
4. Verify builds (`src/d3d8_shim/build.bat`), check `runtime/rtx-remix/logs/remix-dxvk.log` & `eden_d3d8_shim.log` after user tests, and update `docs/` if you discover a new engine quirk or texture hash.
5. Commit cleanly with descriptive messages referencing the issue (`Refs #<id>` / `Closes #<id>`).
