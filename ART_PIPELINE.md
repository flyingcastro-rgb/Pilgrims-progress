# Art and map pipeline

## Visual target
An original 16-bit handheld RPG presentation inspired by the readability and polish of Pokémon FireRed. This is a visual target, not a request to copy Pokémon characters, maps, tiles, or other copyrighted assets.

## Production approach
The world is assembled from reusable artwork, not drawn as individual colored rectangles in gameplay code.

1. **Source artwork** — create original pixel-art tiles, character sprites, portraits, UI frames, and battle backgrounds.
2. **Tile preparation** — normalize tiles to a consistent 16x16-pixel grid (with larger objects built from multiple tiles); remove transparent/key backgrounds; check tile seams.
3. **GBA conversion** — convert source PNGs into GBA-compatible 4bpp tile graphics and palette data. Keep each 4bpp palette within 16 colors, including transparency where applicable.
4. **Map authoring** — compose outdoor maps and interiors from tile IDs in a map editor/export format. Store collision and interaction metadata separately from visual tiles.
5. **Runtime** — load tile graphics, palettes, and tile maps into GBA background layers; draw animated characters as hardware sprites; keep dialogue, shops, and battle logic independent of art.
6. **Verification** — build the ROM, run it in an emulator, and inspect genuine emulator captures at native 240x160 resolution.

## First art pack
The initial art direction covers:
- grass, flowers, dirt, cobblestone and road edges
- plaster, timber and stone walls; roofs, windows and doors
- market stalls, crates, barrels, produce and signs
- trees, hedges, lamps, fences, wells and fountains
- banners, carts, tents and small town props

Generated concept sheets are references until they have been cleaned, sliced, palette-checked, and converted. They are not considered integrated game assets until the build actually loads them.

## First playable visual milestone
Market Square should contain a coherent walkable map, recognizable buildings, animated player/NPC sprites, collision, and an NPC interaction that opens the dedicated dialogue screen. No placeholder rectangle art in the accepted visual milestone.

## Technical note
The current prototype uses libgba Mode 3 pixel drawing. That is useful for proving input and screen flow, but it is not the final world renderer. The next graphics milestone is a tile/sprite renderer and asset conversion pipeline. Keep the project native GBA; do not move it to a website or Vercel.
