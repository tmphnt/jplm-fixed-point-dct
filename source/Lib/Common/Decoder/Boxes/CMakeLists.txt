file(GLOB COMMON_BOXES_PARSERS_SOURCES "*.cpp")

add_library(jplm_common_boxes_decoder ${COMMON_BOXES_PARSERS_SOURCES})

## todo: check this to make sure it is the way to go (including specific libs here)
# currently it is this way because the BoxRegistry. Ideally we need to change the BoxRegistry
target_link_libraries(jplm_common_boxes_decoder PUBLIC
    jplm_common_boxes_generic
    jplm_part1_boxes_decoder
    jplm_part2_boxes_decoder)

     