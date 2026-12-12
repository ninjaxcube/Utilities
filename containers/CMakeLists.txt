# Builds the containers static library.

add_library(containers STATIC
    src/containers.c
)

target_include_directories(containers PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
