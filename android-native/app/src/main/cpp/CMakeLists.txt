cmake_minimum_required(VERSION 3.22)
project(scene LANGUAGES CXX)
find_program(GLSLC glslc HINTS "${ANDROID_NDK}/shader-tools/linux-x86_64" NO_CMAKE_FIND_ROOT_PATH REQUIRED)
add_custom_command(OUTPUT scene.inc
    COMMAND "${GLSLC}" -mfmt=c --target-env=vulkan1.0 "${CMAKE_CURRENT_SOURCE_DIR}/city.comp" -o scene.inc
    DEPENDS city.comp VERBATIM)
add_library(scene SHARED scene.cpp scene.inc)
target_include_directories(scene PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_features(scene PRIVATE cxx_std_17)
target_link_libraries(scene vulkan)
