#pragma once
// Cada función de Plus (arrestos, recarga, reacción...) es una Funcion independiente:
// - preparar(): busca en el juego las clases, propiedades y funciones que necesita.
//   Si algo no existe (por ejemplo, tras un parche), devuelve false y queda apagada sin afectar a las demás.
// - tick(): se llama en el hilo del juego cada 0.25 s (las decisiones de IA no necesitan más).
// - reiniciar(): al cambiar de mapa, para olvidar estado viejo.

#include <memory>
#include <vector>

#include <String/StringType.hpp>

namespace RoNBlack
{
    class Funcion
    {
    public:
        virtual ~Funcion() = default;
        virtual auto nombre() const -> const RC::CharType* = 0;
        virtual auto activa_en_config() const -> bool = 0;
        virtual auto preparar() -> bool = 0;
        virtual auto tick(float dt) -> void = 0;
        // Opcional: trabajo mínimo que debe repetirse en cada frame (decidido antes en tick()).
        virtual auto cada_frame() -> void {}
        virtual auto reiniciar() -> void {}
    };

    auto registrar_funciones() -> std::vector<std::unique_ptr<Funcion>>;
} // namespace RoNBlack
