#pragma once

// Plugin schema discovery.
//
// A CLI tool can dlopen() a plugin shared library and enumerate the config
// schemas it advertises, without knowing their C++ names in advance:
//
//   1. Each config struct S that should be discoverable is exported with
//        BOOST_CONFIG_EXPORT(SomeSuffix, my_ns::S)
//      placed in exactly one .cpp of the plugin.  This emits a C-linkage,
//      default-visibility function named
//        boost_config_factories__SomeSuffix
//      returning factories_json<S>() (see below) as a NUL-terminated string.
//
//   2. The tool scans the library's dynamic symbol table (e.g. `nm -D`,
//      libelf, or dl_iterate_phdr) for symbols with the prefix
//        boost_config_factories__
//      dlsym()s each, calls it, and parses the returned JSON.
//
// The function is intentionally NOT inline: it must produce one real, exported
// dynamic symbol per plugin (an inline/header definition would get vague
// linkage and might be hidden or elided, defeating dlsym).  Hence the macro
// belongs in a single translation unit.

#include "boost_config/jsonnet.hpp"
#include "boost_config/type_name.hpp"

#include <boost/json.hpp>

#include <string>

namespace boost_config {

// jsonnet_factories<T>() serialized as a JSON object { module-name: contents },
// suitable for returning across a C boundary and re-parsing in a tool.
template <config_struct T>
std::string factories_json()
{
    boost::json::object o;
    for (auto const& [mod, text] : jsonnet_factories<T>()) {
        o[mod] = text;
    }
    return boost::json::serialize(o);
}

} // namespace boost_config

// Portable default-visibility marker for the exported C function.
#if defined(_WIN32)
#  define BOOST_CONFIG_EXPORT_API __declspec(dllexport)
#else
#  define BOOST_CONFIG_EXPORT_API __attribute__((visibility("default")))
#endif

// The dynamic-symbol prefix a discovery tool scans for.
#define BOOST_CONFIG_EXPORT_PREFIX boost_config_factories__

// Emit a discoverable C-linkage factory function for config struct S.
// `suffix` is the (unqualified) token appended to BOOST_CONFIG_EXPORT_PREFIX to
// form the symbol name; S (the rest of the arguments) is the possibly-qualified
// type.  Place in exactly one .cpp.
// Two-level paste so BOOST_CONFIG_EXPORT_PREFIX is expanded before ## joins it.
#define BOOST_CONFIG_EXPORT_CAT2_(a, b) a##b
#define BOOST_CONFIG_EXPORT_CAT_(a, b) BOOST_CONFIG_EXPORT_CAT2_(a, b)
#define BOOST_CONFIG_EXPORT_SYM_(suffix) BOOST_CONFIG_EXPORT_CAT_(BOOST_CONFIG_EXPORT_PREFIX, suffix)

#define BOOST_CONFIG_EXPORT(suffix, ...)                                      \
    extern "C" BOOST_CONFIG_EXPORT_API const char* BOOST_CONFIG_EXPORT_SYM_(  \
        suffix)()                                                             \
    {                                                                         \
        static const std::string s = ::boost_config::factories_json<__VA_ARGS__>(); \
        return s.c_str();                                                     \
    }
