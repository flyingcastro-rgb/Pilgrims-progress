# Pilgrim's Progress — native Game Boy Advance game

**Target:** Game Boy Advance `.gba`  
**Screen:** 240 × 160  
**Controls:** D-pad moves; hold B to run; A interacts/advances dialogue; B closes dialogue.

## Current prototype
- Market Square proof-of-concept scene
- Player movement and running
- NPC interaction and a separate conversation-screen layout
- Vendor potion purchase logic

The current visuals are temporary programmer placeholders. They are **not** the accepted art direction and are not representative of the intended finished game.

## Art production direction
The game is moving to a reusable pixel-art pipeline: original tilesets, character sprites, portraits, tile-based maps, and GBA palette conversion. See [ART_PIPELINE.md](ART_PIPELINE.md) for the production plan.

The target is an original 16-bit handheld RPG with the visual clarity and polish of Pokémon FireRed, without copying its protected art or maps. The project remains a native GBA ROM; it is not a website.

## Build
The project uses devkitPro/devkitARM and libgba. In the GitHub Actions build environment:

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH=$DEVKITPRO/tools/bin:$PATH
make clean
make
```

The expected output is `pilgrims_progress_market_square.gba`.

## Next milestones
1. Establish a clean, consistent tileset and character sprite style.
2. Convert the artwork into GBA-compatible tiles and palettes.
3. Build Market Square as a tile map with collision and interaction data.
4. Add animated player/NPC sprites and connect the existing dialogue flow.
5. Test the resulting ROM in an emulator and review genuine screenshots.

A source-code preview or concept sheet is not an emulator screenshot. The visual milestone is only accepted after the ROM renders the art in-game.
