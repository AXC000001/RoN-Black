#pragma once
// Generado por tools/scripts/build-plus.ps1 desde design/modulos/ia.json ("maps"). No editar a mano.

#include <String/StringType.hpp>

namespace RoNBlack::Generado
{
    enum class Perfil
    {
        Criminales,
        Fanaticos,
        Improvisados,
        Profesionales,
    };

    struct MapaPerfil
    {
        const RC::CharType* mapa;
        Perfil perfil;
    };

    inline constexpr MapaPerfil kMapas[] = {
        {STR("Bank"), Perfil::Criminales},
        {STR("Club"), Perfil::Criminales},
        {STR("Dorms"), Perfil::Criminales},
        {STR("Hospital"), Perfil::Criminales},
        {STR("Hotel"), Perfil::Criminales},
        {STR("Lantern"), Perfil::Criminales},
        {STR("Meth"), Perfil::Criminales},
        {STR("Pier"), Perfil::Criminales},
        {STR("Throttle"), Perfil::Criminales},
        {STR("WetMarket"), Perfil::Criminales},
        {STR("Beachfront"), Perfil::Fanaticos},
        {STR("Campus"), Perfil::Fanaticos},
        {STR("Farm"), Perfil::Fanaticos},
        {STR("Ridgeline"), Perfil::Fanaticos},
        {STR("Sins"), Perfil::Fanaticos},
        {STR("Streamer"), Perfil::Fanaticos},
        {STR("Valley"), Perfil::Fanaticos},
        {STR("Coyote"), Perfil::Improvisados},
        {STR("Dealer"), Perfil::Improvisados},
        {STR("FastFood"), Perfil::Improvisados},
        {STR("Gas"), Perfil::Improvisados},
        {STR("Meth_Apartments"), Perfil::Improvisados},
        {STR("Agency"), Perfil::Profesionales},
        {STR("Boat"), Perfil::Profesionales},
        {STR("DataCenter"), Perfil::Profesionales},
        {STR("Island"), Perfil::Profesionales},
        {STR("Lawmaker"), Perfil::Profesionales},
        {STR("Narcos"), Perfil::Profesionales},
        {STR("Penthouse"), Perfil::Profesionales},
        {STR("Port"), Perfil::Profesionales},
        {STR("Rig"), Perfil::Profesionales},
        {STR("Tower"), Perfil::Profesionales},
    };
} // namespace RoNBlack::Generado
