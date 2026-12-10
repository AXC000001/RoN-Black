#pragma once
// Espera mínima entre dos acciones sobre el mismo personaje, para no repetir órdenes mientras la animación corre.

#include <unordered_map>

#include <Unreal/UObject.hpp>

namespace RoNBlack
{
    class Enfriamiento
    {
        std::unordered_map<const RC::Unreal::UObject*, float> m_hasta;
        float m_reloj = 0.0f;

    public:
        auto avanzar(float dt) -> void { m_reloj += dt; }
        auto listo(const RC::Unreal::UObject* o) const -> bool
        {
            auto it = m_hasta.find(o);
            return it == m_hasta.end() || m_reloj >= it->second;
        }
        auto esperar(const RC::Unreal::UObject* o, float s) -> void { m_hasta[o] = m_reloj + s; }
        auto limpiar() -> void
        {
            m_hasta.clear();
            m_reloj = 0.0f;
        }
    };
} // namespace RoNBlack
