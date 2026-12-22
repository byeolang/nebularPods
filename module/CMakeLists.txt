# Use a local checkout until the first tool release can be pinned.
include(FetchContent)
if(NOT FETCHCONTENT_SOURCE_DIR_TOOL_DEP)
    get_filename_component(toolSource "${CMAKE_CURRENT_SOURCE_DIR}/../../tool" ABSOLUTE)
    if(NOT EXISTS "${toolSource}/build/CMakeLists.txt")
        message(FATAL_ERROR "Set FETCHCONTENT_SOURCE_DIR_TOOL_DEP to a checkout of byeolang/tool")
    endif()
    set(FETCHCONTENT_SOURCE_DIR_TOOL_DEP "${toolSource}")
endif()
FetchContent_Declare(tool_dep SOURCE_DIR "${FETCHCONTENT_SOURCE_DIR_TOOL_DEP}" SOURCE_SUBDIR build)
FetchContent_MakeAvailable(tool_dep)

add_executable(neb main.cpp nebularpods/podManifest.cpp nebularpods/installer.cpp)
target_link_libraries(neb PRIVATE tool)
target_compile_definitions(neb PRIVATE NEB_VERSION="${PROJECT_VERSION}")

add_test(NAME version COMMAND neb --version)
set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "neb ${PROJECT_VERSION}")

find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME cli COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test/cliTest.py" "$<TARGET_FILE:neb>")
