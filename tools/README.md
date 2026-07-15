# boost-config tools

## `boost-config-schemas`

Discover the config schemas a plugin advertises (via `BOOST_CONFIG_EXPORT`) and
emit their Jsonnet factory functions.

It scans a shared library's dynamic symbol table for the
`boost_config_factories__` prefix, `dlopen`s the library, calls each exported
factory, and prints or writes the `.libjsonnet` modules (one per config struct,
including nested struct types).

```bash
# list the schemas a plugin advertises
boost-config-schemas -l libwcp_frame_filter.so

# print the Jsonnet factories to stdout
boost-config-schemas libwcp_frame_filter.so

# scan a directory of plugins and write <module>.libjsonnet files
boost-config-schemas -o ./schema /path/to/plugins/
```

Because it `dlopen`s the plugin, the plugin's own shared-library dependencies
must be resolvable at run time — set `LD_LIBRARY_PATH` the same way you would to
run the host application that loads the plugin.

Single-file script: it runs under `uv` (the `#!/usr/bin/env -S uv run --script`
shebang, PEP 723 metadata) or as a plain Python 3.10+ script. Its only external
dependency is `nm` (binutils) for the symbol scan.
