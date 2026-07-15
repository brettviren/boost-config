// Unit test for schema discovery (ddm-vvc.1): factories_json<T>() content, and
// the full dlopen -> dlsym(prefixed symbol) -> call -> parse path against the
// plugin_schema shared library.

#include "boost_config/boost_config.hpp"

#include <boost/json.hpp>

#include <dlfcn.h>

#include <iostream>
#include <string>

namespace json = boost::json;

static int fails = 0;
static void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) ++fails;
}

namespace demo {
struct Inner {
    boost_config::Documented<int> a{1, "doc for a"};
    boost_config::Documented<int> b{2, "doc for b"};
};
struct PluginConfig {
    boost_config::Documented<Inner> inner{{1, 2}, "the inner group"};
    boost_config::Documented<int> top{3, "a top scalar"};
};
} // namespace demo

int main()
{
    // --- factories_json directly --------------------------------------------
    {
        std::string s = boost_config::factories_json<demo::PluginConfig>();
        json::value jv = json::parse(s);
        const json::object& o = jv.as_object();
        check(o.contains("pluginconfig") && o.contains("inner"),
              "factories_json has both modules");
        check(o.at("pluginconfig").as_string().find("local Inner = import \"inner.libjsonnet\";") !=
                  std::string::npos,
              "pluginconfig imports inner");
    }

    // --- dlopen / dlsym the prefixed symbol ----------------------------------
#ifdef TEST_PLUGIN_PATH
    {
        void* h = dlopen(TEST_PLUGIN_PATH, RTLD_NOW | RTLD_LOCAL);
        check(h != nullptr, std::string("dlopen: ") + (h ? "ok" : dlerror()));
        if (h) {
            using fn_t = const char* (*)();
            auto fn = reinterpret_cast<fn_t>(dlsym(h, "boost_config_factories__PluginConfig"));
            check(fn != nullptr, "dlsym boost_config_factories__PluginConfig");
            if (fn) {
                json::value jv = json::parse(fn());
                const json::object& o = jv.as_object();
                check(o.contains("pluginconfig") && o.contains("inner"),
                      "exported symbol returns both modules");
            }
            dlclose(h);
        }
    }
#else
    check(false, "TEST_PLUGIN_PATH not defined");
#endif

    return fails ? 1 : 0;
}
