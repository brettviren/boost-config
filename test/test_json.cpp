// Unit test for boost::json (de)serialization of Documented config structs
// (ddm-6zj.4): round-trips (flat/nested, homogeneous/heterogeneous, vectors)
// and the two mismatch policies (unknown key, missing required key).

#include "boost_config/json.hpp"
#include "boost_config/Documented.hpp"

#include <boost/json.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace json = boost::json;
using namespace boost_config;

static int fails = 0;
static void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) ++fails;
}

namespace cfg {

// flat, homogeneous: every field is Documented
struct MyParams {
    Documented<int> a{1, "doc for a"};
    Documented<int> b{2, "doc for b"};
    Documented<int> c{3, "doc for c"};
};

// flat, heterogeneous: documented scalar next to a plain field
struct MyConfig {
    Documented<int> x{1, "docstring for x"};
    float y = 2.0f;
};

// nested
struct MyStruct {
    Documented<MyParams> myparams{{1, 2, 3}, "doc for the whole myparams group"};
    Documented<int> extra{7, "a sibling scalar"};
};

// vectors, incl. vector-of-struct
struct Item {
    Documented<int> id{0, "id"};
    std::string name;
};
struct WithVec {
    std::vector<int> nums;
    Documented<std::vector<Item>> items{{}, "list of items"};
};

BOOST_CONFIG_JSON(MyParams)
BOOST_CONFIG_JSON(MyConfig)
BOOST_CONFIG_JSON(MyStruct)
BOOST_CONFIG_JSON(WithVec)

} // namespace cfg

int main()
{
    using namespace cfg;

    // --- flat homogeneous: exact JSON + round-trip ---------------------------
    {
        MyParams p;
        json::value jv = json::value_from(p);
        check(jv == json::parse(R"({"a":1,"b":2,"c":3})"), "MyParams -> exact json");

        MyParams p2 = json::value_to<MyParams>(json::parse(R"({"a":10,"b":20,"c":30})"));
        check(p2.a == 10 && p2.b == 20 && p2.c == 30, "MyParams <- json");

        MyParams p3 = json::value_to<MyParams>(json::value_from(p2));
        check(json::value_from(p3) == json::value_from(p2), "MyParams round-trip");
    }

    // --- flat heterogeneous --------------------------------------------------
    {
        MyConfig c;
        c.x = 5;
        c.y = 3.5f;
        json::value jv = json::value_from(c);
        check(jv == json::parse(R"({"x":5,"y":3.5})"), "MyConfig -> exact json");

        MyConfig c2 = json::value_to<MyConfig>(jv);
        check(c2.x == 5 && c2.y == 3.5f, "MyConfig round-trip");
    }

    // --- nested --------------------------------------------------------------
    {
        MyStruct s;
        json::value jv = json::value_from(s);
        check(jv == json::parse(R"({"myparams":{"a":1,"b":2,"c":3},"extra":7})"),
              "MyStruct -> nested json");

        MyStruct s2 = json::value_to<MyStruct>(
            json::parse(R"({"myparams":{"a":4,"b":5,"c":6},"extra":9})"));
        check(s2.myparams.a == 4 && s2.myparams.c == 6 && s2.extra == 9,
              "MyStruct <- nested json");
    }

    // --- vectors (scalar + struct elements) ----------------------------------
    {
        WithVec w;
        w.nums = {1, 2, 3};
        std::vector<Item> items;
        Item i0;
        i0.id = 42;
        i0.name = "answer";
        items.push_back(i0);
        w.items = items;

        json::value jv = json::value_from(w);
        check(jv == json::parse(R"({"nums":[1,2,3],"items":[{"id":42,"name":"answer"}]})"),
              "WithVec -> json (vector of struct)");

        WithVec w2 = json::value_to<WithVec>(jv);
        const std::vector<Item>& got = w2.items;
        check(w2.nums.size() == 3 && got.size() == 1 && got[0].id == 42 &&
                  got[0].name == "answer",
              "WithVec round-trip");
    }

    // --- mismatch: unknown key rejected --------------------------------------
    {
        bool threw = false;
        try {
            (void)json::value_to<MyParams>(json::parse(R"({"a":1,"b":2,"c":3,"d":4})"));
        }
        catch (const config_error&) {
            threw = true;
        }
        check(threw, "unknown key -> value_to throws");
    }

    // --- mismatch: missing required key --------------------------------------
    {
        json::value jv = json::parse(R"({"a":1,"b":2})"); // c missing

        bool threw = false;
        try {
            (void)parse<MyParams>(jv, {.require_all = true});
        }
        catch (const config_error&) {
            threw = true;
        }
        check(threw, "missing key + require_all -> throws");

        // With require_all=false the struct default is kept for the missing field.
        MyParams p = parse<MyParams>(jv, {.reject_unknown = true, .require_all = false});
        check(p.a == 1 && p.b == 2 && p.c == 3, "missing key -> default kept");
    }

    return fails ? 1 : 0;
}
