#pragma once
// Mensajes de RoN Black Plus en el log de UE4SS (UE4SS.log y consola), con prefijo propio.

#include <DynamicOutput/DynamicOutput.hpp>

#include "Config.hpp"

namespace RoNBlack::Log
{
    template<typename... A>
    auto info(RC::StringViewType fmt, A&&... a) -> void
    {
        RC::Output::send<RC::LogLevel::Normal>(RC::StringType(STR("[RoNBlackPlus] ")) + RC::StringType(fmt) + STR("\n"), std::forward<A>(a)...);
    }

    template<typename... A>
    auto aviso(RC::StringViewType fmt, A&&... a) -> void
    {
        RC::Output::send<RC::LogLevel::Warning>(RC::StringType(STR("[RoNBlackPlus] ")) + RC::StringType(fmt) + STR("\n"), std::forward<A>(a)...);
    }

    template<typename... A>
    auto error(RC::StringViewType fmt, A&&... a) -> void
    {
        RC::Output::send<RC::LogLevel::Error>(RC::StringType(STR("[RoNBlackPlus] ")) + RC::StringType(fmt) + STR("\n"), std::forward<A>(a)...);
    }

    // Solo con LogDetallado = 1
    template<typename... A>
    auto detalle(RC::StringViewType fmt, A&&... a) -> void
    {
        if (config().logDetallado)
            RC::Output::send<RC::LogLevel::Verbose>(RC::StringType(STR("[RoNBlackPlus] ")) + RC::StringType(fmt) + STR("\n"), std::forward<A>(a)...);
    }
} // namespace RoNBlack::Log

namespace RoNBlack::Log
{
    // Traza de arranque en Mods\RoNBlackPlus\traza.txt, escrita y vaciada línea a línea
    // (sirve aunque el juego se cuelgue). Solo para diagnóstico.
    auto traza(const char* paso) -> void;
} // namespace RoNBlack::Log
