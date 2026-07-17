cmake_minimum_required(VERSION 3.25)
project(boost_config VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wpedantic -Werror)

# boost-config is a header-only package: node authors describe a config schema
# as a plain C++ struct (optionally wrapping fields in Documented<T>), and this
# package provides
#   - Documented<T>          compile-time docstrings on schema fields
#   - boost::json (de)serialization of such structs (value_from/value_to)
#   - jsonnet_factory<T>()   emit a Jsonnet constructor function for the schema
#
# It is built entirely on Boost: PFR (compile-time aggregate + field-name
# reflection), JSON, and Core (demangle).  All three live in Boost::headers,
# pulled transitively by the compiled Boost::json component.
find_package(Boost REQUIRED CONFIG COMPONENTS json)

# ---------------------------------------------------------------------------
# boost_config -- header-only INTERFACE library.
#
# Everything is template / inline code, so there is no compiled artifact: the
# target only carries the include path, the Boost dependency, and the C++20
# requirement, all propagated to consumers.
# ---------------------------------------------------------------------------
add_library(boost_config INTERFACE)
add_library(boost_config::boost_config ALIAS boost_config)
target_include_directories(boost_config
  INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(boost_config INTERFACE Boost::json)
target_compile_features(boost_config INTERFACE cxx_std_20)

enable_testing()
add_subdirectory(test)

include(GNUInstallDirs)
install(TARGETS boost_config
  EXPORT boost_configTargets
)

# Schema-discovery CLI (single-file uv/PEP-723 Python script; header-only lib is
# unaffected).  Installed to bin/ for convenience.
install(PROGRAMS tools/boost-config-schemas
  DESTINATION "${CMAKE_INSTALL_BINDIR}"
)
install(DIRECTORY boost_config/
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/boost_config"
  FILES_MATCHING PATTERN "*.hpp"
)

install(EXPORT boost_configTargets
  FILE boost_configTargets.cmake
  NAMESPACE boost_config::
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/boost_config"
)
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/boost_configConfigVersion.cmake"
  VERSION "${PROJECT_VERSION}"
  COMPATIBILITY SameMajorVersion
)
configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/boost_configConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/boost_configConfig.cmake"
  INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/boost_config"
)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/boost_configConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/boost_configConfigVersion.cmake"
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/boost_configMacros.cmake"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/boost_config"
)
