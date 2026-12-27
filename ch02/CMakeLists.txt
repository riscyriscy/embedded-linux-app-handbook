cmake_minimum_required(VERSION 3.25)
project(hello C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(hello hello.c)
target_compile_options(hello PRIVATE -Wall -Wextra -g)

install(TARGETS hello RUNTIME DESTINATION bin)
