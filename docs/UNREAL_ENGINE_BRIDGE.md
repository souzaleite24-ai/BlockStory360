# BlockStory360 — Unreal Engine bridge

## Current status

A source-level Unreal Engine 5.4 C++ project scaffold now exists at the repository root as
`BlockStory360_UE_Prototype.uproject`. It contains an editor-placeable procedural terrain
preview actor that creates a 3 × 3 region of 32 × 32 metre logical chunks (96 × 96 cells).

This project has **not** been opened, compiled, or run in Unreal Editor in this environment.
The first local validation is to open the .uproject with Unreal Engine 5.4, allow project
files to regenerate, compile the editor target, and place `BlockStoryChunkPreview` in a map.

## Purpose and compatibility boundary

Use Unreal Engine as an editor and visual prototyping environment for voxel terrain,
materials, lighting, character presentation and animation workflows. The Xbox 360 deliverable
remains a separate native PowerPC/Xenos implementation.

- Unreal Engine 5 does not provide an official Xbox 360 target.
- Do not copy Unreal runtime binaries, UObject systems, Blueprint runtime, Nanite, Lumen,
  or UE rendering code into the LibXenon/XSDK build.
- Keep the existing LibXenon ELF32 and XSDK XEX pipelines intact.
- Transfer portable source assets and data only: meshes, textures, animation sources,
  terrain height samples, voxel/block definitions and documented gameplay rules.
- Reimplement runtime behavior in the native Xbox 360 codebase.

## Prototype contract

- World planning square: 8,000 × 8,000 metres.
- Logical chunk edge: 32 cells; visible preview: 3 × 3 chunks.
- Streamed-region coordinates: set `WorldCellOriginX/Y` in global cell units; place each actor
  at the matching world offset (`origin × CellSize`) so neighboring regions share the same
  seeded height, biome variation and shoreline samples.
- Current Unreal preview actor: `ABlockStoryChunkPreview`.
- Terrain is a deterministic height preview with separate water and seabed meshes, a seeded irregular coastline shared by land and water,
  wet/dry sand, grass variation, exposed dirt and rocky outcrops. These are vertex-color placeholders, not
  final authored material assets, full biome generation or editable voxels.
- The Unreal preview is a content-authoring tool, not the Xbox runtime.

## Next milestones

1. Open and compile the Unreal project in UE 5.4.
2. Replace provisional vertex colors with authored material instances for grass, dirt, sand,
   stone and water.
3. Scale the deterministic coast/ocean masks to the documented 36/16/12 km² plan and
   validate shoreline continuity across adjacent streamed regions.
4. Add region-edge tests for matching border heights, colors, water vertices and UVs.
5. Add player mannequin and first-/third-person camera prototype.
6. Export portable mesh/texture/data samples and validate them in the XSDK XEX.
