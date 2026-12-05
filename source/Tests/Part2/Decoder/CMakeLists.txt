add_jplm_test(JPLFileFromStreamTests jpl_file_from_stream_part2_tests
              JPLFileFromStreamTests.cpp
              "gtest_main;jplm_utils_stream;jplm_part2_boxes_decoder;jplm_part2_boxes_decoder;jplm_common;jplm_part1_decoder;jplm_part2_common_transform_mode")

add_jplm_test(JPLM4DTransformModeLightFieldDecoderTests
              jplm_4d_transform_mode_light_field_decoder_tests
              JPLM4DTransformModeLightFieldDecoderTests.cpp
              "gtest_main;jplm_part2_decoder;jplm_common;jplm_part1_decoder;jplm_part1_common")
