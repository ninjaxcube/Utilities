# Builds the threadpool static library.

find_package(Threads REQUIRED)

add_library(threading STATIC
    src/threadpool.c
)

target_include_directories(threading PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(threading PUBLIC
    Threads::Threads
    containers
)
