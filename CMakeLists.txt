# Minimum cmake version required
cmake_minimum_required(VERSION 3.10)

project(ChessEngine)

# Use C++17
set(CMAKE_CXX_STANDARD 17)

# The GUI and UCI front-ends are mutually exclusive, so exactly one executable
# is built per configure:
#     cmake ..                    -> gui  (default)
#     cmake .. -DBUILD_MODE=uci   -> uci
# BUILD_MODE is cached, so it sticks until you pass it again - reconfigure the
# same build dir with the other value to switch, no need to wipe it.
set(BUILD_MODE "gui" CACHE STRING "Front-end to build: gui (OpenGL window) or uci (stdin/stdout)")
set_property(CACHE BUILD_MODE PROPERTY STRINGS gui uci)

if(NOT BUILD_MODE STREQUAL "gui" AND NOT BUILD_MODE STREQUAL "uci")
    message(FATAL_ERROR "BUILD_MODE must be 'gui' or 'uci', got '${BUILD_MODE}'")
endif()

message(STATUS "Building front-end: ${BUILD_MODE}")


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

if(BUILD_MODE STREQUAL "gui")

    find_package(glfw3 REQUIRED)

    add_executable(ChessEngine
        ##${ENGINE_TEST_SCRIPT}
        ##${MOVEGEN_TEST_SCRIPT}
        main.cpp
        ${ENGINE_SRC}
        ${CONTROLLER_SRC}
        ${UI_SRC}
    )

    target_compile_definitions(ChessEngine PRIVATE BUILD_GUI)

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

    file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})

else()

    # UCI front-end 

    add_executable(ChessEngineUCI
        uci/main.cpp
        ${ENGINE_SRC}
        ${CONTROLLER_SRC}
    )

    target_include_directories(ChessEngineUCI PRIVATE
        ${PROJECT_SOURCE_DIR}/Engine/include
        ${PROJECT_SOURCE_DIR}/Controller/include
    )

endif()