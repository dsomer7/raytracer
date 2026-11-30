cmake_minimum_required(VERSION 3.20)
project(raytracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

add_executable(raytracer src/main.cpp)
target_compile_options(raytracer PRIVATE -Wall -Wextra -Wpedantic)

target_link_libraries(raytracer PRIVATE Threads::Threads)

enable_testing()

function(add_unit_test name)
    add_executable(${name} tests/${name}.cpp)
    target_include_directories(${name} PRIVATE src)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(${name} PRIVATE Threads::Threads)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_unit_test(vec3_test)
add_unit_test(ray_test)
add_unit_test(sphere_test)
add_unit_test(hittable_list_test)
add_unit_test(interval_test)
add_unit_test(camera_test)
add_unit_test(random_test)
add_unit_test(color_test)
add_unit_test(material_test)
add_unit_test(aabb_test)
add_unit_test(bvh_test)