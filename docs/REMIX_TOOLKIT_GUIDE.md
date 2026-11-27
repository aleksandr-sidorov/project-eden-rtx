# Hands-On Guide: NVIDIA RTX Remix Toolkit (for SWEs)

You already know TypeScript, React, DOM trees, CSS cascading, and Vite HMR. **OpenUSD + RTX Remix Toolkit** uses the exact same mental models under different names!

## 1. Mental Model Translation (FE Dev → RTX Remix)

| Frontend / Web Concept | RTX Remix / OpenUSD Equivalent |
|---|---|
| DOM Snapshot of a live page | **Capture (`capture_*.usd`)** — a frozen 3D frame exported from the running game |
| CSS selectors (`.btn-primary`) | **Asset Hashes (`mat_1C1EFB0DECE0E139`, `mesh_61BAEDB933802CE8`)** — stable 64-bit IDs derived from vertex/texture data |
| CSS Cascade / Override stylesheet | **USD `mod.usda` + `subLayers`** — non-destructive layers stacked on top of the game's base scene (`over "RootNode" { ... }`) |
| Component props (`<Material metallic={1} />`) | **AperturePBR Shader Inputs** (`inputs:metallic_constant = 1.0`, `inputs:reflection_roughness_constant = 0.0`) |
| Vite Hot Module Replacement (HMR) | **Remix Live File-Watch** — saving `mod/mod.usda` or any sublayer in `mod/layers/` reloads live inside the running game! |
| Chrome DevTools Element Inspector | **RTX Remix Toolkit Viewport + `Alt + X` Overlay** — click any surface in 3D to inspect its mesh/material hash and edit PBR props live |

---

## 2. How Our Project Connects to RTX Remix Toolkit

Because `tools/setup_runtime.py` creates an NTFS junction:
```text
runtime\rtx-remix\mods\eden_base\   ──▶   D:\Projects\project-eden-rtx\mod\
```
anything you edit in **RTX Remix Toolkit** (or in VS Code / agent edits) inside `D:\Projects\project-eden-rtx\mod\` immediately appears in:
1. **Git** (`git diff` shows clean readable `.usda` diffs!)
2. **The live running game** (`Launch_Remix.bat`) via Remix's file watcher!

---

## 3. Step-by-Step: Your First Toolkit Workflow (Milestone 1)

### Step A — Capture a Clean Scene Frame
1. Launch `Launch_Remix.bat`.
2. Reach the target scene (e.g., **Main Menu**, or **Bathroom Mirror**, or **UPA Office**).
3. Press **`Alt + X`** → **Enhancements** → temporarily **uncheck `Enable Enhanced Assets`** (so Remix captures raw base geometry/textures cleanly).
4. In `Alt + X` → **Developer Settings** (or **Game Setup → Capture**), click **Capture Scene**.
   - Remix saves `runtime\rtx-remix\captures\capture_YYYY-MM-DD_HH-MM-SS.usd`.
5. **Re-check `Enable Enhanced Assets`** right after capturing so your mod loads again!

### Step B — Open Our Mod in RTX Remix Toolkit
1. Open the **NVIDIA RTX Remix** app (installed via NVIDIA App).
2. First time only, click **New** → choose **Edit** (*"Create a project to edit an existing mod"* — do **not** use **Create**, which makes a duplicate blank `mod.usda`):
   - **Project File Location:** `D:\Projects\project-eden-rtx\toolkit_project\project_eden.usda` *(gitignored local wrapper so Toolkit's generated `deps/` symlinks stay out of `mod/`)*
   - **Remix Directory:** `D:\Projects\project-eden-rtx\runtime\rtx-remix`
   - **Mod to Edit:** `eden_base` (`runtime\rtx-remix\mods\eden_base\mod.usda` → junctioned to `D:\Projects\project-eden-rtx\mod\mod.usda`)
   - **Capture stage:** select a capture from `D:\Projects\project-eden-rtx\runtime\rtx-remix\captures\capture_*.usd`
   *(Next time, simply click **Open** or **Resume** to reopen `toolkit_project\project_eden.usda`!)*
3. Open the **Layers** panel (think: git branches / CSS layers!):
   - You'll see `mod.usda` with our sublayers: `intro_lights.usda`, `menu_lights.usda`, `shared_materials.usda`.
   - **Always set the right sublayer as the Edit Target** (e.g. `menu_lights.usda` when placing Main Menu lights) before creating lights or editing materials so diffs stay clean and modular!

### Step C — Placing Physical Path-Traced Lights (Key Concept: Mesh Anchoring!)
> **Critical Remix rule:** Game scenes change when you switch levels or cutscenes. If you put a light directly at `/RootNode/lights/`, it floats in *every* level forever!
> Instead, **attach (anchor) lights as children of a static `mesh_<HASH>`** unique to that room (e.g., the bathroom wall mesh or a Main Menu skyscraper mesh). Then Remix automatically spawns that light *only* when that exact room is on screen, in that room's exact coordinate frame!

1. Click a static wall/ceiling mesh in the Toolkit viewport to select its `mesh_<HASH>`.
2. In the **Selection / Asset Replacements** panel, click **Add Light** → choose:
   - **`RectLight`** for ceiling fluorescent strips, windows, glowing monitors.
   - **`SphereLight`** for exposed bulbs, streetlamps, vehicle headlights.
   - **`DiskLight`** for recessed ceiling spotlights / downlights.
   - **`DistantLight`** (use sparingly!) for moon/sky directional light on outdoor scenes like the Main Menu.
3. Move/scale the light in the 3D viewport (Remember Project Eden scale: **`~40 units ≈ 1 meter`**! A 1.2 m fluorescent tube is ~`48 × 6` units).
4. Press **`Ctrl + S`** to save the sublayer — if `Launch_Remix.bat` is open with `Enable Enhanced Assets` checked, watch the lighting update live in-game!

### Step D — Replacing a Material with CC0 PBR or ComfyUI Textures
1. Click any surface in the Toolkit viewport → inspect its `mat_<HASH>`.
2. In **Material Properties**:
   - Assign **Albedo** (`.dds` or `.png` — Toolkit auto-ingests PNG/TGA into BC7 `.dds`!), **Roughness**, **Normal**, and **Metallic** maps.
   - For emissive windows/screens: toggle **Enable Emission = True**, set **Emissive Intensity** (start low: `2.0–15.0`) and **Emissive Mask / Color**.
3. Save (`Ctrl + S`) and check `git status` — `.usda` stays clean text, `.dds` is automatically tracked by Git LFS!

---

## 4. Helpful Toolkit Tips & Gotchas
- **Fallback Light Mode (`config/rtx.conf`):** Right now `rtx.fallbackLightMode = 2` (Always ON) so unlit rooms aren't pitch black. As soon as you author real USD lights for a scene, test with `rtx.fallbackLightMode = 1` (*Only when no lights exist*) in `Alt + X` so the temporary camera flashlight turns OFF in scenes that have real lights!
- **Normal Map Encoding:** Most CC0 PBR packs (ambientCG, Poly Haven) provide OpenGL (`_NormalGL`) and DirectX (`_NormalDX`) normal maps. When using RTX Remix Toolkit's Asset Ingestion, it automatically converts to Remix's octahedral normal format.
- **Keep Captures Gitignored:** Captures live in `runtime/rtx-remix/captures/` and are never committed to Git.
