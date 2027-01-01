# Revolution X Recomp

Windows-versie van *Revolution X* (Midway, 1994, revisie 2.0). Je hebt je eigen ROM-set nodig (`revx.zip`).

## Spelen

1. Pak de zip uit, zet `revx.zip` naast `RevXRecomp.exe` en start het programma. Zonder ROM vraagt het programma erom.
2. Free Play staat aan: druk op `1`, of op Start van je controller. Richt met de muis of een stick.
3. Het programma start in het Engels. Nederlands kies je in F1 > Game > Language.

| Toets | Werking |
| --- | --- |
| F1 of ESC | Instellingen: cheats, beeld, spel, besturing, geluid |
| Muis | Richten; links schieten, rechts een cd gooien |
| 1 / 2 / 3 | Start speler 1 / 2 / 3 |
| 5 / 6 / 7 | Munt speler 1 / 2 / 3 (alleen nodig met Free Play uit) |
| F2 / F3 | Puristisch 1994 / Ultra modern |
| F11 of Alt+Enter | Volledig scherm |
| P / F9 / F5 | Pauze / meetwaarden / shaders herladen |
| F10 | Testmenu van de arcadekast |

**Controllers.** Xbox, PlayStation, Switch, 8BitDo en andere merken, ook aan te sluiten tijdens het spel. Knoppen zoals op een Xbox-controller:

| Knop | Werking |
| --- | --- |
| Linker- of rechterstick | Richten |
| RT of A | Schieten |
| LT, B of X | Cd gooien |
| Menu / View | Start / munt |
| Y | Instellingen |

De eerste controller speelt speler 1, naast de muis; de volgende spelen speler 2 en 3. De controller die je het eerst gebruikt, telt als eerste. Samen spelen met een muis en controllers: zet F1 > Besturing > *Eerste controller speelt* op Speler 2. Daar stel je ook knoppen, richtsnelheid, dode zone en trillen in.

De eerste start duurt een paar seconden langer: het programma kalibreert dan de lightguns van de kast. Scores en credits staan in `nvram.bin`, instellingen in `config.json`.

**Arcadekast.** Vaste guns met potmeters, die Windows als joystick ziet, werken rechtstreeks. Kies F1 > Besturing > *Deze gun instellen*, haal de trekker over en schiet op de drie doelen. Herhaal dit voor elke speler en stel daarna de overige knoppen in. Met *Terugslagsignalen sturen* geeft het spel elk schot door op TCP-poort 8000 (`P1_CtmRecoil` en `Player1_Gun_Recoil`, ook voor 2 en 3), alleen op deze pc. Hook of the Reaper en MAMEHooker lezen zulke signalen. Dit is getest met nagebootste joysticks en een testprogramma, nog niet met echte guns of spoelen.

**Cheats.** F1 > Cheats: onbeperkte energie, gunpower en cd's (per speler), onbeperkt doorgaan, en direct in een van de zes gebieden beginnen.

**HD-sprites.** F1 > Beeld > *Exporteer sprites in beeld* maakt sjablonen in `hd_export`. Vergroot ze (4x bijvoorbeeld), bewaar ze als DDS (BC7) onder dezelfde naam in `hd` en herstart. Een vervangen sprite houdt vaste kleuren en doet dus niet mee met paletfades.

## Bestanden

Alles staat naast `RevXRecomp.exe`: `config.json`, `nvram.bin`, `logs` en `hd_export`. Start je het spel via RecompLauncher, dan staan ze in `recompdata` in de map van het spel.

## Een nieuwe versie uitbrengen

1. Pas het versienummer aan in `CMakeLists.txt` en `src/app/app.rc`, en schrijf in `CHANGELOG.md` wat er nieuw is.
2. Bouw het programma, test het en pak het in met `tools/package.ps1`.
3. Maak op GitHub een release met een nieuwe tag, bijvoorbeeld `v1.0.1`, en voeg de zip zonder `private` in de naam toe. De workflow *build* maakt op verzoek een testversie op GitHub; die is voor dit spel nog niet geprobeerd en verandert niets aan releases.
4. RecompLauncher installeert en werkt bij vanuit die releases.

Deel nooit: de ROM, de map `generated`, een zip met `private` in de naam, of `hd_export`. Daar zit inhoud van het spel in.
