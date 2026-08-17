#pragma once

// config_string_scalar<V>: a customization point for coercing a JSON *string*
// into a scalar field of type V during deserialization.
//
// boost-config itself knows nothing about units (or any other string-encoded
// value).  But configuration written in languages that cannot express "a number
// times a unit" -- JSON, YAML, FHiCL -- may carry a value as a string, e.g.
// "1.5 * cm", intended for a numeric field.  To let such a string be accepted
// where a scalar field is expected, specialize this trait for the target type:
//
//   template <> struct boost_config::config_string_scalar<double> {
//       static constexpr bool enabled = true;
//       static double parse(std::string_view text);   // string -> value
//   };
//
// The json deserializer (json.hpp) consults this ONLY when the JSON node is a
// string.  A JSON number always takes the ordinary boost::json::value_to<V>
// path, so enabling coercion for a type never changes how numeric literals are
// read -- it only *adds* the ability to also accept a string.
//
// The primary template leaves coercion disabled, so the default behaviour of
// boost-config is unchanged.  A downstream package enables it for the types it
// cares about; see hep-config's hep/units_boost_config.hpp, which enables it for
// floating-point types and routes parse() to hep::units::parse.
//
// ODR note: a translation unit that (de)serializes a struct with a coercible
// field must see the same config_string_scalar specialization as every other
// such TU -- include the enabling header consistently, exactly as one would for
// a std::hash specialization.

namespace boost_config {

template <class V, class Enable = void>
struct config_string_scalar {
    static constexpr bool enabled = false;
};

} // namespace boost_config
