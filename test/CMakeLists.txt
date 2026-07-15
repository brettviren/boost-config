add_executable(test_smoke test_smoke.cpp)
target_link_libraries(test_smoke PRIVATE boost_config)
add_test(NAME smoke COMMAND test_smoke)

add_executable(test_documented test_documented.cpp)
target_link_libraries(test_documented PRIVATE boost_config)
add_test(NAME documented COMMAND test_documented)

add_executable(test_type_name test_type_name.cpp)
target_link_libraries(test_type_name PRIVATE boost_config)
add_test(NAME type_name COMMAND test_type_name)

add_executable(test_json test_json.cpp)
target_link_libraries(test_json PRIVATE boost_config)
add_test(NAME json COMMAND test_json)

add_executable(test_jsonnet test_jsonnet.cpp)
target_link_libraries(test_jsonnet PRIVATE boost_config)
add_test(NAME jsonnet COMMAND test_jsonnet)

# Schema discovery: a plugin .so advertising a schema, dlopen()ed by the test.
add_library(test_plugin MODULE plugin_schema.cpp)
target_link_libraries(test_plugin PRIVATE boost_config)
set_target_properties(test_plugin PROPERTIES CXX_VISIBILITY_PRESET hidden)

add_executable(test_discovery test_discovery.cpp)
target_link_libraries(test_discovery PRIVATE boost_config ${CMAKE_DL_LIBS})
target_compile_definitions(test_discovery PRIVATE
  TEST_PLUGIN_PATH="$<TARGET_FILE:test_plugin>")
add_dependencies(test_discovery test_plugin)
add_test(NAME discovery COMMAND test_discovery)
