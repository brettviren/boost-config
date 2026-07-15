# boost-config

Header-only C++ helpers that let a Phlex node author describe the node's
user-configuration schema as a plain C++ `struct` and get, for free:

- **`Documented<T>`** — attach a compile-time docstring to a schema field.
- **`boost::json` (de)serialization** — turn the `boost::json::value` a node
  receives into the schema struct (`value_to`) and back (`value_from`).
- **`jsonnet_factory<T>()`** — emit a Jsonnet constructor function for the
  schema, with the docstrings carried through as comments.

It is built entirely on [Boost](https://www.boost.org/): PFR (compile-time
aggregate and field-name reflection), JSON, and Core (demangle). Boost ≥ 1.84
is required for `boost::pfr` field-name reflection; the xerosere `gcc15`
environment ships Boost 1.90.

> Full usage documentation is added by task `ddm-6zj.6`.

## Build

Part of the `devel/` super-build (auto-discovered — its only dependency, Boost,
is external):

```bash
./umbrella gcc15 config boost-config
./umbrella gcc15 build boost-config
```
