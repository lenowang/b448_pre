cmake_minimum_required(VERSION 3.15)
project(ShipGame)

set(CMAKE_CXX_STANDARD 14)

# Add source files
set(SRC_FILES
    main.cpp
    upgradeship.cpp
    renderer.cpp
)

# Add header files for IDEs (not strictly needed for build)
set(HEADER_FILES
    utils/configloader.h
    upgradeship.h
    renderer.h
)

add_executable(ShipGame ${SRC_FILES} ${HEADER_FILES})

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/config.ini"
    "${CMAKE_CURRENT_BINARY_DIR}/config.ini"
    COPYONLY
)