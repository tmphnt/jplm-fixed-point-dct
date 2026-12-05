file(GLOB APP_COMMON_CONFIG_SOURCES "*.cpp")

add_library(jplm_app_common_configuration ${APP_COMMON_CONFIG_SOURCES})


target_link_libraries(jplm_app_common_configuration PUBLIC 
                        jplm_utils_basic_configuration
                        jplm_common
                     )