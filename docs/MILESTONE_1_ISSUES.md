# Milestone 1: Main Menu & Intro Sequence — Scoped Issue Plan

Each issue below is sized for **one clean agentic / co-pilot session** with clear scope and acceptance criteria.

---

## Issue #1 — Verify Isolated Runtime & Vanilla GOG Restoration
- **Labels:** `infrastructure`, `milestone-1`
- **Goal:** Confirm vanilla `D:\GOGGames\Project Eden` runs untouched with authentic 2001 lighting (`DrawFog=1`, `TEXTURE_LIGHTMAP=1`), while `D:\Projects\project-eden-rtx\Launch_Remix.bat` runs cleanly from `runtime/` with in-memory registry isolation (`REG [OVERRIDE-READ]` confirmed in `eden_d3d8_shim.log`) and live-synced `mod/mod.usda` sublayers.
- **Acceptance Criteria:**
  - Vanilla GOG launch renders original 2001 lightmaps & fog cleanly.
  - Remix launch loads `mod/mod.usda` + `mod/layers/shared_materials.usda` and shows the crisp path-traced bathroom mirror.
  - `runtime/rtx-remix/logs/eden_d3d8_shim.log` confirms `ADVAPI32` registry overrides active (`6/6`).

## Issue #2 — Main Menu: Capture & Physical Megacity Lighting (`menu_lights.usda`)
- **Labels:** `lighting`, `toolkit`, `milestone-1`
- **Goal:** Fix the pitch-black Main Menu background by capturing the Main Menu scene and authoring moody 2001 cyberpunk lighting in `mod/layers/menu_lights.usda` using RTX Remix Toolkit (guided hands-on session!).
- **Acceptance Criteria:**
  - Clean Main Menu capture taken into `runtime/rtx-remix/captures/`.
  - Skyscraper lit-window textures given controlled emissive overrides (`enable_emission = true`).
  - Directional rim / city-canyon lights anchored to static Main Menu mesh hashes so the megacity architecture reads clearly behind the *PROJECT EDEN* logo without washing out the moody dark vibe.
  - Works cleanly with `rtx.fallbackLightMode = 1` (camera flashlight off when scene lights exist).

## Issue #3 — Intro Bathroom: Physical Fluorescent Lighting & Vent Fan Polish (`intro_lights.usda`)
- **Labels:** `lighting`, `shim`, `toolkit`, `milestone-1`
- **Goal:** Replace the temporary camera flashlight in the opening bathroom/mirror sequence with overhead cool-white fluorescent `RectLight`s anchored to the bathroom ceiling, add subtle light to the back vent shaft, and verify why only the fan ring (check blades/animation) appeared inside the vent duct.
- **Acceptance Criteria:**
  - Carter's face & white armor are naturally exposed (zero blown-out highlights or overcast flatness) in both close-up mirror zoom and wide sink shot.
  - Lockers, blue tiles, and ceiling are cleanly illuminated by physical ceiling fixtures.
  - Spinning vent fan blades (if separate draw/animation) confirmed visible inside the back vent shaft in the mirror reflection.

## Issue #4 — Intro Office, Security Corridor & Armored Truck Garage Lighting (`intro_lights.usda`)
- **Labels:** `lighting`, `toolkit`, `milestone-1`
- **Goal:** Author physical USD lights for the remaining 3 intro cutscene rooms (UPA Briefing Office, `"URBAN AID UNIT"` Security Corridor, Armored Truck Garage) so the entire intro plays seamlessly with `rtx.fallbackLightMode = 1`.
- **Acceptance Criteria:**
  - Briefing Office: warm desk lamp + cool city window spill separating the commander & 4 squad members cleanly.
  - Security Corridor: warm overhead industrial strip lights + subtle backlit `"URBAN AID UNIT"` sign.
  - Armored Truck Garage: overhead concrete bay strips + real truck headlights & taillights.

## Issue #5 — Milestone 1 PBR Materials (Pass 1): CC0 Architectural Surfaces
- **Labels:** `materials`, `cc0-pbr`, `milestone-1`
- **Goal:** Establish our CC0 PBR texture ingestion workflow (ambientCG / Poly Haven → RTX Remix Toolkit BC7 `.dds` in `mod/textures/` via Git LFS) and upgrade the highest-impact generic architectural surfaces in the Main Menu & Intro:
  - Bathroom blue wall tiles & floor tiles
  - Bathroom painted steel lockers
  - Garage concrete & rusted iron gate frame
  - Armored truck rubber tires & painted steel hull
- **Acceptance Criteria:**
  - At least 5–8 key architectural materials upgraded with real Albedo/Roughness/Normal/Metallic maps.
  - Noticeable tactile depth under path-traced lights with zero plastic sheen or tiling seams.
  - `.dds` textures cleanly tracked by Git LFS.

## Issue #6 — Milestone 1 PBR Materials (Pass 2): Local ComfyUI Pipeline for Unique Game Graphics
- **Labels:** `materials`, `comfyui`, `milestone-1`
- **Goal:** Set up a reproducible local ComfyUI workflow on the RTX 5070 Ti (`workflows/`) for faithful upscaling + PBR map extraction (Normal/Roughness/Metallic) on unique in-world graphics that CC0 packs cannot replace:
  - `"URBAN AID UNIT"` corridor sign & `"SECURITY"` chest emblem
  - Bathroom diamond wall panels & retina scanner monitor
  - UPA squad armor decals & Carter's suit detail
- **Acceptance Criteria:**
  - Reusable ComfyUI workflow JSON documented and saved in `workflows/`.
  - Upgraded unique textures preserve 100% of Core Design's original typography, colors, and identity (zero AI-slop artifacts).

## Issue #7 — Shim Cleanup & Milestone 1 Regression Pass
- **Labels:** `shim`, `qa`, `milestone-1`
- **Goal:** Disable automatic per-run frame dumps in `d3d8_shim.cpp` (keep `F10` on-demand so runtime logs stay tiny and frame pacing is butter-smooth), run a full end-to-end playthrough from Main Menu → Intro → Level 1 handoff, and verify vanilla GOG still runs untouched.
- **Acceptance Criteria:**
  - Full Main Menu + Intro runs smoothly at `1920x1080` with zero visual glitches, zero flickering, balanced moody lighting, and upgraded PBR materials.
  - Ready to open Milestone 2: Level 1 (St. Lucia's / Real Meat Facility).
