# Changelog

## 1.1.0

For builders of arcade cabinets:

- **Mounted arcade guns.** Guns with potentiometers, which Windows sees as an analog joystick (DirectInput), now aim directly, without a program that imitates a mouse. Up to three players, each with their own gun, axes and buttons. F1 > Controls > *Set up this gun*: pull the trigger and shoot three targets.
- **Recoil signals.** F1 > Controls > *Send recoil signals* passes on every shot over TCP port 8000, for programs such as Hook of the Reaper and MAMEHooker. Off by default.

Tested with simulated joysticks and a test program on the port, not yet with real guns or solenoids.

## 1.0.0

The first version of Revolution X Recomp: the 1994 Midway arcade game *Revolution X* as a native Windows program.

**You need your own `revx.zip` (revision 2.0).** No game files are included.

- **Real widescreen.** 16:9 and 21:9 show more of the level on both sides. Nothing is stretched, and you can hit enemies there too.
- **Smooth motion** on fast screens, while the game itself keeps the speed of the arcade cabinet.
- **Sharp picture.** Sprites are drawn at the resolution of your screen, with optional glow, CRT look, HDR and softer screen flashes.
- **Purist 1994.** Press F2 for the original arcade picture.
- **One to three players** with mouse, controllers or both.
- **Settings menu in the game** (F1, Esc or Y): cheats, start in any of the six areas, picture, game, controls and sound, in English and Dutch.
- **Free Play** is on by default: just press Start.
- **Made for [RecompLauncher](https://recomplauncher.com):** easy setup, settings on the game's page, and backup of your settings and scores.

This is an unofficial project, not made or endorsed by the owners of Revolution X.
