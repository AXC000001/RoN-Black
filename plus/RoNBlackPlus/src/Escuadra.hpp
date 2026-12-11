#pragma once
// Estado compartido de los SWAT controlados por la IA: quiénes son y cuánto tiempo llevan en calma.
// Solo existe en quien hospeda la partida (en un cliente no hay controladores de IA y la lista queda vacía).

#include <vector>

#include <Unreal/FWeakObjectPtr.hpp>
#include <Unreal/UObject.hpp>

namespace RoNBlack::Escuadra
{
    struct Miembro
    {
        RC::Unreal::FWeakObjectPtr personaje;
        RC::Unreal::FWeakObjectPtr controlador;
        float calma = 0.0f; // segundos sin amenaza propia (objetivo armado o balazo recibido)
    };

    auto actualizar(float dt) -> void;
    auto reiniciar() -> void;
    auto miembros() -> std::vector<Miembro>&;

    // ¿Los personajes están en un mundo distinto al de la consulta anterior? (misión nueva). Se consume al leerlo.
    auto mundo_nuevo() -> bool;

    // Personajes de IA que no son SWAT (sospechosos y civiles), refrescados una vez por segundo.
    // Son referencias débiles: usar .Get() y comprobar nulo.
    auto otros() -> const std::vector<RC::Unreal::FWeakObjectPtr>&;

    // Actividad de combate del SWAT (donde viven la recarga, las coberturas y la mirada).
    auto combate(const Miembro& m) -> RC::Unreal::UObject*;

    // Segundos desde que algún SWAT tuvo una amenaza (el mínimo de calma del equipo).
    auto calma_equipo() -> float;

    // Nombre de la clase de la actividad actual del SWAT ("" si no tiene ninguna).
    auto actividad(const Miembro& m) -> RC::StringType;

    // ¿El SWAT solo te está siguiendo (o sin actividad)? Fuera de eso no se le interrumpe.
    auto siguiendo(const Miembro& m) -> bool;

    // ¿Este personaje sigue siendo una amenaza? (vivo, sin rendirse ni estar arrestado)
    auto es_amenaza(RC::Unreal::UObject* personaje) -> bool;
} // namespace RoNBlack::Escuadra
