file(GLOB APP_ENCODER_CONFIG_SOURCES "*.cpp")

add_library(jplm_app_encoder_configuration ${APP_ENCODER_CONFIG_SOURCES})


target_link_libraries(jplm_app_encoder_configuration PUBLIC 
                        jplm_app_common_configuration
                     )