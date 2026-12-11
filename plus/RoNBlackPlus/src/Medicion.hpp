#pragma once
// Medición del coste de Plus en el hilo del juego (solo se informa con LogDetallado = 1).
// Cada parte acumula su tiempo; cada minuto de partida se escribe la media y el máximo en microsegundos.

#include <Windows.h>

#include <algorithm>
#include <cstdint>

namespace RoNBlack
{
    struct Medida
    {
        double total_us = 0.0;
        double max_us = 0.0;
        std::uint32_t veces = 0;

        auto sumar(double us) -> void
        {
            total_us += us;
            max_us = std::max(max_us, us);
            ++veces;
        }
        auto media() const -> double { return veces ? total_us / veces : 0.0; }
        auto limpiar() -> void { *this = {}; }
    };

    // Cronómetro: mide desde su creación hasta que se destruye y lo suma a la medida.
    class Cronometro
    {
        Medida& m_medida;
        LARGE_INTEGER m_inicio{};

        static auto frecuencia() -> double
        {
            static const double f = [] {
                LARGE_INTEGER q{};
                QueryPerformanceFrequency(&q);
                return static_cast<double>(q.QuadPart);
            }();
            return f;
        }

    public:
        explicit Cronometro(Medida& m) : m_medida(m) { QueryPerformanceCounter(&m_inicio); }
        ~Cronometro()
        {
            LARGE_INTEGER fin{};
            QueryPerformanceCounter(&fin);
            m_medida.sumar(static_cast<double>(fin.QuadPart - m_inicio.QuadPart) * 1e6 / frecuencia());
        }
        Cronometro(const Cronometro&) = delete;
        auto operator=(const Cronometro&) -> Cronometro& = delete;
    };
} // namespace RoNBlack
