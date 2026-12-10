// Arrestos y evidencia asistidos.
// No mueve a nadie por su cuenta: da la MISMA orden que el jugador ("esposar", "recoger evidencia", "reportar")
// por la función del juego RespondToSWATCommand. Así el SWAT usa sus animaciones y reglas vanilla.
//
// Solo actúa si:
//  - el equipo lleva unos segundos sin amenaza (nadie armado sin rendirse a la vista, sin balazos),
//  - no hay una orden del jugador en cola,
//  - los SWAT solo te están siguiendo (no los saca de un "mantener posición", apilarse, cubrir, etc.),
//  - la orden anterior ya terminó.

#include <array>
#include <limits>
#include <map>
#include <string>

#include "../Config.hpp"
#include "../Escuadra.hpp"
#include "../Funcion.hpp"
#include "../Juego.hpp"
#include "../Log.hpp"

using namespace RC;
using namespace RC::Unreal;

namespace RoNBlack
{
    namespace
    {
        enum class Tarea
        {
            Arrestar,
            Evidencia,
            Reportar,
        };

        constexpr float kIntervalo = 1.0f;        // segundos entre decisiones
        constexpr float kEquipoQuieto = 12.0f;    // si el equipo vuelve a solo seguirte este tiempo sin terminar, la orden se perdió
        constexpr float kTiempoMaximo = 90.0f;    // límite absoluto de una orden, por si el equipo se queda trabado
        constexpr float kOlvidoFallido = 60.0f;   // un objetivo cuya orden se perdió no se vuelve a pedir en este tiempo

        auto texto(Tarea t) -> const CharType*
        {
            switch (t)
            {
            case Tarea::Arrestar: return STR("esposar");
            case Tarea::Evidencia: return STR("recoger evidencia");
            default: return STR("reportar");
            }
        }

        // ¿El equipo está libre? (todos siguiendo al jugador o sin actividad)
        auto equipo_libre(bool avisar) -> bool
        {
            static StringType ultima; // solo se avisa cuando cambia, para no llenar el log
            for (auto& m : Escuadra::miembros())
            {
                if (Escuadra::siguiendo(m)) continue;
                if (avisar)
                {
                    auto act = Escuadra::actividad(m);
                    if (act != ultima) Log::detalle(STR("Arrestos: equipo ocupado ({})"), act);
                    ultima = std::move(act);
                }
                return false;
            }
            if (avisar) ultima.clear();
            return true;
        }

        // Distancia (m) del objetivo al SWAT más cercano.
        auto distancia_al_equipo(UObject* objetivo) -> double
        {
            auto po = Juego::posicion(objetivo);
            if (!po) return std::numeric_limits<double>::max();
            double mejor = std::numeric_limits<double>::max();
            for (auto& m : Escuadra::miembros())
                if (auto ps = Juego::posicion(m.personaje.Get())) mejor = std::min(mejor, Juego::distancia_m(*po, *ps));
            return mejor;
        }
    } // namespace

    class Arrestos final : public Funcion
    {
        std::array<std::uint8_t, 3> m_orden{};   // valores de ESwatCommand por tarea
        std::uint8_t m_equipo = 0;               // ETeamType del equipo completo
        float m_reloj = 0.0f;

        FWeakObjectPtr m_objetivo;
        Tarea m_tarea = Tarea::Arrestar;
        float m_desde = 0.0f;   // tiempo total desde la orden
        float m_quieto = 0.0f;  // tiempo con el equipo solo siguiéndote desde la orden

        float m_total = 0.0f;                  // reloj de la misión
        std::map<UObject*, float> m_fallidos;  // objetivo -> hasta cuándo ignorarlo

    public:
        auto nombre() const -> const CharType* override { return STR("Arrestos y evidencia"); }
        auto activa_en_config() const -> bool override { return config().arrestos != ModoArrestos::Vanilla; }

        auto preparar() -> bool override
        {
            const CharType* enum_orden = STR("/Script/ReadyOrNot.ESwatCommand");
            auto a = Juego::valor_enum(enum_orden, STR("SC_DoArrestTarget"));
            auto e = Juego::valor_enum(enum_orden, STR("SC_DoCollectEvidence"));
            auto r = Juego::valor_enum(enum_orden, STR("SC_DoReportTarget"));
            auto t = Juego::valor_enum(STR("/Script/ReadyOrNot.ETeamType"), STR("TT_SQUAD"));
            if (!a || !e || !r || !t) return false;
            m_orden = {static_cast<std::uint8_t>(*a), static_cast<std::uint8_t>(*e), static_cast<std::uint8_t>(*r)};
            m_equipo = static_cast<std::uint8_t>(*t);
            return UObjectGlobals::StaticFindObject<UFunction*>(nullptr, nullptr,
                                                                STR("/Script/ReadyOrNot.ReadyOrNotCommandFunctionLibrary:RespondToSWATCommand")) != nullptr;
        }

        auto tick(float dt) -> void override
        {
            m_reloj += dt;
            if (m_reloj < kIntervalo) return;
            const float paso = m_reloj;
            m_reloj = 0.0f;
            m_total += paso;

            if (Escuadra::miembros().empty()) return;
            if (Escuadra::calma_equipo() < config().arrestosSinAmenaza) return;

            if (orden_en_curso(paso)) return;

            UObject* biblioteca = biblioteca_ordenes();
            if (!biblioteca) return;
            if (Juego::llamar_bool(biblioteca, STR("HasQueuedCommandForActiveTeam")).value_or(true)) return;
            if (!equipo_libre(true)) return;

            Tarea tarea{};
            UObject* objetivo = elegir(tarea);
            if (!objetivo) return;

            if (ordenar(biblioteca, tarea, objetivo))
            {
                m_objetivo = FWeakObjectPtr(objetivo);
                m_tarea = tarea;
                m_desde = 0.0f;
                m_quieto = 0.0f;
                Log::detalle(STR("Arrestos: orden '{}' sobre {}"), texto(tarea), objetivo->GetName());
            }
        }

        auto reiniciar() -> void override
        {
            m_objetivo = FWeakObjectPtr();
            m_reloj = 0.0f;
            m_total = 0.0f;
            m_fallidos.clear();
        }

    private:
        // ¿Sigue pendiente la orden anterior?
        auto orden_en_curso(float paso) -> bool
        {
            UObject* o = m_objetivo.Get();
            if (!o) return false;
            m_desde += paso;

            bool hecho = false;
            switch (m_tarea)
            {
            case Tarea::Arrestar: hecho = Juego::llamar_bool(o, STR("IsArrested")).value_or(true); break;
            case Tarea::Evidencia:
                hecho = Juego::llamar_bool(Juego::propiedad_objeto(o, STR("EvidenceComponent")), STR("IsEvidenceCollected")).value_or(true);
                break;
            case Tarea::Reportar: hecho = Juego::llamar_bool(o, STR("HasBeenReported")).value_or(true); break;
            }
            if (hecho)
            {
                m_objetivo = FWeakObjectPtr();
                return false;
            }

            // Mientras el equipo trabaja (camina, esposa, recoge) la orden sigue viva; solo cuenta el tiempo parado.
            m_quieto = equipo_libre(false) ? m_quieto + paso : 0.0f;
            if (m_quieto > kEquipoQuieto || m_desde > kTiempoMaximo)
            {
                Log::detalle(STR("Arrestos: la orden '{}' sobre {} no se cumplio, se ignora {:.0f} s"), texto(m_tarea), o->GetName(), kOlvidoFallido);
                m_fallidos[o] = m_total + kOlvidoFallido;
                m_objetivo = FWeakObjectPtr();
                return false;
            }
            return true;
        }

        auto biblioteca_ordenes() -> UObject*
        {
            auto v = Juego::todos(STR("ReadyOrNotCommandFunctionLibrary"));
            return v.empty() ? nullptr : v.front();
        }

        // Elige el objetivo más cercano, por prioridad: esposar > evidencia > reportar (solo en modo Completo).
        auto elegir(Tarea& tarea) -> UObject*
        {
            const double radio = config().arrestosRadio;
            UObject* mejor = nullptr;
            double dmejor = radio;

            auto considerar = [&](UObject* o) {
                if (auto it = m_fallidos.find(o); it != m_fallidos.end() && m_total < it->second) return;
                double d = distancia_al_equipo(o);
                if (d <= dmejor)
                {
                    dmejor = d;
                    mejor = o;
                }
            };

            const auto& personajes = Escuadra::otros(); // sospechosos y civiles

            for (auto& w : personajes)
            {
                UObject* o = w.Get();
                if (!o) continue;
                if (!Juego::llamar_bool(o, STR("CanArrest")).value_or(false)) continue;
                if (Juego::llamar_bool(o, STR("IsArrested")).value_or(true)) continue;
                if (Juego::llamar_bool(o, STR("IsBeingArrested")).value_or(true)) continue;
                considerar(o);
            }
            if (mejor)
            {
                tarea = Tarea::Arrestar;
                return mejor;
            }

            for (UObject* o : Juego::todos(STR("EvidenceActor")))
            {
                UObject* comp = Juego::propiedad_objeto(o, STR("EvidenceComponent"));
                if (!Juego::llamar_bool(comp, STR("CanBeCollected")).value_or(false)) continue;
                if (Juego::llamar_bool(comp, STR("IsBeingCollected")).value_or(true)) continue;
                considerar(o);
            }
            if (mejor)
            {
                tarea = Tarea::Evidencia;
                return mejor;
            }

            if (config().arrestos != ModoArrestos::Completo) return nullptr;

            for (auto& w : personajes)
            {
                UObject* o = w.Get();
                if (!o) continue;
                if (Juego::llamar_bool(o, STR("HasBeenReported")).value_or(true)) continue;
                const bool arrestado = Juego::llamar_bool(o, STR("IsArrested")).value_or(false);
                const bool caido = Juego::llamar_bool(o, STR("IsDeadOrUnconscious")).value_or(false);
                if (!arrestado && !caido) continue;
                considerar(o);
            }
            if (mejor) tarea = Tarea::Reportar;
            return mejor;
        }

        auto ordenar(UObject* biblioteca, Tarea tarea, UObject* objetivo) -> bool
        {
            Juego::Llamada l(biblioteca, STR("RespondToSWATCommand"));
            if (!l) return false;

            l.poner(STR("Command.CommandType"), m_orden[static_cast<int>(tarea)]);
            l.poner(STR("Command.bEnabled"), true);
            l.poner(STR("Command.CommandTarget"), FWeakObjectPtr(objetivo));
            l.poner(STR("TeamType"), m_equipo);

            // El juego también recibe el "punto apuntado" de la orden.
            if (!l.poner(STR("CommandContextualData.HitObjectHandle.Actor"), FWeakObjectPtr(objetivo)))
                l.poner(STR("CommandContextualData.Actor"), FWeakObjectPtr(objetivo));

            return l.ejecutar(biblioteca);
        }
    };

    auto crear_arrestos() -> std::unique_ptr<Funcion> { return std::make_unique<Arrestos>(); }
} // namespace RoNBlack
