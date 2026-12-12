#include "Config.hpp"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <fstream>
#include <map>

namespace RoNBlack
{
    namespace
    {
        Config g_config{};

        auto recortar(std::string s) -> std::string
        {
            auto no_espacio = [](unsigned char c) { return !std::isspace(c); };
            s.erase(s.begin(), std::find_if(s.begin(), s.end(), no_espacio));
            s.erase(std::find_if(s.rbegin(), s.rend(), no_espacio).base(), s.end());
            return s;
        }

        auto minusculas(std::string s) -> std::string
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        // clave "seccion.clave" en minúsculas -> valor
        using Tabla = std::map<std::string, std::string>;

        auto leer_tabla(const std::filesystem::path& archivo) -> Tabla
        {
            Tabla t;
            std::ifstream f(archivo);
            std::string linea, seccion;
            bool primera = true;
            while (std::getline(f, linea))
            {
                // Bloc de notas puede guardar en UTF-8 con BOM: se descarta para no estropear la primera sección.
                if (primera && linea.starts_with("\xEF\xBB\xBF")) linea.erase(0, 3);
                primera = false;
                if (auto c = linea.find_first_of(";#"); c != std::string::npos) linea.resize(c);
                linea = recortar(linea);
                if (linea.empty()) continue;
                if (linea.front() == '[' && linea.back() == ']')
                {
                    seccion = minusculas(recortar(linea.substr(1, linea.size() - 2)));
                    continue;
                }
                auto igual = linea.find('=');
                if (igual == std::string::npos) continue;
                t[seccion + "." + minusculas(recortar(linea.substr(0, igual)))] = recortar(linea.substr(igual + 1));
            }
            return t;
        }

        auto leer(const Tabla& t, const char* clave, bool& destino) -> void
        {
            auto it = t.find(clave);
            if (it == t.end()) return;
            auto v = minusculas(it->second);
            if (v == "1" || v == "true" || v == "si" || v == "sí" || v == "yes") destino = true;
            else if (v == "0" || v == "false" || v == "no") destino = false;
        }

        auto leer(const Tabla& t, const char* clave, float& destino, float minimo, float maximo) -> void
        {
            auto it = t.find(clave);
            if (it == t.end()) return;
            float v{};
            auto s = it->second;
            std::replace(s.begin(), s.end(), ',', '.'); // acepta coma decimal (0,4)
            if (std::from_chars(s.data(), s.data() + s.size(), v).ec == std::errc{}) destino = std::clamp(v, minimo, maximo);
        }
    } // namespace

    auto nombre_modo(ModoArrestos m) -> const char*
    {
        switch (m)
        {
        case ModoArrestos::Vanilla: return "Vanilla";
        case ModoArrestos::Completo: return "Completo";
        default: return "Asistido";
        }
    }

    auto Config::cargar(const std::filesystem::path& archivo) -> Config
    {
        Config c{};
        if (!std::filesystem::exists(archivo))
        {
            c.guardar(archivo);
            return c;
        }

        auto t = leer_tabla(archivo);
        leer(t, "general.activo", c.activo);
        leer(t, "general.logdetallado", c.logDetallado);

        if (auto it = t.find("arrestos.modo"); it != t.end())
        {
            auto m = minusculas(it->second);
            if (m == "vanilla") c.arrestos = ModoArrestos::Vanilla;
            else if (m == "completo" || m == "full") c.arrestos = ModoArrestos::Completo;
            else c.arrestos = ModoArrestos::Asistido;
        }
        leer(t, "arrestos.radiometros", c.arrestosRadio, 2.0f, 60.0f);
        leer(t, "arrestos.segundossinamenaza", c.arrestosSinAmenaza, 0.0f, 30.0f);

        leer(t, "recargatactica.activo", c.recargaActiva);
        leer(t, "recargatactica.segundoscalma", c.recargaCalma, 1.0f, 30.0f);
        leer(t, "recargatactica.cargadorpordebajode", c.recargaUmbral, 0.05f, 0.95f);

        leer(t, "volverprincipal.activo", c.principalActivo);
        leer(t, "volverprincipal.segundoscalma", c.principalCalma, 1.0f, 30.0f);

        leer(t, "reaccionbajofuego.activo", c.reaccionActiva);
        leer(t, "reaccionbajofuego.vidaretirada", c.reaccionVidaRetirada, 0.0f, 0.9f);

        leer(t, "rehenes.activo", c.rehenesActivo);

        leer(t, "atascados.activo", c.atascadosActivo);
        leer(t, "atascados.segundos", c.atascadosSegundos, 5.0f, 120.0f);

        leer(t, "puntoavance.activo", c.puntoActivo);
        leer(t, "reaccionsospechosos.activo", c.sospechososActivo);
        return c;
    }

    auto Config::guardar(const std::filesystem::path& archivo) const -> bool
    {
        std::ofstream f(archivo, std::ios::trunc);
        if (!f) return false;
        auto b = [](bool v) { return v ? 1 : 0; };
        f << "; RoN Black Plus - configuracion. 1 = activado, 0 = desactivado.\n"
             "; Los cambios se aplican al reiniciar el juego.\n\n"
             "[General]\n"
             "Activo = " << b(activo) << "\n"
             "LogDetallado = " << b(logDetallado) << "\n\n"
             "[Arrestos]\n"
             "; Vanilla  = como el juego: tu das la orden de esposar y recoger.\n"
             "; Asistido = un SWAT libre esposa a los rendidos y recoge sus armas cuando no hay amenaza.\n"
             "; Completo = Asistido + reporta a TOC caidos, civiles y evidencia.\n"
             "Modo = " << nombre_modo(arrestos) << "\n"
             "RadioMetros = " << arrestosRadio << "\n"
             "SegundosSinAmenaza = " << arrestosSinAmenaza << "\n\n"
             "[RecargaTactica]\n"
             "; Cambiar cargador en calma si queda menos de esta fraccion.\n"
             "Activo = " << b(recargaActiva) << "\n"
             "SegundosCalma = " << recargaCalma << "\n"
             "CargadorPorDebajoDe = " << recargaUmbral << "\n\n"
             "[VolverPrincipal]\n"
             "; Guardar la pistola y volver al arma principal en calma.\n"
             "Activo = " << b(principalActivo) << "\n"
             "SegundosCalma = " << principalCalma << "\n\n"
             "[ReaccionBajoFuego]\n"
             "; Los SWAT reaccionan solos cuando les disparan.\n"
             "Activo = " << b(reaccionActiva) << "\n"
             "VidaRetirada = " << reaccionVidaRetirada << "\n\n"
             "[Rehenes]\n"
             "; No enfrentar en solitario a un sospechoso que tiene un rehen.\n"
             "Activo = " << b(rehenesActivo) << "\n\n"
             "[Atascados]\n"
             "; Arregla sospechosos que se quedan con las manos arriba sin rendirse.\n"
             "Activo = " << b(atascadosActivo) << "\n"
             "Segundos = " << atascadosSegundos << "\n\n"
             "[PuntoAvance]\n"
             "; Apagado por defecto: al seguirte, caminar de espaldas cubre la retaguardia. 1 = obligarlos a mirar al frente.\n"
             "Activo = " << b(puntoActivo) << "\n"
             "\n[ReaccionSospechosos]\n"
             "; Prototipo: los sospechosos reaccionan al impacto segun el perfil del mapa (huir, cubrirse, flanquear o avanzar).\n"
             "Activo = " << b(sospechososActivo) << "\n";
        return static_cast<bool>(f);
    }

    auto config() -> const Config& { return g_config; }
    auto establecer_config(Config c) -> void { g_config = c; }
} // namespace RoNBlack
