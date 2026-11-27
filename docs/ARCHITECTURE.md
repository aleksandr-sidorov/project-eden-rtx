# Technical Architecture — Project Eden RTX Remix

## 1. Execution & Isolation Architecture

To keep the original GOG installation (`D:\GOGGames\Project Eden`) 100% playable as authentic 2001 Project Eden, RTX Remix runs strictly inside the gitignored `runtime/` directory:

```
D:\GOGGames\Project Eden\          (UNTOUCHED VANILLA GOG INSTALL)
├── Eden.exe                       <-- NTFS hardlink --- runtime\Eden.exe
├── title.edf                      <-- NTFS hardlink --- runtime\title.edf
├── Levels\  Images\  Sounds\      <-- NTFS junction --- runtime\{Levels,Images,Sounds,Movies}\
├── Launch_Vanilla_NoMovies.bat    (Vanilla launcher with -nomovies)
└── HKCU\...\Project Eden\1.0\...  (Authentic vanilla registry: DrawFog=1, TEXTURE_LIGHTMAP=1)

D:\Projects\project-eden-rtx\      (GIT REPOSITORY)
├── config\rtx.conf                <-- NTFS hardlink --- runtime\rtx.conf
├── config\bridge.conf             <-- NTFS hardlink --- runtime\.trex\bridge.conf
├── mod\                           <-- NTFS junction --- runtime\rtx-remix\mods\eden_base\
├── src\d3d8_shim\d3d8_shim.cpp    --- compiles to ----> runtime\d3d8.dll
└── runtime\                       (GITIGNORED)
    ├── d3d8.dll                   (Our 32-bit compatibility shim)
    ├── d3d8to9.dll                (NVIDIA Remix D3D8 -> D3D9 translator)
    ├── d3d9.dll                   (NVIDIA Remix 1.6.1 x86 bridge client + 2-byte DI7 fix)
    └── .trex\d3d9.dll             (NVIDIA Remix 1.6.1 64-bit Vulkan path-tracing runtime)
```

Because Windows loads DLLs from the directory of the launched executable path (`runtime\Eden.exe`), launching from `runtime\` loads our `d3d8.dll` → `d3d8to9.dll` → `d3d9.dll` → `.trex\d3d9.dll` pipeline while launching from `D:\GOGGames\Project Eden\Eden.exe` runs pure vanilla Direct3D 8!

### In-Memory Registry Isolation (`src/d3d8_shim/d3d8_shim.cpp`)
Both vanilla and Remix `Eden.exe` read graphics settings from `HKCU\Software\Core Design\Project Eden\1.0\GfxHardware` (specifically `GfxCard`, `<AdapterGUID>\D3DDevice`, and `<AdapterGUID>\HAL 888`).
- **Dual-GUID & startup-order quirk:** `Eden.exe` opens `GfxHardware` *before* loading `d3d8.dll`, caches the `HKEY`, and later validates `GfxCard` against `IDirect3D8::GetAdapterIdentifier(0)`. Vanilla D3D8 and DXVK/RTX Remix report *different* adapter GUIDs — so after launching vanilla, Remix previously saw a `GfxCard` GUID mismatch and skipped `HAL 888` entirely (falling back to `1024x768`, `DrawFog=1`, `TEXTURE_LIGHTMAP=1`).
- Vanilla needs `DrawFog=1` and `TEXTURE_LIGHTMAP=1` (and its own `GfxCard` GUID) to look authentic.
- RTX Remix needs `DrawFog=0` (prevents Core Design's 2-pass coplanar Z-fighting fog mesh), `TEXTURE_LIGHTMAP=0`, `TEXTURE_BUMP=0`, `TEXTURE_ENVIROMENT=0`, `LastFrameEffects=0`, `LEVELS=0` (full-res textures), `Aspect_16_9=0` (Hor+ widescreen), `CharacterReduction=65535`, and a valid `1920x1080x32` display mode (`Refresh` dynamically matched via `EnumAdapterModes`).
- On `DLL_PROCESS_ATTACH`, `d3d8.dll` IAT-hooks `Eden.exe`'s `ADVAPI32.dll` (`RegOpenKeyA`, `RegCreateKeyA`, `RegCreateKeyExA`, `RegQueryValueExA`, `RegSetValueExA`, `RegCloseKey`). Inside `Direct3DCreate8`, it queries Remix's live adapter GUID, `VendorId`, `DeviceId`, and `1920x1080` refresh rate, then intercepts `GfxCard`, `D3DDevice`, and all Remix graphics settings **strictly in memory** while blocking writes to `GfxCard` and graphics overrides. Vanilla's HKCU registry stays 100% untouched.

---

## 2. Rendering Pipeline & Core Design 2001 Quirks Solved

```
Eden.exe (32-bit D3D8 + DI7)
  │
  ▼
runtime\d3d8.dll (src/d3d8_shim/d3d8_shim.cpp)
  ├── 1. ADVAPI32 IAT hooks: in-memory Remix graphics settings
  ├── 2. 3D XYZRHW un-projection (F9): restores 3D transparent meshes (gates, vents, glass)
  ├── 3. SET_VIEW=Identity remapping (F8): moves CPU-skinned characters into real world space
  ├── 4. Planar stencil-mirror conversion + anti-culling + glass-overlay skip (F7)
  └── 5. Per-frame draw call trace dumper (F10 -> runtime/rtx-remix/logs/eden_d3d8_shim.log)
  │
  ▼
runtime\d3d8to9.dll (D3D8 -> D3D9 fixed-function translation)
  │
  ▼
runtime\d3d9.dll (RTX Remix 1.6.1 x86 bridge client + 2-byte DI7 fix [issue #1136])
  │
  ▼
runtime\.trex\d3d9.dll (64-bit Vulkan path tracer + OpenUSD mod loader)
```

### Coordinate System & Scale
- World space is **Z-up**.
- Scale is approximately **`40 units ≈ 1 meter`** (the armored UPA truck spans `z = 41.4` to `z = 141.2` ≈ 100 units ≈ 2.5 m).
- Normal camera `D3DTS_VIEW` maps Z-up world space into D3D8 view space with **`det3x3(V) = -1.0`** and uses `D3DCULL_CW (2)`.

### Shim Pass 1 — 3D `D3DFVF_XYZRHW` Un-Projection (`F9`)
- Project Eden submits both 2D UI (`zEn=0, sz=0, rhw=1`) and 3D transparent world meshes (iron gates, grates, vents, glass, particle strips: `zEn=1`, perspective `rhw != 1`) using pre-transformed `D3DFVF_XYZRHW` vertices.
- Because `rtx.preTransformedVerticesIsUI = True` treats all `XYZRHW` geometry as 2D HUD overlays, 3D transparent meshes originally floated on the glass of the screen.
- Our shim shadows VBs/IBs on Lock/Unlock, classifies perspective `XYZRHW` draws as 3D, multiplies screen coordinates back through `inv(V_3D * P_3D)` in double precision, and resubmits them as standard world-space `D3DFVF_XYZ` via `DrawIndexedPrimitiveUP` / `DrawPrimitiveUP`.

### Shim Pass 2 — View-Space Character Remapping (`F8`)
- Core Design skins characters on the CPU directly into camera view space and renders them with `D3DTS_VIEW = Identity` and `D3DTS_WORLD = Identity`.
- Without fixing this, RTX Remix sees two cameras per frame (`V_cam` for rooms, `Identity` for characters), causing `rtx.skyAutoDetect = 1` to misclassify entire rooms as skyboxes and breaking character shadows/reflections.
- Our shim remaps Identity-View draws into world space (`WORLD' = WORLD * inv(V_cam)`, `VIEW' = V_cam`), unifying the entire frame under a single world-space camera and allowing `rtx.skyAutoDetect = 0`.

### Shim Pass 3 — Planar Stencil-Buffer Mirrors (`F7`)
Project Eden renders planar mirrors (such as the intro bathroom mirror) in 5 steps:
1. Pass 1 (`CLEAR 0x2`, `V_real`, `det = -1.0`, `CULL_CW`): Draws the room leaving an open hole at the mirror.
2. `CLEAR 0x4` (stencil clear).
3. Draws a 5-triangle stencil-mask polygon (`fvf=0x1c2, aB=1(ZERO/ONE), stEn=1, zF=GREATEREQUAL`) defining the mirror surface.
4. Draws a full-screen Z-clear quad (`DP`, `sz=0.99999`) inside the stencil, switches to reflected camera `V_mirror` (`det = +1.0`, `CULL_CCW`), and re-draws the room + behind-camera objects.
5. Draws a full-screen coplanar alpha-blended mirror-glass glaze quad (`DIP [3D]`, `XYZRHW`) on the exact mirror plane.

Our shim converts this cleanly for real-time path tracing:
- **Step 3 → Physical Mirror Mesh:** Forces `COLORWRITEENABLE=0xF`, `CULLMODE=NONE`, `ALPHABLENDENABLE=0`, `ZFUNC=LESSEQUAL`, and binds a lazily created unique `4x4` sentinel texture (hash **`1C1EFB0DECE0E139`**), overridden in `mod/layers/shared_materials.usda` to `metallic=1.0, roughness=0.0`. Computes the mirror's exact 3D world-space plane `(nx, ny, nz, d)`.
- **Step 4 → Deduplicated Anti-Culling:** Keeps Remix locked on `V_real`, skips any Pass 2 mesh already drawn in Pass 1 (zero coplanar duplicates), and submits behind-the-camera-only meshes (frustum-culled from Pass 1, such as the spinning bathroom vent fan!) in real world space with flipped culling (`CCW -> CW`).
- **Step 5 → Coplanar Glass Skip:** Skips transparent `DIP [3D]` quads whose un-projected vertices lie within `1.5` world units of the mirror plane, eliminating mirror Z-fighting.

---

## 3. DirectInput 7 Upstream Bug Fix
RTX Remix 1.6.1's 32-bit bridge client (`d3d9.dll`) passes `cbObjectData = 20` (`0x14`, DX8 `DIDEVICEOBJECTDATA`) to DirectInput 7's `GetDeviceData` (which requires `16` / `0x10`), spinning forever on `DIERR_INVALIDPARAM` at 100% CPU.
- Upstream bug: [NVIDIAGameWorks/rtx-remix#1136](https://github.com/NVIDIAGameWorks/rtx-remix/issues/1136)
- Reproducible patcher: `tools/patch_remix_di7.py` (patches offsets `0x59f62` and `0x59f91` from `0x14` → `0x10`).

---

## 4. USD Mod Layer Composition
`mod/mod.usda` composes modular sublayers (strongest first in OpenUSD `subLayers` order):
1. `layers/intro_lights.usda` — Milestone 1 intro cutscene lights & scene-specific tweaks
2. `layers/menu_lights.usda` — Milestone 1 main menu megacity lights & emissive windows
3. `layers/shared_materials.usda` — Cross-scene materials (e.g., sentinel mirror `mat_1C1EFB0DECE0E139`)

Future milestones add clean scene layers (`layers/level1_lights.usda`, `layers/level1_materials.usda`) without bloating or causing merge conflicts in `mod.usda`.
