cmake_minimum_required(VERSION 3.10)
project(app)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

add_executable(app main.c)
target_link_libraries(app networking)