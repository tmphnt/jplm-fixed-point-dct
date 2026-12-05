file(GLOB PART2_COMMON_TRANSFORM_MODE_SOURCES "*.cpp")

add_library(jplm_part2_common_transform_mode ${PART2_COMMON_TRANSFORM_MODE_SOURCES})

target_link_libraries(jplm_part2_common_transform_mode PUBLIC jplm_part2_common) 

if(OpenMP_CXX_FOUND)
    target_link_libraries(jplm_part2_common_transform_mode PUBLIC OpenMP::OpenMP_CXX)
endif()