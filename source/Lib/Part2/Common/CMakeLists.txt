file(GLOB PART2_COMMON_SOURCES "*.cpp")

add_library(jplm_part2_common ${PART2_COMMON_SOURCES})

target_link_libraries(jplm_part2_common PUBLIC 
                                            jplm_utils_image 
                                            jplm_part2_common_boxes 
                                            jplm_part1_common)