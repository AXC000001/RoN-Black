# Retroceso para la IA (sospechosos y SWAT): descartado

Fecha: 2026-12-10. Referencia: https://github.com/AXC000001/RoN-Black-Recoil.

El objetivo es que RoN Black replique en la IA la misma **sensación** con sus propios medios. No hay que copiar el código: el del jugador mueve la cámara, y la IA no apunta con una cámara.

## 1. La idea

Un operador entrenado no deja que el arma suba sin parar. Cada disparo la sacude al azar alrededor del punto de mira, y la sacudida crece con el fuego seguido. Controlando el gatillo nunca llega al tope.

Para la IA: **su error de puntería debe crecer con el fuego seguido y recuperarse al pausar.**

## 2. El algoritmo (lo que hace el mod del jugador)

Cada tirador tiene un `calor` de 0 a 1.

```
al disparar:
    radio  = minimo + (tope - minimo) * calor        -- grados
    angulo = una de 8 direcciones (cruz y diagonales) ± 0.15 rad
    fuerza = radio * azar(0.4 .. 1.0)
    golpe  = (sin(angulo), cos(angulo)) * fuerza

    calor += porDisparo * clamp(intervalo / 0.085, 0.60, 1.0)
    calor  = min(calor, 1)

cada tick:
    calor = max(0, calor - enfria * dt)
    el golpe vuelve a cero:   objetivo *= exp(-9 * dt)
    y se aplica suavizado:    actual += (objetivo - actual) * (1 - exp(-35 * dt))
```

- `tope` es `apuntar` o `cadera`; `porDisparo` es `calor` o `calorCad`.
- El factor de `intervalo` evita que las armas de mucha cadencia lleguen al tope al instante.

## 3. Valores aprobados (nivel 1)

| Categoría | minimo | apuntar | cadera | calor | calorCad | enfria | referencia | potencia (mín, máx) |
|---|---|---|---|---|---|---|---|---|
| pistola | 0.90 | 2.35 | 3.80 | 0.24 | 0.34 | 0.42 | 2.0 | 0.95, 1.22 |
| magnum (Python, LARGrizzly) | 1.40 | 2.60 | 4.00 | 0.30 | 0.40 | 0.30 | 6.0 | 0.90, 1.15 |
| subfusil | 0.65 | 2.05 | 4.10 | 0.12 | 0.24 | 0.37 | 1.1 | 0.98, 1.10 |
| fusil | 0.60 | 2.00 | 4.50 | 0.12 | 0.25 | 0.35 | 2.0 | 1.00, 1.40 |
| escopeta | 1.60 | 2.80 | 4.50 | 0.30 | 0.40 | 0.20 | 5.0 | 0.85, 1.20 |
| noLetal | 0.40 | 1.20 | 2.50 | 0.12 | 0.20 | 0.40 | 2.0 | 0.80, 1.20 |

- Categoría: `ABaseWeapon.WeaponType` (1 fusil, 2 subfusil, 3 escopeta, 4 pistola, 5 y 6 no letal; el resto, fusil).
- Potencia de cada arma: `clamp(sqrt(media(|RecoilPattern.Pitch|) / referencia), mín, máx)`. Multiplica `minimo`, `apuntar` y `cadera`.
- Niveles del jugador: x1.00, x1.35, x1.80.
- Los valores vivos están en `RoNBlackRecoil/Scripts/config.lua`; si cambian, manda ese archivo.

El desvío real queda por debajo del tope (suavizado y fuerza al azar): en simulación, apuntando, unos 1.1 a 1.5 grados; desde la cadera, 2 a 3.5.

## 4. Cómo llevarlo a la IA (propuesta, sin probar)

RoN Black ya trata la puntería de la IA como un cono en grados, donde **menor es mejor**: `SwatAccuracy` (INI), `SuspectAccuracy` (perfiles de IA) y `SuspectAccuracyLostPerMeterSecond`. Lo más natural es sumar el calor a ese cono:

```
cono = punteria_base + calor * extra
```

- `calor`, `enfria` y el factor de cadencia: los de la tabla, por categoría de arma.
- `extra` de partida para experimentar: **+1.5° en SWAT** (entrenados) y **+2.0° en sospechosos**. Son cifras a ojo.
- No hace falta imitar las 8 direcciones: el cono ya reparte las balas al azar.

**Límite del módulo pak:** los INI y las tablas solo permiten un valor fijo. El calor necesita código, así que va en **RoN Black Plus** (C++ sobre UE4SS), que ya tiene un callback de tick. Con solo paks, lo máximo es empeorar un poco la puntería de forma fija.

## 5. Lo que hay que averiguar antes de programar

1. **¿`/Script/ReadyOrNot.BaseMagazineWeapon:Server_OnFire` salta con los disparos de la IA?** Con el jugador funciona (probado en juego). Para la IA es de esperar, pero no se miró en el log. Primera prueba: registrar quién dispara.
2. **¿Dónde lee el juego la puntería de cada IA al disparar?** En el volcado, `UAIArchetypeData` tiene `bAccuracyOverride` y `Accuracy`, y `ACyberneticCharacter` apunta a su `Archetype`. Ojo: ese asset se comparte entre todas las IA del mismo arquetipo, así que cambiarlo en vivo afectaría a todas. Hace falta un valor por individuo, o desviar la bala.
3. **¿Cambiarlo en vivo tiene efecto**, o el juego lo copia al aparecer la IA?
4. Cooperativo: la IA corre en el anfitrión. Nada de esto se ha probado en multijugador.

### Resultado (2026-12-10): descartado

Se probó en partida con RoN Black Plus y **no funcionó por ningún camino**. La puntería de la IA ya queda como la dejan RoN Black y RoN Black Plus, y el código se retiró.

- `Server_OnFire` **sí salta** con los disparos de la IA (SWAT y sospechosos).
- **Desviar `Direction` en el hook previo no mueve las balas.** Con un desvío fijo de 8° por bala, la dirección real (la que lleva `Multicast_OnFire`) siguió más cerca de la original. En la IA, `Server_OnFire` solo recibe una copia de la dirección; la bala se decide antes.
- **Abrir `SpreadPattern` en el arma de la IA tampoco sirve.** Con 8° extra en los sospechosos, sus balas cayeron igual que las de los SWAT sin cambios. Valores base vistos: CAR de sospechosos 2°/2°, MCX de SWAT 0°/0°.
- Los eventos `OnFire`, `OnWeaponFired` y `OnFireAtBulletSpawn` no pasan por los hooks con la IA.
- Queda una vía sin probar: girar la velocidad de la bala (`BulletProjectile`) cuando aparece. Se dejó de lado.
- Curar a la IA a mitad de un tiroteo (`ResetHealth`) pareció provocar un crash del juego. No usarlo ni para pruebas.

## 6. Trampas ya pagadas

- `Server_OnFire` **también salta con el cargador vacío**. Hay que anotar las balas (`GetAmmo()`) en el tick anterior e ignorar el disparo si eran 0. Mirarlo dentro del aviso haría perder la última bala.
- El mismo disparo puede llegar dos veces: ignorar repeticiones a menos de 30 ms.
- Poner a cero solo `RecoilMultiplierPitch/Yaw` **no quita la subida**. Hizo falta además `RecoilPattern`, `FirstShotRecoil` y `PlayerCharacter.PendingRecoil`.
- El modelo del arma trepaba por `RecoilRotationBuildup.Roll` (en el espacio del modelo, Roll levanta el cañón). Es solo visual y solo importa en primera persona.
- Un error en un callback de cada tick no debe llenar el log: registrar cada mensaje una vez.

## 7. Compatibilidad entre los dos mods

- RoN Black Recoil solo actúa sobre el **arma en mano del jugador local** y descarta los disparos de la IA. Su retroceso se cambia en esa instancia del arma, no en la clase.
- La parte de la IA debe hacer lo contrario: **ignorar al jugador local**, y no tocar los datos de las armas (ni paks ni valores por defecto de clase), para no pisar el mod del jugador.
- RoN Black debe seguir funcionando sin RoN Black Recoil, y al revés.
