cmake_minimum_required(VERSION 3.21)
# version 3.21 is needed to enable junit test report format
set(CMAKE_CXX_STANDARD 17)

### Configuring the Project
# The version number.
set(JPLM_VERSION_MAJOR 3)
set(JPLM_VERSION_MINOR 0)
set(JPLM_VERSION_PATCH 0)
# Project alias and complete version number
project(jplm VERSION ${JPLM_VERSION_MAJOR}.${JPLM_VERSION_MINOR}.${JPLM_VERSION_PATCH})
# Project name
set(JPLM_NAME "JPEG Pleno Model")


## setting the path to where we put all the cmake files to include here
set(CMAKE_MODULE_PATH "${CMAKE_HOME_DIRECTORY}/cmake;${CMAKE_MODULE_PATH}")

### Including build paths
include(JPLMBuildPaths)

##puts the configuration file in the source dir
configure_file(
    "${CMAKE_HOME_DIRECTORY}/cmake/JPLMConfig.h.in"
    "${CMAKE_SOURCE_DIR}/source/JPLMConfig.h"
)

### Including compiler configurations
include(JPLMCompilerOptimizations)

### configuring the compiler warnings
include(JPLMWarnings)

#including external libraries by downloading them from git..
include(JPLMExternal)

### Build options
include(JPLMBuildOptions)

# directories where header files may be found
include_directories("${CMAKE_HOME_DIRECTORY}/source")
## dependencies (this may need to change for installing the JPLM lib...)
include_directories("${PROJECT_BINARY_DIR}")

######## adding subdirectories
include(JPLMDirectories)

######## adding tests
enable_testing()
include(JPLMTests)


include(CMakePackageConfigHelpers)


export(TARGETS
  jplm_app_common_configuration
  jplm_common
  jplm_utils_basic_configuration
  jplm_common_boxes_generic
  jplm_box_model
  jplm_utils_stream
  jplm_part1_common_boxes
  jplm_part1_common
  jplm_part2_common_boxes
  jplm_part2_common
  jplm_utils_image
  jplm_decoder
  jplm_part2_decoder
  jplm_part1_decoder
  jplm_part1_boxes_decoder
  jplm_common_boxes_decoder
  jplm_part2_boxes_decoder
  jplm_part2_decoder_prediction_mode
  jplm_part2_decoder_transform_mode
  jplm_part2_common_transform_mode
  jplm_utils_stats
  jplm_app_decoder_configuration
  jplm_app_encoder_configuration
  jplm_encoder
  jplm_part2_encoder
  jplm_part2_encoder_prediction_mode
  jplm_part2_encoder_transform_mode
  # Add any other targets shown in the graph that the project builds
    FILE "${CMAKE_CURRENT_BINARY_DIR}/JPLMTargets.cmake"
  NAMESPACE JPLM::
)


# Generate JPLMConfig.cmake from a template
configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/JPLMConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/JPLMConfig.cmake"
  INSTALL_DESTINATION "cmake"
  NO_SET_AND_CHECK_MACRO
  NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

# Export targets to a file (if not done already)
# export(EXPORT JPLMTargets
#   FILE "${CMAKE_CURRENT_BINARY_DIR}/JPLMTargets.cmake"
#   NAMESPACE JPLM::
# )