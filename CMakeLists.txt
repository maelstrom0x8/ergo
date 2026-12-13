cmake_minimum_required(VERSION 3.25)

project(ergo
    VERSION 0.1.0
    DESCRIPTION "A Linux shell with terminal and graphical interfaces"
    LANGUAGES CXX
)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Ergo currently supports Linux only.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ERGO_WARNINGS_AS_ERRORS
    "Treat warnings in Ergo code as errors" OFF)
option(ERGO_ENABLE_SANITIZERS
    "Enable AddressSanitizer and UndefinedBehaviorSanitizer for Ergo code" OFF)

option(ERGO_ENABLE_GUI_DEPS
    "Fetch dependencies for the SDL3/Vulkan graphical interface" OFF)
option(ERGO_BUILD_TESTS
    "Fetch GoogleTest and enable CTest for Ergo tests" OFF)
option(ERGO_BUILD_BENCHMARKS
    "Fetch Google Benchmark for Ergo performance tests" OFF)

include(FetchContent)
find_package(Threads REQUIRED)

add_executable(ergo
    src/main.cpp
)

set_target_properties(ergo PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

target_link_libraries(ergo PRIVATE Threads::Threads)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ergo PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wshadow
    )

    if(ERGO_WARNINGS_AS_ERRORS)
        target_compile_options(ergo PRIVATE -Werror)
    endif()

    if(ERGO_ENABLE_SANITIZERS)
        target_compile_options(ergo PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        target_link_options(ergo PRIVATE
            -fsanitize=address,undefined
        )
    endif()
elseif(ERGO_ENABLE_SANITIZERS)
    message(FATAL_ERROR
        "ERGO_ENABLE_SANITIZERS currently requires GCC or Clang.")
endif()

# GUI: SDL3 supplies windowing and input. Vulkan is supplied by the host
# system so that Ergo uses the loader and driver stack installed for Linux.
if(ERGO_ENABLE_GUI_DEPS)
    enable_language(C)
    find_package(Vulkan REQUIRED)

    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDL_AUDIO OFF CACHE BOOL "" FORCE)
    set(SDL_JOYSTICK OFF CACHE BOOL "" FORCE)
    set(SDL_HAPTIC OFF CACHE BOOL "" FORCE)
    set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)
    set(SDL_VULKAN ON CACHE BOOL "" FORCE)

    set(VMA_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)

    set(HB_BUILD_UTILS OFF CACHE BOOL "" FORCE)
    set(HB_BUILD_SUBSET OFF CACHE BOOL "" FORCE)
    set(HB_BUILD_RASTER OFF CACHE BOOL "" FORCE)
    set(HB_BUILD_VECTOR OFF CACHE BOOL "" FORCE)
    set(HB_BUILD_GPU OFF CACHE BOOL "" FORCE)

    # SDL 3.4.22
    FetchContent_Declare(SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG 4efb4a0d95e8187a77f2574d197e6843e483c5bf
    )

    # Vulkan Memory Allocator 3.5.0
    FetchContent_Declare(VulkanMemoryAllocator
        GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
        GIT_TAG 0f1a757da579831283413295cc7f3b47eb521c77
    )

    # FreeType 2.14.1
    FetchContent_Declare(Freetype
        GIT_REPOSITORY https://github.com/freetype/freetype.git
        GIT_TAG 526ec5c47b9ebccc4754c85ac0c0cdf7c85a5e9b
    )

    # HarfBuzz 15.2.0
    FetchContent_Declare(harfbuzz
        GIT_REPOSITORY https://github.com/harfbuzz/harfbuzz.git
        GIT_TAG ed51d202cfd0c29372d3ee056eb0dc715688a410
    )

    FetchContent_MakeAvailable(
        SDL3
        VulkanMemoryAllocator
        Freetype
        harfbuzz
    )

    add_library(ergo_gui_dependencies INTERFACE)
    target_link_libraries(ergo_gui_dependencies INTERFACE
        SDL3::SDL3-static
        Vulkan::Vulkan
        GPUOpen::VulkanMemoryAllocator
        freetype
        harfbuzz
    )
endif()

# Tests are kept separate from the normal executable and do not pull test
# frameworks into the default build.
if(ERGO_BUILD_TESTS)
    enable_testing()

    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)

    # GoogleTest 1.18.0
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG 063de7e9578f82b369302001269680b4b1553359
    )

    FetchContent_MakeAvailable(googletest)

    add_library(ergo_test_dependencies INTERFACE)
    target_link_libraries(ergo_test_dependencies INTERFACE
        GTest::gtest
        GTest::gtest_main
    )
endif()

# Benchmarks are opt-in and are not part of correctness-test execution.
if(ERGO_BUILD_BENCHMARKS)
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_DOWNLOAD_DEPENDENCIES OFF CACHE BOOL "" FORCE)

    # Google Benchmark 1.10.0
    FetchContent_Declare(googlebenchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG a6b4a9f00b36c19af9997d68a1cf6e0b5b3d032c
    )

    FetchContent_MakeAvailable(googlebenchmark)

    add_library(ergo_benchmark_dependencies INTERFACE)
    target_link_libraries(ergo_benchmark_dependencies INTERFACE
        benchmark::benchmark
        benchmark::benchmark_main
    )
endif()
