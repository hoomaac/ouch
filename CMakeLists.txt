cmake_minimum_required(VERSION 3.21)
project(ouch VERSION 0.1.0 LANGUAGES CXX)

add_library(ouch INTERFACE)
add_library(ouch::ouch ALIAS ouch)
target_include_directories(ouch INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(ouch INTERFACE cxx_std_23)

# Only build tests and examples when this is the main project, not when used with CPM.
if(PROJECT_IS_TOP_LEVEL)
    add_executable(ouch_example examples/basic.cpp)
    target_link_libraries(ouch_example PRIVATE ouch::ouch)

    enable_testing()
    add_executable(ouch_tests tests/tests.cpp)
    target_link_libraries(ouch_tests PRIVATE ouch::ouch)
    add_test(NAME ouch_tests COMMAND ouch_tests)
endif()
