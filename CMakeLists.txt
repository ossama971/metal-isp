cmake_minimum_required(VERSION 3.25)
project(metal_isp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(isp_core STATIC 
            src/image.cpp
            src/raw_loader.cpp
            src/io.cpp 
            src/gpu/metal_impl.cpp
            src/gpu/metal_context.cpp
            src/gpu/invert.cpp)

target_include_directories(isp_core PUBLIC src)
target_include_directories(isp_core SYSTEM PRIVATE third_party/stb)
target_compile_options(isp_core PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(isp_core PUBLIC METAL_ISP_SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders")

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBRAW REQUIRED IMPORTED_TARGET libraw)
target_link_libraries(isp_core PRIVATE PkgConfig::LIBRAW)

target_include_directories(isp_core SYSTEM PUBLIC third_party/metal-cpp)
target_link_libraries(isp_core PUBLIC "-framework Foundation" "-framework Metal" "-framework QuartzCore")



add_executable(isp_tests 
                tests/test_main.cpp
                tests/test_image.cpp 
                tests/test_raw_loader.cpp 
                tests/test_io.cpp
                tests/test_gpu.cpp)
                
target_link_libraries(isp_tests PRIVATE isp_core)
target_include_directories(isp_tests PRIVATE third_party/doctest)
target_compile_definitions(isp_tests PRIVATE METAL_ISP_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
                                             

add_executable(raw_peek apps/raw_peek.cpp)
target_link_libraries(raw_peek PRIVATE isp_core)
target_compile_options(raw_peek PRIVATE -Wall -Wextra -Wpedantic)

add_executable(gpu_hello apps/gpu_hello.cpp)
target_link_libraries(gpu_hello PRIVATE isp_core)
target_compile_options(gpu_hello PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME isp_tests COMMAND isp_tests)