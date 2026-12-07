cmake_minimum_required(VERSION 3.12)
project(libsensory VERSION 0.1.0 LANGUAGES C)

add_library(sensory STATIC src/sensory.c)
target_include_directories(sensory PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(sensory PUBLIC c_std_99)

option(SENSORY_BUILD_TESTS "Build libsensory conformance tests" ON)
if(SENSORY_BUILD_TESTS)
    enable_testing()
    add_executable(sensory_conformance tests/test_conformance.c)
    target_link_libraries(sensory_conformance PRIVATE sensory)
    add_test(NAME sensory_conformance COMMAND sensory_conformance)
endif()
