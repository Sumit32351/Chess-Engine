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

find_package(Threads REQUIRED)

set(ENGINE_INCLUDE_DIRS
    ${PROJECT_SOURCE_DIR}/Engine/include
    ${PROJECT_SOURCE_DIR}/Controller/include
)

# Engine + controller are compiled once and shared by the executable and tests
add_library(engine_core OBJECT
    ${ENGINE_SRC}
    ${CONTROLLER_SRC}
)
target_include_directories(engine_core PUBLIC ${ENGINE_INCLUDE_DIRS})

add_executable(engine
    ${UCI_SRC}
    $<TARGET_OBJECTS:engine_core>
)
target_include_directories(engine PRIVATE ${ENGINE_INCLUDE_DIRS})
target_link_libraries(engine PRIVATE Threads::Threads)

# Tests (run with: ctest --test-dir build --output-on-failure)
enable_testing()

add_executable(perft_test
    Engine/tests/perft_test.cpp
    $<TARGET_OBJECTS:engine_core>
)
target_include_directories(perft_test PRIVATE ${ENGINE_INCLUDE_DIRS})
target_link_libraries(perft_test PRIVATE Threads::Threads)
add_test(NAME perft COMMAND perft_test)
