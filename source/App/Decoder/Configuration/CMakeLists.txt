file(GLOB APP_DECODER_CONFIG_SOURCES "*.cpp")

add_library(jplm_app_decoder_configuration ${APP_DECODER_CONFIG_SOURCES})


target_link_libraries(jplm_app_decoder_configuration PUBLIC 
                        jplm_app_common_configuration
                     )