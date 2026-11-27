# ComfyUI & CC0 PBR Texture Workflows

This folder houses texture pipelines for Milestone 1 and beyond.

## Anti-Slop Hybrid Policy (see `docs/ART_BIBLE.md`)
1. **Generic architectural materials** (concrete, bathroom ceramic tile, rusted iron, painted steel lockers, asphalt, glass):
   - Prefer **authentic CC0 real-world PBR texture packs** from [ambientCG](https://ambientcg.com/) or [Poly Haven](https://polyhaven.com/textures) (real photometric normal, roughness, metallic, and AO maps).
   - Convert to Remix-compatible BC7 / DXT `.dds` via RTX Remix Toolkit's built-in Asset Ingestion or `texconv`.
2. **Unique in-world game graphics** (UPA armor emblems, `"URBAN AID UNIT"` signage, Carter/Minoko/Andre/Amber faces & suits, locker decals, computer screens):
   - Run local **ComfyUI** on the RTX 5070 Ti with low-denoise faithful upscaling + PBR map extraction (Normal + Roughness + Metallic), preserving Core Design's exact typography, colors, and silhouette.
3. **Never commit raw ComfyUI checkpoints or scratch outputs** (`workflows/output/` and `workflows/models/` are gitignored). Only commit curated `.json` ComfyUI workflow graphs here and final `.dds` textures in `mod/textures/` (via Git LFS).
