cmake_minimum_required(VERSION 3.20)
project(ergo LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED YES)
set(CMAKE_COLOR_DIAGNOSTICS YES)

FILE(GLOB ERGO_SOURCES src/command.c src/main.c src/ergo.c src/util.c src/alias.c)

add_executable(ergo)

target_sources(ergo PUBLIC ${ERGO_SOURCES})
target_include_directories(ergo PUBLIC ${CMAKE_CURRENT_LIST_DIR}/src)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")  
  target_compile_options(ergo PUBLIC -fsanitize=address)
  target_link_options(ergo PUBLIC -fsanitize=address)
endif()

set_target_properties(ergo PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
