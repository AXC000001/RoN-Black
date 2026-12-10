#include "Juego.hpp"

#include <cmath>
#include <cstring>
#include <string>

#include <Unreal/UObjectGlobals.hpp>

using namespace RC;
using namespace RC::Unreal;

namespace RoNBlack::Juego
{
    namespace
    {
        auto buscar(UStruct* s, StringViewType nombre) -> FProperty*
        {
            for (UStruct* actual = s; actual; actual = actual->GetSuperStruct())
                for (FProperty* p : actual->ForEachProperty())
                    if (p->GetName() == nombre) return p;
            return nullptr;
        }

        auto struct_de(FProperty* p) -> UStruct*
        {
            if (!p || !p->IsA<FStructProperty>()) return nullptr;
            return static_cast<FStructProperty*>(p)->GetStruct().Get();
        }

        // Recorre "A.B.C" desde un contenedor (función, clase o struct) y devuelve la propiedad final y su valor.
        auto recorrer(UStruct* contenedor, void* base, const CharType* ruta, void** valor) -> FProperty*
        {
            StringViewType resto{ruta};
            while (contenedor && base)
            {
                auto punto = resto.find(STR('.'));
                FProperty* p = buscar(contenedor, resto.substr(0, punto));
                if (!p) return nullptr;
                base = p->ContainerPtrToValuePtr<void>(base);
                if (punto == StringViewType::npos)
                {
                    *valor = base;
                    return p;
                }
                contenedor = struct_de(p);
                resto = resto.substr(punto + 1);
            }
            return nullptr;
        }

        auto leer_vector(const void* datos, int tam) -> Vec
        {
            // FVector: 3 doubles en UE5, 3 floats en UE4.
            if (tam >= 24)
            {
                double d[3];
                std::memcpy(d, datos, sizeof d);
                return {d[0], d[1], d[2]};
            }
            float f[3];
            std::memcpy(f, datos, sizeof f);
            return {f[0], f[1], f[2]};
        }
    } // namespace

    auto Vec::largo() const -> double { return std::sqrt(punto(*this)); }
    auto Vec::unitario() const -> Vec
    {
        const double l = largo();
        return l > 1e-6 ? *this * (1.0 / l) : Vec{};
    }

    Llamada::Llamada(UFunction* fn) : m_fn(fn)
    {
        if (!m_fn) return;
        const auto tam = std::max<std::size_t>(m_fn->GetParmsSize(), 1);
        m_buf = std::make_unique<std::uint8_t[]>(tam);
        std::memset(m_buf.get(), 0, tam);
        for (FProperty* p : m_fn->ForEachProperty()) p->InitializeValue_InContainer(m_buf.get());
    }

    Llamada::Llamada(UObject* objeto, const CharType* nombre) : Llamada(objeto ? objeto->GetFunctionByNameInChain(nombre) : nullptr) {}

    Llamada::~Llamada()
    {
        if (!m_fn || !m_buf) return;
        for (FProperty* p : m_fn->ForEachProperty()) p->DestroyValue_InContainer(m_buf.get());
    }

    auto Llamada::propiedad(const CharType* ruta, void** valor) -> FProperty*
    {
        return m_fn ? recorrer(m_fn, m_buf.get(), ruta, valor) : nullptr;
    }

    auto Llamada::valor(const CharType* ruta) -> void*
    {
        void* v = nullptr;
        return propiedad(ruta, &v) ? v : nullptr;
    }

    auto Llamada::poner_vector(const CharType* ruta, const Vec& v) -> bool
    {
        void* datos = nullptr;
        FProperty* p = propiedad(ruta, &datos);
        if (!p) return false;
        if (p->GetSize() >= 24)
        {
            const double d[3]{v.x, v.y, v.z};
            std::memcpy(datos, d, sizeof d);
        }
        else
        {
            const float f[3]{static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
            std::memcpy(datos, f, sizeof f);
        }
        return true;
    }

    auto Llamada::valor_retorno() -> void*
    {
        if (!m_fn) return nullptr;
        FProperty* r = m_fn->GetReturnProperty();
        return r ? r->ContainerPtrToValuePtr<void>(m_buf.get()) : nullptr;
    }

    auto Llamada::tam_retorno() const -> int
    {
        FProperty* r = m_fn ? m_fn->GetReturnProperty() : nullptr;
        return r ? r->GetSize() : 0;
    }

    auto Llamada::ejecutar(UObject* objeto) -> bool
    {
        if (!m_fn || !objeto) return false;
        objeto->ProcessEvent(m_fn, m_buf.get());
        return true;
    }

    auto llamar(UObject* o, const CharType* funcion) -> bool
    {
        Llamada l(o, funcion);
        return l && l.ejecutar(o);
    }

    auto llamar_bool(UObject* o, const CharType* funcion) -> std::optional<bool>
    {
        Llamada l(o, funcion);
        if (!l || !l.ejecutar(o)) return std::nullopt;
        return l.retorno<bool>();
    }

    auto llamar_float(UObject* o, const CharType* funcion) -> std::optional<float>
    {
        Llamada l(o, funcion);
        if (!l || !l.ejecutar(o)) return std::nullopt;
        return l.retorno<float>();
    }

    auto llamar_byte(UObject* o, const CharType* funcion) -> std::optional<std::uint8_t>
    {
        Llamada l(o, funcion);
        if (!l || !l.ejecutar(o)) return std::nullopt;
        return l.retorno<std::uint8_t>();
    }

    auto llamar_objeto(UObject* o, const CharType* funcion) -> UObject*
    {
        Llamada l(o, funcion);
        if (!l || !l.ejecutar(o)) return nullptr;
        return l.retorno<UObject*>().value_or(nullptr);
    }

    auto llamar_vector(UObject* o, const CharType* nombre) -> std::optional<Vec>
    {
        Llamada l(o, nombre);
        if (!l || !l.ejecutar(o)) return std::nullopt;
        auto* datos = l.valor_retorno();
        if (!datos) return std::nullopt;
        return leer_vector(datos, l.tam_retorno());
    }

    auto funcion(const CharType* ruta) -> UFunction*
    {
        return UObjectGlobals::StaticFindObject<UFunction*>(nullptr, nullptr, ruta);
    }

    auto propiedad_objeto(UObject* o, const CharType* nombre) -> UObject*
    {
        if (!o) return nullptr;
        auto p = o->GetValuePtrByPropertyNameInChain<UObject*>(nombre);
        return p ? *p : nullptr;
    }

    auto campo(UObject* o, const CharType* ruta) -> void*
    {
        if (!o) return nullptr;
        void* v = nullptr;
        return recorrer(o->GetClassPrivate(), o, ruta, &v) ? v : nullptr;
    }

    auto valor_enum(const CharType* ruta_enum, const CharType* nombre) -> std::optional<std::int64_t>
    {
        auto e = UObjectGlobals::StaticFindObject<UEnum*>(nullptr, nullptr, ruta_enum);
        if (!e) return std::nullopt;
        StringViewType buscado{nombre};
        for (auto par : e->ForEachName())
        {
            auto n = par.Key.ToString();
            if (n == buscado || (n.size() > buscado.size() && n.ends_with(buscado) && n[n.size() - buscado.size() - 1] == STR(':')))
                return par.Value;
        }
        return std::nullopt;
    }

    auto todos(const CharType* clase) -> std::vector<UObject*>
    {
        std::vector<UObject*> v;
        UObjectGlobals::FindAllOf(clase, v);
        std::erase_if(v, [](UObject* o) { return !o || o->GetName().starts_with(STR("Default__")); });
        return v;
    }

    auto es(UObject* o, const CharType* clase) -> bool
    {
        if (!o) return false;
        StringViewType buscado{clase};
        for (UStruct* c = o->GetClassPrivate(); c; c = c->GetSuperStruct())
            if (c->GetName() == buscado) return true;
        return false;
    }

    auto posicion(UObject* actor) -> std::optional<Vec> { return llamar_vector(actor, STR("K2_GetActorLocation")); }

    auto distancia_m(const Vec& a, const Vec& b) -> double { return (a - b).largo() / 100.0; } // Unreal usa centímetros
} // namespace RoNBlack::Juego
