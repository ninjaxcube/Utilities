cmake_minimum_required(VERSION 3.10)

project(Utilities C)

# GNU extensions keep POSIX interfaces (pthreads, semaphores, localtime_r)
# visible while still targeting the C11 standard.
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

add_subdirectory(containers)
add_subdirectory(threading)
add_subdirectory(logging)
add_subdirectory(networking)
add_subdirectory(app)
