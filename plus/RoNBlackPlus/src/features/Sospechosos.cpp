// Sospechosos y civiles atascados con las manos arriba.
// A veces un personaje se rinde de verdad pero se queda en la animación de rendición sin terminarla, o
// rendido sin que se le pueda esposar. Tras unos segundos así, se repite su rendición con la función del
// propio juego (Surrender) para que la animación termine y se le pueda arrestar.
// Nunca toca rendiciones falsas: solo actúa si el juego dice que el personaje coopera de verdad (IsComplying).

#include <string>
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
    class Atascados final : public Funcion
    {
        static constexpr float kIntervalo = 1.0f;
        static constexpr float kEsperaIntento = 10.0f; // tiempo para que la nueva rendición termine
        static constexpr int kIntentosMaximos = 2;    // si dos intentos no lo arreglan, se le deja como está

        UFunction* m_rendido_desde = nullptr; // ReadyOrNotCharacter:IsSurrenderedFor(Seconds)
        Enfriamiento m_espera;
        std::unordered_map<UObject*, int> m_intentos;
        std::unordered_map<UObject*, StringType> m_motivo; // diagnóstico: por qué un rendido largo no cuenta como atascado
        float m_reloj = 0.0f;

    public:
        auto nombre() const -> const CharType* override { return STR("Sospechosos atascados"); }
        auto activa_en_config() const -> bool override { return config().atascadosActivo; }

        auto preparar() -> bool override
        {
            m_rendido_desde = Juego::funcion(STR("/Script/ReadyOrNot.ReadyOrNotCharacter:IsSurrenderedFor"));
            return m_rendido_desde && Juego::funcion(STR("/Script/ReadyOrNot.CyberneticCharacter:Surrender")) &&
                   Juego::funcion(STR("/Script/ReadyOrNot.ReadyOrNotCharacter:IsSurrenderComplete"));
        }

        auto tick(float dt) -> void override
        {
            m_espera.avanzar(dt);
            m_reloj += dt;
            if (m_reloj < kIntervalo) return;
            m_reloj = 0.0f;

            for (auto& w : Escuadra::otros())
            {
                UObject* o = w.Get();
                if (!o || !atascado(o) || !m_espera.listo(o)) continue;
                int& n = m_intentos[o];
                if (n >= kIntentosMaximos) continue;
                ++n;
                m_espera.esperar(o, kEsperaIntento);
                if (Juego::llamar(o, STR("Surrender")))
                    Log::detalle(STR("Atascados: {} seguia con las manos arriba sin poder ser esposado; se repite su rendicion (intento {})"), o->GetName(), n);
            }
        }

        auto reiniciar() -> void override
        {
            m_espera.limpiar();
            m_intentos.clear();
            m_motivo.clear();
            m_reloj = 0.0f;
        }

    private:
        auto atascado(UObject* o) -> bool
        {
            Juego::Llamada l(m_rendido_desde);
            if (!l || !l.poner(STR("Seconds"), config().atascadosSegundos) || !l.ejecutar(o) || !l.retorno<bool>().value_or(false)) return false;
            const CharType* motivo = nullptr;
            if (Juego::llamar_bool(o, STR("IsDeadOrUnconscious")).value_or(true)) motivo = STR("caido");
            else if (Juego::llamar_bool(o, STR("IsArrested")).value_or(true)) motivo = STR("ya arrestado");
            else if (Juego::llamar_bool(o, STR("IsBeingArrested")).value_or(true)) motivo = STR("lo estan esposando");
            else if (!Juego::llamar_bool(o, STR("IsComplying")).value_or(false)) motivo = STR("no coopera (IsComplying no)"); // nada de rendiciones falsas
            else if (Juego::llamar_bool(o, STR("IsExitingSurrender")).value_or(true)) motivo = STR("saliendo de la rendicion");

            const bool animacion_completa = Juego::llamar_bool(o, STR("IsSurrenderComplete")).value_or(true);
            const bool esposable = Juego::llamar_bool(o, STR("CanArrest")).value_or(true);
            if (!motivo && animacion_completa && esposable) motivo = STR("normal: animacion completa y esposable");

            // Solo se escribe cuando cambia, para saber en partida por qué nunca se activa.
            const StringType texto = motivo ? StringType(motivo) : StringType(STR("ATASCADO"));
            if (auto& anterior = m_motivo[o]; anterior != texto)
            {
                Log::detalle(STR("Atascados: {} rendido mas de {:.0f} s: {} (animacion completa {}, CanArrest {})"), o->GetName(),
                             config().atascadosSegundos, texto, animacion_completa ? STR("si") : STR("no"), esposable ? STR("si") : STR("no"));
                anterior = texto;
            }
            return motivo == nullptr;
        }
    };

    auto crear_atascados() -> std::unique_ptr<Funcion> { return std::make_unique<Atascados>(); }
} // namespace RoNBlack
