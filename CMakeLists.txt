cmake_minimum_required(VERSION 3.16)

project(EagleHTML
    VERSION 1.0.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(EagleHTML STATIC
    src/eaglehtml.c
    src/node.c
    src/dom.c
    src/parser.c
    src/tokenizer.c
    src/serialize.c
    src/clone.c
)

target_include_directories(EagleHTML
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_library(EagleHTML::EagleHTML ALIAS EagleHTML)

if(MSVC)
    target_compile_options(EagleHTML PRIVATE /W4)
else()
    target_compile_options(EagleHTML PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

enable_testing()

add_executable(EagleHTML-Tests
    tests/test_eaglehtml.c
)

target_link_libraries(EagleHTML-Tests
    PRIVATE EagleHTML
)

add_test(
    NAME EagleHTML-Tests
    COMMAND EagleHTML-Tests
)