<p align="center">
  <img src="docs/images/header.jpg" alt="Campfire Queue: pick the amount, and the fire does the rest" width="100%">
</p>

<h1 align="center">Campfire Queue</h1>

<p align="center"><i>Kneel once, craft them all.</i></p>

<p align="center">
  <img src="https://img.shields.io/badge/RDR2-1.0.1491.50-8b1e1e" alt="Game version 1.0.1491.50">
  <img src="https://img.shields.io/badge/mode-story%20only-c9a46a" alt="Story mode only">
  <img src="https://img.shields.io/badge/languages-13-c9a46a" alt="13 languages">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-555555" alt="MIT license"></a>
  <a href="https://github.com/KupperLupperDupper/campfire-queue/releases/latest"><img src="https://img.shields.io/github/v/release/KupperLupperDupper/campfire-queue?color=8b1e1e" alt="Latest release"></a>
</p>

Makes a chosen number of items at a campfire in **Red Dead Redemption 2 story mode**, one after another, with the game's own animation, materials and challenge progress. The game's own code makes every item; the mod only presses the prompts.

<table>
  <tr>
    <td width="50%"><img src="docs/images/amount.jpg" alt="The crafting menu with Amount: 4"></td>
    <td width="50%"><img src="docs/images/queue.jpg" alt="The queue running: Crafting 2 of 3"></td>
  </tr>
  <tr>
    <td align="center"><b>1.</b> Pick the amount in the crafting menu</td>
    <td align="center"><b>2.</b> The rest is made by itself</td>
  </tr>
</table>

## ✦ Why this mod

- **Materials are paid by the game**, the same as by hand
- **Challenges, statistics and Pearson's satchel tasks** count every item
- **The normal animation**, sped up with the game's own "craft faster"
- **Never hooks code**, writes to the game's memory or changes the inventory, and uses no network
- **Food, tonics and ammo** all work the same way; coffee is left alone
- **13 languages**: the mod's own texts follow the game's language

## ✦ Download

| Where | |
|---|---|
| **Nexus Mods** | [nexusmods.com/reddeadredemption2/mods/12397](https://www.nexusmods.com/reddeadredemption2/mods/12397): the mod page, with comments, bug reports and endorsements |
| **GitHub** | [Latest release](https://github.com/KupperLupperDupper/campfire-queue/releases/latest): the same zip, with the source code |

## ✦ Requirements

- Game version **1.0.1491.50**. On any other version the mod turns itself off. To try another version at your own risk, set `check_version=0` in `CampfireQueue.ini`: the mod still checks that the game's prompt table looks right and stays off if it does not.
- ScriptHookRDR2 and an ASI loader: either Alexander Blade's [ScriptHookRDR2](http://www.dev-c.com/rdr2/scripthookrdr2/) or [ScriptHookRDR2 V2](https://www.nexusmods.com/reddeadredemption2/mods/1472). V2 2.0 exports every function the mod uses, with the same signatures; the mod has been played with Alexander Blade's.
- Story mode only. Remove script mods before you play Red Dead Online.

## ✦ Install

1. Install ScriptHookRDR2 first.
2. Download the zip from Nexus Mods or the [latest release](https://github.com/KupperLupperDupper/campfire-queue/releases/latest).
3. Close the game and put `CampfireQueue.asi` and `CampfireQueue.ini` in the game folder, next to `RDR2.exe`.

To remove the mod, delete `CampfireQueue.asi`, `CampfireQueue.ini` and `CampfireQueue.log` from the game folder.

## ✦ Use

1. Kneel by a campfire and open the crafting menu.
2. Set the amount at the lower right. The highest amount is what your materials and the room in your satchel allow, so it depends on which satchel you have and what is already in it. It starts at 1, which is normal crafting. If the mod cannot read the game's limit, the highest amount is 99.
3. Start the recipe as usual. The rest is made by itself, and it stops at the amount.

The amount is fixed once it has started. Stopping finishes the current item, and you use it or stow it yourself. The queue also stops when the materials run out, the satchel is full or you leave the fire.

| | ⌨️ Keyboard | 🎮 Xbox controller | 🎮 PlayStation controller |
|---|:---:|:---:|:---:|
| **Fewer / more** | A / D, or click A / D with the mouse | LT / RT | L2 / R2 |
| **Stop** | F | B | Circle |

On other controllers it is the two triggers and the right one of the four face buttons.

The mod can only read controllers that Windows sees as an Xbox controller. A PlayStation controller therefore needs Steam Input: turn it on for the game in Steam, under Properties > Controller. The game then sees an Xbox controller and shows Xbox buttons, and so does the mod. If another mod gives the game PlayStation buttons, set `pad_buttons=1` in `CampfireQueue.ini` to see L2, R2 and the circle here too. Use one controller at a time; the mod reads the first one it finds.

## ✦ Settings

Everything is set in `CampfireQueue.ini`, and the looks are read again while the game runs.

| Setting | What it does |
|---|---|
| `language=auto` | The language of the mod's texts: the game's own, or one of `en`, `fr`, `de`, `it`, `es`, `es-mx`, `pt`, `pl`, `ru`, `ko`, `ja`, `zh-tw`, `zh-cn` |
| `fast_craft=1` | Holds the game's own "craft faster" button; `0` for the normal speed |
| `pad_buttons=0` | `1` shows PlayStation buttons |
| `less_key`, `more_key`, `stop_key` | The keys, as Windows key codes |
| `hints_at_edge=1` | `0` if the lines stand too far out on a wide screen |
| `check_version=1` | `0` to try another game version at your own risk |

Problems are written to `CampfireQueue.log` next to the ini.

## ✦ Tested, and not tested

- ✅ Played on keyboard at 1920x1080 with Alexander Blade's ScriptHookRDR2: food, tonics and ammo make exactly the chosen amount.
- ✅ Played with an Xbox controller, and with a PS5 controller through Steam Input.
- 🧪 Only covered by the tests so far: other resolutions and wide screens, ScriptHookRDR2 V2, and how the game's letters show the texts in other alphabets than the Latin one.

Reports are welcome as [issues](https://github.com/KupperLupperDupper/campfire-queue/issues) or in the Bugs tab on Nexus Mods. Corrections to the translations from native speakers are very welcome.

## ✦ Build it yourself

You need Windows and the Visual Studio 2022 Build Tools with C++.

```powershell
./build.ps1            # builds the mod and runs the tests; the game is not needed
./build.ps1 -Install   # also copies it to the game, which must be closed
```

The game is found through Steam; otherwise add `-Game "<folder>"`.

Every push is built and tested by [GitHub Actions](.github/workflows/build.yml). A release is made by pushing a tag like `v0.6.0`: the workflow checks it matches the version in `src/main.cpp` and attaches the zip and its SHA-256 to the release.

## ✦ How it works

- The game's scripts `player_camp` and `interactive_campfire` share a table of button prompts. The mod reads it to see where in the crafting the player is, and presses the prompts through the game's control system.
- `src/queue.h` decides when to press and when to stop and knows nothing about the game. `src/main.cpp` reads the game and draws the lines. `src/lang.h` holds the texts in the 13 languages.
- The tests run the built `.asi` against `tests/fake_scripthook.cpp`, a model of the game's scripts.

## ✦ AI disclosure

This mod was made together with an AI assistant (Claude by Anthropic). The AI wrote most of the code, the tests and this text, and found how the game's crafting works in the decompiled game scripts. The author decided what the mod should do, tested it in the game, reported what went wrong, and decides what is released. No AI-generated images, voices or game assets are included: the pictures are screenshots from the game. The full source code and tests are here, so anyone can check what the mod does.

## ✦ Credits

- Alexander Blade for ScriptHookRDR2
- Halen84 for the [decompiled scripts](https://github.com/Halen84/RDR3-Decompiled-Scripts) that made it possible to find the prompt table

## ✦ License

[MIT](LICENSE). This is an unofficial fan project, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive.
