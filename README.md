# Project Eden — RTX Remix Mod

A full path-traced remastering project for **Project Eden** (2001, Core Design) built on **NVIDIA RTX Remix 1.6.1**, engineered to keep the original GOG installation 100% untouched while systematically upgrading lighting, PBR materials, and rendering compatibility.

## What's Working Today
- **Custom 32-bit `d3d8.dll` Compatibility Shim** ([src/d3d8_shim/d3d8_shim.cpp](src/d3d8_shim/d3d8_shim.cpp)):
  - Un-projects 3D `D3DFVF_XYZRHW` transparent geometry (iron gates, vents, glass, grates) back into true 3D world space while preserving 2D HUD & menus.
  - Remaps CPU-skinned view-space (`D3DTS_VIEW = Identity`) characters back into world space so every character casts grounded path-traced shadows and `rtx.skyAutoDetect = 0` works cleanly.
  - Converts Core Design's 2001 planar stencil-buffer mirrors into real 4K path-traced mirrors (sentinel material hash `1C1EFB0DECE0E139`), skips coplanar Z-fighting glass overlays, and recovers behind-the-camera frustum-culled meshes (like the bathroom vent duct/fan).
  - Isolates Remix graphics settings (`DrawFog=0`, `TEXTURE_LIGHTMAP=0`, `LEVELS=0`, `Aspect_16_9=0`, `1920x1080`) strictly in memory via `ADVAPI32.dll` IAT hooks so vanilla Project Eden's Windows Registry stays pristine.
- **DirectInput 7 Hang Patcher** ([tools/patch_remix_di7.py](tools/patch_remix_di7.py)): Fixes the RTX Remix 1.6.1 x86 DirectInput 7 `GetDeviceData` startup hang ([upstream issue #1136](https://github.com/NVIDIAGameWorks/rtx-remix/issues/1136)).
- **Modular USD Mod Structure** ([mod/mod.usda](mod/mod.usda)): Composed via clean per-scene sublayers (`shared_materials.usda`, `menu_lights.usda`, `intro_lights.usda`) live-linked into `runtime/`.

## Quickstart (Local Setup)
1. Install **Project Eden** from GOG (e.g. `D:\GOGGames\Project Eden`). Your vanilla install will **not** be modified.
2. Download official **NVIDIA RTX Remix 1.6.1 (x86)** release and extract `.trex/`, `d3d8to9.dll`, `d3d9.dll`, and `NvRemixLauncher32.exe` into `runtime/`.
3. Wire up NTFS junctions/hardlinks to your vanilla game & repo configs:
   ```powershell
   python tools\setup_runtime.py --gog-dir "D:\GOGGames\Project Eden"
   ```
4. Apply the 2-byte DirectInput 7 startup fix to `runtime\d3d9.dll`:
   ```powershell
   python tools\patch_remix_di7.py
   ```
5. Build the custom `d3d8.dll` shim (requires VS BuildTools x86):
   ```powershell
   cmd /c "src\d3d8_shim\build.bat"
   ```
6. Launch Project Eden with RTX Remix:
   ```powershell
   .\Launch_Remix.bat
   ```

## Documentation
- [AGENTS.md](AGENTS.md) — AI agent operating guide & invariants
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) — Rendering pipeline, engine quirks, and shim internals
- [docs/ART_BIBLE.md](docs/ART_BIBLE.md) — Visual direction (Moody 2001 British Cyberpunk) & hybrid CC0 PBR + ComfyUI strategy
- [docs/REMIX_TOOLKIT_GUIDE.md](docs/REMIX_TOOLKIT_GUIDE.md) — Hands-on guide to RTX Remix Toolkit (with SWE analogies)
- [docs/GAMEDEV_GLOSSARY.md](docs/GAMEDEV_GLOSSARY.md) — Living 3D graphics & USD glossary
- [docs/MILESTONE_1_ISSUES.md](docs/MILESTONE_1_ISSUES.md) — Milestone 1 (Main Menu & Intro) roadmap & scoped tasks

## License & Legal
Original source code, tooling, USD layers, and documentation in this repository are MIT-licensed. No copyrighted *Project Eden* game assets or NVIDIA RTX Remix binaries are included in this repository.
