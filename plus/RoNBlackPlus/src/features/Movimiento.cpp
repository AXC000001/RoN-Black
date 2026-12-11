// Punto de avance: al seguir al jugador, ningún SWAT camina de espaldas: ni tras pasar una puerta, ni al
// venir hacia el jugador, ni al abrirle paso cuando pasa entre ellos. Si su mirada va contra la dirección
// en la que camina, se le dirige hacia delante con la mirada dirigida de la propia IA (ScriptedLookAtLocation).
//
// Se comprueba a sí misma: si tras varios intentos el juego no hace caso, se apaga sola y lo dice en el log.

#include <unordered_map>

#include "../Config.hpp"
#include "../Enfriamiento.hpp"
#include "../Escuadra.hpp"
#include "../Funcion.hpp"
#include "../Juego.hpp"
#include "../Log.hpp"

using namespace RC;
using namespace RC::Unreal;

namespace RoNBlack
{
    class PuntoAvance final : public Funcion
    {
        static constexpr double kVelocidadMinima = 80.0; // cm/s: por debajo está casi quieto
        static constexpr double kDeEspaldas = -0.3;      // coseno entre mirada y avance
        static constexpr double kDistanciaMirada = 600.0; // cm por delante
        static constexpr double kAlturaOjos = 60.0;       // cm sobre el centro del personaje
        static constexpr float kMirarSegundos = 1.0f;
        static constexpr float kCalmaMinima = 2.0f;       // con amenaza cerca, la mirada la decide el combate
        static constexpr int kEvaluacionesMinimas = 12;

        UFunction* m_mirar = nullptr;
        Enfriamiento m_espera;
        std::unordered_map<UObject*, bool> m_corregido; // SWAT -> se le corrigió la mirada en el paso anterior
        int m_aciertos = 0;
        int m_fallos = 0;
        bool m_apagada = false;

    public:
        auto nombre() const -> const CharType* override { return STR("Punto de avance"); }
        auto activa_en_config() const -> bool override { return config().puntoActivo; }

        auto preparar() -> bool override
        {
            m_mirar = Juego::funcion(STR("/Script/ReadyOrNot.BaseCombatActivity:ScriptedLookAtLocation"));
            return m_mirar && Juego::funcion(STR("/Script/Engine.Actor:GetVelocity")) && Juego::funcion(STR("/Script/Engine.Actor:GetActorForwardVector"));
        }

        auto tick(float dt) -> void override
        {
            if (m_apagada) return;
            m_espera.avanzar(dt);
            for (auto& m : Escuadra::miembros())
            {
                UObject* pj = m.personaje.Get();
                if (!pj || !m_espera.listo(pj)) continue; // mientras dura una corrección, se deja girar

                // Una corrección pendiente se evalúa una sola vez, al terminar su tiempo de mirada.
                bool& pendiente = m_corregido[pj];
                const bool evaluar = pendiente;
                pendiente = false;
                if (m.calma < kCalmaMinima || !Escuadra::siguiendo(m)) continue;

                auto vel = Juego::llamar_vector(pj, STR("GetVelocity"));
                auto frente = Juego::llamar_vector(pj, STR("GetActorForwardVector"));
                if (!vel || !frente) continue;
                const auto avance = vel->plano();
                if (avance.largo() < kVelocidadMinima) continue;
                const auto dir = avance.unitario();
                const bool de_espaldas = frente->plano().unitario().punto(dir) < kDeEspaldas;

                if (evaluar)
                {
                    if (de_espaldas) ++m_fallos;
                    else ++m_aciertos;
                    // Si casi nunca surte efecto, el juego no la respeta: mejor apagarla que insistir.
                    if (m_aciertos + m_fallos >= kEvaluacionesMinimas && m_fallos > 3 * m_aciertos)
                    {
                        m_apagada = true;
                        Log::aviso(STR("Punto de avance: el juego no respeta la mirada dirigida ({} de {} correcciones sin efecto); queda apagada."),
                                   m_fallos, m_aciertos + m_fallos);
                        return;
                    }
                }

                if (!de_espaldas) continue;
                auto pos = Juego::posicion(pj);
                UObject* combate = Escuadra::combate(m);
                if (!pos || !combate) continue;

                Juego::Llamada l(m_mirar);
                const auto punto = *pos + dir * kDistanciaMirada + Juego::Vec{0.0, 0.0, kAlturaOjos};
                if (!l || !l.poner_vector(STR("InLocation"), punto) || !l.poner(STR("InTime"), kMirarSegundos) || !l.ejecutar(combate)) continue;
                m_espera.esperar(pj, kMirarSegundos);
                pendiente = true;
                Log::detalle(STR("Punto de avance: {} caminaba de espaldas, mira hacia delante (actividad {}; efectivas hasta ahora: {} de {})"), pj->GetName(),
                             Escuadra::actividad(m).empty() ? StringType(STR("ninguna")) : Escuadra::actividad(m), m_aciertos, m_aciertos + m_fallos);
            }
        }

        auto reiniciar() -> void override
        {
            m_espera.limpiar();
            m_corregido.clear();
        }
    };

    auto crear_punto_avance() -> std::unique_ptr<Funcion> { return std::make_unique<PuntoAvance>(); }
} // namespace RoNBlack
