# Pilgrim's Progress — Market Square GBA source prototype

**Target:** Game Boy Advance `.gba`  
**Screen:** 240 × 160  
**Controls:** D-pad moves; hold B to run; A interacts/advances dialogue; B closes dialogue.

## Current source milestone
- Market Square outdoor scene
- Player movement and running
- Three north-side buildings and two market stalls drawn in GBA graphics
- NPC/vendor interaction
- Dialogue sequence and a simple potion purchase/gold logic

## Build status — important
This is source code, **not a compiled or tested ROM**. The current workspace does not have the devkitARM cross-compiler installed. The project expects devkitPro's GBA Development (`gba-dev`) tools and libgba.

## Build
On a computer or compatible cloud build machine with devkitPro installed, open a terminal in this folder and run:

    make

The expected output is `pilgrims_progress_market_square.gba`.

## Next
This is deliberately a first vertical slice, not the finished city. Next milestones are:
1. Proper tile/sprite artwork replacing the prototype shapes.
2. Real building transitions and explorable interiors.
3. Character-specific dialogue and response choices.
4. Inventory/equipment and persistent save data.
5. Quests, merchant relationships, and the rest of Market Square.

The GBA ROM has no normal file system; art/audio assets must be compiled into the ROM. Butano's asset pipeline can convert and embed these assets as the project grows.
