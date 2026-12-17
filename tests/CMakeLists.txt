if(NOT CMAKE_CONFIGURATION_TYPES)
    set(CTEST_CONFIGURATION_TYPE "Release")
endif()

add_test(NAME dynamic.build_info
    COMMAND $<TARGET_FILE:sysprobe_dynamic>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:sysprobe_dynamic>
)
set_tests_properties(dynamic.build_info PROPERTIES
    PASS_REGULAR_EXPRESSION "build_info: os=${SYSPROBE_EXPECT_OS}; arch=${SYSPROBE_EXPECT_ARCH}; bits=${SYSPROBE_EXPECT_BITS}; compiler=${SYSPROBE_EXPECT_COMPILER}"
    TIMEOUT 30
)

add_test(NAME static.build_info
    COMMAND $<TARGET_FILE:sysprobe_static_app>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:sysprobe_static_app>
)
set_tests_properties(static.build_info PROPERTIES
    PASS_REGULAR_EXPRESSION "build_info: os=${SYSPROBE_EXPECT_OS}; arch=${SYSPROBE_EXPECT_ARCH}; bits=${SYSPROBE_EXPECT_BITS}; compiler=${SYSPROBE_EXPECT_COMPILER}"
    TIMEOUT 30
)

add_test(NAME dynamic.cpu_model
    COMMAND $<TARGET_FILE:sysprobe_dynamic>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:sysprobe_dynamic>
)
set_tests_properties(dynamic.cpu_model PROPERTIES
    PASS_REGULAR_EXPRESSION "cpu_model: .+"
    TIMEOUT 30
)

add_test(NAME static.cpu_model
    COMMAND $<TARGET_FILE:sysprobe_static_app>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:sysprobe_static_app>
)
set_tests_properties(static.cpu_model PROPERTIES
    PASS_REGULAR_EXPRESSION "cpu_model: .+"
    TIMEOUT 30
)

add_test(NAME consistency_check
    COMMAND ${CMAKE_COMMAND}
        -DDYNAMIC_EXE=$<TARGET_FILE:sysprobe_dynamic>
        -DSTATIC_EXE=$<TARGET_FILE:sysprobe_static_app>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/consistency_check.cmake
)
set_tests_properties(consistency_check PROPERTIES TIMEOUT 30)
