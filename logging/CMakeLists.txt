# Builds the lightweight file-based logging static library.

find_package(Threads REQUIRED)

add_library(logging STATIC
    src/logger.c
)

target_include_directories(logging PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(logging PUBLIC
    Threads::Threads
)
