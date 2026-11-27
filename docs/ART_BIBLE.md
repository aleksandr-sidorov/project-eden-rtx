# Art Bible — Project Eden RTX Remix

## 1. Visual Pillar: Faithful Moody 2001 British Cyberpunk
Project Eden's atmosphere sits at the intersection of *Blade Runner*, *Judge Dredd*, and gritty late-90s British industrial sci-fi (Core Design's signature brutalist concrete, weathered painted steel, clinical UPA facilities, and deep vertical megacity abyss).

**Guiding principles:**
- **Darkness with purposeful pools of light** — never wash scenes out with uniform ambient fill. Let shadows stay deep and readable, anchored by diegetic light sources (fluorescent fixtures, computer monitors, skyscraper window grids, armored-truck headlights, streetlamps).
- **Tactile material contrast** — pair matte damp concrete & rough rusted steel (`roughness 0.70–0.90`) against crisp reflective glass/mirrors (`roughness 0.0–0.08`), semi-gloss painted metal lockers (`roughness 0.35–0.50`), and subtle metallic sheen on UPA armor plating.
- **Zero AI-slop** — every replacement texture must look physically coherent at 4K without melted text, plastic sheen, or hallucinated micro-noise.

---

## 2. Hybrid Texture & Material Strategy (Anti-Slop Policy)

| Surface Category | Source | Pipeline |
|---|---|---|
| **Generic Architectural Materials** (concrete walls/floors, ceramic bathroom tiles, brushed/painted steel, rusted iron gates, glass, asphalt, rubber tires) | **CC0 real-world PBR libraries** ([ambientCG](https://ambientcg.com/), [Poly Haven](https://polyhaven.com/textures)) | Match original color palette & tiling scale; ingest Albedo + Roughness + Metallic + Normal via RTX Remix Toolkit (BC7/DXT `.dds`). |
| **Unique In-World Game Graphics** (UPA armor emblems, `"URBAN AID UNIT"` & `"SECURITY"` signage, locker numbers/grime, character faces & suits, monitors/screens, logo) | **Local ComfyUI (RTX 5070 Ti)** | Faithful low-denoise upscale preserving original typography & colors + dedicated PBR map generation (Normal + Roughness + Metallic) + manual review in-game. |
| **Special Optical Surfaces** (mirrors, emissive screens, glass, hologram vents) | **Procedural AperturePBR USD** | `AperturePBR_Opacity` (mirror: `metallic=1.0, roughness=0.0`; emissive screens: `enable_emission=true`) or `AperturePBR_Translucent` (refractive glass). |

---

## 3. Milestone 1 Lighting & Material Plan (Main Menu + Intro Sequence)

### Scene 1 — Main Menu (Megacity Skyline)
- **Current issue:** Pitch black background because temporary camera flashlight cannot reach distant skyscrapers.
- **Target look:** Dramatic vertical megacity canyon emerging from shadow:
  - Emissive skyscraper window grids (`enable_emission = true` on lit window textures — warm sodium amber & cool cyan accents).
  - Subtle cool blue-grey moon/sky `DistantLight` or directional rim lights grazing the brutalist concrete towers so building silhouettes read clearly behind the chrome *PROJECT EDEN* logo.
  - Warm glowing steam/exhaust accent near the central smoke plume.

### Scene 2 — Bathroom Mirror / Retina Scan (`CONNECTING TO SERVER` → `SYSTEM READY`)
- **Current issue:** Camera-attached flashlight overexposes Carter's face/shoulders while leaving the vent duct dark.
- **Target look:** Crisp, clinical institutional locker room:
  - Overhead cool-white `RectLight` fluorescent tubes mounted on the bathroom ceiling (anchored to the bathroom room mesh hash!) — evenly lighting Carter's face, the lockers, and the back wall naturally so the mirror reflection looks lifelike with zero white blowout.
  - Subtle red/cyan emissive glow on the retina scanner lens & display monitor.
  - Subtle rim/backlight inside the back vent shaft so the spinning fan blades read clearly in the mirror reflection.
  - Upgrade bathroom ceramic tiles, floor tiles, and painted steel lockers with crisp CC0 PBR maps (realistic grout normals & subtle satin reflections).

### Scene 3 — UPA Briefing Office (Credits)
- **Current issue:** Too dark behind the desk and silhouettes fade into black.
- **Target look:** Moody neo-noir executive briefing room:
  - Warm practical desk lamp light illuminating the commander behind the curved desk.
  - Cool city-light spill coming through the tall floor-to-ceiling vertical windows behind the desk.
  - Soft overhead recessed ceiling lights giving rim separation on the four UPA squad members (Carter, Minoko, Andre, Amber) and leather couches.

### Scene 4 — Security Corridor (`URBAN AID UNIT`)
- **Target look:** Gritty industrial corridor with warm-yellow overhead strip lights casting dramatic pools down the ribbed metal hallway onto the marching security guards and UPA recruits.
- Upgrade `"URBAN AID UNIT"` overhead sign to subtle emissive backlit signage + realistic metal corridor panels.

### Scene 5 — Armored UPA Truck Exterior & Garage Exit
- **Target look:** Heavy industrial concrete garage with cool overhead fluorescent bays, real glowing warm-white headlights & red taillights on the armored UPA truck (`91`), matte rubber tires, and weathered painted blue-steel hull armor (`metallic ~0.4–0.6, roughness ~0.45`).
