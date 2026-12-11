#include "Funcion.hpp"

namespace RoNBlack
{
    auto crear_arrestos() -> std::unique_ptr<Funcion>;
    auto crear_recarga_tactica() -> std::unique_ptr<Funcion>;
    auto crear_volver_principal() -> std::unique_ptr<Funcion>;
    auto crear_reaccion_bajo_fuego() -> std::unique_ptr<Funcion>;
    auto crear_rehenes() -> std::unique_ptr<Funcion>;
    auto crear_atascados() -> std::unique_ptr<Funcion>;
    auto crear_punto_avance() -> std::unique_ptr<Funcion>;
    auto crear_reaccion_sospechosos() -> std::unique_ptr<Funcion>;

    auto registrar_funciones() -> std::vector<std::unique_ptr<Funcion>>
    {
        std::vector<std::unique_ptr<Funcion>> f;
        f.push_back(crear_arrestos());
        f.push_back(crear_recarga_tactica());
        f.push_back(crear_volver_principal());
        f.push_back(crear_reaccion_bajo_fuego());
        f.push_back(crear_rehenes());
        f.push_back(crear_atascados());
        f.push_back(crear_punto_avance());
        f.push_back(crear_reaccion_sospechosos());
        return f;
    }
} // namespace RoNBlack
