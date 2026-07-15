// Unit test for the classification traits and type-name utilities (ddm-6zj.3).

#include "boost_config/type_name.hpp"
#include "boost_config/Documented.hpp"

#include <array>
#include <iostream>
#include <string>
#include <vector>

using namespace boost_config;

static int fails = 0;
static void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) ++fails;
}

namespace {

struct MyParams {
    Documented<int> a{1, "doc for a"};
    Documented<int> b{2, "doc for b"};
    Documented<int> c{3, "doc for c"};
};

// A type whose emitted name we override via the customization point.
struct WeirdlyNamed {
    int q = 0;
};

} // namespace

namespace boost_config {
template <>
struct config_type_name<WeirdlyNamed> {
    static std::string get() { return "Nice"; }
};
} // namespace boost_config

int main()
{
    // --- is_config_struct ----------------------------------------------------
    static_assert(is_config_struct_v<MyParams>);
    static_assert(!is_config_struct_v<int>);
    static_assert(!is_config_struct_v<float>);
    static_assert(!is_config_struct_v<std::vector<int>>);
    static_assert(!is_config_struct_v<std::array<int, 3>>);
    static_assert(!is_config_struct_v<Documented<int>>);
    static_assert(!is_config_struct_v<Documented<MyParams>>);
    static_assert(config_struct<MyParams>);

    // --- scalar / sequence names --------------------------------------------
    check(type_name<bool>() == "bool", "type_name bool");
    check(type_name<int>() == "int", "type_name int");
    check(type_name<float>() == "float", "type_name float");
    check(type_name<double>() == "double", "type_name double");
    check(type_name<std::string>() == "string", "type_name string");
    check(type_name<std::vector<int>>() == "array", "type_name vector");
    check(type_name<std::array<double, 4>>() == "array", "type_name std::array");

    // --- struct name via demangle (namespace stripped) -----------------------
    check(type_name<MyParams>() == "MyParams", "type_name struct demangled");
    check(jsonnet_module_name<MyParams>() == "myparams", "module name lowercased");

    // --- customization point -------------------------------------------------
    check(type_name<WeirdlyNamed>() == "Nice", "config_type_name override");
    check(jsonnet_module_name<WeirdlyNamed>() == "nice", "module name of override");

    return fails ? 1 : 0;
}
