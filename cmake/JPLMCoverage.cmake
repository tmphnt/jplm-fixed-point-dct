find_program(GCOVR_PATH gcovr)

# message("CMAKE_BINARY_DIR is ${CMAKE_BINARY_DIR}")
# message("PROJECT_BINARY_DIR is ${PROJECT_BINARY_DIR}")


set(COVERAGE_OUTPUT_DIR ${PROJECT_BINARY_DIR}/coverage_reports)
file(MAKE_DIRECTORY ${COVERAGE_OUTPUT_DIR})

if(GCOVR_PATH)
    add_custom_target(
        coverage
        COMMAND ${GCOVR_PATH}
        --root ${CMAKE_SOURCE_DIR}/source/Lib                 # Root of the source files
        --object-directory ${PROJECT_BINARY_DIR}/source     # Directory where .gcda/.gcno files are
        --exclude './external'   # Exclude all external libraries
        --html --output ${COVERAGE_OUTPUT_DIR}/coverage.html   # Output for HTML report
        --html-details                             # Detailed HTML report
        --cobertura coverage.xml
        --print-summary                            # Print coverage summary
        WORKING_DIRECTORY ${PROJECT_BINARY_DIR}
        COMMENT "Generating coverage report with gcovr"
        VERBATIM
    )

    add_custom_target(
        test_coverage
        COMMAND ctest
        COMMAND ${CMAKE_COMMAND} --build . --target coverage
    )
endif()