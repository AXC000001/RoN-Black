// Prototipo: reacción de los sospechosos cuando reciben un impacto.
// Usa los movimientos de combate de su propia IA (los mismos que los SWAT: cobertura, huida, flanqueo, carga),
// con un pequeño retraso humano y según el perfil del mapa que define RoN Black (design/modulos/ia.json, "maps"; tabla generada en Mapas.generado.hpp):
//   Improvisados   -> pánico: huyen
//   Criminales     -> buscan cobertura
//   Profesionales  -> cobertura y, unos segundos después, flanqueo
//   Fanáticos      -> avanzan sobre el tirador
// Si el sospechoso no ha visto a nadie (sin blanco), no sabe de dónde viene el disparo: solo se cubre
// (los improvisados huyen). Nunca se usa la posición del tirador.
// Cada reacción se comprueba 2 s después en el log: ¿su IA mantiene el movimiento o lo cambió?

#include <array>
#include <cstdint>
#include <cwctype>
#include <string>
#include <unordered_map>
#include <vector>

#include "../Config.hpp"
#include "../Enfriamiento.hpp"
#include "../Escuadra.hpp"
#include "../Funcion.hpp"
#include "../Juego.hpp"
#include "../Log.hpp"
#include "../Mapas.generado.hpp"
#include "../Medicion.hpp"

using namespace RC;
using namespace RC::Unreal;

namespace RoNBlack
{
    namespace
    {
        using Generado::kMapas;
        using Generado::MapaPerfil;
        using Generado::Perfil;

        auto texto(Perfil p) -> const CharType*
        {
            switch (p)
            {
            case Perfil::Improvisados: return STR("Improvisados");
            case Perfil::Profesionales: return STR("Profesionales");
            case Perfil::Fanaticos: return STR("Fanaticos");
            default: return STR("Criminales");
            }
        }

        // "RoN_Meth_Apartments_Core" -> Improvisados. Gana el nombre más largo que encaje ("Meth_Apartments" antes que "Meth").
        // ¿"texto" empieza por "prefijo", sin distinguir mayúsculas? (el juego mezcla "RoN_" y "Ron_", p. ej. Ron_Agency)
        auto empieza(StringViewType texto, StringViewType prefijo) -> bool
        {
            if (texto.size() < prefijo.size()) return false;
            for (size_t i = 0; i < prefijo.size(); ++i)
                if (std::towlower(static_cast<wint_t>(texto[i])) != std::towlower(static_cast<wint_t>(prefijo[i]))) return false;
            return true;
        }

        auto perfil_de(StringViewType nivel, bool& encontrado) -> Perfil
        {
            if (empieza(nivel, STR("RoN_"))) nivel.remove_prefix(4);
            const MapaPerfil* mejor = nullptr;
            for (auto& m : kMapas)
            {
                const StringViewType nombre{m.mapa};
                if (!empieza(nivel, nombre) || (nivel.size() > nombre.size() && nivel[nombre.size()] != STR('_'))) continue;
                if (!mejor || nombre.size() > StringViewType{mejor->mapa}.size()) mejor = &m;
            }
            encontrado = mejor != nullptr;
            return mejor ? mejor->perfil : Perfil::Criminales;
        }

        // Retraso antes de reaccionar (s): un humano tarda en procesar el impacto.
        auto retraso(Perfil p, const UObject* o) -> float
        {
            const float base = p == Perfil::Improvisados ? 0.25f : p == Perfil::Profesionales ? 0.35f : p == Perfil::Fanaticos ? 0.6f : 0.5f;
            const auto h = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(o) >> 4);
            return base + static_cast<float>(h % 5) * 0.1f; // +0..0.4 s, distinto por personaje
        }
    } // namespace

    class ReaccionSospechosos final : public Funcion
    {
        enum class Paso
        {
            Reaccionar,
            Flanquear, // segunda fase de los profesionales
            Comprobar, // ver si la IA mantiene el movimiento
        };

        struct Pendiente
        {
            FWeakObjectPtr pj;
            float cuando;
            Paso paso;
            bool vio;                    // tenía un blanco al recibir el impacto
            const CharType* movimiento;  // para Comprobar
        };

        struct Estado
        {
            float ultimo_balazo = -1.0f;
            float vida_anterior = -1.0f;
        };

        static constexpr float kEsperaReaccion = 4.0f; // entre dos reacciones del mismo sospechoso
        static constexpr float kFlanqueo = 4.0f;       // segundos tras cubrirse antes de flanquear (profesionales)
        static constexpr float kComprobar = 2.0f;

        UFunction* m_iniciar = nullptr; // BaseCombatActivity:StartRunningCombatMove
        UFunction* m_nivel = nullptr;   // GameplayStatics:GetCurrentLevelName
        UObject* m_estaticas = nullptr; // objeto por defecto de GameplayStatics (para llamar funciones estáticas)

        Perfil m_perfil = Perfil::Criminales;
        bool m_perfil_listo = false;
        float m_reloj = 0.0f;
        Enfriamiento m_espera;
        std::vector<Pendiente> m_pendientes;
        std::unordered_map<UObject*, Estado> m_estado;
        int m_aceptadas = 0, m_respetadas = 0, m_comprobadas = 0;

    public:
        auto nombre() const -> const CharType* override { return STR("Reaccion de sospechosos al impacto (prototipo)"); }
        auto activa_en_config() const -> bool override { return config().sospechososActivo; }

        auto preparar() -> bool override
        {
            m_iniciar = Juego::funcion(STR("/Script/ReadyOrNot.BaseCombatActivity:StartRunningCombatMove"));
            m_nivel = Juego::funcion(STR("/Script/Engine.GameplayStatics:GetCurrentLevelName"));
            m_estaticas = UObjectGlobals::StaticFindObject<UObject*>(nullptr, nullptr, STR("/Script/Engine.Default__GameplayStatics"));
            return m_iniciar && Juego::funcion(STR("/Script/ReadyOrNot.ReadyOrNotCharacter:GetTimeSinceLastBulletDamage"));
        }

        auto tick(float dt) -> void override
        {
            m_reloj += dt;
            m_espera.avanzar(dt);

            // Desglose si el paso tarda más de un frame a 100 FPS (diagnóstico de un tirón de ~30 ms en la primera reacción).
            Medida t_perfil, t_pendientes, t_impactos;
            struct Informe
            {
                Medida &a, &b, &c;
                ~Informe()
                {
                    const double ms = (a.total_us + b.total_us + c.total_us) / 1000.0;
                    if (ms > 10.0)
                        Log::detalle(STR("Sospechosos: paso lento {:.0f} ms (perfil {:.1f}, reacciones pendientes {:.1f}, buscar impactos {:.1f})"), ms,
                                     a.total_us / 1000.0, b.total_us / 1000.0, c.total_us / 1000.0);
                }
            } informe{t_perfil, t_pendientes, t_impactos};

            // El perfil se lee en cuanto hay un personaje en el mapa, no en el primer impacto.
            if (!m_perfil_listo)
            {
                Cronometro c(t_perfil);
                for (auto& w : Escuadra::otros())
                    if (UObject* o = w.Get())
                    {
                        leer_perfil(o);
                        break;
                    }
            }

            {
                Cronometro c(t_pendientes);
                atender_pendientes();
            }

            Cronometro c(t_impactos);
            for (auto& w : Escuadra::otros())
            {
                UObject* o = w.Get();
                if (!o || !es_sospechoso_activo(o)) continue;
                auto& e = m_estado[o];

                const float t = Juego::llamar_float(o, STR("GetTimeSinceLastBulletDamage")).value_or(1e9f);
                const float vida = Juego::llamar_float(o, STR("GetCurrentHealth")).value_or(-1.0f);
                const bool impacto = (e.ultimo_balazo >= 0.0f && t < e.ultimo_balazo) ||
                                     (e.vida_anterior >= 0.0f && vida >= 0.0f && vida < e.vida_anterior - 0.5f);
                e.ultimo_balazo = t;
                e.vida_anterior = vida;
                if (!impacto || !m_espera.listo(o)) continue;

                m_espera.esperar(o, kEsperaReaccion);
                const bool vio = Juego::llamar_objeto(controlador(o), STR("GetTrackedTarget")) != nullptr;
                const float r = retraso(m_perfil, o);
                m_pendientes.push_back({FWeakObjectPtr(o), m_reloj + r, Paso::Reaccionar, vio, nullptr});
                Log::detalle(STR("Sospechosos: {} recibio un impacto ({}), reacciona en {:.1f} s"), o->GetName(),
                             vio ? STR("tenia un blanco") : STR("no habia visto a nadie"), r);
            }
        }

        auto reiniciar() -> void override
        {
            if (m_comprobadas)
                Log::detalle(STR("Sospechosos: resumen del mapa: {} reacciones aceptadas, {} de {} seguian activas a los {:.0f} s"), m_aceptadas,
                             m_respetadas, m_comprobadas, kComprobar);
            m_perfil_listo = false;
            m_reloj = 0.0f;
            m_espera.limpiar();
            m_pendientes.clear();
            m_estado.clear();
            m_aceptadas = m_respetadas = m_comprobadas = 0;
        }

    private:
        static auto controlador(UObject* pj) -> UObject* { return Juego::propiedad_objeto(pj, STR("Controller")); }
        static auto combate(UObject* pj) -> UObject* { return Juego::llamar_objeto(controlador(pj), STR("GetCombatActivity")); }

        static auto es_sospechoso_activo(UObject* o) -> bool
        {
            if (Juego::llamar_bool(o, STR("IsCivilian")).value_or(true)) return false;
            if (!Escuadra::es_amenaza(o)) return false; // caído, rendido o arrestado
            if (Juego::llamar_bool(o, STR("IsTakingHostage")).value_or(true)) return false; // el captor no suelta al rehén
            // Al caer o morir, el juego le quita el controlador un poco antes de marcarlo como caído.
            return controlador(o) != nullptr;
        }

        auto leer_perfil(UObject* contexto) -> void
        {
            m_perfil_listo = true;
            StringType nivel;
            if (m_nivel && m_estaticas)
            {
                Juego::Llamada l(m_nivel);
                if (l && l.poner(STR("WorldContextObject"), contexto) && l.poner(STR("bRemovePrefixString"), true) && l.ejecutar(m_estaticas))
                    if (auto* s = static_cast<FString*>(l.valor_retorno()); s && s->Len() > 0) nivel = **s;
            }
            bool encontrado = false;
            m_perfil = perfil_de(nivel, encontrado);
            Log::detalle(STR("Sospechosos: mapa '{}' -> perfil {}{}"), nivel, texto(m_perfil), encontrado ? STR("") : STR(" (mapa no listado, por defecto)"));
        }

        // Empieza un movimiento de combate del sospechoso; true si su IA lo aceptó.
        auto empezar(UObject* com, const CharType* nombre) -> UObject*
        {
            UObject* mov = Juego::propiedad_objeto(com, nombre);
            if (!mov) return nullptr;
            if (Juego::llamar_objeto(com, STR("GetCombatMoveActivity")) == mov) return mov;
            Juego::Llamada l(m_iniciar);
            if (!l || !l.poner(STR("CombatMove"), mov) || !l.ejecutar(com)) return nullptr;
            return Juego::llamar_objeto(com, STR("GetCombatMoveActivity")) == mov ? mov : nullptr;
        }

        auto atender_pendientes() -> void
        {
            std::vector<Pendiente> nuevos;
            std::erase_if(m_pendientes, [&](Pendiente& p) {
                if (m_reloj < p.cuando) return false;
                UObject* o = p.pj.Get();
                if (!o)
                {
                    Log::detalle(STR("Sospechosos: el personaje ya no existe antes de {}"), p.paso == Paso::Comprobar ? STR("la comprobacion") : STR("reaccionar"));
                    return true;
                }
                if (!es_sospechoso_activo(o))
                {
                    // Se rindió, cayó o tomó un rehén mientras tanto: ya no hay nada que hacer ni comprobar.
                    const CharType* por = !controlador(o)                                                         ? STR("perdio el control (cayendo o muriendo)")
                                          : Juego::llamar_bool(o, STR("IsDeadOrUnconscious")).value_or(false)     ? STR("cayo")
                                          : Juego::llamar_bool(o, STR("IsArrestedOrSurrendered")).value_or(false) ? STR("se rindio")
                                          : Juego::llamar_bool(o, STR("IsTakingHostage")).value_or(false)         ? STR("tomo un rehen")
                                                                                                                    : STR("dejo de ser amenaza");
                    Log::detalle(STR("Sospechosos: {} {} antes de {}"), o->GetName(), por,
                                 p.paso == Paso::Comprobar ? STR("la comprobacion") : STR("reaccionar"));
                    return true;
                }
                UObject* com = combate(o);
                if (!com)
                {
                    Log::detalle(STR("Sospechosos: {} no tiene actividad de combate (controlador {}), se descarta"), o->GetName(),
                                 controlador(o) ? STR("si") : STR("no"));
                    return true;
                }

                if (p.paso == Paso::Comprobar)
                {
                    UObject* actual = Juego::llamar_objeto(com, STR("GetCombatMoveActivity"));
                    const StringType ahora = actual ? actual->GetClassPrivate()->GetName() : StringType(STR("ninguno"));
                    const bool sigue = ahora.find(p.movimiento) != StringType::npos;
                    ++m_comprobadas;
                    if (sigue) ++m_respetadas;
                    Log::detalle(STR("Sospechosos: {} a los {:.0f} s: {} ({}; {} de {} respetadas)"), o->GetName(), kComprobar,
                                 sigue ? STR("SIGUE con el movimiento") : STR("su IA lo CAMBIO"), ahora, m_respetadas, m_comprobadas);
                    return true;
                }

                const CharType* elegido = nullptr;
                if (p.paso == Paso::Flanquear)
                {
                    // Solo si sigue viendo a alguien: flanquear sin blanco no tiene sentido.
                    if (Juego::llamar_objeto(controlador(o), STR("GetTrackedTarget")) && empezar(com, STR("FlankingCombatMove")))
                        elegido = STR("FlankingCombatMove");
                }
                else
                {
                    for (const CharType* m : opciones(p.vio))
                        if (m && empezar(com, m))
                        {
                            elegido = m;
                            break;
                        }
                    if (elegido && p.vio && m_perfil == Perfil::Profesionales)
                        nuevos.push_back({p.pj, m_reloj + kFlanqueo, Paso::Flanquear, true, nullptr});
                }

                if (!elegido)
                {
                    Log::detalle(STR("Sospechosos: {} ({}) {}: su IA no acepto ningun movimiento"), o->GetName(), texto(m_perfil),
                                 p.paso == Paso::Flanquear ? STR("flanqueo") : STR("reaccion"));
                    return true;
                }
                ++m_aceptadas;
                Log::detalle(STR("Sospechosos: {} ({}) -> {}"), o->GetName(), texto(m_perfil), elegido);
                nuevos.push_back({p.pj, m_reloj + kComprobar, Paso::Comprobar, p.vio, elegido});
                return true;
            });
            m_pendientes.insert(m_pendientes.end(), nuevos.begin(), nuevos.end());
        }

        // Movimientos por orden de preferencia según el perfil y si vio a alguien.
        auto opciones(bool vio) const -> std::array<const CharType*, 3>
        {
            if (m_perfil == Perfil::Improvisados) return {STR("FleeingCombatMove"), STR("HardCoverCombatMove"), nullptr};
            if (!vio) return {STR("HardCoverCombatMove"), STR("RepositionCombatMove"), nullptr};
            switch (m_perfil)
            {
            case Perfil::Fanaticos: return {STR("ChargeCombatMove"), STR("PushCombatMove"), nullptr};
            default: return {STR("HardCoverCombatMove"), STR("RepositionCombatMove"), nullptr}; // criminales y profesionales
            }
        }
    };

    auto crear_reaccion_sospechosos() -> std::unique_ptr<Funcion> { return std::make_unique<ReaccionSospechosos>(); }
} // namespace RoNBlack
