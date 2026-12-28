# Revolution X Recomp

**A native Windows version of the 1994 Midway arcade game *Revolution X*,** with true widescreen, smooth motion at high frame rates, modern controllers and a settings menu in the game.

**No game files are included.** You need your own ROM set: `revx.zip`, revision 2.0. Please do not ask for it here.

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

**How to play:** unzip, put `revx.zip` next to `RevXRecomp.exe`, start it and press `1`, or Start on a controller.

**Contents:** [Download](#download) · [Features](#features) · [Installing](#installing) · [RecompLauncher](#recomplauncher) · [Controls](#controls) · [FAQ: the F1 menu](#faq-the-f1-menu) · [FAQ: problems](#faq-problems) · [Building from source](#building-from-source) · [Nederlandse handleiding](LEESMIJ.md)

## Download

Download the zip from the [latest release](https://github.com/tworth801/RevXRecomp/releases/latest). What changed is in [CHANGELOG.md](CHANGELOG.md).

## Features

**Faithful to the arcade**
- The original game program, from your own files, at the speed of the cabinet (54.7 pictures a second)
- *Purist 1994* (F2) shows the original picture pixel for pixel, without any of the options below
- The cabinet's own test menu is still there (F10)
- All six areas, one to three players

**Picture**
- Widescreen, 16:9 or 21:9, that shows more of the level on both sides. Nothing is stretched, and you can hit enemies there.
- Smooth motion between the game's own pictures, for fast screens
- Sprites redrawn at the resolution of your screen
- Softer screen flashes, other crosshairs, glow, CRT look, HDR output
- Your own HD sprites

**Controls**
- 1, 2 or 3 players with mouse, controllers, or both
- Xbox, PlayStation, Nintendo Switch, 8BitDo and many other controllers, with rumble and buttons you can change
- A mouse or light gun per player

**Settings menu in the game (F1)**, in English or Dutch
- Free Play, cheats, level select, picture, controls and sound
- Works with mouse, keyboard and controller

## Installing

1. Make a folder, for example `C:\Games\RevXRecomp`.
2. Put everything from the zip in it.
3. Add your own `revx.zip`. Do not unpack it. Or start the program and pick the file when it asks.
4. Double-click `RevXRecomp.exe`.

The first start takes a few seconds longer, because the light guns of the cabinet are calibrated then.

Windows may show "Windows protected your PC", because the program has no digital signature. Choose **More info**, then **Run anyway**.

## RecompLauncher

The zip contains a `recomplauncher.json`. A launcher that reads this file asks for your `revx.zip`, starts the game with it, shows the settings on the game's page and backs up your settings and scores. Everything the game writes then goes into the launcher's own data folder (`recompdata`).

You can use the same options yourself, for example in a shortcut:

| Option | What it does |
| --- | --- |
| `--rom <file>` | Use this `revx.zip` |
| `--data <folder>` | Keep settings, scores, logs and exported sprites in this folder |
| `--fullscreen`, `--windowed` | For this start only |
| `--preset purist`, `--preset modern` | Start with this picture preset |
| `--aspect 4:3`, `16:9` or `21:9` | Start with this picture shape |
| `--area 1` to `6` | Start in this area |

Without them, everything is in the same folder as `RevXRecomp.exe`. The program never goes online and does not update itself.

## Controls

| | Mouse and keyboard | Xbox | PlayStation |
| --- | --- | --- | --- |
| Aim | Mouse | Left or right stick | Left or right stick |
| Shoot | Left button | RT or A | R2 or Cross |
| Throw a CD | Right button | LT, B or X | L2, Circle or Square |
| Start | `1` (players 2 and 3: `2`, `3`) | Menu button | Options |
| Insert coin (only with Free Play off) | `5` (players 2 and 3: `6`, `7`) | View button | Create or Share |
| Settings | `F1` or `Esc` | Y | Triangle |
| Full screen | `F11` or `Alt+Enter` | – | – |
| Pause | `P` | – | – |
| Presets: purist / modern | `F2` / `F3` | – | – |
| Measurements | `F9` | – | – |
| Cabinet test menu | `F10` | – | – |

The first controller you touch plays player 1, next to the mouse. The next ones play player 2 and 3.

## FAQ: the F1 menu

**How do I open the menu?**
Press F1 or Esc, or Y (Triangle) on a controller. The game pauses while the menu is open. Changes are saved when you close it.

**How do I change something?**
- Mouse: click a line to change it. The right button goes back one step.
- Keyboard: Tab for another page, arrow keys and Enter.
- Controller: LB and RB for another page, left and right to change, A to select, B to close.

### Cheats

| Setting | What it does |
| --- | --- |
| **Unlimited energy, gun power, CDs** | For any of the three players. |
| **Unlimited continues** | Always 9 credits. Not needed with Free Play. |
| **Level** / **Start this level now** | Begins in the area you choose: Los Angeles, helicopter flight, Amazon, Pacific Rim, Middle East or Wembley. |
| **RAM scanner** | Find and freeze values in the game's memory. |

Cheats are off again every time you start the program.

### Picture

| Setting | What it does |
| --- | --- |
| **Purist 1994** / **Ultra modern** | The original picture, or all improvements at once. |
| **Aspect ratio** | 4:3 (original), 16:9 or 21:9. Widescreen shows more of the level. |
| **Shoot in the extra edges** | Also hit what is in the extra picture. This makes the game a little easier. |
| **Smooth motion** | Extra steps between the game's own pictures. Costs 18 ms of picture delay; your crosshair always follows at once. |
| **Sprite scaling** | Blocks (original), sharp or smooth. |
| **Crosshair** | Original, cross, dot, circle or hidden. |
| **Screen flashes** | The original flashes, softer ones, or only the muzzle flash. |
| **HDR output** | Turn on HDR for the screen in Windows first. |
| **CRT look** | Scanlines, mask and a curved picture. |
| **HD sprites** | *Export the sprites on screen* writes templates to `hd_export`. Enlarge them, save them as DDS under the same name in the `hd` folder and start again. |

### Game

| Setting | What it does |
| --- | --- |
| **Free Play** | On: just press Start. Off: insert coins first. If the game does not follow at once, choose **Restart game**. |
| **Skip the power-on test** | The cabinet tests its memory for nine seconds. On: quickly, in the background. |
| **Restart game** | Turns the cabinet off and on again. Scores are kept. |
| **Language** | English or Dutch, for the menu and messages. |
| **Quit** | Closes the program. |

### Controls and sound

| Setting | What it does |
| --- | --- |
| **First controller plays** | Player 1, or player 2 to play together with one mouse and controllers. |
| **Aiming speed**, **Dead zone**, **Rumble** | For all controllers. Raise the dead zone when the crosshair drifts by itself. |
| **Buttons** | Select an action and press the new button. |
| **A mouse / light gun per player** | Up to three players each get a mouse or light gun of their own. |
| **Volume**, **Mute** | The sound of the game. |

## FAQ: problems

**It says ROM chips are missing or different.**
The program needs the complete set of revision 2.0 in one `revx.zip`. Other revisions do not work.

**It says the graphics card is not supported.**
You need DirectX 12 with Shader Model 6.0. Installing the newest graphics driver often helps.

**My controller does nothing.**
Most controllers work right away, also when you connect them while playing. For an unusual one, add its line from [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) to a `gamecontrollerdb.txt` in the data folder. A controller only counts while the game is in front.

**The picture is not smooth.**
Turn on VSync, or lower *Render scale* in F1 > Picture.

**Something goes wrong. What do you need to know?**
Open an [issue](https://github.com/tworth801/RevXRecomp/issues) and add `logs/RevXRecomp.log`. It holds the version, your graphics card, controller names and the error, and possibly the path of your ROM file.

**How do I start with everything reset?**
Close the program and delete `config.json` (settings) and `nvram.bin` (scores and cabinet settings).

## Requirements

- Windows 10 or 11, 64-bit
- A DirectX 12 graphics card with Shader Model 6.0

## Building from source

All source code is in this repository, except [SDL3](https://github.com/libsdl-org/SDL), which the build downloads. No game files are needed. On Ubuntu 24.04 (packages `cmake`, `g++-mingw-w64-x86-64-posix`, `ninja-build`, `zip`, `unzip` and `curl`):

```
bash tools/package.sh 1.0.0
```

The result is `dist/RevXRecomp-v1.0.0-Windows-x64.zip`, the same way the included GitHub workflow makes a test build. That route has not been run yet for this game; version 1.0.0 was built on Windows with llvm-mingw, CMake and Ninja, and packed with `tools/package.ps1`.

| Folder | What is in it |
| --- | --- |
| `src/core` | The arcade board: processors, sound and the ROM check |
| `src/engine` | Widescreen, smooth motion, cheats and settings |
| `src/app` | Window, controllers, menu and Direct3D 12 renderer |
| `shaders`, `generated_shaders` | The shaders, as text and compiled |
| `tools`, `dev`, `tests` | Packaging, icon, the static recompiler and test tools |
| `docs` | [How the game works inside](docs/REVERSE-ENGINEERING.md) (Dutch) |

**How it works:** the download contains no translated game code. It runs the original program from your own files on a built-in processor core, and draws every sprite again with Direct3D 12. You can also translate your own ROM to C++ and build a statically recompiled version:

```
cmake -S . -B build && cmake --build build --target revxrecomp
build/revxrecomp revx.zip tools/revx.entries generated
bash tools/package.sh 1.0.0 generated
```

Both versions gave the same result over the first 2,500 frames of each of the six areas (compared every 10 frames). **Never share `generated/` or the zip with `private` in its name: they contain game code.**

## Known limitations

- Not tested yet: a full game from start to finish, real controllers, HDR screens, variable refresh rate, light guns and several mice at once.
- In 21:9 some scenery ends before the edge of the screen, and enemies can appear in view, because the game was made for 4:3.
- The later parts of areas 3 to 6, the ending and the credits have not been checked in widescreen.
- Only revision 2.0 works.
- No online play.

## Credits and licenses

*Revolution X* and its program, graphics and sound belong to their owners. This is an unofficial project, not made or endorsed by them. The program icon is original artwork.

The program's own code is under the [BSD 3-Clause license](LICENSE). The processor core and the behaviour of the arcade board are based on [MAME](https://github.com/mamedev/mame). It grew out of T2 Recomp, which has the same licence. This program also uses SDL 3, Dear ImGui, miniz, JSON for Modern C++ and SDL_GameControllerDB. See [THIRD_PARTY.md](THIRD_PARTY.md).
