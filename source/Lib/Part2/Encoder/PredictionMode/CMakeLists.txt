file(GLOB PART2_ENCODER_PREDICTION_MODE_SOURCES "*.cpp")

add_library(jplm_part2_encoder_prediction_mode ${PART2_ENCODER_PREDICTION_MODE_SOURCES})

# target_link_libraries(jplm_part2_encoder_prediction_mode PUBLIC
#                         jplm_part2_common_prediction_mode)