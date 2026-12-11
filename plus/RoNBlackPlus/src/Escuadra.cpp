#include "Escuadra.hpp"

#include <algorithm>
#include <limits>
#include <utility>

#include <Unreal/World.hpp>

#include "Juego.hpp"

using namespace RC;
using namespace RC::Unreal;

namespace RoNBlack::Escuadra
{
    namespace
    {
        std::vector<Miembro> g_miembros;
        std::vector<FWeakObjectPtr> g_otros;
        float g_refresco = 0.0f;
        FWeakObjectPtr g_mundo;      // mundo de los personajes en la última búsqueda
        bool g_mundo_nuevo = false;  // cambió desde la última consulta
        bool g_orden_en_curso = false; // algún agente cumple una orden (despejar, apilarse, moverse...)

        auto es_seguir(const StringType& clase) -> bool
        {
            return clase.find(STR("FallIn")) != StringType::npos || clase.find(STR("Fallin")) != StringType::npos;
        }

        constexpr float kRefrescoLista = 1.0f;   // segundos entre búsquedas de personajes (recorrer el juego es caro)
        constexpr float kBalazoReciente = 2.0f;  // un balazo recibido hace menos de esto rompe la calma

        // Una sola búsqueda de personajes para todo: SWAT de IA por un lado, el resto por otro.
        auto refrescar_listas() -> void
        {
            std::vector<Miembro> nuevos;
            g_otros.clear();
            for (UObject* pj : Juego::todos(STR("CyberneticCharacter")))
            {
                // El juego cambia de misión por "seamless travel" (sin LoadMap): el cambio se detecta aquí, por el mundo.
                if (UObject* mundo = pj->GetWorld(); mundo && mundo != g_mundo.Get())
                {
                    g_mundo = FWeakObjectPtr(mundo);
                    g_mundo_nuevo = true;
                }
                if (!Juego::es(pj, STR("SWATCharacter")))
                {
                    g_otros.emplace_back(pj);
                    continue;
                }
                UObject* ctrl = Juego::propiedad_objeto(pj, STR("Controller"));
                if (!Juego::es(ctrl, STR("SWATController"))) continue; // solo IA, no jugadores
                if (Juego::llamar_bool(pj, STR("IsDeadOrUnconscious")).value_or(true)) continue;

                // Conserva la calma acumulada de los que ya conocíamos.
                float calma = 0.0f;
                for (auto& m : g_miembros)
                    if (m.personaje.Get() == pj) calma = m.calma;
                nuevos.push_back({FWeakObjectPtr(pj), FWeakObjectPtr(ctrl), calma});
            }
            g_miembros = std::move(nuevos);
        }
    } // namespace

    auto es_amenaza(UObject* pj) -> bool
    {
        if (!pj) return false;
        if (Juego::llamar_bool(pj, STR("IsDeadOrUnconscious")).value_or(true)) return false;
        if (Juego::llamar_bool(pj, STR("IsArrestedOrSurrendered")).value_or(false)) return false;
        return true;
    }

    auto actividad(const Miembro& m) -> StringType
    {
        UObject* act = Juego::propiedad_objeto(m.controlador.Get(), STR("CurrentActivity"));
        return act ? act->GetClassPrivate()->GetName() : StringType{};
    }

    // Sin actividad propia solo cuenta como "siguiendo" si nadie del equipo cumple una orden: durante una orden de
    // equipo (p. ej. TeamBreachAndClear) los agentes que esperan su turno o cambian de paso salen sin actividad.
    auto siguiendo(const Miembro& m) -> bool
    {
        const auto clase = actividad(m);
        return clase.empty() ? !g_orden_en_curso : es_seguir(clase);
    }

    auto actualizar(float dt) -> void
    {
        g_refresco -= dt;
        if (g_refresco <= 0.0f)
        {
            refrescar_listas();
            g_refresco = kRefrescoLista;
        }

        g_orden_en_curso = false;
        for (auto& m : g_miembros)
        {
            UObject* pj = m.personaje.Get();
            UObject* ctrl = m.controlador.Get();
            if (!pj || !ctrl) continue;

            if (!g_orden_en_curso)
                if (const auto clase = actividad(m); !clase.empty() && !es_seguir(clase)) g_orden_en_curso = true;

            bool amenaza = es_amenaza(Juego::llamar_objeto(ctrl, STR("GetTrackedTarget")));
            if (!amenaza)
                amenaza = Juego::llamar_float(pj, STR("GetTimeSinceLastBulletDamage")).value_or(1e9f) < kBalazoReciente;

            m.calma = amenaza ? 0.0f : m.calma + dt;
        }
    }

    auto reiniciar() -> void
    {
        g_miembros.clear();
        g_otros.clear();
        g_refresco = 0.0f;
        g_orden_en_curso = false;
    }

    auto mundo_nuevo() -> bool { return std::exchange(g_mundo_nuevo, false); }

    auto miembros() -> std::vector<Miembro>& { return g_miembros; }
    auto otros() -> const std::vector<FWeakObjectPtr>& { return g_otros; }

    auto combate(const Miembro& m) -> UObject*
    {
        return Juego::llamar_objeto(m.controlador.Get(), STR("GetCombatActivity"));
    }

    auto calma_equipo() -> float
    {
        if (g_miembros.empty()) return 0.0f;
        float minimo = std::numeric_limits<float>::max();
        for (auto& m : g_miembros) minimo = std::min(minimo, m.calma);
        return minimo;
    }
} // namespace RoNBlack::Escuadra
