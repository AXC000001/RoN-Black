# RoN Recoil (mod aparte, futuro)

Estado: **hecho y funcionando, como proyecto aparte.** Este archivo queda como el plan original.

## Idea

El jugador es un operador SWAT entrenado: el arma no debe "subir y subir" como en otros juegos.

- **Culatazos pequeños en vez de subida:** cada disparo da un culatazo suave que mueve la cámara al azar, en diagonal y en cruz.
- **Dispersión natural:** las balas se abren un poco conforme se dispara. Esa dispersión sale sola de los culatazos suaves, porque cada bala sale hacia donde quedó la mira.
- **Automático útil:** el modo automático se vuelve más divertido y obliga a recentrar la mira desde distintas direcciones, no solo a bajarla desde arriba.
- **Desde la cadera:** funciona igual pero con mucha más dispersión, así que solo sirve en combate cercano (CQC).

## Parámetros del juego que lo permiten

Cada arma los tiene en sus datos:

| Qué | Parámetros |
|---|---|
| Patrón de culatazos disparo a disparo | `RecoilPattern` |
| Aleatoriedad de cada culatazo | `RecoilRandomness` |
| Retorno de la mira al centro | `RecoilReturnPercentage`, `RecoilReturnRate`, `RecoilReturnInterpSpeed` |
| Fuerza de cada culatazo | `RecoilFireStrength`, `RecoilFireStrengthFirst`, `RecoilAngleStrength`, `RecoilMultiplierPitch`, `RecoilMultiplierYaw` |
| Acumulación (lo que hace que "suba") | `RecoilHasBuildup`, `RecoilRotationBuildup`, `RecoilPositionBuildup`, `RecoilBuildupDampStrength` |
| Con mira frente a cadera | `ADSRecoilMultiplier`, `RecoilFireADSModifier`, `RecoilAngleADSModifier`, `RecoilBuildupADSModifier`, `ADSSpreadMultiplier` |
| Dispersión | `SpreadPattern`, `FirstShotSpread`, `SpreadReturnRate`, `VelocitySpreadMultiplier` |

Dirección general: retorno al centro alto, acumulación baja o nula, aleatoriedad alta en ambos ejes, culatazos de poca fuerza; dispersión desde la cadera bastante mayor que con mira.

## Por qué va aparte de RoN Black

- **Públicos distintos:** mucha gente querrá la IA sin cambiar el arma, o al revés.
- **Muchos archivos:** hay que tocar cada arma, decenas de assets. Si un parche rompe el recoil, no debe caerse también la IA.
- **Compatibilidad:** los mods de armas son muy populares y chocarían con el recoil. Separado, cada quien elige.
- Más adelante puede ofrecerse también como opción en el instalador de RoN Black, además de su descarga propia.
