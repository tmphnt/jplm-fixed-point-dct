add_executable(jpl-decoder-bin JPLMDecoder.cpp)

target_link_libraries(jpl-decoder-bin PRIVATE 
                                jplm_decoder
                                jplm_app_decoder_configuration
                                jplm_utils_stats
                     )