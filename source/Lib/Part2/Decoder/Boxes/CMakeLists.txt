file(GLOB PART2_BOXES_DECODER_SOURCES "*.cpp")    

add_library(jplm_part2_boxes_decoder ${PART2_BOXES_DECODER_SOURCES})

target_link_libraries(jplm_part2_boxes_decoder PUBLIC jplm_part1_boxes_decoder jplm_part2_common_boxes)