# Minimum cmake version required
cmake_minimum_required(VERSION 3.10)

project(ChessEngine)

# Use C++17
set(CMAKE_CXX_STANDARD 17)

find_package(glfw3 REQUIRED)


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
)

set(UI_SRC
    UI/src/glad.c 
    UI/src/render.cpp 
    UI/src/shader.cpp
    UI/src/textures.cpp 
    UI/src/userInterface.cpp 
)

set(CONTROLLER_SRC
    Controller/src/gameController.cpp 
)

set(ENGINE_TEST_SCRIPT
    Engine/tests/test.cpp
)

set(MOVEGEN_TEST_SCRIPT
    Engine/src/test.cpp
)

# All your source files
add_executable(ChessEngine
    ##${ENGINE_TEST_SCRIPT}
    ##${MOVEGEN_TEST_SCRIPT}
    main.cpp
    ${ENGINE_SRC}
    ${CONTROLLER_SRC}
    ${UI_SRC}
)

target_include_directories(ChessEngine PRIVATE    
    ${PROJECT_SOURCE_DIR}/Engine/include
    ${PROJECT_SOURCE_DIR}/UI/include
    ${PROJECT_SOURCE_DIR}/Controller/include
)

# Link GLFW and OpenGL
target_link_libraries(ChessEngine
    glfw
    "-framework OpenGL"
)

# The UCI front-end: same engine and controller, stdin/stdout instead of a window.
add_executable(ChessEngineUCI
    uci/main.cpp
    ${ENGINE_SRC}
    ${CONTROLLER_SRC}
    ${UI_SRC}
)

target_include_directories(ChessEngineUCI PRIVATE
    ${PROJECT_SOURCE_DIR}/Engine/include
    ${PROJECT_SOURCE_DIR}/UI/include
    ${PROJECT_SOURCE_DIR}/Controller/include
)

target_link_libraries(ChessEngineUCI
    glfw
    "-framework OpenGL"
)

file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})