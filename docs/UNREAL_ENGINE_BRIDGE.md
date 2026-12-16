# BlockStory360 — Unreal Engine bridge

## Purpose

Use Unreal Engine as an editor and visual prototyping environment for the voxel world, materials, lighting, character presentation and animation workflows. The Xbox 360 deliverable remains a separate native PowerPC/Xenos implementation.

## Compatibility boundary

- Unreal Engine 5 does not provide an official Xbox 360 target. Do not treat an Unreal project or Unreal package as an Xbox 360 build.
- Do not attempt to copy Unreal Engine runtime binaries, UObject systems, Blueprints runtime, Nanite, Lumen, or UE rendering code into the LibXenon/XSDK build.
- Keep the existing LibXenon ELF32 and XSDK XEX pipelines intact.
- Transfer only portable assets and data: mesh source files, textures, material references, animation source, terrain height samples, voxel/block definitions, and documented gameplay rules.
- Reimplement runtime behavior in the native Xbox 360 codebase using its existing renderer and memory constraints.

## Existing baseline inspected

- The repository README describes a 64 km² planning square (8 km × 8 km), with approximately 36 km² land, 12 km² ocean and 16 km² coastal transition.
- The XEX terrain prototype uses 32 m chunks and a 3 × 3 visible region (96 m × 96 m).
- The current XEX terrain generator produces deterministic surface heights and colored top/edge faces. It is not yet a complete editable voxel world.
- Dynamic chunk streaming, player movement/camera integration, water, caves, block editing, collision, lighting and save/load remain incomplete in the README.
- The reverse-engineering notes explicitly distinguish metadata research from systems actually ported.

## First Unreal prototype milestone

Create an editor-only project named `BlockStory360_UE_Prototype` with these content groups:

1. `World/BlockMaterials`: grass, dirt, sand, stone and water material references.
2. `World/ChunkPreview`: a 3 × 3 chunk preview, each chunk 32 × 32 cells, using the same deterministic height rules as the native prototype.
3. `World/Biomes`: land, coast and ocean masks matching the 36/16/12 km² planning split.
4. `Characters/Player`: placeholder third-person character and camera test; first-person view is a separate camera mode.
5. `UI`: placeholder menu and inventory layout only; no claim that these assets are already wired into the Xbox build.

## Data contract for the native port

Keep portable data independent of Unreal serialization:

- Chunk edge: 32 cells.
- Visible prototype region: 3 × 3 chunks.
- Block/world unit: 1 metre per cell in the current planning scale.
- World square: 8,000 × 8,000 metres.
- Terrain generation: deterministic integer hash inputs; document any change before porting.
- Export source meshes/textures in formats usable by the XSDK pipeline; do not depend on Unreal cooked assets at runtime.

## Acceptance checks

- Unreal editor preview visually represents a 96 × 96-cell region.
- Land/coast/ocean distribution follows the documented world plan.
- Chunk boundaries align exactly at 32-cell intervals.
- Camera mode and character movement are prototyped without changing the Xbox 360 input contract.
- Any asset intended for Xbox is exported as a portable source asset and separately validated in the XSDK build.
- A screenshot from Unreal must be labelled **editor prototype**, never as an Xbox 360 capture.
- A screenshot from the Xbox game must only be labelled **console capture** after a real console test.

## Next implementation order

1. Build the 96 × 96 terrain preview and chunk boundary visualization.
2. Add grass/dirt/sand/stone material variants and a water surface preview.
3. Add a placeholder player and first-/third-person camera test.
4. Export a small asset test pack and validate import/rendering in the existing XSDK XEX project.
5. Only then plan native chunk streaming and block editing changes.
