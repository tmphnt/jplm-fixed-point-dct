### Configuring Paths

## Notice: if you enable debug or coverage mode, the code will compile to different folders
if (CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES Coverage)
  message(STATUS "Debug or Coverage build detected.")
  set(CMAKE_LIBRARY_DIR ${CMAKE_SOURCE_DIR}/lib-debug)
  set(CMAKE_BINARY_DIR ${CMAKE_SOURCE_DIR}/bin-debug)
else (CMAKE_BUILD_TYPE MATCHES Debug)
  set(CMAKE_LIBRARY_DIR ${CMAKE_SOURCE_DIR}/lib)
  set(CMAKE_BINARY_DIR ${CMAKE_SOURCE_DIR}/bin)
endif (CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES Coverage)

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_LIBRARY_DIR})

