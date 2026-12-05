#checking if need to build documentation
if(BUILD_DOC)
  set(CMAKE_BINARY_DIR ${PROJECT_BINARY_DIR})
  # file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/build)

  #doxygen documentation
  find_package(Doxygen)
  if (DOXYGEN_FOUND)
    set(DOXYGEN_IN ${CMAKE_SOURCE_DIR}/cmake/Doxyfile.in)
    set(DOXYGEN_OUT ${CMAKE_SOURCE_DIR}/doc/Doxyfile)
    configure_file(${DOXYGEN_IN} ${DOXYGEN_OUT} @ONLY)
    message("Documentation build started")
    add_custom_target(doxygen
        COMMAND ${DOXYGEN_EXECUTABLE} ${DOXYGEN_OUT}
        WORKING_DIRECTORY ${PROJECT_BINARY_DIR}
        COMMENT "Generating API documentation with Doxygen"
        VERBATIM)
  else (DOXYGEN_FOUND)
    message("Doxygen must be installed to generate the documentation.")
  endif (DOXYGEN_FOUND)

  #json interface documentation
  if(BUILD_JSON_DOC)
    # Check if Python is installed
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    if (Python3_Interpreter_FOUND)
        message("Python3 found: ${Python3_EXECUTABLE}")
        
        # Create or use existing virtual environment
        set(VENV_DIR ${CMAKE_BINARY_DIR}/jplmVenv)
        message ("VENV_DIR ${VENV_DIR}")
        if(NOT EXISTS ${VENV_DIR}/bin/activate)
          message ("Creating Python virtual environment")
          execute_process(COMMAND ${Python3_EXECUTABLE} -m venv ${VENV_DIR}
              WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
        else ()
          message("Python virtual environment found")
        endif()

        # Step 5: Install required Python libraries during configuration
        if(NOT EXISTS ${VENV_DIR}/bin/jplm_requirements_installed)
          message("Installing Python libraries")
          execute_process(
              COMMAND /bin/bash -c "source ${VENV_DIR}/bin/activate && \
              pip -V && \
              pip install -r ${CMAKE_SOURCE_DIR}/doc/python/requirements.txt && \
              touch ${VENV_DIR}/bin/jplm_requirements_installed && \ 
              deactivate"
              WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
        else ()
          message ("Required python libraries are already installed")
        endif()

        # Step 7: Run the custom Python script after activation
        add_custom_target(json_documentation
        COMMAND /bin/bash -c "set -x && \
        source ${VENV_DIR}/bin/activate && \
        pip -V && \
        python3 ${CMAKE_SOURCE_DIR}/doc/python/generate_json_documentation.py > ${CMAKE_BINARY_DIR}/custom_python_output.txt && \
        mkdir -p ${CMAKE_SOURCE_DIR}/doc/html/ && \
        generate-schema-doc schema.json --config-file ${CMAKE_SOURCE_DIR}/doc/python/config.json ${CMAKE_SOURCE_DIR}/doc/html/json4DTMEncoder.html && \
        deactivate"
        WORKING_DIRECTORY ${PROJECT_BINARY_DIR}
        COMMENT "Running custom Python script to generate JSON documentation."
        VERBATIM
        )


    else (Python3_Interpreter_FOUND)
        message(FATAL_ERROR "Python3 interpreter not found.")
    endif (Python3_Interpreter_FOUND)
    else (BUILD_JSON_DOC)
    message("BUILD_JSON_DOC is disabled")
    endif (BUILD_JSON_DOC)

endif (BUILD_DOC)