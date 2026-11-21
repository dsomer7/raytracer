cmake_minimum_required(VERSION 3.20)
project(raytracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(raytracer src/main.cpp)
target_compile_options(raytracer PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_executable(vec3_test tests/vec3_test.cpp)
target_include_directories(vec3_test PRIVATE src)
target_compile_options(vec3_test PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME vec3_test COMMAND vec3_test)