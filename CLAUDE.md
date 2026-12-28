# Revolution X Recomp: overdracht

Native Windows-recompilatie van Revolution X (Midway X-Unit, 1994, revisie 2.0) in C++23, SDL3 en Direct3D 12. Voortgekomen uit T2 Recomp 1.2.0. Schrijf Nederlands, kort en in gewone taal.

## Vaste regels
- Zet nooit de ROM, `generated/`, `hd_export/` of een zip met `private` in de naam in de repository of in een release. Daar zit spelcode of spelbeeld in.
- Preset Puristisch 1994 toont het originele beeld: elke nieuwe optie staat daar uit.
- Nieuwe code-hook: adres toevoegen aan `is_hook()` (`tms34010.hpp`) en `code_hook()` (`xunit.cpp`), daarna `revxrecomp` opnieuw draaien.
- `KEEP` in `recomp_ops.hpp` niet weghalen: clang 21 telt anders wachtlussen een cyclus verkeerd.
- Claim niets wat niet getest is.

## Getest (1.0.0, op een echte pc met een RTX 4060)
- [x] `engine_test`: zes delen, alles geslaagd (cheats, free play, zes startgebieden, drie spelers, richten in de randen, breedbeeld, scanner).
- [x] Gerecompileerd en interpreter geven dezelfde uitkomst: zes gebieden, eerste 2500 frames, elke 10 frames vergeleken (`dev/eq.cpp`).
- [x] Beeld van alle zes startgebieden in 16:9, deels in 21:9 en 4:3, via `--test-shot`.
- [x] HD-sprites: 36 geexporteerd, aangepast en alle 36 weer geladen (`--test-menu 9` exporteert).

## Nog niet getest
- [ ] Een heel spel van begin tot eind, einde en aftiteling, latere delen van gebied 3 t/m 6.
- [ ] Geluid op het gehoor, echte controllers, lightguns, meerdere muizen, HDR, VRR.
- [ ] `tools/package.sh` en de GitHub-workflow voor dit spel.

## Bouwen
CMake met llvm-mingw en Ninja: `-DSDL3_DIR=<SDL3 cmake-map>`, en `-DREVX_GENERATED_DIR=<uitvoer van revxrecomp>` voor de prive-versie. Inpakken: `tools/package.ps1 -Version 1.0.0 -Exe <exe>` (`-Private` voor de vertaalde versie).
Shaders gewijzigd? `python tools/embed_shaders.py <dxc> shaders generated_shaders/shader_blobs.inc`. Instelling gewijzigd? Werk `recomplauncher.json` bij en draai `tools/check_manifest.py`.

## Testgereedschap
- `engine_test <revx.zip> [1..6]`: eindtest, delen kunnen tegelijk.
- `RevXRecomp.exe --area 3 --test-ticks 500 --test-shot beeld.bmp [--test-menu 1..5]`: maakt zonder zichtbaar venster een schermafbeelding.
- `dev/`: `tour` (speelt zelf), `eq` (vergelijkt vertaald met interpreter), `lockstep`/`diverge` (zoekt de eerste afwijking).
