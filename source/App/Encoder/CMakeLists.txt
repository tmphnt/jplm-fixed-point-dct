add_executable(jpl-encoder-bin JPLMEncoder.cpp)

target_link_libraries(jpl-encoder-bin PRIVATE 
                                jplm_encoder
                                jplm_app_encoder_configuration
                                jplm_utils_stats
                     )