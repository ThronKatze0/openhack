<div align="center">

<img src="docs/screenshot.png" alt="OpenHack menu open over the Geometry Dash main menu">

# OpenHack

**An open-source mod menu for Geometry Dash.**

180+ features in one fast, keyboard-friendly overlay: noclip, speedhack, replays, hitboxes,
FPS and TPS bypass, a configurable status display, and plenty more.

[![Geometry Dash 2.2091](https://img.shields.io/badge/Geometry%20Dash-2.2091-f5c518?style=flat-square)](https://store.steampowered.com/app/322170/Geometry_Dash/)
[![Geode 6.1.0](https://img.shields.io/badge/Geode-6.1.0-8b5cf6?style=flat-square)](https://geode-sdk.org)
[![Platform: Windows](https://img.shields.io/badge/platform-Windows-0078d4?style=flat-square)](#installation)
[![License: MIT](https://img.shields.io/badge/license-MIT-ec407a?style=flat-square)](LICENSE)

[Installation](#installation) · [Usage](#usage) · [Features](#features) · [Building](#building-from-source) · [Contributing](#contributing)

</div>

---

## Highlights

- **Everything in one place.** Fourteen windows that open with one key (Tab by default) and line up across the screen at any resolution.
- **Fast to use.** Search box, right-click options on every row, and a key binding for any feature.
- **Cheat-aware.** Rulesets decide which features count as cheats. A cheat indicator and *Auto Safe Mode* keep cheated runs from saving.
- **Replays.** Inputs are recorded per physics tick and survive practice checkpoints. Replays are plain JSON files.
- **Physics control.** Run physics at any TPS, unlock FPS, lock delta, and use a frame stepper with step-back.
- **Make it yours.** Accent, background, row and text colours, interface scale and animation speed.

## Installation

There are two ways to install OpenHack. Pick one.

| | Standalone | Geode mod |
|---|---|---|
| For | Anyone who wants a one-click install | People who already use Geode mods |
| Download | `OpenHack-Setup.exe` (Windows) or `openhack-install.sh` (Linux) | `winklerv.openhack.geode` |
| Geode | Comes bundled, installed for you if missing | Install it yourself |

### Standalone

**Windows:** download `OpenHack-Setup.exe` from the [latest release](https://github.com/ThronKatze0/openhack/releases/latest)
and run it. It finds your Steam copy of Geometry Dash, or asks you for the folder. Then start the game and press **Tab**.

**Linux (Steam + Proton):**

```sh
chmod +x openhack-install.sh
./openhack-install.sh                          # finds GD in your Steam libraries
./openhack-install.sh "/path/to/Geometry Dash" # or tell it where GD is
```

If the script installed the Geode loader, set the Geometry Dash launch options in Steam
(right-click → *Properties* → *Launch Options*) to `WINEDLLOVERRIDES="xinput1_4=n,b" %command%`.

**Updating / uninstalling:** run the installer again. On Windows it offers *update* or *uninstall*; on Linux add
`--uninstall`. Uninstalling removes OpenHack but keeps the Geode loader, since other mods may use it.

### Geode mod

OpenHack isn't on the Geode mod browser, so you add it by hand. It takes about two minutes.

#### 1. Install Geode

If you already use Geode mods, skip to step 2.

1. Go to [geode-sdk.org](https://geode-sdk.org) and download the installer for your platform.
2. Run it and point it at your Geometry Dash folder. On Steam: right-click Geometry Dash → *Manage* → *Browse local files*.
3. Start the game. A **Geode** button appears on the main menu.

> OpenHack needs **Geometry Dash 2.2091** and **Geode 6.1.0 or newer**, on Windows.

#### 2. Download OpenHack

Open the [latest release](https://github.com/ThronKatze0/openhack/releases/latest) and download
**`winklerv.openhack.geode`** under *Assets*. Don't unzip it: Geode loads the `.geode` file as it is.

#### 3. Put it in your mods folder

**The easy way, from inside the game:**

1. Start Geometry Dash and click the **Geode** button on the main menu.
2. Click the **folder button** on the side of the mod list (hover to see *Open Mods Folder*). Your mods folder opens.
3. Drag `winklerv.openhack.geode` into that folder.

**Or find the folder yourself:**

| Setup | Mods folder |
|---|---|
| Steam on Windows | `C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\geode\mods` |
| Steam on Linux (Proton) | `~/.local/share/Steam/steamapps/common/Geometry Dash/geode/mods` |
| Other install | `<your Geometry Dash folder>\geode\mods` |

#### 4. Restart the game

Close Geometry Dash completely and start it again. In the game, press **Tab** to open OpenHack.

### Updating

Download the new `winklerv.openhack.geode` and replace the old file in the mods folder. Your settings are kept.

### Troubleshooting

| Problem | Fix |
|---|---|
| Nothing happens when I press Tab | Check that OpenHack is listed and enabled in the **Geode** menu. If it's there, rebind the menu key under *OpenHack → Miscellaneous*. |
| Geode says the mod is outdated or unsupported | Your GD or Geode version doesn't match. Update Geode, and check which GD version the release targets. |
| The file turned into a `.zip`, or a folder | Your browser or file manager unpacked it. Download it again and copy the `.geode` file itself. |
| The game crashes on start | Remove the file from the mods folder and [open an issue](https://github.com/ThronKatze0/openhack/issues) with your Geode crash log (`geode/crashlogs`). |

### Uninstalling

Delete `winklerv.openhack.geode` from the mods folder.

## Usage

| Action | How |
|---|---|
| Open or close the menu | **Tab** (change it under *OpenHack → Miscellaneous*) |
| Open a feature's options | Right-click the row, or click the triangle in its corner |
| Bind a feature to a key | *Keybinds* window → *Choose Hack to Set*, then *Choose Keybind* |
| Find a feature | Type in the search box at the top of the *OpenHack* window |
| Rearrange windows | Drag the title bars. *Sort Interface* puts them back. |

Settings are saved when the menu closes and whenever the game saves.

## Features

<details>
<summary><b>Level</b>: noclip, hitboxes, trajectory, StartPos switcher, frame stepper and more (44)</summary>

0% Practice Complete · Allow Pause Buffering · All Modes Platformer · Auto Clicker · Auto Deafen · Auto Kill ·
Auto Music Sync · Auto Pickup Coins · Auto Song Download · Click Between Frames · Click Between Steps · Click on Steps ·
Checkpoint Limit Bypass · Collect Coins in Practice · Confirm Exit / Full Reset / Normal / Practice / Reset · Force Ice ·
Force Platformer · Frame Stepper · Hitbox Multiplier · Instant Complete · Jumpscare · Jump Hack · Noclip · Noclip Limits ·
No Collision · Pause During Complete · Practice Bug Fix · Practice Music · Random Seed · Replay Last Checkpoint ·
Respawn Time · Shipcopter · Show Hitboxes · Show Hitboxes on Death · Show Hitboxes Trail · Show Layout ·
Show Trajectory · Show Triggers · Smart StartPos · StartPos Switcher

</details>

<details>
<summary><b>Cosmetic</b>: hide effects, trails, particles and the camera (48)</summary>

Accurate Percentage · Ball Rotation Bug · Classic Particles · Classic Pulse · Classic Wave Trail · Coin Shower ·
Frozen Animations · Hide Pause Button · Hide Pause Menu · Hide Player · Icon Randomiser · No Camera · No Camera Zoom ·
No Circle Effect · No Dash Fire · No Death Effect · No Do Not Flip · No End Shake · No Ghost Trail · No Glow · No Mirror ·
No New Best Popup · No Orb Ring · No Particles · No Particles Classic · No Portal Circle · No Portal Lightning · No Pulse ·
No Respawn Flash · No Robot Fire · No Shaders · No Shake · No Spider Dash · No Swing Fire · No Trail · No Wave Pulse ·
No Wave Trail · No Trail Behind Wave · Player 1 on Top · Player on Top · Show Total Attempts · Solid Wave Trail ·
StartPos Reset Camera · Stop Triggers on Death · Trail Always On · Trail Cutting · Wave Pulse Size · Wave Trail on Death

</details>

<details>
<summary><b>Status</b>: an on-screen display you can configure (24)</summary>

Field Formatting · Font · Scale · Opacity · Hide Status · Message · Testmode · Cheat Indicator · FPS Counter ·
CPS Counter · Best Run · Noclip Accuracy · Noclip Deaths · Attempts · Jumps · Percentage · Level Time · Session Time ·
Clock · Frame Counter · Position · Velocity · Dead · Replay State

</details>

<details>
<summary><b>Bypass</b>: unlocks and limits (11)</summary>

Anti-Kick · Challenge Level · Keymaster · Main Levels · Music Customiser · Slider Limit · Text Length · Treasure Room ·
Unlock Icons · Unlock Shops · Unlock Vaults

</details>

<details>
<summary><b>Display</b>: FPS, TPS and physics (10)</summary>

FPS · Unlock FPS · TPS · Unlock TPS · Physics Bypass · Physics Sync · Vertical Sync · Lock Delta · Real Time · Fullscreen

</details>

<details>
<summary><b>Replay</b>: record and play back inputs (10)</summary>

Record · Play · Filename · Auto-save · Save · New · Delete · Gameplay Options · Go to Level · Open Folder

</details>

<details>
<summary><b>Universal, Speedhack, Cheat Safety, Interface, Utility, Screenshot, Keybinds</b></summary>

- **Universal:** Allow Low Volume · Compact Lists · Custom Background · Fast Chests · Load Audio to Memory · Lock Cursor ·
  Main Menu Play · No Music Fade Out · No Transition · Pitch Shifter · Thread Priority · Transition Customiser · Transparent Lists
- **Speedhack:** Speed · Enabled · Speedhack Audio · Classic Mode
- **Cheat Safety:** Ruleset · Disable Cheats · Auto Safe Mode · Safe Mode · Safe Mode Popup
- **Interface:** Hide Endscreen Cheats · Hide Endscreen Extras · Hide Menu Snow · Hide Iconic on Pause · Hide RobsVault Shortcut
- **Utility:** P1 Click · P2 Click · Uncomplete Level · Restart Level · Practice Mode · Options · Resources · AppData
- **Screenshot:** Screenshot · Copy to Clipboard
- **Keybinds:** Choose Keybind · Choose Hack to Set · View Keybinds · Remove Keybinds · Disable in Editor

</details>

### Files

OpenHack writes these files to its Geode save folder:

| Path | Contents |
|---|---|
| `screenshots/` | PNGs from the Screenshot window |
| `replays/*.json` | Recorded replays, one input per physics tick |
| `jumpscare.png` | Optional. If you add it, *Jumpscare* shows it instead of the built-in image. |

## Building from source

You need the [Geode CLI](https://docs.geode-sdk.org/getting-started/geode-cli) and the Geode SDK.

**Windows** (Visual Studio or clang-cl):

```sh
geode sdk install
geode sdk install-binaries
geode build
```

**Linux** (cross-compiles with clang-cl, lld-link and xwin):

```sh
./build.sh            # first run downloads the SDK and cross tools (~1 GB)
./build.sh --install  # also copies the .geode into your GD mods folder
./build.sh --dist     # also builds dist/OpenHack-Setup.exe and dist/openhack-install.sh
```

The standalone installers bundle the Geode loader from your SDK (`$GEODE_SDK/bin/<version>`) together with the mod.
Their sources are in `installer/`.

Source layout:

| File | Contents |
|---|---|
| `src/core.*` | Feature registry, settings, rulesets, Speedhack |
| `src/ui.*` | ImGui menu, layout, animations, theme, key handling |
| `src/level.cpp` | Level window: noclip, hitboxes, StartPos, frame stepper |
| `src/cosmetic.cpp` | Cosmetic window |
| `src/display.cpp` | FPS and TPS, physics patches, utility, screenshots |
| `src/replay.cpp` | Replay recording and playback |
| `src/status.cpp` | On-screen status labels |
| `src/universal.cpp` | Universal, Cheat Safety, Interface |
| `src/bypass.cpp` | Bypass |

## Contributing

Bug reports and pull requests are welcome. When you report a bug, include your GD and Geode versions, the features you
had on, and the steps that cause it.

## License

[MIT](LICENSE). Not affiliated with RobTop Games.
