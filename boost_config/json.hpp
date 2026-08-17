#pragma once

// boost::json (de)serialization of config-schema structs.
//
// Given a config struct S (an aggregate, optionally with Documented<T> fields),
// this turns it to/from a boost::json::value:
//
//   MyConfig cfg = ...;
//   boost::json::value jv = boost::json::value_from(cfg);   // struct -> json
//   MyConfig back = boost::json::value_to<MyConfig>(jv);    // json -> struct
//
// Field names are the C++ member names (via boost::pfr::get_name); Documented
// wrappers are transparent (the value is (de)serialized, the docstring ignored).
// Nested config structs and std::vector<T> recurse.
//
// To make boost::json::value_from / value_to find these conversions for a
// struct declared in your own namespace, opt in next to the struct with:
//
//   struct MyConfig { ... };
//   BOOST_CONFIG_JSON(MyConfig)
//
// (Argument-dependent lookup only finds tag_invoke in the struct's namespace,
// not in boost_config; the macro emits thin delegators there.  Nested structs
// reached through a top-level conversion do NOT need the macro -- the recursion
// calls the generic implementation directly.)
//
// Mismatch policy is set by parse_options:
//   reject_unknown (default true) : a JSON key with no matching field throws.
//   require_all    (default false): a field with no JSON key throws; otherwise
//                                   the struct's default (member initializer)
//                                   is kept.
// value_to<S> uses the defaults {reject_unknown=true, require_all=false}; call
// parse<S>(jv, opts) directly for other policies.

#include "boost_config/Documented.hpp"
#include "boost_config/scalar_coerce.hpp"
#include "boost_config/type_name.hpp"

#include <boost/json.hpp>
#include <boost/pfr/core.hpp>
#include <boost/pfr/core_name.hpp>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace boost_config {

// Thrown on a schema/JSON mismatch (unknown or missing required key).
struct config_error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct parse_options {
    bool reject_unknown = true;
    bool require_all = false;
};

// Forward declarations: struct (de)serialization and per-value dispatch are
// mutually recursive (a struct field may itself be a struct or a vector).
template <config_struct S>
boost::json::value to_json_value(S const& s);
template <config_struct S>
void assign_from_json(S& s, boost::json::value const& jv, parse_options opts = {});

// --- per-value dispatch: struct -> recurse, vector -> array, else scalar ----

template <class V>
boost::json::value serialize_value(V const& v)
{
    if constexpr (is_config_struct_v<V>) {
        return to_json_value(v);
    }
    else if constexpr (is_std_vector_v<V>) {
        boost::json::array arr;
        arr.reserve(v.size());
        for (auto const& e : v) {
            arr.push_back(serialize_value(e));
        }
        return arr;
    }
    else {
        return boost::json::value_from(v);
    }
}

template <class V>
void deserialize_value(V& out, boost::json::value const& jv, parse_options opts)
{
    if constexpr (is_config_struct_v<V>) {
        assign_from_json(out, jv, opts);
    }
    else if constexpr (is_std_vector_v<V>) {
        boost::json::array const& arr = jv.as_array();
        out.clear();
        out.reserve(arr.size());
        for (auto const& e : arr) {
            typename V::value_type tmp{};
            deserialize_value(tmp, e, opts);
            out.push_back(std::move(tmp));
        }
    }
    else {
        // A string targeting a scalar type that opted into coercion (see
        // config_string_scalar / scalar_coerce.hpp) is evaluated by the
        // type's parse(); a JSON number keeps the ordinary value_to path.
        if constexpr (config_string_scalar<V>::enabled) {
            if (jv.is_string()) {
                out = config_string_scalar<V>::parse(std::string_view(jv.as_string()));
                return;
            }
        }
        out = boost::json::value_to<V>(jv);
    }
}

// --- struct <-> json --------------------------------------------------------

template <config_struct S>
boost::json::value to_json_value(S const& s)
{
    boost::json::object obj;
    constexpr std::size_t N = boost::pfr::tuple_size_v<S>;
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (obj.emplace(boost::pfr::get_name<I, S>(), serialize_value(as_value(boost::pfr::get<I>(s)))),
         ...);
    }(std::make_index_sequence<N>{});
    return obj;
}

namespace detail {

template <config_struct S>
bool is_known_field(std::string_view key)
{
    constexpr std::size_t N = boost::pfr::tuple_size_v<S>;
    return [&]<std::size_t... I>(std::index_sequence<I...>) {
        return ((key == boost::pfr::get_name<I, S>()) || ...);
    }(std::make_index_sequence<N>{});
}

template <std::size_t I, config_struct S>
void assign_field(S& s, boost::json::object const& obj, parse_options opts)
{
    constexpr std::string_view name = boost::pfr::get_name<I, S>();
    auto const it = obj.find(name);
    if (it == obj.end()) {
        if (opts.require_all) {
            throw config_error("missing required config field '" + std::string(name) + "'");
        }
        return; // keep the struct's default
    }
    deserialize_value(as_value(boost::pfr::get<I>(s)), it->value(), opts);
}

} // namespace detail

template <config_struct S>
void assign_from_json(S& s, boost::json::value const& jv, parse_options opts)
{
    boost::json::object const& obj = jv.as_object();

    constexpr std::size_t N = boost::pfr::tuple_size_v<S>;
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (detail::assign_field<I>(s, obj, opts), ...);
    }(std::make_index_sequence<N>{});

    if (opts.reject_unknown) {
        for (auto const& kv : obj) {
            if (!detail::is_known_field<S>(kv.key())) {
                throw config_error("unknown config field '" + std::string(kv.key()) + "'");
            }
        }
    }
}

// Public entry point: build an S from JSON under the given policy.
template <config_struct S>
S parse(boost::json::value const& jv, parse_options opts = {})
{
    S s{};
    assign_from_json(s, jv, opts);
    return s;
}

} // namespace boost_config

// Emit boost::json tag_invoke delegators for S in the *current* namespace so
// ADL finds them from boost::json::value_from / value_to.  Place at namespace
// scope next to the struct definition.
#define BOOST_CONFIG_JSON(S)                                                                   \
    inline void tag_invoke(::boost::json::value_from_tag, ::boost::json::value& jv, S const& s) \
    {                                                                                          \
        jv = ::boost_config::to_json_value(s);                                                 \
    }                                                                                          \
    inline S tag_invoke(::boost::json::value_to_tag<S>, ::boost::json::value const& jv)         \
    {                                                                                          \
        return ::boost_config::parse<S>(jv);                                                   \
    }
