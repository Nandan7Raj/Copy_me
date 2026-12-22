cmake_minimum_required(VERSION 3.15)
project(copy_me_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Boost REQUIRED COMPONENTS program_options)

add_executable( copy_me "main.cpp" "Chunk_queue.h" "Chunk_queue.cpp"  "FileCopier.h" "FileCopier.cpp")

target_link_libraries(copy_me PRIVATE Boost::program_options)

target_compile_options(copy_me PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -Werror>
)