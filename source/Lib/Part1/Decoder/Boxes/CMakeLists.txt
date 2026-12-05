file(GLOB PART1_BOXES_DECODER_SOURCES "*.cpp")

add_library(jplm_part1_boxes_decoder ${PART1_BOXES_DECODER_SOURCES})

target_link_libraries(jplm_part1_boxes_decoder PUBLIC jplm_common_boxes_decoder jplm_part1_common_boxes)