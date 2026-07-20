#pragma once

// Emit Jsonnet source for a function that constructs an object matching a
// config-schema struct, carrying the fields' docstrings through as comments.
//
//   std::cout << boost_config::jsonnet_factory<MyParams>();
//
//   // myparams.libjsonnet
//   // @brief Construct a MyParams object
//   // @param a (int) doc for a
//   // @param b (int) doc for b
//   // @param c (int) doc for c
//   function (a=1, b=2, c=3) { a: a, b: b, c: c }
//
// Nested struct fields recurse by convention: the field's factory lives in its
// own lower-cased module and is imported and invoked with the nested defaults.
//
//   // mystruct.libjsonnet
//   // @brief Construct a MyStruct object
//   // @param myparams (MyParams) doc for the whole myparams group
//   local MyParams = import "myparams.libjsonnet";
//   function (myparams=MyParams(a=1, b=2, c=3)) { myparams: myparams }
//
// jsonnet_factories<T>() returns {module-name -> contents} for T and every
// nested struct type, ready to write out as a directory of .libjsonnet files.
//
// Each returned string is a complete file: lines are '\n'-separated and the
// string ends with a trailing newline.

#include "boost_config/Documented.hpp"
#include "boost_config/type_name.hpp"

#include <boost/pfr/core.hpp>
#include <boost/pfr/core_name.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace boost_config {

template <config_struct S>
std::string jsonnet_default_invocation(S const& s = S{});

// jsonnet_child_struct_t<V>: the config-struct type reachable from a field of
// (unwrapped) type V for the purpose of Jsonnet import/recursion — V itself if
// V is a config struct, the element type of a std::vector/std::array/std::map
// if that element is a config struct, else void.  (One container level; the
// element factory is imported so a caller can construct list/map entries.)
template <class V>
struct jsonnet_child_struct {
    using type = std::conditional_t<is_config_struct_v<V>, V, void>;
};
template <class U, class A>
struct jsonnet_child_struct<std::vector<U, A>> {
    using type = std::conditional_t<is_config_struct_v<U>, U, void>;
};
template <class U, std::size_t N>
struct jsonnet_child_struct<std::array<U, N>> {
    using type = std::conditional_t<is_config_struct_v<U>, U, void>;
};
template <class K, class U, class C, class A>
struct jsonnet_child_struct<std::map<K, U, C, A>> {
    using type = std::conditional_t<is_config_struct_v<U>, U, void>;
};
template <class V>
using jsonnet_child_struct_t = typename jsonnet_child_struct<V>::type;

namespace detail {

inline std::string jsonnet_quote(std::string_view s)
{
    std::string out = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') {
            out += '\\';
        }
        out += c;
    }
    out += '"';
    return out;
}

inline std::string jsonnet_float(double d)
{
    std::ostringstream os;
    os << d; // "2" for 2.0, "3.5" for 3.5 (default 6-sig-digit formatting)
    std::string s = os.str();
    // Jsonnet has no separate int/float literals, but keep a decimal point so a
    // float default reads as one; leave scientific / inf / nan forms alone.
    if (s.find_first_of(".eEni") == std::string::npos) {
        s += ".0";
    }
    return s;
}

inline std::string join(std::vector<std::string> const& parts, std::string_view sep)
{
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) {
            out += sep;
        }
        out += parts[i];
    }
    return out;
}

} // namespace detail

// A Jsonnet literal for a leaf value (scalar, string, or vector).  Struct
// values are routed to jsonnet_field_default -> jsonnet_default_invocation.
template <class V>
std::string jsonnet_literal(V const& v);

// Default expression for a field value: an invocation for nested structs, a
// literal otherwise.
template <class V>
std::string jsonnet_field_default(V const& v)
{
    if constexpr (is_config_struct_v<V>) {
        return jsonnet_default_invocation(v);
    }
    else {
        return jsonnet_literal(v);
    }
}

template <class V>
std::string jsonnet_literal(V const& v)
{
    if constexpr (std::is_same_v<V, bool>) {
        return v ? "true" : "false";
    }
    else if constexpr (std::is_integral_v<V>) {
        return std::to_string(v);
    }
    else if constexpr (std::is_floating_point_v<V>) {
        return detail::jsonnet_float(static_cast<double>(v));
    }
    else if constexpr (std::is_same_v<V, std::string>) {
        return detail::jsonnet_quote(v);
    }
    else if constexpr (is_std_vector_v<V> || is_std_array_v<V>) {
        std::vector<std::string> elems;
        elems.reserve(v.size());
        for (auto const& e : v) {
            elems.push_back(jsonnet_field_default(e));
        }
        return "[" + detail::join(elems, ", ") + "]";
    }
    else if constexpr (is_std_map_v<V>) {
        std::vector<std::string> pairs;
        pairs.reserve(v.size());
        for (auto const& [k, val] : v) {
            pairs.push_back(detail::jsonnet_quote(k) + ": " + jsonnet_field_default(val));
        }
        if (pairs.empty()) {
            return "{}";
        }
        return "{ " + detail::join(pairs, ", ") + " }";
    }
    else {
        static_assert(sizeof(V) == 0, "no Jsonnet literal for this field type");
        return {};
    }
}

// "MyParams(a=1, b=2, c=3)" -- a call to the nested struct's factory with the
// given instance's field values.
template <config_struct S>
std::string jsonnet_default_invocation(S const& s)
{
    constexpr std::size_t N = boost::pfr::tuple_size_v<S>;
    std::vector<std::string> params;
    params.reserve(N);
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (params.push_back(std::string(boost::pfr::get_name<I, S>()) + "=" +
                          jsonnet_field_default(as_value(boost::pfr::get<I>(s)))),
         ...);
    }(std::make_index_sequence<N>{});
    return type_name<S>() + "(" + detail::join(params, ", ") + ")";
}

// The Jsonnet file contents for T's constructor function.
template <config_struct T>
std::string jsonnet_factory()
{
    T t{};
    constexpr std::size_t N = boost::pfr::tuple_size_v<T>;

    std::vector<std::string> param_docs;   // "// @param name (Type) doc"
    std::vector<std::string> params;        // "name=default"
    std::vector<std::string> body_pairs;    // "name: name"
    std::vector<std::pair<std::string, std::string>> imports; // (TypeName, module)

    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (
            [&] {
                using F = std::remove_cvref_t<decltype(boost::pfr::get<I>(t))>;
                using V = field_value_type_t<F>;
                const std::string name(boost::pfr::get_name<I, T>());
                const std::string tn = type_name<V>();
                const std::string_view doc = doc_of(boost::pfr::get<I>(t));

                std::string pd = "// @param " + name + " (" + tn + ")";
                if (!doc.empty()) {
                    pd += " ";
                    pd += doc;
                }
                param_docs.push_back(std::move(pd));

                params.push_back(name + "=" +
                                 jsonnet_field_default(as_value(boost::pfr::get<I>(t))));
                body_pairs.push_back(name + ": " + name);

                using Child = jsonnet_child_struct_t<V>;
                if constexpr (!std::is_void_v<Child>) {
                    imports.emplace_back(type_name<Child>(), jsonnet_module_name<Child>());
                }
            }(),
            ...);
    }(std::make_index_sequence<N>{});

    std::vector<std::string> lines;
    lines.push_back("// " + jsonnet_module_name<T>() + ".libjsonnet");
    lines.push_back("// @brief Construct a " + type_name<T>() + " object");
    for (auto const& pd : param_docs) {
        lines.push_back(pd);
    }
    // De-duplicate imports by module name, preserving first-seen order.
    std::vector<std::string> seen;
    for (auto const& [tn, mod] : imports) {
        if (std::find(seen.begin(), seen.end(), mod) != seen.end()) {
            continue;
        }
        seen.push_back(mod);
        lines.push_back("local " + tn + " = import \"" + mod + ".libjsonnet\";");
    }
    lines.push_back("function (" + detail::join(params, ", ") + ") { " +
                    detail::join(body_pairs, ", ") + " }");

    std::string out;
    for (auto const& l : lines) {
        out += l;
        out += '\n';
    }
    return out;
}

namespace detail {
template <config_struct T>
void collect_factories(std::map<std::string, std::string>& out)
{
    const std::string mod = jsonnet_module_name<T>();
    if (out.count(mod)) {
        return; // already emitted (dedup + recursion guard)
    }
    out.emplace(mod, jsonnet_factory<T>());

    T t{};
    constexpr std::size_t N = boost::pfr::tuple_size_v<T>;
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (
            [&] {
                using F = std::remove_cvref_t<decltype(boost::pfr::get<I>(t))>;
                using V = field_value_type_t<F>;
                using Child = jsonnet_child_struct_t<V>;
                if constexpr (!std::is_void_v<Child>) {
                    collect_factories<Child>(out);
                }
            }(),
            ...);
    }(std::make_index_sequence<N>{});
}
} // namespace detail

// {module-name -> file contents} for T and every nested struct type.
template <config_struct T>
std::map<std::string, std::string> jsonnet_factories()
{
    std::map<std::string, std::string> out;
    detail::collect_factories<T>(out);
    return out;
}

} // namespace boost_config
