cmake_minimum_required(VERSION 3.25)

project(ergo
    VERSION 0.1.0
    DESCRIPTION "A Linux shell with terminal and graphical frontends"
    LANGUAGES CXX
)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Ergo currently supports Linux only.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ERGO_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(ERGO_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_executable(ergo
    src/main.cpp
)

set_target_properties(ergo PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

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
    message(FATAL_ERROR "ERGO_ENABLE_SANITIZERS currently requires GCC or Clang.")
endif()
