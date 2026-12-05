##### Setting options

#setting up the doxygen documentation build
option(BUILD_DOC "Build documentation" ON)
# option(BUILD_DOC "Build documentation" OFF)

#setting up the JSON configuration file documentation build
option(BUILD_JSON_DOC "Build JSON configuration file documentation" ON)
# option(BUILD_JSON_DOC "Build JSON configuration file documentation" OFF)

option(BUILD_TESTS "Build unit tests" ON)
# option(BUILD_TESTS "Build unit tests" OFF)

#setting up the parallel implementation build
#Notice: it depends on having OpenMP available
option(PARALLEL_JPLM "Create Parallel JPLM" ON)
#option(PARALLEL_JPLM "Create Parallel JPLM" OFF)

#setting if the entropy coder is aware of the markers in the codestream
#This setting avoids issuing a byte 0xFF, which is a prefix for markers.
#Notice: This changes is not compliant!!!!
option(BIT_STUFFING_WG1M109068 "Makes the entropy codec aware of marker prefixes" OFF)
#option(BIT_STUFFING_WG1M109068 "Makes the entropy codec aware of marker prefixes" ON)

#setting up the option to build a light field visualization tool
#Notice: it depends on having X11 library installed
#option(VISUALIZATION_TOOL "Compiles the Light field Visualization tool" ON)
option(VISUALIZATION_TOOL "Compiles the Light field Visualization tool" OFF)

# option(DEPENDENCY_GRAPH "Generate a dependency graph using graphviz" ON)
option(DEPENDENCY_GRAPH "Generate a dependency graph using graphviz" OFF)

option(ENABLE_SANITIZERS "Enable sanitizer flags" OFF)

##### Done setting options

if(BIT_STUFFING_WG1M109068)
  add_compile_definitions(BIT_STUFFING_WG1M109068)
  message("Marker aware entropy codec is enabled. This will not generate compliant bitstreams!")
endif (BIT_STUFFING_WG1M109068)


include(JPLMDocumentation)


if(PARALLEL_JPLM)
  find_package(OpenMP REQUIRED)
  if (OpenMP_FOUND)
    message("OpenMP is installed and it will be used to generate the parallel version of JPLM.")
  else (OpenMP_FOUND)
    message("OpenMP must be installed in your system to enable the parallel version of JPLM.")
  endif (OpenMP_FOUND)
else (PARALLEL_JPLM)
  message("JPLM will be built in its sequential version.")
  message("To enable the build with parallel support, use -DPARALLEL_JPLM=ON with cmake.")
endif (PARALLEL_JPLM)

if (UNIX)
    if (VISUALIZATION_TOOL)
      find_package(X11)
      if (X11_FOUND)
        message(STATUS "\nFOUND X11-LIBS")
      else (X11_FOUND)
        message(STATUS "\nX11-LIBS NOT FOUND")
        message(STATUS "\nYou may use the cmake flag -DVISUALIZATION_TOOL=OFF to
                skip the lightfield visualization tool compilation
                (e.g ~/jplm/build$ cmake -DVISUALIZATION_TOOL=OFF ..).")
        message(FATAL_ERROR "X11 is required for the Light field visualization tool.")
      endif (X11_FOUND)
    else (VISUALIZATION_TOOL)
      message(STATUS "\nLIGHTFIELD VISUALIZATION TOOL TARGET IS DISABLED")
    endif (VISUALIZATION_TOOL)
endif (UNIX)


set(CMAKE_BUILD_TYPE "Coverage" CACHE STRING "Choose the build type: Debug Release Coverage")
include(JPLMCoverage)


if (DEPENDENCY_GRAPH)
  add_custom_target(graphviz ALL
      COMMAND ${CMAKE_COMMAND} "--graphviz=dependencies.dot" .
      COMMAND dot -Tpng dependencies.dot -o dependencies-full.png
      WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
  )
endif (DEPENDENCY_GRAPH)

######## done checking options