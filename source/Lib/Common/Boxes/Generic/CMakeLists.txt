file(GLOB COMMON_BOXES_GENERIC_SOURCES "*.cpp")

add_library(jplm_common_boxes_generic ${COMMON_BOXES_GENERIC_SOURCES})

target_link_libraries(jplm_common_boxes_generic PUBLIC jplm_box_model jplm_utils_stream)

# jplm_utils_stream is needed by CameraParameterContents