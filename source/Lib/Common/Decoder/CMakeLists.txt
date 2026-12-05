file(GLOB COMMON_DECODER_SOURCES "*.cpp")

add_library(jplm_decoder ${COMMON_DECODER_SOURCES})

target_link_libraries(jplm_decoder PUBLIC 
                                    jplm_part2_decoder)