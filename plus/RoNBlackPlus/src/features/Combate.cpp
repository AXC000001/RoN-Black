// Reacción autónoma bajo fuego y cuidado con rehenes y civiles en la línea de tiro.
// Todo usa piezas de la propia IA del juego: los movimientos de combate (cobertura, reposicionarse),
// la mirada dirigida de la actividad de combate y el agacharse del personaje. No se inventan animaciones.

#include <algorithm>
#include <cstdint>
#include <format>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../Config.hpp"
#include "../Enfriamiento.hpp"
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
        // Piezas del juego que usan las dos funciones, buscadas una sola vez.
        struct Piezas
        {
            UFunction* iniciar_movimiento = nullptr; // BaseCombatActivity:StartRunningCombatMove
            UFunction* mirar_hacia = nullptr;        // BaseCombatActivity:ScriptedLookAtLocation
            UFunction* reiniciar_punteria = nullptr; // BaseCombatActivity:ResetTimeSpentEngagingOnTarget
            UFunction* agacharse = nullptr;          // Character:Crouch
            UFunction* levantarse = nullptr;         // Character:UnCrouch

            auto buscar() -> bool
            {
                iniciar_movimiento = Juego::funcion(STR("/Script/ReadyOrNot.BaseCombatActivity:StartRunningCombatMove"));
                mirar_hacia = Juego::funcion(STR("/Script/ReadyOrNot.BaseCombatActivity:ScriptedLookAtLocation"));
                reiniciar_punteria = Juego::funcion(STR("/Script/ReadyOrNot.BaseCombatActivity:ResetTimeSpentEngagingOnTarget"));
                agacharse = Juego::funcion(STR("/Script/Engine.Character:Crouch"));
                levantarse = Juego::funcion(STR("/Script/Engine.Character:UnCrouch"));
                return iniciar_movimiento && mirar_hacia && reiniciar_punteria && agacharse && levantarse;
            }
        };

        Piezas g_piezas;

        // Empieza uno de los movimientos de combate del SWAT ("HardCoverCombatMove", "RepositionCombatMove").
        // Devuelve true si el juego lo aceptó como movimiento actual.
        auto movimiento(UObject* combate, const CharType* nombre) -> bool
        {
            UObject* mov = Juego::propiedad_objeto(combate, nombre);
            if (!mov) return false;
            if (Juego::llamar_objeto(combate, STR("GetCombatMoveActivity")) == mov) return true; // ya lo está haciendo
            Juego::Llamada l(g_piezas.iniciar_movimiento);
            if (!l || !l.poner(STR("CombatMove"), mov) || !l.ejecutar(combate)) return false;
            return Juego::llamar_objeto(combate, STR("GetCombatMoveActivity")) == mov;
        }

        auto mirar(UObject* combate, const Juego::Vec& punto, float segundos) -> bool
        {
            Juego::Llamada l(g_piezas.mirar_hacia);
            return l && l.poner_vector(STR("InLocation"), punto) && l.poner(STR("InTime"), segundos) && l.ejecutar(combate);
        }

        // Agacha o levanta. Al agachar devuelve true solo si estaba de pie: así nunca levantamos después
        // a alguien que ya estaba agachado por decisión del juego o del jugador.
        auto agachar(UObject* pj, bool abajo) -> bool
        {
            if (abajo)
            {
                UObject* movimiento_pj = Juego::propiedad_objeto(pj, STR("CharacterMovement"));
                if (Juego::llamar_bool(movimiento_pj, STR("IsCrouching")).value_or(true)) return false;
            }
            Juego::Llamada l(abajo ? g_piezas.agacharse : g_piezas.levantarse);
            return l && l.poner(STR("bClientSimulation"), false) && l.ejecutar(pj);
        }

        // Quién disparó el último balazo que recibió el personaje (su peón), o nulo.
        auto atacante(UObject* pj) -> UObject*
        {
            auto* ctrl = static_cast<UObject**>(Juego::campo(pj, STR("LastDamageEvent.Instigator")));
            UObject* otro = ctrl && *ctrl ? Juego::propiedad_objeto(*ctrl, STR("Pawn")) : nullptr;
            return otro != pj ? otro : nullptr;
        }

        auto fraccion_vida(UObject* pj) -> float
        {
            const float max = Juego::llamar_float(pj, STR("GetMaxHealth")).value_or(0.0f);
            return max > 0.0f ? Juego::llamar_float(pj, STR("GetCurrentHealth")).value_or(max) / max : 1.0f;
        }

        // Comprueba si una reacción nuestra (cubrirse, reposicionarse) borra la orden que el jugador le dio al SWAT
        // (mantener posición, apilarse, despejar...): anota su actividad antes y la vuelve a mirar unos segundos después.
        class Vigilancia
        {
            struct Pendiente
            {
                FWeakObjectPtr ctrl;
                FWeakObjectPtr pj;
                StringType antes;
                const CharType* que;
                float quedan;
            };
            std::vector<Pendiente> m_pendientes;
            static constexpr float kRevisar = 8.0f;

            static auto cola(UObject* ctrl) -> StringType
            {
                Juego::Llamada l(ctrl, STR("GetActivityQueueAsString"));
                if (!l || !l.ejecutar(ctrl)) return STR("?");
                auto* s = static_cast<FString*>(l.valor_retorno());
                return s && s->Len() > 0 ? StringType(**s) : StringType{};
            }

        public:
            // Llamar ANTES de la reacción; devuelve la actividad que tenía.
            auto antes(const Escuadra::Miembro& m) -> StringType { return config().logDetallado ? Escuadra::actividad(m) : StringType{}; }

            // Llamar DESPUÉS de una reacción aceptada por el juego.
            auto anotar(const Escuadra::Miembro& m, StringType antes, const CharType* que) -> void
            {
                if (!config().logDetallado) return;
                UObject* ctrl = m.controlador.Get();
                UObject* pj = m.personaje.Get();
                if (!ctrl || !pj || antes.empty() || antes.find(STR("FallIn")) != StringType::npos || antes.find(STR("Fallin")) != StringType::npos ||
                    antes.find(STR("CombatMove")) != StringType::npos || antes.find(STR("TakeCover")) != StringType::npos)
                    return; // sin orden del jugador que proteger
                Log::detalle(STR("Orden del jugador: {} tenia {} antes de '{}'; ahora {} (cola: {})"), pj->GetName(), antes, que, Escuadra::actividad(m),
                             cola(ctrl));
                m_pendientes.push_back({FWeakObjectPtr(ctrl), FWeakObjectPtr(pj), std::move(antes), que, kRevisar});
            }

            auto avanzar(float dt) -> void
            {
                std::erase_if(m_pendientes, [dt](Pendiente& p) {
                    p.quedan -= dt;
                    if (p.quedan > 0.0f) return false;
                    UObject* ctrl = p.ctrl.Get();
                    UObject* pj = p.pj.Get();
                    if (!ctrl || !pj) return true;
                    UObject* act = Juego::propiedad_objeto(ctrl, STR("CurrentActivity"));
                    const StringType ahora = act ? act->GetClassPrivate()->GetName() : StringType{};
                    const StringType en_cola = cola(ctrl);
                    const bool conservada = ahora == p.antes || en_cola.find(p.antes) != StringType::npos;
                    Log::detalle(STR("Orden del jugador: {} tras '{}' ({:.0f} s): {} {} (ahora {}, cola: {})"), pj->GetName(), p.que, kRevisar, p.antes,
                                 conservada ? STR("CONSERVADA") : STR("PERDIDA"), ahora.empty() ? STR("ninguna") : ahora, en_cola);
                    return true;
                });
            }

            auto limpiar() -> void { m_pendientes.clear(); }
        };
    } // namespace

    // ---------------------------------------------------------------------------------------------------------
    // Reacción bajo fuego: los SWAT no esperan la orden de cubrirse.
    //   herido (vida < umbral)            -> retroceder a cobertura (el resto sigue respondiendo)
    //   le disparan por la espalda        -> agacharse y girar hacia el tirador
    //   le disparan y no ve al tirador    -> salir de la línea de fuego (reposicionarse) mirando al origen
    //   ve al tirador                     -> agacharse para ofrecer menos blanco mientras responde
    // ---------------------------------------------------------------------------------------------------------
    class ReaccionBajoFuego final : public Funcion
    {
        struct Estado
        {
            float ultimo_balazo = -1.0f; // valor anterior de GetTimeSinceLastBulletDamage (-1 = sin leer aún)
            float vida_anterior = -1.0f; // vida en el paso anterior (-1 = sin leer aún)
            bool agachado_por_nosotros = false;
            bool retirado = false;       // ya se le mandó a cubrirse herido en este combate
        };

        static constexpr float kEsperaReaccion = 1.5f;  // entre dos reacciones del mismo SWAT
        static constexpr float kEsperaRetirada = 8.0f;  // tras mandarlo a cubrirse herido
        static constexpr float kCalmaLevantarse = 6.0f; // se levanta si nos agachamos nosotros y ya pasó el peligro
        static constexpr float kMirarSegundos = 1.5f;
        static constexpr double kEspalda = -0.25;       // coseno: el tirador está detrás

        Enfriamiento m_espera;
        Vigilancia m_vigilancia;
        std::unordered_map<UObject*, Estado> m_estado;

        // Diagnóstico: ¿el SWAT que ve a su tirador le dispara? Se compara su cargador al ser herido y poco después.
        struct Respuesta
        {
            FWeakObjectPtr pj, arma;
            float municion = 0.0f;
            float queda = 0.0f;
        };
        std::vector<Respuesta> m_respuestas;
        static constexpr float kRevisarRespuesta = 2.0f;
        static auto porcentaje(float v) -> float { return v >= 0.0f && v <= 1.0f ? v * 100.0f : v; } // el juego lo da en 0-1

        auto anotar_respuesta(UObject* pj) -> void
        {
            for (auto& r : m_respuestas)
                if (r.pj.Get() == pj) return; // ya se está midiendo
            UObject* arma = Juego::llamar_objeto(pj, STR("GetEquippedWeapon"));
            if (auto v = Juego::llamar_float(arma, STR("GetCurrentAmmoPercentage")))
                m_respuestas.push_back({FWeakObjectPtr(pj), FWeakObjectPtr(arma), *v, kRevisarRespuesta});
        }

        auto revisar_respuestas(float dt) -> void
        {
            std::erase_if(m_respuestas, [dt](Respuesta& r) {
                UObject* pj = r.pj.Get();
                const bool muerto = !pj || Juego::llamar_bool(pj, STR("IsDeadOrUnconscious")).value_or(true);
                r.queda -= dt;
                if (r.queda > 0.0f && !muerto) return false;
                const auto ahora = Juego::llamar_float(r.arma.Get(), STR("GetCurrentAmmoPercentage"));
                const CharType* que = !ahora ? STR("no se pudo leer su cargador")
                                    : *ahora < r.municion - 0.01f ? STR("SI disparo")
                                    : *ahora > r.municion + 0.01f ? STR("recargo, no disparo")
                                                                   : STR("NO disparo");
                Log::detalle(STR("Bajo fuego: {} a los {:.1f} s de ver a su tirador{}: {} (cargador {:.0f}% -> {:.0f}%)"),
                             pj ? pj->GetName() : StringType(STR("(SWAT)")), kRevisarRespuesta - std::max(r.queda, 0.0f),
                             muerto ? STR(", ya caido") : STR(""), que, porcentaje(r.municion), porcentaje(ahora.value_or(-1.0f)));
                return true;
            });
        }

    public:
        auto nombre() const -> const CharType* override { return STR("Reaccion bajo fuego"); }
        auto activa_en_config() const -> bool override { return config().reaccionActiva; }

        auto preparar() -> bool override
        {
            return g_piezas.buscar() && Juego::funcion(STR("/Script/ReadyOrNot.ReadyOrNotCharacter:GetTimeSinceLastBulletDamage"));
        }

        auto tick(float dt) -> void override
        {
            m_espera.avanzar(dt);
            m_vigilancia.avanzar(dt);
            revisar_respuestas(dt);
            for (auto& m : Escuadra::miembros())
            {
                UObject* pj = m.personaje.Get();
                if (!pj) continue;
                auto& e = m_estado[pj];

                // Levantarse cuando ya no hay peligro, solo si fuimos nosotros quienes lo agachamos.
                if (m.calma >= kCalmaLevantarse)
                {
                    if (e.agachado_por_nosotros) agachar(pj, false);
                    e.agachado_por_nosotros = false;
                    e.retirado = false; // pasado el combate, otro balazo vuelve a contar como nuevo peligro
                }

                // ¿Impacto nuevo? Dos señales independientes, por si una falla:
                //  - el contador "tiempo desde el último balazo" vuelve a empezar;
                //  - la vida baja.
                const float t = Juego::llamar_float(pj, STR("GetTimeSinceLastBulletDamage")).value_or(1e9f);
                const float vida = Juego::llamar_float(pj, STR("GetCurrentHealth")).value_or(-1.0f);
                const bool por_balazo = e.ultimo_balazo >= 0.0f && t < e.ultimo_balazo;
                const bool por_vida = e.vida_anterior >= 0.0f && vida >= 0.0f && vida < e.vida_anterior - 0.5f;
                e.ultimo_balazo = t;
                e.vida_anterior = vida;
                if (!por_balazo && !por_vida) continue;

                // Quedar herido es urgente: no espera a que termine la reacción al impacto anterior.
                const float fraccion = fraccion_vida(pj);
                const bool urgente = !e.retirado && fraccion < config().reaccionVidaRetirada;
                const bool libre = m_espera.listo(pj) || urgente;
                Log::detalle(STR("Bajo fuego: {} recibio un impacto (vida {:.0f}%, senal: {}){}"), pj->GetName(), fraccion * 100.0f,
                             por_balazo && por_vida ? STR("balazo y vida") : por_balazo ? STR("balazo") : STR("vida"),
                             libre ? STR("") : STR(", aun reaccionando al anterior"));
                if (libre) reaccionar(m, pj, e);
            }
        }

        auto reiniciar() -> void override
        {
            m_espera.limpiar();
            m_vigilancia.limpiar();
            m_estado.clear();
            m_respuestas.clear();
        }

    private:
        // Herido: salir del fuego. Se prueban, en orden, las salidas que ofrece la IA del juego:
        //  1. su movimiento de "cobertura dura" (busca una cobertura y se queda ahí);
        //  2. la actividad de cubrirse directamente, por encima de lo que esté haciendo;
        //  3. si no hay cobertura cerca, reposicionarse fuera de la línea de fuego y agacharse.
        auto retirarse(const Escuadra::Miembro& m, UObject* pj, UObject* combate, Estado& e, float vida) -> void
        {
            const CharType* como = nullptr;
            auto antes = m_vigilancia.antes(m);
            if (movimiento(combate, STR("HardCoverCombatMove")))
                como = STR("se retira a cobertura");
            else if (cubrirse(m.controlador.Get(), combate))
                como = STR("se cubre donde esta");
            else if (movimiento(combate, STR("RepositionCombatMove")))
                como = STR("sin cobertura cerca: sale de la linea de fuego");

            if (como) m_vigilancia.anotar(m, std::move(antes), como);

            const bool agacho = !e.agachado_por_nosotros && agachar(pj, true);
            if (agacho) e.agachado_por_nosotros = true;

            if (!como && !agacho)
            {
                Log::detalle(STR("Bajo fuego: {} herido ({:.0f}% de vida), el juego no acepto ninguna salida"), pj->GetName(), vida * 100.0f);
                return;
            }
            e.retirado = true;
            m_espera.esperar(pj, kEsperaRetirada);
            Log::detalle(STR("Bajo fuego: {} herido ({:.0f}% de vida), {}{}"), pj->GetName(), vida * 100.0f, como ? como : STR("se agacha"),
                         como && agacho ? STR(" y se agacha") : STR(""));
        }

        // Actividad de cubrirse que lleva dentro el movimiento de cobertura, puesta por encima de la actual.
        static auto cubrirse(UObject* ctrl, UObject* combate) -> bool
        {
            UObject* cobertura = Juego::propiedad_objeto(Juego::propiedad_objeto(combate, STR("HardCoverCombatMove")), STR("TakeCoverActivity"));
            if (!ctrl || !cobertura) return false;
            Juego::Llamada l(ctrl, STR("AddActivity"));
            if (!l || !l.poner(STR("Activity"), cobertura) || !l.poner(STR("bOverrideCurrentActivity"), true) || !l.ejecutar(ctrl)) return false;
            return l.retorno<bool>().value_or(false);
        }

        auto reaccionar(const Escuadra::Miembro& m, UObject* pj, Estado& e) -> void
        {
            UObject* combate = Escuadra::combate(m);
            if (!combate)
            {
                Log::detalle(STR("Bajo fuego: {} sin actividad de combate, no se puede reaccionar"), pj->GetName());
                return;
            }
            m_espera.esperar(pj, kEsperaReaccion);

            const float vida = fraccion_vida(pj);
            if (vida < config().reaccionVidaRetirada)
            {
                retirarse(m, pj, combate, e, vida);
                return;
            }

            UObject* tirador = atacante(pj);
            auto pos = Juego::posicion(pj);
            auto pos_tirador = Juego::posicion(tirador);
            if (!tirador || !pos || !pos_tirador)
            {
                Log::detalle(STR("Bajo fuego: {} no se sabe quien disparo (sin reaccion)"), pj->GetName());
                return;
            }

            UObject* ctrl = m.controlador.Get();
            if (Juego::llamar_objeto(ctrl, STR("GetTrackedTarget")) == tirador)
            {
                // Lo ve y le responde: agacharse para ofrecer menos blanco.
                const bool agacho = !e.agachado_por_nosotros && agachar(pj, true);
                if (agacho) e.agachado_por_nosotros = true;
                anotar_respuesta(pj);
                Log::detalle(STR("Bajo fuego: {} ve a {} y responde{}"), pj->GetName(), tirador->GetName(), agacho ? STR(", se agacha") : STR(""));
                return;
            }

            mirar(combate, *pos_tirador, kMirarSegundos);
            auto frente = Juego::llamar_vector(pj, STR("GetActorForwardVector"));
            const auto hacia = (*pos_tirador - *pos).plano().unitario();
            if (frente && frente->plano().unitario().punto(hacia) < kEspalda)
            {
                if (!e.agachado_por_nosotros && agachar(pj, true)) e.agachado_por_nosotros = true;
                Log::detalle(STR("Bajo fuego: a {} le disparan por la espalda, se agacha y gira"), pj->GetName());
                return;
            }

            auto antes = m_vigilancia.antes(m);
            const bool sale = movimiento(combate, STR("RepositionCombatMove"));
            if (sale) m_vigilancia.anotar(m, std::move(antes), STR("sale de la linea de fuego"));
            Log::detalle(STR("Bajo fuego: {} no ve al tirador, mira al origen{}"), pj->GetName(), sale ? STR(" y sale de la linea de fuego") : STR(""));
        }
    };

    // ---------------------------------------------------------------------------------------------------------
    // Rehenes y civiles en la línea de tiro:
    //   - si un inocente (rehén, civil, rendido o arrestado) está entre el SWAT y su blanco, el SWAT no dispara;
    //   - quien está solo frente a un captor con rehén no avanza: se cubre y espera apoyo.
    // La decisión se toma cada 0.25 s; el "no disparar" se aplica en cada frame reiniciando el tiempo de
    // puntería del SWAT, el mismo contador que el juego exige antes de abrir fuego.
    // ---------------------------------------------------------------------------------------------------------
    class Rehenes final : public Funcion
    {
        static constexpr double kRadioLinea = 40.0;    // cm alrededor de la línea de tiro
        static constexpr double kAlturaMaxima = 120.0; // cm de diferencia de altura (otro piso no cuenta)
        static constexpr float kEsperaCaptor = 6.0f;

        struct Inocente
        {
            UObject* pj;
            Juego::Vec pos;
        };

        Enfriamiento m_espera;
        Vigilancia m_vigilancia;
        std::vector<FWeakObjectPtr> m_sin_fuego;     // actividades de combate con el disparo retenido
        std::unordered_map<UObject*, bool> m_avisado; // SWAT -> ya se avisó en el log de que retiene el fuego
        std::unordered_set<UObject*> m_captores_vistos;  // diagnóstico: captores ya anotados en el log
        std::unordered_map<UObject*, int> m_casi;         // diagnóstico: SWAT -> último tramo de "casi en la línea" anotado

        // Comprobación del bloqueo: si el cargador de un SWAT con el fuego retenido baja, disparó igualmente.
        // Se anota también el frame más largo, porque el bloqueo se reinicia una vez por frame.
        struct Cargador
        {
            FWeakObjectPtr arma;
            float fraccion;
        };
        std::unordered_map<UObject*, Cargador> m_cargador; // SWAT retenido en el paso anterior -> su cargador entonces
        double m_frame_max_ms = 0.0;
        LARGE_INTEGER m_ultimo_frame{};
        int m_disparos_retenidos = 0, m_pasos_retenidos = 0;

    public:
        auto nombre() const -> const CharType* override { return STR("Rehenes y civiles en la linea de tiro"); }
        auto activa_en_config() const -> bool override { return config().rehenesActivo; }

        auto preparar() -> bool override
        {
            return g_piezas.buscar() && Juego::funcion(STR("/Script/ReadyOrNot.CyberneticCharacter:IsTakingHostage")) &&
                   Juego::funcion(STR("/Script/ReadyOrNot.CyberneticCharacter:IsBeingTakenHostage"));
        }

        auto tick(float dt) -> void override
        {
            m_espera.avanzar(dt);
            m_vigilancia.avanzar(dt);
            comprobar_bloqueo();
            m_sin_fuego.clear();

            // SWAT con un blanco vivo y amenazante.
            struct Tirador
            {
                const Escuadra::Miembro* m;
                UObject* pj;
                UObject* blanco;
            };
            std::vector<Tirador> tiradores;
            for (auto& m : Escuadra::miembros())
            {
                UObject* pj = m.personaje.Get();
                UObject* blanco = Juego::llamar_objeto(m.controlador.Get(), STR("GetTrackedTarget"));
                if (pj && Escuadra::es_amenaza(blanco)) tiradores.push_back({&m, pj, blanco});
                else m_avisado.erase(pj);
            }
            if (tiradores.empty()) return; // sin combate no hace falta mirar a nadie más

            const auto inocentes = buscar_inocentes();
            for (auto& t : tiradores)
            {
                UObject* combate = Escuadra::combate(*t.m);
                if (!combate) continue;

                if (UObject* inocente = en_la_linea(t.pj, t.blanco, inocentes))
                {
                    m_sin_fuego.emplace_back(combate);
                    if (config().logDetallado) m_cargador[t.pj] = cargador(t.pj);
                    if (!m_avisado[t.pj]) Log::detalle(STR("Linea de tiro: {} no dispara, {} esta en medio"), t.pj->GetName(), inocente->GetName());
                    m_avisado[t.pj] = true;
                }
                else
                {
                    m_avisado[t.pj] = false;
                    casi_en_la_linea(t.pj, t.blanco, inocentes);
                }

                // Captor con rehén: nadie lo enfrenta solo.
                if (!Juego::llamar_bool(t.blanco, STR("IsTakingHostage")).value_or(false)) continue;
                const auto frente_al_captor = std::count_if(tiradores.begin(), tiradores.end(), [&](const Tirador& o) { return o.blanco == t.blanco; });
                if (m_captores_vistos.insert(t.blanco).second)
                    Log::detalle(STR("Rehenes: {} ve al captor {} ({} SWAT frente a el)"), t.pj->GetName(), t.blanco->GetName(), frente_al_captor);
                if (!m_espera.listo(t.pj)) continue;
                if (frente_al_captor > 1) continue;
                m_espera.esperar(t.pj, kEsperaCaptor);
                auto antes = m_vigilancia.antes(*t.m);
                if (movimiento(combate, STR("HardCoverCombatMove")))
                {
                    Log::detalle(STR("Rehenes: {} esta solo frente al captor {}, se cubre y espera apoyo"), t.pj->GetName(), t.blanco->GetName());
                    m_vigilancia.anotar(*t.m, std::move(antes), STR("cubrirse frente al captor"));
                }
            }
        }

        auto cada_frame() -> void override
        {
            if (!m_sin_fuego.empty() && config().logDetallado)
            {
                LARGE_INTEGER ahora{}, f{};
                QueryPerformanceCounter(&ahora);
                QueryPerformanceFrequency(&f);
                if (m_ultimo_frame.QuadPart)
                    m_frame_max_ms = std::max(m_frame_max_ms, static_cast<double>(ahora.QuadPart - m_ultimo_frame.QuadPart) * 1000.0 / f.QuadPart);
                m_ultimo_frame = ahora;
            }
            else
                m_ultimo_frame.QuadPart = 0;
            alignas(16) std::uint8_t sin_parametros[16]{};
            for (auto& w : m_sin_fuego)
                if (UObject* combate = w.Get()) combate->ProcessEvent(g_piezas.reiniciar_punteria, sin_parametros);
        }

        auto reiniciar() -> void override
        {
            m_espera.limpiar();
            m_vigilancia.limpiar();
            m_sin_fuego.clear();
            m_avisado.clear();
            m_captores_vistos.clear();
            m_casi.clear();
            m_cargador.clear();
            m_frame_max_ms = 0.0;
            m_ultimo_frame.QuadPart = 0;
        }

    private:
        static auto cargador(UObject* pj) -> Cargador
        {
            UObject* arma = Juego::llamar_objeto(pj, STR("GetEquippedWeapon"));
            return {FWeakObjectPtr(arma), Juego::llamar_float(arma, STR("GetCurrentAmmoPercentage")).value_or(-1.0f)};
        }

        // Los SWAT anotados tuvieron el fuego retenido en cada frame desde el paso anterior: si su cargador bajó
        // (con la misma arma), dispararon igualmente.
        auto comprobar_bloqueo() -> void
        {
            if (m_cargador.empty()) return;
            m_pasos_retenidos += static_cast<int>(m_cargador.size());
            for (auto& [pj, antes] : m_cargador)
            {
                // Solo SWAT que siguen vivos: la clave es un puntero crudo y el personaje pudo desaparecer.
                const bool vivo = std::any_of(Escuadra::miembros().begin(), Escuadra::miembros().end(), [pj](auto& m) { return m.personaje.Get() == pj; });
                if (!vivo) continue;
                const auto ahora = cargador(pj);
                if (!ahora.arma.Get() || ahora.arma.Get() != antes.arma.Get() || antes.fraccion < 0.0f || ahora.fraccion >= antes.fraccion - 0.001f) continue;
                ++m_disparos_retenidos;
                Log::detalle(STR("Linea de tiro: {} DISPARO con el fuego retenido ({:.0f}% -> {:.0f}% del cargador; frame mas largo {:.1f} ms = {:.0f} FPS; "
                                 "{} de {} pasos retenidos con disparo)"),
                             pj->GetName(), antes.fraccion * 100.0f, ahora.fraccion * 100.0f, m_frame_max_ms,
                             m_frame_max_ms > 0.0 ? 1000.0 / m_frame_max_ms : 0.0, m_disparos_retenidos, m_pasos_retenidos);
            }
            m_cargador.clear();
            m_frame_max_ms = 0.0;
        }

    private:
        static auto buscar_inocentes() -> std::vector<Inocente>
        {
            std::vector<Inocente> v;
            for (auto& w : Escuadra::otros())
            {
                UObject* o = w.Get();
                if (!o || Juego::llamar_bool(o, STR("IsDeadOrUnconscious")).value_or(true)) continue;
                const bool inocente = Juego::llamar_bool(o, STR("IsBeingTakenHostage")).value_or(false) ||
                                      Juego::llamar_bool(o, STR("IsCivilian")).value_or(false) ||
                                      Juego::llamar_bool(o, STR("IsArrestedOrSurrendered")).value_or(false);
                if (!inocente) continue;
                if (auto p = Juego::posicion(o)) v.push_back({o, *p});
            }
            return v;
        }

        // Diagnóstico: un inocente cerca de la línea pero fuera del radio (para ver en partida por qué no se activó).
        // Se anota por tramos de medio metro, solo cuando cambia el tramo.
        auto casi_en_la_linea(UObject* pj, UObject* blanco, const std::vector<Inocente>& inocentes) -> void
        {
            if (!config().logDetallado || inocentes.empty()) return;
            auto a = Juego::posicion(pj);
            auto b = Juego::posicion(blanco);
            if (!a || !b) return;
            const auto linea = *b - *a;
            const double largo2 = linea.punto(linea);
            if (largo2 < 1.0) return;
            UObject* cerca = nullptr;
            double mejor = 250.0; // cm
            for (auto& i : inocentes)
            {
                if (i.pj == blanco) continue;
                const double t = (i.pos - *a).punto(linea) / largo2;
                if (t <= 0.0 || t >= 1.0) continue;
                const auto d = i.pos - (*a + linea * t);
                if (std::abs(d.z) >= kAlturaMaxima) continue;
                if (const double lado = d.plano().largo(); lado < mejor)
                {
                    mejor = lado;
                    cerca = i.pj;
                }
            }
            const int tramo = cerca ? static_cast<int>(mejor / 50.0) : -1;
            if (auto& anterior = m_casi[pj]; anterior != tramo)
            {
                if (cerca)
                    Log::detalle(STR("Linea de tiro: {} apunta a {}; {} pasa a {:.0f} cm de la linea (se retiene por debajo de {:.0f} cm)"), pj->GetName(),
                                 blanco->GetName(), cerca->GetName(), mejor, kRadioLinea);
                anterior = tramo;
            }
        }

        // Primer inocente cerca del segmento SWAT -> blanco (sin contar al propio blanco), o nulo.
        static auto en_la_linea(UObject* pj, UObject* blanco, const std::vector<Inocente>& inocentes) -> UObject*
        {
            if (inocentes.empty()) return nullptr;
            auto a = Juego::posicion(pj);
            auto b = Juego::posicion(blanco);
            if (!a || !b) return nullptr;
            const auto linea = *b - *a;
            const double largo2 = linea.punto(linea);
            if (largo2 < 1.0) return nullptr;

            for (auto& i : inocentes)
            {
                if (i.pj == blanco) continue;
                const double t = (i.pos - *a).punto(linea) / largo2;
                if (t <= 0.0 || t >= 1.0) continue; // detrás del SWAT o más allá del blanco
                const auto cercano = *a + linea * t;
                const auto diferencia = i.pos - cercano;
                if (std::abs(diferencia.z) < kAlturaMaxima && diferencia.plano().largo() < kRadioLinea) return i.pj;
            }
            return nullptr;
        }
    };

    auto crear_reaccion_bajo_fuego() -> std::unique_ptr<Funcion> { return std::make_unique<ReaccionBajoFuego>(); }
    auto crear_rehenes() -> std::unique_ptr<Funcion> { return std::make_unique<Rehenes>(); }
} // namespace RoNBlack
