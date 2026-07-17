# boost_configMacros.cmake
#
# Helpers shipped with the boost_config package (included by
# boost_configConfig.cmake).

include(GNUInstallDirs)

# boost_config_add_libjsonnet(
#   PACKAGE  <name>                 # C++ include-subdir / install name
#   PLUGINS  <target> [<target>...] # plugin targets that BOOST_CONFIG_EXPORT schemas
#   [TARGET  <name>]                # custom-target name (default <PACKAGE>_libjsonnet)
#   [ALL]                           # build as part of the default target
# )
#
# Generates the <module>.libjsonnet factory files for every config schema the
# given plugin targets advertise (via BOOST_CONFIG_EXPORT), by running the
# boost-config-schemas discovery CLI against the built plugin shared libraries.
#
# Convention:
#   build   -> ${CMAKE_CURRENT_BINARY_DIR}/<PACKAGE>/<module>.libjsonnet
#              (same subdirectory name as the package's C++ include directory)
#   install -> ${CMAKE_INSTALL_DATADIR}/jsonnet/<PACKAGE>/<module>.libjsonnet
#
# The generated files are never committed; they are re-derived from the C++
# schema structs on every build, so they cannot drift from the code.
function(boost_config_add_libjsonnet)
  cmake_parse_arguments(BCLJ "ALL" "PACKAGE;TARGET" "PLUGINS" ${ARGN})

  if(NOT BCLJ_PACKAGE)
    message(FATAL_ERROR "boost_config_add_libjsonnet: PACKAGE is required")
  endif()
  if(NOT BCLJ_PLUGINS)
    message(FATAL_ERROR "boost_config_add_libjsonnet: PLUGINS is required")
  endif()
  if(NOT BCLJ_TARGET)
    set(BCLJ_TARGET "${BCLJ_PACKAGE}_libjsonnet")
  endif()

  # The discovery CLI is installed with boost_config into <prefix>/bin.  Run it
  # with an explicit Python interpreter (bypassing its uv shebang) so build-time
  # generation does not depend on uv being present.
  find_program(BOOST_CONFIG_SCHEMAS_EXECUTABLE boost-config-schemas
    DOC "boost-config schema-discovery CLI")
  if(NOT BOOST_CONFIG_SCHEMAS_EXECUTABLE)
    message(FATAL_ERROR
      "boost_config_add_libjsonnet: 'boost-config-schemas' not found "
      "(expected on CMAKE_PREFIX_PATH from an installed boost_config)")
  endif()
  find_program(BOOST_CONFIG_PYTHON NAMES python3 python
    DOC "Python 3 interpreter used to run boost-config-schemas")
  if(NOT BOOST_CONFIG_PYTHON)
    message(FATAL_ERROR "boost_config_add_libjsonnet: python3 not found")
  endif()

  set(_outdir "${CMAKE_CURRENT_BINARY_DIR}/${BCLJ_PACKAGE}")
  set(_stamp  "${CMAKE_CURRENT_BINARY_DIR}/${BCLJ_PACKAGE}.libjsonnet.stamp")

  set(_sofiles "")
  foreach(_p IN LISTS BCLJ_PLUGINS)
    list(APPEND _sofiles "$<TARGET_FILE:${_p}>")
  endforeach()

  # Regenerate into a clean directory whenever any plugin is rebuilt.
  add_custom_command(
    OUTPUT "${_stamp}"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_outdir}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${_outdir}"
    COMMAND "${BOOST_CONFIG_PYTHON}" "${BOOST_CONFIG_SCHEMAS_EXECUTABLE}"
            -o "${_outdir}" ${_sofiles}
    COMMAND "${CMAKE_COMMAND}" -E touch "${_stamp}"
    DEPENDS ${BCLJ_PLUGINS}
    COMMENT "Generating ${BCLJ_PACKAGE} config-schema .libjsonnet files"
    VERBATIM
  )

  if(BCLJ_ALL)
    add_custom_target(${BCLJ_TARGET} ALL DEPENDS "${_stamp}")
  else()
    add_custom_target(${BCLJ_TARGET} DEPENDS "${_stamp}")
  endif()

  install(DIRECTORY "${_outdir}/"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/jsonnet/${BCLJ_PACKAGE}"
    FILES_MATCHING PATTERN "*.libjsonnet"
  )
endfunction()
