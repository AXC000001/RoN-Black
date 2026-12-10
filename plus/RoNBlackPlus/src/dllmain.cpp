// RoN Black Plus: módulo opcional de RoN Black (requiere UE4SS).
// Código propio, escrito desde cero. Licencia GPL-3.0.

#include <Windows.h>

#include <filesystem>
#include <fstream>
#include <string>

#include <Mod/CppUserModBase.hpp>
#include <Unreal/Hooks/Hooks.hpp>
#include <Unreal/UEngine.hpp>

#include "Config.hpp"
#include "Escuadra.hpp"
#include "Funcion.hpp"
#include "Log.hpp"

using namespace RC;
using namespace RC::Unreal;

namespace RoNBlack
{
    // Carpeta del mod: ...\ue4ss\Mods\RoNBlackPlus (la DLL está en su subcarpeta dlls).
    auto carpeta_mod() -> std::filesystem::path
    {
        HMODULE yo{};
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&carpeta_mod), &yo);
        wchar_t ruta[MAX_PATH]{};
        GetModuleFileNameW(yo, ruta, MAX_PATH);
        return std::filesystem::path(ruta).parent_path().parent_path();
    }

    // ¿Otro mod de UE4SS está instalado y activo? (enabled.txt en su carpeta, o "Nombre : 1" en mods.txt)
    auto mod_activo(const std::filesystem::path& mods, const char* nombre) -> bool
    {
        if (!std::filesystem::exists(mods / nombre)) return false;
        if (std::filesystem::exists(mods / nombre / "enabled.txt")) return true;
        std::ifstream f(mods / "mods.txt");
        std::string linea;
        const std::string_view buscado{nombre};
        while (std::getline(f, linea))
        {
            if (linea.rfind(buscado, 0) != 0) continue;
            auto dos = linea.find(':');
            return dos != std::string::npos && linea.find('1', dos) != std::string::npos;
        }
        return false;
    }

    class RoNBlackPlus final : public CppUserModBase
    {
        std::vector<std::unique_ptr<Funcion>> m_funciones;
        bool m_listo = false;
        float m_acumulado = 0.0f;

        static constexpr float kPaso = 0.25f; // las decisiones de IA no necesitan correr cada frame

    public:
        RoNBlackPlus()
        {
            ModName = STR("RoNBlackPlus");
            ModVersion = STR("0.2.1");
            ModDescription = STR("RoN Black Plus - SWAT and suspect AI improvements");
            ModAuthors = STR("AXC000001");

            auto carpeta = carpeta_mod();
            auto c = Config::cargar(carpeta / "config.ini");

            const auto mods = carpeta.parent_path();

            // SWAT Unleashed (RonCommandNative) también cambia el comportamiento de los SWAT:
            // si está activo, se apagan nuestras funciones de SWAT para no pelear por las mismas decisiones.
            if (c.activo && mod_activo(mods, "RonCommandNative"))
            {
                Log::aviso(STR("SWAT Unleashed esta activo: se desactivan las funciones de SWAT de RoN Black Plus para evitar conflictos."));
                c.recargaActiva = c.principalActivo = c.reaccionActiva = c.rehenesActivo = c.puntoActivo = false;
            }

            establecer_config(c);

            Log::info(STR("v{} cargado. Arrestos: {}"), ModVersion, to_wstring(nombre_modo(c.arrestos)));
        }

        auto on_unreal_init() -> void override
        {
            if (!config().activo)
            {
                Log::info(STR("Desactivado en config.ini."));
                return;
            }

            for (auto& f : registrar_funciones())
            {
                if (!f->activa_en_config())
                {
                    Log::info(STR("{}: apagada en config.ini"), f->nombre());
                    continue;
                }
                if (!f->preparar())
                {
                    Log::aviso(STR("{}: no se encontro lo necesario en esta version del juego; queda apagada."), f->nombre());
                    continue;
                }
                Log::info(STR("{}: activa"), f->nombre());
                m_funciones.push_back(std::move(f));
            }

            Hook::RegisterLoadMapPostCallback(
                [this](auto&, auto*, auto&, auto, auto*, auto&) {
                    Escuadra::reiniciar();
                    for (auto& f : m_funciones) f->reiniciar();
                },
                {false, true, STR("RoNBlackPlus"), STR("ReiniciarAlCargarMapa")});

            // Hilo del juego, una vez por frame.
            Hook::RegisterEngineTickPostCallback(
                [this](auto&, UEngine*, float dt, bool idle) {
                    if (idle || m_funciones.empty()) return;
                    m_acumulado += dt;
                    if (m_acumulado >= kPaso)
                    {
                        const float paso = m_acumulado;
                        m_acumulado = 0.0f;
                        Escuadra::actualizar(paso);
                        for (auto& f : m_funciones) f->tick(paso);
                    }
                    for (auto& f : m_funciones) f->cada_frame();
                },
                {false, false, STR("RoNBlackPlus"), STR("Tick")});

            m_listo = true;
        }

    private:
        static auto to_wstring(const char* s) -> StringType
        {
            StringType r;
            for (; *s; ++s) r.push_back(static_cast<CharType>(*s));
            return r;
        }
    };
} // namespace RoNBlack

#define RONBLACK_API __declspec(dllexport)
extern "C"
{
    RONBLACK_API RC::CppUserModBase* start_mod() { return new RoNBlack::RoNBlackPlus(); }
    RONBLACK_API void uninstall_mod(RC::CppUserModBase* mod) { delete mod; }
}
