set(JPLM_UTILS_PATH "${EXECUTABLE_OUTPUT_PATH}/utils/")

function(add_jplm_util UTIL_NAME UTIL_SOURCE LIB_NAMES)
    add_executable(
            ${UTIL_NAME} ${UTIL_SOURCE})
    foreach (lib_to_link ${LIB_NAMES})
        message(STATUS
                "Including link library ${lib_to_link}")
        target_link_libraries(${UTIL_NAME} PRIVATE ${lib_to_link})
    endforeach ()
    set_target_properties(${UTIL_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY
            "${JPLM_UTILS_PATH}")
endfunction()


add_jplm_util(
        lightfield_coordinate_shift LightFieldViewCoordinateChange.cpp
        "jplm_utils_image;jplm_part2_common;jplm_utils_basic_configuration")

add_jplm_util(lenslet_13x13_shifter Lenslet13x13Shifter.cpp
        "jplm_utils_image;jplm_utils_stream;jplm_utils_basic_configuration")


add_jplm_util(
        compute_psnr ComputePSNR.cpp
        "jplm_utils_image;jplm_utils_stream;jplm_utils_basic_configuration")

add_jplm_util(
        compute_lightfield_quality_metrics ComputeLightFieldQualityMetrics.cpp
        "jplm_utils_image;jplm_utils_stream;jplm_part2_common;jplm_utils_basic_configuration")

add_jplm_util(convert_ppm_to_pgx PPMToPGX.cpp
        "jplm_utils_image;jplm_utils_stream;jplm_utils_basic_configuration")

add_jplm_util(convert_pgx_to_ppm
        PGXToPPM.cpp
        "jplm_utils_image;jplm_utils_stream;jplm_utils_basic_configuration")

# add_jplm_util(jplm_info
#         JPLMInfo.cpp
#         "jplm_utils_image;jplm_utils_stream;jplm_utils_basic_configuration;jplm_common;jplm_part1_common;jplm_part1_common_boxes;jplm_part1_decoder;jplm_part2_common;jplm_part2_decoder;jplm_part2_boxes_decoder;jplm_part2_common_boxes;jplm_part2_decoder_transform_mode;jplm_utils_stats")


if (VISUALIZATION_TOOL)
# \TODO: find the correct libs to link in this util
#     add_jplm_util(
#             lightfield_pgx_visualizer LightfieldVisualizationRAW.cpp
#             "jplm_utils_image;jplm_utils_stream;jplm_part2_common;jplm_utils_basic_configuration;X11")

    add_jplm_util(
            jpl_visualizer JplFileVisualization.cpp
            "jplm_decoder;jplm_app_decoder_configuration;jplm_utils_stats;X11")

endif (VISUALIZATION_TOOL)