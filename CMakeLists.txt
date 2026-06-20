# Minimum cmake version required
cmake_minimum_required(VERSION 3.10)

project(ChessEngine)

# Use C++17
set(CMAKE_CXX_STANDARD 17)

find_package(glfw3 REQUIRED)

# All your source files
add_executable(ChessEngine
    src/main.cpp
    src/glad.c
    src/board.cpp
    src/callbacks.cpp
    src/constants.cpp
    src/legal.cpp
    src/moves.cpp
    src/piece.cpp
    src/shader.cpp
    src/render.cpp
    src/variables.cpp
    src/memory.cpp
)

target_include_directories(ChessEngine PRIVATE
    include/
)

# Link GLFW and OpenGL
target_link_libraries(ChessEngine
    glfw
    "-framework OpenGL"
)

file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})