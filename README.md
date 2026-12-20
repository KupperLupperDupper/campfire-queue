# Campfire Queue

Makes a chosen number of items at a campfire in **Red Dead Redemption 2 story mode**, one after another, with the game's own animation, materials and challenge progress. The game's own code makes every item; the mod only presses the prompts.

## Requirements
- Game version **1.0.1491.50**. On any other version the mod turns itself off.
- ScriptHookRDR2 and an ASI loader: either Alexander Blade's [ScriptHookRDR2](http://www.dev-c.com/rdr2/scripthookrdr2/) or [ScriptHookRDR2 V2](https://www.nexusmods.com/reddeadredemption2/mods/1472). V2 2.0 exports every function the mod uses, with the same signatures; the mod has been played with Alexander Blade's.
- Story mode only. Remove script mods before you play Red Dead Online.

## Install
1. Install ScriptHookRDR2 first.
2. Download the zip from the [latest release](https://github.com/KupperLupperDupper/campfire-queue/releases/latest).
3. Close the game and put `CampfireQueue.asi` and `CampfireQueue.ini` in the game folder, next to `RDR2.exe`.

To remove the mod, delete `CampfireQueue.asi`, `CampfireQueue.ini` and `CampfireQueue.log` from the game folder.

## Use
1. Kneel by a campfire and open the crafting menu.
2. Set the number at the lower right with **A** and **D**. It stops at what you have materials and satchel room for, and at 99. It starts at 1, which is normal crafting.
3. Start the recipe as usual. The rest is made by itself, and it stops at the number.

The number is fixed once it has started. Press **F** to stop. The current item is finished, and you use it or stow it yourself. It also stops when the materials run out, the satchel is full or you leave the fire. Ammo, food and tonics work the same way; coffee is left alone.

| | Keyboard | Xbox controller | PlayStation controller |
|---|---|---|---|
| Fewer / more | A / D | LT / RT | L2 / R2 |
| Stop | F | B | Circle |

On other controllers it is the two triggers and the right one of the four face buttons.

The mod can only read controllers that Windows sees as an Xbox controller. A PlayStation controller therefore needs Steam Input. Set `pad_buttons=1` in `CampfireQueue.ini` to see L2, R2 and the circle in the game instead of LT, RT and B.

The game's own "craft faster" button is held down for you. Set `fast_craft=0` for the normal speed. Keys and looks are changed in `CampfireQueue.ini`. Problems are written to `CampfireQueue.log` next to it.

### Not tried in the game yet
A real controller, and other resolutions than 1920x1080, are only covered by the tests. Reports are welcome as issues. On a wide screen, set `hints_at_edge=0` if the lines stand too far out.

## Build it yourself
You need Windows and the Visual Studio 2022 Build Tools with C++.

```powershell
./build.ps1            # builds the mod and runs the tests; the game is not needed
./build.ps1 -Install   # also copies it to the game, which must be closed
```

The game is found through Steam; otherwise add `-Game "<folder>"`.

## How it works
- The game's scripts `player_camp` and `interactive_campfire` share a table of button prompts. The mod reads it to see where in the crafting the player is, and presses the prompts through the game's control system.
- It never hooks code, writes to the game's memory or changes the inventory, and it uses no network.
- `src/queue.h` decides when to press and when to stop and knows nothing about the game. `src/main.cpp` reads the game and draws the lines.
- The tests run the built `.asi` against `tests/fake_scripthook.cpp`, a model of the game's scripts.

Thanks to Alexander Blade for ScriptHookRDR2 and to Halen84 for the [decompiled scripts](https://github.com/Halen84/RDR3-Decompiled-Scripts) that made it possible to find the prompt table.

## License
[MIT](LICENSE). This is an unofficial fan project, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive.
