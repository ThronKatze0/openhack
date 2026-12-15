<div align="center">

<img src="docs/screenshot.png" alt="OpenHack menu open over the Geometry Dash main menu">

# OpenHack

**An open-source mod menu for Geometry Dash.**

300+ features in one fast, keyboard-friendly overlay: noclip, speedhack, replays, hitboxes,
FPS and TPS bypass, a configurable status display, and plenty more.

[![Geometry Dash 2.2091](https://img.shields.io/badge/Geometry%20Dash-2.2091-f5c518?style=flat-square)](https://store.steampowered.com/app/322170/Geometry_Dash/)
[![Geode 6.1.0](https://img.shields.io/badge/Geode-6.1.0-8b5cf6?style=flat-square)](https://geode-sdk.org)
[![Platform: Windows](https://img.shields.io/badge/platform-Windows-0078d4?style=flat-square)](#installation)
[![License: MIT](https://img.shields.io/badge/license-MIT-ec407a?style=flat-square)](LICENSE)

[Installation](#installation) · [Usage](#usage) · [Features](#features) · [Building](#building-from-source) · [Contributing](#contributing)

</div>

---

## Highlights

- **Everything in one place.** Nineteen windows that open with one key (Tab by default) and line up across the screen at any resolution.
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
<summary><b>Level</b>: noclip, hitboxes, trajectory, StartPos switcher, frame stepper and more (66)</summary>

0% Practice Complete · Allow Pause Buffering · All Modes Platformer · Anti Crash Trigger · Auto Clicker · Auto Deafen ·
Auto Kill · Auto Low Detail Mode · Auto Music Sync · Auto No Auto-Retry · Auto Pickup Coins · Auto Practice Mode ·
Auto Song Download · Checkpoint Lag Fix · Checkpoint Limit Bypass · Click Between Frames · Click Between Steps ·
Click on Steps · Collect Coins in Practice · Confirm Exit / Full Reset / Normal / Practice / Reset · Corrective Music Sync ·
Everything Hurts · Force Block Type · Force Ice · Force Platformer · Frame Stepper · Freeze Attempts · Freeze Player ·
High FPS Rotation Fix · Hitbox Multiplier · Ignore ESC · Instant Complete · Jumpscare · Jump Hack · Noclip · Noclip Limits ·
No Collision · No Hitbox · No Solids · No Spikes · P1/P2 Input Mirror · P1/P2 Input Switch · Pause Countdown ·
Pause During Complete · Platformer Practice · Practice Bug Fix · Practice Music · Random Seed · Replay Last Checkpoint ·
Respawn Time · Reverse Inputs · Shipcopter · Show Hitboxes (custom colours, fill, stroke) · Show Hitboxes on Death ·
Show Hitboxes Trail · Show Layout · Show Level Password · Show Trajectory · Show Triggers · Smart StartPos ·
StartPos Switcher · Void Click Bug Fix

</details>

<details>
<summary><b>Cosmetic</b>: hide effects, trails, particles and the camera (66)</summary>

Accurate Percentage · Ball Rotation Bug · Classic Particles · Classic Pulse · Classic Wave Trail · Coin Shower ·
Coins Show Uncollected · Dash Orb Colour Split · Force Don't Enter · Force Don't Fade · Force Objects Invisible ·
Frozen Animations · Hide Attempts · Hide Pause Button · Hide Pause Menu · Hide Player · Inversed Trail · Mini Cube Icon ·
No Background Flash · No Camera · No Camera Zoom · No Circle Effect · No Complete Animation · No Dash Fire · No Dash Trail ·
No Death Effect · No Do Not Flip · No End Shake · No Force Player Glow · No Ghost Trail · No Glow · No Hide Trigger ·
No Mirror · No New Best Popup · No Orb Ring · No Particles · No Particles Classic · No Portal Circle · No Portal Lightning ·
No Pulse · No Respawn Flash · No Robot Fire · No Shaders · No Shake · No Spider Dash · No Swing Fire · No Trail ·
No Trail Behind Wave · No Wave Pulse · No Wave Trail · Player 1 on Top · Player on Top · Practice Pulse ·
Show Total Attempts · Solid Wave Trail · Spider Bug Fix · Stable Pulse · StartPos Reset Camera · Stop Triggers on Death ·
Trail Always On · Trail Bug Fix · Trail Cutting · Wave Pulse Size · Wave Trail Bug Fix · Wave Trail Fix · Wave Trail on Death

</details>

<details>
<summary><b>Creator</b>: editor bypasses and tools (28)</summary>

Absolute Position · Absolute Scaling · Accurate Save · ColourID Bypass · Copy Hack · Custom Object Bypass ·
Default Song Bypass · Editor Extension · Free Scroll · Group ID Bypass · Hide Preview Line · Hide UI · Hitbox Bug Fix ·
Level Edit · No (C) Mark · No Death X · No Editor Trail · Object Bypass · Place Over · Playtest Zoom Bypass ·
Rotation Hack (Lags) · Scale Snap Bypass · Smooth Editor Trail · Toolbox Button Bypass · Trigger Value Bypass ·
Verify Hack · Z Order Bypass · Zoom Bypass

</details>

<details>
<summary><b>Universal</b>: menus, audio, window and saves (26)</summary>

Allow Low Volume · Auto Backup · Compact Lists · Custom Background · Fast Alt-Tab · Fast Chests · Force Visibility ·
Free Window Resize · Load Audio to Memory · Lock Cursor · Main Menu Play · Mute on Unfocus · No Menu Music ·
No Music Fade Out · No Rotation · No Short Numbers · No Transition · Pause on Unfocus · Pitch Shifter ·
Random Menu Music · Random Sound Effects · Thread Priority · Transition Customiser · Transparent BG · Transparent Lists ·
Zero Delay

</details>

<details>
<summary><b>Status</b>: an on-screen display you can configure (26)</summary>

Field Formatting · Font · Scale · Opacity · Hide Status · Disable All · Message · Testmode · Cheat Indicator ·
FPS Counter · CPS Counter · Best Run · Noclip Accuracy · Noclip Deaths · Attempts · Jumps · Percentage · Level Time ·
Session Time · Clock · Frame Counter · Position · Velocity · Dead · Seed · Replay State

</details>

<details>
<summary><b>Bypass</b>: unlocks and limits (22)</summary>

Anti-Kick · Backup Stars Limit · Basement Key Bypass · Challenge Bypass · Character Filter · Demon Gauntlet ·
Gatekeeper Vault · Guard Vault · Keymaster · Keymaster Basement · Keymaster Vault · Main Levels · Music Customiser ·
Potbor Shop · Scratch Shop · Shop Items · Slider Limit · Text Length · Treasure Room · Unlock Icons · Unlock Shops ·
Unlock Vaults

</details>

<details>
<summary><b>Replay</b>: record and play back inputs (13)</summary>

Record · Play · Filename · Auto-save · Save · New · Delete · Clear · Check for Breaks · Gameplay Options ·
Macro Options · Go to Level · Open Folder

</details>

<details>
<summary><b>Display</b>: FPS, TPS and physics (10)</summary>

FPS · Unlock FPS · TPS · Unlock TPS · Physics Bypass · Physics Sync · Vertical Sync · Lock Delta · Real Time · Fullscreen

</details>

<details>
<summary><b>Capture, Speedhack, Cheat Safety, Interface, Icons, Profiles, Utility, Screenshot, Keybinds, Developer</b></summary>

- **Capture:** Start Recording · Showcase Mode · Video Options (FPS, bitrate, codec, resolution, upscale) ·
  Audio Options (merge song, re-encode) · Open Folder. Needs [FFmpeg](https://ffmpeg.org).
- **Speedhack:** Speed · Enabled · Speedhack Audio · Classic Mode
- **Cheat Safety:** Ruleset · Disable Cheats · Auto Safe Mode · Safe Mode · Safe Mode Popup
- **Interface:** Hide Endscreen Cheats · Hide Endscreen Extras · Hide Menu Snow · Hide Iconic on Pause · Hide RobsVault Shortcut
- **Icons:** Icon Randomiser · Icon Effects · Cycle Speed
- **Profiles:** Profile · Profile Name · Create Profile · Delete Profile
- **Utility:** P1 Click · P2 Click · Uncomplete Level · Restart Level · Practice Mode · Options · Resources · AppData
- **Screenshot:** Screenshot · Copy to Clipboard
- **Keybinds:** Choose Keybind · Choose Hack to Set · View Keybinds · Remove Keybinds · Disable in Editor
- **Developer:** Inject DLL · Create Snapshot · Restore Snapshot

</details>

### Files

OpenHack writes these files to its Geode save folder:

| Path | Contents |
|---|---|
| `screenshots/` | PNGs from the Screenshot window |
| `replays/*.json` | Recorded replays, one input per physics tick |
| `captures/` | Videos from the Capture window |
| `profiles/` | Saved settings profiles |
| `backups/` | Save-file copies from *Auto Backup* |
| `snapshot/` | Save-file copy from *Create Snapshot* |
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
| `src/level.cpp`, `src/level2.cpp` | Level window: noclip, StartPos, frame stepper, collision and input options |
| `src/hitboxes.cpp` | Show Hitboxes styling |
| `src/cosmetic.cpp`, `src/cosmetic2.cpp` | Cosmetic window |
| `src/creator.cpp` | Creator window (editor) |
| `src/display.cpp` | FPS and TPS, physics patches, utility, screenshots |
| `src/replay.cpp` | Replay recording and playback |
| `src/capture.cpp` | Video capture through FFmpeg |
| `src/status.cpp` | On-screen status labels |
| `src/universal.cpp`, `src/universal2.cpp` | Universal, Cheat Safety, Interface |
| `src/bypass.cpp` | Bypass |
| `src/icons.cpp`, `src/profiles.cpp`, `src/developer.cpp` | Icons, Profiles, Developer windows |

## Contributing

Bug reports and pull requests are welcome. When you report a bug, include your GD and Geode versions, the features you
had on, and the steps that cause it.

## License

[MIT](LICENSE). Not affiliated with RobTop Games.
