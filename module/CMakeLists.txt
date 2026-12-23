include(FetchContent)

# a commit until every byeol repository is released together. it brings stela and indep.
FetchContent_Declare(
    flagStacker_dep
    SOURCE_SUBDIR build
    GIT_REPOSITORY https://github.com/byeolang/flagStacker/
    GIT_TAG af90ce84a0ec0937b2f3769815108d385d62a9c9
    GIT_SHALLOW FALSE)
FetchContent_MakeAvailable(flagStacker_dep)

add_executable(neb main.cpp nebularpods/podManifest.cpp nebularpods/installer.cpp nebularpods/podStacker.cpp
    nebularpods/flags/dryRunFlag.cpp nebularpods/flags/installFlag.cpp nebularpods/flags/listFlag.cpp
    nebularpods/flags/projectFlag.cpp nebularpods/flags/sourceFlag.cpp)
target_link_libraries(neb PRIVATE flagStacker)
target_compile_definitions(neb PRIVATE NEB_VERSION="${PROJECT_VERSION}")

add_test(NAME version COMMAND neb --version)
set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "neb ${PROJECT_VERSION}")

find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME cli COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test/cliTest.py" "$<TARGET_FILE:neb>")
