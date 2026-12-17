cmake_minimum_required(VERSION 3.20)
project(sysprobe-lab VERSION 0.1.0 LANGUAGES C)

set(C_STANDARD 11)
set(C_STANDARD_REQUIRED ON)
set(C_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

if(CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_C_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_C_VISIBILITY_PRESET hidden)
    set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
endif()

include(CTest)

set(SYSPROBE_TRIPLET "local-unknown" CACHE STRING "Triplet: os-arch-bits-compiler")
set(SYSPROBE_EXPECT_OS "unknown" CACHE STRING "Expected OS")
set(SYSPROBE_EXPECT_ARCH "unknown" CACHE STRING "Expected arch")
set(SYSPROBE_EXPECT_BITS "unknown" CACHE STRING "Expected bits")
set(SYSPROBE_EXPECT_COMPILER "unknown" CACHE STRING "Expected compiler")

set(DEFAULT_OUTPUT_DIR ${CMAKE_BINARY_DIR}/dist/${SYSPROBE_TRIPLET})
if(CMAKE_CONFIGURATION_TYPES)
    set(DEFAULT_OUTPUT_DIR ${DEFAULT_OUTPUT_DIR}/$<CONFIG>)
endif()

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${DEFAULT_OUTPUT_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${DEFAULT_OUTPUT_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${DEFAULT_OUTPUT_DIR})

add_library(sysprobe_static STATIC
    src/sysprobe_build_info.c
    src/sysprobe_cpu_model.c
)
target_include_directories(sysprobe_static PUBLIC include)
target_compile_definitions(sysprobe_static PRIVATE SYSPROBE_STATIC)
set_target_properties(sysprobe_static PROPERTIES
    OUTPUT_NAME "sysprobe_static"
    POSITION_INDEPENDENT_CODE ON
)

add_library(sysprobe_shared SHARED
    src/sysprobe_build_info.c
    src/sysprobe_cpu_model.c
)
target_include_directories(sysprobe_shared PUBLIC include)
target_compile_definitions(sysprobe_shared PRIVATE SYSPROBE_BUILD_SHARED)
set_target_properties(sysprobe_shared PROPERTIES
    OUTPUT_NAME "sysprobe_shared"
    SOVERSION 1
    VERSION 1.0.0
    POSITION_INDEPENDENT_CODE ON
)

if(WIN32)
    add_executable(sysprobe_dynamic app/main.c)
    target_link_libraries(sysprobe_dynamic sysprobe_shared)
    target_compile_definitions(sysprobe_dynamic PRIVATE SYSPROBE_SHARED)
    set_target_properties(sysprobe_dynamic PROPERTIES OUTPUT_NAME "sysprobe_dynamic")

    add_executable(sysprobe_static_app app/main.c)
    target_link_libraries(sysprobe_static_app sysprobe_static)
    target_compile_definitions(sysprobe_static_app PRIVATE SYSPROBE_STATIC)
    set_target_properties(sysprobe_static_app PROPERTIES OUTPUT_NAME "sysprobe_static_app")

    add_custom_command(TARGET sysprobe_dynamic POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:sysprobe_shared>
            $<TARGET_FILE_DIR:sysprobe_dynamic>
        COMMENT "Copy DLL next to dynamic executable"
    )
else()
    add_executable(sysprobe_dynamic app/main.c)
    target_link_libraries(sysprobe_dynamic sysprobe_shared)
    target_compile_definitions(sysprobe_dynamic PRIVATE SYSPROBE_SHARED)
    set_target_properties(sysprobe_dynamic PROPERTIES
        OUTPUT_NAME "sysprobe_dynamic"
        BUILD_RPATH "${CMAKE_INSTALL_PREFIX}/lib;$ORIGIN"
        INSTALL_RPATH "$ORIGIN"
    )

    add_executable(sysprobe_static_app app/main.c)
    target_link_libraries(sysprobe_static_app sysprobe_static)
    target_compile_definitions(sysprobe_static_app PRIVATE SYSPROBE_STATIC)
    set_target_properties(sysprobe_static_app PROPERTIES
        OUTPUT_NAME "sysprobe_static_app"
    )
endif()

add_subdirectory(tests)