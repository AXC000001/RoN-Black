#pragma once
// Acceso al juego por reflexión (nombres de clases, funciones y propiedades), sin direcciones de memoria fijas.
// Si un parche renombra algo, la búsqueda falla de forma segura y la función que lo usa se apaga.

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <Unreal/CoreUObject/UObject/Class.hpp>
#include <Unreal/CoreUObject/UObject/UnrealType.hpp>
#include <Unreal/FWeakObjectPtr.hpp>
#include <Unreal/UObject.hpp>

namespace RoNBlack::Juego
{
    using RC::CharType;
    using RC::Unreal::FProperty;
    using RC::Unreal::UFunction;
    using RC::Unreal::UObject;

    // Vector de Unreal en metros-centímetros del juego (doubles en UE5).
    struct Vec
    {
        double x{}, y{}, z{};
        auto operator-(const Vec& o) const -> Vec { return {x - o.x, y - o.y, z - o.z}; }
        auto operator+(const Vec& o) const -> Vec { return {x + o.x, y + o.y, z + o.z}; }
        auto operator*(double k) const -> Vec { return {x * k, y * k, z * k}; }
        auto punto(const Vec& o) const -> double { return x * o.x + y * o.y + z * o.z; }
        auto largo() const -> double;
        auto plano() const -> Vec { return {x, y, 0.0}; } // sin altura
        auto unitario() const -> Vec;
    };

    // Llamada a una función del juego (UFUNCTION) por ProcessEvent.
    // Los parámetros se construyen con sus constructores reales (FText, FKey, FHitResult...) y se destruyen al final.
    class Llamada
    {
        UFunction* m_fn = nullptr;
        std::unique_ptr<std::uint8_t[]> m_buf;

        auto propiedad(const CharType* ruta, void** valor) -> FProperty*;

    public:
        Llamada(UObject* objeto, const CharType* funcion);
        explicit Llamada(UFunction* funcion); // con la función ya buscada (más barato en llamadas frecuentes)
        ~Llamada();
        Llamada(const Llamada&) = delete;
        auto operator=(const Llamada&) -> Llamada& = delete;

        explicit operator bool() const { return m_fn != nullptr; }

        // Puntero al valor de un parámetro (o de un campo dentro de un parámetro struct: "Command.CommandType").
        auto valor(const CharType* ruta) -> void*;

        template<typename T>
        auto poner(const CharType* ruta, T v) -> bool
        {
            auto p = valor(ruta);
            if (p) *static_cast<T*>(p) = v;
            return p != nullptr;
        }

        // FVector (doubles en UE5, floats en UE4: se detecta por el tamaño).
        auto poner_vector(const CharType* ruta, const Vec& v) -> bool;

        auto ejecutar(UObject* objeto) -> bool;

        template<typename T>
        auto retorno() -> std::optional<T>
        {
            auto p = valor_retorno();
            if (!p) return std::nullopt;
            return *static_cast<T*>(p);
        }

        auto valor_retorno() -> void*;
        auto tam_retorno() const -> int;
    };

    // Atajos para funciones sin parámetros.
    auto llamar(UObject* o, const CharType* funcion) -> bool;
    auto llamar_bool(UObject* o, const CharType* funcion) -> std::optional<bool>;
    auto llamar_float(UObject* o, const CharType* funcion) -> std::optional<float>;
    auto llamar_objeto(UObject* o, const CharType* funcion) -> UObject*;
    auto llamar_byte(UObject* o, const CharType* funcion) -> std::optional<std::uint8_t>;

    // Función que devuelve un FVector sin parámetros (GetVelocity, GetActorForwardVector...).
    auto llamar_vector(UObject* o, const CharType* funcion) -> std::optional<Vec>;

    // Función de un objeto por nombre (buscada una vez por clase y recordada).
    auto funcion_de(UObject* objeto, const CharType* nombre) -> UFunction*;

    // Función del juego por ruta completa ("/Script/ReadyOrNot.Clase:Funcion"), para comprobar o cachear.
    auto funcion(const CharType* ruta) -> UFunction*;

    // Propiedades.
    auto propiedad_objeto(UObject* o, const CharType* nombre) -> UObject*;

    // Puntero a una propiedad, también dentro de structs: "LastDamageEvent.Instigator".
    auto campo(UObject* o, const CharType* ruta) -> void*;

    // Valor numérico de un enum del juego por nombre ("/Script/ReadyOrNot.ESwatCommand", "SC_DoArrestTarget").
    auto valor_enum(const CharType* ruta_enum, const CharType* nombre) -> std::optional<std::int64_t>;

    // Todas las instancias vivas de una clase (sin la plantilla CDO).
    auto todos(const CharType* clase) -> std::vector<UObject*>;

    // ¿El objeto es de esa clase (o hija)?
    auto es(UObject* o, const CharType* clase) -> bool;

    // Posición de un actor.
    auto posicion(UObject* actor) -> std::optional<Vec>;
    auto distancia_m(const Vec& a, const Vec& b) -> double;
} // namespace RoNBlack::Juego
