### adding subdirectories for apps (encoder and decoder)

add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/App/Common/Configuration)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/App/Encoder/Configuration)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/App/Encoder/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/App/Decoder/Configuration)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/App/Decoder/)

### adding subdirectory for util apps
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/App/Utils/)

### adding subdirectories for libraries

add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Utils/BasicConfiguration/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Utils/Image/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Utils/Stream/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Utils/Stats/)


### common code that is shared between all parts
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Common/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Common/Decoder/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Common/Encoder/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Common/Boxes/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Common/Boxes/Generic/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Common/Decoder/Boxes/)


add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part1/Common/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part1/Common/Boxes)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part1/Decoder/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part1/Decoder/Boxes)


add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Common/)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Common/Boxes)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Common/TransformMode)

add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Decoder/Boxes)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Decoder/TransformMode)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Decoder/PredictionMode)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Decoder/)

add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Encoder/TransformMode)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Encoder/PredictionMode)
add_subdirectory(${CMAKE_HOME_DIRECTORY}/source/Lib/Part2/Encoder/)