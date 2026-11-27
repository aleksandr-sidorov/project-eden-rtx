# Game Dev & Path Tracing Glossary (Living Doc)

Concise explanations of every 3D graphics, Direct3D 8, OpenUSD, and RTX Remix concept encountered in this project — framed with Software Engineering analogies.

---

### Draw Call (`DrawIndexedPrimitive` / `DrawPrimitive`)
A single GPU instruction saying *"render these N triangles using the currently bound vertex buffer, texture, shader/material, and transforms."*
- **FE analogy:** Like a single React commit painting a DOM subtree with one CSS class.
- Our `d3d8.dll` shim intercepts every draw call `Eden.exe` makes (`~95` per frame in the bathroom) before RTX Remix sees it.

### FVF (Flexible Vertex Format) — `XYZ` vs `XYZRHW`
A bitmask describing the struct layout of each vertex in a Direct3D 8 buffer:
- **`D3DFVF_XYZ`:** 3D coordinates `(x, y, z)` in object/world space that the GPU transforms through `World × View × Projection` matrices. RTX Remix needs this to build its 3D ray-tracing scene.
- **`D3DFVF_XYZRHW`:** Already-projected 2D screen pixel coordinates `(sx, sy, sz, 1/w)` ("Reciprocal Homogeneous W"). Used for 2D HUD/menus — *and* misused by 2001 engines like Project Eden for 3D transparent effects (gates, vents, glass). Our shim un-projects 3D `XYZRHW` back to `XYZ`.

### Model (World), View, and Projection Matrices
Three `4×4` matrices that turn a 3D model into pixels on screen:
1. **World (`D3DTS_WORLD`):** Where the object is positioned/rotated/scaled in the level (e.g., where the armored truck sits in the garage).
2. **View (`D3DTS_VIEW`):** Where the camera is and where it's looking (the inverse of the camera's world transform).
3. **Projection (`D3DTS_PROJECTION`):** The camera lens (FOV zoom, aspect ratio, near/far clipping planes).

### Matrix Determinant & Handedness (`det3x3`)
The determinant of the upper-left `3×3` rotation part of a matrix:
- **`+1` or `-1`:** Pure rigid rotation/reflection (no scaling).
- **Sign flip (`-1` ↔ `+1`):** Mirror reflection! Reflecting across a mirror plane flips triangle winding order (`CW` ↔ `CCW`), which is how our shim reliably detects Project Eden's 2001 stencil-mirror pass (`det` flips from `-1.0` to `+1.0`).

### Planar Stencil-Buffer Mirror (2001 Trick vs Path Tracing)
In 2001 GPUs couldn't trace reflection rays, so games faked mirrors by:
1. Punching a hole in the wall and drawing a mask into the **stencil buffer** (an 8-bit per-pixel bitmask).
2. Flipping the camera (`V_mirror`) to the other side of the mirror plane and re-drawing the whole room inside that stencil mask.
In **path tracing**, you don't fake it — you place a real solid mirror surface (`metallic = 1.0, roughness = 0.0`) and rays physically bounce off it! Because the 2001 game frustum-culls objects behind the camera (like the vent fan) during Pass 1, our shim deduplicates Pass 2 to recover behind-camera objects into real world space.

### BVH & Coplanar Z-Fighting
- **BVH (Bounding Volume Hierarchy):** A spatial tree structure on the GPU that lets rays quickly find which triangle they hit (like a 3D binary search tree / spatial index).
- **Coplanar Z-Fighting:** When two triangles sit on the exact same 3D plane (like Project Eden's mirror surface and its semi-transparent mirror-glass glaze quad both at `vz = 53.80`), floating-point rounding flips which triangle the ray hits first frame-to-frame, causing violent texture flickering.

### PBR (Physically Based Rendering) Maps — `AperturePBR_Opacity`
Instead of painting fake baked shadows/highlights into one flat color image (2001 style), modern path tracing uses physically measured surface properties:
- **Albedo (`diffuse_texture` / `diffuse_color_constant`):** Pure base surface color with *no* baked lighting or shadows (sRGB).
- **Roughness (`reflectionroughness_texture` / `reflection_roughness_constant`):** `0.0` = perfect mirror, `0.3` = satin painted metal, `0.85` = matte concrete (linear grayscale).
- **Metallic (`metallic_texture` / `metallic_constant`):** `0.0` = dielectric (plastic, concrete, tile, skin, wood), `1.0` = bare metal (steel, chrome, mirror silver). Usually binary `0` or `1`, rarely in between except painted/dusty transitions.
- **Normal Map (`normalmap_texture`):** Per-pixel surface angle perturbations that give crisp grout lines, rivets, and micro-scratches without adding polygons.
- **Emissive (`enable_emission`, `emissive_mask_texture`, `emissive_intensity`):** Makes pixels actively emit light into the path tracer (great for glowing skyscraper windows, monitors, and LEDs!).

### OpenUSD Concepts (`mod.usda`, `subLayers`, `over` vs `def`)
- **Stage:** The final composed 3D scene graph (like a rendered React DOM tree).
- **`subLayers`:** Modular `.usda` files stacked on top of each other (strongest layer first, like CSS stylesheets).
- **`def` vs `over`:** `def Material "mat_..."` defines a concrete typed prim; `over "RootNode"` overrides properties on an existing prim without redefining everything else.

### ReSTIR GI, Auto-Exposure & Fallback Light
- **Path Tracing + ReSTIR GI:** Shoots real rays bouncing around the room (global illumination) and reuses lighting samples across neighboring pixels/frames for clean real-time lighting on the RTX 5070 Ti.
- **Auto-Exposure:** Like a real camera iris — brightens dark scenes and dims bright scenes automatically. If one light is way too close to a character (like our old 80-unit camera sphere clipping Carter's head), Auto-Exposure exposes for the room while the near surface clips to pure white bloom.
- **Fallback Light:** A temporary debug light in `rtx.conf` so rooms with zero USD lights aren't pitch black. Goal of Milestone 1 is replacing it with real authored USD lights (`rtx.fallbackLightMode = 1`).
