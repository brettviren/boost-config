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
