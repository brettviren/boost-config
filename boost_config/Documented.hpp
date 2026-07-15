#pragma once

// Documented<T>: a schema-field wrapper that carries a compile-time docstring
// alongside a value, while staying transparent to use.
//
//   struct MyConfig {
//       Documented<int> x{1, "docstring for x"};   // documented field
//       float           y = 2.0f;                   // plain field, no wrapper
//   };
//   MyConfig cfg;
//   cfg.x = 5;          // write sugar (operator=)
//   cfg.x.value = 5;    // ... or the explicit member
//   int i = cfg.x;      // read sugar (implicit conversion to T)
//
// Two forms exist, chosen automatically by T:
//   - the primary template stores the value in a `.value` member (scalars,
//     std::vector<T>, std::string, and any other non-aggregate T);
//   - a specialization for aggregate structs inherits from T so that nested
//     member access stays transparent (cfg.group.field, not cfg.group.value.field).
//
// Both forms expose a `.doc` and a uniform `underlying()` accessor; the free
// helpers as_value()/doc_of() below give uniform access to *any* struct field,
// whether or not it is wrapped, and are what the json/jsonnet layers use.

#include <string_view>
#include <type_traits>
#include <utility>

namespace boost_config {

// Trait: is F some Documented<...> specialization?  Declared before the class
// so the class templates can refer to a stable name; defined via a partial
// specialization once Documented is known.
template <class F>
struct is_documented : std::false_type {};

// Primary template: value-holding wrapper.  Used for scalars, std::vector<T>,
// std::string, and any other non-aggregate T.
template <class T, class Enable = void>
struct Documented {
    using value_type = T;

    T value;
    std::string_view doc;

    constexpr Documented(T v, std::string_view d = {})
        : value(std::move(v)), doc(d)
    {}

    // read sugar: a Documented<T> is usable wherever a T const& is expected.
    constexpr operator T const&() const noexcept { return value; }

    // write sugar: cfg.x = 5;  (in addition to cfg.x.value = 5;)
    constexpr Documented& operator=(T v)
    {
        value = std::move(v);
        return *this;
    }

    constexpr T const& underlying() const noexcept { return value; }
    constexpr T& underlying() noexcept { return value; }
};

// Specialization for aggregate structs (nested config groups): inherit from T
// so member access is transparent.  is_array_v is excluded because one cannot
// inherit from an array type (std::array, being a class aggregate, still works).
template <class T>
struct Documented<T, std::enable_if_t<std::is_aggregate_v<T> && !std::is_array_v<T>>>
    : T {
    using value_type = T;

    std::string_view doc;

    constexpr Documented(T v, std::string_view d = {})
        : T(std::move(v)), doc(d)
    {}

    // The underlying T is reached by slicing to the base subobject.
    constexpr T const& underlying() const noexcept { return static_cast<T const&>(*this); }
    constexpr T& underlying() noexcept { return static_cast<T&>(*this); }
};

template <class T, class E>
struct is_documented<Documented<T, E>> : std::true_type {};

template <class F>
inline constexpr bool is_documented_v = is_documented<F>::value;

// field_value_type_t<F>: the underlying value type of a struct field F,
// unwrapping Documented<T> to T and leaving a plain field type as-is.
template <class F>
struct field_value_type {
    using type = F;
};
template <class T, class E>
struct field_value_type<Documented<T, E>> {
    using type = T;
};
template <class F>
using field_value_type_t = typename field_value_type<F>::type;

// Uniform field access, independent of whether the field is wrapped.
//   as_value(field) -> reference to the underlying value (const or mutable)
//   doc_of(field)   -> the field's docstring ({} for a plain, unwrapped field)
template <class F>
constexpr decltype(auto) as_value(F& f) noexcept
{
    if constexpr (is_documented_v<F>) {
        return f.underlying();
    }
    else {
        return (f);
    }
}
template <class F>
constexpr decltype(auto) as_value(F const& f) noexcept
{
    if constexpr (is_documented_v<F>) {
        return f.underlying();
    }
    else {
        return (f);
    }
}

template <class F>
constexpr std::string_view doc_of(F const& f) noexcept
{
    if constexpr (is_documented_v<F>) {
        return f.doc;
    }
    else {
        return {};
    }
}

} // namespace boost_config
