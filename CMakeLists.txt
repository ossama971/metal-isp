cmake_minimum_required(VERSION 3.25)
project(metal_isp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(isp_core STATIC src/image.cpp)
target_include_directories(isp_core PUBLIC src)
target_compile_options(isp_core PRIVATE -Wall -Wextra -Wpendantic)


add_executable(isp_tests tests/test_main.cpp tests/test_image.cpp)
target_link_libraries(isp_tests PRIVATE isp_core)
target_include_directories(isp_tests PRIVATE third_party/doctest)

enable_testing()
add_test(NAME isp_tests COMMAND isp_tests)