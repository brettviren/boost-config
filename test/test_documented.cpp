// Unit test for Documented<T> (ddm-6zj.2): the two wrapper forms, the read/
// write sugar, the traits, and the uniform as_value()/doc_of() accessors.

#include "boost_config/Documented.hpp"

#include <boost/pfr/core.hpp>

#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

using namespace boost_config;

static int fails = 0;
static void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) ++fails;
}

namespace {

// Flat, heterogeneous: a documented scalar next to a plain field.
struct MyConfig {
    Documented<int> x{1, "Docstring for the attribute 'x'..."};
    float y = 2.0f;
};

// Nested: a group of documented scalars, itself documented as a whole.
struct MyParams {
    Documented<int> a{1, "doc for a"};
    Documented<int> b{2, "doc for b"};
    Documented<int> c{3, "doc for c"};
};

struct MyStruct {
    Documented<MyParams> myparams{{1, 2, 3}, "doc for the whole myparams group"};
};

} // namespace

int main()
{
    // --- traits --------------------------------------------------------------
    static_assert(is_documented_v<Documented<int>>);
    static_assert(is_documented_v<Documented<MyParams>>);
    static_assert(!is_documented_v<int>);
    static_assert(!is_documented_v<float>);
    static_assert(!is_documented_v<std::vector<int>>);
    static_assert(std::is_same_v<field_value_type_t<Documented<int>>, int>);
    static_assert(std::is_same_v<field_value_type_t<Documented<MyParams>>, MyParams>);
    static_assert(std::is_same_v<field_value_type_t<float>, float>);

    // std::vector<T> and std::string use the value-holding primary template.
    static_assert(!std::is_base_of_v<std::vector<int>, Documented<std::vector<int>>>);

    // --- read / write sugar on a scalar --------------------------------------
    {
        MyConfig cfg;
        check(cfg.x.value == 1, "default value via .value");
        check(cfg.x.doc == "Docstring for the attribute 'x'...", "docstring stored");

        int i = cfg.x; // implicit conversion to T const&
        check(i == 1, "read sugar (implicit conversion)");

        cfg.x = 5; // write sugar
        check(cfg.x.value == 5, "write sugar (operator=)");

        cfg.x.value = 7; // explicit member still works
        check(cfg.x == 7, "explicit .value write, read back via conversion");

        check(cfg.y == 2.0f, "plain (undocumented) field");
    }

    // --- transparent member access on the aggregate specialization -----------
    {
        MyStruct s;
        // Documented<MyParams> inherits from MyParams: reach fields directly.
        check(s.myparams.a.value == 1, "nested field a via transparent access");
        check(s.myparams.b == 2, "nested field b via conversion");
        s.myparams.c = 30;
        check(s.myparams.c.value == 30, "write nested field via sugar");
        check(s.myparams.doc == "doc for the whole myparams group", "group docstring");
        // underlying() yields the sliced MyParams base.
        static_assert(std::is_same_v<decltype(s.myparams.underlying()), MyParams&>);
    }

    // --- uniform accessors ---------------------------------------------------
    {
        MyConfig cfg;
        check(as_value(cfg.x) == 1, "as_value on Documented field");
        check(as_value(cfg.y) == 2.0f, "as_value on plain field");
        check(doc_of(cfg.x) == "Docstring for the attribute 'x'...", "doc_of on Documented");
        check(doc_of(cfg.y).empty(), "doc_of on plain field is empty");

        as_value(cfg.x) = 42; // mutable accessor
        check(cfg.x.value == 42, "as_value mutable write");
    }

    // --- PFR reflects structs that contain Documented fields -----------------
    static_assert(boost::pfr::tuple_size_v<MyConfig> == 2);
    static_assert(boost::pfr::tuple_size_v<MyParams> == 3);
    static_assert(boost::pfr::tuple_size_v<MyStruct> == 1);

    return fails ? 1 : 0;
}
