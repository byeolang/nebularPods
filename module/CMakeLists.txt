add_executable(neb main.cpp)
target_compile_definitions(neb PRIVATE NEB_VERSION="${PROJECT_VERSION}")

add_test(NAME version COMMAND neb --version)
set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "neb ${PROJECT_VERSION}")
