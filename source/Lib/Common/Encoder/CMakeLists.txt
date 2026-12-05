file(GLOB COMMON_ENCODER_SOURCES "*.cpp")

add_library(jplm_encoder ${COMMON_ENCODER_SOURCES})

target_link_libraries(jplm_encoder PUBLIC 
                                            jplm_part2_encoder
                     )