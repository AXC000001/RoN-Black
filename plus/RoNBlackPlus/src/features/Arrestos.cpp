// Arrestos y evidencia asistidos.
// No mueve a nadie por su cuenta: da la MISMA orden que el jugador ("esposar", "recoger evidencia", "reportar")
// por la función del juego RespondToSWATCommand. Así el SWAT usa sus animaciones y reglas vanilla.
//
// Solo actúa si:
//  - el equipo lleva unos segundos sin amenaza (nadie armado sin rendirse a la vista, sin balazos),
//  - no hay sospechosos activos cerca del objetivo, aunque no se vean (habitación sin despejar),
//  - no hay una orden del jugador en cola,
//  - los SWAT solo te están siguiendo (no los saca de un "mantener posición", apilarse, cubrir, etc.),
//  - la orden anterior ya terminó.

#include <array>
#include <format>
#include <optional>
#include <set>
#include <limits>
#include <map>
#include <string>
#include <vector>

#include "../Config.hpp"
#include "../Escuadra.hpp"
#include "../Funcion.hpp"
#include "../Juego.hpp"
#include "../Log.hpp"
#include "../Medicion.hpp"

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
        constexpr float kOlvidoFallido = 20.0f;   // un objetivo cuya orden se perdió no se vuelve a pedir en este tiempo
        constexpr double kZonaPeligro = 12.0;     // m: sin sospechosos activos a menos de esto del objetivo
        constexpr float kRefrescoEvidencia = 4.0f; // segundos entre búsquedas de evidencia

        auto si_no(std::optional<bool> v) -> const CharType* { return !v ? STR("?") : *v ? STR("si") : STR("no"); }

        auto texto(Tarea t) -> const CharType*
        {
            switch (t)
            {
            case Tarea::Arrestar: return STR("esposar");
            case Tarea::Evidencia: return STR("recoger evidencia");
            default: return STR("reportar");
            }
        }

        // Actividades que puede causar nuestra orden (ir, esposar, recoger, reportar) o seguir al jugador.
        // Cualquier otra viene de una orden del jugador.
        auto orden_del_jugador(const StringType& act) -> bool
        {
            if (act.empty()) return false;
            for (const CharType* nuestra : {STR("ArrestTarget"), STR("CollectEvidence"), STR("Report"), STR("MoveTo"), STR("FallIn"), STR("Fallin"), STR("ReloadSafely")})
                if (act.find(nuestra) != StringType::npos) return false;
            return true;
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
        StringType m_resultado; // cómo fue la última llamada a RespondToSWATCommand
        FWeakObjectPtr m_biblioteca;            // biblioteca de órdenes del juego
        std::vector<FWeakObjectPtr> m_evidencias; // evidencia del mapa, refrescada cada pocos segundos
        float m_evidencia_hasta = 0.0f;

        float m_total = 0.0f;                  // reloj de la misión
        std::map<UObject*, float> m_fallidos;  // objetivo -> hasta cuándo ignorarlo

        // Diagnóstico de la orden en curso (para saber por qué falla): segundos de cada actividad del equipo
        // y distancia mínima del equipo al objetivo.
        std::map<StringType, int> m_actividades;
        double m_dist_min = 0.0;
        std::set<UObject*> m_aviso_peligro; // objetivos ya anotados en el log con peligro cerca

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

            // Tiempo de cada parte del paso: si uno tarda demasiado (un tirón en partida), el log dice dónde.
            Medida t_curso, t_buscar, t_elegir, t_ordenar;
            struct Aviso
            {
                Medida *a, *b, *c, *d;
                ~Aviso()
                {
                    const double total = a->total_us + b->total_us + c->total_us + d->total_us;
                    if (total > 50000.0)
                        Log::detalle(STR("Arrestos: paso lento {:.0f} ms (orden en curso {:.1f}, biblioteca y equipo {:.1f}, elegir {:.1f}, dar la orden {:.1f})"),
                                     total / 1000.0, a->total_us / 1000.0, b->total_us / 1000.0, c->total_us / 1000.0, d->total_us / 1000.0);
                }
            } aviso{&t_curso, &t_buscar, &t_elegir, &t_ordenar};

            {
                Cronometro c(t_curso);
                if (orden_en_curso(paso)) return;
            }

            UObject* biblioteca = nullptr;
            {
                Cronometro c(t_buscar);
                biblioteca = biblioteca_ordenes();
                if (!biblioteca) return;
                if (Juego::llamar_bool(biblioteca, STR("HasQueuedCommandForActiveTeam")).value_or(true)) return;
                if (!equipo_libre(true)) return;
            }

            Tarea tarea{};
            UObject* objetivo = nullptr;
            {
                Cronometro c(t_elegir);
                objetivo = elegir(tarea);
            }
            if (!objetivo) return;

            bool dada = false;
            {
                Cronometro c(t_ordenar);
                dada = ordenar(biblioteca, tarea, objetivo);
            }
            if (dada)
            {
                m_objetivo = FWeakObjectPtr(objetivo);
                m_tarea = tarea;
                m_desde = 0.0f;
                m_quieto = 0.0f;
                m_actividades.clear();
                m_dist_min = distancia_al_equipo(objetivo);
                Log::detalle(STR("Arrestos: orden '{}' sobre {} ({:.1f} m, CanArrest {}, {})"), texto(tarea), objetivo->GetName(), m_dist_min,
                             si_no(Juego::llamar_bool(objetivo, STR("CanArrest"))), m_resultado);
            }
            else
            {
                Log::detalle(STR("Arrestos: la orden '{}' sobre {} no se pudo dar ({})"), texto(tarea), objetivo->GetName(), m_resultado);
            }
        }

        auto reiniciar() -> void override
        {
            m_objetivo = FWeakObjectPtr();
            m_reloj = 0.0f;
            m_total = 0.0f;
            m_fallidos.clear();
            m_biblioteca = FWeakObjectPtr();
            m_evidencias.clear();
            m_evidencia_hasta = 0.0f;
            m_aviso_peligro.clear();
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

            // El objetivo ya no se puede esposar (se levantó, dejó de estar rendido): la orden ya no tiene sentido.
            // No es culpa del equipo, así que no se le castiga con la espera de los fallos.
            if (m_tarea == Tarea::Arrestar && !Juego::llamar_bool(o, STR("CanArrest")).value_or(false) &&
                !Juego::llamar_bool(o, STR("IsBeingArrested")).value_or(false))
            {
                Log::detalle(STR("Arrestos: {} ya no se puede esposar, se suelta la orden"), o->GetName());
                m_objetivo = FWeakObjectPtr();
                return false;
            }

            // El jugador le dio otra orden al equipo (despejar, apilarse...): la suya manda. Se suelta la nuestra
            // sin castigo; cuando el equipo vuelva a estar libre se pedirá de nuevo si sigue pendiente.
            for (auto& m : Escuadra::miembros())
                if (auto act = Escuadra::actividad(m); orden_del_jugador(act))
                {
                    Log::detalle(STR("Arrestos: el equipo recibio otra orden ({}), se suelta '{}' sobre {}"), act, texto(m_tarea), o->GetName());
                    m_objetivo = FWeakObjectPtr();
                    return false;
                }

            for (auto& m : Escuadra::miembros())
            {
                auto act = Escuadra::actividad(m);
                ++m_actividades[act.empty() ? StringType(STR("ninguna")) : act];
            }
            m_dist_min = std::min(m_dist_min, distancia_al_equipo(o));

            // Mientras el equipo trabaja (camina, esposa, recoge) la orden sigue viva; solo cuenta el tiempo parado.
            m_quieto = equipo_libre(false) ? m_quieto + paso : 0.0f;
            if (m_quieto > kEquipoQuieto || m_desde > kTiempoMaximo)
            {
                registrar_fallo(o);
                m_fallidos[o] = m_total + kOlvidoFallido;
                m_objetivo = FWeakObjectPtr();
                return false;
            }
            return true;
        }

        // Por qué no se cumplió la orden: límite o equipo quieto, qué hizo el equipo y en qué estado quedó el objetivo.
        auto registrar_fallo(UObject* o) -> void
        {
            if (!config().logDetallado) return;
            StringType ahora, historial;
            for (auto& m : Escuadra::miembros())
            {
                auto act = Escuadra::actividad(m);
                ahora += std::format(STR("{}{}"), ahora.empty() ? STR("") : STR(", "), act.empty() ? STR("ninguna") : act);
            }
            for (auto& [act, segundos] : m_actividades) historial += std::format(STR("{}{} {} s"), historial.empty() ? STR("") : STR(", "), act, segundos);
            const bool por_limite = m_desde > kTiempoMaximo;
            Log::detalle(STR("Arrestos: la orden '{}' sobre {} no se cumplio ({} a los {:.0f} s), se ignora {:.0f} s"), texto(m_tarea), o->GetName(),
                         por_limite ? STR("limite de tiempo") : STR("equipo quieto"), m_desde, kOlvidoFallido);
            Log::detalle(STR("Arrestos:   objetivo: a {:.1f} m (minimo {:.1f} m), CanArrest {}, IsArrested {}, IsBeingArrested {}, IsArrestedOrSurrendered {}"),
                         distancia_al_equipo(o), m_dist_min, si_no(Juego::llamar_bool(o, STR("CanArrest"))), si_no(Juego::llamar_bool(o, STR("IsArrested"))),
                         si_no(Juego::llamar_bool(o, STR("IsBeingArrested"))), si_no(Juego::llamar_bool(o, STR("IsArrestedOrSurrendered"))));
            Log::detalle(STR("Arrestos:   equipo ahora: {} | durante la orden: {}"), ahora, historial);
        }

        // Buscar objetos recorre todo el juego: la biblioteca se guarda y solo se busca otra vez si desaparece.
        auto biblioteca_ordenes() -> UObject*
        {
            if (UObject* b = m_biblioteca.Get()) return b;
            auto v = Juego::todos(STR("ReadyOrNotCommandFunctionLibrary"));
            m_biblioteca = FWeakObjectPtr(v.empty() ? nullptr : v.front());
            return m_biblioteca.Get();
        }

        // La evidencia aparece cuando cae un arma: basta con buscarla cada pocos segundos.
        auto evidencias() -> const std::vector<FWeakObjectPtr>&
        {
            if (m_total >= m_evidencia_hasta)
            {
                m_evidencias.clear();
                for (UObject* o : Juego::todos(STR("EvidenceActor"))) m_evidencias.emplace_back(o);
                m_evidencia_hasta = m_total + kRefrescoEvidencia;
            }
            return m_evidencias;
        }

        // Elige el objetivo más cercano, por prioridad: esposar > evidencia > reportar (solo en modo Completo).
        auto elegir(Tarea& tarea) -> UObject*
        {
            const double radio = config().arrestosRadio;
            UObject* mejor = nullptr;
            double dmejor = radio;

            // Sospechosos que aún pueden disparar (también captores): no se manda a nadie cerca de ellos, aunque el
            // equipo no los vea. Visto en partida: esposar junto a una habitación sin despejar acabó en un SWAT muerto.
            std::vector<Juego::Vec> peligros;
            for (auto& w : Escuadra::otros())
            {
                UObject* o = w.Get();
                if (!o || Juego::llamar_bool(o, STR("IsCivilian")).value_or(true) || !Escuadra::es_amenaza(o)) continue;
                if (Juego::llamar_bool(o, STR("CanArrest")).value_or(false)) continue; // rendido o herido: se puede esposar, no es peligro
                if (auto p = Juego::posicion(o)) peligros.push_back(*p);
            }

            auto considerar = [&](UObject* o) {
                if (auto it = m_fallidos.find(o); it != m_fallidos.end() && m_total < it->second) return;
                if (auto po = Juego::posicion(o))
                    for (const auto& p : peligros)
                        if (const double dp = Juego::distancia_m(*po, p); dp < kZonaPeligro)
                        {
                            if (m_aviso_peligro.insert(o).second)
                                Log::detalle(STR("Arrestos: {} tiene un sospechoso activo a {:.1f} m, se espera a que despejes"), o->GetName(), dp);
                            return;
                        }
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

            for (auto& w : evidencias())
            {
                UObject* o = w.Get();
                if (!o) continue;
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
            if (!l) {
                m_resultado = STR("RespondToSWATCommand no existe");
                return false;
            }

            const bool tipo = l.poner(STR("Command.CommandType"), m_orden[static_cast<int>(tarea)]);
            const bool activa = l.poner(STR("Command.bEnabled"), true);
            const bool blanco = l.poner(STR("Command.CommandTarget"), FWeakObjectPtr(objetivo));
            const bool equipo = l.poner(STR("TeamType"), m_equipo);

            // El juego también recibe el "punto apuntado" de la orden.
            const bool punto = l.poner(STR("CommandContextualData.HitObjectHandle.Actor"), FWeakObjectPtr(objetivo)) ||
                               l.poner(STR("CommandContextualData.Actor"), FWeakObjectPtr(objetivo));

            const bool hecho = l.ejecutar(biblioteca);
            m_resultado = std::format(STR("parametros tipo {} activa {} blanco {} equipo {} punto {}, llamada {}"), si_no(tipo), si_no(activa),
                                      si_no(blanco), si_no(equipo), si_no(punto), si_no(hecho));
            return hecho;
        }
    };

    auto crear_arrestos() -> std::unique_ptr<Funcion> { return std::make_unique<Arrestos>(); }
} // namespace RoNBlack
