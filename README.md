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

Makes a chosen number of items at a campfire, or when you craft without one, in **Red Dead Redemption 2 story mode**, one after another, with the game's own animation, materials and challenge progress. The game's own code makes every item; the mod only presses the prompts. A separate [Bulk version](#-two-versions) makes the whole amount with one animation.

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

## ✦ Two versions

Pick one. Both files are called `CampfireQueue.asi`, so only one can be installed at a time, and they use the same `CampfireQueue.ini`.

| | **Default** | **Bulk** |
|---|---|---|
| Download | `CampfireQueue-<version>.zip` | `CampfireQueue-Bulk-<version>.zip` |
| Animation | One for each item | One for the whole amount |
| Who makes the items | The game makes every one | The game makes the first; the mod takes the materials for the rest and adds them |
| Changes your inventory itself | **Never** | **Yes**, that is how it works |
| Stop on the way | Yes | Not needed: all are made at once |

What the Bulk version takes is what the game's own recipe says. It counts the items in the game's statistics as the game counted the first one, and gives the Dead Eye experience for them. It makes them one by one, like the default, when the materials are not in your satchel (such as meat on your horse), when you eat the food, or when the game says no. Keep a separate save the first time you use it.

## ✦ Why this mod

This is about the default version.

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
| **GitHub** | [Latest release](https://github.com/KupperLupperDupper/campfire-queue/releases/latest): the same two zips, with the source code |

## ✦ Requirements

- Game version **1.0.1491.50**. On any other version the mod turns itself off. To try another version at your own risk, set `check_version=0` in `CampfireQueue.ini`: the mod still checks that the game's prompt table looks right and stays off if it does not.
- ScriptHookRDR2 and an ASI loader: either Alexander Blade's [ScriptHookRDR2](http://www.dev-c.com/rdr2/scripthookrdr2/) or [ScriptHookRDR2 V2](https://www.nexusmods.com/reddeadredemption2/mods/1472). V2 2.0 exports every function the mod uses, with the same signatures; the mod has been played with Alexander Blade's.
- Story mode only. Remove script mods before you play Red Dead Online.

## ✦ Install

1. Install ScriptHookRDR2 first.
2. Download the zip of the [version you want](#-two-versions) from Nexus Mods or the [latest release](https://github.com/KupperLupperDupper/campfire-queue/releases/latest).
3. Close the game and put `CampfireQueue.asi` and `CampfireQueue.ini` in the game folder, next to `RDR2.exe`. To change version, replace the `.asi`.

To remove the mod, delete the files that start with `CampfireQueue` from the game folder.

## ✦ Use

1. Open the crafting menu, by a campfire or without one. Without a fire, the amount only shows for recipes you can make there.
2. Set the amount at the lower right. The highest amount is what your materials and the room in your satchel allow, so it depends on which satchel you have and what is already in it. It starts at 1, which is normal crafting. If the mod cannot read the game's limit, the highest amount is 99.
3. Start the recipe as usual. The rest is made by itself, and it stops at the amount. With the Bulk version all of them come after the first animation, with a notice such as "5x" and the item's name.

The amount is fixed once it has started. Stopping finishes the current item, and you use it or stow it yourself. The queue also stops when the materials run out, the satchel is full or you leave the crafting.

| | ⌨️ Keyboard | 🎮 Xbox controller | 🎮 PlayStation controller |
|---|:---:|:---:|:---:|
| **Fewer / more** | A / D, or click A / D with the mouse | LT / RT | L2 / R2 |
| **Stop** | F | B | Circle |

On other controllers it is the two triggers and the right one of the four face buttons.

The mod can only read controllers that Windows sees as an Xbox controller. A PlayStation controller therefore needs Steam Input: turn it on for the game in Steam, under Properties > Controller. The game then sees an Xbox controller and shows Xbox buttons, and so does the mod. If another mod gives the game PlayStation buttons, set `pad_buttons=1` in `CampfireQueue.ini` to see L2, R2 and the circle here too. Use one controller at a time; the mod reads the first one it finds.

## ✦ Change the buttons

You can choose the buttons yourself, on the keyboard, the mouse and the controller:

1. Open `CampfireQueue.ini` in the game folder, next to `RDR2.exe`, with Notepad.
2. Change the number or name after `=` and save.
3. The mod reads the file again while its line is on the screen, so there is no need to restart the game. The line shows the new buttons.

| Suggestion | Write in `CampfireQueue.ini` | Good to know |
|---|---|---|
| ⌨️ **A / D** (as it comes) | `less_key=65` `more_key=68` | |
| ⌨️ **Numpad - / +** | `less_key=109` `more_key=107` | The game does not use them |
| ⌨️ **Comma / period** | `less_key=188` `more_key=190` | The game does not use them |
| 🖱️ **Side buttons** of the mouse | `less_key=5` `more_key=6` | Shown with the game's own mouse icons. Some of the game's menus use them for back and forward |
| 🎮 **LT / RT** (as it comes) | `pad_less=LT` `pad_more=RT` | |
| 🎮 **Click the sticks** (LS / RS) | `pad_less=LS` `pad_more=RS` | LT and RT are free in the crafting menu, so this is only a matter of taste. |

- **Controller names:** `LT`, `RT`, `LB`, `RB`, `LS`, `RS`, `A`, `B`, `X`, `Y`, or PlayStation's `L2`, `R2`, `L1`, `R1`, `L3`, `R3`, `CROSS`, `CIRCLE`, `SQUARE`, `TRIANGLE`. A, B, X, Y, LB, RB and the d-pad already do something in the crafting menu, and they keep doing it, so they are best left alone.
- **Bigger steps:** hold <kbd>Shift</kbd> and press the same key, and the amount changes by 10: 5 becomes 15. Set `shift_step` to another number, such as 100, for bigger steps. It also works with the mouse, but not with a controller.
- **Other keys:** find the number in [Windows' list of key codes](https://learn.microsoft.com/windows/win32/inputdev/virtual-key-codes) and write it as a decimal number: 0x6B is 107. The line shows the name of any key you choose, such as Enter or Num +; a key without a name shows its number. The left and right mouse buttons cannot be used. Avoid keys the crafting menu already uses, such as W, S, Q, E, F, Space and Enter.
- Clicking the two buttons on the screen with the left mouse button always works, whatever keys you choose.

## ✦ Settings

Everything is set in `CampfireQueue.ini`, and the looks are read again while the game runs.

| Setting | What it does |
|---|---|
| `language=auto` | The language of the mod's texts: the game's own, or one of `en`, `fr`, `de`, `it`, `es`, `es-mx`, `pt`, `pl`, `ru`, `ko`, `ja`, `zh-tw`, `zh-cn` |
| `fast_craft=1` | Holds the game's own "craft faster" button; `0` for the normal speed |
| `pad_buttons=0` | `1` shows PlayStation buttons |
| `less_key`, `more_key`, `stop_key` | The keys: see [Change the buttons](#-change-the-buttons) |
| `shift_step=10` | How much one press changes the amount with Shift held |
| `pad_less=LT`, `pad_more=RT`, `pad_stop=B` | The controller buttons: see [Change the buttons](#-change-the-buttons) |
| `hints_at_edge=1` | `0` if the lines stand too far out on a wide screen |
| `check_version=1` | `0` to try another game version at your own risk |

Problems are written to `CampfireQueue.log` next to the ini.

## ✦ Other mods

- **[Crafting Stock](https://www.nexusmods.com/reddeadredemption2/mods/12090)** works together with Campfire Queue from 0.10.0. Before that, the amount could not go above the number you already had.

## ✦ Tested, and not tested

- ✅ Played on keyboard at 1920x1080 with Alexander Blade's ScriptHookRDR2: food, tonics and ammo make exactly the chosen amount.
- ✅ Played with an Xbox controller, and with a PS5 controller through Steam Input. LT, RT and B are drawn with the game's own icons, and LT and RT get a round grey disc when pressed, like the game's.
- ✅ The Bulk version, played on keyboard: food, tonics, a hunting item, horse care and ammo gave exactly the chosen amount for the right materials, also after a restart, and together with Crafting Stock 1.0.
- 🧪 The Bulk version has not been tried with arrows and thrown weapons, and progress in the game's challenges has not been checked with it.
- 🧪 Only covered by the tests so far: other resolutions and wide screens, ScriptHookRDR2 V2, and how the game's letters show the texts in other alphabets than the Latin one.

Reports are welcome as [issues](https://github.com/KupperLupperDupper/campfire-queue/issues) or in the Bugs tab on Nexus Mods. Corrections to the translations from native speakers are very welcome.

## ✦ Build it yourself

You need Windows and the Visual Studio 2022 Build Tools with C++.

```powershell
./build.ps1            # builds the mod and runs the tests; the game is not needed
./build.ps1 -Install   # also copies the default version to the game, which must be closed; add -Bulk for the Bulk version
```

The game is found through Steam; otherwise add `-Game "<folder>"`.

Every push is built and tested by [GitHub Actions](.github/workflows/build.yml). A release is made by pushing a tag like `v0.6.0`: the workflow checks it matches the version in `src/main.cpp` and attaches the two zips and their SHA-256 to the release.

## ✦ How it works

- The game's scripts `player_camp`, `interactive_campfire` and `simple_crafting` (without a fire) share a table of button prompts. The mod reads it to see where in the crafting the player is, and presses the prompts through the game's control system.
- `src/queue.h` decides when to press and when to stop and knows nothing about the game. `src/main.cpp` reads the game and draws the lines. `src/bulk.h` is only built into the Bulk version. `src/lang.h` holds the texts in the 13 languages.
- The build fails if the default `.asi` holds a game function that changes the inventory, the ammo or the statistics.
- The tests run both `.asi` files against `tests/fake_scripthook.cpp`, a model of the game's scripts.

## ✦ AI disclosure

This mod was made together with an AI assistant (Claude by Anthropic). The AI wrote most of the code, the tests and this text, and found how the game's crafting works in the decompiled game scripts. The author decided what the mod should do, tested it in the game, reported what went wrong, and decides what is released. No AI-generated images, voices or game assets are included: the pictures are screenshots from the game. The full source code and tests are here, so anyone can check what the mod does.

## ✦ Credits

- Alexander Blade for ScriptHookRDR2
- Halen84 for the [decompiled scripts](https://github.com/Halen84/RDR3-Decompiled-Scripts) that made it possible to find the prompt table

## ✦ License

[MIT](LICENSE). This is an unofficial fan project, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive.
