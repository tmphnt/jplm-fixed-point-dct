file(GLOB PART2_COMMON_BOX_SOURCES "*.cpp")

add_library(jplm_part2_common_boxes ${PART2_COMMON_BOX_SOURCES})

target_link_libraries(jplm_part2_common_boxes PUBLIC jplm_common_boxes_generic)