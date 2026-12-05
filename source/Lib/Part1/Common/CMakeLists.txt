file(GLOB PART1_COMMON_SOURCES "*.cpp")

add_library(jplm_part1_common ${PART1_COMMON_SOURCES})

target_link_libraries(jplm_part1_common PUBLIC jplm_part1_common_boxes)