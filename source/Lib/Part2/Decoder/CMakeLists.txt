file(GLOB PART2_DECODER_SOURCES "*.cpp")

add_library(jplm_part2_decoder ${PART2_DECODER_SOURCES})

target_link_libraries(jplm_part2_decoder PUBLIC
                        jplm_part2_decoder_transform_mode
                        jplm_part2_decoder_prediction_mode
                        jplm_part1_decoder)     