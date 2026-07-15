#pragma once

// Type classification and human-readable type names.
//
//   - is_config_struct<S> : S is a reflectable schema struct (a nested config
//     group), as opposed to a scalar, a std::vector, a std::array, or a
//     Documented wrapper.  Used to steer the json/jsonnet layers between
//     "recurse into a nested object" and "emit a leaf value".
//   - type_name<T>()      : the name used in Jsonnet "@param name (Type)"
//     comments -- "int", "array", "MyParams", ...  A runtime std::string.
//   - jsonnet_module_name<T>() : the lower-cased type name used as a Jsonnet
//     module file stem / import (MyParams -> "myparams").
//
// type_name is customizable: specialize config_type_name<T> to override the
// emitted name of a type (e.g. when the demangled name is unwieldy).

#include "boost_config/Documented.hpp"

#include <boost/core/demangle.hpp>

#include <array>
#include <cctype>
#include <map>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <vector>

namespace boost_config {

// --- classification traits --------------------------------------------------

template <class>
struct is_std_vector : std::false_type {};
template <class T, class A>
struct is_std_vector<std::vector<T, A>> : std::true_type {};
template <class T>
inline constexpr bool is_std_vector_v = is_std_vector<T>::value;

template <class>
struct is_std_array : std::false_type {};
template <class T, std::size_t N>
struct is_std_array<std::array<T, N>> : std::true_type {};
template <class T>
inline constexpr bool is_std_array_v = is_std_array<T>::value;

// A std::map<std::string, V> models a JSON object with dynamic keys.
template <class>
struct is_std_map : std::false_type {};
template <class K, class V, class C, class A>
struct is_std_map<std::map<K, V, C, A>> : std::true_type {};
template <class T>
inline constexpr bool is_std_map_v = is_std_map<T>::value;

// A config struct is an aggregate that is not itself a sequence, a raw array,
// or a Documented wrapper -- i.e. something boost::pfr should decompose into
// named fields and the json/jsonnet layers should treat as a nested object.
template <class S>
inline constexpr bool is_config_struct_v =
    std::is_aggregate_v<S> && !is_documented_v<S> && !is_std_vector_v<S> &&
    !is_std_array_v<S> && !std::is_array_v<S>;

template <class S>
concept config_struct = is_config_struct_v<S>;

// --- type names -------------------------------------------------------------

namespace detail {
inline std::string strip_namespace(std::string s)
{
    const auto pos = s.rfind("::");
    if (pos != std::string::npos) {
        s = s.substr(pos + 2);
    }
    return s;
}
} // namespace detail

// Customization point.  The primary template demangles typeid(T) and strips
// any namespace qualifier ((anonymous namespace)::MyParams -> MyParams).
// Specialize for a type to override.
template <class T, class Enable = void>
struct config_type_name {
    static std::string get() { return detail::strip_namespace(boost::core::demangle(typeid(T).name())); }
};

template <>
struct config_type_name<bool> {
    static std::string get() { return "bool"; }
};
template <>
struct config_type_name<int> {
    static std::string get() { return "int"; }
};
template <>
struct config_type_name<unsigned> {
    static std::string get() { return "unsigned"; }
};
template <>
struct config_type_name<long> {
    static std::string get() { return "long"; }
};
template <>
struct config_type_name<std::size_t> {
    static std::string get() { return "size_t"; }
};
template <>
struct config_type_name<float> {
    static std::string get() { return "float"; }
};
template <>
struct config_type_name<double> {
    static std::string get() { return "double"; }
};
template <>
struct config_type_name<std::string> {
    static std::string get() { return "string"; }
};
template <class T, class A>
struct config_type_name<std::vector<T, A>> {
    static std::string get() { return "array"; }
};
template <class T, std::size_t N>
struct config_type_name<std::array<T, N>> {
    static std::string get() { return "array"; }
};
template <class K, class V, class C, class A>
struct config_type_name<std::map<K, V, C, A>> {
    static std::string get() { return "object"; }
};

template <class T>
std::string type_name()
{
    return config_type_name<T>::get();
}

// Lower-cased type name: the Jsonnet module file stem and import identifier
// stem for T (MyParams -> "myparams").
template <class T>
std::string jsonnet_module_name()
{
    std::string s = type_name<T>();
    for (auto& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

} // namespace boost_config
