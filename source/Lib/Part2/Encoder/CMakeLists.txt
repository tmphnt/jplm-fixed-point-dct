file(GLOB PART2_ENCODER_SOURCES "*.cpp")

add_library(jplm_part2_encoder ${PART2_ENCODER_SOURCES})

target_link_libraries(jplm_part2_encoder PUBLIC
                        jplm_part2_encoder_prediction_mode
                        jplm_part2_encoder_transform_mode
                     )

