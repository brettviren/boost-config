# boost-config

The boost-config package provides header-only C++ helpers to use plain C++
`struct` as a source of object schema.  It provides:

- **`Documented<T>`** — attach a compile-time docstring to a schema field.
- **`boost::json` (de)serialization** — convert between `boost::json::value` and
  a schema struct (`boost::json::value_to`) and back (`boost::json::value_from`).
- **`jsonnet_factory<T>()`** — emit a Jsonnet constructor function for the
  schema, with the docstrings carried through as comments.

The boost-config package depends on [Boost](https://www.boost.org/) 1.84 or
later for PFR (compile-time aggregate and field-name reflection), JSON, and Core
(demangle).  Building requires C++20 (or later).

## Describing a schema

A schema is an ordinary aggregate `struct`. A field may be a scalar, a
`std::vector<T>`, or another schema struct. Wrap any field in `Documented<T>`
to attach a docstring; leave it a plain type if no docstring is wanted.

```cpp
#include "boost_config/boost_config.hpp"
using boost_config::Documented;

struct MyConfig {
    Documented<int> x{1, "Docstring for the attribute 'x'..."};
    float           y = 2.0f;   // undocumented field — plain type, no wrapper
};
```

`Documented<T>` is transparent to use:

```cpp
MyConfig cfg;
cfg.x = 5;          // write sugar
cfg.x.value = 5;    // ... or the explicit member
int i = cfg.x;      // read sugar (implicit conversion to T)
auto d = cfg.x.doc; // the docstring (std::string_view)
```

Nested schema structs work the same way; `Documented<Struct>` inherits from the
struct so member access stays transparent:

```cpp
struct MyParams {
    Documented<int> a{1, "doc for a"};
    Documented<int> b{2, "doc for b"};
    Documented<int> c{3, "doc for c"};
};

struct MyStruct {
    Documented<MyParams> myparams{ {1, 2, 3}, "doc for the whole myparams group" };
};

MyStruct s;
s.myparams.a = 10;          // reach the nested field directly
auto grp = s.myparams.doc;  // the group docstring
```

## JSON (de)serialization

Configuration may be provided as a `boost::json::value` and converted to a
struct with `boost::json::value_to`.  A struct may be serialized back with
`boost::json::value_from`:

```cpp
#include <boost/json.hpp>

boost::json::value jv = /* the node's configuration */;
auto cfg = boost::json::value_to<MyConfig>(jv);   // JSON -> struct
boost::json::value out = boost::json::value_from(cfg); // struct -> JSON
```

For `boost::json::value_to`/`value_from` to find the conversions for a struct
declared in your own namespace, opt in once, at namespace scope, right next to
the struct:

```cpp
struct MyConfig { /* ... */ };
BOOST_CONFIG_JSON(MyConfig)
```

The macro emits the `tag_invoke` hooks Boost.JSON looks up by argument-dependent
lookup. **Nested structs reached through a top-level conversion do not need the
macro** — the recursion calls the generic implementation directly. Only the
type(s) you hand to `value_from`/`value_to` yourself need it.

Field names in the JSON are the C++ member names. Nested structs become nested
objects and `std::vector<T>` becomes an array (including vectors of structs).

### Mismatch policy

`value_to<S>` throws `boost_config::config_error` on an **unknown** JSON key
(a key with no matching field) and keeps the struct's default (its member
initializer) for any **missing** key. For other policies call `parse<S>`
directly:

```cpp
using boost_config::parse;
using boost_config::parse_options;

// tolerate unknown keys:
auto a = parse<MyConfig>(jv, {.reject_unknown = false});

// require every field to be present (a missing key throws):
auto b = parse<MyConfig>(jv, {.require_all = true});
```

| option           | default | effect when triggered                         |
|------------------|---------|-----------------------------------------------|
| `reject_unknown` | `true`  | a JSON key with no field → `config_error`     |
| `require_all`    | `false` | a field with no JSON key → `config_error`     |

`value_to<S>` uses the defaults `{reject_unknown = true, require_all = false}`.

### String → scalar coercion

By default a JSON string handed to a numeric field is an error. Languages that
cannot express "a number times a unit" (JSON, YAML, FHiCL) sometimes need to
carry such a value as a string, e.g. `"1.5 * cm"`. The customization point
`config_string_scalar<V>` (`boost_config/scalar_coerce.hpp`) lets a downstream
opt a scalar type into evaluating a string:

```cpp
template <> struct boost_config::config_string_scalar<double> {
    static constexpr bool enabled = true;
    static double parse(std::string_view text);   // string → value
};
```

It is consulted **only** when the JSON node is a string; a JSON number always
takes the ordinary `value_to<V>` path, so enabling it never changes how numeric
literals are read. The primary template leaves coercion disabled, so this is
inert unless a specialization opts in. See the `hep-config` package, which wires
this to `hep::units::parse` for all floating-point types.

## Jsonnet factory

`jsonnet_factory<T>()` returns the contents of a `.libjsonnet` module: a Jsonnet
function that constructs an object matching the schema, with every docstring
carried through as a comment.

```cpp
std::cout << boost_config::jsonnet_factory<MyParams>();
```

```jsonnet
// myparams.libjsonnet
// @brief Construct a MyParams object
// @param a (int) doc for a
// @param b (int) doc for b
// @param c (int) doc for c
function (a=1, b=2, c=3) { a: a, b: b, c: c }
```

Nested struct fields recurse by a naming convention: the nested factory lives in
its own lower-cased module, which is imported and invoked with the nested
defaults.

```jsonnet
// mystruct.libjsonnet
// @brief Construct a MyStruct object
// @param myparams (MyParams) doc for the whole myparams group
local MyParams = import "myparams.libjsonnet";
function (myparams=MyParams(a=1, b=2, c=3)) { myparams: myparams }
```

To emit the whole set of modules for a schema tree, use `jsonnet_factories<T>()`,
which returns a `std::map<std::string, std::string>` of module-name → contents
(for `T` and every nested struct type), ready to write to
`<module>.libjsonnet` files:

```cpp
for (auto const& [mod, text] : boost_config::jsonnet_factories<MyStruct>()) {
    std::ofstream(mod + ".libjsonnet") << text;   // mystruct.libjsonnet, myparams.libjsonnet
}
```

These `.libjsonnet` files are consumed by the suite's Jsonnet engine, which is
the go-jsonnet-backed `libjsonnet` Spack virtual (see the project's
`jsonnet-engine-virtual` note) — the same engine the rest of the configuration
uses. The emitted factories give a node's users a documented, defaulted
constructor for that node's configuration object.

Notes:

- The `@param` line records the field name, type, and default even for
  undocumented fields (no trailing prose in that case).
- Leaf defaults are formatted as Jsonnet literals: `int`/`bool` as-is, floats
  with a decimal point (`2.0`), strings quoted, vectors as `[...]`.
- Type names come from `type_name<T>()` (demangled, namespace-stripped for
  structs); override with a `config_type_name<T>` specialization if needed.
- Nested struct **fields** and the **element type** of a `std::vector`,
  `std::array`, or `std::map` field (when that element is itself a config
  struct) are walked for imports/recursion, so the element's factory is emitted
  and imported (one container level).

## Plugin schema discovery

A struct can be made discoverable from a loaded plugin so a CLI tool can emit
its Jsonnet factories without knowing the C++ type in advance. In **one** `.cpp`
of the plugin:

```cpp
#include "boost_config/discovery.hpp"
BOOST_CONFIG_EXPORT(MyConfig, my_ns::MyConfig)
```

This emits a non-`inline`, default-visibility, C-linkage function
`boost_config_factories__MyConfig()` returning `factories_json<MyConfig>()` — the
`jsonnet_factories<T>()` map serialized as a JSON object `{module: contents}`.
Being non-`inline` and default-visibility guarantees a real, `dlsym`-able
dynamic symbol even when the plugin is built with hidden visibility.

A discovery tool scans a plugin's dynamic symbol table for the prefix
`boost_config_factories__` (via `nm -D`, libelf, or `dl_iterate_phdr`),
`dlsym`s each match, calls it, parses the JSON, and writes the `.libjsonnet`
files. Field reflection stays on Boost.PFR — no member re-listing, and no
Boost.Describe annotations are needed.

### Generating factory files at build time (CMake)

A package that depends on boost_config can generate and install the
`.libjsonnet` factories for its own config schemas with the CMake helper the
boost_config package provides:

```cmake
find_package(boost_config REQUIRED)
# ... define the plugin targets that BOOST_CONFIG_EXPORT their schemas ...
boost_config_add_libjsonnet(
  PACKAGE my_package                 # C++ include-subdir / install name
  ALL                                # build as part of the default target
  PLUGINS my_plugin_a my_plugin_b    # plugin targets exporting schemas
)
```

It runs `boost-config-schemas` against the built plugins, writing
`<build>/my_package/<module>.libjsonnet`, and installs them to
`<prefix>/share/jsonnet/my_package/`. The files are re-derived from the C++
structs on every build, so they never drift and are not committed.

## Build

Part of the `devel/` super-build (auto-discovered — its only dependency, Boost,
is external):

```bash
./umbrella gcc15 config boost-config
./umbrella gcc15 build boost-config
ctest --test-dir builds/envs/gcc15/boost-config
```

Standalone (against a Spack view providing Boost ≥ 1.84), via the bundled
`CMakePresets.json`:

```bash
export CC=$(command -v gcc) CXX=$(command -v g++)
export XEROSERE_VIEW=/path/to/spack/view
cmake --preset default
cmake --build --preset default
ctest --preset default
```

As a dependency of another CMake package:

```cmake
find_package(boost_config CONFIG REQUIRED)
target_link_libraries(my_node PRIVATE boost_config::boost_config)
```
