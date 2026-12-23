# Builds the networking static library.

add_library(networking STATIC
    src/networking.c
)

target_include_directories(networking PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
