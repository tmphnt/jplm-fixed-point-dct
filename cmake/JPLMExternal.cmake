set(CMAKE_EXTERNAL_LIBRARIES_BINARY_DIR "${PROJECT_BINARY_DIR}/external")

include(ExternalGoogleTest)
include(ExternalMagic_Enum)
include(ExternalCppConsoleTable)
include(ExternalCXXProperties)
include(ExternalCPPItertools)
include(ExternalNlohmannJSON)
include(Externaltqdm-cpp)
include(ExternalHOHashlibpp)

include_directories(${CMAKE_EXTERNAL_LIBRARIES_BINARY_DIR})