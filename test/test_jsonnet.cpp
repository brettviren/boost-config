// Unit test for the Jsonnet factory emitter (ddm-6zj.5): byte-exact match of
// the two documented goldens, the recursive multi-file map, and leaf-value
// literal formatting.

#include "boost_config/jsonnet.hpp"
#include "boost_config/Documented.hpp"

#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "boost_config/type_name.hpp"

using namespace boost_config;

static int fails = 0;
static void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) ++fails;
}
static void check_eq(const std::string& got, const std::string& want, const std::string& what)
{
    const bool ok = got == want;
    std::cout << (ok ? "ok   " : "FAIL ") << what << "\n";
    if (!ok) {
        std::cout << "--- got ----\n" << got << "--- want ---\n" << want << "------------\n";
        ++fails;
    }
}

namespace jf {

struct MyParams {
    Documented<int> a{1, "doc for a"};
    Documented<int> b{2, "doc for b"};
    Documented<int> c{3, "doc for c"};
};

struct MyStruct {
    Documented<MyParams> myparams{{1, 2, 3}, "doc for the whole myparams group"};
};

// exercises float/bool/string/vector literals and an undocumented field
struct Mixed {
    Documented<double> f{2.0, "a float"};
    Documented<bool> flag{true, "a flag"};
    Documented<std::string> name{"hi", "a name"};
    Documented<std::vector<int>> nums{{1, 2, 3}, "some numbers"};
    int plain = 5; // undocumented -> no prose in @param
};

} // namespace jf

int main()
{
    using namespace jf;

    const std::string want_params =
        "// myparams.libjsonnet\n"
        "// @brief Construct a MyParams object\n"
        "// @param a (int) doc for a\n"
        "// @param b (int) doc for b\n"
        "// @param c (int) doc for c\n"
        "function (a=1, b=2, c=3) { a: a, b: b, c: c }\n";
    check_eq(jsonnet_factory<MyParams>(), want_params, "MyParams golden");

    const std::string want_struct =
        "// mystruct.libjsonnet\n"
        "// @brief Construct a MyStruct object\n"
        "// @param myparams (MyParams) doc for the whole myparams group\n"
        "local MyParams = import \"myparams.libjsonnet\";\n"
        "function (myparams=MyParams(a=1, b=2, c=3)) { myparams: myparams }\n";
    check_eq(jsonnet_factory<MyStruct>(), want_struct, "MyStruct golden");

    // Recursive multi-file map: MyStruct + its nested MyParams.
    {
        std::map<std::string, std::string> facs = jsonnet_factories<MyStruct>();
        check(facs.size() == 2, "factories<MyStruct> has 2 modules");
        check(facs.count("mystruct") == 1 && facs.count("myparams") == 1,
              "factories keyed by module name");
        check_eq(facs["myparams"], want_params, "nested myparams contents");
        check_eq(facs["mystruct"], want_struct, "mystruct contents");
    }

    // Leaf-value literals + undocumented field (no trailing prose).
    {
        const std::string want_mixed =
            "// mixed.libjsonnet\n"
            "// @brief Construct a Mixed object\n"
            "// @param f (double) a float\n"
            "// @param flag (bool) a flag\n"
            "// @param name (string) a name\n"
            "// @param nums (array) some numbers\n"
            "// @param plain (int)\n"
            "function (f=2.0, flag=true, name=\"hi\", nums=[1, 2, 3], plain=5)"
            " { f: f, flag: flag, name: name, nums: nums, plain: plain }\n";
        check_eq(jsonnet_factory<Mixed>(), want_mixed, "Mixed literals golden");
    }

    // std::map<string,string> -> jsonnet object literal + "object" type name.
    {
        check(type_name<std::map<std::string, std::string>>() == "object",
              "map type_name is object");

        struct WithMap {
            Documented<std::map<std::string, std::string>> tla{
                std::map<std::string, std::string>{{"a", "1"}}, "the tlas"};
            std::map<std::string, std::string> empty;
        };
        const std::string got = jsonnet_factory<WithMap>();
        check(got.find("tla={ \"a\": \"1\" }") != std::string::npos, "map literal emitted");
        check(got.find("empty={}") != std::string::npos, "empty map literal");
        check(got.find("// @param tla (object) the tlas") != std::string::npos,
              "map @param type is object");
    }

    // vector<Struct> field: the element type's factory is emitted and imported.
    {
        struct Leaf {
            Documented<int> v{1, "v"};
        };
        struct Holder {
            Documented<std::vector<Leaf>> items{{}, "leaves"};
        };
        auto facs = jsonnet_factories<Holder>();
        check(facs.count("holder") == 1 && facs.count("leaf") == 1,
              "vector<Struct> element factory emitted");
        check(jsonnet_factory<Holder>().find("local Leaf = import \"leaf.libjsonnet\";") !=
                  std::string::npos,
              "vector<Struct> element imported");
    }

    return fails ? 1 : 0;
}
