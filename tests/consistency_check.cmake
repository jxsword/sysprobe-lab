cmake_minimum_required(VERSION 3.20)

if(NOT DEFINED DYNAMIC_EXE OR NOT DEFINED STATIC_EXE)
    message(FATAL_ERROR "DYNAMIC_EXE and STATIC_EXE must be set")
endif()

execute_process(
    COMMAND ${DYNAMIC_EXE}
    OUTPUT_VARIABLE DYNAMIC_OUTPUT
    RESULT_VARIABLE DYNAMIC_RESULT
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
    COMMAND ${STATIC_EXE}
    OUTPUT_VARIABLE STATIC_OUTPUT
    RESULT_VARIABLE STATIC_RESULT
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

if(DYNAMIC_RESULT OR STATIC_RESULT)
    message(FATAL_ERROR "One of the executables failed")
endif()

string(REGEX MATCH "build_info: [^\n]+" DYNAMIC_BUILD_INFO "${DYNAMIC_OUTPUT}")
string(REGEX MATCH "cpu_model: [^\n]+" DYNAMIC_CPU_MODEL "${DYNAMIC_OUTPUT}")
string(REGEX MATCH "build_info: [^\n]+" STATIC_BUILD_INFO "${STATIC_OUTPUT}")
string(REGEX MATCH "cpu_model: [^\n]+" STATIC_CPU_MODEL "${STATIC_OUTPUT}")

if(NOT "${DYNAMIC_BUILD_INFO}" STREQUAL "${STATIC_BUILD_INFO}")
    message(FATAL_ERROR "build_info mismatch:\n  dynamic: ${DYNAMIC_BUILD_INFO}\n  static:  ${STATIC_BUILD_INFO}")
endif()

if(NOT "${DYNAMIC_CPU_MODEL}" STREQUAL "${STATIC_CPU_MODEL}")
    message(FATAL_ERROR "cpu_model mismatch:\n  dynamic: ${DYNAMIC_CPU_MODEL}\n  static:  ${STATIC_CPU_MODEL}")
endif()

message(STATUS "consistency: PASS")
