// Recarga táctica en calma y volver al arma principal.
// Usan las mismas piezas que la IA del juego: la actividad ReloadSafelyActivity (recargar a cubierto)
// y el inventario (EquipItemOfType), así que las animaciones y reglas son las vanilla.

#include <map>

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
    namespace
    {
        auto fraccion_cargador(UObject* arma) -> std::optional<float>
        {
            auto v = Juego::llamar_float(arma, STR("GetCurrentAmmoPercentage"));
            if (!v) return std::nullopt;
            return *v > 1.0f ? *v / 100.0f : *v; // por si el juego lo da en 0-100
        }
    } // namespace

    class RecargaTactica final : public Funcion
    {
        // Seguimiento de la última orden por SWAT: si el cargador no cambió, la orden se perdió.
        struct Intento
        {
            float fraccion = 0.0f;
            int fallos = 0;
        };

        static constexpr float kEsperaOrden = 5.0f;     // tiempo para que la recarga empiece y termine
        static constexpr float kEsperaRendirse = 45.0f; // tras varios fallos seguidos, deja de insistir un rato
        static constexpr int kFallosMaximos = 2;

        Enfriamiento m_espera;
        std::map<UObject*, Intento> m_intentos;

    public:
        auto nombre() const -> const CharType* override { return STR("Recarga tactica"); }
        auto activa_en_config() const -> bool override { return config().recargaActiva; }

        auto preparar() -> bool override
        {
            // Comprobación de que las piezas existen en esta versión del juego.
            return UObjectGlobals::StaticFindObject<UFunction*>(nullptr, nullptr, STR("/Script/ReadyOrNot.CyberneticController:AddActivity")) &&
                   UObjectGlobals::StaticFindObject<UFunction*>(nullptr, nullptr, STR("/Script/ReadyOrNot.CyberneticController:GetCombatActivity")) &&
                   UObjectGlobals::StaticFindObject<UFunction*>(nullptr, nullptr, STR("/Script/ReadyOrNot.BaseMagazineWeapon:GetCurrentAmmoPercentage"));
        }

        auto tick(float dt) -> void override
        {
            m_espera.avanzar(dt);
            const auto& c = config();
            for (auto& m : Escuadra::miembros())
            {
                UObject* pj = m.personaje.Get();
                if (!pj || !m_espera.listo(pj)) continue;
                if (Juego::llamar_bool(pj, STR("IsReloading")).value_or(true)) continue;

                UObject* arma = Juego::llamar_objeto(pj, STR("GetEquippedWeapon"));
                auto frac = fraccion_cargador(arma);
                if (!frac) continue;

                // Resultado de la orden anterior: ¿cambió el cargador?
                if (auto it = m_intentos.find(pj); it != m_intentos.end())
                {
                    if (*frac > it->second.fraccion + 0.01f)
                    {
                        Log::detalle(STR("Recarga tactica hecha: {} ({:.0f}%)"), pj->GetName(), *frac * 100.0f);
                        m_intentos.erase(it);
                    }
                    else if (++it->second.fallos >= kFallosMaximos)
                    {
                        Log::detalle(STR("Recarga tactica: {} no recargo, se reintenta en {:.0f} s"), pj->GetName(), kEsperaRendirse);
                        m_intentos.erase(it);
                        m_espera.esperar(pj, kEsperaRendirse);
                        continue;
                    }
                }

                // Solo en calma y cuando el SWAT solo te sigue: no se interrumpe un despeje, una puerta ni una orden.
                if (m.calma < c.recargaCalma || !Escuadra::siguiendo(m)) continue;
                if (*frac >= c.recargaUmbral) continue;
                if (!Juego::llamar_bool(arma, STR("CanReload")).value_or(true)) continue;
                if (Juego::llamar_bool(arma, STR("AllMagsEmpty")).value_or(true)) continue; // no hay cargador de repuesto

                // La actividad de recarga vive dentro de la actividad de combate de cada SWAT.
                // "Seguir al jugador" nunca termina, así que la recarga debe reemplazarla (luego el SWAT vuelve a seguirte).
                UObject* ctrl = m.controlador.Get();
                UObject* recarga = Juego::propiedad_objeto(Escuadra::combate(m), STR("ReloadSafelyActivity"));
                if (!recarga) continue;
                Juego::Llamada l(ctrl, STR("AddActivity"));
                if (!l || !l.poner(STR("Activity"), recarga) || !l.poner(STR("bOverrideCurrentActivity"), true) || !l.ejecutar(ctrl)) continue;
                m_espera.esperar(pj, kEsperaOrden);
                if (!l.retorno<bool>().value_or(false)) continue;

                auto& intento = m_intentos[pj];
                intento.fraccion = *frac;
                Log::detalle(STR("Recarga tactica pedida: {} ({:.0f}% en el cargador)"), pj->GetName(), *frac * 100.0f);
            }
        }

        auto reiniciar() -> void override
        {
            m_espera.limpiar();
            m_intentos.clear();
        }
    };

    class VolverPrincipal final : public Funcion
    {
        Enfriamiento m_espera;
        std::uint8_t m_secundaria = 0;
        std::uint8_t m_principal = 0;

    public:
        auto nombre() const -> const CharType* override { return STR("Volver al arma principal"); }
        auto activa_en_config() const -> bool override { return config().principalActivo; }

        auto preparar() -> bool override
        {
            auto s = Juego::valor_enum(STR("/Script/ReadyOrNot.EItemCategory"), STR("IC_Secondary"));
            auto p = Juego::valor_enum(STR("/Script/ReadyOrNot.EItemCategory"), STR("IC_Primary"));
            if (!s || !p) return false;
            m_secundaria = static_cast<std::uint8_t>(*s);
            m_principal = static_cast<std::uint8_t>(*p);
            return UObjectGlobals::StaticFindObject<UFunction*>(nullptr, nullptr, STR("/Script/ReadyOrNot.InventoryComponent:EquipItemOfType")) != nullptr;
        }

        auto tick(float dt) -> void override
        {
            m_espera.avanzar(dt);
            const auto& c = config();
            for (auto& m : Escuadra::miembros())
            {
                UObject* pj = m.personaje.Get();
                if (!pj || m.calma < c.principalCalma || !m_espera.listo(pj) || !Escuadra::siguiendo(m)) continue;
                if (Juego::llamar_bool(pj, STR("IsReloading")).value_or(true)) continue;

                UObject* item = Juego::llamar_objeto(pj, STR("GetEquippedItem"));
                Juego::Llamada l(item, STR("ContainsItemCategory"));
                if (!l || !l.poner(STR("TestCategory"), m_secundaria) || !l.ejecutar(item)) continue;
                if (!l.retorno<bool>().value_or(false)) continue;

                UObject* inventario = Juego::propiedad_objeto(pj, STR("InventoryComp"));
                Juego::Llamada e(inventario, STR("EquipItemOfType"));
                if (!e || !e.poner(STR("ItemCategory"), m_principal) || !e.ejecutar(inventario)) continue;
                m_espera.esperar(pj, 8.0f);
                if (!e.retorno<UObject*>().value_or(nullptr)) continue; // no tiene principal
                Log::detalle(STR("Vuelve a la principal: {}"), pj->GetName());
            }
        }

        auto reiniciar() -> void override { m_espera.limpiar(); }
    };

    auto crear_recarga_tactica() -> std::unique_ptr<Funcion> { return std::make_unique<RecargaTactica>(); }
    auto crear_volver_principal() -> std::unique_ptr<Funcion> { return std::make_unique<VolverPrincipal>(); }
} // namespace RoNBlack
