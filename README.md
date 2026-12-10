# RoN Black

AI and difficulty overhaul for **Ready or Not**, built from the game's vanilla files with its own tooling. Pak-only: no UE4SS required.

*Español más abajo.*

## What it does

Adds three new difficulties next to the vanilla ones: **CASUAL+**, **STANDARD+** and **HARD+**.

| | CASUAL+ | STANDARD+ | HARD+ |
|---|---|---|---|
| Player health | 210 | 210 | 200 |
| Max damage per hit | 65 | 100 | 120 |
| Bandages | unlimited | 6 | 4 |

- **Suspects with a personality per map**: improvised, criminals, professionals or fanatics (morale, stress, surrender, suicide, fleeing, accuracy).
- **Less omniscient suspects**: they track your last position for less time, react slower to noise and miss more while moving.
- **More tactical suspects**: they take cover more, reposition after 12 s, flank more often and lay down suppressing fire.
- **Sharper SWAT team**: faster reactions, better aim, longer hearing and sight range, and they turn 1.5× faster.
- **Explosive vests** detonate when shot, with a 0.7 s fuse.
- More time on timed missions; breaching and C2 hit morale harder.

Optional pak: slimmer SWAT collision (radius 15) so your team blocks doorways less.

The full design, with every value and the reason behind it, is in [`design/DISENO.md`](design/DISENO.md) (Spanish). All values live in [`design/cambios.json`](design/cambios.json).

## Install

Copy into `Ready Or Not\ReadyOrNot\Content\Paks\~mods\` **one** main pak:

| Pak | Extra |
|---|---|
| `pakchunk99-Mods_RoNBlack_P.pak` | — (recommended) |
| `..._SinTrampas_P.pak` | no traps |
| `..._MasSospechosos_P.pak` | suspects ×1.4, for 4+ players |
| `..._MenosCiviles_P.pak` | civilians ×0.4 |
| combinations, e.g. `..._SinTrampas_MasSospechosos_P.pak` | both |

*(optional)* `pakchunk9999-Mods_RoNBlack_ColisionSWAT15_P.pak`.

Do not combine it with other mods that change the same difficulty files or AI assets.

## Build from source

See [`SETUP.md`](SETUP.md). Game files are not included in this repository; the build script reads them from your own copy of the game.

## License

GPL-3.0. Ready or Not and its assets belong to VOID Interactive.

---

## Español

Rediseño de IA y dificultad para **Ready or Not**, hecho desde los archivos vanilla del juego con herramientas propias. Solo paks: no necesita UE4SS.

Agrega tres dificultades junto a las del juego: **CASUAL+**, **STANDARD+** y **HARD+**. Incluye sospechosos con personalidad por mapa, menos omniscientes y más tácticos; un equipo SWAT más rápido y preciso; chalecos bomba que explotan al recibir un disparo, y más tiempo en las misiones con reloj.

**Instalación:** copia `pakchunk99-Mods_RoNBlack_P.pak` (y opcionalmente el pak de colisión) en `Ready Or Not\ReadyOrNot\Content\Paks\~mods\`.

El diseño completo está en [`design/DISENO.md`](design/DISENO.md).
