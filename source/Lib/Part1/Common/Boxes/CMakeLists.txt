file(GLOB PART1_COMMON_BOXES_SOURCES "*.cpp")

add_library(jplm_part1_common_boxes ${PART1_COMMON_BOXES_SOURCES})

target_link_libraries(jplm_part1_common_boxes PUBLIC jplm_common_boxes_generic)