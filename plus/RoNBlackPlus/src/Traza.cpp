#include <Windows.h>

#include <chrono>
#include <cstdio>
#include <filesystem>

#include "Log.hpp"

namespace RoNBlack
{
    auto carpeta_mod() -> std::filesystem::path;
}

namespace RoNBlack::Log
{
    auto traza(const char* paso) -> void
    {
        static const auto archivo = carpeta_mod() / "traza.txt";
        if (FILE* f = _wfopen(archivo.c_str(), L"a"))
        {
            std::fprintf(f, "[%lu] %s\n", GetCurrentThreadId(), paso);
            std::fflush(f);
            std::fclose(f);
        }
    }
} // namespace RoNBlack::Log
