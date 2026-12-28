# Hoe Revolution X (revisie 2.0) van binnen werkt

Alles hieronder is gevonden in het draaiende programma en daarna getest (`tests/engine_test.cpp`). Adressen zijn bitadressen van de TMS34020.

## Programma

Bij het opstarten kopieert het spel zijn hele ROM (vanaf `0xFF800000`) naar RAM op `0x20800000` en draait daar verder. Daar vertaalt `revxrecomp` de code dus ook. De zelftest draait nog uit ROM, via de ingebouwde interpreter. De vertaalde code wordt pas gebruikt als de kopie in RAM precies gelijk is aan de ROM.

## Geheugenkaart

| Wat | Adres | Toelichting |
| --- | --- | --- |
| Speler 1 / 2 / 3 | `0x203F2D70` / `0x203F33D0` / `0x203F3A30` | vaste structuren, 16-bit velden, stap `0x660` |
| Score | +`0x040` | 32 bits |
| Richtpunt X / Y | +`0x0D0` / +`0x0E0` | 0..399 / 0..253 |
| Energie | +`0x100` | 187 = vol, 0 = speelt niet |
| Gunpower | +`0x110` | 220 = koel, daalt tijdens schieten |
| Cd's | +`0x120` | 25 bij de start |
| Schild | +`0x380` | resterende tikken onkwetsbaar na het meedoen |
| Scene in het gebied | `0x203F4D20` | telt op |
| Tekenvenster X0 / X1 | `0x2001C860` / `0x2001C880` | 0 / 399 |

## CMOS (batterijgeheugen, per byte)

| Wat | Plek | Toelichting |
| --- | --- | --- |
| Credits | `0x9C2`, controle `0x9C9` | controle = omgekeerde bits |
| Startgebied | `0x107B` | 1..6, eigen instelling van de kast |
| Volume | `0x1073` | fabriek `0x3F`; wij zetten `0xD0` |
| Controlesom instellingen | `0x10D8`, `0x10D9` | daalt precies zoveel als een instelling stijgt |

## Breedbeeld

Het spel slaat alles over wat buiten het tekenvenster valt. Wij verbreden dat venster (`CullingHook`), zodat vijanden en decor die al bestaan ook buiten 4:3 getekend worden. Het spel begrenst het richtpunt met hetzelfde venster, dus daar schieten werkt vanzelf. Lucht en grond zijn geen plaatjes maar gewiste rijen met een vaste kleur; `SceneBuilder::FindRowPens` zoekt die kleur per rij en de shader trekt hem door. In het helikoptergebied schuiven de zijkanten van het raam naar de schermrand en herhaalt de bovenrand zich.

De rijen 0 t/m 22 bevatten drie scorepanelen van elk een derde beeldbreedte. Speler 1 gaat naar links, speler 3 naar rechts.

## Richten

De lightgun van de kast geeft maar 256 stappen. Op `0x208EBA00` (een code-hook) vervangen we het berekende punt door de precieze positie van muis of stick.
