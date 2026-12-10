# RoN Black

![RoN Black](media/portada.png)

**Download:** [Nexus Mods](https://www.nexusmods.com/readyornot/mods/9651)

AI and difficulty overhaul for **Ready or Not**, built from the game's vanilla files with its own tooling. The core is pak-only (no UE4SS); the optional **RoN Black Plus** module adds smarter SWAT behaviour through UE4SS.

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

## RoN Black Plus (optional)

A small C++ module on top of RoN Black for things the paks can't do. It needs **UE4SS 4.0.0**. Without it, RoN Black works the same.

- **Assisted arrests:** a free SWAT officer cuffs surrendered suspects and civilians and collects dropped weapons once no threat is in sight.
- **Tactical reload:** they swap a half-empty magazine when things are calm.
- **Back to the primary:** after switching to the sidearm, they go back to the rifle when calm.
- **Reaction under fire:** they crouch and return fire. If they can't see the shooter, they step out of the line of fire. If shot from behind, they turn. When badly wounded, they fall back to cover.
- **Line of fire:** they hold fire if a civilian, hostage or surrendered suspect is in the way.
- **Hostage-takers:** an officer alone takes cover instead of rushing them.
- **Stuck suspects:** fixes suspects left with their hands up who never finish surrendering.
- **No walking backwards:** the officer in front faces forward, also when you walk among them.

Every feature can be turned off in `config.ini`. If SWAT Unleashed is active, Plus turns its SWAT features off to avoid conflicts.

**Install:** with Mod Organizer 2 and the [Ready or Not plugin](https://github.com/AXC000001/Ready-or-Not-MO2-Plugin), install `RoN-Black-Plus-<version>.zip` like any other mod; UE4SS can be installed the same way. By hand, extract the zip into `Ready Or Not\ReadyOrNot\`, so the mod ends up in `Binaries\Win64\ue4ss\Mods\RoNBlackPlus\`.

## Build from source

See [`SETUP.md`](SETUP.md). Game files are not included in this repository; the build script reads them from your own copy of the game.

## License

GPL-3.0. Ready or Not and its assets belong to VOID Interactive.

---

## Español

**Descarga:** [Nexus Mods](https://www.nexusmods.com/readyornot/mods/9651)

Rediseño de IA y dificultad para **Ready or Not**, hecho desde los archivos vanilla del juego con herramientas propias. Solo paks: no necesita UE4SS.

Agrega tres dificultades junto a las del juego: **CASUAL+**, **STANDARD+** y **HARD+**. Incluye sospechosos con personalidad por mapa, menos omniscientes y más tácticos; un equipo SWAT más rápido y preciso; chalecos bomba que explotan al recibir un disparo, y más tiempo en las misiones con reloj.

**Instalación:** copia `pakchunk99-Mods_RoNBlack_P.pak` (y opcionalmente el pak de colisión) en `Ready Or Not\ReadyOrNot\Content\Paks\~mods\`.

El diseño completo está en [`design/DISENO.md`](design/DISENO.md).

**RoN Black Plus (opcional, requiere UE4SS 4.0.0):** arrestos asistidos, recarga táctica, volver al arma principal, reacción bajo fuego con retirada de heridos, no disparar con inocentes en la línea de tiro, cubrirse ante quien tiene un rehén, arreglo de sospechosos atascados y nadie camina de espaldas. Todo se apaga desde `config.ini`. Con Mod Organizer 2 y el [plugin de Ready or Not](https://github.com/AXC000001/Ready-or-Not-MO2-Plugin) se instala como cualquier mod; a mano, descomprime el zip en `Ready Or Not\ReadyOrNot\`.
