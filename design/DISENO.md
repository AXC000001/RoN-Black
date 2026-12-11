# RoN Black — diseño

Mod nuevo para Ready or Not (build 27084019). **Regla de origen (cambiada 2026-12-09):** daño y vida toman como referencia aproximada el mod SWAT AI Overhaul (1358), pero más balanceados y menos castigadores. No se copian sus archivos: cada valor se escribe aquí sobre los archivos vanilla.

Los valores entre paréntesis son los del juego vanilla; "1358" indica el valor de ese mod.

---

## 1. Jugador y daño (módulo Jugador, salvo `SwatHealth`, que va en IA)

| Parámetro | Casual | Standard | Hard | Razón |
|---|---|---|---|---|
| `PlayerHealth` | **210** (160) | **210** (160) | **200** (160) | Aguantas un tiro de rifle más que en 1358. |
| `DamageCap` (daño máximo por impacto) | **65** (65; 1358: 65) | **100** (70; 1358: 250) | **120** (80; 1358: 250) | 1358 casi lo quita en Standard/Hard; aquí se deja un tope para evitar el "one tap". |
| `Bandages` | infinitas | **6** (inf.; 1358: 5) | **4** (inf.; 1358: 3) | Una venda más que 1358. |
| `SwatHealth` | **250** | **250** | **250** (200) | Como 1358: tus agentes aguantan igual en todas las dificultades. |

**Impactos al torso para caer, sin armadura** (pistola 9 mm 70, rifle 122–135):

| | Casual | Standard | Hard | 1358 Standard/Hard |
|---|---|---|---|---|
| Pistola | 4 | 3 | 3 | 3 |
| Rifle | 4 | 3 | 2 | 2 |

## 2. Armadura

**Vanilla, sin cambios** (kevlar, cerámica, acero y cascos). 1358 tampoco la toca. Lo de "absorbe 90% durante X tiros" queda descartado.

- Se asume que el juego aplica primero la armadura y luego el límite por impacto. **Se verifica en partida.**
- Las subametralladoras comparten munición con las pistolas, así que se comportan como pistolas.

### Cascos y máscaras

**Los cascos se quedan vanilla.** Absorben 1, 2 y 2 tiros. Los totales de abajo son de Standard; en Hard es un tiro menos y en Casual uno más.

| Casco | Assets | Absorbe (vanilla) | **Total de tiros a la cabeza para caer** | Extras (vanilla) |
|---|---|---|---|---|
| Sin casco | — | — | **3** | — |
| Casco normal (todas sus variantes) | `BP_Helmet_Standard`, `Helmet_NoAccessory`, `Helmet_NVG_V2`, `Helmet_GPNVG`, `Helmet_Glasses`, `Helmet_Goggles`, `Helmet_Gasmask_V2` | 1 | **4** | Rebote 25% |
| Casco con máscara balística | `Helmet_BallisticMask`, `BP_Helmet_Mandible` | 2 | **5** | Rebote 33%; protege contra knockout por culatazo |
| Casco pesado (UpArmor) | `Helmet_UpArmor` | 2 | **5** | Reducción 0.80. El juego no trae una versión pesada con máscara. |

- Todo lo del cuerpo y la cabeza **se verifica en partida contando impactos**. Si en vanilla un tiro a la cabeza mata de uno, el límite por impacto no aplica a la cabeza y estos números se rehacen.
- La armadura pesada no puede cubrir brazos ni piernas: el juego solo tiene cobertura de frente, espalda y costados.

## 3. Agentes SWAT

**Vida (`SwatHealth`)**

| Casual | Standard | Hard | Razón |
|---|---|---|---|
| **250** (250) | **250** (250) | **250** (200) | Como 1358: igual en las tres dificultades. |

**Percepción (controlador SWAT, assets)**

| Parámetro | Nuevo (vanilla) | Razón |
|---|---|---|
| Rango de oído | **3000** (1000) | Unos 30 m: oyen pasos y voces en el piso, no a través de todo el mapa. |
| Rango de visión / de pérdida de visión | **5000 / 5500** (2500 / 3500 por defecto del motor) | Igual que la visión de los sospechosos sin alertar (5000): pelea pareja. La pérdida de visión tiene que ser mayor que la visión. |
| Ángulo de visión periférica | **sin cambio** (160°) | El motor mide el ángulo hacia cada lado, no el total: vanilla ya ve 320°. Poner 200 daría 360° (sin puntos ciegos), así que se deja. |

**Reflejos y puntería (INI)**

| Parámetro | Casual | Standard | Hard | Vanilla | Razón |
|---|---|---|---|---|---|
| `SwatSightStimulusReactionTime` | 0.07 | 0.07 | 0.08 | 0.1 | Reaccionan un poco antes al ver una amenaza. |
| `SwatAccuracy` (grados, menor = mejor) | **2.4** | **2.7** | **3.0** | 3.2 / 3.5 / 3.2 | Mejor puntería. En Hard ayudan menos, para que el reto sea tuyo. |
| `SWATRequiredTimeSpentOnTarget` | 0.05 | 0.05 | 0.05 | 0.03 / 0.05 / 0.05 | Igual que vanilla en Standard y Hard. Era 0.03-0.04, pero con frames más largos que ese tiempo (menos de ~30 FPS) el SWAT disparaba pese al bloqueo de "inocente en la línea de tiro" de Plus (comprobado en partida a 28 FPS, 2026-12-11). Con 0.05 el bloqueo aguanta hasta ~20 FPS. |
| `SwatTrackLastKnownPositionTime` | 12 | 12 | 12 | 5 | Vigilan más tiempo la última posición del sospechoso. |

**Colisión (capsule de `CyberneticsSwat_V2`)**

| Parámetro | Nuevo (vanilla) | Razón |
|---|---|---|
| Radio | **15** (20) | Estorban mucho menos en puertas sin atravesarse con paredes ni entre sí. También va como opcional en el instalador, con una versión de radio 13 para quien la quiera aún más fina. |

## 4. Sospechosos: personalidad por misión

Se crean 4 perfiles. Cada misión recibe uno mediante sus secciones de la INI (ajustes que el juego ya admite por mapa).

| Perfil | `SuspectMinMorale` | `SuspectStartingStress` | `SuicideChance` | `ChanceToSurrenderWithItem` | `SuspectAccuracy` (Std) | Idea |
|---|---|---|---|---|---|---|
| **Improvisados** | 0.45 | 0.5 | 0.02 | 0.15 | 4.0 | Ladrones y pandilleros: nerviosos, se rinden fácil y fallan mucho. |
| **Criminales** | 0.65 | 0.3 | 0.08 | 0.12 | 3.4 | Base equilibrada. |
| **Profesionales** | 0.85 | 0.2 | 0.05 | 0.05 | 2.6 | Mercenarios o seguridad privada: disciplinados, rara vez se rinden, apuntan bien. |
| **Fanáticos** | 0.90 | 1.2 | 0.35 | 0.25 | 3.2 | Sectas y extremistas: no se rinden y pueden quitarse la vida. Fingen rendición con más frecuencia. |

Hard aplica −0.5° de `SuspectAccuracy` sobre cada perfil y Casual +0.5°.

**Asignación propuesta (la revisas tú, porque conoces mejor la historia de cada mapa):**

| Perfil | Mapas |
|---|---|
| Improvisados | Gas, FastFood, Coyote, Dealer, Meth_Apartments |
| Criminales | Hotel, Club, Meth, Hospital, Pier, Bank, WetMarket, Lantern, Throttle, Dorms |
| Profesionales | Port, Penthouse, Tower, DataCenter, Agency, Rig, Island, Boat, Narcos, Lawmaker |
| Fanáticos | Ridgeline, Valley, Sins, Farm, Campus, Beachfront, Streamer |

### 4b. Cobertura táctica (todos los sospechosos)

Idea: los sospechosos se cubren más **y se mueven**. No acampan.

| Acción (asset) | Parámetro | Nuevo (vanilla) | Razón |
|---|---|---|---|
| Cubrirse antes del combate (`AP_Cover_Precombat`) | Peso | **4** (3) | La prefieren un poco más que otras acciones. |
| | Tiempo comprometido | **12 s** (8 s) | Aguantan en su cobertura, pero a los 12 s reevalúan y pueden reposicionarse o flanquear. |
| | Penalizaciones (las 4 que restan) | **×0.6** | Les pesa menos la exposición o tener SWAT a la vista al buscar cobertura. |
| Retroceder a cobertura (`AP_Fallback_to_Cover`) | Peso | **3** (1.6) | Bajo presión se retiran a cubrirse en vez de quedarse expuestos. |
| | Tiempo comprometido | 15 s (sin cambio) | — |

**Más creíbles, no más letales (añadido 2026-12-09; se suma a lo anterior):**

| Mejora | Clave | Nuevo (vanilla) |
|---|---|---|
| Flanquean más seguido | `SuspectGlobalFlankCooldown` | Casual 18–24 s (25–30), Standard 10–15 s (15–20), Hard 8–12 s (10–15). Narcos y Club en Hard conservan su 5–10 s. |
| Fuego de supresión mientras otro se mueve | `SuspectSuppressingFirechance` | **0.95** (0.8) |
| No se quedan disparando eternamente desde la misma cobertura | `PerpetualCoverFireTime` | **25 s** (60 s) |
| Huir según el perfil | `SuspectFleeChance` | Improvisados 0.7 · Criminales 0.5 · Profesionales 0.3 · Fanáticos 0.05 (todos 0.5) |

### 4c. Chalecos bomba (`SuspectExplosiveVest`)

| Parámetro | Nuevo (vanilla) | Razón |
|---|---|---|
| `bShouldExplodeOnHit` | **sí** (no) | Disparar a un chaleco es una decisión peligrosa. |
| `ExplosionDamageDelay` | **0.7 s** (0; la propiedad existe en el esquema, falta comprobar en partida que retrasa el daño) | Una mecha corta: un instante para tirarte al suelo o alejarte. Va con la filosofía del mod de poder reaccionar. |
| Daño y radio | sin cambio (400 · 5–12 m) | Dentro del radio interior sigue matando. |

## 5. Módulos e instalador (reorganizado 2026-12-11)

RoN Black es **solo IA** y cambia las dificultades del propio juego (Casual, Standard, Hard). Desde la 0.2.0 ya no hay dificultades propias (CASUAL+, STANDARD+, HARD+): añadían columnas en blanco en el Modo Comandante y obligaban a tocar `DefaultGame.ini` para que salieran las calificaciones. Para jugar vanilla se desactiva el mod.

Cada módulo es un archivo en `design/modulos/`:

| Módulo | Archivo | Contenido |
|---|---|---|
| **IA** (siempre) | `ia.json` | Todo lo de las secciones 2 a 4, `SwatHealth`, el giro SWAT y la moral por brecha y los tiempos de bomba y tirador. |
| **Jugador** | `jugador.json` | `PlayerHealth`, `DamageCap` y `Bandages` (sección 1). |
| **Sin trampas** | `sin-trampas.json` | `MaxTraps` y `MaxTrapsPrePlaced` = 0 en todas las misiones. |
| **Más sospechosos** | `mas-sospechosos.json` | `MinSuspects*` y `MaxSuspects*` ×1.4 redondeado, también por grupo de spawn, para 4 o más jugadores. |
| **Menos civiles** | `menos-civiles.json` | `MinCivilians*` y `MaxCivilians*` ×0.4 redondeado, sin bajar nunca de 1 donde había civiles (p. ej. Island conserva su único civil). La INI no distingue civiles objetivo. |
| **Colisión SWAT** (recomendado) | `colision-swat.json` | Radio de la cápsula SWAT 20 → 15. |

**Por qué un solo pak por combinación:** los módulos cambian los mismos archivos (las 3 INI de dificultad; la IA y la colisión, el mismo asset del SWAT). Un archivo solo lo puede reemplazar un pak, así que `build.ps1` junta los módulos elegidos y `build-all.ps1` compila todas las combinaciones (5 opcionales = 32 paks). Si dos módulos dan valores distintos a la misma clave, la compilación falla en vez de elegir uno.

**FOMOD** (`tools/scripts/build-fomod.ps1` → `dist\RoN-Black-<versión>.zip`): una pregunta Sí/No por módulo opcional, generada desde el bloque `modulo` de cada JSON. Cada respuesta pone una flag y el instalador copia el único pak de esa combinación.

**Ideas sin hacer:** colisión SWAT muy reducida (radio 13); un módulo "solo SWAT".

**Estructura (decidida 2026-12-09):**
- **RoN Black (núcleo):** solo paks + instalador FOMOD. Si un parche lo rompe, se regenera desde los archivos vanilla nuevos con `build-all.ps1`.
- **RoN Black Plus (opcional):** UE4SS. Si un parche rompe UE4SS, solo se pierden los extras.
## 6. Técnica / optimización

- **Las INI se generan por script:** se parte de la vanilla y se aplica una tabla de cambios (`design/modulos/*.json`). Así, cuando el juego se actualice, se regenera todo en un minuto, sin fusiones a mano.
- **Solo se tocan 5 assets:** el controlador SWAT, el personaje SWAT, 2 acciones de cobertura y el chaleco bomba (la armadura quedó vanilla, sección 2). Los cascos quedan vanilla. Menos assets significa menos riesgo de crash tras un parche.
- **Sin `DefaultGame.ini`:** desde la 0.2.0 el mod usa las dificultades del juego, así que las calificaciones de misión funcionan sin tocar `DifficultyOrder` (la 0.1.1 lo parcheaba para CASUAL+/STANDARD+/HARD+).
- **No se tocan las DataTables de sospechosos.** Toda la personalidad va por INI, que no se rompe con los cambios de índices de los parches.

**Giro SWAT** (valores vanilla leídos en partida con UE4SS el 2026-12-09; en `work\valores-vanilla-swat.txt`). Se ponen en `CyberneticsSwat_V2`; el módulo de colisión se junta con ellos en el mismo asset.

| Propiedad | Nuevo (vanilla) |
|---|---|
| `FocusTurnSpeed` | **9** (6) |
| `TurnDegreesPerSecond` | **90** (60) |
| `ActorRotationInterpStandingSpeed` | **7.5** (5) |
| `ActorRotationInterpMovingSpeed` | **9** (6) |

Todo ×1.5: giran más rápido sin verse robóticos. `RotationRate` vale 0 y no se usa (la rotación va por las propiedades de arriba).

## Estado de la compilación (2026-12-11)

Todo sale de `design/modulos/*.json` con `tools/scripts/build.ps1` (un pak) o `build-all.ps1` (todas las combinaciones). Los assets convertidos se guardan en `work\build\_cache`, indexados por el asset original y sus cambios: cada asset distinto se convierte una sola vez (las 32 combinaciones tardan ~20 s).

| Pak | Contenido |
|---|---|
| `pakchunk99-Mods_RoNBlack_P.pak` | Solo IA: las 3 INI de dificultad del juego + controlador SWAT, personaje SWAT (giro), 2 acciones de cobertura y chaleco bomba. |
| `pakchunk99-Mods_RoNBlack_<Modulos>_P.pak` | Lo mismo más los módulos del nombre, en el orden `Jugador`, `SinTrampas`, `MasSospechosos`, `MenosCiviles`, `ColisionSWAT`. |

Valores de los añadidos que entraron:

| Idea | Clave | Cambio |
|---|---|---|
| Sospechosos menos omniscientes | `SuspectTrackLastKnownPositionTime` | ×0.5 (Standard 90 → 45 s) |
| | `SuspectSoundStimulusReactionTime` | 0.2 / 0.15 / 0.12 (vanilla 0.15 / 0.05 / 0.05) |
| Más fallos disparando en movimiento | `SuspectAccuracyLostPerMeterSecond` | ×1.5 (también en los mapas que lo sobrescriben) |
| Más tiempo con reloj | `BombTimer`, `ASTimeBeforeTargetingFirstCivilian`, `ASTimeBetweenTargetingCivilians` | ×1.25 |
| Breaching y C2 pesan más en la moral | `KickDoorMorale`, `C2DetonateMorale`, `BreachingShotgunMorale`, `BatteringRamMorale` `.Damage` | ×1.25 |

**Quedó fuera por ahora:**
- `LowReadyDistance`: en vanilla vale 3.4e38 (el máximo de un float, o sea "sin límite"); no está claro qué haría bajarlo, así que no se toca.
- Colisión 13 (la 15 sí está, como módulo).
- Hotel solo tiene sección propia en Standard; en Casual y Hard usa los valores globales.

## Pendiente de decidir

- [x] Nombre del mod: **RoN Black** (antes "RoN AI"). Usa las dificultades del juego (las propias CASUAL+/STANDARD+/HARD+ se quitaron en 0.2.0).
- [ ] Asignación de perfiles por mapa.
- [ ] Valores de esta tabla (cualquier número se puede mover).

---

## Añadidos (decididos 2026-12-09)

**RoN Black (paks), además de todo lo anterior:**
- ~~Dificultades propias junto a las vanilla~~ (quitadas en 0.2.0: ver sección 5).
- Sospechosos menos omniscientes: menos tiempo siguiendo tu última posición y reacción al sonido menos precisa.
- Más fallos al disparar en movimiento.
- Más tiempo en misiones con reloj (bomba, tirador activo), para compensar la cobertura táctica.
- Más impacto del breaching y el C2 en la moral, si los ajustes de la INI lo permiten.
- SWAT: disparan más cerca de compañeros sin bajar el arma (`LowReadyDistance`), y giran torso y piernas más rápido (`FocusTurnSpeed`, `RotationRate`).

**RoN Black Plus (módulo opcional, requiere UE4SS, código propio escrito desde cero):**
- Fase Lua: sin arrestos ni evidencia automáticos; recarga táctica en calma y volver al arma principal; el que va adelante mira al frente; no caminar de espaldas tras pasar una puerta; no atacar solo al que tiene un rehén; arreglo de sospechosos atascados con las manos arriba.
- Fase C++: reacción rápida solo ante amenazas de frente y más lenta ante rendiciones falsas; disparar a lo expuesto y no a la cobertura; agacharse si les disparan por la espalda; paso lateral si no pueden devolver el fuego.
- Fuera: recogida de armas por elemento (13) y buscar línea de tiro moviendo el cañón (3).

**Reacción autónoma bajo fuego (Plus, fase C++; decidido 2026-12-09).** Los SWAT no esperan la orden de cubrirse:

| Situación | Reacción |
|---|---|
| Ven al tirador y tienen línea de tiro | Disparar y agacharse |
| Les disparan y no ven de dónde | Salir de la línea de fuego (paso lateral o cobertura más cercana) y mirar hacia el origen |
| Les disparan por la espalda | Agacharse, girar y responder |
| Herido (vida < 40%) | Retroceder a cobertura; otro responde |
| Civiles o rehenes en la línea de tiro | No disparar; cubrirse |

Referencia vista (no copiada): SWAT Unleashed solo reacciona estando quieto (girar, agacharse, aviso por radio) y se cubre solo por orden.

**Mod aparte:** RoN Black Recoil, en su propio repositorio (https://github.com/AXC000001/RoN-Black-Recoil). El retroceso para la IA se probó y se descartó.
