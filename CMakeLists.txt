cmake_minimum_required(VERSION 3.10)

project(ChessEngine)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Use C++20
set(CMAKE_CXX_STANDARD 20)

# Default to an optimised build - an unoptimised engine searches ~4x slower.
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(ENGINE_SRC
    Engine/src/bitboard.cpp
    Engine/src/lookup.cpp
    Engine/src/moveGenerator.cpp
    Engine/src/utils.cpp
    Engine/src/engine.cpp
    Engine/src/moveEvaluation.cpp
    Engine/src/perft.cpp
    Engine/src/transpositionTable.cpp
    Engine/src/lazySMP.cpp
    Engine/src/movelist.cpp
)

set(GUI_SRC
    GUI/src/glad.c 
    GUI/src/render.cpp 
    GUI/src/shader.cpp
    GUI/src/textures.cpp 
    GUI/src/userInterface.cpp 
)

set(CONTROLLER_SRC
    Controller/src/gameController.cpp 
)

set(UCI_SRC
    uci/src/main.cpp
)

set(ENGINE_TEST_SCRIPT
    Engine/tests/test.cpp
)

set(MOVEGEN_TEST_SCRIPT
    Engine/src/test.cpp
)

find_package(glfw3 REQUIRED)

# GUI front-end

add_executable(ChessEngineGUI
    ##${ENGINE_TEST_SCRIPT}
    ##${MOVEGEN_TEST_SCRIPT}
    GUI/main.cpp
    ${ENGINE_SRC}
    ${CONTROLLER_SRC}
    ${GUI_SRC}
)

target_compile_definitions(ChessEngineGUI PRIVATE BUILD_GUI)

target_include_directories(ChessEngineGUI PRIVATE
    ${PROJECT_SOURCE_DIR}/Engine/include
    ${PROJECT_SOURCE_DIR}/GUI/include
    ${PROJECT_SOURCE_DIR}/Controller/include
)

# Link GLFW and OpenGL
target_link_libraries(ChessEngineGUI
    glfw
    "-framework OpenGL"
)

file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})


# UCI front-end

add_executable(ChessEngineUCI
    ${UCI_SRC}
    ${ENGINE_SRC}
    ${CONTROLLER_SRC}
)

target_include_directories(ChessEngineUCI PRIVATE
    ${PROJECT_SOURCE_DIR}/Engine/include
    ${PROJECT_SOURCE_DIR}/Controller/include
)