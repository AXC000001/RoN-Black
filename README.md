<div align="center">

<img src="media/portada.png" alt="RoN Black" width="100%">

### Smarter enemies. A team you can trust.

AI and difficulty overhaul for **Ready or Not**, built from the game's own files.

[![Nexus Mods](https://img.shields.io/badge/Download-Nexus%20Mods-ff8a2a?style=for-the-badge)](https://www.nexusmods.com/readyornot/mods/9651)
[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-ff3b30?style=for-the-badge)](LICENSE)
[![Game build](https://img.shields.io/badge/Steam%20build-27084019-8a929c?style=for-the-badge)](#compatibility)

**CASUAL+** · **STANDARD+** · **HARD+**
<br><sub>Three new difficulties next to the vanilla ones. Switch back any time.</sub>

[Features](#features) · [Install](#install) · [Requirements](#requirements) · [Build](#build-from-source) · [Español](#español)

</div>

---

## Two files

| | File | What it is | Needs |
|---|---|---|---|
| 🟥 | **RoN Black** | Main file. Paks only. | Nothing |
| 🟧 | **RoN Black Plus** | Optional. C++ module that makes your SWAT smarter. | UE4SS 4.0.0 |

RoN Black works on its own. Plus only adds to it.

## Features

### RoN Black

<table>
<tr>
<td width="50%" valign="top">

**🧍 Player**
- Health **210** (**200** on HARD+)
- A cap on damage per hit: no more one-shots
- **6** / **4** bandages on STANDARD+ / HARD+

**🎯 Suspects**
- **A personality per map:** improvised, criminals, professionals or fanatics. Morale, surrender, fleeing, suicide and accuracy change with each one.
- **More tactical:** they take cover, reposition instead of camping, flank more often and lay down suppressing fire.
- **Less omniscient:** they track your last position for less time, react slower to noise and miss more while moving.
- **Explosive vests** detonate when shot, with a 0.7 s fuse.

</td>
<td width="50%" valign="top">

**🛡️ Your SWAT team**
- **250** health
- Faster reactions and better aim
- Longer hearing and sight
- They turn **1.5×** faster

**⏱️ Missions**
- More time on timed missions (bomb, active shooter)
- Breaching and C2 hit suspect morale harder

**⚙️ Installer options**
- No traps
- More suspects (×1.4, for 4+ players)
- Fewer civilians (×0.4)
- Slimmer SWAT collision: your team blocks doorways less

</td>
</tr>
</table>

### RoN Black Plus

| Feature | What your SWAT do |
|---|---|
| **Assisted arrests** | A free officer cuffs surrendered suspects and civilians and collects dropped weapons when no threat is in sight. |
| **Tactical reload** | Swap a half-empty magazine when things are calm. |
| **Back to the primary** | Holster the sidearm and go back to the rifle when calm. |
| **Reaction under fire** | Crouch and return fire; step out of the line of fire if they can't see the shooter; turn if shot from behind; fall back to cover when badly wounded. |
| **Line of fire** | Hold fire if a civilian, hostage or surrendered suspect is in the way. |
| **Hostage-takers** | An officer alone takes cover instead of rushing them. |
| **Stuck suspects** | Fixes suspects left with their hands up who never finish surrendering. |
| **No walking backwards** | The officer in front faces forward, even when you walk among them. |

> [!TIP]
> Every feature can be turned off in `config.ini`. If **SWAT Unleashed** is active, Plus turns its SWAT features off to avoid conflicts.

## Install

### RoN Black

1. **Vortex / Mod Organizer 2:** install it and choose your options in the installer.
2. **Manual:** copy **one** main `.pak` (and optionally the collision `.pak`) into
   ```
   Ready Or Not\ReadyOrNot\Content\Paks\~mods
   ```
3. In game, pick **CASUAL+**, **STANDARD+** or **HARD+**.

<details>
<summary>Which main pak?</summary>

| Pak | Extra |
|---|---|
| `pakchunk99-Mods_RoNBlack_P.pak` | — (recommended) |
| `..._SinTrampas_P.pak` | no traps |
| `..._MasSospechosos_P.pak` | suspects ×1.4, for 4+ players |
| `..._MenosCiviles_P.pak` | civilians ×0.4 |
| combinations, e.g. `..._SinTrampas_MasSospechosos_P.pak` | both |

Optional: `pakchunk9999-Mods_RoNBlack_ColisionSWAT15_P.pak`.
</details>

### RoN Black Plus

1. Install **UE4SS 4.0.0** first.
2. **Mod Organizer 2** with the [Ready or Not plugin](https://github.com/AXC000001/Ready-or-Not-MO2-Plugin): install UE4SS and `RoN-Black-Plus-<version>.zip` as normal mods.
3. **Manual:** extract the zip into
   ```
   Ready Or Not\ReadyOrNot\
   ```
   The mod ends up in `Binaries\Win64\ue4ss\Mods\RoNBlackPlus\`, next to its `config.ini`.

## Requirements

| | Requirement |
|---|---|
| RoN Black | None |
| RoN Black Plus | [UE4SS 4.0.0](https://github.com/UE4SS-RE/RE-UE4SS/releases) |
| Mod Organizer 2 users | [Ready or Not plugin](https://github.com/AXC000001/Ready-or-Not-MO2-Plugin) |

### Compatibility

- Built for Steam build **27084019**.
- Works with **RoN Black Recoil**.
- Don't combine it with other mods that change the same difficulty files or AI assets (for example, other AI overhauls).
- Multiplayer is untested.

## Build from source

See [`SETUP.md`](SETUP.md) to set up the tools and [`MODDING.md`](MODDING.md) to change values, assets or Plus features. Game files are not included in this repository; the build script reads them from your own copy of the game.

The full design, with every value and the reason behind it, is in [`design/DISENO.md`](design/DISENO.md) (Spanish). All values live in [`design/cambios.json`](design/cambios.json).

## Shout outs

- **VOID Interactive**, for Ready or Not.
- The **UE4SS team**, for the framework RoN Black Plus runs on.
- **ArmedArmy's SWAT AI Overhaul** was a reference for the damage and health values. No files from it are used: every value is written on top of the vanilla files.

## License

[GPL-3.0](LICENSE). Ready or Not and its assets belong to VOID Interactive.

---

## Español

<details>
<summary><b>Leer en español</b></summary>

<br>

**RoN Black** rediseña la IA y la dificultad para que **los enemigos se sientan humanos** y **tu equipo SWAT sea de fiar**, sin que todo te mate de un tiro. Agrega **CASUAL+**, **STANDARD+** y **HARD+** junto a las dificultades originales.

**Descarga:** [Nexus Mods](https://www.nexusmods.com/readyornot/mods/9651)

### Dos archivos

| Archivo | Qué es | Necesita |
|---|---|---|
| **RoN Black** | Principal. Solo paks. | Nada |
| **RoN Black Plus** | Opcional. Módulo C++ que hace más listos a los SWAT. | UE4SS 4.0.0 |

### RoN Black

- Vida del jugador **210** (200 en HARD+), tope de daño por impacto y **6** / **4** vendas en STANDARD+ / HARD+.
- Sospechosos con **personalidad por mapa**: improvisados, criminales, profesionales o fanáticos.
- Más tácticos: se cubren, se reposicionan, flanquean y hacen fuego de supresión.
- Menos omniscientes: te siguen menos tiempo, reaccionan peor al ruido y fallan más en movimiento.
- SWAT con **250 de vida**, mejores reflejos y puntería, más oído y vista, y giran **1.5×** más rápido.
- Los chalecos bomba explotan si les disparas, con una mecha de 0.7 s.
- Más tiempo en misiones con reloj; el breaching y el C2 bajan más la moral.
- Opciones del instalador: sin trampas, más sospechosos, menos civiles y colisión SWAT más fina.

### RoN Black Plus

- **Arrestos asistidos:** un agente libre esposa a rendidos y civiles y recoge armas tiradas.
- **Recarga táctica** en calma y **vuelta al arma principal** después de usar la pistola.
- **Reacción bajo fuego:** se agachan y responden, salen de la línea de fuego, giran si les disparan por la espalda y se retiran heridos.
- No disparan con un civil, rehén o rendido en la línea de tiro, y no enfrentan solos a quien tiene un rehén.
- Arregla sospechosos atascados con las manos arriba, y nadie camina de espaldas.
- Todo se apaga desde `config.ini`. Si SWAT Unleashed está activo, Plus apaga sus funciones de SWAT.

### Instalación

- **RoN Black:** Vortex / MO2 con el asistente, o copia **un** `.pak` principal a `ReadyOrNot\Content\Paks\~mods`. En el juego elige CASUAL+, STANDARD+ o HARD+.
- **RoN Black Plus:** instala antes UE4SS 4.0.0. Con MO2 y el [plugin de Ready or Not](https://github.com/AXC000001/Ready-or-Not-MO2-Plugin), instálalo como cualquier mod; a mano, descomprime el zip en `Ready Or Not\ReadyOrNot\`.

### Requisitos

- RoN Black: ninguno. RoN Black Plus: [UE4SS 4.0.0](https://github.com/UE4SS-RE/RE-UE4SS/releases).
- Hecho para la build de Steam 27084019. Funciona con RoN Black Recoil. No probado en multijugador.
- No lo combines con otros rediseños de IA.

El diseño completo, con cada valor y su razón, está en [`design/DISENO.md`](design/DISENO.md). Para modificar el mod, ver [`MODDING.md`](MODDING.md).

</details>
