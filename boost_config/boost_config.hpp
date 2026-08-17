#pragma once

// boost_config: describe a user-configuration schema as a plain
// C++ struct and get, for free:
//   - Documented<T>          compile-time docstrings attached to schema fields
//   - boost::json (de)serialization of the schema (value_from / value_to)
//   - jsonnet_factory<T>()   a Jsonnet constructor function for the schema
//
// This umbrella header pulls in the whole facility.  Individual headers may be
// included directly if only part is needed.

#define BOOST_CONFIG_VERSION_MAJOR 0
#define BOOST_CONFIG_VERSION_MINOR 1
#define BOOST_CONFIG_VERSION_PATCH 0

#include "boost_config/Documented.hpp"
#include "boost_config/type_name.hpp"
#include "boost_config/scalar_coerce.hpp"
#include "boost_config/json.hpp"
#include "boost_config/jsonnet.hpp"
#include "boost_config/discovery.hpp"
