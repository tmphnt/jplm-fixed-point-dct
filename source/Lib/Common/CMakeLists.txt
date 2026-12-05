file(GLOB COMMON_SOURCES "*.cpp")

add_library(jplm_common ${COMMON_SOURCES} ${PART2_SOURCES})


# target_link_libraries(jplm_common PUBLIC 
#                         jplm_utils_basic_configuration
#                      )