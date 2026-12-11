#pragma once
// Configuración de RoN Black Plus: un archivo INI junto al mod (Mods\RoNBlackPlus\config.ini).
// Si no existe, se crea con los valores por defecto. Si un valor falta o es inválido, se usa el de defecto.

#include <filesystem>
#include <string>

namespace RoNBlack
{
    enum class ModoArrestos
    {
        Vanilla,  // como el juego: el jugador da la orden
        Asistido, // un SWAT libre esposa a los rendidos y recoge sus armas cuando no hay amenaza
        Completo, // Asistido + reporta a TOC caídos, civiles y evidencia
    };

    struct Config
    {
        // [General]
        bool activo = true;
        bool logDetallado = false;

        // [Arrestos]
        ModoArrestos arrestos = ModoArrestos::Asistido;
        float arrestosRadio = 15.0f;          // metros desde el SWAT hasta el objetivo
        float arrestosSinAmenaza = 3.0f;      // segundos sin sospechosos armados a la vista

        // [RecargaTactica]
        bool recargaActiva = true;
        float recargaCalma = 4.0f;            // segundos sin contacto
        float recargaUmbral = 0.5f;           // recarga si el cargador está por debajo de esta fracción

        // [VolverPrincipal]
        bool principalActivo = true;
        float principalCalma = 3.0f;

        // [ReaccionBajoFuego]
        bool reaccionActiva = true;
        float reaccionVidaRetirada = 0.4f;    // fracción de vida para retirarse a cobertura

        // [Rehenes]
        bool rehenesActivo = true;            // no enfrentar en solitario a quien tiene un rehén

        // [Atascados]
        bool atascadosActivo = true;          // sospechosos que se quedan con las manos arriba sin rendirse
        float atascadosSegundos = 20.0f;

        // [PuntoAvance]
        bool puntoActivo = true;              // el primero mira al frente; nadie camina de espaldas tras una puerta
        bool sospechososActivo = true;        // prototipo: los sospechosos reaccionan al impacto según el perfil del mapa

        static auto cargar(const std::filesystem::path& archivo) -> Config;
        auto guardar(const std::filesystem::path& archivo) const -> bool;
    };

    auto config() -> const Config&;
    auto establecer_config(Config c) -> void;
    auto nombre_modo(ModoArrestos m) -> const char*;
} // namespace RoNBlack
