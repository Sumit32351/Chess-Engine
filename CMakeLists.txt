cmake_minimum_required(VERSION 3.10)

project(ChessEngine)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# C++20
set(CMAKE_CXX_STANDARD 20)

# Default to an optimised build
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

add_executable(engine
    ${UCI_SRC}
    ${ENGINE_SRC}
    ${CONTROLLER_SRC}
)

target_include_directories(engine PRIVATE
    ${PROJECT_SOURCE_DIR}/Engine/include
    ${PROJECT_SOURCE_DIR}/Controller/include
)