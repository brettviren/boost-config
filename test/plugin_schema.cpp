// A tiny "plugin" translation unit that advertises a config schema via
// BOOST_CONFIG_EXPORT.  Built as a shared library and dlopen()ed by
// test_discovery.

#include "boost_config/boost_config.hpp"

namespace demo {

struct Inner {
    boost_config::Documented<int> a{1, "doc for a"};
    boost_config::Documented<int> b{2, "doc for b"};
};

struct PluginConfig {
    boost_config::Documented<Inner> inner{{1, 2}, "the inner group"};
    boost_config::Documented<int> top{3, "a top scalar"};
};

BOOST_CONFIG_JSON(PluginConfig)

} // namespace demo

BOOST_CONFIG_EXPORT(PluginConfig, demo::PluginConfig)
