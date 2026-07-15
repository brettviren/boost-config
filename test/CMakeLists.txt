add_executable(test_smoke test_smoke.cpp)
target_link_libraries(test_smoke PRIVATE boost_config)
add_test(NAME smoke COMMAND test_smoke)

add_executable(test_documented test_documented.cpp)
target_link_libraries(test_documented PRIVATE boost_config)
add_test(NAME documented COMMAND test_documented)
