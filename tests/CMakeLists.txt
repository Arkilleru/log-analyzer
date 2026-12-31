file(COPY test_data DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/examples")
configure_file(../examples/access.log examples/access.log COPYONLY)

add_executable(test-runner
    test_reader.cpp
    test_parser.cpp
    test_statistics.cpp
    test_analyzer.cpp
    tests.h
)

target_link_libraries(test-runner PRIVATE core_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(test-runner)

add_test(NAME CliReport
    COMMAND "${CMAKE_COMMAND}" "-DCLI=$<TARGET_FILE:log-analyzer-cli>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_report.cmake")

add_custom_target(run-tests
    COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -C "$<CONFIG>"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    DEPENDS test-runner log-analyzer-cli
    VERBATIM
)
