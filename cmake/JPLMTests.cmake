if(BUILD_TESTS)
	set(JPLM_TESTS_PATH "${EXECUTABLE_OUTPUT_PATH}/tests/")

	function(add_jplm_test TEST_NAME TEST_BIN_NAME TEST_SOURCE LIB_NAMES)
		message(STATUS "Configuring a new test ${TEST_NAME}")
		add_executable(${TEST_BIN_NAME} ${TEST_SOURCE})
		foreach(lib_to_link ${LIB_NAMES})
			message(STATUS "Including link library ${lib_to_link}")
			target_link_libraries(${TEST_BIN_NAME} PRIVATE ${lib_to_link})
		endforeach()
		set_target_properties( ${TEST_BIN_NAME}
			PROPERTIES
			RUNTIME_OUTPUT_DIRECTORY "${JPLM_TESTS_PATH}"
		)
		add_test(${TEST_NAME} ${JPLM_TESTS_PATH}/${TEST_BIN_NAME} "${CMAKE_HOME_DIRECTORY}/resources")
	endfunction()



	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Utils/Image/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Utils/Stream/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/ThirdParty/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part2/Common/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Common/Boxes/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Common/Boxes/Generic/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Common/Boxes/Parsers/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part1/Common/Boxes/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part1/Common/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part1/Encoder/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part1/Decoder/Boxes/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part1/Decoder/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part2/Common/Boxes)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part2/Decoder/Boxes)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part2/Decoder/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Common/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Common/Encoder/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part2/Encoder/)
	add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Tests/Part2/Common/TransformMode/)
	
endif (BUILD_TESTS)