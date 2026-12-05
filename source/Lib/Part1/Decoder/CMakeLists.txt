file(GLOB PART1_DECODER_SOURCES "*.cpp")

add_library(jplm_part1_decoder ${PART1_DECODER_SOURCES})

target_link_libraries(jplm_part1_decoder PUBLIC jplm_part1_boxes_decoder)