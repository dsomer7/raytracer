cmake_minimum_required(VERSION 3.20)
project(raytracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# cmake -B build-asan -DCMAKE_BUILD_TYPE=Debug -DRT_SANITIZE=ON: catch memory errors and
# undefined behaviour at runtime (slower; for testing).
option(RT_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if (RT_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

find_package(Threads REQUIRED)

# The PNG writer: our wrapper around the stb_image_write library, compiled once.
add_library(png_writer STATIC src/png_writer.cpp)
target_include_directories(png_writer PUBLIC src)
target_include_directories(png_writer SYSTEM PRIVATE third_party)
target_compile_options(png_writer PRIVATE -Wall -Wextra -Wpedantic -fno-strict-aliasing)

add_executable(raytracer src/main.cpp)
target_compile_options(raytracer PRIVATE -Wall -Wextra -Wpedantic)

target_link_libraries(raytracer PRIVATE Threads::Threads png_writer)

# The preview window needs SDL3. Without it, everything else still builds.
find_package(SDL3 CONFIG)
if (SDL3_FOUND)
    target_sources(raytracer PRIVATE src/preview.cpp)
    target_link_libraries(raytracer PRIVATE SDL3::SDL3)
    target_compile_definitions(raytracer PRIVATE RT_HAVE_PREVIEW)
    message(STATUS "Preview window: enabled (SDL3 found)")
else()
    message(STATUS "Preview window: disabled (SDL3 not found)")
endif()

enable_testing()

function(add_unit_test name)
    add_executable(${name} tests/${name}.cpp)
    target_include_directories(${name} PRIVATE src)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(${name} PRIVATE Threads::Threads png_writer)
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
add_unit_test(triangle_test)

add_unit_test(obj_test)
add_unit_test(texture_test)
add_unit_test(json_test)
add_unit_test(scene_file_test)
add_unit_test(cli_test)
add_unit_test(image_test)
add_unit_test(reference_test)
target_compile_definitions(reference_test PRIVATE RT_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
